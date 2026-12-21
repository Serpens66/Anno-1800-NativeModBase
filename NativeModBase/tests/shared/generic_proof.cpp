// End-to-end Win64 closure tests, restricted to an independently compiled test image.
#include "../source_identity.h"
#include "shared_host.h"
#include "typed_hook.h"
#include <MinHook.h>
#include <cstdio>
#include <cstdlib>

namespace {
[[noreturn]] void fail(const char* expr,int line) {
    std::fprintf(stderr,"FAIL line %d: %s\n",line,expr);
    std::exit(1);
}
#define CHECK(x) do { if(!(x)) fail(#x,__LINE__); } while(false)

const std::vector<NmbCapability> empty;
nmb::Policies policies(empty);
nmb::SharedHost testHost(policies);
NmbHostInfo info{};
HMODULE load(const wchar_t* path) {
    auto h=LoadLibraryExW(path,nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
    CHECK(h);
    return h;
}
template<class T> T symbol(HMODULE image,const char* name) {
    auto p=GetProcAddress(image,name);
    CHECK(p);
    return reinterpret_cast<T>(p);
}
NmbApi sdk() {
    NmbApi api{};
    api.size=sizeof api;
    api.version=NMB_ABI_VERSION;
    api.host_info=[]() -> const NmbHostInfo* {return &info;};
    api.begin_group=[](const char* id){return testHost.begin(id);};
    api.submit_group=[](int accept)->int{return policies.submit_group(accept!=0);};
    api.add_detour=[](const NmbDetour* d)->int{return testHost.add(d);};
    return api;
}
using Slot=int32_t(*)(int32_t);
using Verify=bool(*)(unsigned,unsigned);
using Setup=void(*)(unsigned,uint32_t,const uint8_t*,bool);
using Mixed=double(*)(int32_t,float,double,void*,uint64_t,double,float);
}
int wmain(int argc,wchar_t** argv) {
    CHECK(argc==5);
    std::wstring mode=argv[1];
    const bool conflict=mode==L"conflict";
    const bool tamper=mode==L"pointer";
    if(conflict || tamper) mode=L"AB";
    const bool a=mode.find(L'A')!=mode.npos, b=mode.find(L'B')!=mode.npos;
    const auto hash=nmb_test::Sha256(nmb_test::ReadAll(argv[2]));
    info.size=sizeof info;
    info.abi_version=NMB_ABI_VERSION;
    info.executable_sha256=hash.c_str();
    const auto image=load(argv[2]);
    auto base=reinterpret_cast<unsigned char*>(image);
    const auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto imageSize=reinterpret_cast<const IMAGE_NT_HEADERS64*>(base+dos->e_lfanew)->OptionalHeader.SizeOfImage;
    const char* names[]={"Mixed","Zero","Flag","Record","Passthrough","Narrow","Wide","Single"};
    auto spare=symbol<Slot(*)(size_t)>(image,"GetSpare");
    const auto api=sdk();
    std::vector<Verify> probes;
    for(auto mod:mode) {
        auto dll=load(argv[mod==L'A'?3:4]);
        auto setup=symbol<Setup>(dll,"FixtureTarget");
        for(unsigned i=0;i<48;++i) {
            auto ptr=i<8 ? symbol<unsigned char*>(image,names[i]) : reinterpret_cast<unsigned char*>(spare(i-8));
            const auto offset=reinterpret_cast<uintptr_t>(ptr)-reinterpret_cast<uintptr_t>(base);
            CHECK(offset<imageSize && imageSize-offset>=64);
            setup(i,static_cast<uint32_t>(offset),ptr,conflict);
        }
        auto desc=symbol<NmbDescribe>(dll,"NativeModDescribe")();
        CHECK(policies.begin(desc->id));
        CHECK(policies.finish(desc->init(&api)!=0));
        probes.push_back(symbol<Verify>(dll,"Verify"));
    }
    if(tamper) {
        NmbDetour d{};
        d.id="probe";
        d.size=sizeof d;
        d.sha256=hash.c_str();
        d.signature=NMB_GENERIC;
        d.bytes=symbol<unsigned char*>(image,"Passthrough");
        d.rva=static_cast<uint32_t>(d.bytes-base);
        d.length=20;
        d.layout=nmb::signature<void*(void*)>();
        d.before=[](NmbFrame* c,void*) { c->args[0]^=1; };
        d.after=[](NmbFrame* c,void*) { c->result^=1; };
        CHECK(policies.begin("bad"));
        for(auto permission : {NMB_SKIP,NMB_EDIT_RESULT}) {
            CHECK(api.begin_group(permission==NMB_SKIP?"veto":"replace"));
            d.permissions=permission;
            CHECK(!api.add_detour(&d));
            CHECK(!api.submit_group(1));
        }
        CHECK(!policies.finish(true));
        CHECK(policies.begin("test") && api.begin_group("pointer"));
        d.permissions=0;
        CHECK(api.add_detour(&d));
        CHECK(api.submit_group(1) && policies.finish(true));
    }
    nmb::HookRegistry registry;
    auto& engine=testHost.detours;
    engine.validate(base,imageSize,hash.c_str(),registry);
    testHost.describe();
    CHECK(engine.require(registry));
    for(auto& g:policies.groups()) {
        if(!g->valid()) std::printf("%s: %s\n",g->owner.c_str(),g->reason.c_str());
        CHECK(g->valid()!=conflict);
    }
    if(conflict) {
        CHECK(registry.hooks().empty());
        return 0;
    }
    CHECK(registry.hooks().size()==48);
    CHECK(MH_Initialize()==MH_OK);
    CHECK(registry.create_all([](const nmb::HookSpec& spec){
        return MH_CreateHook(spec.target,spec.detour,spec.original)==MH_OK &&
            MH_QueueEnableHook(spec.target)==MH_OK;
    }));
    CHECK(engine.verify());
    CHECK(MH_ApplyQueued()==MH_OK);
    policies.publish();
    engine.publish();
    testHost.publish(true);
    if(!tamper) CHECK(testHost.count()==48*mode.size());
    const auto hits=symbol<volatile uint32_t*>(image,"hits");
    auto pointer=symbol<void*>(image,"pointerTarget");
    auto mixed=symbol<Mixed>(image,"Mixed");
    const double v=(-1.25+(a?1:0))*(b?2:1);
    auto post=[&](double value){return (value+(a?10:0))*(b?2:1);};
    CHECK(mixed(7,1.25f,2.25,pointer,0xfedcba9876543210ULL,3.125,-1.25f)==post(43.5+16*v));
    CHECK(mixed(99,1.25f,2.25,pointer,0xfedcba9876543210ULL,3.125,-1.25f)==post(a?100.0:135.5-20.0));
    CHECK(hits[0]==(a?1u:2u));
    CHECK(symbol<uint64_t(*)()>(image,"Zero")()==0xfedcba9876543210ULL+mode.size());
    auto flag=symbol<bool(*)(bool)>(image,"Flag");
    CHECK(flag(false)==(a&&b) && flag(true)!=(a&&b));
    auto record=symbol<void(*)(int32_t)>(image,"Record");
    int delta=(a?1:0)+(b?2:0);
    record(-7);
    record(99);
    CHECK(*symbol<int32_t*>(image,"recorded")==-7+delta && hits[3]==1);
    auto transit=symbol<void*(*)(void*)>(image,"Passthrough");
    CHECK(transit(nullptr)==nullptr && transit(pointer)==pointer);
    CHECK(symbol<int8_t(*)(int8_t,int16_t,uint8_t,uint16_t)>(image,"Narrow")(-50,-30000,250,62000)==-52+int(mode.size()));
    CHECK(symbol<int64_t(*)(int64_t,uint32_t)>(image,"Wide")(-0x1234567800000000LL,0xfedcba98u)==
          -0x1234567800000001LL-3*int(mode.size()));
    CHECK(symbol<float(*)(float,double,float)>(image,"Single")(2.25f,4.125,1.5f)==4.875f+0.25f*float(mode.size()));
    for(unsigned i=0;i<40;++i) CHECK(spare(i)(-12)==-12+int(i)+delta && hits[i+8]==1);
    for(auto verify:probes) CHECK(verify(52,a?2:1));
    CHECK(engine.faults()==(tamper ? 4u : 0u));
    if(tamper) {
        bool found=false;
        for(uint32_t i=0;i<testHost.count();++i) {
            NmbHookStatus row{};
            row.size=sizeof row;
            CHECK(testHost.at(i,&row));
            if(std::strcmp(row.owner,"test")==0) {
                CHECK(row.callback_faults==4);
                found=true;
            }
        }
        CHECK(found);
    }
    std::printf("PASS 48 targets, %zu independent modules, fixture SHA256 %s\n",mode.size(),hash.c_str());
}
