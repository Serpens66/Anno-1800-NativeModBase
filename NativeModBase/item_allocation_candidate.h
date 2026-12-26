#pragma once
#include "item_allocation_rewards.h"
#include "region_bounds.h"

namespace nmb::region { class RewardHooks; }

namespace nmb::item_allocation {
// Private startup plan. Reserve the complete resolver, including its
// entry. In the joint plan RewardHooks owns the same interval instead.
class CandidatePlan {
public:
    using Target=decltype(&RewardWeights::adjustment);
    static constexpr Byte original=0,width=1;
private:
    struct Site {unsigned operand;};
    using Code=std::array<Byte,22>;
    static constexpr Code stock{0x48,0x0f,0xbf,0x48,0x18,0x48,0x0f,0xbf,0x40,0x10,
        0x41,0x8b,0x54,0x8c,0x44,0x41,0x03,0x54,0x84,0x64,0x03,0xfa};
    Byte* const base_;
    const bool steam_;
    const unsigned start_;
    const std::array<Site,1> sites_;
    const Target* const cell_;
    const HookRegistry* owner_{};
    bool restored_=true,written_{};
    static constexpr unsigned length=0x974,offset=0x68b;
    bool encode(Code& code) const noexcept {
        if (!region::bounds::WalkCall::validCell(cell_,&RewardWeights::adjustment)) return false;
        // RAX=Item, R12=context. The preceding getter used this same
        // aligned call frame. R9 is reloaded at the original join.
        auto displacement=reinterpret_cast<intptr_t>(cell_)-
            reinterpret_cast<intptr_t>(base_+start_+offset+12);
        if (displacement<INT32_MIN || displacement>INT32_MAX) return false;
        code={0x48,0x8b,0xd0,0x49,0x8b,0xcc,0xff,0x15,0,0,0,0,0x03,0xf8,
              0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90};
        auto relative=static_cast<int32_t>(displacement);
        memcpy(code.data()+8,&relative,4);
        return true;
    }
    bool early() const noexcept {
        uintptr_t cache{};
        return unique_types::read(base_+(steam_?0x62da320:0x62d5050),&cache,sizeof cache) &&
            !cache && unique_types::early(base_,unique_types::layout(steam_));
    }
    bool available(const HookRegistry& registry,bool reserved) const {
        auto first=reinterpret_cast<uintptr_t>(base_+start_);
        auto overlaps=[&](auto r) {return r.begin<first+length && first<r.end;};
        if (registry.rejection()) return false;
        bool found=false;
        for (auto r:registry.reservations()) if (overlaps(r)) {
            if (!reserved || found || r.begin!=first || r.end!=first+length) return false;
            found=true;
        }
        for (auto& hook:registry.hooks()) {
            auto r=guarded_range(hook);
            if (!r || overlaps(*r)) return false;
        }
        return found==reserved;
    }
    void write(Byte state) const noexcept {
        auto code=stock;
        if (state==width && !encode(code)) return;
        memcpy(base_+sites_[0].operand,code.data(),code.size());
    }
    template<class Owner,class SiteType,size_t N>
    friend BOOL region::bounds::applyPages(Owner&,Byte*,const std::array<SiteType,N>&) noexcept;
    friend class nmb::region::RewardHooks;
    // Only the owning hook may normalize the exact installed instruction
    // sequence in its private buffer before hashing the whole resolver.
    bool normalize(Byte* buffer,size_t size) const noexcept {
        Code expected{};
        if (!written_ || !restored_ || size!=length || !encode(expected) ||
            memcmp(buffer+offset,expected.data(),expected.size())) return false;
        memcpy(buffer+offset,stock.data(),stock.size());
        return true;
    }
    static BOOL WINAPI apply(void* context) noexcept {
        auto& self=*static_cast<CandidatePlan*>(context);
        return region::bounds::applyPages(self,self.base_,self.sites_);
    }
public:
    CandidatePlan(Byte* image,bool isSteam,const Target* slot)
        :base_(image),steam_(isSteam),start_(isSteam?0xf6c530:0xf68b90),
         sites_{{{start_+offset}}},cell_(slot) {}
    CandidatePlan(const CandidatePlan&)=delete;
    bool matches(Byte state) const noexcept {
        Byte code[length];
        auto expected=stock;
        if ((state!=original && state!=width) || (state==width && !encode(expected)) ||
            !unique_types::read(base_+start_,code,length) ||
            memcmp(code+offset,expected.data(),expected.size())) return false;
        memcpy(code+offset,stock.data(),stock.size());
        uint64_t hash=14695981039346656037ULL;
        for (auto byte:code) hash=(hash^byte)*1099511628211ULL;
        return hash==(steam_?0xca1964bc7ba6b40bULL:0x4a61c62324aee3afULL);
    }
    bool ready() const noexcept {
        Code code{};
        return !written_ && restored_ && early() && matches(original) && encode(code) &&
            (reinterpret_cast<uintptr_t>(base_+sites_[0].operand)&4095)+code.size()<=4096;
    }
    bool reserve(HookRegistry& registry) {
        if (owner_ || !ready() || !available(registry,false)) return false;
        registry.reserve(base_+start_,0,length);
        owner_=&registry;
        return true;
    }
    MH_STATUS install(const HookRegistry& registry) noexcept {
        if (owner_!=&registry || !available(registry,true) || !ready()) return MH_ERROR_UNSUPPORTED_FUNCTION;
        return installChecked();
    }
private:
    MH_STATUS installChecked() noexcept {
        auto status=NmbStartupEdit(apply,this);
        if (!restored_ || (written_ && (status!=MH_OK || !matches(width)))) return MH_UNKNOWN;
        return status;
    }
};
}
