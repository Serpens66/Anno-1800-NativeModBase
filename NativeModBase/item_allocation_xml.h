#pragma once
#include "enum_sources_api.h"
#include "region_pool_xml.h"
#include "unique_types.h"
#include <span>

namespace nmb::item_allocation {
using Byte=unsigned char;
using Addition=NmbItemAllocationAddition;

// One checked process table per pinned asset pass. Save ordinals have
// already been translated by the module before reaching this boundary.
class Names {
    std::array<Addition,21> rows_{};
    size_t count_{};
    Byte* image_;
    bool steam_;
    Names(Byte* image,bool steam):image_(image),steam_(steam) {}
public:
    static std::shared_ptr<const Names> create(Byte* image,bool steam,std::span<const Addition> tail) {
        if (!image || tail.empty() || tail.size()>21) return {};
        auto names=std::shared_ptr<Names>(new Names(image,steam));
        auto stock=image+(steam?0x52d1090:0x52cd630);
        for (auto& input:tail) {
            auto i=names->count_;
            auto& row=names->rows_[i];
            if (!unique_types::read(&input,&row,sizeof row) || row.ordinal!=43+i || row.id!=57+i ||
                !row.owner[0] || !memchr(row.owner,0,sizeof row.owner) ||
                !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,row.owner,-1,nullptr,0) ||
                !row.name[0] || !memchr(row.name,0,sizeof row.name)) return {};
            for (const auto* p=reinterpret_cast<const unsigned char*>(row.owner);*p;++p)
                if (*p<32 || *p==127) return {};
            for (auto p=row.name;*p;++p)
                if (!(*p=='_' || (*p>='a' && *p<='z') || (*p>='A' && *p<='Z') ||
                    (p!=row.name && *p>='0' && *p<='9'))) return {};
            using unique_types::sameName;
            if (sameName(row.name,"invalid") || sameName(row.name,"count")) return {};
            for (size_t j=0;j<i;++j) if (sameName(row.name,names->rows_[j].name)) return {};
            for (size_t j=0;j<43;++j) {
                const char* text{};
                char value[64]{};
                if (!unique_types::read(stock+8*j,&text,sizeof text) ||
                    !unique_types::read(text,value,sizeof value) || !memchr(value,0,sizeof value) ||
                    sameName(row.name,value)) return {};
            }
            ++names->count_;
        }
        return names;
    }
    Byte* image() const { return image_; }
    bool steam() const { return steam_; }
    std::span<const Addition> rows() const { return {rows_.data(),count_}; }
};

