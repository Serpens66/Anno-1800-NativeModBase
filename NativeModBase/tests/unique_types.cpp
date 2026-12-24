#include "offline_image.h"
#include "../profiles.h"
#include "../unique_types.h"
#include <cstdio>

namespace {
using namespace nmb::unique_types;
bool readOnly(const void* ptr) {
    MEMORY_BASIC_INFORMATION m{};
    return VirtualQuery(ptr,&m,sizeof m) && m.Protect==PAGE_READONLY;
}

bool rejectBadInput(Byte* b,const Layout& l) {
    auto reject=[&](std::span<const Addition> extra) {
        Plan bad{b,l};
        return !bad.build(extra) && !bad.count && !bad.apply(&bad) && !bad.matches();
    };
    Addition over[90]{};
    char tokens[90][8]{};
    for (unsigned i=0;i<90;++i) {
        sprintf_s(tokens[i],"U%03u",i);
        over[i]={tokens[i],static_cast<uint16_t>(65+i)};
    }
    if (!reject({}) || !reject(over)) return false;
    const Addition invalid[]{
        {nullptr,65},{"",65},{"5first",65},{"No space",65},{"\xc3\xa4",65},
        {"cOunt",65},{"INVALID",65},{"[NONE]",65},{"unknown(77)",65},
        {"nOnE",65},{"MOD20",65},{"visitorharbor",65},
        {"Unusable",0},{"Unusable",3},{"Unusable",64},{"Unusable",65535},
        {"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_X",65}
    };
    for (auto& item:invalid) if (!reject({&item,1})) return false;
    const Addition repeatedName[]{{"Custom",65},{"cuSTom",66}};
    const Addition repeatedId[]{{"Custom",65},{"Another",65}};
    return reject(repeatedName) && reject(repeatedId);
}

int install(Byte* b,bool steam,unsigned total) {
    const auto& l=layout(steam);
    const bool fixed=total==40;
    const char* longest="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_";
    Plan p{b,l};
    if (fixed) {
        if (!p.build()) return 3;
    } else {
        char input[89][64]{};
        Addition extra[89]{};
        for (unsigned i=0;i<total-38;++i) {
            if (i==1) strcpy_s(input[i],longest);
            else sprintf_s(input[i],"K%03u",i);
            extra[i]={input[i],static_cast<uint16_t>(65534-i)};
        }
        if (!p.build({extra,total-38})) return 15;
        memset(input,0,sizeof input);
    }
    if (p.count!=total || p.build() || !readOnly(p.table) || !readOnly(p.table->owned[88]+63)) return 16;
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
    if (NmbStartupEdit(p.apply,&p)!=MH_OK || !p.matches()) return 6;
    if (prepare(nullptr,steam,b) || p.apply(&p)) return 7;
    for (auto& s:l.sites) {
        auto end=b+s.rva+s.length;
        if (s.kind==Bound) {
            if (end[-1]!=s.bytes[s.length-1]+total-38) return 8;
        } else {
            int32_t d{};
            memcpy(&d,end-4,4);
            auto addr=(s.kind==Indexed ? b : end)+d;
            if (addr!=(s.kind==Ids ? (Byte*)p.table->id : (Byte*)p.table)) return 9;
        }
        MEMORY_BASIC_INFORMATION m{};
        if (!VirtualQuery(end-1,&m,sizeof m) || m.Protect!=PAGE_EXECUTE_READ) return 10;
    }
    for (unsigned i=0;i<total;++i) {
        if (i<38 || fixed) {
            if (strcmp(p.table->text[i],names[i]) || p.table->id[i]!=ids[i]) return 11;
        } else {
            char expected[16]{};
            sprintf_s(expected,"K%03u",i-38);
            if (strcmp(p.table->text[i],i==39 ? longest : expected) || p.table->id[i]!=65534-(i-38)) return 17;
        }
        if (i>=38 && !readOnly(p.table->text[i])) return 18;
    }
    return 0;
}

int exercise(const wchar_t* path,bool steam,unsigned total) {
    nmb_test::OfflineImage image;
    if (!image.Load(path,nmb::Profiles[steam].hash,true)) return 1;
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
    const bool fixed=total==40;
    if (fixed && !rejectBadInput(b,layout(steam))) return 14;
    if (auto failure=install(b,steam,total)) return failure;
    // A published table must outlive the plan and all source buffers.
    if (!check(0,"None") || !check(37,"Mod20") || !check(static_cast<uint16_t>(total),"count")
        || !check(65535,"invalid")) return 13;
    if (fixed ? (!check(38,"Mod21") || !check(39,"Mod22")) :
        (!check(38,"K000") || (total==127 && !check(126,"K088")))) return 19;
    printf("Verified %u mappings, protections, 14 operands and original inverse converter\n",total);
    return 0;
}
}

int wmain(int argc,wchar_t** argv) {
    if (argc!=3) return 1;
    const bool steam=!wcscmp(argv[2],L"steam");
    if ((!steam && wcscmp(argv[2],L"ubisoft")) || MH_Initialize()!=MH_OK) return 1;
    for (unsigned total:{40u,39u,127u})
        if (auto failure=exercise(argv[1],steam,total)) return failure;
    return MH_Uninitialize()==MH_OK ? 0 : 20;
}
