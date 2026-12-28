#pragma once
#include "enum_sources_api.h"
#include "layouts/offsets.h"
#include "region_pool_xml.h"
#include "unique_types.h"
#include <span>
#include <set>
#include <string>
#include <vector>

namespace nmb::item_allocation {
using Byte=unsigned char;
using Addition=NmbItemAllocationAddition;
struct Overlap { std::string owner,name; };

// Fixed names retain their ordinals across asset passes. The historical
// source fixture supplies its translated rows separately.
class Names {
    std::array<Addition,21> rows_{};
    std::vector<Overlap> overlap_,exclusive_;
    size_t count_{};
    size_t fixedExclusive_{},fixedOverlap_{};
    Byte* image_;
    bool steam_;
    Names(Byte* image,bool steam):image_(image),steam_(steam) {}
public:
    static std::shared_ptr<const Names> create(Byte* image,bool steam,std::span<const Addition> tail) {
        return allocationNames(image,steam,tail,false);
    }
    static std::shared_ptr<const Names> fixedAllocations(Byte* image,bool steam) {
        static_assert(fixed_slots::items.firstOrdinal==43 && fixed_slots::items.count==21);
        std::array<Addition,fixed_slots::items.count> rows{};
        for (size_t i=0;i<rows.size();++i) {
            if (!fixed_slots::items.name(i,rows[i].name)) return {};
            rows[i].ordinal=static_cast<uint16_t>(fixed_slots::items.firstOrdinal+i);
            rows[i].id=static_cast<uint16_t>(57+i);
        }
        return allocationNames(image,steam,rows,true);
    }
private:
    // Only the internally constructed fixed set may omit the owner.
    static std::shared_ptr<const Names> allocationNames(Byte* image,bool steam,
            std::span<const Addition> tail,bool fixed) {
        if (!image || tail.empty() || tail.size()>21) return {};
        auto names=std::shared_ptr<Names>(new Names(image,steam));
        auto stock=image+(steam?0x52d1090:0x52cd630);
        for (auto& input:tail) {
            auto i=names->count_;
            auto& row=names->rows_[i];
            if (!unique_types::read(&input,&row,sizeof row) || row.ordinal!=43+i || row.id!=57+i ||
                (!fixed && (!row.owner[0] || !memchr(row.owner,0,sizeof row.owner) ||
                !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,row.owner,-1,nullptr,0))) ||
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
public:
    // The overlap field is a separate WORD. Its process indices are
    // unrelated to the 64 allocation bits and to dataset IDs 0 through 3.
    static constexpr const char* overlapStock[]={"None","Guildhouse","Townhall","HarborOffice",
        "Postbox","PassengerKiosk","Mod1","Mod2","Mod3","Mod4","Mod5","Mod6","Mod7","Mod8",
        "Mod9","Mod10","Mod11","Mod12","Mod13","Mod14","Mod15","Mod16","Mod17","Mod18","Mod19","Mod20"};
    static constexpr size_t overlapFirst=std::size(overlapStock);
    static constexpr size_t overlapLimit=UINT16_MAX-overlapFirst;
    static std::shared_ptr<const Names> withOverlap(Byte* image,bool steam,
            const std::shared_ptr<const Names>& allocations,std::span<const Overlap> extra) {
        return withGroups(image,steam,allocations,extra,false);
    }
    static constexpr const char* exclusiveStock[]={
        "None","Specialist","Gear","Sail","Motor","Captain","Priest","Navigator","Doctor","Craftsman",
        "Hunter","Police","Diplomat","AutoAttackProjectile","FactoryAct","CleanAirAct","AdministrationAct",
        "EntertainmentAct","ResearchAct","EducationAct","Ordinance","EconomyAct","PublicHealthAct",
        "FirePreventionAct","PublicGatheringAct","ChildRightsAct","HumanRightsAct","AlcoholAct",
        "AlcoholTaxesAct","SecularizationAct","TaxesManagementAct","WorkingConditionsAct","CharityEdict",
        "AmnestyEdict","TourismAdCampaign","NatalityRegulationEdict","WomenRightsAct","Flag","TradingTaxBill",
        "Telescopes","Newspaper","Propaganda","EconomicDoctrine","AnarchyEssay","Sonar","Diver","DivingBell",
        "Cables","Canons","GGJDistillery","GGJWasteManagement","GGJCoralPlants","GGJIndustrialAirFilters",
        "GGJFertilizer","GGJSoilSampler","GGJLocalGarden","GGJEnactments","GGJRecyclingSpecialists",
        "GGJPondPlants","GGJUrbanPlants","Mod1","Mod2","Mod3","Mod4","Mod5","Mod6","Mod7","Mod8",
        "Mod9","Mod10","Mod11","Mod12","Mod13","Mod14","Mod15","Mod16","Mod17","Mod18","Mod19","Mod20"};
    static constexpr size_t exclusiveFirst=std::size(exclusiveStock);
    static constexpr size_t exclusiveLimit=UINT16_MAX-exclusiveFirst;
    // The label reader uses ordinals. Registration also needs a free
    // dataset ID, and the 80 original names occupy IDs through 84.
    static constexpr size_t exclusiveFirstId=85;
    // Do not allocate an owner and string for every possible WORD.
    // The highest usable B7 ID is FFFE, five above its ordinal.
    static constexpr size_t fixedExclusiveLimit=UINT16_MAX-exclusiveFirstId;
    static std::shared_ptr<const Names> fixedGroups(Byte* image,bool steam,size_t exclusive,size_t overlap,
            const std::shared_ptr<const Names>& allocations={}) {
        if (!image || (!exclusive && !overlap) || exclusive>fixedExclusiveLimit || overlap>overlapLimit ||
            (allocations && (allocations->image_!=image || allocations->steam_!=steam ||
                allocations->groupCount(true) || allocations->groupCount(false)))) return {};
        if ((exclusive && !stockMatches(image,steam,true)) || (overlap && !stockMatches(image,steam,false))) return {};
        auto result=std::shared_ptr<Names>(allocations?new Names(*allocations):new Names(image,steam));
        result->fixedExclusive_=exclusive;
        result->fixedOverlap_=overlap;
        return result;
    }
    size_t fixedCount(bool exclusive) const noexcept { return exclusive?fixedExclusive_:fixedOverlap_; }
    size_t groupCount(bool exclusive) const noexcept {
        return fixedCount(exclusive)+(exclusive?exclusive_:overlap_).size();
    }
    static_assert(fixed_slots::exclusive.firstOrdinal==exclusiveFirst &&
                  fixed_slots::exclusive.count==fixedExclusiveLimit);
    static_assert(fixed_slots::overlap.firstOrdinal==overlapFirst &&
                  fixed_slots::overlap.count==overlapLimit);
    static std::shared_ptr<const Names> withExclusive(Byte* image,bool steam,
            const std::shared_ptr<const Names>& allocations,std::span<const Overlap> extra) {
        return withGroups(image,steam,allocations,extra,true);
    }
private:
    static bool stockMatches(Byte* image,bool steam,bool exclusive) {
        auto table=image+(exclusive?(steam?0x52c3a70:0x52c01b0):(steam?0x52c3db0:0x52c0450));
        auto expected=exclusive?exclusiveStock:overlapStock;
        for(size_t i=0;i<(exclusive?exclusiveFirst:overlapFirst);++i) {
            const char* text{};
            char actual[64]{};
            if(!unique_types::read(table+8*i,&text,sizeof text) ||
               !unique_types::read(text,actual,strlen(expected[i])+1) || strcmp(actual,expected[i])) return false;
        }
        return true;
    }
    static std::shared_ptr<const Names> withGroups(Byte* image,bool steam,
            const std::shared_ptr<const Names>& allocations,std::span<const Overlap> extra,bool exclusive) {
        if(!image || extra.empty() || extra.size()>(exclusive?exclusiveLimit:overlapLimit) ||
           (allocations && (allocations->image_!=image || allocations->steam_!=steam ||
                            allocations->groupCount(exclusive)))) return {};
        if(!stockMatches(image,steam,exclusive)) return {};
        std::set<std::string> used{"invalid","count"};
        auto claim=[&](std::string name) {
            for(auto& c:name) if(c>='A' && c<='Z') c+='a'-'A';
            return used.insert(std::move(name)).second;
        };
        auto expected=exclusive?exclusiveStock:overlapStock;
        for(size_t i=0;i<(exclusive?exclusiveFirst:overlapFirst);++i)
            if(!claim(expected[i])) return {};
        auto result=std::shared_ptr<Names>(allocations?new Names(*allocations):new Names(image,steam));
        auto& target=exclusive?result->exclusive_:result->overlap_;
        target.reserve(extra.size());
        for(const auto& row:extra) {
            if(row.owner.empty() || row.owner.size()>255 || row.name.empty() || row.name.size()>63 ||
               !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,row.owner.data(),
                                    int(row.owner.size()),nullptr,0)) return {};
            for(unsigned char c:row.owner) if(c<32 || c==127) return {};
            for(size_t i=0;i<row.name.size();++i) {
                char c=row.name[i];
                if(!(c=='_' || (c>='A' && c<='Z') || (c>='a' && c<='z') || (i && c>='0' && c<='9'))) return {};
            }
            if(!claim(row.name)) return {};
            target.push_back(row);
        }
        return result;
    }
public:
    std::span<const Overlap> exclusive() const noexcept {return exclusive_;}
    std::span<const Overlap> overlap() const noexcept {return overlap_;}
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
    // The label reader sign-extends the WORD before indexing. Keep -1
    // and the stock rows contiguous, with room below -1 for high codes.
    using Config=anno1800::game::AllocationItemConfig;
    static constexpr size_t start=Config::exclusiveGroupText.offset;
    static constexpr size_t stockBytes=(Names::exclusiveFirst+1)*sizeof(uint32_t);
    static_assert(start+Names::exclusiveFirst*4==Config::allocationText.offset);
    std::vector<uint32_t> groups_;
    size_t origin_{};
    uint32_t* cell(uint16_t code) {
        return groups_.data()+origin_+static_cast<int16_t>(code);
    }
    bool matches(const Byte* property) const {
        return groups_.empty() || !memcmp(property+start-4,groups_.data()+origin_-1,stockBytes);
    }
    Columns(std::shared_ptr<const Names> names,const Byte* property):names_(names),property_(property) {
        memcpy(rows_.data(),property+offset,43*sizeof(Cell));
    }
public:
    const Byte* groupView() const requires(texts) {
        if(groups_.empty() || !matches(property_)) return nullptr;
        return reinterpret_cast<const Byte*>(groups_.data()+origin_-start/4);
    }
    const uint32_t* groupAt(uint16_t code) const requires(texts) {
        if(groups_.empty() || (code!=UINT16_MAX && code>=Names::exclusiveFirst+names_->groupCount(true)))
            return nullptr;
        return groups_.data()+origin_+static_cast<int16_t>(code);
    }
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
        if constexpr(texts) if(names->groupCount(true)) {
            auto count=Names::exclusiveFirst+names->groupCount(true);
            result->origin_=count>0x8000?0x8000:start/4;
            uint32_t initial{};
            memcpy(&initial,image+(names->steam()?0x642ac3c:0x6425a0c),sizeof initial);
            if(parent) result->groups_=parent->groups_;
            else result->groups_.resize(result->origin_+std::min<size_t>(count,0x8000),initial);
            memcpy(result->cell(UINT16_MAX),property+start-4,stockBytes);
            if(xml.enter(reader,"ExclusiveGroupText",0)) {
                for(size_t i=0;i<names->groupCount(true);++i) {
                    char key[9];
                    if(names->fixedCount(true) && !fixed_slots::exclusive.name(i,key)) return {};
                    const auto name=names->fixedCount(true)?key:names->exclusive()[i].name.c_str();
                    if(!xml.enter(reader,name,0)) continue;
                    auto value=result->cell(static_cast<uint16_t>(Names::exclusiveFirst+i));
                    xml.number(reader,"Text",value);
                    if(!Xml::leave(reader)) return {};
                }
                if(!Xml::leave(reader) || !cursor.restored()) return {};
            }
        }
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
        if (actual!=owner || !matches(source) || !matches(target) || memcmp(source,target,sizeof(void*)) ||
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
