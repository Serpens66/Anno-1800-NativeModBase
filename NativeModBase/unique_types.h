#pragma once
#include "fixed_enum_slots.h"
#include "enum_storage.h"
#include "hook_diagnostics.h"
#include <MinHook.h>
#include <span>
#include <charconv>
#include <atomic>
#include <cstdint>

extern "C" MH_STATUS WINAPI NmbStartupEdit(BOOL (WINAPI*)(void*),void*);

namespace nmb::unique_types {
using Byte = unsigned char;
enum Kind { Indexed, Names, Ids, Bound };
struct Site { unsigned rva, length; Kind kind; Byte bytes[8]; };
struct Entry { unsigned begin,end; uint64_t first; };
struct Layout {
    unsigned registry, text, id;
    Site sites[14];
    Entry functions[5];
};
inline constexpr Layout ubisoft{0x62d5060,0x52bf130,0x512db20,{
    {0x207a523,8,Indexed,{0x48,0x8b,0xb4,0xc6,0x30,0xf1,0x2b,5}},
    {0x207a5a6,4,Bound,{0x41,0x83,0xfc,38}},
    {0x213e002,7,Names,{0x4c,0x8d,0x35,0x27,0x11,0x18,3}},
    {0x213e025,3,Bound,{0x83,0xfb,38}},
    {0x213e065,4,Bound,{0x66,0x83,0xfa,37}},
    {0x213e06f,7,Names,{0x48,0x8d,5,0xba,0x10,0x18,3}},
    {0x213e0b5,4,Bound,{0x66,0x83,0xfa,38}},
    {0xe19a6b,4,Bound,{0x66,0x83,0xf8,37}},
    {0xe19a74,7,Names,{0x48,0x8d,5,0xb5,0x56,0x4a,4}},
    {0xe19b1d,7,Ids,{0x48,0x8d,0x0d,0xfc,0x3f,0x31,4}},
    {0xe19b24,4,Bound,{0x66,0x83,0xfe,37}},
    {0xe19daa,7,Ids,{0x48,0x8d,0x0d,0x6f,0x3d,0x31,4}},
    {0xe19dbc,3,Bound,{0x83,0xff,38}},
    {0xe19dda,4,Bound,{0x66,0x83,0xf8,37}}
},{
    {0x207a460,0x207a7a0,0x44894c20245c8948},
    {0x213dfa0,0x213e050,0x74894810245c8948},
    {0x213e050,0x213e190,0x83485308244c8948},
    {0xe191f0,0xe19ae0,0x894c20244c894466},
    {0xe19ae0,0xe19e20,0x894c20244c894466}
}};
inline constexpr Layout steamLayout{0x62da330,0x52c29f0,0x51311b0,{
    {0x207ded3,8,Indexed,{0x48,0x8b,0xb4,0xc6,0xf0,0x29,0x2c,0x05}},
    {0x207df56,4,Bound,{0x41,0x83,0xfc,0x26}},
    {0x21419b2,7,Names,{0x4c,0x8d,0x35,0x37,0x10,0x18,0x03}},
    {0x21419d5,3,Bound,{0x83,0xfb,0x26}},
    {0x2141a15,4,Bound,{0x66,0x83,0xfa,0x25}},
    {0x2141a1f,7,Names,{0x48,0x8d,0x05,0xca,0x0f,0x18,0x03}},
    {0x2141a65,4,Bound,{0x66,0x83,0xfa,0x26}},
    {0xe1d40b,4,Bound,{0x66,0x83,0xf8,0x25}},
    {0xe1d414,7,Names,{0x48,0x8d,0x05,0xd5,0x55,0x4a,0x04}},
    {0xe1d4bd,7,Ids,{0x48,0x8d,0x0d,0xec,0x3c,0x31,0x04}},
    {0xe1d4c4,4,Bound,{0x66,0x83,0xfe,0x25}},
    {0xe1d74a,7,Ids,{0x48,0x8d,0x0d,0x5f,0x3a,0x31,0x04}},
    {0xe1d75c,3,Bound,{0x83,0xff,0x26}},
    {0xe1d77a,4,Bound,{0x66,0x83,0xf8,0x25}}
},{
    {0x207de10,0x207e150,0x44894c20245c8948},
    {0x2141950,0x2141a00,0x74894810245c8948},
    {0x2141a00,0x2141b40,0x83485308244c8948},
    {0xe1cb90,0xe1d480,0x894c20244c894466},
    {0xe1d480,0xe1d7c0,0x894c20244c894466}
}};
inline constexpr const Layout& layout(bool steam) { return steam ? steamLayout : ubisoft; }
inline constexpr const char* names[]{"None","VisitorHarbor","Monument01","Headquarter","CoalHarbor","OilHarbor",
    "WorkforceConnector","Palace","PalaceMinistry","ResearchCenter","Dockland","TourismMonument","HighLifeMonument",
    "Hacienda","AirshipPlatform","PostModule","AirshipPlatformItemTransferModule","AirshipPlatformWorkforceTransferModule",
    "Mod1","Mod2","Mod3","Mod4","Mod5","Mod6","Mod7","Mod8","Mod9","Mod10","Mod11","Mod12","Mod13","Mod14","Mod15",
    "Mod16","Mod17","Mod18","Mod19","Mod20","Mod21","Mod22"};
inline constexpr uint16_t ids[]{0,1,2,7,17,18,21,30,33,34,36,37,38,39,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66};
// The existing cmp r/m, imm8 instructions sign-extend their operand.
inline constexpr uint16_t baseCount=38, maxCount=127;
static_assert(fixed_slots::unique.firstOrdinal==baseCount && fixed_slots::unique.count==maxCount-baseCount);
struct Addition { const char* name; uint16_t id; };
struct Original { const char* text[baseCount]; uint16_t id[baseCount]; };
struct Tables {
    const char* text[maxCount];
    uint16_t id[maxCount];
    char owned[maxCount-baseCount][64];
};
inline bool read(const void* src,void* out,size_t n) noexcept {
    SIZE_T got{};
    return ReadProcessMemory(GetCurrentProcess(),src,out,n,&got) && got==n;
}
inline bool registryMatches(Byte* base,const Layout& l,uintptr_t expected) noexcept {
    uintptr_t live{};
    return read(base+l.registry,&live,sizeof live) && live==expected;
}
inline bool early(Byte* base,const Layout& l) noexcept {
    // ToolOne publishes the asset registry before submitting stage zero.
    uintptr_t registry{};
    return read(base+l.registry,&registry,sizeof registry) && !registry;
}
inline bool originalData(Byte* base,Original& t,const Layout& l,uintptr_t registry=0) noexcept {
    if (!registryMatches(base,l,registry) || !read(base+l.text,t.text,sizeof t.text) ||
        !read(base+l.id,t.id,sizeof t.id) || memcmp(t.id,ids,sizeof t.id)) return false;
    for (unsigned i=0;i<baseCount;++i) {
        char value[64];
        const size_t n=strlen(names[i])+1;
        if (n>sizeof value || !read(t.text[i],value,n) || memcmp(value,names[i],n)) return false;
    }
    for (auto& f:l.functions) {
        uint64_t live{};
        if (!read(base+f.begin,&live,8) || live!=f.first) return false;
    }
    return true;
}
inline bool original(Byte* base,Original& t,const Layout& l) noexcept {
    if (!originalData(base,t,l)) return false;
    for (auto& s:l.sites) {
        Byte live[8];
        if (!read(base+s.rva,live,s.length) || memcmp(live,s.bytes,s.length)) return false;
    }
    return true;
}
inline bool prepare(const char*,bool steam,Byte* base) {
    Original t{};
    return original(base,t,layout(steam));
}
inline void reserve(HookRegistry& r,Byte* base,const Layout& l) {
    for (auto& f:l.functions) r.reserve(base+f.begin,0,f.end-f.begin);
}
inline bool sameName(const char* a,const char* b) noexcept {
    auto fold=[](char c){ return c>='A' && c<='Z' ? c+32 : c; };
    for (;fold(*a)==fold(*b);++a,++b) if (!*a) return true;
    return false;
}

inline bool append(Tables& t,unsigned index,Addition item) noexcept {
    if (index<baseCount || index>=maxCount || !item.name || item.id<65 || item.id==UINT16_MAX) return false;
    auto& dst=t.owned[index-baseCount];
    // Validate the copy, never retain a consumer's string after build().
    size_t j=0;
    for (;j<sizeof dst;++j) {
        if (!read(item.name+j,&dst[j],1)) return false;
        const char c=dst[j];
        if (!c) break;
        if (!(c=='_' || (c>='A' && c<='Z') || (c>='a' && c<='z') ||
              (j && c>='0' && c<='9'))) return false;
    }
    if (!j || j==sizeof dst || sameName(dst,"count") || sameName(dst,"invalid")) return false;
    // Staged pointers target the eventual live slots, not the scratch copy.
    // Compare the staged bytes to catch collisions within a single extension.
    for (unsigned prior=0;prior<index;++prior)
        if (item.id==t.id[prior] || sameName(dst,prior<baseCount ? names[prior] : t.owned[prior-baseCount])) return false;
    t.text[index]=dst;
    t.id[index]=item.id;
    return true;
}

struct Plan {
    Plan(Byte* image,const Layout& profile) noexcept : base(image),l(profile) {}
    Plan(const Plan&)=delete;
    Plan& operator=(const Plan&)=delete;
    Byte* base;
    const Layout& l;
    Tables* table{};
    uint16_t count{};
    using Instructions=Byte[std::size(ubisoft.sites)][8];
    Instructions updated{};
    bool written{}, restored{true};
    bool build() noexcept {
        constexpr Addition demo[]{{names[38],ids[38]},{names[39],ids[39]}};
        return build(demo);
    }
    bool build(std::span<const Addition> extra) noexcept {
        return !extra.empty() && prepareTable(extra);
    }
    // The stock Mod1..Mod20 rows end at ID 64. Build the whole suffix
    // before registry publication, independent of the selected content mods.
    bool buildFixed(unsigned additions) noexcept {
        if (!additions || additions>maxCount-baseCount) return false;
        Addition rows[maxCount-baseCount]{};
        char tokens[maxCount-baseCount][8]{};
        for (unsigned i=0;i<additions;++i) {
            auto& name=tokens[i];
            if (!fixed_slots::unique.name(i,name)) return false;
            rows[i]={name,static_cast<uint16_t>(ids[baseCount-1]+1+i)};
        }
        return build({rows,additions});
    }
    // Reserve table storage without publishing any experimental rows.
    // The first loader pass may append from the exact Vanilla count.
    bool buildBase() noexcept { return prepareTable({}); }
private:
    bool prepareTable(std::span<const Addition> extra) noexcept {
        if (table || extra.size()>maxCount-baseCount) return false;
        Original copy{};
        if (!original(base,copy,l)) return false;
        // The generated row parser uses a signed image-relative displacement.
        const auto origin=reinterpret_cast<uintptr_t>(base);
        table=static_cast<Tables*>(enum_storage::allocate(base,sizeof(Tables)));
        if (!table) return false;
        memcpy(table->text,copy.text,sizeof copy.text);
        memcpy(table->id,copy.id,sizeof copy.id);
        unsigned index=baseCount;
        for (const auto& item:extra) if (!append(*table,index++,item)) return false;
        DWORD old{};
        if (!VirtualProtect(table,sizeof(Tables),PAGE_READONLY,&old)) return false;
        for (unsigned i=0;i<std::size(ubisoft.sites);++i) {
            const auto& s=l.sites[i];
            auto dst=updated[i];
            memcpy(dst,s.bytes,s.length);
            if (s.kind==Bound) dst[s.length-1]+=static_cast<Byte>(extra.size());
            else {
                const auto target=s.kind==Ids ? reinterpret_cast<uintptr_t>(table->id) : reinterpret_cast<uintptr_t>(table);
                const auto delta=target-origin-(s.kind==Indexed ? 0 : s.rva+s.length);
                if (delta>INT32_MAX) return false;
                const auto displacement=static_cast<int32_t>(delta);
                memcpy(dst+s.length-4,&displacement,4);
            }
        }
        memcpy(&expected,table,sizeof expected);
        count=static_cast<uint16_t>(index);
        return true;
    }
public:
    bool matches() const noexcept {
        return count && restored && tableMatches(expected) && codeMatches(updated);
    }
    bool codeMatches(const Instructions& code) const noexcept {
        for (unsigned i=0;i<std::size(ubisoft.sites);++i) {
            const auto& s=l.sites[i];
            Byte live[8];
            if (!read(base+s.rva,live,s.length) || memcmp(live,code[i],s.length)) return false;
        }
        return true;
    }
    // Called with the backend's enumerated threads stopped. No allocation or logging.
    static BOOL WINAPI apply(void* context) noexcept {
        auto& p=*static_cast<Plan*>(context);
        const auto& layoutRef=p.l;
        Original copy{};
        if (!p.count || !p.tableMatches(p.expected) || !original(p.base,copy,layoutRef) ||
            memcmp(copy.text,p.expected.text,sizeof copy.text)) return FALSE;
        DWORD old[std::size(ubisoft.sites)]{};
        unsigned protectedSites=0;
        for (auto& s:layoutRef.sites) {
            if (!VirtualProtect(p.base+s.rva,s.length,PAGE_EXECUTE_READWRITE,&old[protectedSites])) break;
            ++protectedSites;
        }
        bool ok=false;
        if (protectedSites==std::size(ubisoft.sites) && early(p.base,layoutRef)) {
            for (unsigned i=0;i<protectedSites;++i) {
                auto& s=layoutRef.sites[i];
                unsigned width=s.kind==Bound ? 1 : 4;
                memcpy(p.base+s.rva+s.length-width,p.updated[i]+s.length-width,width);
            }
            ok=p.matches() && early(p.base,layoutRef) && FlushInstructionCache(GetCurrentProcess(),nullptr,0);
            if (!ok) {
                for (auto& s:layoutRef.sites) memcpy(p.base+s.rva,s.bytes,s.length);
                if (!FlushInstructionCache(GetCurrentProcess(),nullptr,0) || !original(p.base,copy,layoutRef)) p.restored=false;
            }
            p.written=ok;
        }
        // Several instructions share a page. Undo nested protection changes in reverse.
        while (protectedSites) {
            auto& s=layoutRef.sites[--protectedSites];
            DWORD ignored{};
            if (!VirtualProtect(p.base+s.rva,s.length,old[protectedSites],&ignored)) p.restored=false;
        }
        return ok && p.restored;
    }
    ~Plan() { if (table && !written && restored) VirtualFree(table,0,MEM_RELEASE); }

