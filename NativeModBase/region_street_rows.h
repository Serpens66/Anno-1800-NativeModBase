#pragma once
#include "region_child_config.h"
#include "region_pool_xml.h"

namespace nmb::region::children {
enum class StreetSource { Balancing };

// Asset 141032 has no space after its eight RegionStreets rows.
// Keep plain values in the same pass as the property's native owner.
class StreetRows {
    std::array<Streets,24> rows_{};
public:
    const Streets* get(unsigned ordinal) const noexcept {
        return ordinal>=8 && ordinal<32?&rows_[ordinal-8]:nullptr;
    }
    bool decode(Byte* image,bool isSteam,Byte* reader,const RegionTable& names,const StreetRows* parent) {
        if (!image || !reader || !reader[0x91] || names.count>rows_.size()) return false;
        using Xml=replacements::XmlColumns;
        using Default=const Streets*(*)();
        using Leaf=void(*)(Streets*,Byte*);
        auto code=image+(isSteam?0x39b0:0);
        auto enter=reinterpret_cast<decltype(Xml::enter)>(image+0x8c250);
        auto leaf=reinterpret_cast<Leaf>(code+0x225b800);
        // Reset inherits the entire row even if RegionStreets is absent.
        if (parent) rows_=parent->rows_;
        else rows_.fill(*reinterpret_cast<Default>(code+0x225b8d0)());
        PoolCursor root(reader);
        if (enter(reader,"RegionStreets",0)) {
            for (size_t j=0;j<names.count;++j) {
                if (names.rows[j].ordinal!=j+8) return false;
                if (!enter(reader,names.rows[j].name,0)) continue;
                PoolCursor saved(reader);
                leaf(&rows_[j],reader);
                if (!saved.restored() || !Xml::leave(reader)) return false;
            }
            if (!Xml::leave(reader)) return false;
        }
        return root.restored();
    }
};
}
