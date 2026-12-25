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
#include "region_window.h"
#include "region_member.h"
#include "region_reward_bounds.h"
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

int indexBounds(Byte* b,bool steam,bool doubleFailure) {
    using nmb::region::bounds::ReaderPlan;
    auto* window=testWindow(b);
    if (!window) return 62;
    ReaderPlan plan(b,steam,*window);
    nmb::HookRegistry registry,late;
    if (!plan.reserve(registry) || plan.reserve(registry) || registry.reservations().size()!=6) return 63;
    ReaderPlan other(b,steam,*window);
    void* previous=nullptr;
    if (!other.reserve(late) || !late.require({"competing reader",b+(steam?0xb447f0:0xb40e50),b,&previous}) ||
        other.install(late)==MH_OK || !plan.ready()) return 64;
    const unsigned loads[]{0x7c0ef4,0xa9528e,0xb35e25,0xb41125,0xb4508f,
                           0xc642ee,0xc643ba,0xc6446b,0xc6451a,0xc645ca};
    const unsigned maxima[]{0x7c0f2e,0xa952d7,0xb35e72,0xb41168,0xb450db,
                            0xc64352,0xc64402,0xc644b5,0xc64564,0xc6460e};
    for (unsigned i=0;i<10;++i) {
        const unsigned delta=steam?(i?0x39a0:0x3970):0;
        for (auto pos:{loads[i],loads[i]+3,maxima[i]}) {
            if (!flipByte(b+delta+pos) || plan.install(registry)==MH_OK ||
                !flipByte(b+delta+pos) || !plan.ready()) return 65;
        }
    }
    auto cell=b+layout(steam).registry;
    if (!flipByte(cell) || plan.install(registry)==MH_OK || !flipByte(cell) || !plan.ready()) return 66;
    failFlushes=doubleFailure?2:1;
    auto failure=plan.install(registry);
    if (failure==MH_OK || failFlushes || !plan.matches(7)) return 67;
    auto verify=[&](unsigned maximum,const void* pointer) {
        for (unsigned i=0;i<10;++i) {
            const unsigned delta=steam?(i?0x39a0:0x3970):0;
            auto* start=b+loads[i]+delta;
            MEMORY_BASIC_INFORMATION memory{};
            int32_t displacement{};
            memcpy(&displacement,start+3,4);
            if (!VirtualQuery(start,&memory,sizeof memory) || memory.Protect!=PAGE_EXECUTE_READ ||
                b[maxima[i]+delta]!=maximum || reinterpret_cast<uintptr_t>(start+7)+displacement!=
                reinterpret_cast<uintptr_t>(pointer)) return false;
        }
        return true;
    };
    if (!verify(7,b+(steam?0x62da320:0x62d5050))) return 68;
    if (doubleFailure) return failure==MH_UNKNOWN && !plan.ready()?0:69;
    if (failure==MH_UNKNOWN || !plan.ready() || plan.install(registry)!=MH_OK ||
        plan.install(registry)==MH_OK || !plan.matches(31) || !verify(31,window->cell())) return 70;
    return 0;
}

