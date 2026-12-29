#pragma once
#include "region_bounds.h"
#include "battle_sites.h"
#include "battle_owner.h"
#include <span>

namespace nmb::battle {
using unique_types::Byte;
using unique_types::read;
static_assert(owner::countA==128 && owner::countT==32);
static_assert(owner::prefixBytes+sizeof(owner::Tail)==0x9a8);
static_assert(owner::prefixBytes+offsetof(owner::Tail,rows)==0x10+4*0x56);
static_assert(owner::prefixBytes+offsetof(owner::Tail,influenced)==0x768);
static_assert(owner::prefixBytes+offsetof(owner::Tail,respected)==0x868);

inline constexpr const char* sources[]{"Warship","HunterAirship","BombardierAirship","HarbourTower","Flak","Seamine"};
inline constexpr const char* targets[]{"Ship","Airship","HarbourBuilding","IslandBuilding","Seamine"};
struct Tables {
    const char* attack[owner::countA];
    const char* target[owner::countT];
    char names[fixed_slots::attacks.count][8];
};
inline unsigned sourceTable(bool steam) { return steam?0x52bf000:0x52bb808; }
inline unsigned targetTable(bool steam) { return steam?0x52befc0:0x52bb7e0; }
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
    return stock(base+sourceTable(steam),sources,t.attack) && stock(base+targetTable(steam),targets,t.target);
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
inline std::array<HookSpec,5> entries{};
inline std::span<const HookSpec> hooks(const char*) noexcept { return entries; }
template<class F>
inline HookSpec entry(Byte* base,bool steam,unsigned index,const char* id,F detour,F& original) {
    auto g=spans(steam)[index];
    return {id,base+g.rva,reinterpret_cast<void*>(detour),reinterpret_cast<void**>(&original),0,g.length};
}
// These two existing host capabilities may own the entry only. They already
// reserve its first 16 bytes, entirely before our first instruction change.
inline const char* shared(unsigned addr,bool steam) noexcept {
    if (addr==(steam?0x13b4e60u:0x13b14c0u)) return "combat.can-attack";
    if (addr==(steam?0xcfed70u:0xcfb3d0u)) return "attacker.danger";
    return nullptr;
}
inline bool claim(Byte* base,bool steam,const HookRegistry& hooksIn,HookRegistry* reserved,
                  bool regionalReader=false) {
    auto range=[&](unsigned rva,size_t length,const HookSpec* own=nullptr) {
        auto lo=reinterpret_cast<uintptr_t>(base+rva),hi=lo+length;
        bool mirrored=false;
        auto free=[&](const HookRegistry& r,bool staged) {
            if (r.rejection()) return false;
            bool sharedReader=false;
            for (auto v:r.reservations()) if (v.begin<hi && lo<v.end) {
                // Region's DefenseConfig already verifies the same read-only XML
                // entry. Neither provider changes it. Never admit a hook here.
                if (!regionalReader || sharedReader || rva!=0x8c250 ||
                    length!=0x11b || v.begin!=lo || v.end!=hi) return false;
                sharedReader=true;
            }
            if (&r==&hooksIn) mirrored=sharedReader;
            else if (sharedReader!=mirrored) return false;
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
        const unsigned skip=shared(g.rva,steam)?16u:0u;
        if (!range(g.rva+skip,g.length-skip,j<entries.size()?&entries[j]:nullptr)) return false;
        ++j;
    }
    return range(sourceTable(steam),sizeof sources) && range(targetTable(steam),sizeof targets);
}
inline bool jump(const Byte* src,const void* dst) noexcept {
    Byte live[14];
    constexpr Byte op[]{0xff,0x25,0,0,0,0};
    return read(src,live,sizeof live) && !memcmp(live,op,sizeof op) && !memcmp(live+6,&dst,8);
}
// Check immutable bytes too. Normalize only verified MinHook entries installed
// by this host. A pre-existing jump is never accepted during initial preflight.
inline bool guarded(Byte* base,bool steam,std::span<const HookPatch> patches={},bool active=false) noexcept {
    Byte bytes[0x1400];
    unsigned index{};
    for (const auto& g:spans(steam)) {
        if (g.length>sizeof bytes || !read(base+g.rva,bytes,g.length)) return false;
        bool found=false;
        for (const auto& patch:patches) {
            const auto& h=patch.spec;
            if (h.target!=base+g.rva) continue;
            const auto* label=index<entries.size()?entries[index].id:shared(g.rva,steam);
            if (!label || strcmp(label,h.id) || found || patch.size!=5 || patch.address!=h.target ||
                patch.expected[0]!=0xe9 || memcmp(bytes,patch.expected.data(),5) || !h.original) return false;
            const auto* code=static_cast<const Byte*>(*h.original);
            int32_t delta{};
            memcpy(&delta,bytes+1,4);
            const auto relay=reinterpret_cast<uintptr_t>(h.target)+5+delta;
            const unsigned n=!strcmp(label,"attacker.danger")?7u:5u;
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
    entries={{
        entry(base,steam,0,"enum.battle.construct",owner::onConstruct,owner::construct),
        entry(base,steam,1,"enum.battle.reset",owner::onReset,owner::reset),
        entry(base,steam,2,"enum.battle.xml",owner::onXml,owner::xml),
        entry(base,steam,3,"enum.battle.copy",owner::onCopy,owner::copy),
        entry(base,steam,4,"enum.battle.defaults",owner::onDefaults,owner::defaults)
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
        const auto data=reinterpret_cast<intptr_t>(site.kind==Kind::Source?table_->attack:table_->target);
        const auto off=data-start-(site.kind==Kind::Flags?site.operand+4:0);
        if (site.length!=4 || off<INT32_MIN || off>INT32_MAX) return false;
        auto disp=static_cast<int32_t>(off);
        memcpy(site.after,&disp,sizeof disp);
        return true;
    }
    bool intact() const noexcept {
        Tables actual{},vanilla{};
        return table_ && read(table_,&actual,sizeof actual) && !memcmp(&actual,&expected_,sizeof actual) &&
            stock(base_,steam_,vanilla) && !memcmp(vanilla.attack,expected_.attack,sizeof sources) &&
            !memcmp(vanilla.target,expected_.target,sizeof targets);
    }
public:
    static constexpr unsigned original=6,width=owner::countA;
    bool written_{},restored_{true};
    Plan(Byte* base,bool steam,std::span<const HookPatch> patches):
        base_(base),steam_(steam),patches_(patches){}
    Plan(const Plan&)=delete;
    ~Plan() {
        if (table_ && !written_ && restored_) VirtualFree(table_,0,MEM_RELEASE);
    }
    bool early() const noexcept { return battle::early(base_,steam_); }
    bool build() noexcept {
        if (table_ || !early() || !guarded(base_,steam_,patches_,true) ||
            !stock(base_,steam_,expected_)) return false;
        table_=static_cast<Tables*>(enum_storage::allocate(base_,sizeof(Tables)));
        if (!table_) return false;
        for (unsigned i=0;i<fixed_slots::attacks.count;++i) {
            if (!fixed_slots::attacks.name(i,expected_.names[i])) return false;
            expected_.attack[owner::firstA+i]=table_->names[i];
            if (i<fixed_slots::attackables.count) expected_.target[owner::firstT+i]=table_->names[i];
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
} // namespace nmb::battle
