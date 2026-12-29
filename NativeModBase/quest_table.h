#pragma once
#include "region_bounds.h"
#include "quest_sites.h"
#include "quest_owner.h"
#include "quest_settings.h"
#include "quest_visibility.h"
#include <span>

namespace nmb::quests {
using unique_types::Byte;
using unique_types::read;
inline constexpr const char* sources[]{"MainQuest","RandomQuest","ExplorationQuest","TutorialQuest","MetaQuest","HappyEventQuest","AnarchistQuest","SunkenTreasureQuest","ThePassageQuest","LandOfLionsQuest","GGJQuest","Scenario2Quest","DLC11Quest","Scenario3Quest","Scenario4Quest","DLC12Quest"};
inline unsigned categoryTable(bool steam) { return steam?0x52c4870:0x52c1560; }
inline constexpr const char* trackers[]{"Main","LandOfLions","ThePassage","SunkenTreasures","GGJ","Scenario2","DLC11Quest","Scenario3","DLC12Quest","Optional","Scenario4"};
inline unsigned trackerTable(bool steam) { return steam?0x52c4940:0x52c10c0; }
inline constexpr const char* books[]{"Main","LandOfLions","ThePassage","SunkenTreasure","GGJ","Scenario2","DLC11Quest","Scenario3","DLC12Quest","Optional","Scenario4"};
inline unsigned bookTable(bool steam) { return steam?0x52c4f30:0x52c13a0; }
struct Tables {
    const char* category[owner::sources];
    const char* tracker[owner::trackers];
    const char* book[owner::books];
    char names[owner::tracker.count][8];
};
inline const auto& spans(bool steam) { return steam?spansSteam:spansUbisoft; }
inline const auto& sites(bool steam) { return steam?sitesSteam:sitesUbisoft; }

template<size_t N>
inline bool stock(Byte* table,const char* const (&names)[N],const char** out) noexcept {
    if (!read(table,out,sizeof names)) return false;
    for (unsigned i=0;i<N;++i) {
        char value[32];
        auto n=strlen(names[i])+1;
        if (n>sizeof value || !read(out[i],value,n) || memcmp(names[i],value,n)) return false;
    }
    return true;
}
inline bool stock(Byte* base,bool steam,Tables& t) noexcept {
    return stock(base+categoryTable(steam),sources,t.category) &&
        stock(base+trackerTable(steam),trackers,t.tracker) && stock(base+bookTable(steam),books,t.book);
}
inline bool early(Byte* base,bool steam) noexcept {
    uintptr_t ownerPtr{};
    if (!base || owner::started.load(std::memory_order_acquire) ||
        !unique_types::early(base,unique_types::layout(steam)) ||
        !read(base+(steam?0x62da320:0x62d5050),&ownerPtr,sizeof ownerPtr) || ownerPtr) return false;
    // Refuse a late request, including a registry temporarily absent during reload.
    for (unsigned r:{0x6426568u,0x642657cu,0x6426584u,0x642658cu,0x64265b0u}) {
        int32_t state{};
        if (!read(base+r+(steam?0x5230:0),&state,sizeof state) || state) return false;
    }
    return true;
}
inline std::array<HookSpec,18> entries{};
inline std::span<const HookSpec> hooks(const char*) noexcept { return entries; }
template<class F>
inline HookSpec entry(Byte* base,bool steam,unsigned index,const char* id,F detour,F& original) {
    auto g=spans(steam)[index];
    return {id,base+g.rva,reinterpret_cast<void*>(detour),reinterpret_cast<void**>(&original),0,g.length};
}
inline bool claim(Byte* base,bool steam,const HookRegistry& hooksIn,HookRegistry* reserved,
                  bool regionalReader=false,bool battleReader=false) {
    auto range=[&](unsigned rva,size_t length,const HookSpec* own=nullptr) {
        auto lo=reinterpret_cast<uintptr_t>(base+rva),hi=lo+length;
        bool mirrored=false;
        auto free=[&](const HookRegistry& r,bool staged) {
            if (r.rejection()) return false;
            bool sharedReader=false;
            for (auto v:r.reservations()) if (v.begin<hi && lo<v.end) {
                // Region reserves enter in both registries. Battle additionally
                // reserves enter and leave in the staged registry only.
                const bool enter=rva==0x8c250 && length==0x11b;
                const bool leave=rva==0x8c3e0 && length==0x40;
                if (sharedReader || v.begin!=lo || v.end!=hi ||
                    !((regionalReader && enter) || (&r==reserved && battleReader && (enter || leave))))
                    return false;
                sharedReader=true;
            }
            if (&r==&hooksIn) mirrored=sharedReader;
            else {
                const bool battleOwns=battleReader && (rva==0x8c250 || rva==0x8c3e0);
                if (sharedReader!=(mirrored || battleOwns)) return false;
                mirrored=sharedReader;
            }
            bool found=false;
            for (auto& h:r.hooks()) {
                auto v=guarded_range(h);
                if (!v) return false;
                if (v->end<=lo || v->begin>=hi) continue;
                if (!own || !staged || found || h.target!=own->target || h.detour!=own->detour ||
                    h.original!=own->original || h.guarded_before || h.guarded_after!=length ||
                    strcmp(h.id,own->id)) return false;
                found=true;
            }
            return !own || !staged || found;
        };
        if (!free(hooksIn,!reserved) || (reserved && !free(*reserved,false))) return false;
        if (reserved && !mirrored) reserved->reserve(base+rva,0,length);
        return true;
    };
    unsigned j{};
    for (const auto& g:spans(steam)) {
        if (!range(g.rva,g.length,j<entries.size()?&entries[j]:nullptr)) return false;
        ++j;
    }
    return range(categoryTable(steam),sizeof sources) && range(trackerTable(steam),sizeof trackers) &&
        range(bookTable(steam),sizeof books);
}
inline bool jump(const Byte* src,const void* dst) noexcept {
    Byte live[14];
    constexpr Byte op[]{0xff,0x25,0,0,0,0};
    return read(src,live,sizeof live) && !memcmp(live,op,sizeof op) && !memcmp(live+6,&dst,8);
}
// Check immutable bytes too. Normalize only verified MinHook entries installed
// by this host. A pre-existing jump is never accepted during initial preflight.
inline bool guarded(Byte* base,bool steam,std::span<const HookPatch> patches={},bool active=false) noexcept {
    Byte bytes[0x2000];
    unsigned index{};
    for (const auto& g:spans(steam)) {
        if (g.length>sizeof bytes || !read(base+g.rva,bytes,g.length)) return false;
        bool found=false;
        for (const auto& patch:patches) {
            const auto& h=patch.spec;
            if (h.target!=base+g.rva) continue;
            const auto* label=index<entries.size()?entries[index].id:nullptr;
            if (!label || strcmp(label,h.id) || found || patch.size!=5 || patch.address!=h.target ||
                patch.expected[0]!=0xe9 || memcmp(bytes,patch.expected.data(),5) || !h.original) return false;
            const auto* code=static_cast<const Byte*>(*h.original);
            int32_t delta{};
            memcpy(&delta,bytes+1,4);
            const auto relay=reinterpret_cast<uintptr_t>(h.target)+5+delta;
            const unsigned n=index==12 || index==13?7u:index==17?6u:5u;
            Byte prefix[7];
            memcpy(bytes,g.prefix,5);
            if (!jump(reinterpret_cast<const Byte*>(relay),h.detour) || !code ||
                !read(code,prefix,n) || memcmp(prefix,bytes,n) || !jump(code+n,base+g.rva+n)) return false;
            found=true;
        }
        if (active && index<entries.size() && !found) return false;
        uint64_t stamp=14695981039346656037ULL;
        for (unsigned i=0;i<g.length;++i) stamp=(stamp^bytes[i])*1099511628211ULL;
        if (stamp!=g.stamp) return false;
        ++index;
    }
    return true;
}
inline bool prepare(const char*,bool steam,Byte* base) noexcept {
    Tables t{};
    if (!early(base,steam) || !stock(base,steam,t) || !guarded(base,steam)) return false;
    owner::bind(base,steam);
    settings::bind(base,steam);
    visibility::bind(base,steam);
    entries={{
        entry(base,steam,0,"enum.quests.tracker.construct",owner::Property<owner::Tracker>::onConstruct,owner::Property<owner::Tracker>::construct),
        entry(base,steam,1,"enum.quests.tracker.reset",owner::Property<owner::Tracker>::onReset,owner::Property<owner::Tracker>::reset),
        entry(base,steam,2,"enum.quests.tracker.xml",owner::Property<owner::Tracker>::onXml,owner::Property<owner::Tracker>::xml),
        entry(base,steam,3,"enum.quests.tracker.clone",owner::Property<owner::Tracker>::onClone,owner::Property<owner::Tracker>::clone),
        entry(base,steam,4,"enum.quests.book.construct",owner::Property<owner::Book>::onConstruct,owner::Property<owner::Book>::construct),
        entry(base,steam,5,"enum.quests.book.reset",owner::Property<owner::Book>::onReset,owner::Property<owner::Book>::reset),
        entry(base,steam,6,"enum.quests.book.xml",owner::Property<owner::Book>::onXml,owner::Property<owner::Book>::xml),
        entry(base,steam,7,"enum.quests.book.clone",owner::Property<owner::Book>::onClone,owner::Property<owner::Book>::clone),
        entry(base,steam,8,"enum.quests.gui.construct",owner::Property<owner::Gui>::onConstruct,owner::Property<owner::Gui>::construct),
        entry(base,steam,9,"enum.quests.gui.reset",owner::Property<owner::Gui>::onReset,owner::Property<owner::Gui>::reset),
        entry(base,steam,10,"enum.quests.gui.xml",owner::Property<owner::Gui>::onXml,owner::Property<owner::Gui>::xml),
        entry(base,steam,11,"enum.quests.gui.clone",owner::Property<owner::Gui>::onClone,owner::Property<owner::Gui>::clone),
        entry(base,steam,12,"enum.quests.tracker.view",owner::onTracker,owner::getTracker),
        entry(base,steam,13,"enum.quests.book.view",owner::onBook,owner::getBook),
        entry(base,steam,14,"enum.quests.tracker.click",settings::onClick,settings::click),
        entry(base,steam,15,"enum.quests.tracker.restore",settings::onRestore,settings::restore),
        entry(base,steam,16,"enum.quests.tracker.refresh",settings::onRefresh,settings::refresh),
        entry(base,steam,17,"enum.quests.tracker.visible",visibility::onVisible,visibility::visible)
    }};
    return true;
}

class Plan {
    Byte* base_;
    bool steam_;
    std::span<const HookPatch> patches_;
    Tables expected_{};
    Tables* table_{};
    bool built_{};
    auto const& edits() const noexcept { return sites(steam_); }
    bool encode(Site& site) const noexcept {
        if (!site.length || site.length>sizeof site.before ||
            (site.operand&4095)+site.length>4096) return false;
        if (site.kind==Kind::Code) return true;
        const auto start=reinterpret_cast<intptr_t>(base_);
        const auto data=reinterpret_cast<intptr_t>(site.kind==Kind::Source?table_->category:
            site.kind==Kind::Tracker?table_->tracker:table_->book);
        const auto off=data-start-(site.operand+4);
        if (site.length!=4 || off<INT32_MIN || off>INT32_MAX) return false;
        auto disp=static_cast<int32_t>(off);
        memcpy(site.after,&disp,sizeof disp);
        return true;
    }
    bool intact() const noexcept {
        Tables actual{},vanilla{};
        return table_ && read(table_,&actual,sizeof actual) && !memcmp(&actual,&expected_,sizeof actual) &&
            stock(base_,steam_,vanilla) && !memcmp(vanilla.category,expected_.category,sizeof sources) &&
            !memcmp(vanilla.tracker,expected_.tracker,sizeof trackers) &&
            !memcmp(vanilla.book,expected_.book,sizeof books);
    }
public:
    static constexpr unsigned original=16,width=owner::sources;
    bool written_{},restored_{true};
    Plan(Byte* base,bool steam,std::span<const HookPatch> patches):
        base_(base),steam_(steam),patches_(patches){}
    Plan(const Plan&)=delete;
    ~Plan() {
        if (table_ && !written_ && restored_) VirtualFree(table_,0,MEM_RELEASE);
    }
    bool early() const noexcept { return quests::early(base_,steam_); }
    bool build() noexcept {
        if (table_ || !early() || !guarded(base_,steam_,patches_,true) ||
            !stock(base_,steam_,expected_)) return false;
        table_=static_cast<Tables*>(enum_storage::allocate(base_,sizeof(Tables)));
        if (!table_) return false;
        for (unsigned i=0;i<owner::tracker.count;++i) {
            if (!owner::tracker.name(i,expected_.names[i])) return false;
            expected_.tracker[owner::tracker.firstOrdinal+i]=table_->names[i];
            if (i<owner::source.count) expected_.category[owner::source.firstOrdinal+i]=table_->names[i];
            if (i<owner::book.count) expected_.book[owner::book.firstOrdinal+i]=table_->names[i];
        }
        for (auto site:edits()) if (!encode(site)) return false;
        memcpy(table_,&expected_,sizeof expected_);
        DWORD old{};
        built_=VirtualProtect(table_,sizeof(Tables),PAGE_READONLY,&old) && intact();
        return built_;
    }
    bool ready() const noexcept {
        return built_ && !written_ && restored_ && early() && guarded(base_,steam_,patches_,true) &&
            matches(original);
    }
    bool matches(unsigned count=width) const noexcept {
        if (!built_ || !intact()) return false;
        for (auto s:edits()) {
            Byte live[sizeof s.before];
            if (!encode(s) || !read(base_+s.operand,live,s.length) ||
                memcmp(live,count==width?s.after:s.before,s.length)) return false;
        }
        return true;
    }
    void write(unsigned count) const noexcept {
        for (auto s:edits()) {
            if (!encode(s)) return;
            memcpy(base_+s.operand,count==width?s.after:s.before,s.length);
        }
    }
    static BOOL WINAPI apply(void* context) noexcept {
        auto& self=*static_cast<Plan*>(context);
        const auto ok=region::bounds::applyPages(self,self.base_,self.edits());
        // The newly allocated suffix and its readers become visible together.
        if (self.written_) owner::enabled.store(true,std::memory_order_release);
        return ok;
    }
};
} // namespace nmb::quests
