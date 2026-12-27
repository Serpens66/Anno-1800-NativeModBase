#pragma once
#include "region_children.h"
#include "region_sessions.h"

namespace nmb::region::children {
struct Streets {
    uint32_t normal,fast,quay,pipe,rail,railNormal,railFast,pipeNormal,pipeFast;
};
struct Bridge { uint32_t guid,minimum,maximum; };
struct Limit {
    uint32_t mask;
    int32_t guid,tiny,huge;
    float hugeRelative,tinyRelative;
    Byte forbid;
    Byte reserved[3]{};
};
struct Value {
    int32_t guid;
    float tiny,huge,tinyRelative,hugeRelative;
    Byte forbid;
    Byte reserved[3]{};
};
static_assert(sizeof(Streets)==36 && sizeof(Bridge)==12 && sizeof(Limit)==28 && sizeof(Value)==24);

inline std::optional<Bridge> resolveBridge(const sessions::Sessions& registry,uint32_t street) {
    using S=anno1800::game::RegionConstructionStreet;
    using B=anno1800::game::RegionConstructionBridge;
    auto road=registry.street(street);
    if (!road) return {};
    auto id=read<uint32_t>(road,S::bridgeAsset.offset);
    auto bridge=registry.bridge(id);
    if (!bridge) return {};
    return Bridge{id,read<uint32_t>(bridge,B::minimum.offset),read<uint32_t>(bridge,B::maximum.offset)};
}

// The caller owns a pinned child and supplies a selected row, never an
// unchecked index into the eight inline rows of asset 141032.
inline void streets(Byte* child,const Streets* row,const sessions::Sessions& registry) {
    using C=anno1800::game::RegionConstructionChild;
    if (row) {
        const uint32_t ordered[]{row->quay,row->normal,row->fast,row->rail,row->pipe,
            row->railNormal,row->railFast,row->pipeNormal,row->pipeFast};
        memcpy(child+C::streets.offset,ordered,sizeof ordered);
    }
    // A missing balancing property still refreshes the bridges from
    // the child's current streets, including the fast-road fallback.
    auto data=child+C::streets.offset;
    auto normal=read<uint32_t>(data,4),fast=read<uint32_t>(data,8),rail=read<uint32_t>(data,12);
    auto out=child+C::bridges.offset;
    for (auto id:{normal,fast?fast:normal,rail}) {
        // A zero street clears just the GUID. A failed lookup writes nothing.
        if (!id) memcpy(out,&id,sizeof id);
        else if (auto bridge=resolveBridge(registry,id)) memcpy(out,&*bridge,sizeof(Bridge));
        out+=sizeof(Bridge);
    }
}

using Insert=void(*)(Byte*,Byte*,const Value*);
inline Insert insertion(Byte* image,bool isSteam) {
    return reinterpret_cast<Insert>(image+(isSteam?0x80f4f0:0x80bba0));
}

// Only on a constructed child. Keep the native vector's allocation
// protocol and first matching entry per signed GUID, even across calls.
inline bool limits(Byte* child,std::span<const Limit> rows,Insert insert) {
    using C=anno1800::game::RegionConstructionChild;
    if (!child || !insert) return false;
    auto ordinal=read<uint16_t>(child,C::ordinal.offset);
    if (ordinal>=32) return false;
    for (const auto& row:rows) {
        if (!(row.mask&(1u<<ordinal))) continue;
        auto first=read<uintptr_t>(child,C::limits.offset);
        auto end=read<uintptr_t>(child,C::limitEnd.offset);
        auto capacity=read<uintptr_t>(child,C::limitCapacity.offset);
        if ((!first && capacity) || end<first || capacity<end ||
            (end-first)%sizeof(Value) || (capacity-end)%sizeof(Value)) return false;
        size_t left=0,right=(end-first)/sizeof(Value);
        auto at=[first](size_t i){return reinterpret_cast<Byte*>(first+i*sizeof(Value));};
        while (left<right) {
            auto mid=left+(right-left)/2;
            if (read<int32_t>(at(mid),0)<row.guid) left=mid+1;
            else right=mid;
        }
        auto pos=at(left);
        const bool append=pos==reinterpret_cast<Byte*>(end);
        if (!append && read<int32_t>(pos,0)==row.guid) continue;
        Value value{row.guid,float(row.tiny),float(row.huge),row.tinyRelative,row.hugeRelative,row.forbid};
        if (append && end!=capacity) {
            memcpy(pos,&value,sizeof value);
            end+=sizeof value;
            memcpy(child+C::limitEnd.offset,&end,sizeof end);
        } else insert(child+C::limits.offset,pos,&value);
    }
    return true;
}
}
