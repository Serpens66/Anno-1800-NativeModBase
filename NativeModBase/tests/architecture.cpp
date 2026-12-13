#include "../hook_registry.h"
#include "../event_scope.h"
#include "../policies.h"
#include <cstdio>

namespace {
int failures=0;
void Check(bool ok,const char* text) { std::printf("%s %s\n",ok?"PASS":"FAIL",text); if(!ok) ++failures; }
uint32_t __cdecl Mutate(const NmbEvent* event,void*) {
    *static_cast<uint32_t*>(const_cast<void*>(event->payload))=99;
    return NMB_VOTE_DENY;
}
uint32_t __cdecl Verify(const NmbEvent* event,void* context) {
    *static_cast<uint32_t*>(context)=*static_cast<const uint32_t*>(event->payload);
    return NMB_VOTE_NONE;
}
uint32_t __cdecl Deny(const NmbEvent*,void*) { return NMB_VOTE_DENY; }
}
int main() {
    unsigned char space[256]{}; void* original=nullptr;
    nmb::HookSpec first{"first",space+32,space+160,&original};
    nmb::HookRegistry registry;
    Check(registry.require(first) && registry.require(first) && registry.hooks().size()==1,"identical physical requirements share one hook");
    unsigned creates=0;
    Check(registry.create_all([&](const nmb::HookSpec&){++creates;return true;}) && creates==1,"one physical creation for multiple requirements");
    Check(!registry.require(first),"frozen hook plan rejects mutation");
    using nmb::HookRejectionReason;
    nmb::HookRegistry conflict;
    auto other = first;
    other.id = "competing";
    other.detour = space + 180;
    Check(conflict.require(first) && !conflict.require(other), "different detours at same target rejected");
    const auto& rejection = conflict.rejection();
    Check(rejection && rejection->reason == HookRejectionReason::competing_target
        && std::strcmp(rejection->requested.id, "competing") == 0 && rejection->existing
        && std::strcmp(rejection->existing->id, "first") == 0,
        "competing ownership identifies both hooks");
    creates = 0;
    Check(!conflict.create_all([&](const nmb::HookSpec&) { ++creates; return true; }) && creates == 0,
        "ownership conflicts rejected before any creation/write");

    nmb::HookRegistry overlap;
    other = first;
    other.id = "overlap";
    other.target = space + 40;
    Check(overlap.require(first) && !overlap.require(other) && overlap.rejection()
        && overlap.rejection()->reason == HookRejectionReason::overlapping_ranges,
        "overlapping guarded ranges rejected and identified separately");
    other.id = "adjacent";
    other.target = space + 53; // The requested range starts at the end of the first.
    nmb::HookRegistry adjacent;
    Check(adjacent.require(first) && adjacent.require(other), "adjacent guarded ranges do not overlap");

    nmb::HookRegistry duplicate;
    other.id = first.id;
    Check(duplicate.require(first) && !duplicate.require(other) && duplicate.rejection()
        && duplicate.rejection()->reason == HookRejectionReason::duplicate_id
        && duplicate.rejection()->existing && duplicate.rejection()->existing->target != other.target,
        "duplicate ID on different targets has a separate diagnostic");
    nmb::HookRegistry invalid;
    other.target = nullptr;
    Check(!invalid.require(other) && !invalid.require(first) && invalid.rejection()
        && invalid.rejection()->reason == HookRejectionReason::invalid_spec
        && !invalid.rejection()->requested.target && !invalid.rejection()->existing,
        "invalid request remains the first rejection and has no competing owner");
    { nmb::EventScope a("cap.a"); nmb::EventScope b("cap.b"); nmb::EventScope cycle("cap.a");
      Check(a && b && !cycle,"another capability may nest while same-capability recursion is rejected"); }
    { nmb::EventScope restored("cap.a"); Check(bool(restored),"capability scope restored after nesting"); }
    std::vector<NmbCapability> caps{{sizeof(NmbCapability),NMB_CAP_PREPARED,"a",1,NMB_VOTE_DENY,0,0,"fixture"},
        {sizeof(NmbCapability),NMB_CAP_PREPARED,"b",1,NMB_VOTE_DENY,0,0,"fixture"}};
    nmb::Policies policies(caps);uint32_t observed=0,value=7;
    Check(policies.begin("a.mutator") && policies.subscribe("a",Mutate,nullptr) && policies.finish(true),"register mutation fixture");
    Check(policies.begin("z.reader") && policies.subscribe("a",Verify,&observed) && policies.finish(true),"register independent reader");
    Check(policies.begin("other") && policies.subscribe("b",Deny,nullptr) && policies.finish(true),"register independent dependency");
    caps[1].state=NMB_CAP_UNAVAILABLE; policies.reject_unavailable();
    Check(!policies.wants("b") && policies.wants("a"),"unavailable dependency prunes only dependent modules");
    policies.publish();
    NmbEvent event{sizeof event,sizeof value,"a",1,&value};
    Check(policies.dispatch(event)==0 && policies.faults()==1 && observed==7 && value==7,
        "mutated payload discards vote and leaves host/other consumers unchanged");
    std::printf("architecture: %d failure(s)\n",failures);
    return failures?1:0;
}
