#pragma once
#include "region_child_maps.h"
#include <cmath>
#include <unordered_map>
#include <vector>

namespace nmb::region::children {
// The native dependency walker has no recursion guard. Validate the
// chosen producers before changing any child map. The owner's list and
// hash index must describe the same immutable, fully constructed nodes.
class ProductionGraph {
    using C=anno1800::game::RegionConstructionChild;
    using R=anno1800::game::RegionConstructionRuntime;
    using B=anno1800::game::RegionConstructionBuilding;
    using Action=void(*)(Byte*);
    BuildingMaps maps_;
    Action requirements_,links_;
    struct Producer {
        const Byte* node;
        size_t incoming{};
        size_t paths{1},depth{1};
    };
    static const Byte* inputs(const Byte* node,int32_t count) {
        return count>10?read<const Byte*>(node,B::inputs.offset):node+B::inputs.offset;
    }

    static bool bounded(Byte* child) {
        auto parent=read<const Byte*>(child,C::parent.offset);
        auto end=read<const Byte*>(parent,R::endNode.offset);
        auto mask=1u<<read<uint16_t>(child,C::ordinal.offset);
        std::unordered_map<uint32_t,Producer> chosen;
        for (auto node=read<const Byte*>(end,0);node!=end;node=read<const Byte*>(node,B::next.offset)) {
            // The second pass scans every building, even outside the mask.
            auto count=read<int32_t>(node,B::inputCount.offset);
            if (count<0 || !inputs(node,count) || !BuildingMaps::indexed(parent,node)) return false;
            auto key=read<uint32_t>(node,B::primary.offset);
            if (!key || !(read<uint32_t>(node,B::regions.offset)&mask)) continue;
            auto [entry,added]=chosen.try_emplace(key,Producer{node});
            if (!added && BuildingMaps::replaces(read<uint32_t>(node,B::building.offset)))
                entry->second.node=node;
        }
        auto visit=[&](const Byte* node,auto edge) {
            auto count=read<int32_t>(node,B::inputCount.offset);
            auto data=inputs(node,count);
            for (int32_t j=0;j<count;++j) {
                auto it=chosen.find(read<uint32_t>(data,8*size_t(j)));
                if (it!=chosen.end()) edge(it->second);
            }
        };
        // Private adapter budgets, not game constants. Each product is
        // also a root. Charge every edge, including repeated missing leaves.
        constexpr size_t maxCalls=1u<<20,maxDepth=128;
        if (chosen.size()>maxCalls) return false;
        size_t remaining=maxCalls-chosen.size();
        std::vector<Producer*> ready;
        ready.reserve(chosen.size());
        for (auto& item:chosen) {
            auto node=item.second.node;
            auto amount=read<float>(node,B::outputAmount.offset);
            if (!std::isfinite(amount) || amount==0) return false;
            auto count=read<int32_t>(node,B::inputCount.offset);
            if (size_t(count)>remaining) return false;
            auto data=inputs(node,count);
            for (int32_t j=0;j<count;++j)
                if (!std::isfinite(read<float>(data,8*size_t(j)+4))) return false;
            visit(node,[](Producer& p){++p.incoming;});
        }
        for (auto& item:chosen) if (!item.second.incoming) ready.push_back(&item.second);
        for (size_t j=0;j<ready.size();++j) {
            auto& current=*ready[j];
            auto count=read<int32_t>(current.node,B::inputCount.offset);
            if (count && (current.depth>=maxDepth || size_t(count)>remaining/current.paths)) return false;
            remaining-=size_t(count)*current.paths;
            visit(current.node,[&](Producer& p){
                p.paths+=current.paths;
                if (p.depth<=current.depth) p.depth=current.depth+1;
                if (!--p.incoming) ready.push_back(&p);
            });
        }
        return ready.size()==chosen.size();
    }
public:
    ProductionGraph(Byte* image,bool isSteam)
        :maps_(image,isSteam),
         requirements_(reinterpret_cast<Action>(image+(isSteam?0x18d2220:0x18ce860))),
         links_(reinterpret_cast<Action>(image+(isSteam?0x18d3920:0x18cff60))) {}

    // Only during serialized setup, after list selection and streets.
    // Keep the original accumulation order and its nonregional link scan.
    bool build(Group& group,Source source,Identity id) const {
        return build(group,source,id,[](Byte*){return true;});
    }
    template<class Prepare>
    bool build(Group& group,Source source,Identity id,Prepare prepare) const {
        auto child=group.get(source,id);
        if (!maps_.validatePrimary(child)) return false;
        // Bound host traversal before the first list or street write.
        // Leave native allocation failures to the original caller.
        try {
            if (!bounded(child)) return false;
        } catch (const std::bad_alloc&) {return false;}
        if (!prepare(child) || group.get(source,id)!=child || !maps_.primary(child)) return false;
        requirements_(child);
        links_(child);
        return group.get(source,id)==child;
    }
};
}
