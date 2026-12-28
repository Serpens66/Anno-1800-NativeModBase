#pragma once
#include "region_building_readers.h"
#include <atomic>

namespace nmb::region::buildings {
struct LifetimeSites { uint32_t clearRegistry,destroyCache; };
inline constexpr LifetimeSites lifetimeUbisoft{0x2033790,0x2037450};
inline constexpr LifetimeSites lifetimeSteam{0x2037140,0x203ae00};
using Change=void(*)(void*);

// Reset callbacks on different registries can overlap. Builds and inline
// searches still require a stable native pass, separate from those resets.
class Lifetime {
    bounds::SearchWindow& window_;
    const unsigned char* image_;
    const Layout& profile_;
    const void* cache_{};
    const void* registry_{};
    uint64_t revision_{};
    struct Pending {
        uint64_t receipt{},version{};
        uint32_t eligible{};
    } pending_;
    SRWLOCK sourcesLock_=SRWLOCK_INIT;
    Pending pending() noexcept {
        AcquireSRWLockShared(&sourcesLock_);
        auto copy=pending_;
        ReleaseSRWLockShared(&sourcesLock_);
        return copy;
    }
    SRWLOCK resetLock_=SRWLOCK_INIT;
    std::atomic<unsigned> teardown_{};
    unsigned building_{};
    struct Scope {
        unsigned& depth;
        explicit Scope(unsigned& value):depth(value) {++depth;}
        ~Scope() {--depth;}
    };
    const void* cell(uint32_t offset) const noexcept {
        const void* result{};
        memcpy(&result,image_+offset,sizeof result);
        return result;
    }
    std::unique_ptr<const Snapshot> retire() noexcept {
        ++revision_;
        cache_=registry_=nullptr;
        return window_.detach();
    }
    void reset(void* receiver,Change original,bool isRegistry) {
        const auto incoming=GetLastError();
        std::unique_ptr<const Snapshot> old;
        AcquireSRWLockExclusive(&resetLock_);
        // The replacement can enter first and erase the previous identity.
        // Count every overlapping reset until that group has drained.
        const bool relevant=teardown_.load()!=0 || receiver==(isRegistry?registry_:cache_) ||
            receiver==cell(isRegistry?profile_.registry:profile_.cache);
        if (relevant) {
            ++teardown_;
            old=retire();
        }
        ReleaseSRWLockExclusive(&resetLock_);
        // The observed replacement resets while the old destructor is
        // still running. Neither the allocator nor Vanilla runs locked.
        struct Drain {
            std::atomic<unsigned>* active;
            ~Drain() {if (active) --*active;}
        } drain{relevant?&teardown_:nullptr};
        old.reset();
        SetLastError(incoming);
        original(receiver);
    }
public:
    Lifetime(bounds::SearchWindow& window,const unsigned char* image,const Layout& profile)
        :window_(window),image_(image),profile_(profile) {}
    Lifetime(const Lifetime&)=delete;
    ~Lifetime() {retire();}

    // Loader notifications stage the next pass only. The current native
    // registry still owns live filters and inline readers have no lock.
    void sources(uint64_t receipt,uint32_t eligible) noexcept {
        const auto error=GetLastError();
        AcquireSRWLockExclusive(&sourcesLock_);
        if (receipt!=pending_.receipt || eligible!=pending_.eligible)
            pending_={receipt,pending_.version+1,eligible};
        ReleaseSRWLockExclusive(&sourcesLock_);
        SetLastError(error);
    }
    void beforeRegistryClear(const void* registry) noexcept {
        if (registry && registry==registry_) retire();
    }
    void beforeCacheDestroy(const void* cache) noexcept {
        if (cache && cache==cache_) retire();
    }
    void clearRegistry(void* registry,Change original) {
        reset(registry,original,true);
    }
    void destroyCache(void* cache,Change original) {
        reset(cache,original,false);
    }
    void rebuild(void* cache,Change original,bool fixed=false) {
        if (!cache || teardown_ || building_) {
            original(cache);
            return;
        }
        const auto incoming=GetLastError();
        if (cache!=cell(profile_.cache)) {
            // A late rebuild of the previous manager can still free the
            // eight arrays borrowed by our window after a global swap.
            beforeCacheDestroy(cache);
            SetLastError(incoming);
            original(cache);
            return;
        }
        retire();
        cache_=cache;
        registry_=cell(profile_.registry);
        const auto revision=revision_;
        const auto pass=pending();
        SetLastError(incoming);
        // A nested native build may replace the same vectors again.
        // Wait until the outermost native writer finishes before reading.
        {
            Scope scope(building_);
            original(cache);
        }
        const auto outgoing=GetLastError();
        // A registry or cache teardown cancels this build even on address reuse.
        if (revision==revision_ && registry_ && cache_==cell(profile_.cache) &&
            registry_==cell(profile_.registry)) {
            // Seal this pass at native build completion. Later notices
            // belong to the next build, even during property enumeration.
            const bool confirmed=pass.receipt && pass.version==pending().version;
            window_.refresh(image_,profile_,{cache_,registry_,revision,confirmed?pass.eligible:0u},fixed);
        }
        SetLastError(outgoing);
    }
};
}
