#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <span>

namespace nmb::slot_ore {

struct Entry {
    uint64_t object_id;
    uint32_t guid;
};

using OreBySlot = std::map<uint64_t, uint32_t>;

/* Caller supplies a single session's complete allocation ledger and decoded
   rows. The native codec must bound the field before producing the span. */
inline std::optional<OreBySlot> ValidateLoadedRows(
    const OreBySlot& allocated, std::span<const Entry> rows) {
    OreBySlot loaded;
    for (const auto& [id, guid] : rows) {
        if (!id || !guid || !loaded.emplace(id, guid).second) return std::nullopt;
    }
    for (auto it = loaded.begin(); it != loaded.end();) {
        const auto original = allocated.find(it->first);
        if (original == allocated.end() || original->second == it->second)
            it = loaded.erase(it);
        else
            ++it;
    }
    return loaded;
}

/* confirmed contains only live, authoritative slots validated by the native
   adapter. An absent observation is different from confirmation of original.
   Return a candidate without mutating the previous save state. */
inline OreBySlot BuildSnapshot(const OreBySlot& allocated, const OreBySlot& confirmed,
                               const OreBySlot& previous) {
    OreBySlot snapshot;
    for (const auto& [id, original] : allocated) {
        const auto live = confirmed.find(id);
        if (live != confirmed.end()) {
            if (live->second != original) snapshot.emplace(id, live->second);
        } else if (const auto saved = previous.find(id);
                   saved != previous.end() && saved->second != original) {
            snapshot.emplace(id, saved->second);
        }
    }
    return snapshot;
}

/* One native save request must own one value-only snapshot. Session
   generation is supplied by the owning adapter, never inferred from an OID.
   The worker only needs the snapshot and its job's generation. */
struct SessionSaveInput {
    uint64_t generation;
    const OreBySlot& allocated;
    const OreBySlot& confirmed;
    const OreBySlot& previous;
};

using SaveOreBySession = std::map<uint64_t, OreBySlot>;

inline std::optional<SaveOreBySession> BuildSaveSnapshot(
    std::span<const SessionSaveInput> sessions) {
    SaveOreBySession snapshot;
    for (const auto& session : sessions) {
        if (!session.generation || snapshot.contains(session.generation)) return std::nullopt;
        snapshot.emplace(session.generation,
                         BuildSnapshot(session.allocated, session.confirmed, session.previous));
    }
    return snapshot;
}

enum class Materialization { Outside, Initial, ExistingDuringActivation };

/* The caller supplies only validated current GUIDs. Pass the original ledger
   GUID by value so this choice cannot mutate the native quota input. */
inline uint32_t MaterializationGuid(Materialization phase, uint32_t original,
                                    std::optional<uint32_t> saved,
                                    std::optional<uint32_t> live) noexcept {
    switch (phase) {
    case Materialization::Initial: return saved.value_or(original);
    case Materialization::ExistingDuringActivation: return live.value_or(original);
    case Materialization::Outside: return original;
    }
    return original;
}

} // namespace nmb::slot_ore
