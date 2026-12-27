#pragma once
#include "region_child_maps.h"
#include "region_sessions.h"
#include <cmath>

namespace nmb::region::children {
// Remaining stages of 18CB9B0/18CF370. The game owns the derived nodes,
// their nested allocations and the 0x1e8-byte source rows throughout.
class BuildingSelection {
    using C=anno1800::game::RegionConstructionChild;
    using M=anno1800::game::RegionConstructionMap;
    using E=anno1800::game::RegionConstructionEntry;
    using W=anno1800::game::RegionConstructionWeights;
    struct Weight {uint32_t unused; float factor; uint32_t key;};
    struct Callback {
        const Byte* table;
        Byte* child;
        Byte storage[40]{};
        Callback* current;
    };
    static_assert(sizeof(Weight)==12 && offsetof(Callback,current)==0x38 && sizeof(Callback)==64);
    using Destroy=void(*)(Byte*,Byte*);
    using Fill=void(*)(Byte*,Byte*,Byte**);
    using Visit=void(*)(Byte*,Callback*);
    using Find=const Byte*(*)(Byte*,uint64_t);
    using Populate=void(*)(Byte*);
    BuildingMaps maps_;
    sessions::Sessions registry_;
    Populate populate_;
    Destroy destroy_;
    Fill fill_;
    Visit visit_;
    Find find_;
    const Byte* table_;

    void clear(Byte* map) const {
        if (!read<uint64_t>(map,M::count.offset)) return;
        auto head=read<Byte*>(map,M::endNode.offset);
        destroy_(map,head);
        memcpy(head,&head,sizeof head);
        memcpy(head+sizeof head,&head,sizeof head);
        memset(map+M::count.offset,0,sizeof(uint64_t));
        fill_(read<Byte*>(map,M::buckets.offset),read<Byte*>(map,M::bucketEnd.offset),&head);
    }
    static uint32_t lookup(const Byte* map,uint32_t key) {
        uint64_t hash=14695981039346656037ull;
        for (auto shift:{0,8,16,24}) hash=(hash^uint8_t(key>>shift))*1099511628211ull;
        const auto bucket=read<const Byte*>(map,M::buckets.offset)+16*(hash&read<uint64_t>(map,M::mask.offset));
        auto first=read<const Byte*>(bucket,0);
        auto node=read<const Byte*>(bucket,8);
        const auto end=read<const Byte*>(map,M::endNode.offset);
        for (auto left=read<uint64_t>(map,M::count.offset);left && node && node!=end;--left) {
            if (read<uint32_t>(node,E::key.offset)==key) return read<uint32_t>(node,E::building.offset);
            if (node==first) break;
            node=read<const Byte*>(node,E::previous.offset);
        }
        return 0;
    }
public:
    BuildingSelection(Byte* image,bool isSteam)
        :maps_(image,isSteam),
         registry_(image,isSteam?sessions::steamLayout:sessions::ubisoftLayout),
         populate_(reinterpret_cast<Populate>(image+(isSteam?0x18ceb70:0x18cb1b0))),
         destroy_(reinterpret_cast<Destroy>(image+(isSteam?0x18f3130:0x18ef770))),
         fill_(reinterpret_cast<Fill>(image+0x5a930)),
         visit_(reinterpret_cast<Visit>(image+(isSteam?0x18d3630:0x18cfc70))),
         find_(reinterpret_cast<Find>(image+(isSteam?0x145e830:0x145ae70))),
         table_(image+(isSteam?0x519ce50:0x51997b0)) {}

    // The original population pass resolves the asset GUID again. The
    // manager's key and the Region asset's own ordinal must agree.
    // Repeated calls require the same pinned population sources. Vanilla
    // refreshes matching levels in place and retains absent group keys.
    // Caller holds the configured parent and group across both calls.
    bool initialize(Group& group,Source source,Identity id) const {
        auto child=group.get(source,id);
        if (!child || !read<const Byte*>(source.parent,anno1800::game::RegionConstructionRuntime::config.offset) ||
            !registry_.matchesRegion(id.guid,id.ordinal) || group.get(source,id)!=child ||
            !maps_.validateList(child)) return false;
        populate_(child);
        return group.get(source,id)==child && refresh(child);
    }

    // Only on a constructed, exclusively held child with stable source
    // vectors and initialized game TLS. The visitor consumes the callback.
    bool refresh(Byte* child) const {
        if (!maps_.list(child)) return false;
        clear(child+C::derivedMap.offset);
        Callback callback{table_,child,{},nullptr};
        callback.current=&callback;
        visit_(child,&callback);
        const auto row=find_(child,0);
        auto count=read<int32_t>(row,W::count.offset);
        auto data=count>8?read<const Byte*>(row,W::items.offset):row+W::items.offset;
        for (int32_t j=0;j<count;++j) {
            auto item=read<Weight>(data,size_t(j)*sizeof(Weight));
            // COMISS + JBE also accepts an unordered comparison. No
            // candidate leaves the old selection, a missed key clears it.
            if (std::fabs(item.factor)<1.0e-6f) continue;
            auto id=lookup(child+C::listMap.offset,item.key);
            memcpy(child+C::selection.offset,&id,sizeof id);
            break;
        }
        return true;
    }
};
}
