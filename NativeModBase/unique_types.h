#pragma once
#include "unique_types_api.h"
#include "hook_diagnostics.h"
#include <MinHook.h>
#include <span>
#include <cstdint>

extern "C" MH_STATUS WINAPI NmbStartupEdit(BOOL (WINAPI*)(void*),void*);

namespace nmb::unique_types {
using Byte = unsigned char;
enum Kind { Indexed, Names, Ids, Bound };
struct Site { unsigned rva, length; Kind kind; Byte bytes[8]; };
inline constexpr Site sites[]{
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
};
struct Entry { unsigned begin,end; uint64_t first; };
inline constexpr Entry functions[]{
    {0x207a460,0x207a7a0,0x44894c20245c8948},
    {0x213dfa0,0x213e050,0x74894810245c8948},
    {0x213e050,0x213e190,0x83485308244c8948},
    {0xe191f0,0xe19ae0,0x894c20244c894466},
    {0xe19ae0,0xe19e20,0x894c20244c894466}
};
inline constexpr const char* names[]{"None","VisitorHarbor","Monument01","Headquarter","CoalHarbor","OilHarbor",
    "WorkforceConnector","Palace","PalaceMinistry","ResearchCenter","Dockland","TourismMonument","HighLifeMonument",
    "Hacienda","AirshipPlatform","PostModule","AirshipPlatformItemTransferModule","AirshipPlatformWorkforceTransferModule",
    "Mod1","Mod2","Mod3","Mod4","Mod5","Mod6","Mod7","Mod8","Mod9","Mod10","Mod11","Mod12","Mod13","Mod14","Mod15",
    "Mod16","Mod17","Mod18","Mod19","Mod20","Mod21","Mod22"};
inline constexpr uint16_t ids[]{0,1,2,7,17,18,21,30,33,34,36,37,38,39,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66};
struct Tables { const char* text[40]; uint16_t id[40]; };
inline bool read(const void* src,void* out,size_t n) noexcept {
    SIZE_T got{};
    return ReadProcessMemory(GetCurrentProcess(),src,out,n,&got) && got==n;
}
inline bool early(Byte* base) noexcept {
    // ToolOne publishes the asset registry before submitting stage zero.
    uintptr_t registry{};
    return read(base+0x62d5060,&registry,sizeof registry) && !registry;
}
inline bool original(Byte* base,Tables& t) noexcept {
    if (!early(base) || !read(base+0x52bf130,t.text,38*sizeof(void*)) ||
        !read(base+0x512db20,t.id,38*sizeof(uint16_t)) || memcmp(t.id,ids,76)) return false;
    for (unsigned i=0;i<38;++i) {
        char value[64];
        const size_t n=strlen(names[i])+1;
        if (n>sizeof value || !read(t.text[i],value,n) || memcmp(value,names[i],n)) return false;
    }
    for (auto& f:functions) {
        uint64_t live{};
        if (!read(base+f.begin,&live,8) || live!=f.first) return false;
    }
    for (auto& s:sites) {
        Byte live[8];
        if (!read(base+s.rva,live,s.length) || memcmp(live,s.bytes,s.length)) return false;
    }
    return true;
}
inline bool prepare(const char*,bool steam,Byte* base) {
    Tables t{};
    return !steam && original(base,t);
}
inline void reserve(HookRegistry& r,Byte* base) {
    for (auto& f:functions) r.reserve(base+f.begin,0,f.end-f.begin);
}
struct Plan {
    Byte* base;
    Tables* table{};
    Byte updated[std::size(sites)][8]{};
    bool written{}, restored{true};
    bool build() noexcept {
        Tables copy{};
        if (!original(base,copy)) return false;
        // The generated row parser uses a signed image-relative displacement.
        const auto origin=reinterpret_cast<uintptr_t>(base);
        for (auto p=origin+0x1a060000;p<origin+0x7fff0000;) {
            MEMORY_BASIC_INFORMATION m{};
            if (!VirtualQuery(reinterpret_cast<void*>(p),&m,sizeof m)) break;
            if (m.State==MEM_FREE) {
                table=static_cast<Tables*>(VirtualAlloc(reinterpret_cast<void*>(p),4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
                if (table) break;
            }
            p=(reinterpret_cast<uintptr_t>(m.BaseAddress)+m.RegionSize+65535)&~uintptr_t(65535);
        }
        if (!table) return false;
        *table=copy;
        for (unsigned i=38;i<40;++i) { table->text[i]=names[i]; table->id[i]=ids[i]; }
        DWORD old{};
        if (!VirtualProtect(table,4096,PAGE_READONLY,&old)) return false;
        for (unsigned i=0;i<std::size(sites);++i) {
            const auto& s=sites[i];
            auto dst=updated[i];
            memcpy(dst,s.bytes,s.length);
            if (s.kind==Bound) dst[s.length-1]+=2;
            else {
                const auto target=s.kind==Ids ? reinterpret_cast<uintptr_t>(table->id) : reinterpret_cast<uintptr_t>(table);
                const auto delta=target-origin-(s.kind==Indexed ? 0 : s.rva+s.length);
                if (delta>INT32_MAX) return false;
                const auto displacement=static_cast<int32_t>(delta);
                memcpy(dst+s.length-4,&displacement,4);
            }
        }
        return true;
    }
    bool matches() const noexcept {
        for (unsigned i=0;i<std::size(sites);++i) {
            const auto& s=sites[i];
            Byte live[8];
            if (!read(base+s.rva,live,s.length) || memcmp(live,updated[i],s.length)) return false;
        }
        return true;
    }
    // Called with the backend's enumerated threads stopped. No allocation or logging.
    static BOOL WINAPI apply(void* context) noexcept {
        auto& p=*static_cast<Plan*>(context);
        Tables copy{};
        if (!original(p.base,copy) || memcmp(copy.text,p.table->text,38*sizeof(void*))) return FALSE;
        DWORD old[std::size(sites)]{};
        unsigned count=0;
        for (auto& s:sites) {
            if (!VirtualProtect(p.base+s.rva,s.length,PAGE_EXECUTE_READWRITE,&old[count])) break;
            ++count;
        }
        bool ok=false;
        if (count==std::size(sites) && early(p.base)) {
            for (unsigned i=0;i<count;++i) {
                auto& s=sites[i];
                unsigned width=s.kind==Bound ? 1 : 4;
                memcpy(p.base+s.rva+s.length-width,p.updated[i]+s.length-width,width);
            }
            ok=p.matches() && early(p.base) && FlushInstructionCache(GetCurrentProcess(),nullptr,0);
            if (!ok) {
                for (auto& s:sites) memcpy(p.base+s.rva,s.bytes,s.length);
                if (!FlushInstructionCache(GetCurrentProcess(),nullptr,0) || !original(p.base,copy)) p.restored=false;
            }
            p.written=ok;
        }
        // Several instructions share a page. Undo nested protection changes in reverse.
        while (count) {
            auto& s=sites[--count];
            DWORD ignored{};
            if (!VirtualProtect(p.base+s.rva,s.length,old[count],&ignored)) p.restored=false;
        }
        return ok && p.restored;
    }
    ~Plan() { if (table && !written && restored) VirtualFree(table,0,MEM_RELEASE); }
};
} // namespace nmb::unique_types
