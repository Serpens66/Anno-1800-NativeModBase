#pragma once
#include "region_pool_xml.h"
#include <memory>

namespace nmb::region::generation {
using Byte=unsigned char;
struct Limits {
    uint32_t minimum{},maximum{};
    bool operator==(const Limits&) const=default;
};
using Sizes=std::array<Limits,3>;
static_assert(sizeof(Sizes)==0x18);
enum class Source { Generator, Object };
struct ParentResult {
    const Byte* property{};
    bool resolved{};
};

// A column lives outside the three native 0xC0 rows. The caller supplies
// the exact parent or initialized default for this property and XML pass.
class Columns {
    Source source_;
    // The catalog owns its decoded columns. The reverse link must
    // expire with that catalog even when a reader retains a snapshot.
    std::weak_ptr<const RegionTable> ticket_;
    const void* owner_{};
    struct Column {std::array<Sizes,3> amounts{}; uint32_t decoration{};};
    std::array<Column,24> data_{};
    using Leaf=void(*)(Sizes*,Byte*,const Sizes*);
public:
    struct Identity {
        Source source;
        const void* property;
        const RegionTable* names;
    };
    template<class Catalog>
    Columns(Source source,const std::shared_ptr<Catalog>& ticket):source_(source) {
        if (ticket) ticket_=std::shared_ptr<const RegionTable>(ticket,&ticket->regions());
    }
    std::shared_ptr<const Columns> copyTo(const Byte* source,const Byte* target,const void* owner) const {
        if (!target || source!=owner_ || !source || source==target || ticket_.expired()) return {};
        const void* actual{};
        memcpy(&actual,target+sizeof(void*),sizeof actual);
        if (actual!=owner || memcmp(source,target,sizeof(void*))) return {};
        auto copy=std::make_shared<Columns>(*this);
        copy->owner_=target;
        return copy;
    }
    bool matches(Identity id) const noexcept {
        return owner_ && id.property==owner_ && source_==id.source && id.names && ticket_.lock().get()==id.names;
    }
    std::optional<Limits> select(Identity id,unsigned ordinal,unsigned amount,unsigned size) const noexcept {
        auto hold=ticket_.lock();
        if (!hold || ordinal<8 || ordinal-8>=data_.size() || !matches(id) || ordinal-8>=id.names->count || amount>=3 || size>=3)
            return std::nullopt;
        return data_[ordinal-8].amounts[amount][size];
    }
    std::optional<uint32_t> decoration(Identity id,unsigned ordinal) const noexcept {
        auto hold=ticket_.lock();
        if (!hold || source_!=Source::Generator || ordinal<8 || ordinal-8>=data_.size() || !matches(id) || ordinal-8>=id.names->count)
            return std::nullopt;
        return data_[ordinal-8].decoration;
    }

