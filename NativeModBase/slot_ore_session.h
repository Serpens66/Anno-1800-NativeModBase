#pragma once

#include "slot_ore_state.h"
#include "save_data_codec.h"
#include <mutex>

namespace nmb::slot_ore {

// Distinct from the experimental native map group. Bind each choice to
// the original allocation as well as the full OID.
inline constexpr char FieldName[] = "NmbDlcSlotOre";
struct Choice {
    uint32_t original, current;
    bool operator==(const Choice&) const = default;
};
using Choices = std::map<uint64_t, Choice>;
inline constexpr uint32_t Magic = 0x0145524f; // ORE + binary version 1
// Keep the private ORE v1 budget independent of the general SDK store.
inline constexpr size_t MaxOreBytes = 1024 * 1024;
inline constexpr size_t MaxRows = (MaxOreBytes - 8) / 16;

inline std::optional<std::vector<uint8_t>> EncodeChoices(const Choices& rows) {
    if (rows.size() > MaxRows) return std::nullopt;
    std::vector<uint8_t> bytes;
    bytes.reserve(8 + rows.size() * 16);
    save_data::AppendWord(bytes, Magic);
    save_data::AppendWord(bytes, static_cast<uint32_t>(rows.size()));
    for (const auto& [id, value] : rows) {
        if (!id || !value.original || !value.current || value.original == value.current)
            return std::nullopt;
        save_data::AppendWord(bytes, static_cast<uint32_t>(id));
        save_data::AppendWord(bytes, static_cast<uint32_t>(id >> 32));
        save_data::AppendWord(bytes, value.original);
        save_data::AppendWord(bytes, value.current);
    }
    return bytes;
}

inline std::optional<Choices> DecodeChoices(std::span<const uint8_t> input, const OreBySlot& ledger) {
    using save_data::ConsumeWord;
    uint32_t magic, count;
    if (!ConsumeWord(input, magic) || magic != Magic || !ConsumeWord(input, count) ||
        count > MaxRows || input.size() != count * 16ull) return std::nullopt;
    Choices rows;
    uint64_t last = 0;
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t lo, hi, original, current;
        if (!ConsumeWord(input, lo) || !ConsumeWord(input, hi) || !ConsumeWord(input, original) ||
            !ConsumeWord(input, current)) return std::nullopt;
        const uint64_t id = (uint64_t{hi} << 32) | lo;
        if (id <= last || !original || !current || original == current) return std::nullopt;
        last = id;
        const auto row = ledger.find(id);
        if (row != ledger.end() && row->second == original) rows.emplace(id, Choice{original, current});
    }
    return rows;
}

struct Owner {
    uint64_t request, node, generation;
    bool operator==(const Owner&) const = default;
};
struct Binding {
    Owner owner;
    uint64_t oid, incarnation;
};
struct Mutation {
    Binding slot;
    uint32_t target;
};

// One instance per provisional manager lifetime. No game pointers.
class Session {
    enum class Phase { Pending, Active, Retired };
    struct Slot {
        uint64_t incarnation;
        uint32_t original, live;
        uint64_t revision;
        uint32_t earlyEdit = 0;
    };
    const Owner owner_;
    mutable std::mutex guard_;
    Phase phase_ = Phase::Pending;
    bool registryChanging_ = false;
    Choices staged_;
    std::map<uint64_t, Slot> slots_;
    uint64_t next_ = 0;

    Slot* find(const Binding& key) {
        if (phase_ == Phase::Retired || key.owner != owner_ || !key.incarnation) return nullptr;
        auto it = slots_.find(key.oid);
        return it != slots_.end() && it->second.incarnation == key.incarnation ? &it->second : nullptr;
    }
public:
    explicit Session(Owner owner, Choices staged = {}) : owner_(owner), staged_(std::move(staged)) {
        if (!owner.request || !owner.node || !owner.generation) phase_ = Phase::Retired;
    }
    bool publish(Owner success) {
        std::lock_guard lock(guard_);
        if (phase_ != Phase::Pending || registryChanging_ || success != owner_) return false;
        phase_ = Phase::Active;
        return true;
    }
    void retire() {
        std::lock_guard lock(guard_);
        phase_ = Phase::Retired;
        slots_.clear();
        staged_.clear();
    }

