#pragma once
#include "region_child_ornaments.h"
#include "region_replacements.h"
#include <memory>

namespace nmb::region::children {
// One named PerRegion row. Native vector assignment duplicates inherited
// entries, so neither the XML cursor nor parent data is retained.
class OrnamentRow {
    using Action=void(*)(Byte*);
    using Copy=void(*)(Byte*,const Byte*);
    using Decode=void(*)(Byte*,Byte*,const Byte*);
    using Default=const Byte*(*)();
    alignas(16) Byte row_[0x130]{};
    Action destroy_;
    Byte* code_;
    NmbRegionAddition identity_;
    std::array<std::vector<uint64_t>,8> storage_;
    OrnamentRow(Byte* code,const NmbRegionAddition& identity)
        :destroy_(reinterpret_cast<Action>(code+0x2181bb0)),code_(code),identity_(identity) {
        auto init=reinterpret_cast<Action>(code+0x2181b60);
        for (size_t j=0;j<4;++j) init(row_+j*0x48);
    }
public:
    OrnamentRow(const OrnamentRow&)=delete;
    OrnamentRow& operator=(const OrnamentRow&)=delete;
    ~OrnamentRow() {
        if (destroy_) for (size_t j=4;j;--j) destroy_(row_+(j-1)*0x48);
    }
    Ornaments::Row view() const {return Ornaments::Row(row_);}

    // Retained rows may outlive the loader thread and the game allocator.
    // Copy all vectors before releasing any native storage. Rebind even
    // empty vectors, since a cleared native vector may still have capacity.
    bool retain() {
        if (!destroy_) return true;
        Byte copy[sizeof row_];
        memcpy(copy,row_,sizeof copy);
        for (size_t j=0;j<storage_.size();++j) {
            auto field=copy+0x48*(j/2)+(j%2?0x28:0);
            auto first=read<uintptr_t>(field,0),last=read<uintptr_t>(field,8);
            auto limit=read<uintptr_t>(field,16);
            if (first>last || last>limit || (!first && limit) || (last-first)%8) return false;
            auto& data=storage_[j];
            data.resize((last-first)/8);
            if (!data.empty()) memcpy(data.data(),reinterpret_cast<const void*>(first),last-first);
            auto start=data.empty()?nullptr:data.data();
            auto end=start?start+data.size():nullptr;
            memcpy(field,&start,8);
            memcpy(field+8,&end,8);
            memcpy(field+16,&end,8);
        }
        for (size_t j=4;j;--j) destroy_(row_+(j-1)*0x48);
        destroy_=nullptr;
        memcpy(row_,copy,sizeof copy);
        return true;
    }

    // Cursor on Ornaments, private stack mode only. Caller pins one
    // immutable registration generation throughout the inheritance chain.
    static std::unique_ptr<OrnamentRow> parse(Byte* image,bool isSteam,Byte* reader,
        const RegionTable& names,uint16_t ordinal,const OrnamentRow* parent=nullptr) {
        if (!image || !reader || !reader[0x91] || names.count>names.rows.size() ||
            ordinal<8 || ordinal-8u>=names.count) return {};
        auto code=image+(isSteam?0x39b0:0);
        auto& name=names.rows[ordinal-8];
        if (name.ordinal!=ordinal || !name.name[0] || !memchr(name.name,0,sizeof name.name) ||
            !name.owner[0] || !memchr(name.owner,0,sizeof name.owner) || name.id!=ordinal+4u) return {};
        if (parent) {
            // Different worlds can reuse a numeric slot for different claims.
            const auto& prior=parent->identity_;
            if (parent->code_!=code || prior.ordinal!=ordinal || prior.id!=name.id ||
                strcmp(prior.name,name.name) || strcmp(prior.owner,name.owner)) return {};
        }
        auto source=parent?parent->row_:reinterpret_cast<Default>(code+0x2183130)();
        if (!source) return {};
        auto result=std::unique_ptr<OrnamentRow>(new OrnamentRow(code,name));
        auto enter=reinterpret_cast<decltype(replacements::XmlColumns::enter)>(image+0x8c250);
        auto leave=replacements::XmlColumns::leave;
        auto initial=read<const Byte*>(reader,0x20);
        auto depth=read<uintptr_t>(reader,16)-read<uintptr_t>(reader,8);
        reinterpret_cast<Copy>(code+0x2182cd0)(result->row_,source);
        if (enter(reader,"PerRegion",0)) {
            if (enter(reader,name.name,0)) {
                reinterpret_cast<Decode>(code+0x2182ee0)(result->row_,reader,source);
                if (!leave(reader)) return {};
            }
            if (!leave(reader)) return {};
        }
        if (read<const Byte*>(reader,0x20)!=initial ||
            read<uintptr_t>(reader,16)-read<uintptr_t>(reader,8)!=depth) return {};
        return result;
    }
};
}
