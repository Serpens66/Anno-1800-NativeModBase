#pragma once
#include "region_pool_catalog.h"
#include <utility>

namespace nmb::region {
// The property getter has many other callers. Only the single visitor
// selector call may see an interior pointer instead of the native object.
class SpecialistSelection final {
    using Byte=unsigned char;
    inline static thread_local SpecialistSelection* top_{};
    SpecialistSelection* prior_;
    const SpecialistCatalog* catalog_;
    const Byte* property_{};
    SpecialistCatalog::Lease pinned_;
    uint64_t ticket_{};
    bool visited_{},rejected_{};

    explicit SpecialistSelection(const SpecialistCatalog* catalog)
        :prior_(top_),catalog_(catalog) {top_=this;}
    SpecialistSelection(const SpecialistSelection&)=delete;
    ~SpecialistSelection(){top_=prior_;}
public:
    struct Sites { unsigned selector,getter,after; };
    static constexpr Sites ubisoft{0x1005420,0x20120e0,0x100545b};
    static constexpr Sites steam{0x1008dc0,0x2015a90,0x1008dfb};

    static bool active() noexcept { return top_!=nullptr; }

    // Only for the active extension. The ordinary getter must run first.
    // Missing projection takes the original null-property exit before
    // the unchecked signed Region index. Never retry with the eight rows.
    static const void* property(const void* caller,const void* after,const void* native) {
        if (caller!=after) return native;
        auto frame=top_;
        if (!frame || !frame->catalog_) return nullptr;
        if (frame->visited_) {
            frame->rejected_=true;
            return nullptr;
        }
        frame->visited_=true;
        if (!native) return nullptr;
        auto error=GetLastError();
        frame->property_=static_cast<const Byte*>(native);
        frame->pinned_=frame->catalog_->pin(frame->property_,&frame->ticket_);
        SetLastError(error);
        return frame->pinned_?frame->pinned_->forSelector():nullptr;
    }

    // Caller holds the catalog alive across this call. Retire before
    // destruction and close a superseded generation before making it reusable.
    template<class Invoke>
    static uint32_t select(const SpecialistCatalog* catalog,Invoke invoke) {
        uint32_t result{};
        DWORD error{};
        {
            SpecialistSelection frame(catalog);
            result=invoke();
            error=GetLastError();
            // A reentrant reload may have replaced this address, even with
            // another clone sharing the very same immutable list storage.
            if (frame.rejected_ || !frame.pinned_ ||
                !catalog->current(frame.property_,frame.ticket_)) result=0;
        }
        SetLastError(error);
        return result;
    }
};

// Keep overlapping asset passes distinct. A generation under construction
// is handed to the adapter only when its required properties are ready.
class SpecialistVisitors final {
    using Catalog=std::shared_ptr<SpecialistCatalog>;
    std::mutex mutex_;
    Catalog active_;
    uint64_t generation_{};
public:
    bool replace(uint64_t generation,Catalog next,const unsigned char* property) {
        Catalog previous;
        {
            std::lock_guard lock(mutex_);
            if (!generation || generation<=generation_ || bool(next)!=bool(property) ||
                (next && !next->claim(property))) return false;
            previous=std::exchange(active_,std::move(next));
            generation_=generation;
        }
        if (previous) previous->close();
        return true;
    }
    template<class Invoke>
    uint32_t select(Invoke invoke) {
        auto error=GetLastError();
        uint32_t result{};
        {
            Catalog pinned;
            uint64_t generation;
            {
                std::lock_guard lock(mutex_);
                pinned=active_;
                generation=generation_;
            }
            SetLastError(error);
            result=SpecialistSelection::select(pinned.get(),invoke);
            error=GetLastError();
            std::lock_guard lock(mutex_);
            if (generation!=generation_) result=0;
        }
        SetLastError(error);
        return result;
    }
};
}
