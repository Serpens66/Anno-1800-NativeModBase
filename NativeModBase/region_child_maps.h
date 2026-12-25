#pragma once
#include "region_children.h"

namespace nmb::region::children {
// Two separate stages of child configuration. The source must stay
// pinned for both passes. Traversal order decides conflicting claims.
class BuildingMaps {
    using C=anno1800::game::RegionConstructionChild;
    using R=anno1800::game::RegionConstructionRuntime;
    using B=anno1800::game::RegionConstructionBuilding;
    using E=anno1800::game::RegionConstructionEntry;
    struct Pair {uint32_t key,building;};
    struct Result {Byte* node; Byte inserted;};
    using Clear=void(*)(Byte*);
    using Add=Result*(*)(Byte*,Result*,const Pair*);
    Clear clear_;
    Add primary_,list_;

    static const Byte* keys(const Byte* node,int32_t count) {
        return count>3 ? read<const Byte*>(node,B::list.offset) : node+B::list.offset;
    }

    template<bool multi>
    bool populate(Byte* child,bool checkOnly=false) const {
        if (!child) return false;
        auto ordinal=read<uint16_t>(child,C::ordinal.offset);
        auto parent=read<const Byte*>(child,C::parent.offset);
        if (!parent || ordinal>=32) return false;
        auto end=read<const Byte*>(parent,R::endNode.offset);
        auto count=read<uint64_t>(parent,R::count.offset);
        if (!end || count>SIZE_MAX/0x1e0) return false;
        const auto mask=1u<<ordinal;
        auto first=read<const Byte*>(end,B::next.offset);
        auto node=first;
        // Reject inconsistent list length or a missing external key
        // buffer before releasing any nodes of the previous result.
        for (auto left=count;left;--left) {
            if (!node || node==end) return false;
            if constexpr (multi) {
                if (read<uint32_t>(node,B::regions.offset)&mask) {
                    auto n=read<int32_t>(node,B::length.offset);
                    if (n<0 || !keys(node,n)) return false;
                }
            }
            node=read<const Byte*>(node,B::next.offset);
        }
        if (node!=end) return false;
        if (checkOnly) return true;
        auto target=child+(multi?C::listMap.offset:C::primaryMap.offset);
        clear_(target);
        for (node=first;node!=end;node=read<const Byte*>(node,B::next.offset)) {
            if (!(read<uint32_t>(node,B::regions.offset)&mask)) continue;
            auto id=read<uint32_t>(node,B::building.offset);
            Result result{};
            if constexpr (multi) {
                auto n=read<int32_t>(node,B::length.offset);
                auto data=keys(node,n);
                for (int32_t j=0;j<n;++j) {
                    Pair pair{read<uint32_t>(data,size_t(j)*4),id};
                    list_(target,&result,&pair);
                }
            } else {
                Pair pair{read<uint32_t>(node,B::primary.offset),id};
                if (!pair.key) continue;
                primary_(target,&result,&pair);
                // The native retry returns this same existing node. A coal
                // mine may insert an absent key but never displaces a hit.
                if (!result.inserted && replaces(id))
                    memcpy(result.node+E::building.offset,&id,sizeof id);
            }
        }
        return true;
    }
public:
    BuildingMaps(Byte* image,bool isSteam)
        :clear_(reinterpret_cast<Clear>(image+(isSteam?0x241840:0x23e550))),
         primary_(reinterpret_cast<Add>(image+(isSteam?0x18fae90:0x18f74d0))),
         list_(reinterpret_cast<Add>(image+(isSteam?0xa7a020:0xa76680))) {}
    // Match the exact backwards bucket walk used by 18CEAB0. An
    // inconsistent index can turn an apparently safe DAG into a cycle.
    static bool indexed(const Byte* parent,const Byte* expected) {
        using M=anno1800::game::RegionConstructionMap;
        auto map=parent+(R::endNode.offset-M::endNode.offset);
        auto mask=read<uint64_t>(map,M::mask.offset);
        auto buckets=read<const Byte*>(map,M::buckets.offset);
        auto begin=reinterpret_cast<uintptr_t>(buckets);
        auto last=read<uintptr_t>(map,M::bucketEnd.offset);
        if (!begin || last<begin || mask>=SIZE_MAX/16 || last-begin!=(mask+1)*16) return false;
        auto key=read<uint32_t>(expected,B::building.offset);
        uint64_t hash=14695981039346656037ull;
        for (auto shift:{0,8,16,24}) hash=(hash^uint8_t(key>>shift))*1099511628211ull;
        auto bucket=buckets+16*(hash&mask);
        auto first=read<const Byte*>(bucket,0);
        auto node=read<const Byte*>(bucket,8);
        auto end=read<const Byte*>(map,M::endNode.offset);
        for (auto left=read<uint64_t>(map,M::count.offset);left && node && node!=end;--left) {
            if (read<uint32_t>(node,B::building.offset)==key) return node==expected;
            if (node==first) break;
            node=read<const Byte*>(node,E::previous.offset);
        }
        return false;
    }
    static bool replaces(uint32_t guid) {return guid!=1010304;}
    bool validatePrimary(Byte* child) const {return populate<false>(child,true);}
    bool validateList(Byte* child) const {return populate<true>(child,true);}
    bool primary(Byte* child) const {return populate<false>(child);}
    bool list(Byte* child) const {return populate<true>(child);}
};
}
