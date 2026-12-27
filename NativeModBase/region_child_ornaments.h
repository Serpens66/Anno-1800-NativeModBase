#pragma once
#include "region_child_maps.h"
#include <algorithm>
#include <vector>

namespace nmb::region::children {
class Ornaments {
    using C=anno1800::game::RegionConstructionChild;
    using R=anno1800::game::RegionConstructionRuntime;
    using B=anno1800::game::RegionConstructionBuilding;
    using Action=void(*)(Byte*);
    using Node=std::array<Byte,0x1a8>;
    static constexpr size_t stride=0x158;
    Action init_,destroy_,populate_;
    BuildingMaps maps_;

    template<class T> static void store(Byte* data,size_t offset,T value) {
        memcpy(data+offset,&value,sizeof value);
    }
    static bool valid(const Byte* row) {
        for (size_t j=0;j<4;++j,row+=0x48) {
            for (size_t offset:{0u,0x28u}) {
                auto first=read<uintptr_t>(row,offset);
                auto last=read<uintptr_t>(row,offset+8);
                auto limit=read<uintptr_t>(row,offset+16);
                if (first>last || last>limit || (!first && limit) ||
                    (last-first)%8 || (last-first)/8>INT32_MAX/3) return false;
            }
        }
        return true;
    }
    struct Scratch {
        alignas(16) Byte child[0x9b0]{};
        Action destroy;
        Scratch(Action init,Action d):destroy(d) {
            for (size_t i=0;i<4;++i) init(child+C::ornamentUsage.offset+i*stride);
        }
        ~Scratch() {
            for (size_t i=4;i;--i) destroy(child+C::ornamentUsage.offset+(i-1)*stride);
        }
        Scratch(const Scratch&)=delete;
        Scratch& operator=(const Scratch&)=delete;
    };
    static void replace(Byte* target,Scratch& temp) {
        // Inline arrays have no self pointers. Exchange complete blocks
        // so their original destructors release the previous heap buffers.
        static_assert(C::ornamentUsage.offset+4*stride==C::parent.offset);
        memcpy(target+C::ornamentProbabilities.offset,temp.child+C::ornamentProbabilities.offset,12);
        std::swap_ranges(temp.child+C::ornamentUsage.offset,temp.child+C::parent.offset,
                         target+C::ornamentUsage.offset);
    }
public:
    // On reconfiguration a missing source must not leave the previous
    // profile's choices in the child.
    void clear(Byte* target) const {
        Scratch temp(init_,destroy_);
        replace(target,temp);
    }
    using Row=std::span<const Byte,0x130>;
    Ornaments(Byte* image,bool isSteam)
        :init_(reinterpret_cast<Action>(image+(isSteam?0x18ce250:0x18ca890))),
         destroy_(reinterpret_cast<Action>(image+(isSteam?0x18a3f80:0x18a05c0))),
         populate_(reinterpret_cast<Action>(image+(isSteam?0x18d2bf0:0x18cf230))),
         maps_(image,isSteam) {}

    // Pinned, fully decoded source vectors and exclusive child access.
    // The native routine accepts only 0..7. Its private slot zero sees
    // exactly one row and one projected membership bit per building.
    bool build(Group& group,Source source,Identity id,Row row) const {
        auto target=group.get(source,id);
        if (!maps_.validatePrimary(target) || !valid(row.data())) return false;
        auto parent=source.parent;
        auto end=read<const Byte*>(parent,R::endNode.offset);
        std::vector<Node> nodes;
        try {nodes.resize(read<size_t>(parent,R::count.offset));}
        catch (const std::bad_alloc&) {return false;}
        Byte root[16]{},owner[0x368]{},config[0x338]{};
        Byte* bucket[]{root,root};
        auto node=read<const Byte*>(end,0);
        for (auto& copy:nodes) {
            if (!BuildingMaps::indexed(parent,node)) return false;
            auto data=copy.data();
            store(data,8,bucket[1]);
            if (bucket[0]==root) bucket[0]=data;
            bucket[1]=data;
            store(data,B::building.offset,read<uint32_t>(node,B::building.offset));
            store(data,B::width.offset,read<uint32_t>(node,B::width.offset));
            store(data,B::height.offset,read<uint32_t>(node,B::height.offset));
            store(data,B::regions.offset,(read<uint32_t>(node,B::regions.offset)>>id.ordinal)&1u);
            node=read<const Byte*>(node,B::next.offset);
        }
        constexpr auto offset=anno1800::game::RegionConstructionAI::ornaments.offset;
        static_assert(offset+Row::extent==sizeof config);
        memcpy(config+offset,row.data(),row.size());
        store(owner,R::config.offset,config);
        store(owner,R::endNode.offset,root);
        store(owner,R::buckets.offset,bucket);
        Scratch temp(init_,destroy_);
        store(temp.child,C::parent.offset,owner);
        populate_(temp.child);
        if (group.get(source,id)!=target) return false;
        replace(target,temp);
        return true;
    }
};
}
