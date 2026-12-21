#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <optional>
#include <vector>

namespace nmb {
/* A physical interception is independent of the number of capabilities or mods
   requesting it. This descriptor never crosses the public consumer ABI. */
struct HookSpec {
    const char* id;
    void* target;
    void* detour;
    void** original;
    size_t guarded_before = 5, guarded_after = 16;
};
struct HookRange {
    uintptr_t begin;
    uintptr_t end;
};

inline std::optional<HookRange> guarded_range(const HookSpec& spec) noexcept {
    const auto address = reinterpret_cast<uintptr_t>(spec.target);
    if (!address || address < spec.guarded_before
        || spec.guarded_after > (std::numeric_limits<uintptr_t>::max)() - address) return std::nullopt;
    return HookRange{address - spec.guarded_before, address + spec.guarded_after};
}

enum class HookRejectionReason {
    invalid_spec, original_slot_in_use, shared_original_slot, duplicate_id, competing_target, overlapping_ranges
};

struct HookRejection {
    HookRejectionReason reason;
    HookSpec requested;
    std::optional<HookSpec> existing;
};

class HookRegistry {
public:
    // Reserve ownership independently of a successful provider preflight.
    void reserve(void* target, size_t before=5, size_t after=16) {
        const HookSpec spec{"reserved",target,nullptr,nullptr,before,after};
        if (const auto range=guarded_range(spec)) reservations_.push_back(*range);
        else reject(HookRejectionReason::invalid_spec,spec);
    }
    const std::vector<HookRange>& reservations() const noexcept { return reservations_; }
    bool require(const HookSpec& spec) {
        if (frozen_ || failed_) return false;
        const auto range = guarded_range(spec);
        if (!spec.id || !*spec.id || !spec.detour || !spec.original || !range)
            return reject(HookRejectionReason::invalid_spec, spec);
        if (*spec.original) return reject(HookRejectionReason::original_slot_in_use, spec);
        for (const auto& existing : hooks_) {
            if (existing.target == spec.target) {
                if (existing.detour == spec.detour && existing.original == spec.original
                    && existing.guarded_before == spec.guarded_before && existing.guarded_after == spec.guarded_after) return true;
                return reject(HookRejectionReason::competing_target, spec, existing);
            }
            if (existing.original == spec.original)
                return reject(HookRejectionReason::shared_original_slot, spec, existing);
            if (std::strcmp(existing.id, spec.id) == 0)
                return reject(HookRejectionReason::duplicate_id, spec, existing);
            const auto prior = *guarded_range(existing); // Validated before insertion.
            if (range->begin < prior.end && prior.begin < range->end)
                return reject(HookRejectionReason::overlapping_ranges, spec, existing);
        }
        hooks_.push_back(spec);
        return true;
    }
    template<class Create> bool create_all(Create create) {
        frozen_ = true;
        if (failed_) return false;
        for (const auto& hook : hooks_) if (!create(hook)) { failed_=true; return false; }
        return true;
    }
    const std::vector<HookSpec>& hooks() const noexcept { return hooks_; }
    const std::optional<HookRejection>& rejection() const noexcept { return rejection_; }
private:
    bool reject(HookRejectionReason reason, const HookSpec& requested,
        std::optional<HookSpec> existing = std::nullopt) noexcept {
        failed_ = true;
        rejection_ = HookRejection{reason, requested, existing};
        return false;
    }

    std::vector<HookRange> reservations_;
    std::vector<HookSpec> hooks_;
    std::optional<HookRejection> rejection_;
    bool frozen_=false, failed_=false;
};
} // namespace nmb
