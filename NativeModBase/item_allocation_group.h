#pragma once
#include "item_allocation_text_hooks.h"
#include "region_reward_hooks.h"

namespace nmb::item_allocation {
// The resolver entry owns its candidate edit. No regional pool or Region
// property hook is needed for allocation weights.
template<TextState& State>
class AllocationGroup {
    using Routing=TextRouting<State>;
    using Icons=region::bounds::WalkCall::Target;
    using Adjustment=CandidatePlan::Target;
    struct Release {
        void operator()(void* slot) const noexcept {VirtualFree(slot,0,MEM_RELEASE);}
    };
    template<class T> using Cell=std::unique_ptr<T,Release>;
    template<class T> static Cell<T> makeCell(Byte* image,T fn) noexcept {
        Cell<T> slot(static_cast<T*>(enum_storage::allocate(image,sizeof(T))));
        if(!slot) return {};
        *slot=fn;
        DWORD old{};
        if(!VirtualProtect(slot.get(),sizeof(T),PAGE_READONLY,&old)) return {};
        return slot;
    }
    Cell<Icons> icons_;
    Cell<Adjustment> weight_;
    std::optional<DisplayPlan> display_;
    std::optional<region::RewardHooks> reward_;
    inline static region::RewardHooks::Resolver original_{};
    void* resolver_{};
    static void resolve(Byte* context,uint32_t guid,Byte a,Byte b,Byte c,Byte d,Byte e,Byte f) {
        DivingRewards::resolving(_ReturnAddress(),context);
        original_(context,guid,a,b,c,d,e,f);
    }
public:
    bool owns(const void* target) const noexcept {return target && target==resolver_;}
    bool stage(HookRegistry& hooks,HookRegistry& claims,Byte* image,bool steamProfile) {
        if(!image || !State.routes || State.configEntry || reward_ || &hooks==&claims ||
           hooks.rejection() || claims.rejection()) return false;
        icons_=makeCell(image,Routing::icons);
        weight_=makeCell(image,RewardWeights::adjustment);
        if(!icons_ || !weight_) return false;
        auto& display=display_.emplace(image,steamProfile,region::bounds::WalkCall{icons_.get(),Routing::icons});
        auto& reward=reward_.emplace(image,steamProfile,resolve,original_,*weight_);
        // The plans retain the address of hooks, so stage against that
        // registry and restore the caller's copy on any preflight failure.
        if(!display.available(claims,false) || !display.reserve(hooks) || !reward.prepare(hooks)) return false;
        const auto& spec=hooks.hooks().back();
        if(spec.original!=reinterpret_cast<void**>(&original_)) return false;
        const auto range=*guarded_range(spec);
        for(auto prior:claims.reservations())
            if(prior.begin<range.end && range.begin<prior.end) return false;
        if(!claims.require(spec)) return false;
        for(auto& site:steamProfile?displaySteam:displayUbisoft)
            claims.reserve(image+site.start,0,site.end-site.start);
        if(claims.rejection() || !Routing::bindIcons(image,steamProfile)) return false;
        resolver_=spec.target;
        return true;
    }
    MH_STATUS adjust(const HookRegistry& hooks) {
        if(!reward_ || !weight_ || !display_->available(hooks,true) || !display_->ready())
            return MH_ERROR_UNSUPPORTED_FUNCTION;
        // A failed protection restore may still leave the call reachable.
        weight_.release();
        return reward_->installAdjustment(hooks);
    }
    MH_STATUS install(const HookRegistry& hooks) {
        if(!reward_ || !icons_ || !reward_->publish(&hooks)) return MH_ERROR_UNSUPPORTED_FUNCTION;
        icons_.release();
        return display_->install(hooks);
    }
    bool enabled(const HookRegistry& hooks) const {
        return reward_ && reward_->intact() && display_->available(hooks,true) &&
               display_->matches(DisplayPlan::width);
    }
};
}
