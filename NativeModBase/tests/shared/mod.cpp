#include "module_api.h"
#include <atomic>
#include <cstring>

namespace {
#ifdef FIXTURE_A
constexpr bool first = true;
#else
constexpr bool first = false;
#endif
// The harness provides fixture metadata in place of a baked-in build profile.
// No native addresses or reference to the other mod are available here.
uint32_t rvas[3];
uint8_t expected[3][20];
std::atomic<unsigned> errors{}, calls{}, skipped{};
constexpr uint64_t marker = first ? 0xaaaa : 0xbbbb;

void Before(NmbCall* call, void*) {
    if (call->post || call->state) ++errors;
    ++calls;
    call->state = marker;
    if constexpr (first) if (call->args[0] == 99) {
        if (call->signature == NMB_I32_I32_I32) NmbSkipWithResult(call,100);
        else NmbSkip(call);
    }
    call->args[0] = first ? call->args[0]+1 : 2*call->args[0];
}
void After(NmbCall* call, void*) {
    if (!call->post || call->state != marker) ++errors;
    if (call->skipped) ++skipped;
    if (call->signature == NMB_VOID_I32) return;
    if (first) call->result += 10;
    else if (call->result > 105) call->result = 105;
}
void Other(NmbCall* call, void*) {
    call->result += first ? 50 : 70;
}
int Init(const NmbApi* api) {
    if (!api || api->version != NMB_ABI_VERSION || !api->begin_group("arithmetic")) return 0;
    for (unsigned i=0; i<3; ++i) {
        const bool scalar = i != 2;
        const NmbDetour d{sizeof(NmbDetour), rvas[i], uint32_t(scalar ? NMB_I32_I32_I32 : NMB_VOID_I32),
            NMB_EDIT_ARGS | NMB_SKIP | (scalar ? unsigned(NMB_EDIT_RESULT) : 0u),
            api->host_info()->executable_sha256, expected[i], sizeof(expected[i]),
            i==0 ? "plus" : i==1 ? "minus" : "record", 0,
            i==1 ? nullptr : Before, i==1 ? Other : After, nullptr};
        if (!api->add_detour(&d)) return 0;
    }
    return api->submit_group(1);
}
const NmbModule module{sizeof(NmbModule),NMB_ABI_VERSION,NMB_ABI_VERSION,0,
    first ? "proof.a" : "proof.b","1",Init};
}
extern "C" __declspec(dllexport) const NmbModule* NativeModDescribe() { return &module; }
extern "C" __declspec(dllexport) void FixtureTarget(unsigned index, uint32_t rva, const uint8_t* bytes) {
    rvas[index] = rva;
    std::memcpy(expected[index],bytes,sizeof(expected[index]));
}
extern "C" __declspec(dllexport) bool Verify(unsigned total, unsigned vetoes) {
    return errors == 0 && calls == total && skipped == vetoes;
}
