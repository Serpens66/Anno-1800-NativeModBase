#include "offline_image.h"
#include "../profiles.h"
// Test-only error injection after the actual OS flush. MinHook itself and
// the image loader use their real imports. No live process is instrumented.
static unsigned failFlushes{};
static BOOL testFlush(HANDLE process,LPCVOID address,SIZE_T length) {
    if (!FlushInstructionCache(process,address,length)) return FALSE;
    if (!failFlushes) return TRUE;
    --failFlushes;
    return FALSE;
}
#define FlushInstructionCache testFlush
#include "../unique_types.h"
#include "../region_bounds.h"
#undef FlushInstructionCache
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

bool flipByte(void* address) {
    DWORD old{},unused{};
    if (!VirtualProtect(address,1,PAGE_READWRITE,&old)) return false;
    *static_cast<Byte*>(address)^=1;
    return !!VirtualProtect(address,1,old,&unused);
}

int appendPasses(Byte* b,const Layout& l) {
    Plan p{b,l};
    Addition first[]{{"Seed",65}};
    char input[]="Added";
    Addition more[]{{input,99},{"Next",100}};
    if (!p.build(first) || p.extend(more) || NmbStartupEdit(p.apply,&p)!=MH_OK) return 21;
    auto* const initial=p.table;
    Tables snapshot{};
    memcpy(&snapshot,initial,sizeof snapshot);
    auto unchanged=[&] {
        return p.written && p.restored && p.count==39 && p.matches() && p.table==initial &&
            !memcmp(&snapshot,initial,sizeof snapshot);
    };
    auto conflict=[&](void* address) {
        return flipByte(address) && !p.extend(more) && flipByte(address) && unchanged();
    };
    for (const auto& s:l.sites)
        if (!conflict(b+s.rva+s.length-1)) return 22;
    for (auto rva:{l.registry,l.text,l.id,l.functions[0].begin})
        if (!conflict(b+rva)) return 23;
    if (!conflict(&initial->text[38]) || !conflict(&initial->id[38]) ||
        !conflict(initial->owned[0]) || !conflict(&initial->id[0]) ||
        !conflict(initial->owned[88])) return 24;
    DWORD old{},unused{};
    if (!VirtualProtect(initial->owned[88],1,PAGE_READWRITE,&old) || p.extend(more) ||
        !VirtualProtect(initial->owned[88],1,old,&unused) || !unchanged()) return 25;

    Addition invalid[]{{"SEED",68},{"Clash",65},{"nOnE",70},{"invalid",75},{"Oops",65535}};
    for (auto& item:invalid) if (p.extend({&item,1}) || !unchanged()) return 26;
    Addition duplicate[]{{"More",66},{"moRE",67}};
    if (p.extend({}) || p.extend(duplicate) || !unchanged()) return 27;
    if (MH_Uninitialize()!=MH_OK || p.extend(more) || !unchanged() || MH_Initialize()!=MH_OK) return 28;

    failFlushes=1;
    if (p.extend(more) || failFlushes || !unchanged()) return 37;

    Plan::Instructions before{};
    for (unsigned i=0;i<14;++i) memcpy(before[i],b+l.sites[i].rva,l.sites[i].length);
    if (!p.extend(more) || !p.matches() || p.count!=41 || p.table!=initial) return 29;
    memset(input,0,sizeof input);
    if (strcmp(initial->text[39],"Added") || initial->id[39]!=99 ||
        strcmp(initial->text[40],"Next") || initial->id[40]!=100) return 30;
    auto added=initial->text[39];
    for (unsigned i=0;i<39;++i)
        if (snapshot.text[i]!=initial->text[i] || snapshot.id[i]!=initial->id[i]) return 31;
    if (memcmp(snapshot.owned[0],initial->owned[0],64)) return 32;
    for (unsigned i=0;i<14;++i) {
        const auto& s=l.sites[i];
        if (s.kind==Bound) before[i][s.length-1]+=2;
        if (memcmp(before[i],b+s.rva,s.length)) return 33;
        MEMORY_BASIC_INFORMATION m{};
        if (!VirtualQuery(b+s.rva,&m,sizeof m) || m.Protect!=PAGE_EXECUTE_READ) return 34;
    }
    Addition last[87]{};
    char tokens[87][8]{};
    for (unsigned i=0;i<87;++i) {
        sprintf_s(tokens[i],"L%03u",i);
        last[i]={tokens[i],static_cast<uint16_t>(101+i)};
    }
    if (p.extend(last) || !p.matches() || !p.extend({last,86}) || p.count!=127 ||
        p.extend({last+86,1}) || !p.matches() || p.table!=initial || added!=initial->text[39] ||
        strcmp(added,"Added") || strcmp(initial->text[126],"L085") || initial->id[126]!=186 ||
        !readOnly(initial) || !readOnly(initial->text[126])) return 35;
    return 0;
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
    auto flip=[&](unsigned rva) { return flipByte(b+rva); };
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
    if (total==39) {
        // An unverified rollback retains potentially reachable storage and
        // rejects all future attempts, even if a subsequent OS flush works.
        Addition extra[]{{"Test",65}};
        failFlushes=2;
        if (p.extend(extra) || failFlushes || p.restored || p.matches() || p.extend(extra) ||
            !p.written || !p.table->text[39] || strcmp(p.table->text[39],"Test")) return 38;
        puts("Verified failed flush and uncertain rollback keep the table resident");
    }
    return 0;
}

