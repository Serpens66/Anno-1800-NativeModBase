#include "policies.h"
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
    std::printf("%d failure(s)\n", failures);
    return failures ? 1 : 0;
}