// The error-injection executable never runs these sites. Check rollback
// independently of the assembly fixture and the writer's calculated RVAs.
void unusedTarget() {}
int callBounds(Byte* image,bool isSteam,bool doubleFailure) {
    using namespace nmb::region::bounds;
    auto* window=testWindow(image);
    auto* cells=testWindow<ListCalls::Targets>(image);
    if (!window || !cells) return 71;
    cells->fill(reinterpret_cast<void(*)()>(window));
    DWORD old{};
    if (!VirtualProtect(cells,sizeof *cells,PAGE_READONLY,&old)) return 79;
    const ListCalls dataTargets{cells,*cells};
    if (dataTargets.valid() || !VirtualProtect(cells,sizeof *cells,PAGE_READWRITE,&old)) return 80;
    cells->fill(unusedTarget);
    ListCalls table{cells,*cells};
    if (!VirtualProtect(cells,sizeof *cells,PAGE_READONLY,&old)) return 72;
    ReaderPlan plan(image,isSteam,*window,&table);
    nmb::HookRegistry registry;
    if (!plan.reserve(registry) || !plan.ready()) return 73;
    const unsigned reads[]{0x7c0f4d,0xa952f0,0xb35e93,0xb4118a,0xb450f6,
                           0xc6436e,0xc6441e,0xc644d0,0xc6457f,0xc64624};
    const unsigned bounds[]{0x7c0f2e,0xa952d7,0xb35e72,0xb41168,0xb450db,
                            0xc64352,0xc64402,0xc644b5,0xc64564,0xc6460e};
    Byte originalBytes[10][9]{};
    auto delta=[&](unsigned i){return isSteam?(i?0x39a0:0x3970):0;};
    auto reject=[&](void* address) {
        return flipByte(address) && plan.install(registry)!=MH_OK && flipByte(address) && plan.ready();
    };
    for (unsigned i=0;i<10;++i) {
        auto* address=image+reads[i]+delta(i);
        memcpy(originalBytes[i],address,9);
        if (!reject(&(*cells)[i]) || !reject(image+bounds[i]+delta(i))) return 74;
        for (unsigned n=0;n<9;++n) if (!reject(address+n)) return 75;
    }
    auto verify=[&](bool active) {
        for (unsigned i=0;i<10;++i) {
            MEMORY_BASIC_INFORMATION memory{};
            const auto* at=image+reads[i]+delta(i);
            if (!VirtualQuery(at,&memory,sizeof memory) || memory.Protect!=PAGE_EXECUTE_READ ||
                image[bounds[i]+delta(i)]!=(active?31:7)) return false;
            if (active) {
                int32_t rel{};
                memcpy(&rel,at+2,4);
                if (at[0]!=0xff || at[1]!=0x15 || at[6]!=0x90 || at[7]!=0x90 || at[8]!=0x90 ||
                    reinterpret_cast<intptr_t>(at+6)+rel!=reinterpret_cast<intptr_t>(&(*cells)[i])) return false;
            } else if (memcmp(originalBytes[i],at,9)) return false;
        }
        return readOnly(cells);
    };
    failFlushes=doubleFailure?2:1;
    const auto status=plan.install(registry);
    if (status==MH_OK || failFlushes || !verify(false) || !plan.matches(7)) return 76;
    if (doubleFailure) return status==MH_UNKNOWN && !plan.ready() && plan.install(registry)!=MH_OK?0:77;
    if (status==MH_UNKNOWN || !plan.ready() || plan.install(registry)!=MH_OK || !verify(true) ||
        !plan.matches(31) || plan.install(registry)==MH_OK) return 78;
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

// These private images never execute a walk. Verify all instruction
// bytes independently of the plan's own normalization and hashes.
int rewardBounds(Byte* image,bool steam,bool doubleFailure) {
    namespace rr=pool_test::reward_regions;
    using Call=nmb::region::bounds::WalkCall;
    auto* cell=testWindow<Call::Target>(image);
    if (!cell || rr::Plan(image,steam).ready()) return 98;
    *cell=+[](void*)->const Byte* { return nullptr; };
    rr::Plan plan(image,steam,{cell,*cell});
    DWORD old{};
    if (plan.ready() || !VirtualProtect(cell,sizeof *cell,PAGE_READONLY,&old)) return 99;
    Byte* calls[]{image+(steam?0xa64f56:0xa61606),image+(steam?0xaddbd1:0xada231),
                  image+(steam?0xaddecb:0xada52b)};
    nmb::HookRegistry registry,conflict;
    auto compare=image+(steam?0xa64fac:0xa6165c);
    auto list=image+(steam?0xaddbea:0xada24a);
    auto direct=image+(steam?0xaddeed:0xada54d);
    conflict.reserve(direct+4);
    if (plan.reserve(conflict) || !plan.reserve(registry)) return 93;
    for (auto marker:{image+(steam?0x62da320:0x62d5050),image+(steam?0x62da330:0x62d5060)}) {
        if (!flipByte(marker) || plan.ready() || plan.install(registry)==MH_OK ||
            !plan.matches(8) || !flipByte(marker) || !plan.ready()) return 102;
    }
    if (!flipByte(cell) || plan.install(registry)==MH_OK || !flipByte(cell) || !plan.ready()) return 100;
    for (auto p:calls) for (int i=0;i<8;++i)
        if (!flipByte(p+i) || plan.install(registry)==MH_OK || !flipByte(p+i) || !plan.ready()) return 101;
    for (auto p:{compare,list,direct}) {
        for (int i=0;i<(p==compare?3:5);++i)
            if (!flipByte(p+i) || plan.install(registry)==MH_OK || !flipByte(p+i) || !plan.ready()) return 94;
    }
    auto intact=[&](bool enabled) {
        for (auto at:calls) {
            int32_t delta{};
            memcpy(&delta,at+4,4);
            auto destination=reinterpret_cast<intptr_t>(at+8)+delta;
            if (enabled) {
                if (memcmp(at,"\x48\x91\xff\x15",4) || destination!=reinterpret_cast<intptr_t>(cell)) return false;
            } else if (memcmp(at,"\x48\x8b\xc8\xe8",4) ||
                destination!=reinterpret_cast<intptr_t>(image+(steam?0x2025c90:0x20222e0))) return false;
        }
        if (!readOnly(cell)) return false;
        for (auto p:{compare,list,direct}) {
            MEMORY_BASIC_INFORMATION memory{};
            if (!VirtualQuery(p,&memory,sizeof memory) || memory.Protect!=PAGE_EXECUTE_READ) return false;
        }
        auto load=enabled?"\x8b\x38\x90\x90\x90":"\xbf\x08\x00\x00\x00";
        return !memcmp(compare,enabled?"\x41\x3b\x1e":"\x83\xfb\x08",3) &&
            !memcmp(list,load,5) && !memcmp(direct,load,5);
    };
    failFlushes=doubleFailure?2:1;
    auto status=plan.install(registry);
    if (status==MH_OK || failFlushes || !intact(false) || !plan.matches(8)) return 95;
    if (doubleFailure) return status==MH_UNKNOWN && !plan.ready()?0:96;
    if (status==MH_UNKNOWN || !plan.ready() || plan.install(registry)!=MH_OK ||
        !intact(true) || !plan.matches(32)) return 97;
    return 0;
}

int filterBounds(Byte* image,bool isSteam,bool doubleFailure) {
    namespace rt=pool_test::replacement_test;
    rt::FilterBounds plan(image,isSteam);
    const auto& site=(isSteam?rt::filtersS:rt::filtersU)[0];
    nmb::HookRegistry registry,conflict;
    conflict.reserve(image+site.end-1);
    if (plan.reserve(conflict) || !plan.reserve(registry)) return 86;
    for (auto rva:{site.operand,site.additional[0],site.additional[1],site.additional[2],site.end-1}) {
        auto* p=image+rva;
        if (!flipByte(p) || plan.install(registry)==MH_OK || !flipByte(p) || !plan.ready()) return 87;
    }
    auto protectedPage=[&] {
        MEMORY_BASIC_INFORMATION memory{};
        return VirtualQuery(image+site.operand,&memory,sizeof memory) && memory.Protect==PAGE_EXECUTE_READ;
    };
    failFlushes=doubleFailure?2:1;
    const auto status=plan.install(registry);
    if (status==MH_OK || failFlushes || !plan.matches(8) || !protectedPage()) return 88;
    if (doubleFailure) return status==MH_UNKNOWN && !plan.ready()?0:89;
    if (status==MH_UNKNOWN || !plan.ready() || plan.install(registry)!=MH_OK ||
        !plan.matches(32) || !protectedPage()) return 90;
    return 0;
}

int memberBounds(Byte* image,bool isSteam,bool doubleFailure) {
    pool_test::replacement_test::MemberBounds plan(image,isSteam);
    nmb::HookRegistry registry,conflict;
    auto* first=image+(isSteam?0xd18ab9:0xd15119);
    auto* second=image+(isSteam?0xd18b0f:0xd1516f);
    conflict.reserve(second+3);
    if (plan.reserve(conflict) || !plan.reserve(registry)) return 81;
    for (auto* p:{first,second,second+1,second+2,second+3})
        if (!flipByte(p) || plan.install(registry)==MH_OK || !flipByte(p) || !plan.ready()) return 82;
    auto intact=[&](Byte count) {
        uint32_t immediate{};
        memcpy(&immediate,second,4);
        MEMORY_BASIC_INFORMATION memory{};
        return *first==count && immediate==count && VirtualQuery(second,&memory,sizeof memory) &&
            memory.Protect==PAGE_EXECUTE_READ;
    };
    failFlushes=doubleFailure?2:1;
    const auto status=plan.install(registry);
    if (status==MH_OK || failFlushes || !intact(8) || !plan.matches(8)) return 83;
    if (doubleFailure) return status==MH_UNKNOWN && !plan.ready()?0:84;
    if (status==MH_UNKNOWN || !plan.ready() || plan.install(registry)!=MH_OK || !intact(32)) return 85;
    return 0;
}

int exercise(const wchar_t* path,bool steam,unsigned total) {
    nmb_test::OfflineImage image;
    if (!image.Load(path,nmb::Profiles[steam].hash,true)) return 1;
    auto b=image.base;
    if (prepare(nullptr,!steam,b) || !prepare(nullptr,steam,b)) return 2;
    if (total==40 || total==127) {
        if (int rc=rewardBounds(b,steam,total==127)) return rc;
        if (int rc=filterBounds(b,steam,total==127)) return rc;
        if (int rc=memberBounds(b,steam,total==127)) return rc;
        if (int rc=maskBounds(b,steam,total==127)) return rc;
        if (int rc=indexBounds(b,steam,total==127)) return rc;
    } else if (int rc=callBounds(b,steam,total==0)) return rc;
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
    if (total==baseCount) {
        Plan p{b,layout(steam)};
        Original stock{};
        if (!original(b,stock,p.l) || !p.buildBase() || p.count!=baseCount || p.buildBase() ||
            NmbStartupEdit(p.apply,&p)!=MH_OK || !p.matches() || !readOnly(p.table)) return 90;
        auto intact=[&] {
            return !memcmp(stock.text,p.table->text,sizeof stock.text) &&
                !memcmp(stock.id,p.table->id,sizeof stock.id) && check(37,"Mod20") && check(65535,"invalid");
        };
        auto empty=[&] {
            return intact() && p.matches() && p.count==38 && check(38,"count") &&
                !p.table->text[38] && !p.table->id[38] && !p.table->owned[0][0];
        };
        if (!empty() || p.extend({})) return 91;
        Addition full[89]{};
        char tokens[89][8]{};
        for (unsigned i=0;i<89;++i) {
            sprintf_s(tokens[i],"D%03u",i);
            full[i]={tokens[i],static_cast<uint16_t>(1000+i)};
        }
        failFlushes=1;
        if (p.extend(full) || failFlushes || !empty() || !readOnly(p.table)) return 92;
        if (!p.extend(full) || !p.matches() || p.count!=127 || p.extend({full,1})) return 93;
        memset(tokens,0,sizeof tokens);
        if (!intact() || !check(127,"count") || !readOnly(p.table)) return 94;
        for (uint16_t i=0;i<89;++i) {
            char expected[8]{};
            sprintf_s(expected,"D%03u",unsigned(i));
            if (!check(static_cast<uint16_t>(38+i),expected) || p.table->id[38+i]!=1000+i) return 95;
        }
        puts("Verified Vanilla-only startup, failed first publication, retry and all 89 dynamic names");
        return 0;
    }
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
    for (unsigned total:{40u,39u,127u,0u,38u})
        if (auto failure=exercise(argv[1],steam,total)) return failure;
    return MH_Uninitialize()==MH_OK ? 0 : 20;
}
