#include "offline_image.h"
#include "../profiles.h"
#include "../unique_types.h"
#include <cstdio>

int wmain(int argc,wchar_t** argv) {
    using namespace nmb::unique_types;
    nmb_test::OfflineImage image;
    if (argc!=3) return 1;
    const bool steam=!wcscmp(argv[2],L"steam");
    if ((!steam && wcscmp(argv[2],L"ubisoft")) || !image.Load(argv[1],nmb::Profiles[steam].hash,true)) return 1;
    const auto& l=layout(steam);
    auto b=image.base;
    if (prepare(nullptr,!steam,b) || !prepare(nullptr,steam,b)) return 2;
    // Only the audited short-string branches (4, 5 or 7 bytes). No heap,
    // locale initialization, unknown-number formatting or imported helpers.
    struct ShortString { char bytes[16]; uint64_t size,capacity; };
    const auto format=reinterpret_cast<ShortString*(*)(ShortString*,uint16_t)>(b+(steam ? 0x2141a00 : 0x213e050));
    auto check=[&](uint16_t value,const char* expected) {
        ShortString output{};
        return format(&output,value)==&output && output.capacity==15 &&
            output.size==strlen(expected) && !memcmp(output.bytes,expected,output.size+1);
    };
    if (!check(0,"None") || !check(37,"Mod20") || !check(38,"count") || !check(65535,"invalid")) return 12;
    Plan p{b,l};
    if (!p.build()) return 3;
    auto flip=[&](unsigned rva) {
        DWORD old{},unused{};
        if (!VirtualProtect(b+rva,1,PAGE_READWRITE,&old)) return false;
        b[rva]^=1;
        return !!VirtualProtect(b+rva,1,old,&unused);
    };
    for (auto& s:l.sites) {
        if (!flip(s.rva) || p.apply(&p) || !flip(s.rva) || !prepare(nullptr,steam,b)) return 4;
    }
    for (auto rva:{l.registry,l.id,l.text}) {
        if (!flip(rva) || p.apply(&p) || !flip(rva)) return 5;
    }
    if (MH_Initialize()!=MH_OK || NmbStartupEdit(p.apply,&p)!=MH_OK || !p.matches()) return 6;
    if (prepare(nullptr,steam,b) || p.apply(&p)) return 7;
    for (auto& s:l.sites) {
        auto end=b+s.rva+s.length;
        if (s.kind==Bound) {
            if (end[-1]!=s.bytes[s.length-1]+2) return 8;
        } else {
            int32_t d{};
            memcpy(&d,end-4,4);
            auto addr=(s.kind==Indexed ? b : end)+d;
            if (addr!=(s.kind==Ids ? (Byte*)p.table->id : (Byte*)p.table)) return 9;
        }
        MEMORY_BASIC_INFORMATION m{};
        if (!VirtualQuery(end-1,&m,sizeof m) || m.Protect!=PAGE_EXECUTE_READ) return 10;
    }
    for (unsigned i=0;i<40;++i) {
        if (strcmp(p.table->text[i],names[i]) || p.table->id[i]!=ids[i]) return 11;
    }
    if (!check(0,"None") || !check(37,"Mod20") || !check(38,"Mod21") || !check(39,"Mod22")
        || !check(40,"count") || !check(65535,"invalid")) return 13;
    puts("Original inverse converter passed before and after extension");
    puts("Verified 40 mappings, 14 operands, late startup, conflicts, protections and duplicate rejection");
    return 0;
}
