// Runs the production ABI adapters with controlled original functions. This
// tests boundary contracts, not game behavior or the native removal algorithm.
#include "../blueprint_hooks.cpp"
#include <bit>
#include <cstdio>

namespace {
int failures = 0, targetCalls = 0, strengthCalls = 0, dangerCalls = 0, dispatchCalls = 0;
uint32_t vote = 0, observedFlags = 0;
uint8_t observedActive = 0, observedForce = 0;
uint16_t observedParticipant = 0;
DWORD dangerIncomingError = 0;
bool targetResult = true;
float strengthResult = 7.25f;
void check(bool value, const char* message) {
    std::printf("%s %s\n", value ? "PASS" : "FAIL", message);
    if (!value) ++failures;
}
bool __fastcall TargetOriginal(void*, uint16_t participant) {
    ++targetCalls; observedParticipant = participant;
    SetLastError(0x1234);
    return targetResult;
}
float __fastcall StrengthOriginal(uint32_t, const void*) {
    ++strengthCalls;
    SetLastError(0x1234);
    return strengthResult;
}
void __fastcall DangerOriginal(void*, uint8_t active, uint16_t participant, uint8_t force) {
    dangerIncomingError = GetLastError();
    ++dangerCalls; observedActive = active; observedParticipant = participant; observedForce = force;
    SetLastError(0x1234);
}
uint32_t Dispatch(const char* capability, const void* payload, uint32_t size) noexcept {
    ++dispatchCalls;
    if (!std::strcmp(capability, NMB_CAP_TARGET_ELIGIBILITY)) {
        if (size != sizeof(NmbTargetEligibility)) ++failures;
        observedFlags = static_cast<const NmbTargetEligibility*>(payload)->state_flags;
    } else if (!std::strcmp(capability, NMB_CAP_OBJECT_STRENGTH)) {
        if (size != sizeof(NmbObjectStrength)) ++failures;
        observedFlags = static_cast<const NmbObjectStrength*>(payload)->state_flags;
    } else if (!std::strcmp(capability, NMB_CAP_DANGER_ACTIVATION)) {
        if (size != sizeof(NmbDangerActivation)) ++failures;
        observedFlags = static_cast<const NmbDangerActivation*>(payload)->state_flags;
    } else ++failures;
    SetLastError(0x9876);
    return vote;
}
} // namespace

int main() {
    nmb::originalTarget = TargetOriginal;
    nmb::originalStrength = StrengthOriginal;
    nmb::originalDanger = DangerOriginal;
    nmb::SetBlueprintDispatch(Dispatch);
    std::array<unsigned char, 0x68> object{};
    std::array<unsigned char, 0x10> component{};
    const void* owner = object.data();
    std::memcpy(component.data() + 8, &owner, sizeof owner);
    const uint32_t blueprint = 0x21, nonzeroPadding = 0xffffffff;
    std::memcpy(object.data() + 0x58, &blueprint, sizeof blueprint);
    std::memcpy(object.data() + 0x5c, &nonzeroPadding, sizeof nonzeroPadding);

    nmb::deliveryEnabled.store(false);
    vote = NMB_VOTE_DENY;
    check(nmb::TargetHook(component.data(), 71) && targetCalls == 1 && dispatchCalls == 0,
        "inactive delivery calls original target once without policies");
    check(nmb::StrengthHook(3, object.data()) == strengthResult && strengthCalls == 1 && dispatchCalls == 0,
        "inactive delivery preserves original strength");
    nmb::DangerHook(component.data(), 1, 71, 1);
    check(dangerCalls == 1 && observedActive == 1 && observedParticipant == 71 && observedForce == 1
        && dispatchCalls == 0, "inactive delivery preserves danger input and original call");

    nmb::deliveryEnabled.store(true);
    targetCalls = strengthCalls = dangerCalls = dispatchCalls = 0;
    check(!nmb::TargetHook(component.data(), 72) && targetCalls == 1 && dispatchCalls == 1
        && observedParticipant == 72 && observedFlags == 0x21 && GetLastError() == 0x1234,
        "target denial follows one original call; snapshot reads dword, ignores upper padding, preserves LastError");
    check(nmb::StrengthHook(3, object.data()) == 0.0f && strengthCalls == 1 && dispatchCalls == 2
        && GetLastError() == 0x1234, "strength denial zeroes output after original, preserves LastError");
    SetLastError(0x5a5a);
    nmb::DangerHook(component.data(), 1, 73, 1);
    check(dangerCalls == 1 && dispatchCalls == 3 && observedActive == 0 && observedParticipant == 73
        && observedForce == 1 && dangerIncomingError == 0x5a5a && GetLastError() == 0x1234,
        "danger denial reduces only active, calls original once and restores pre-callback error before original");
    nmb::DangerHook(component.data(), 0, 76, 0);
    check(dangerCalls == 2 && observedActive == 0 && observedParticipant == 76 && observedForce == 0,
        "denying an inactive request still invokes native cleanup");

    vote = NMB_VOTE_NONE;
    nmb::DangerHook(component.data(), 0x7f, 0xffff, 0x42);
    check(dangerCalls == 3 && observedActive == 0x7f && observedParticipant == 0xffff && observedForce == 0x42,
        "no vote preserves exact parameter widths and values");
    targetResult = false;
    check(!nmb::TargetHook(component.data(), 73) && targetCalls == 2,
        "no vote never turns an originally rejected target into an allowed target");
    strengthResult = std::bit_cast<float>(uint32_t{0x80000000});
    check(std::bit_cast<uint32_t>(nmb::StrengthHook(0, object.data())) == 0x80000000 && strengthCalls == 2,
        "no vote preserves original negative-zero bits");

    // Exercise the real loaded-span hash helper independently of native code.
    unsigned char abc[] = {'a', 'b', 'c'};
    const nmb::CheckedSpan span{0, 3, {0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,
        0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,
        0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad}};
    check(nmb::MatchesSpan(abc, span), "loaded-span SHA-256 accepts independently known abc digest");
    abc[0] = 'z';
    check(!nmb::MatchesSpan(abc, span), "loaded-span SHA-256 rejects changed bytes");
    return failures ? 1 : 0;
}
