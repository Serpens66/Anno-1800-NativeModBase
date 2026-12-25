#include "policies.h"
#include "save_data_api.h"
#include <cstdio>
#include <stdexcept>

namespace {
int failures = 0;
void check(bool value, const char* text) {
    std::printf("%s %s\n", value ? "PASS" : "FAIL", text);
    if (!value) ++failures;
}
std::string calls;
uint32_t __cdecl allow(const NmbEvent*, void*) { calls += 'a'; return 0; }
uint32_t __cdecl deny(const NmbEvent*, void*) { calls += 'd'; return NMB_VOTE_DENY; }
uint32_t __cdecl invalid(const NmbEvent*, void*) { return 0x80; }
uint32_t __cdecl throws(const NmbEvent*, void*) { throw std::runtime_error("test"); }

uint32_t __cdecl changeSaveSnapshot(const NmbEvent* event, void*) {
    auto* snapshot = const_cast<NmbBeforeSaveJobs*>(static_cast<const NmbBeforeSaveJobs*>(event->payload));
    snapshot->snapshot_id = 99;
    return NMB_VOTE_DENY;
}

uint32_t __cdecl observeSaveSnapshot(const NmbEvent* event, void* seen) {
    check(event->payload_size == sizeof(NmbBeforeSaveJobs), "before-save payload size");
    const auto& snapshot = *static_cast<const NmbBeforeSaveJobs*>(event->payload);
    check(snapshot.size == sizeof snapshot && snapshot.reserved == 0 && snapshot.world_generation == 9,
        "before-save world generation and reserved bytes");
    *static_cast<uint64_t*>(seen) = snapshot.snapshot_id;
    return NMB_VOTE_NONE;
}

uint32_t __cdecl checkStore(const NmbEvent*, void* expected) {
    const auto* store = nmb::Policies::currentStore;
    check(expected ? store && *store == "mod.owner" : !store, "session access scoped to requesting group with module namespace");
    return 0;
}
void checkGroupNamespace() {
    const std::vector<NmbCapability> caps{
        {sizeof(NmbCapability), NMB_CAP_PREPARED, NMB_CAP_SESSION_DATA, 1, 0, 0, 0, "test"},
        {sizeof(NmbCapability), NMB_CAP_PREPARED, "event", 1, 0, 0, 0, "test"}};
    nmb::Policies p(caps);
    check(p.begin("mod.owner") && p.begin_group("store")
        && p.subscribe(NMB_CAP_SESSION_DATA,NmbSessionNoVote,nullptr)
        && p.subscribe("event",checkStore,&p) && p.submit_group()
        && p.begin_group("other") && p.subscribe("event",checkStore,nullptr)
        && p.submit_group() && p.finish(true), "session group and sibling registered");
    p.publish();
    p.dispatch({sizeof(NmbEvent),0,"event",1,nullptr});
    check(!nmb::Policies::currentStore, "session access ends on return");
}

void checkGroups() {
    std::vector<NmbCapability> caps{
        {sizeof(NmbCapability), NMB_CAP_PREPARED, "x", 1, NMB_VOTE_DENY, 0, 0, "test"},
        {sizeof(NmbCapability), NMB_CAP_PREPARED, "y", 1, NMB_VOTE_DENY, 0, 0, "test"},
        {sizeof(NmbCapability), NMB_CAP_PREPARED, "z", 1, NMB_VOTE_DENY, 0, 0, "test"}};
    for(int conflict=0;conflict<4;++conflict) {
        nmb::Policies pair(caps);
        check(pair.begin("mod.a") && pair.begin_group("x") && pair.subscribe("x",allow,nullptr),
            "primary archive subscription");
        if(conflict==1) check(pair.submit_group() && pair.begin_group("y"),"split owner group");
        if(conflict!=2) check(pair.subscribe("y",allow,nullptr),"source subscription");
        check(pair.submit_group() && pair.begin_group("sibling") && pair.subscribe("z",allow,nullptr)
            && pair.submit_group() && pair.finish(true),"independent sibling");
        if(conflict==3) check(pair.begin("mod.b") && pair.subscribe("x",allow,nullptr) && pair.finish(true),
            "competing archive owner");
        pair.require_exclusive_pair("x","y");
        pair.publish();
        auto owner=pair.exclusive_pair("x","y");
        check(pair.wants("z") && (conflict ? !pair.wants("x") && !pair.wants("y") && !owner :
            owner && owner->active() && owner->owner=="mod.a"),"private archive paired exclusively");
    }
    nmb::Policies p(caps);
    check(p.begin("mod.a") && p.begin_group("x") && p.subscribe("x", allow, nullptr)
        && p.submit_group() && p.finish(true), "module A requests X independently");
    check(p.begin("mod.b") && p.begin_group("xy") && p.subscribe("x", deny, nullptr)
        && p.subscribe("y", deny, nullptr) && p.external(), "module B requests X+Y and detour");
    const auto xy = p.current_group();
    check(p.submit_group() && !p.begin_group("xy") && !p.external() && !p.subscribe("x", deny, nullptr),
        "duplicate groups and ungrouped additions rejected");
    check(p.begin_group("retry") && p.subscribe("x", allow, nullptr)
        && !p.subscribe("missing", allow, nullptr) && !p.submit_group(), "failed group rolls back");
    check(p.begin_group("z") && p.subscribe("z", deny, nullptr), "sibling group can register");
    const auto z = p.current_group();
    check(!z->toggleable && p.submit_group() && p.finish(true), "built-in operation pinned");
    check(p.begin("mod.c") && p.begin_group("external") && p.external(), "external registration");
    const auto rolledBack = p.current_group();
    check(p.submit_group() && !p.finish(false) && !rolledBack->valid() && p.groups().size() == 4,
        "failure after provisional submit invalidates detached group");
    caps[1].state = NMB_CAP_UNAVAILABLE;
    p.reject_unavailable();
    check(!xy->valid() && !xy->reason.empty() && p.size() == 2 && !p.wants("y") && !z->active(),
        "late failure only removes XY, leaving A/X and B/Z pending");
    p.publish();
    calls.clear();
    check(z->active() && !xy->active() && p.dispatch({sizeof(NmbEvent),0,"x",1,nullptr}) == 0
        && p.dispatch({sizeof(NmbEvent),0,"z",2,nullptr}) == NMB_VOTE_DENY && calls == "ad",
        "delivery and status both follow surviving groups");
    size_t bindingCount = 0, rejectedCount = 0;
    p.visit_bindings([&](const nmb::Group& group, const char* cap) {
        if (group.active() && group.id == cap) ++bindingCount;
        if (!group.valid() && !group.reason.empty()) ++rejectedCount;
    });
    check(bindingCount == 2 && rejectedCount == 4,
        "diagnostics retain active, withdrawn and subsequently pruned bindings");
}

void checkSaveObservers() {
    static_assert(sizeof(NmbBeforeSaveJobs) == 24);
    static_assert(offsetof(NmbBeforeSaveJobs, world_generation) == 8);
    static_assert(offsetof(NmbBeforeSaveJobs, snapshot_id) == 16);
    static_assert(offsetof(NmbSaveDataRecord, snapshot_id) == 32);
    const std::vector<NmbCapability> active{{sizeof(NmbCapability), NMB_CAP_ACTIVE,
        NMB_CAP_BEFORE_SAVE_JOBS, NMB_BEFORE_SAVE_JOBS_VERSION, NMB_VOTE_NONE, 0, 0, "synthetic"}};
    for (bool reverse : {false, true}) {
        uint64_t seen = 0;
        nmb::Policies policies(active);
        const auto first = [&] { return policies.begin("a.mutator") &&
            policies.subscribe(NMB_CAP_BEFORE_SAVE_JOBS, changeSaveSnapshot, nullptr) && policies.finish(true); };
        const auto second = [&] { return policies.begin("b.observer") &&
            policies.subscribe(NMB_CAP_BEFORE_SAVE_JOBS, observeSaveSnapshot, &seen) && policies.finish(true); };
        check(reverse ? second() && first() : first() && second(), "independent before-save observer registration");
        policies.publish();
        const NmbBeforeSaveJobs snapshot{sizeof snapshot, 0, 9, 47};
        const NmbEvent event{sizeof event, sizeof snapshot, NMB_CAP_BEFORE_SAVE_JOBS, 1, &snapshot};
        check(policies.dispatch(event) == NMB_VOTE_NONE && seen == 47 && snapshot.snapshot_id == 47 &&
            policies.faults() == 1, "before-save observations are isolated and cannot veto the save");
    }
    auto unavailable = active;
    unavailable.front().state = NMB_CAP_UNAVAILABLE;
    nmb::Policies disabled(unavailable);
    check(disabled.begin("observer") && !disabled.subscribe(NMB_CAP_BEFORE_SAVE_JOBS, observeSaveSnapshot, nullptr) &&
        !disabled.finish(true), "before-save capability fails closed until the native provider is available");
}
}
int main() {
    const std::vector<NmbCapability> caps{
        {sizeof(NmbCapability), NMB_CAP_ACTIVE, "test.filter/v1", 1, NMB_VOTE_DENY, 0, 0, "synthetic"},
        {sizeof(NmbCapability), NMB_CAP_ACTIVE, "test.observe/v1", 1, 0, 0, 0, "synthetic"},
        {sizeof(NmbCapability), NMB_CAP_UNAVAILABLE, "test.missing/v1", 1, 0, 0, 0, "unavailable"}};
    nmb::Policies p(caps);
    NmbEvent event{sizeof(NmbEvent), 0, "test.filter/v1", 1, nullptr};
    check(!p.subscribe(event.capability, deny, nullptr), "registration requires a transaction");
    check(p.begin("z.allow") && p.subscribe(event.capability, allow, nullptr) && p.finish(true), "accept allow module");
    check(p.begin("a.deny") && p.subscribe(event.capability, deny, nullptr) && p.finish(true), "accept independent deny module");
    check(!p.begin("a.deny"), "duplicate module identity rejected");
    check(p.begin("partial") && p.subscribe(event.capability, deny, nullptr)
        && !p.subscribe(event.capability, allow, nullptr) && !p.finish(true) && p.size() == 2,
        "duplicate hook rejects all provisional subscriptions");
    check(p.begin("partial") && !p.subscribe("test.missing/v1", deny, nullptr) && !p.finish(true),
        "rejected identity can retry; unavailable capability rejects transaction");
    check(p.begin("faults.invalid") && p.subscribe(event.capability, invalid, nullptr) && p.finish(true), "register invalid vote fixture");
    check(p.begin("faults.throw") && p.subscribe(event.capability, throws, nullptr) && p.finish(true), "register throwing fixture");
    check(p.dispatch(event) == 0 && calls.empty(), "no delivery before publication");
    p.publish();
    check(!p.begin("late"), "published registry cannot mutate");
    check(p.dispatch(event) == NMB_VOTE_DENY && calls == "da", "stable module order; later allow cannot override deny");
    check(p.faults() == 2, "invalid and throwing contributions isolated and counted");
    event.capability = "unknown";
    check(p.dispatch(event) == 0, "unknown capability preserves original behavior");
    checkSaveObservers();
    checkGroups();
    checkGroupNamespace();
    std::printf("%d failure(s)\n", failures);
    return failures ? 1 : 0;
}
