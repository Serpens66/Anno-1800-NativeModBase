#pragma once
#include "region_pool_xml.h"
#include "layouts/offsets.h"

namespace nmb::region {
// Within one asset pass, the game's own resolver chooses the source
// (including a grandparent when the immediate parent lacks 2BA).
class RegionalRewards final {
    using Byte=unsigned char;
    static constexpr auto offset=anno1800::game::RegionRewardPool::rewardPools.offset;
    const Byte *property_,*code_;
    RegionTable names_;
    std::array<uint32_t,32> pools_{};
    RegionalRewards(const Byte* property,const Byte* code,const RegionTable& names)
        :property_(property),code_(code),names_(names) {}
public:
    static std::unique_ptr<RegionalRewards> decode(Byte* image,bool steam,Byte* reader,
        const RegionTable& names,const Byte* property,const RegionalRewards* parent) {
        if (!image || !reader || !reader[0x91] || !property) return {};
        const RegionTable checked=names;
        if (checked.count && !checked.validForXml()) return {};
        auto code=image+(steam?0x39b0:0);
        auto source=reinterpret_cast<const Byte*(*)(const Byte*)>(code+0x2365070)(property);
        if (source==property || source!=(parent?parent->property_:nullptr)) return {};
        if (parent) {
            if (parent->code_!=code || parent->names_.count!=checked.count ||
                memcmp(source+offset,parent->pools_.data(),32)) return {};
            for (size_t i=0;i<checked.count;++i) {
                auto& a=checked.rows[i];
                auto& b=parent->names_.rows[i];
                if (a.id!=b.id || a.ordinal!=b.ordinal || strcmp(a.name,b.name) || strcmp(a.owner,b.owner)) return {};
            }
        }
        auto result=std::unique_ptr<RegionalRewards>(new RegionalRewards(property,code,checked));
        auto& rows=result->pools_;
        if (parent) rows=parent->pools_;
        memcpy(rows.data(),property+offset,32);
        using Xml=replacements::XmlColumns;
        Xml xml{reinterpret_cast<decltype(Xml::enter)>(image+0x8c250),
                reinterpret_cast<decltype(Xml::number)>(image+0x90840)};
        PoolCursor cursor(reader);
        if (xml.enter(reader,"RewardPools",0)) {
            for (size_t i=0;i<checked.count;++i) {
                if (!xml.enter(reader,checked.rows[i].name,0)) continue;
                xml.number(reader,"RewardPool",&rows[i+8]);
                if (!Xml::leave(reader)) return {};
            }
            if (!Xml::leave(reader)) return {};
        }
        if (!cursor.restored()) return {};
        return result;
    }

    // Called with both properties pinned across the original slot-8
    // invocation. Never attach extra columns to a different clone.
    std::unique_ptr<RegionalRewards> copyTo(const Byte* source,const Byte* target,const void* owner) const {
        if (source!=property_ || !target || target==source) return {};
        const void* actual{};
        memcpy(&actual,target+sizeof(void*),sizeof actual);
        if (owner!=actual || memcmp(source,target,sizeof(void*)) ||
            memcmp(target+offset,pools_.data(),32) || memcmp(source+offset,pools_.data(),32)) return {};
        auto result=std::unique_ptr<RegionalRewards>(new RegionalRewards(target,code_,names_));
        result->pools_=pools_;
        return result;
    }

    // The validation loop calls its predicate even for an empty cell.
    // Keep the registered count beside the cells for recursive walks.
    class Walk {
        struct View {
            uint32_t count,padding[3];
            std::array<uint32_t,32> pools;
            uint32_t empty;
        };
        static_assert(offsetof(View,pools)==offset && offsetof(View,empty)==offset+32*4);
        View view_{};
        const Byte* property_{};
    public:
        Walk()=default;
        explicit Walk(const RegionalRewards& row)
            :view_{8+row.names_.count,{},row.pools_,0},property_(row.property_) {}
        const Byte* project(const Byte* property) const noexcept {
            return property && property==property_?reinterpret_cast<const Byte*>(&view_):nullptr;
        }

        // Sequential walks observe every stock cell, including zero GUIDs.
        // Keep the ordinal-indexed resolver view intact for direct selections.
        const Byte* enumerate(const Byte* property,Walk& scratch,uint32_t mask) const noexcept {
            if (!property || property!=property_) return nullptr;
            if (mask==UINT32_MAX) return project(property);
            auto& out=scratch.view_;
            out={8,{},{},0};
            memcpy(out.pools.data(),view_.pools.data(),8*sizeof(uint32_t));
            for (unsigned i=8;i<view_.count;++i)
                if (mask&(1u<<i)) out.pools[out.count++]=view_.pools[i];
            return reinterpret_cast<const Byte*>(&out);
        }

        // Only a pinned native 2BA result is valid here. Preserve all stock
        // GUIDs when the matching catalog is unavailable. No extra reads.
        const Byte* stock(const Byte* property) noexcept {
            if (!property) return nullptr;
            view_={8,{},{},0};
            property_=property;
            memcpy(view_.pools.data(),property+offset,8*sizeof(uint32_t));
            return project(property);
        }
    };

    // The resolver reads only the WORD at +18. Its signed index must
    // always be guarded when supplying a compact Walk to that caller.
    static const Byte* selectionRegion(const Byte* region) noexcept {
        if (!region) return nullptr;
        constexpr auto field=anno1800::game::RegionAsset::regionId.offset;
        uint16_t ordinal{};
        memcpy(&ordinal,region+field,sizeof ordinal);
        // The game loads the WORD again after returning from the getter.
        // Return a stable checked value even for an in-range ordinal.
        struct Index {Byte pad[field];uint16_t value;};
        static_assert(offsetof(Index,value)==field);
        static constexpr auto indices=[] {
            std::array<Index,33> result{};
            for (uint16_t i=0;i<33;++i) result[i].value=i;
            return result;
        }();
        return reinterpret_cast<const Byte*>(&indices[ordinal<32?ordinal:32]);
    }
};
}
