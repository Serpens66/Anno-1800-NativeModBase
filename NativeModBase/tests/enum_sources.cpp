#include "offline_image.h"
#include "../profiles.h"
#include "../enum_sources.h"
#include <cstdio>

#define VERIFY(x) do { if (!(x)) { std::printf("failure line %d\n",__LINE__); return __LINE__; } } while(false)

namespace es=nmb::enum_sources;
namespace {
unsigned logs{},mode{},calls{};
bool failed{};
void __cdecl report(const char*) { ++logs; }
bool receive(const char* id,const void* bytes,uint32_t size) noexcept {
    ++calls;
    const auto& api=*static_cast<const NmbEnumSources*>(bytes);
    wchar_t path[256]{};
    char owner[30]{};
    NmbEnumAddition row{};
    if (strcmp(id,NMB_CAP_ENUM_SOURCES) || size!=sizeof api || api.sources!=1 ||
        api.source(0,owner,1,path,256) || api.source(1,owner,30,path,256) ||
        !api.source(0,owner,30,path,256) || wcscmp(path,L"C:\\Example\\one\\child") ||
        strcmp(owner,"MyMod") || api.registered!=40 || api.limit!=127 ||
        !api.entry(39,&row) || strcmp(row.name,"Mod22") || row.id!=66 ||
        api.entry(40,&row)) failed=true;
    NmbEnumAddition tail{"Verified",67};
    if (!api.submit(&tail,1)) failed=true;
    if (mode==1 && api.submit(&tail,1)) failed=true;
    return mode!=2;
}

struct Fixture {
    unsigned char object[0x1f0]{};
    std::wstring path=L"C:\\Example\\one", sub=L"child";
    std::string id="MyMod";
    void copy() {
        static_assert(sizeof path==32 && sizeof id==32);
        memcpy(object+0x48,&path,32);
        memcpy(object+0x1d0,&sub,32);
        memcpy(object+0xd8,&id,32);
    }
};
}
int wmain(int argc,wchar_t** argv) {
    if(argc!=3) return 1;
    const bool steam=!wcscmp(argv[2],L"steam");
    nmb_test::OfflineImage file;
    VERIFY(file.Load(argv[1],nmb::Profiles[steam].hash,true));
    auto b=file.base;
    VERIFY(!es::prepare(nullptr,!steam,b) && es::prepare(nullptr,steam,b));
    VERIFY(MH_Initialize()==MH_OK);
    nmb::HookRegistry registry;
    for(const auto& site:es::hooks(nullptr)) {
        VERIFY(registry.require(site));
        VERIFY(MH_CreateHook(site.target,site.detour,site.original)==MH_OK);
    }
    VERIFY(registry.hooks().size()==2);
    Fixture f;
    f.copy();
    es::Source result;
    VERIFY(es::capture(f.object,result,report));
    f.object[0x68]=1;
    VERIFY(!es::capture(f.object,result,report));
    f.object[0x68]=0;
    f.sub=L"..\\bad"; f.copy();
    VERIFY(!es::capture(f.object,result,report));
    f.sub=L"child"; f.copy();
    es::Sources selection;
    es::Pass p;
    p.add(f.object,report);
    VERIFY(!p.take(selection));
    p.begin(); p.add(f.object,report); p.add(nullptr,report); p.finish();
    VERIFY(!p.take(selection));
    p.begin(); p.add(f.object,report);
    VERIFY(!p.take(selection));
    p.finish();
    f.path=L"Changed"; f.id.clear();
    VERIFY(p.take(selection) && selection.size()==1 && !p.take(selection));
    VERIFY(!es::submit(nullptr,0));
    es::Plan plan{b,nmb::unique_types::layout(steam)};
    VERIFY(plan.build() && NmbStartupEdit(plan.apply,&plan)==MH_OK);
    es::logLine=report; es::dispatch=receive;
    uintptr_t live=reinterpret_cast<uintptr_t>(&f);
    DWORD old{},ignored{};
    if(!VirtualProtect(b+plan.l.registry,sizeof live,PAGE_READWRITE,&old)) return 101;
    memcpy(b+plan.l.registry,&live,sizeof live);
    if(!VirtualProtect(b+plan.l.registry,sizeof live,old,&ignored)) return 102;
    es::publish(selection,plan,0);
    VERIFY(!calls && plan.count==40);
    // Do not dereference an altered live name pointer in an SDK callback.
    auto cell=&plan.table->text[1];
    const auto originalName=*cell;
    VERIFY(VirtualProtect(cell,sizeof *cell,PAGE_READWRITE,&old));
    *cell=nullptr;
    VERIFY(VirtualProtect(cell,sizeof *cell,old,&ignored));
    es::publish(selection,plan,live);
    VERIFY(!calls && plan.count==40);
    VERIFY(VirtualProtect(cell,sizeof *cell,PAGE_READWRITE,&old));
    *cell=originalName;
    VERIFY(VirtualProtect(cell,sizeof *cell,old,&ignored));
    mode=1; es::publish(selection,plan,live);
    VERIFY(!failed && plan.count==40);
    mode=2; es::publish(selection,plan,live);
    VERIFY(!failed && plan.count==40);
    mode=0; es::publish(selection,plan,live);
    VERIFY(!failed && calls==3 && plan.count==41 && !es::current && !es::submit(nullptr,0));
    VERIFY(nmb::module_parent::typeCount.load()==41 && !strcmp(plan.table->text[40],"Verified"));
    VERIFY(MH_Uninitialize()==MH_OK);
    return 0;
}
