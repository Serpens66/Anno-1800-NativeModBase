#pragma once

#include "slot_ore_session.h"
#include "hook_registry.h"
#include "delivery.h"
#include <Windows.h>
#include <intrin.h>
#include <memory>

namespace nmb::slot_ore::capture {
enum class Origin { Other, First, Existing };
struct Selection {
    std::shared_ptr<Session> session;
    Mutation change;
    // Explicit owner and asset evidence from the resolver. A generic
    // setter caller alone cannot distinguish a real edit from setup.
    bool verifiedEdit = false;
};
// Host-only resolver. It must qualify the manager, effective binding and
// current assets. No object address is stored in this transaction.
using Resolve = Selection(*)(void*, Origin, uint32_t, uint32_t, uint8_t) noexcept;
using Change = void(*)(void*, uint32_t, uint32_t, uint8_t);
using Variant = uint32_t(*)(uint32_t, uint32_t);
inline Change originalChange{};
inline Variant originalVariant{};
inline Resolve resolve{};
inline void *existingReturn{}, *firstReturn{}, *writtenReturn{};
inline thread_local Selection* current{};
inline thread_local unsigned depth{};

__declspec(noinline) inline void ChangeHook(void* object, uint32_t guid, uint32_t variation, uint8_t flag) {
    if (!delivery_active() || !resolve) return originalChange(object, guid, variation, flag);
    const auto caller = _ReturnAddress();
    const auto error = GetLastError();
    const auto origin = caller == existingReturn ? Origin::Existing :
        caller == firstReturn ? Origin::First : Origin::Other;
    Selection local{};
    // Even an unrelated nested setter masks its parent until it returns.
    auto* previous = current;
    current = nullptr;
    ++depth;
    struct Restore {
        Selection* previous;
        ~Restore() { current = previous; --depth; }
    } restore{previous};
    if (depth <= 32) local = resolve(object, origin, guid, variation, flag);
    if (local.session && local.change.target && guid &&
        (origin == Origin::Existing || local.change.target == guid)) {
        local.verifiedEdit = local.verifiedEdit && origin == Origin::Other;
        current = &local;
        guid = local.change.target;
    }
    SetLastError(error);
    originalChange(object, guid, variation, flag);
    const auto resultError = GetLastError();
    current = nullptr;
    local.session.reset();
    SetLastError(resultError);
}

__declspec(noinline) inline uint32_t VariantHook(uint32_t oldGuid, uint32_t index) {
    // At this return address the immediately preceding basic block has
    // stored the selected EDX via R12D. No object read or late replay.
    if (_ReturnAddress() == writtenReturn && current && delivery_active()) {
        auto* selection = current;
        current = nullptr;
        const auto error = GetLastError();
        try { selection->session->installed(selection->change, selection->change.target, selection->verifiedEdit); }
        catch (...) { /* Never suppress the original lookup. */ }
        SetLastError(error);
    }
    return originalVariant(oldGuid, index);
}

struct Sites { size_t change, variant, store, first, existing; };
inline constexpr Sites Ubisoft{0xc16310,0xaaef30,0xc16bd7,0x26d480,0x26d6bc};
inline constexpr Sites Steam{0xc19cb0,0xab28d0,0xc1a577,0x270770,0x2709ac};

// Run only after exact file identity verification. No writes or fallback
// scanning. Freeze this single physical owner before enabling either hook.
inline bool Prepare(std::span<unsigned char> image, bool steam, Resolve resolver, HookRegistry& hooks) {
    const auto p = steam ? Steam : Ubisoft;
    auto* base = image.data();
    constexpr unsigned char setter[]{0x44,0x88,0x4c,0x24,0x20,0x44,0x89,0x44,0x24,0x18,0x89,0x54,0x24,0x10};
    constexpr unsigned char helper[]{0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x8b,0xf9,0x8b,0xda};
    constexpr unsigned char block[]{0x44,0x89,0x66,8,0x8b,0x56,0x3c,0x8b,0x9d,0,0x0e,0,0,0x8b,0xcb};
    const auto call = [&](size_t at, size_t to) {
        int32_t rel;
        std::memcpy(&rel, base + at + 1, 4);
        return base[at] == 0xe8 && static_cast<int64_t>(at + 5) + rel == static_cast<int64_t>(to);
    };
    if (!resolver || image.size() < p.store + 20 ||
        std::memcmp(base + p.change, setter, sizeof setter) ||
        std::memcmp(base + p.variant, helper, sizeof helper) ||
        std::memcmp(base + p.store, block, sizeof block) ||
        !call(p.store + sizeof block, p.variant) || !call(p.first, p.change) || !call(p.existing, p.change))
        return false;
    if (!hooks.require({"slot.change", base + p.change, reinterpret_cast<void*>(ChangeHook),
                        reinterpret_cast<void**>(&originalChange)}) ||
        !hooks.require({"slot.variant", base + p.variant, reinterpret_cast<void*>(VariantHook),
                        reinterpret_cast<void**>(&originalVariant)})) return false;
    writtenReturn = base + p.store + 20;
    firstReturn = base + p.first + 5;
    existingReturn = base + p.existing + 5;
    resolve = resolver;
    return true;
}
} // namespace nmb::slot_ore::capture
