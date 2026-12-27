#pragma once
#include "region_reward_pass.h"

namespace nmb::region::generation {
using Byte=unsigned char;
struct Limits {
    uint32_t minimum{},maximum{};
    bool operator==(const Limits&) const=default;
};
using Sizes=std::array<Limits,3>;
static_assert(sizeof(Sizes)==0x18);
enum class Source { Generator, Object };

// A column lives outside the three native 0xC0 rows. The caller supplies
// the exact parent or initialized default for this property and XML pass.
class Columns {
    Source source_;
    RewardPass::Ticket ticket_;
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
    Columns(Source source,RewardPass::Ticket ticket):source_(source),ticket_(std::move(ticket)){}
    bool matches(Identity id) const noexcept {
        return owner_ && id.property==owner_ && source_==id.source && ticket_ && &ticket_->regions()==id.names;
    }
    std::optional<Limits> select(Identity id,unsigned ordinal,unsigned amount,unsigned size) const noexcept {
        if (ordinal<8 || ordinal-8>=data_.size() || !matches(id) || ordinal-8>=id.names->count || amount>=3 || size>=3)
            return std::nullopt;
        return data_[ordinal-8].amounts[amount][size];
    }
    std::optional<uint32_t> decoration(Identity id,unsigned ordinal) const noexcept {
        if (source_!=Source::Generator || ordinal<8 || ordinal-8>=data_.size() || !matches(id) || ordinal-8>=id.names->count)
            return std::nullopt;
        return data_[ordinal-8].decoration;
    }

    // Read relative to the property, using the same scalar decoder and
    // IslandSize reader as the corresponding eight original rows.
    template<class Current>
    std::optional<Columns> read(const void* property,const void* inherited,Byte* reader,
                                Byte* image,bool steam,Current current) const {
        if (!property || property==inherited || owner_!=inherited) return std::nullopt;
        if (!reader || !reader[0x91] || !image ||
            !ticket_ || current()!=&ticket_->regions() || ticket_->regions().count>data_.size()) return std::nullopt;
        using Xml=replacements::XmlColumns;
        Xml xml{reinterpret_cast<decltype(Xml::enter)>(image+0x8c250),
                reinterpret_cast<decltype(Xml::number)>(image+0x90840)};
        auto leaf=reinterpret_cast<Leaf>(image+(steam?0x39b0:0)+
            (source_==Source::Generator?0x22a7380:0x2355e40));
        const auto& names=ticket_->regions();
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
