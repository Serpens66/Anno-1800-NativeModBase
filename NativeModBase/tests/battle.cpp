#include "combat_matrix.h"
#include "../profiles.h"
#include <MinHook.h>

static bool failFlush{};
static BOOL fixtureFlush(HANDLE process,LPCVOID address,SIZE_T length) {
    if (!FlushInstructionCache(process,address,length)) return FALSE;
    if (!failFlush) return TRUE;
    failFlush=false;
    return FALSE;
}
#define FlushInstructionCache fixtureFlush
#include "../battle_table.h"
#undef FlushInstructionCache

namespace {
namespace c=nmb::battle;
using B=unsigned char;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"battle:%d: %s\n",__LINE__,#x); return false; } } while (false)

bool flip(B* p) {
    DWORD old{},unused{};
    CHECK(VirtualProtect(p,1,PAGE_READWRITE,&old));
    *p^=1;
    CHECK(VirtualProtect(p,1,old,&unused));
    return !!FlushInstructionCache(GetCurrentProcess(),p,1);
}
bool test(const wchar_t* path,bool steam) {
    nmb_test::OfflineImage file;
    CHECK(file.Load(path,nmb::Profiles[steam].hash,true));
    auto b=file.base;
    CHECK(combat_matrix::run(file,steam,false));
    CHECK(!c::prepare(nullptr,!steam,b) && c::prepare(nullptr,steam,b));
    nmb::HookRegistry empty,claimed,actual;
    CHECK(c::claim(b,steam,empty,&claimed));
    CHECK(!c::claim(b,steam,empty,&claimed) && !c::claim(b,steam,empty,nullptr));
    nmb::HookRegistry xml,parallel;
    xml.reserve(b+0x8c250,0,0x11b);
    CHECK(!c::claim(b,steam,xml,&parallel));
    parallel={};
    CHECK(!c::claim(b,steam,xml,&parallel,true));
    parallel=xml; // cache_group::reserve mirrors the exact dependency.
    CHECK(c::claim(b,steam,xml,&parallel,true));
    parallel=xml;
    xml.reserve(b+0x8c251,0,1);
    CHECK(!c::claim(b,steam,xml,&parallel,true));
    for (const auto& s:c::sites(steam)) {
        auto p=b+s.operand;
        CHECK(flip(p) && !c::prepare(nullptr,steam,b) && flip(p));
        nmb::HookRegistry conflict;
        conflict.reserve(p,0,1);
        CHECK(!c::claim(b,steam,empty,&conflict));
    }
    for (auto off:{0x6426568u,0x642657cu,0x6426584u,0x642658cu,0x64265b0u}) {
        auto p=b+off+(steam?0x5230:0);
        CHECK(flip(p) && !c::prepare(nullptr,steam,b) && flip(p));
    }
    CHECK(c::prepare(nullptr,steam,b));
    std::array<nmb::HookPatch,5> patches{};
    size_t i=0;
    for (auto& h:c::hooks(nullptr)) {
        CHECK(actual.require(h));
        auto& p=patches.at(i++);
        p.spec=h;
        CHECK(MH_CreateHook(h.target,h.detour,h.original)==MH_OK);
        CHECK(NmbMinHookGetPatch(h.target,&p.address,p.expected.data(),p.expected.size(),&p.size));
        CHECK(MH_QueueEnableHook(h.target)==MH_OK);
    }
    CHECK(c::claim(b,steam,actual,nullptr));
    auto finalRegional=actual;
    finalRegional.reserve(b+0x8c250,0,0x11b);
    CHECK(c::claim(b,steam,finalRegional,nullptr,true));
    CHECK(!c::guarded(b,steam,patches,true));
    CHECK(MH_ApplyQueued()==MH_OK && c::guarded(b,steam,patches,true));
    CHECK(!c::guarded(b,steam) && !c::guarded(b,steam,std::span(patches).first(4),true));
    for (auto& p:patches) {
        auto code=static_cast<B*>(*p.spec.original);
        CHECK(flip(code) && !c::guarded(b,steam,patches,true) && flip(code));
    }
    c::Plan plan(b,steam,patches);
    CHECK(plan.build() && plan.ready());
    failFlush=true;
    CHECK(NmbStartupEdit(plan.apply,&plan)!=MH_OK && !failFlush);
    CHECK(plan.restored_ && !plan.written_ && !c::owner::enabled && plan.ready());
    CHECK(NmbStartupEdit(plan.apply,&plan)==MH_OK && plan.matches() && c::owner::enabled);
    CHECK(!plan.ready() && !c::prepare(nullptr,steam,b));
    for (auto& s:c::sites(steam)) {
        if (s.kind==c::Kind::Code) continue;
        int32_t disp{};
        memcpy(&disp,b+s.operand,4);
        const auto text=reinterpret_cast<const char* const*>(b+disp+(s.kind==c::Kind::Flags?s.operand+4:0));
        const auto src=s.kind==c::Kind::Source;
        const auto first=src?6u:5u;
        MEMORY_BASIC_INFORMATION m{};
        CHECK(VirtualQuery(text,&m,sizeof m) && m.Protect==PAGE_READONLY);
        for (auto j=0u;j<first;++j) CHECK(!strcmp(text[j],src?c::sources[j]:c::targets[j]));
        for (auto j=first;j<(src?128u:32u);++j) {
            char name[16];
            sprintf_s(name,"Mod%u",j-first+1);
            CHECK(!strcmp(text[j],name));
        }
    }
    CHECK(combat_matrix::run(file,steam,true));
    CHECK(plan.matches() && MH_DisableHook(MH_ALL_HOOKS)==MH_OK);
    for (auto& h:c::hooks(nullptr)) CHECK(MH_RemoveHook(h.target)==MH_OK);
    return true;
}
}

int wmain(int argc,wchar_t** argv) {
    SetErrorMode(SEM_NOGPFAULTERRORBOX|SEM_FAILCRITICALERRORS);
    if (argc!=3 || MH_Initialize()!=MH_OK) return 1;
    bool steam=!wcscmp(argv[2],L"steam");
    bool ok=(steam || !wcscmp(argv[2],L"ubisoft")) && test(argv[1],steam);
    return MH_Uninitialize()==MH_OK && ok?0:2;
}
