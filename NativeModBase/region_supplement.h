#pragma once
#include "region_replacements.h"
#include "region_defense.h"
#include <memory>
#include <mutex>
#include <unordered_map>

namespace nmb::region::supplement {
using Byte=unsigned char;
using Config=anno1800::game::RegionConstructionAI;
struct Item { uint32_t product; int32_t count[6]; };
struct Header { const Item *begin{},*end{},*limit{}; };
static_assert(sizeof(Item)==0x1c && sizeof(Header)==0x18);
struct Rows {
    std::array<std::vector<Item>,24> added;
    std::span<const Item> at(unsigned ordinal) const {
        if (ordinal<8 || ordinal>=32) return {};
        return added[ordinal-8];
    }
    template<class Invoke>
    void run(const Byte* pc,const Byte* context,const Byte* config,unsigned ordinal,Invoke invoke) const {
        // Only this original call maps a WORD above 7 to list index 1.
        // Leave the actual owner, context and its Moderate vector untouched.
        constexpr auto main=Config::mainMaterials.offset;
        constexpr auto field=Config::supplementSessionAdditions.offset;
        static_assert(main+sizeof(Header)==field);
        alignas(8) Byte local[field+2*sizeof(Header)]{};
        memcpy(local+main,config+main,sizeof(Header));
        auto items=at(ordinal);
        Header selected{};
        if (!items.empty()) selected={items.data(),items.data()+items.size(),items.data()+items.size()};
        memcpy(local+field+sizeof(Header),&selected,sizeof selected);
        defense::DemandScope::run(pc,context,config,local,invoke);
    }
};

class Catalog {
    using Snapshot=std::shared_ptr<const Rows>;
    using Xml=replacements::XmlColumns;
    using Read=void(*)(Header*,Byte*,const Header*);
    using Copy=void(*)(Header*,const Item*,const Item*);
    using Drop=void(*)(Header*);
    struct Temporary {
        Header header{};
        Drop drop;
        ~Temporary(){drop(&header);}
    };
    Byte* code_;
    const RegionTable& names_;
    decltype(Xml::enter) enter_;
    const Byte *scalar_,*container_,*materials_,*economy_;
    mutable std::mutex mutex_;
    struct Entry { uint64_t revision{}; Snapshot rows; };
    std::unordered_map<const Byte*,Entry> entries_;
    uint64_t revision_{};

    Snapshot find(const Byte* field) const {
        std::lock_guard lock(mutex_);
        auto it=entries_.find(field);
        if (it!=entries_.end()) return it->second.rows;
        return {};
    }
    void publish(const Byte* field,Snapshot rows) {
        std::lock_guard lock(mutex_);
        if (rows) entries_.insert_or_assign(field,Entry{++revision_,std::move(rows)});
        else entries_.erase(field);
    }
    static bool capture(std::vector<Item>& dst,Header src) {
        auto first=reinterpret_cast<uintptr_t>(src.begin),last=reinterpret_cast<uintptr_t>(src.end);
        if (last<first || last>reinterpret_cast<uintptr_t>(src.limit) || (last-first)%sizeof(Item) ||
            (!first && last) || first%alignof(Item)) return false;
        dst.resize((last-first)/sizeof(Item));
        if (last!=first) memcpy(dst.data(),src.begin,last-first);
        return true;
    }
    Snapshot inherited(const Byte* source) const {
        auto rows=find(source);
        if (rows || (source!=container_ && source!=materials_ && source!=economy_)) return rows;
        // An offline or cold static default may predate the worker. Only
        // accept a completely empty stock table and empty scalar here.
        const Header empty[8]{};
        if (memcmp(source,empty,sizeof empty) || memcmp(scalar_,empty,sizeof(Header))) return {};
        return std::make_shared<Rows>();
    }
    Snapshot defaults() const {
        Header scalar{};
        memcpy(&scalar,scalar_,sizeof scalar);
        auto rows=std::make_shared<Rows>();
        if (names_.count>rows->added.size()) return {};
        for (size_t j=0;j<names_.count;++j)
            if (!capture(rows->added[j],scalar)) return {};
        return rows;
    }
public:
    static constexpr auto tableOffset=Config::supplementSessionAdditions.offset;
    Catalog(Byte* image,bool steam,const RegionTable& names)
        :code_(image+(steam?0x39b0:0)),names_(names),
         enter_(reinterpret_cast<decltype(Xml::enter)>(image+0x8c250)),
         scalar_(image+(steam?0x6425310:0x64200e0)),container_(scalar_+0x20),
         materials_(scalar_+0x108),economy_(scalar_+0x2c0) {}
    Snapshot get(const Byte* config) const { return config?find(config+tableOffset):nullptr; }
    void retire(const Byte* target) { publish(target,{}); }
    void initialize(const Byte* target) { publish(target,defaults()); }
    void assign(const Byte* target,const Byte* source) { publish(target,inherited(source?source:container_)); }
    void decode(const Byte* target,const Byte* source,Byte* reader) {
        auto parent=source?inherited(source):defaults();
        uint64_t revision;
        {
            std::lock_guard lock(mutex_);
            revision=++revision_;
            entries_.insert_or_assign(target,Entry{revision,{}});
        }
        auto finish=[&](Snapshot rows) {
            std::lock_guard lock(mutex_);
            auto it=entries_.find(target);
            if (it!=entries_.end() && it->second.revision==revision)
                it->second.rows=std::move(rows);
        };
        if (!parent || names_.count>parent->added.size()) return;
        if (!enter_(reader,"PerRegion",0)) return finish(parent);
        auto rows=std::make_shared<Rows>(*parent);
        for (size_t j=0;j<names_.count;++j) {
            const auto& name=names_.rows[j];
            if (name.ordinal!=8+j || name.id!=12+j || !name.name[0] ||
                !memchr(name.name,0,sizeof name.name)) return;
            if (!enter_(reader,name.name,0)) continue;
            auto inherited=parent->at(name.ordinal);
            Header base{};
            Temporary temp{{},reinterpret_cast<Drop>(code_+0x217cdc0)};
            if (!inherited.empty()) {
                auto end=inherited.data()+inherited.size();
                base={inherited.data(),end,end};
                reinterpret_cast<Copy>(code_+0x221c3f0)(&temp.header,base.begin,base.end);
            }
            reinterpret_cast<Read>(code_+0x217cde0)(&temp.header,reader,&base);
            if (!Xml::leave(reader) || !capture(rows->added[j],temp.header)) return;
        }
        if (Xml::leave(reader)) finish(std::move(rows));
    }
};
}
