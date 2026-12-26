#pragma once
#include "item_allocation_catalog.h"

namespace nmb::item_allocation {
// One frame per initialized diving reward context, not per draw. F69510
// reuses the same stack address after clearing the next row's adjustments.
class RewardWeights final {
    inline static thread_local RewardWeights* top_{};
    friend class DivingRewards;
    RewardWeights* prior_;
    const Byte *context_,*after_;
    std::array<uint32_t,21> extra_{};

    template<class T> static T read(const Byte* src,size_t offset) noexcept {
        T result;
        memcpy(&result,src+offset,sizeof result);
        return result;
    }
public:
    RewardWeights(const Byte* image,bool steamBuild,const Byte* context) noexcept
        :prior_(top_),context_(context),after_(image+(steamBuild?0xf6d0d0:0xf69730)) { top_=this; }
    ~RewardWeights() { top_=prior_; }
    RewardWeights(const RewardWeights&)=delete;

    // The four earlier getter calls belong to another calculation. Keep
    // repeated equipment entries and unsigned DWORD wraparound like ADD.
    template<class Lookup>
    static void collect(const void* caller,const Byte* property,Lookup lookup) {
        auto frame=top_;
        if (!frame || caller!=frame->after_ || !property) return;
        auto rows=lookup(property);
        if (!rows) return;
        for (size_t i=0;i<frame->extra_.size();++i)
            if (auto cell=rows->at(43+i)) frame->extra_[i]+=*cell;
    }

    // Only the diving producer supplies extra adjustments. Other origins
    // still contribute rarity, including the native signed -1 case.
    static uint32_t adjustment(const Byte* context,const Byte* item) noexcept {
        if (!context || !item) return 0;
        const int rarity=read<int16_t>(item,0x18);
        const int index=read<int16_t>(item,0x10);
        uint32_t result=0;
        if (rarity>=-1 && rarity<8) result=read<uint32_t>(context,0x44+4*rarity);
        if (index>=-1 && index<43) result+=read<uint32_t>(context,0x64+4*index);
        else if (index>=43 && index<64) {
            for (auto frame=top_;frame;frame=frame->prior_)
                if (frame->context_==context) return result+frame->extra_[index-43];
        }
        return result;
    }
};

// F69510 can issue several draws for each source row. The notification
// precedes every nonempty row, even when the equipment list is empty.
// The resolver supplies the true context, without reading caller stacks.
class DivingRewards final {
    inline static thread_local DivingRewards* active_{};
    DivingRewards* prior_;
    RewardWeights weights_;
    const Byte *owner_,*rowReturn_,*drawReturn_;
    Catalog<Weights>* catalog_;
    bool collecting_{};
public:
    using Generate=void(*)(uint32_t,const Byte*,const Byte*,Byte*);
    using Notify=void(*)(Byte*,Byte,Byte);
    using Getter=const Byte*(*)(const Byte*);
    struct Sites { unsigned generate,notify,getter,rowReturn,drawReturn; };
    static constexpr Sites profile(bool steamBuild) noexcept {
        return steamBuild?Sites{0xf6ceb0,0x104eef0,0x202d790,0xf6cf94,0xf6d3d7}:
                          Sites{0xf69510,0x104b550,0x2029de0,0xf695f4,0xf69a37};
    }
    DivingRewards(const Byte* image,bool steamBuild,const Byte* owner,Catalog<Weights>* catalog) noexcept
        :prior_(active_),weights_(image,steamBuild,nullptr),owner_(owner),
         rowReturn_(image+profile(steamBuild).rowReturn),drawReturn_(image+profile(steamBuild).drawReturn),
         catalog_(catalog) {
        active_=this;
    }
    ~DivingRewards() {active_=prior_;}
    DivingRewards(const DivingRewards&)=delete;

    static void notified(const void* caller,const Byte* owner) noexcept {
        auto frame=active_;
        if (!frame || caller!=frame->rowReturn_ || !owner || owner!=frame->owner_) return;
        frame->weights_.context_=nullptr;
        frame->weights_.extra_.fill(0);
        frame->collecting_=true;
    }
    static bool equipment(const void* caller,const Byte* property) {
        auto frame=active_;
        if (!frame || !frame->collecting_ || RewardWeights::top_!=&frame->weights_ ||
            caller!=frame->weights_.after_ || !property || !frame->catalog_) return false;
        auto error=GetLastError();
        RewardWeights::collect(caller,property,[frame](const Byte* p){return frame->catalog_->lookup(p);});
        SetLastError(error);
        return true;
    }
    static void resolving(const void* caller,const Byte* context) noexcept {
        auto frame=active_;
        if (!frame || caller!=frame->drawReturn_ || !frame->collecting_ || !context) return;
        frame->collecting_=false;
        frame->weights_.context_=context;
    }
};
}