int maskBounds(Byte* b,bool steam,bool doubleFailure) {
    namespace a=nmb::region::bounds;
    auto& sites=steam?a::steam:a::ubisoft;
    a::Plan plan(b,steam);
    nmb::HookRegistry registry,conflict;
    if (!plan.ready() || a::Plan(b,!steam).ready() || plan.install(registry)==MH_OK) return 50;
    conflict.reserve(b+sites.back().operand);
    if (plan.reserve(conflict) || conflict.reservations().size()!=1 ||
        !plan.reserve(registry) || plan.reserve(registry) || registry.reservations().size()!=sites.size()) return 51;
    auto competing=registry;
    a::Plan stranger(b,steam);
    if (stranger.install(registry)==MH_OK || plan.install(competing)==MH_OK) return 59;
    void* previous=nullptr;
    a::Plan late(b,steam);
    nmb::HookRegistry lateRegistry;
    if (!late.reserve(lateRegistry) || !lateRegistry.require({"competitor",b+sites.front().start,b,&previous}) ||
        late.install(lateRegistry)==MH_OK || !plan.ready()) return 52;
    for (auto& site:sites) {
        if (site.maximum && (!flipByte(b+site.maximum) || plan.install(registry)==MH_OK ||
            !flipByte(b+site.maximum) || !plan.ready())) return 60;
        for (auto pos:{site.start,site.operand,site.end-1}) {
            if (!flipByte(b+pos) || plan.install(registry)==MH_OK ||
                !flipByte(b+pos) || !plan.ready()) return 53;
        }
    }
    auto registryCell=b+layout(steam).registry;
    if (!flipByte(registryCell) || plan.install(registry)==MH_OK ||
        !flipByte(registryCell) || !plan.ready()) return 54;
    failFlushes=doubleFailure?2:1;
    auto failure=plan.install(registry);
    if (failure==MH_OK || failFlushes || !plan.matches(8)) return 55;
    for (auto& site:sites) {
        MEMORY_BASIC_INFORMATION memory{};
        if (!VirtualQuery(b+site.operand,&memory,sizeof memory) || memory.Protect!=PAGE_EXECUTE_READ) return 61;
    }
    if (doubleFailure) return failure==MH_UNKNOWN && !plan.ready() ? 0 : 56;
    if (failure==MH_UNKNOWN || !plan.ready() || plan.install(registry)!=MH_OK ||
        !plan.matches(32) || plan.install(registry)==MH_OK) return 57;
    for (auto& site:sites) {
        MEMORY_BASIC_INFORMATION memory{};
        if (!VirtualQuery(b+site.operand,&memory,sizeof memory) || memory.Protect!=PAGE_EXECUTE_READ ||
            b[site.operand]!=32 || (site.maximum && b[site.maximum]!=31)) return 58;
    }
    return 0;
}

int exercise(const wchar_t* path,bool steam,unsigned total) {
    nmb_test::OfflineImage image;
    if (!image.Load(path,nmb::Profiles[steam].hash,true)) return 1;
    auto b=image.base;
    if (prepare(nullptr,!steam,b) || !prepare(nullptr,steam,b)) return 2;
    if (total==40 || total==127)
        if (int rc=maskBounds(b,steam,total==127)) return rc;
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
    if (!total) {
        if (auto failure=appendPasses(b,layout(steam))) return failure;
        if (!check(0,"None") || !check(37,"Mod20") || !check(38,"Seed") || !check(39,"Added") ||
            !check(40,"Next") || !check(126,"L085") || !check(127,"count") || !check(65535,"invalid")) return 36;
        puts("Verified append 39 -> 41 -> 127, conflicts, failed backend, stable names and original pointers");
        return 0;
    }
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
    for (unsigned total:{40u,39u,127u,0u})
        if (auto failure=exercise(argv[1],steam,total)) return failure;
    return MH_Uninitialize()==MH_OK ? 0 : 20;
}
