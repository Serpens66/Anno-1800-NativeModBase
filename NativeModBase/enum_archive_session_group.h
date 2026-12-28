#pragma once
#include "enum_archive_session_hooks.h"
#include "free_area_archive_hooks.h"
#include "item_allocation_hook_check.h"

namespace nmb::enum_archive::live::sessions {
// Keep the session callbacks under the same
// exclusive demand as the loader and the world archive.
class StartupGroup {
    using Guard=item_allocation::HookCheck;
    Byte* base_{};
    bool steam_{};
#if defined(NMB_ENUM_TREES) || defined(NMB_ENUM_TREE_TRIAL)
    static constexpr bool trees=true;
#else
    static constexpr bool trees=false;
#endif
    std::array<HookSpec,std::size(targets)+(trees?std::size(tree::targets):0)> specs_{};
    const HookRegistry* owner_{};
    template<class Check>
    bool ranges(Check check) const {
        auto slot=[&](size_t rva,size_t length){return check(base_+rva,length);};
        if constexpr (trees) {
            if (!slot((steam_?0x50e98a8:0x50e6218)+0xa8,8) ||
                !slot((steam_?0x89162d:0x88dcdd)-6,6) || !slot((steam_?0x91a4b7:0x916b67)-6,6) ||
                !slot(steam_?0x8d380b:0x8cfebb,5) || !slot(steam_?0x8d3669:0x8cfd19,5) ||
                !slot(steam_?0x8d3858:0x8cff08,5)) return false;
        }
#ifdef NMB_FIXED_REGION_TRIAL
        if (!slot(steam_?0x148f7a0:0x148bde0,10)) return false;
#endif
        for (auto& edge:edges) if (!slot(edge[steam_],5)) return false;
        for (auto v:{steam_?0x50eb2f0:0x50e7c60,steam_?0x50ecba8:0x50e9518})
            if (!slot(v+0xa8,8) || !slot(v+0x108,8)) return false;
        const auto tasks=steam_?0x50515d0:0x504e550;
        return slot(steam_?0x739c6b:0x7363ab,1) &&
            slot(steam_?0x366b40:0x363850,16) && slot(steam_?0x739c4e:0x73638e,6) &&
            slot(steam_?0x72f114:0x72b854,6) && slot(tasks,8) && slot(tasks+0x10,8) &&
            slot((steam_?0x50e2e98:0x50df808)+8,8) && slot(0xb33cf,2) && slot(0xc8875,3);
    }
    bool clear(const HookRegistry& registry) const {
        if (!Guard::available(registry,specs_,nullptr,false)) return false;
        return ranges([&](Byte* address,size_t length){
            auto begin=reinterpret_cast<uintptr_t>(address);
            auto overlaps=[&](HookRange r){return r.begin<begin+length && begin<r.end;};
            for (auto r:registry.reservations()) if (overlaps(r)) return false;
            for (auto& h:registry.hooks()) if (overlaps(*guarded_range(h))) return false;
            return true;
        });
    }
public:
    bool owns(const void* target) const {
        if (owner_) for (auto& spec:specs_) if (target==spec.target) return true;
        return false;
    }
    bool stage(HookRegistry& registry,HookRegistry& reserved,Byte* imageBase,bool isSteam) {
        if (owner_ || !imageBase || &registry==&reserved) return false;
        auto pending=registry,claims=reserved;
        const auto startIndex=pending.hooks().size();
        if (!prepare(pending,imageBase,isSteam) ||
            (trees && !tree::prepare(pending,imageBase,isSteam)) || pending.hooks().size()!=startIndex+specs_.size()) return false;
        base_=imageBase;
        steam_=isSteam;
        for (size_t i=0;i<specs_.size();++i) {
            specs_[i]=pending.hooks()[startIndex+i];
            if (!claims.require(specs_[i])) return false;
        }
        if (!clear(pending) || !clear(claims)) return false;
        ranges([&](Byte* address,size_t length){claims.reserve(address,0,length);return true;});
        if (claims.rejection()) return false;
        registry=std::move(pending);
        reserved=std::move(claims);
        owner_=&registry;
        return true;
    }
    bool verify(const HookRegistry& registry,bool enabled) const {
        if (&registry!=owner_ || !clear(registry) || !dependencies(base_,steam_) ||
            (trees && !tree::dependencies(base_,steam_))) return false;
        for (size_t i=0;i<specs_.size();++i) {
            auto& spec=specs_[i];
            bool found=false;
            for (auto& h:registry.hooks())
                if (h.target==spec.target && h.original==spec.original && h.detour==spec.detour &&
                    h.guarded_before==spec.guarded_before && h.guarded_after==spec.guarded_after &&
                    !strcmp(h.id,spec.id)) found=true;
            Byte code[16]{};
            const auto& target=i<std::size(targets)?targets[i]:tree::targets[i-std::size(targets)];
            auto entry=target.u==0x736310?Guard::Entry::SessionGroup:Guard::Entry::Five;
            if (!found || !*spec.original || !Guard::read(spec.target,code,sizeof code) ||
                !Guard::verifyEntry(spec,code,enabled,entry) ||
                memcmp(code,expectedEntry(target,steam_),sizeof code)) return false;
        }
        return true;
    }
};
}
