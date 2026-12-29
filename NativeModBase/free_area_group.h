#pragma once
#include "enum_sources.h"
#include "enum_archive_live.h"
#include "free_area_removal.h"
#include "free_area_consumers.h"
#include "free_area_loader.h"
#include "item_allocation_hook_check.h"
#ifdef NMB_ENUM_CITY_NAMES_TRIAL
#include "participant_city_hooks.h"
#endif
#if defined(NMB_ENUM_REGION_TRIAL) && defined(NMB_FIXED_REGION_TRIAL)
#include "enum_region_fields.h"
#endif

namespace nmb::free_area {
// Private trial. Keep the extra rows outside the native Region. No
// productivity value is accepted outside the selected XML workers.
class LoaderGroup {
    using Guard=item_allocation::HookCheck;
    std::array<HookSpec,5> specs_{};
    Consumers consumers_;
#ifdef NMB_ENUM_CITY_NAMES_TRIAL
    participant::CityHooks cities_;
#endif
    Byte prefixes_[5][16]{};
    inline static TreeRemoval::Remove remove_{};
    inline static TreeRemoval::Cell cell_{};
    inline static TreeRemoval::Append append_{};
    inline static Byte* image_{};
    inline static bool steam_{};
    static void remove(void* manager,int x,int y,Byte flag) {
        TreeRemoval frame(image_,steam_,manager,x,y);
        remove_(manager,x,y,flag);
    }
    static Byte cell(void* grid,int x,int y) {
        auto type=cell_(grid,x,y);
        TreeRemoval::observe(grid,x,y,type,_ReturnAddress());
        return type;
    }
    static void append(void* queue,int x,int y,uint16_t type,Byte added) {
        TreeRemoval::append(append_,queue,x,y,type,added,_ReturnAddress(),[](Byte raw){
            auto error=GetLastError();
            bool allowed=false;
            {
                auto pass=current();
                allowed=pass && enum_archive::live::currentArchive().permitsTree(*pass,raw);
            }
            SetLastError(error);
            return allowed;
        });
    }
    std::array<HookSpec,3> removal_{};
    bool verifyRemoval(bool steam,Guard::Phase phase) const {
        Byte code[0x5d5]{};
        return Guard::verify(removal_[0],code,0x5d5,steam?
            "c00e3c19c6ce8c405c0090cbd5a65610e21364e4a58a38d1d8137acb6df9aa2e":
            "6f939e27c14486344a21ebb218c3b198614fc15f10d21a5ce163a2a97548fea0",phase) &&
            Guard::verify(removal_[1],code,0x5b,
            "3446c2557249b708de45a1a17aad0fff681afc8aff4abeafbaab4fe90a8cc6a9",phase,Guard::Entry::Six) &&
            Guard::verify(removal_[2],code,0x54,steam?
            "ab76be5f78f0fad820f4daf5a7c11962c078765451f48b7ea6e74bd93334303c":
            "4da680dc1aa9b39536cf83f8d79f751a191cac6f4f47e902356b9692d8e3ff84",phase,Guard::Entry::Nine);
    }
    Byte* table_{};
    const HookRegistry* owner_{};
    static enum_sources::TreeRows current() noexcept {
        if (!enum_sources::enabled.load(std::memory_order_acquire)) return {};
        return enum_sources::pass.treeRows();
    }
    static enum_sources::TreeRows loaderRows() noexcept {
        // Even a temporarily disabled writer must retire stale addresses.
        auto table=enum_sources::catalog.load();
        return table && table->fixed ? enum_sources::pass.treeRows() : current();
    }
    // Fixed ordinals already exist during the stock load. Their existence
    // authorizes neither a Region reset nor a clone of an untracked asset.
    static bool lifecycle() noexcept {
        namespace src=enum_sources;
        auto table=src::catalog.load();
        if (!table || !table->fixed) return true;
        if (!src::enabled.load(std::memory_order_acquire)) return false;
        if (Consumers::loading()) return true;
        // Standalone copies after publication still belong to this cache.
        // A foreign loader masks lookupTicket even on the same thread.
        namespace sch=src::scheduler;
        auto owner=sch::propertyOwner();
        if (!owner) return false;
        auto ticket=owner->lookupTicket();
        if (!ticket) return false;
        auto cache=sch::field<Byte*>(sch::base,sch::steam?0x62da320:0x62d5050);
        return cache && owner->pin(ticket,sch::sample(cache));
    }
    bool clear(const HookRegistry& registry) const {
        if (!Guard::available(registry,specs_,nullptr,false) ||
            !Guard::available(registry,removal_,nullptr,false)) return false;
        auto start=reinterpret_cast<uintptr_t>(table_);
        auto overlaps=[&](HookRange r){return r.begin<start+72 && start<r.end;};
        for (auto r:registry.reservations()) if (overlaps(r)) return false;
        for (auto& h:registry.hooks()) if (overlaps(*guarded_range(h))) return false;
        return true;
    }
public:
    bool owns(const void* target) const {
#ifdef NMB_ENUM_CITY_NAMES_TRIAL
        if(owner_ && cities_.owns(target)) return true;
#endif
        if (owner_ && consumers_.owns(target)) return true;
        if (owner_) for (auto& spec:removal_) if (target==spec.target) return true;
        if (owner_) for (auto& spec:specs_) if (target==spec.target) return true;
        return false;
    }
    bool stage(HookRegistry& registry,HookRegistry& reserved,Byte* image,bool steam,TreeLoader::Log log) {
#if defined(NMB_ENUM_REGION_TRIAL) && defined(NMB_FIXED_REGION_TRIAL)
        // The RegionID capture wraps the same native read and its virtual
        // reset. Share it only when the regional cache is being staged.
        if (enum_sources::draw::routes)
            return stageWith<enum_sources::regional_fields::regionId>(registry,reserved,image,steam,log);
#endif
        return stageWith<nullptr>(registry,reserved,image,steam,log);
    }
private:
    template<TreeLoader::Adapter adapter>
    bool stageWith(HookRegistry& registry,HookRegistry& reserved,Byte* image,bool steam,TreeLoader::Log log) {
        if (owner_ || !image || &registry==&reserved || !TreeLoader::sites(image,steam)) return false;
        auto pending=registry,claims=reserved;
        table_=image+(steam?0x52ef7a0:0x52ec070);
        specs_=TreeLoader::specs<adapter>(image,steam);
        if constexpr (adapter!=nullptr)
            if (!sharedEntry(registry,reserved,specs_.back())) return false;
        removal_={{
            {"FreeAreaType.Remove",image+(steam?0x8d4870:0x8d0f20),reinterpret_cast<void*>(remove),reinterpret_cast<void**>(&remove_),5,0x5d5},
            {"FreeAreaType.Cell",image+(steam?0x402460:0x3ff0e0),reinterpret_cast<void*>(cell),reinterpret_cast<void**>(&cell_),5,0x5b},
            {"FreeAreaType.Append",image+(steam?0x7b1970:0x7ae000),reinterpret_cast<void*>(append),reinterpret_cast<void**>(&append_),5,0x54}
        }};
        if (!clear(pending) || !clear(claims) || !TreeRemoval::sites(image,steam) ||
            !verifyRemoval(steam,Guard::Phase::Original)) return false;
        for (auto& spec:removal_) if (!claims.require(spec) || !pending.require(spec)) return false;
        for (size_t i=0;i<specs_.size();++i) {
            if (!claims.require(specs_[i]) || !Guard::read(specs_[i].target,prefixes_[i],16)) return false;
        }
#ifdef NMB_ENUM_CITY_NAMES_TRIAL
        if(!cities_.stage(pending,claims,image,steam,lifecycle)) return false;
#endif
        claims.reserve(table_,0,72);
        if (claims.rejection() || !consumers_.stage(registry,pending,claims,image,steam,current) ||
            !TreeLoader::require<adapter>(pending,image,steam,loaderRows,log,Consumers::loading,lifecycle)) return false;
        registry=std::move(pending);
        reserved=std::move(claims);
        image_=image;
        steam_=steam;
        owner_=&registry;
        return true;
    }
public:
    MH_STATUS install(const HookRegistry& registry) {return consumers_.install(registry);}
    bool verify(const HookRegistry& registry,bool enabled) const {
        if (&registry!=owner_ || !clear(registry) || !consumers_.verify(registry,enabled) ||
            !verifyRemoval(steam_,enabled?Guard::Phase::Enabled:Guard::Phase::Created)) return false;
#ifdef NMB_ENUM_CITY_NAMES_TRIAL
        if(!cities_.verify(registry,steam_,enabled?Guard::Phase::Enabled:Guard::Phase::Created)) return false;
#endif
        const void* slots[9]{};
        if (!Guard::read(table_,slots,sizeof slots) || slots[0]!=static_cast<Byte*>(specs_[1].target)-0x40 ||
            slots[1]!=specs_[4].target ||
            slots[3]!=specs_[0].target || slots[8]!=specs_[2].target) return false;
        auto installed=[&](const HookSpec& spec) {
            bool found=false;
            for (auto& h:registry.hooks())
                if (h.target==spec.target && h.original==spec.original && h.detour==spec.detour &&
                    h.guarded_before==spec.guarded_before && h.guarded_after==spec.guarded_after) found=true;
            return found && *spec.original;
        };
        for (auto& spec:removal_) if (!installed(spec)) return false;
        for (size_t i=0;i<specs_.size();++i) {
            auto& spec=specs_[i];
            Byte code[16]{};
            auto entry=i==3?Guard::Entry::RelativeJump:Guard::Entry::Five;
            if (!installed(spec) || !Guard::read(spec.target,code,sizeof code) ||
                !Guard::verifyEntry(spec,code,enabled,entry) || memcmp(code,prefixes_[i],16)) return false;
        }
        return true;
    }
};
}