    using Defaults=std::array<Sizes,24>;
    // Default matrices are process data. A second registry load can
    // omit the entire section, leaving the previous stock rows in place.
    struct Seed {
        const Byte* image{};
        const Byte* matrix{};
        std::array<Sizes,8> stock{};
        RegionTable names{};
        Defaults rows{};
        Sizes common{};
        bool restore(const Byte* base,const RegionTable& active,Defaults& result) const noexcept {
            if (base!=image || !matrix || names.count>rows.size() || active.count>rows.size() ||
                memcmp(matrix,stock.data(),sizeof stock)) return false;
            // New names receive only the common island sizes. Never
            // borrow a named override from the same slot or another mod.
            result.fill(common);
            for (size_t i=0;i<active.count;++i) {
                for (size_t j=0;j<names.count;++j) {
                    const auto& a=active.rows[i];
                    const auto& b=names.rows[j];
                    if (!strncmp(a.owner,b.owner,sizeof a.owner) && !strncmp(a.name,b.name,sizeof a.name)) {
                        result[i]=rows[j];
                        break;
                    }
                }
            }
            return true;
        }
    };
    // DefaultContainerValues has one Region row for all three amounts.
    // The native tail reader already applied ContainerValues/Region to
    // the common size row before visiting individual Region children.
    static std::optional<Defaults> defaults(Source source,const RegionTable& names,
                                             Byte* reader,Byte* image,bool steam,Sizes& common) {
        if (!reader || !reader[0x91] || !image || names.count>24) return {};
        auto delta=steam?0x39b0:0;
        auto get=reinterpret_cast<const Sizes*(*)()>(image+delta+
            (source==Source::Generator?0x22a75c0:0x2356080));
        auto leaf=reinterpret_cast<Leaf>(image+delta+(source==Source::Generator?0x22a7380:0x2355e40));
        auto enter=reinterpret_cast<decltype(replacements::XmlColumns::enter)>(image+0x8c250);
        Defaults rows{};
        memcpy(&common,get(),sizeof common);
        rows.fill(common);
        PoolCursor root(reader);
        if (enter(reader,"Region",0)) {
            for (size_t j=0;j<names.count;++j) {
                if (!enter(reader,names.rows[j].name,0)) continue;
                PoolCursor saved(reader);
                leaf(&rows[j],reader,&common);
                if (!saved.restored() || !replacements::XmlColumns::leave(reader)) return {};
            }
            if (!replacements::XmlColumns::leave(reader)) return {};
        }
        if (!root.restored()) return {};
        return rows;
    }
    void initialize(const Defaults& rows,Byte* image,bool steam) noexcept {
        auto count=source_==Source::Generator?
            *reinterpret_cast<const uint32_t*(*)()>(image+(steam?0x22ab660:0x22a7cb0))():0u;
        for (size_t j=0;j<data_.size();++j) {
            data_[j].amounts.fill(rows[j]);
            data_[j].decoration=count;
        }
    }

    // Read relative to the property, using the same scalar decoder and
    // IslandSize reader as the corresponding eight original rows.
    template<class Current>
    std::optional<Columns> read(const void* property,const void* inherited,Byte* reader,
                                Byte* image,bool steam,Current current) const {
        if (!property || property==inherited || owner_!=inherited) return std::nullopt;
        auto locked=ticket_.lock();
        if (!reader || !reader[0x91] || !image ||
            !locked || current()!=locked.get() || locked->count>data_.size()) return std::nullopt;
        using Xml=replacements::XmlColumns;
        Xml xml{reinterpret_cast<decltype(Xml::enter)>(image+0x8c250),
                reinterpret_cast<decltype(Xml::number)>(image+0x90840)};
        auto leaf=reinterpret_cast<Leaf>(image+(steam?0x39b0:0)+
            (source_==Source::Generator?0x22a7380:0x2355e40));
        const auto& names=*locked;
        PoolCursor root(reader);
        auto result=*this;
        result.owner_=property;
        constexpr const char* amounts[]{"Low","Medium","High"};
        auto leave=[&]{return replacements::XmlColumns::leave(reader);};
        auto matrix=source_==Source::Generator?"MineSlotCountPerResourceAmount":"MapGeneratorSlotCountOverride";
        if (xml.enter(reader,matrix,0)) {
            for (size_t amount=0;amount<3;++amount) {
                if (!xml.enter(reader,amounts[amount],0)) continue;
                if (xml.enter(reader,"Region",0)) {
                    for (size_t j=0;j<names.count;++j) {
                        if (!xml.enter(reader,names.rows[j].name,0)) continue;
                        PoolCursor row(reader);
                        leaf(&result.data_[j].amounts[amount],reader,&data_[j].amounts[amount]);
                        if (!row.restored() || !leave()) return std::nullopt;
                    }
                    if (!leave()) return std::nullopt;
                }
                if (!leave()) return std::nullopt;
            }
            if (!leave()) return std::nullopt;
        }
        if (source_==Source::Generator && xml.enter(reader,"MaxDecorationIslands",0)) {
            for (size_t j=0;j<names.count;++j) {
                if (!xml.enter(reader,names.rows[j].name,0)) continue;
                xml.number(reader,"Count",&result.data_[j].decoration);
                if (!leave()) return std::nullopt;
            }
            if (!leave()) return std::nullopt;
        }
        if (!root.restored() || current()!=&names) return std::nullopt;
        return result;
    }
};

}
