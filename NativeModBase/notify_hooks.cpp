#include "notify_hooks.h"
#include "notify_api.h"
#include "module_api.h"
#include "delivery.h"
#include <Windows.h>
#include <MinHook.h>
#include <intrin.h>

namespace nmb {
namespace {
using Consume = void (*)(const unsigned char*);
using CompareJump = bool (*)(const void*, const void*);
Consume consumeOriginal = nullptr;
CompareJump compareOriginal = nullptr;
NotifyDispatch dispatch = nullptr;
std::array<void*, 2> targets{};
uintptr_t comparisonCaller = 0;
bool prepared = false;
std::array<HookSpec,2> hookSpecs{};
struct Scope {
    uint32_t guid = 0;
    uint64_t object = 0;
    uint16_t recipient = 0;
};
thread_local Scope incoming;

/* Both direct and queued delivery converge here. Scope lives only around the
   synchronous consumer, so no OID/cooldown survives a save or world change. */
__declspec(noinline) void ConsumeHook(const unsigned char* payload) {
    if (!delivery_active()) { consumeOriginal(payload); return; }
    const auto error = GetLastError();
    const auto previous = incoming;
    incoming = {};
    if (payload) {
        std::memcpy(&incoming.guid, payload + anno1800::game::AttackNotificationPayload::guid.offset, sizeof incoming.guid);
        if (notify_detail::IsAttack(incoming.guid)) {
            std::memcpy(&incoming.object, payload + anno1800::game::AttackNotificationPayload::object.offset, sizeof incoming.object);
            std::memcpy(&incoming.recipient, payload + anno1800::game::AttackNotificationPayload::recipient.offset, sizeof incoming.recipient);
        }
    }
    struct Restore { Scope previous; ~Restore() { incoming = previous; } } restore{previous};
    SetLastError(error);
    consumeOriginal(payload);
}

__declspec(noinline) bool CompareHook(const void* left, const void* right) {
    if (!delivery_active()) return compareOriginal(left, right);
    const auto caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
    const auto error = GetLastError();
    if (caller == comparisonCaller && left && right && notify_detail::IsAttack(incoming.guid)) {
        const auto first = notify_detail::ReadTarget(left);
        const auto second = notify_detail::ReadTarget(right);
        if (notify_detail::CanNormalize(incoming.guid, incoming.object, first, second)) {
            const NmbMovingNotificationTarget payload{sizeof payload, incoming.guid, incoming.object,
                first.session, incoming.recipient, 0};
            const auto vote = dispatch ? dispatch(NMB_CAP_MOVING_NOTIFICATION_TARGET, &payload, sizeof payload) : 0;
            if (vote & NMB_VOTE_DENY) {
                alignas(8) const auto view = notify_detail::PositionView(right, first);
                SetLastError(error);
                return compareOriginal(left, view.data());
            }
        }
    }
    SetLastError(error);
    return compareOriginal(left, right);
}

struct Profile { size_t consume, compare, compareBody, comparisonCall; };
constexpr Profile ubisoft{0x96b5c0,0xb9a570,0x6a53370,0xb9ff22};
constexpr Profile steamProfile{0x96ef10,0xb9df10,0xf516540,0xba38c2};
template<size_t N>
bool Check(const unsigned char* base, size_t rva, const unsigned char (&bytes)[N]) noexcept {
    return std::memcmp(base + rva, bytes, N) == 0;
}
bool BranchTo(const unsigned char* base, size_t rva, unsigned char opcode, size_t target) noexcept {
    if (base[rva] != opcode) return false;
    int32_t displacement = 0;
    std::memcpy(&displacement, base + rva + 1, sizeof displacement);
    return static_cast<int64_t>(rva) + 5 + displacement == static_cast<int64_t>(target);
}
} // namespace

void ReserveNotifySites(HookRegistry& reserved, unsigned char* base, bool steam) {
    const auto& p = steam ? steamProfile : ubisoft;
    reserved.reserve(base + p.consume);
    reserved.reserve(base + p.compare);
}

bool PrepareNotify(bool steam, unsigned char* base) noexcept {
    prepared = false;
    targets.fill(nullptr);
    if (!base) return false;
    const auto& p = steam ? steamProfile : ubisoft;
    static constexpr unsigned char consumerBytes[]{0x40,0x53,0x56,0x57,0x48,0x83,0xec,0x40,0x48,0x8b,0xf9};
    static constexpr unsigned char compareBodyBytes[]{0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x80,0x79,0x44,0x00};
    static constexpr unsigned char callContext[]{0x48,0x8d,0x97,0x08,0x01,0x00,0x00,0x48,0x8d,0x8b,0x08,0x01,0x00,0x00};
    if (!Check(base,p.consume,consumerBytes) || !Check(base,p.compareBody,compareBodyBytes)
        || !Check(base,p.comparisonCall-14,callContext)
        || !BranchTo(base,p.comparisonCall,0xe8,p.compare)
        || !BranchTo(base,p.compare,0xe9,p.compareBody)) return false;
    targets = {base+p.consume, base+p.compare};
    comparisonCaller = reinterpret_cast<uintptr_t>(base+p.comparisonCall+5);
    hookSpecs={HookSpec{"notification.consume",targets[0],reinterpret_cast<void*>(&ConsumeHook),reinterpret_cast<void**>(&consumeOriginal)},
        HookSpec{"notification.jump-compare",targets[1],reinterpret_cast<void*>(&CompareHook),reinterpret_cast<void**>(&compareOriginal)}};
    prepared = true;
    return true;
}
bool CreateNotifyHooks() noexcept {
    if (!prepared) return false;
    if (MH_CreateHook(targets[0], reinterpret_cast<void*>(&ConsumeHook), reinterpret_cast<void**>(&consumeOriginal)) != MH_OK) return false;
    return MH_CreateHook(targets[1], reinterpret_cast<void*>(&CompareHook), reinterpret_cast<void**>(&compareOriginal)) == MH_OK;
}
std::span<const HookSpec> NotifyHooks() noexcept { return prepared ? std::span<const HookSpec>(hookSpecs) : std::span<const HookSpec>{}; }
std::span<void* const> NotifyTargets() noexcept { return prepared ? std::span<void* const>(targets) : std::span<void* const>{}; }
void SetNotifyDispatch(NotifyDispatch callback) noexcept { dispatch = callback; }
} // namespace nmb
