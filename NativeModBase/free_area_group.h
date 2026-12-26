#pragma once
#include "enum_sources.h"
#include "free_area_loader.h"
#include "item_allocation_hook_check.h"

namespace nmb::free_area {
// Private trial. Keep the extra rows outside the native Region. No
// productivity value is exposed by installing just these readers.
class LoaderGroup {
    using Guard=item_allocation::HookCheck;
    std::array<HookSpec,5> specs_{};
    Byte prefixes_[5][16]{};
    Byte* table_{};
    const HookRegistry* owner_{};
    static enum_sources::TreeRows current() noexcept {
        if (!enum_sources::enabled.load(std::memory_order_acquire)) return {};
        return enum_sources::pass.treeRows();
    }
    bool clear(const HookRegistry& registry) const {
        if (!Guard::available(registry,specs_,nullptr,false)) return false;
        auto start=reinterpret_cast<uintptr_t>(table_);
        auto overlaps=[&](HookRange r){return r.begin<start+72 && start<r.end;};
        for (auto r:registry.reservations()) if (overlaps(r)) return false;
        for (auto& h:registry.hooks()) if (overlaps(*guarded_range(h))) return false;
        return true;
    }
public:
    bool owns(const void* target) const {
        if (owner_) for (auto& spec:specs_) if (target==spec.target) return true;
        return false;
    }
    bool stage(HookRegistry& registry,HookRegistry& reserved,Byte* image,bool steam,TreeLoader::Log log) {
        if (owner_ || !image || &registry==&reserved || !TreeLoader::sites(image,steam)) return false;
        auto pending=registry,claims=reserved;
        table_=image+(steam?0x52ef7a0:0x52ec070);
        specs_=TreeLoader::specs(image,steam);
        if (!clear(pending) || !clear(claims)) return false;
        for (size_t i=0;i<specs_.size();++i) {
            if (!claims.require(specs_[i]) || !Guard::read(specs_[i].target,prefixes_[i],16)) return false;
        }
        claims.reserve(table_,0,72);
        if (claims.rejection() || !TreeLoader::require(pending,image,steam,current,log)) return false;
        registry=std::move(pending);
        reserved=std::move(claims);
        owner_=&registry;
        return true;
    }
    bool verify(const HookRegistry& registry,bool enabled) const {
        if (&registry!=owner_ || !clear(registry)) return false;
        const void* slots[9]{};
        if (!Guard::read(table_,slots,sizeof slots) || slots[0]!=static_cast<Byte*>(specs_[1].target)-0x40 ||
            slots[1]!=specs_[4].target ||
            slots[3]!=specs_[0].target || slots[8]!=specs_[2].target) return false;
        for (size_t i=0;i<specs_.size();++i) {
            auto& spec=specs_[i];
            Byte code[16]{};
            bool found=false;
            for (auto& h:registry.hooks())
                if (h.target==spec.target && h.original==spec.original && h.detour==spec.detour &&
                    h.guarded_before==spec.guarded_before && h.guarded_after==spec.guarded_after) found=true;
            auto entry=i==3?Guard::Entry::RelativeJump:Guard::Entry::Five;
            if (!found || !*spec.original || !Guard::read(spec.target,code,sizeof code) ||
                !Guard::verifyEntry(spec,code,enabled,entry) || memcmp(code,prefixes_[i],16)) return false;
        }
        return true;
    }
};
}
