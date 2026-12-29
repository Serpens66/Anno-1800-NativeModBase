#pragma once
#include "free_area_trees.h"
#include "enum_sources.h"
#include "item_allocation_hook_check.h"

namespace nmb::participant {
using RegionAssignment=CityAssignmentScope<free_area::Trees::Pass>;
extern "C" {
    void CityCollect();
    void CityAssign();
    inline void *CityNextRegion{},*CityAssignStock{},*CityAssignRow{};
}
class CityHooks {
    using Guard=item_allocation::HookCheck;
    using Byte=unsigned char;
    using Allowed=bool(*)() noexcept;
    std::array<HookSpec,3> specs_{};
    inline static Allowed allowed_{};
    inline static void (*initialize_)(void*,unsigned){};
    inline static void* (*insert_)(void*,void*,const uint32_t*){};

    static enum_sources::TreeRows current() noexcept {
        if(!allowed_ || !allowed_())return {};
        return enum_sources::pass.treeRows();
    }
    static void initialize(void* manager,unsigned guid) {
        auto error=GetLastError();
        {
            auto rows=current();
            RegionAssignment scope(rows.get());
            SetLastError(error);
            initialize_(manager,guid);
            error=GetLastError();
        }
        SetLastError(error);
    }
public:
    static void collect(void* set,const void* property) {
        auto error=GetLastError();
        {
            auto rows=current();
            if(rows)collectCityNames(*rows,property,set,insert_);
        }
        SetLastError(error);
    }
    bool owns(const void* p) const noexcept {
        for(auto& spec:specs_)if(spec.target==p)return true;
        return false;
    }
    bool verify(const HookRegistry& registry,bool steam,Guard::Phase phase) const noexcept {
        if(!Guard::available(registry,specs_,nullptr,false))return false;
        if(phase!=Guard::Phase::Original){
            for(auto& entry:specs_){
                bool found=false;
                for(auto& h:registry.hooks())
                    if(h.target==entry.target && h.detour==entry.detour && h.original==entry.original &&
                       h.guarded_before==entry.guarded_before && h.guarded_after==entry.guarded_after)found=true;
                if(!found || !*entry.original)return false;
            }
        }
        Byte code[0x294]{};
        // The last two instructions of the stock loop form a separate
        // hook. Verify adjacent, non-overlapping byte ranges.
        auto prefix=specs_[2];
        prefix.target=static_cast<Byte*>(prefix.target)-0x163;
        return Guard::verify(specs_[0],code,0x294,steam?
            "e1f5d71785f31a8ddcf9f635511fe823c7fe2d19ed678896a8309799836d7294":
            "f174054eee6cb0fbd6d450f980239c5f1a203ce06ab5f43ecb993b9ec5e02365",phase) &&
            Guard::verify(specs_[1],code,0x47,
            "621bab5867c6075f8d197977f726132f7d9e3264deeeb2784ca72b91615e52fa",phase,Guard::Entry::Six) &&
            Guard::verify(prefix,code,0x163,steam?
            "f367441a1dfbe606441e86be847d44d0bd5e4a10f8dff74052100e14d98c3519":
            "7fa58837a599666cb1a2ed16c8109a1ffc039f0b4e2860ea6cefa53302600435",Guard::Phase::Original) &&
            Guard::verify(specs_[2],code,0x1a,
            "e761c3966b923c3f32fd0a304694046b4e213ae3346b7006dcbd7b11ca66a67c",phase,Guard::Entry::Seven);
    }
    bool stage(HookRegistry& pending,HookRegistry& claims,Byte* image,bool steam,Allowed allowed) {
        if(!allowed || !image)return false;
        auto start=image+(steam?0x854630:0x850ce0);
        auto gather=image+(steam?0x30a5e0:0x3072f0);
        specs_={{
            {"Participant.CityStart",start,reinterpret_cast<void*>(initialize),reinterpret_cast<void**>(&initialize_),5,0x294},
            {"Participant.CityRows",start+0x294,reinterpret_cast<void*>(CityAssign),&CityAssignStock,0,0x47},
            {"Participant.CitySet",gather+0x163,reinterpret_cast<void*>(CityCollect),&CityNextRegion,0x163,0x1a}
        }};
        if(!verify(pending,steam,Guard::Phase::Original) || !Guard::available(claims,specs_,nullptr,false))return false;
        for(auto& spec:specs_)if(!pending.require(spec) || !claims.require(spec))return false;
        insert_=reinterpret_cast<decltype(insert_)>(image+(steam?0x148770:0x1477f0));
        CityAssignRow=start+0x1a4;
        allowed_=allowed;
        return true;
    }
};
extern "C" void CollectCityNames(void* set,const void* p){CityHooks::collect(set,p);}
extern "C" const RegionAssignment::Row* NextCityAssignment(const void* property,unsigned start) noexcept {
    return RegionAssignment::next(property,start);
}
}
