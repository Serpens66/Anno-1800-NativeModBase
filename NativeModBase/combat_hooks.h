#pragma once
#include "hook_registry.h"
#include "layouts/offsets.h"
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>

namespace nmb {
void ReserveCombatSites(HookRegistry& reserved, unsigned char* base, bool steam);
bool PrepareCombatCapability(const char* id, bool steam, unsigned char* base);
std::span<const HookSpec> CombatHooks(const char* id) noexcept;

using CombatDispatch = uint32_t (*)(const char*, const void*, uint32_t) noexcept;
bool PrepareCombat(bool steam, unsigned char* base);
bool CreateCombatHooks(); /* Creates disabled hooks; host owns activation/rollback. */
void SetCombatDispatch(CombatDispatch dispatch);
void SetIdleSearchDelivery(bool stationary,bool water,bool inlandSearch=false,bool winner=false) noexcept;
std::span<void* const> CombatTargets();

namespace detail {
struct ChainStep { int32_t effect; uint32_t padding; int64_t duration; };
struct ChainEntry {
    ChainStep *begin, *end, *capacity;
    int32_t group; uint32_t groupPadding;
    int32_t index; uint32_t indexPadding;
    int64_t started;
};
struct ChainList { ChainEntry *begin, *end, *capacity; };
using StepDestroy = void (*)(void*);
// Keep the internal ownership-transfer PODs tied to the published field records.
namespace chainOffsets = anno1800::game;
static_assert(sizeof(ChainStep) == 0x10 && offsetof(ChainStep, effect) == chainOffsets::CombatChainStep::effect.offset
    && offsetof(ChainStep, duration) == chainOffsets::CombatChainStep::duration.offset);
static_assert(sizeof(ChainEntry) == 0x30 && offsetof(ChainEntry, begin) == chainOffsets::CombatChainEntry::begin.offset
    && offsetof(ChainEntry, end) == chainOffsets::CombatChainEntry::end.offset
    && offsetof(ChainEntry, capacity) == chainOffsets::CombatChainEntry::capacity.offset
    && offsetof(ChainEntry, group) == chainOffsets::CombatChainEntry::group.offset
    && offsetof(ChainEntry, index) == chainOffsets::CombatChainEntry::index.offset
    && offsetof(ChainEntry, started) == chainOffsets::CombatChainEntry::started.offset);
static_assert(sizeof(ChainList) == 0x18 && offsetof(ChainList, begin) == chainOffsets::CombatChainList::begin.offset
    && offsetof(ChainList, end) == chainOffsets::CombatChainList::end.offset
    && offsetof(ChainList, capacity) == chainOffsets::CombatChainList::capacity.offset);
static_assert(chainOffsets::CombatAttackable::chainsBegin.offset + offsetof(ChainList, end) == chainOffsets::CombatAttackable::chainsEnd.offset
    && chainOffsets::CombatAttackable::chainsBegin.offset + offsetof(ChainList, capacity) == chainOffsets::CombatAttackable::chainsCapacity.offset);

inline bool ContainsChain(const ChainList& list, const ChainEntry* entry) noexcept {
    const auto first = reinterpret_cast<uintptr_t>(list.begin);
    const auto end = reinterpret_cast<uintptr_t>(list.end);
    const auto cap = reinterpret_cast<uintptr_t>(list.capacity);
    const auto at = reinterpret_cast<uintptr_t>(entry);
    return first && first % alignof(ChainEntry) == 0 && first <= end && end <= cap
        && (end - first) % sizeof(ChainEntry) == 0
        && (cap - first) % sizeof(ChainEntry) == 0
        && at >= first && at < end && (at - first) % sizeof(ChainEntry) == 0;
}

/* Mirrors the audited native tick's ownership transfer. The destructor must
   release through the game's allocator and clear the three vector pointers.
   No step data, fake GUID, duration or timestamp is changed. */
inline bool EraseChain(ChainList& list, ChainEntry* entry, StepDestroy destroy) {
    if (!destroy || !ContainsChain(list, entry)) return false;
    const auto end = reinterpret_cast<uintptr_t>(list.end);
    auto dst = reinterpret_cast<uintptr_t>(entry);
    for (auto src = dst + sizeof(ChainEntry); src < end; src += sizeof(ChainEntry), dst += sizeof(ChainEntry)) {
        auto* to = reinterpret_cast<ChainEntry*>(dst);
        auto* from = reinterpret_cast<ChainEntry*>(src);
        destroy(to);
        to->begin = from->begin; to->end = from->end; to->capacity = from->capacity;
        from->begin = from->end = from->capacity = nullptr;
        to->group = from->group; to->index = from->index; to->started = from->started;
    }
    auto* last = reinterpret_cast<ChainEntry*>(end - sizeof(ChainEntry));
    destroy(last);
    list.end = last;
    return true;
}

inline bool AuditedCaller(uintptr_t caller, std::span<const uintptr_t> guards) noexcept {
    for (const auto guard : guards) if (caller == guard && guard) return true;
    return false;
}

template<class Original, class After>
void InvokeAuditedVoid(uintptr_t caller, std::span<const uintptr_t> guards, Original&& original, After&& after) {
    std::forward<Original>(original)();
    if (AuditedCaller(caller, guards)) std::forward<After>(after)();
}

/* Shared by the real wrapper and offline original-count/caller-isolation tests. */
template<class Original, class Gate>
auto InvokeAuditedOriginal(uintptr_t caller, std::span<const uintptr_t> guards, Original&& original, Gate&& gate) {
    auto result = std::forward<Original>(original)();
    if (AuditedCaller(caller, guards)) return std::forward<Gate>(gate)(result);
    return result;
}
} // namespace detail
} // namespace nmb
