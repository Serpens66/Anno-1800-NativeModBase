#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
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
class HookRegistry {
public:
    bool require(const HookSpec& spec) {
        if (frozen_ || failed_) return false;
        const auto address = reinterpret_cast<uintptr_t>(spec.target);
        if (!spec.id || !*spec.id || !spec.target || !spec.detour || !spec.original
            || address < spec.guarded_before || spec.guarded_after > (std::numeric_limits<uintptr_t>::max)()-address) {
            failed_ = true; return false;
        }
        for (const auto& existing : hooks_) {
            if (existing.target == spec.target) {
                if (existing.detour == spec.detour && existing.original == spec.original
                    && existing.guarded_before == spec.guarded_before && existing.guarded_after == spec.guarded_after) return true;
                failed_ = true; return false;
            }
            const auto prior = reinterpret_cast<uintptr_t>(existing.target);
            if (std::strcmp(existing.id,spec.id)==0
                || (address-spec.guarded_before < prior+existing.guarded_after
                    && prior-existing.guarded_before < address+spec.guarded_after)) {
                failed_ = true; return false;
            }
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
    bool valid() const noexcept { return !failed_; }
private:
    std::vector<HookSpec> hooks_;
    bool frozen_=false, failed_=false;
};
} // namespace nmb
