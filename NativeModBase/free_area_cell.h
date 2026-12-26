#pragma once
#include "region_bounds.h"
#include "free_area_access.h"
#include "item_allocation_hook_check.h"
#include <atomic>
#include <optional>


namespace nmb::free_area {
// One checked call in the private recalculation experiment. The extra
// argument is the actual pointer used by the following row lookup.
class CellPlan {
    using Byte=unique_types::Byte;
public:
    using Target=Byte(*)(void*,int,int,const Byte*);
    using Source=std::shared_ptr<Trees::Pass>(*)() noexcept;
private:
    struct Site { unsigned start,operand; uint64_t stamp; };
    static constexpr unsigned size=0x1740;
    using Code=std::array<Byte,20>;
    const std::array<Site,1> sites_;
    Byte* const base_;
    const bool steam_;
    const Target* const cell_;
    inline static TreeAccess::Calculate calculate_{};
    using Guard=item_allocation::HookCheck;
    std::optional<HookPatch> patch_;
    inline static std::atomic<Source> source_{};
    inline static Byte* image_{};
    inline static bool profileSteam_{};
    inline static Byte (*lookup_)(void*,int,int){};
    const Source provider_;
    static void invoke(void* receiver,Byte preview,float* factor,int* count,int bonus,void* exclusions) {
        auto error=GetLastError();
        auto source=source_.load(std::memory_order_acquire);
        auto pass=source?source():nullptr;
        if(pass && (!pass->names() || pass->names()->image()!=image_ ||
                    pass->names()->steam()!=profileSteam_)) pass.reset();
        SetLastError(error);
        TreeAccess::recalculate(pass.get(),calculate_,receiver,preview,factor,count,bonus,exclusions);
        error=GetLastError();
        pass.reset();
        SetLastError(error);
    }
    HookSpec entry() const noexcept {
        return {"FreeAreaType.Recalculate",base_+sites_[0].start,reinterpret_cast<void*>(invoke),
                reinterpret_cast<void**>(&calculate_),5,size};
    }
    const HookRegistry* owner_{};
    bool written_{},restored_=true;
    bool early() const noexcept {
        uintptr_t cache{};
        return unique_types::early(base_,unique_types::layout(steam_)) &&
            unique_types::read(base_+(steam_?0x62da320:0x62d5050),&cache,8) && !cache;
    }
    bool encode(bool enabled,Code& code) const noexcept {
        auto pc=reinterpret_cast<intptr_t>(base_+sites_[0].operand);
        if((pc&4095)+code.size()>4096) return false;
        if(!enabled) {
            code={0xe8,0,0,0,0,0x0f,0xb6,0xc0,0x33,0xc9,0x0f,0xb7,0xd1,0x83,0xf8,0x13,0x66,0x0f,0x46,0xd0};
            int32_t delta=(steam_?0x402460:0x3ff0e0)-int32_t(sites_[0].operand+5);
            memcpy(code.data()+1,&delta,4);
            return true;
        }
        auto distance=reinterpret_cast<intptr_t>(cell_)-(pc+10);
        if(distance<INT32_MIN || distance>INT32_MAX) return false;
        // mov r9,[rbp+70h] / call [rip+disp32] / movzx edx,al / xor ecx,ecx.
        // EAX is cleared by the next original instruction.
        code={0x4c,0x8b,0x4d,0x70,0xff,0x15,0,0,0,0,0x0f,0xb6,0xd0,0x33,0xc9,0x0f,0x1f,0x44,0,0};
        auto delta=static_cast<int32_t>(distance);
        memcpy(code.data()+6,&delta,4);
        return true;
    }
    bool available(const HookRegistry& registry,bool reserved) const {
        if(registry.rejection()) return false;
        auto own=entry();
        auto range=guarded_range(own);
        if(!range) return false;
        auto overlaps=[&](auto r){return r.begin<range->end && range->begin<r.end;};
        bool found=false;
        for(auto r:registry.reservations()) if(overlaps(r)) return false;
        for(auto& hook:registry.hooks()) {
            auto r=guarded_range(hook);
            if(!r) return false;
            if(!overlaps(*r)) continue;
            if(!reserved || found || hook.target!=own.target || hook.detour!=own.detour ||
               hook.original!=own.original || r->begin!=range->begin || r->end!=range->end) return false;
            found=true;
        }
        return found==reserved;
    }
    void write(bool enabled) const noexcept {
        Code op{};
        if(encode(enabled,op)) memcpy(base_+sites_[0].operand,op.data(),op.size());
    }
    static constexpr bool original=false,width=true;
    template<class Owner,class S,size_t N>
    friend BOOL region::bounds::applyPages(Owner&,Byte*,const std::array<S,N>&) noexcept;
    static BOOL WINAPI apply(void* context) noexcept {
        auto& self=*static_cast<CellPlan*>(context);
        return region::bounds::applyPages(self,self.base_,self.sites_);
    }
public:
    static Byte readCell(void* grid,int x,int y,const Byte* view) {
        return TreeAccess::cell(lookup_(grid,x,y),view);
    }
    CellPlan(Byte* image,bool steam,const Target* slot,Source provider)
        :sites_{steam?Site{0xd5ca40,0xd5d8e4,0xb1424f636b982a81ULL}:
                      Site{0xd590a0,0xd59f44,0x193e9960fd53aba0ULL}},
         base_(image),steam_(steam),cell_(slot),provider_(provider) {}
    CellPlan(const CellPlan&)=delete;
    bool matches(bool enabled) const noexcept {
        auto& s=sites_[0];
        Byte bytes[size];
        Code expected{},native{};
        if(!base_ || !encode(enabled,expected) || !encode(false,native) ||
           (enabled && !region::bounds::WalkCall::validCell(cell_,readCell)) ||
           !unique_types::read(base_+s.start,bytes,size)) return false;
        // The first two instructions span seven bytes. Normalize only our
        // verified five-byte jump, including its relay and trampoline check.
        if(patch_ && !Guard::verifyPatch(*patch_,bytes,true,Guard::Entry::Seven)) return false;
        auto where=bytes+(s.operand-s.start);
        if(memcmp(where,expected.data(),expected.size())) return false;
        memcpy(where,native.data(),native.size());
        uint64_t hash=14695981039346656037ULL;
        for(auto b:bytes) hash=(hash^b)*1099511628211ULL;
        return hash==s.stamp;
    }
    bool ready() const noexcept {
        Code op{};
        return provider_ && !written_ && restored_ && matches(false) && early() &&
            region::bounds::WalkCall::validCell(cell_,readCell) && encode(true,op);
    }
    // The preceding five bytes belong to the recalculation jump table.
    // The pinned MinHook decoder consumes this full five-byte MOV first,
    // so the adjacent counter never needs a patch above its entry.
    static bool requireCount(HookRegistry& registry,Byte* image,bool steam,
                             TreeAccess::Count detour,TreeAccess::Count& originalCount) {
        if(!TreeAccess::countSites(image,steam)) return false;
        auto target=image+(steam?0xd5e180:0xd5a7e0);
        Byte prefix[14]{};
        if(!unique_types::read(target,prefix,sizeof prefix) ||
           memcmp(prefix,"\x48\x89\x74\x24\x18\x57\x41\x56\x41\x57\x48\x83\xec\x40",14)) return false;
        return registry.require({"FreeAreaType.Count",target,reinterpret_cast<void*>(detour),
            reinterpret_cast<void**>(&originalCount),0,0x24c});
    }
    // Stage both copies before publication. Only the final registry can
    // authorize the startup edit, never a temporary preflight copy.
    bool stage(HookRegistry& registry,HookRegistry& pending,HookRegistry& claims) {
        if(owner_ || !ready() || !available(pending,false) || !available(claims,false) ||
           !pending.require(entry()) || !claims.require(entry())) return false;
        owner_=&registry;
        return true;
    }
    bool reserve(HookRegistry& registry) {
        if(owner_ || !ready() || !available(registry,false)) return false;
        // A single owner guards the prologue and the full edited interval.
        if(!registry.require(entry())) return false;
        owner_=&registry;
        return true;
    }
    MH_STATUS install(const HookRegistry& registry) noexcept {
        if(owner_!=&registry || !calculate_ || !available(registry,true) || written_ || !restored_)
            return MH_ERROR_UNSUPPORTED_FUNCTION;
        // Fetch metadata outside the backend lock held by NmbStartupEdit.
        HookPatch patch{entry()};
        if(!NmbMinHookGetPatch(patch.spec.target,&patch.address,patch.expected.data(),
                               patch.expected.size(),&patch.size)) return MH_ERROR_UNSUPPORTED_FUNCTION;
        patch_=patch;
        if(!ready()) {
            patch_.reset();
            return MH_ERROR_UNSUPPORTED_FUNCTION;
        }
        // A failed protection restore may still leave the call reachable.
        // Keep the stock lookup available even when no extension is published.
        lookup_=reinterpret_cast<decltype(lookup_)>(base_+(steam_?0x402460:0x3ff0e0));
        auto status=NmbStartupEdit(apply,this);
        if(!restored_ || (written_ && (status!=MH_OK || !matches(true)))) return MH_UNKNOWN;
        if(status==MH_OK) {
            image_=base_;
            profileSteam_=steam_;
            source_.store(provider_,std::memory_order_release);
        }
        return status;
    }
};
}