    // A second ToolOne pass may add families. Old pointers and ordinals are
    // permanent, so only the unused tail and the eight imm8 operands may change.
    // The loader's final sort still owns the old published registry. Keep it
    // unchanged throughout. A null registry is only valid in startup tests.
    bool extend(std::span<const Addition> tail,uintptr_t registry=0) noexcept {
        if (extending.test_and_set(std::memory_order_acquire)) return false;
        struct Release {
            std::atomic_flag& flag;
            ~Release() { flag.clear(std::memory_order_release); }
        } release{extending};
        if (!written || !restored || count<baseCount || count>=maxCount || tail.empty() ||
            tail.size()>static_cast<size_t>(maxCount-count) || !canExtend(registry)) return false;
        Extension edit{*this,registry};
        memcpy(&edit.next,&expected,sizeof expected);
        memcpy(edit.code,updated,sizeof updated);
        for (auto item:tail) {
            if (!append(edit.next,edit.end,item)) return false;
            edit.next.text[edit.end]=table->owned[edit.end-baseCount];
            ++edit.end;
        }
        for (unsigned i=0;i<std::size(l.sites);++i) {
            const auto& s=l.sites[i];
            if (s.kind==Bound) edit.code[i][s.length-1]+=static_cast<Byte>(tail.size());
        }
        const auto status=NmbStartupEdit(Extension::apply,&edit);
        if (status==MH_UNKNOWN) restored=false;
        if (status!=MH_OK || !restored) return false;
        if (!tableMatches(edit.next) || !codeMatches(edit.code)) {
            restored=false;
            return false;
        }
        memcpy(&expected,&edit.next,sizeof expected);
        memcpy(updated,edit.code,sizeof updated);
        count=edit.end;
        return true;
    }

private:
    // Independent snapshot detects changes even when someone restores page
    // protections after modifying the published table.
    Tables expected{};
    std::atomic_flag extending=ATOMIC_FLAG_INIT;
    bool tableMatches(const Tables& snapshot) const noexcept {
        MEMORY_BASIC_INFORMATION m{};
        if (!VirtualQuery(table,&m,sizeof m) || m.AllocationBase!=table || m.BaseAddress!=table ||
            m.State!=MEM_COMMIT || m.RegionSize<sizeof(Tables) || m.Protect!=PAGE_READONLY) return false;
        Byte live[512];
        for (size_t offset=0;offset<sizeof(Tables);offset+=sizeof live) {
            size_t n=sizeof(Tables)-offset;
            if (n>sizeof live) n=sizeof live;
            if (!read(reinterpret_cast<const Byte*>(table)+offset,live,n) ||
                memcmp(live,reinterpret_cast<const Byte*>(&snapshot)+offset,n)) return false;
        }
        return true;
    }
    bool canExtend(uintptr_t registry) const noexcept {
        Original copy{};
        return originalData(base,copy,l,registry) && !memcmp(copy.text,expected.text,sizeof copy.text) && matches();
    }
    struct Extension {
        Plan& p;
        uintptr_t registry;
        uint16_t end{p.count};
        Tables next{};
        Instructions code{};