struct Text { uint32_t text,search; };
static_assert(sizeof(Text)==8);
template<class Cell> class Columns {
    static constexpr bool texts=std::is_same_v<Cell,Text>;
    static_assert(texts || std::is_same_v<Cell,uint32_t>);
    static constexpr size_t offset=texts?0x170:0x3c;
    std::shared_ptr<const Names> names_;
    const Byte* property_;
    std::array<Cell,64> rows_{};
    Columns(std::shared_ptr<const Names> names,const Byte* property):names_(names),property_(property) {
        memcpy(rows_.data(),property+offset,43*sizeof(Cell));
    }
public:
    const Cell* at(size_t index) const {
        return index<43+names_->rows().size()?&rows_[index]:nullptr;
    }
    // Only usable for the bounded read of this column. The original
    // ItemConfig remains the sole owner of its adjacent icon vector.
    struct Projection {
        Byte unused[offset]{};
        std::array<Cell,64> rows{};
    };
    static_assert(offsetof(Projection,rows)==offset);
    Projection project() const { return {{},rows_}; }

    // Observe the two original resolver calls (reset and XML). Repeating
    // ItemConfig's lookup would also repeat a write inside the resolver.
    class Read {
        inline static thread_local Read* active_{};
        Read* previous_;
        const Byte* property_;
        const Byte* inherited_{};
        std::array<const void*,2> returns_{};
        unsigned calls_{};
        bool valid_{true};
    public:
        explicit Read(const Byte* property):previous_(active_),property_(property) { active_=this; }
        Read(const Read&)=delete;
        ~Read() { active_=previous_; }
        static void observe(const Byte* property,const Byte* inherited,const void* caller) noexcept {
            auto frame=active_;
            if (!frame || frame->property_!=property) return;
            if (frame->calls_ && frame->inherited_!=inherited) frame->valid_=false;
            if (frame->calls_>=frame->returns_.size()) { frame->valid_=false; return; }
            frame->inherited_=inherited;
            frame->returns_[frame->calls_++]=caller;
        }
        const Byte* inherited() const noexcept { return inherited_; }
        // Both property and parent must stay pinned through this call.
        std::unique_ptr<Columns> afterRead(bool success,std::shared_ptr<const Names> names,
                                           Byte* reader,const Columns* parent) const {
            if (!success || active_!=this || !valid_ || calls_!=2 || !names || !property_) return {};
            auto reset=texts?(names->steam()?0x22971e0:0x2293830):(names->steam()?0x21ec742:0x21e8d92);
            auto binder=texts?(names->steam()?0x22978dc:0x2293f2c):(names->steam()?0x21eca60:0x21e90b0);
            if (returns_[0]!=names->image()+reset || returns_[1]!=names->image()+binder) return {};
            const Byte* table{};
            memcpy(&table,property_,sizeof table);
            const auto expected=texts?(names->steam()?0x52ebdd0:0x52e4fc8):(names->steam()?0x52db020:0x52d7670);
            if (table!=names->image()+expected) return {};
            return decode(names,reader,property_,inherited_,parent);
        }
    };

    // Called after the original XML reader (including virtual reset).
    // Pass the actual inherited property and its pinned companion together.
    static std::unique_ptr<Columns> decode(std::shared_ptr<const Names> names,Byte* reader,
        const Byte* property,const Byte* inherited,const Columns* parent) {
        if (!names || !reader || !reader[0x91] || !property || bool(inherited)!=bool(parent) ||
            (parent && (parent->names_!=names || parent->property_!=inherited || property==inherited))) return {};
        auto result=std::unique_ptr<Columns>(new Columns(names,property));
        auto image=names->image();
        if (parent) std::copy_n(parent->rows_.begin()+43,names->rows().size(),result->rows_.begin()+43);
        else {
            // Reset has initialized the game's shared row, even when the XML group is absent.
            Cell initial;
            auto rva=texts?(names->steam()?0x642ac48:0x6425a18):(names->steam()?0x6428404:0x64231d4);
            memcpy(&initial,image+rva,sizeof initial);
            std::fill_n(result->rows_.begin()+43,names->rows().size(),initial);
        }
        using Xml=region::replacements::XmlColumns;
        Xml xml{reinterpret_cast<decltype(Xml::enter)>(image+0x8c250),
                reinterpret_cast<decltype(Xml::number)>(image+0x90840)};
        region::PoolCursor cursor(reader);
        if (xml.enter(reader,texts?"AllocationText":"AllocationWeightUpgrade",0)) {
            for (auto& entry:names->rows()) {
                if (!xml.enter(reader,entry.name,0)) continue;
                auto& row=result->rows_[entry.ordinal];
                if constexpr (texts) {
                    xml.number(reader,"Text",&row.text);
                    xml.number(reader,"ItemSearchText",&row.search);
                } else xml.number(reader,"AdditionalWeight",&row);
                if (!Xml::leave(reader)) return {};
            }
            if (!Xml::leave(reader)) return {};
        }
        if (!cursor.restored()) return {};
        return result;
    }
    std::unique_ptr<Columns> copyTo(const Byte* source,const Byte* target,const void* owner) const {
        if (source!=property_ || !target || target==source || !owner) return {};
        const void* actual{};
        memcpy(&actual,target+8,sizeof actual);
        if (actual!=owner || memcmp(source,target,sizeof(void*)) ||
            memcmp(source+offset,rows_.data(),43*sizeof(Cell)) ||
            memcmp(target+offset,rows_.data(),43*sizeof(Cell))) return {};
        auto clone=std::unique_ptr<Columns>(new Columns(*this));
        clone->property_=target;
        return clone;
    }
};
using Texts=Columns<Text>;
using Weights=Columns<uint32_t>;
}