    // Keep an incomplete promotion out of save snapshots, including
    // callbacks during destruction. Never hold the mutex across game code.
    bool beginRegistryChange() {
        std::lock_guard lock(guard_);
        if (phase_ == Phase::Retired || registryChanging_) return false;
        registryChanging_ = true;
        return true;
    }
    void endRegistryChange() {
        std::lock_guard lock(guard_);
        registryChanging_ = false;
    }

    // Call only on effective publication. Deferred candidates do not
    // replace the primary owner until promotion.
    Binding bind(uint64_t id) {
        std::lock_guard lock(guard_);
        if (!id || phase_ == Phase::Retired || next_ == UINT64_MAX) return {};
        if (slots_.contains(id)) staged_.erase(id);
        slots_.insert_or_assign(id, Slot{++next_, 0, 0, 0});
        return {owner_, id, next_};
    }
    void unbind(Binding key) {
        std::lock_guard lock(guard_);
        if (!find(key)) return;
        slots_.erase(key.oid);
        staged_.erase(key.oid);
    }

    // Validate the effective destination outside our lock. A nested mutation,
    // rebind or retirement during validation must invalidate this decision.
    template<class Compatible>
    std::optional<Mutation> materialize(Binding key, uint32_t original, bool first,
                                        uint32_t observed, Compatible compatible) {
        std::unique_lock lock(guard_);
        auto* slot = find(key);
        if (registryChanging_ || !slot || !original || !observed) return std::nullopt;
        if (slot->original && (slot->original != original || first)) return std::nullopt;
        slot->original = original;
        uint32_t candidate = original;
        // A confirmed edit can precede this manager's first replay. A raw
        // GUID on a map object is never sufficient evidence of such an edit.
        const bool early = !first && slot->earlyEdit;
        if (early && slot->earlyEdit != observed) {
            // A newer unobserved write invalidates both prior sources.
            slot->earlyEdit = 0;
            staged_.erase(key.oid);
            return std::nullopt;
        }
        if (first) {
            staged_.erase(key.oid);
            slot->earlyEdit = 0;
        } else if (early) {
            candidate = observed;
        } else if (slot->live) {
            if (slot->live != observed) return std::nullopt;
            candidate = observed;
        } else if (auto row = staged_.find(key.oid);
                   row != staged_.end() && row->second.original == original) {
            candidate = row->second.current;
        }
        const auto revision = ++slot->revision;
        lock.unlock();
        const bool valid = candidate == original || compatible(candidate);
        lock.lock();
        slot = find(key);
        if (registryChanging_ || !slot || slot->revision != revision) return std::nullopt;
        if (early) {
            // The earlier store already happened. An equal-GUID replay may
            // return without a second write, so it cannot confirm this later.
            if (valid) slot->live = candidate;
            staged_.erase(key.oid);
        }
        slot->earlyEdit = 0;
        return Mutation{key, valid ? candidate : original};
    }

    // Supply a validated slot at the first post-store call, before listeners.
    // Equal-GUID realization requires independent confirmation of readiness.
    // Never reapply the target on setter return.
    bool installed(Mutation change, uint32_t actual, bool verifiedEdit = false) {
        std::lock_guard lock(guard_);
        auto* slot = find(change.slot);
        if (registryChanging_ || !slot || !actual || actual != change.target) return false;
        if (!slot->original) {
            if (!verifiedEdit) return false;
            ++slot->revision;
            slot->earlyEdit = actual;
            return true;
        }
        ++slot->revision;
        slot->earlyEdit = 0;
        slot->live = actual;
        staged_.erase(change.slot.oid);
        return true;
    }

    // Freeze at admission. Join to the actual emitted allocation map
    // later, on the worker, without retaining live objects.
    std::optional<Choices> freeze(Owner owner) const {
        std::lock_guard lock(guard_);
        if (phase_ != Phase::Active || registryChanging_ || owner != owner_) return std::nullopt;
        Choices result = staged_;
        for (const auto& [id, slot] : slots_) {
            // An unjoined edit must never export an older staged decision.
            if (slot.earlyEdit) return std::nullopt;
            if (slot.live && slot.live != slot.original)
                result.insert_or_assign(id, Choice{slot.original, slot.live});
        }
        return result;
    }

    std::optional<Choices> snapshot(Owner owner, const OreBySlot& ledger) const {
        auto result = freeze(owner);
        if (result) std::erase_if(*result, [&](const auto& item) {
            const auto row = ledger.find(item.first);
            return row == ledger.end() || row->second != item.second.original;
        });
        return result;
    }
};
} // namespace nmb::slot_ore