        bool writeTail(const Tables& src) noexcept {
            DWORD old{},ignored{};
            if (!VirtualProtect(p.table,sizeof(Tables),PAGE_READWRITE,&old)) return false;
            if (old==PAGE_READONLY) {
                for (unsigned i=p.count;i<end;++i) {
                    const unsigned k=i-baseCount;
                    memcpy(p.table->owned[k],src.owned[k],sizeof src.owned[k]);
                    p.table->id[i]=src.id[i];
                    p.table->text[i]=src.text[i];
                }
            }
            if (!VirtualProtect(p.table,sizeof(Tables),old,&ignored) || old!=PAGE_READONLY)
                p.restored=false;
            return p.restored && p.tableMatches(src);
        }

        bool writeBounds(const Instructions& target) noexcept {
            for (unsigned i=0;i<std::size(p.l.sites);++i) {
                const auto& s=p.l.sites[i];
                if (s.kind==Bound) p.base[s.rva+s.length-1]=target[i][s.length-1];
            }
            return FlushInstructionCache(GetCurrentProcess(),nullptr,0) && p.codeMatches(target);
        }

        // All scratch storage and validation of caller inputs precede suspension.
        static BOOL WINAPI apply(void* context) noexcept {
            auto& e=*static_cast<Extension*>(context);
            auto& plan=e.p;
            if (!plan.canExtend(e.registry)) return FALSE;
            DWORD old[std::size(ubisoft.sites)]{};
            unsigned i=0;
            for (;i<std::size(plan.l.sites);++i) {
                const auto& s=plan.l.sites[i];
                if (s.kind==Bound && !VirtualProtect(plan.base+s.rva+s.length-1,1,
                    PAGE_EXECUTE_READWRITE,&old[i])) break;
            }
            bool ok=false;
            if (i==std::size(plan.l.sites) && registryMatches(plan.base,plan.l,e.registry)) {
                if (e.writeTail(e.next) && plan.codeMatches(plan.updated) && registryMatches(plan.base,plan.l,e.registry)) {
                    ok=e.writeBounds(e.code) && registryMatches(plan.base,plan.l,e.registry);
                    // Never clear a slot which could still be reachable.
                    if (!ok && (!plan.codeMatches(e.code) || !e.writeBounds(plan.updated)))
                        plan.restored=false;
                }
                if (!ok && plan.restored && (!plan.codeMatches(plan.updated) ||
                    (!plan.tableMatches(plan.expected) && !e.writeTail(plan.expected))))
                    plan.restored=false;
            }
            while (i) {
                const auto& s=plan.l.sites[--i];
                DWORD ignored{};
                if (s.kind==Bound && !VirtualProtect(plan.base+s.rva+s.length-1,1,old[i],&ignored))
                    plan.restored=false;
            }
            return ok && plan.restored;
        }
    };
};
} // namespace nmb::unique_types
