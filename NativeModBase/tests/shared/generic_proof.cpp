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
// Only the controlled Passthrough function is installed for this case. All
// possible replacements point into this fixture and remain alive for the call.
struct PointerCase {
    struct Item { int count; };
    Item input{7}, alternate{12}, finalValue{31};
    unsigned step{},pre{},post{};
    void setup(const NmbApi& api,HMODULE image,unsigned char* base) {
        NmbDetour d{};
        NmbFrame sample{};
        sample.layout=nmb::signature<Item*(Item*)>();
        sample.pointers.replace=NMB_RESULT_BIT;
        CHECK(!nmb::skip_pointer(sample,&input) && !sample.skipped && !sample.has_result);
        sample.permissions=NMB_SKIP;
        CHECK(nmb::skip_pointer(sample,&input) && sample.skipped && sample.has_result);
        sample={};
        sample.layout=nmb::signature<int(int)>();
        CHECK(!nmb::set_argument(sample,0,4) && !nmb::skip(sample,7));
        sample.permissions=NMB_SKIP;
        CHECK(nmb::skip(sample,7) && !nmb::set_result(sample,8) && !nmb::skip(sample,9));
        CHECK(sample.result==7);
        d.id="test";
        d.size=sizeof d;
        d.sha256=info.executable_sha256;
        d.signature=NMB_GENERIC;
        d.bytes=symbol<unsigned char*>(image,"Passthrough");
        d.rva=static_cast<uint32_t>(d.bytes-base);
        d.length=20;
        d.layout=nmb::signature<Item*(Item*)>();
        d.user=this;
        d.before=[](NmbFrame*,void*){};
        CHECK(policies.begin("invalid"));
        auto reject=[&](const char* id) {
            CHECK(api.begin_group(id));
            CHECK(!api.add_detour(&d));
            CHECK(!api.submit_group(1));
        };
        d.pointers.read=2;
        reject("missing");
        d.pointers.read=uint64_t{1}<<63;
        reject("overflow");
        d.pointers.read=1;
        d.layout=nmb::signature<Item*(int32_t)>();
        reject("scalar");
        d.pointers={};
        d.pointers.replace=NMB_RESULT_BIT;
        d.layout=nmb::signature<int32_t(Item*)>();
        reject("scalar.result");
        CHECK(!policies.finish(true));

        d.layout=nmb::signature<Item*(Item*)>();
        auto add=[&](const char* id) {
            d.id=id;
            CHECK(policies.begin(id) && api.begin_group("main"));
            CHECK(api.add_detour(&d) && api.submit_group(1) && policies.finish(true));
            ++d.order;
            d.pointers={};
            d.permissions=0;
        };
        d.pointers={};
        d.pointers.write=1;
        d.before=[](NmbFrame* c,void* context) {
            auto& t=*static_cast<PointerCase*>(context);
            auto value=nmb::mutable_object<Item>(*c);
            CHECK(value==(t.step==0 ? nullptr : &t.input));
            if(value) ++value->count;
            CHECK(!nmb::replace_pointer(*c,0,nullptr));
        };
        add("writer");
        d.pointers.observe=1;
        d.before=[](NmbFrame* c,void* context) {
            auto& t=*static_cast<PointerCase*>(context);
            CHECK(nmb::identity(*c,0)==(t.step==0 ? 0 : reinterpret_cast<uintptr_t>(&t.input)));
            CHECK(!nmb::object<Item>(*c));
            // A forged permission must invalidate the entire callback.
            c->pointers.replace=1;
            c->args[0]=reinterpret_cast<uintptr_t>(&t.finalValue);
        };
        add("forged");
        d.pointers.replace=1|NMB_RESULT_BIT;
        d.permissions=NMB_SKIP;
        d.before=[](NmbFrame* c,void* context) {
            auto& t=*static_cast<PointerCase*>(context);
            CHECK(c->args[0]==(t.step==0 ? 0 : reinterpret_cast<uintptr_t>(&t.input)));
            if(t.step==1) CHECK(nmb::replace_pointer(*c,0,&t.alternate));
            if(t.step==2) CHECK(nmb::replace_pointer(*c,0,nullptr));
            if(t.step==3) CHECK(nmb::skip_pointer(*c,&t.alternate));
            if(t.step==4) CHECK(nmb::skip_pointer(*c,nullptr));
        };
        d.after=[](NmbFrame* c,void* context) {
            auto& t=*static_cast<PointerCase*>(context);
            CHECK(!nmb::replace_pointer(*c,0,nullptr));
            CHECK(c->skipped==uint32_t(t.step==3 || t.step==4));
            if(t.step==1) {
                CHECK(c->result==reinterpret_cast<uintptr_t>(&t.alternate));
                CHECK(nmb::replace_pointer(*c,NMB_RESULT_SLOT,&t.finalValue));
            }
            if(t.step==5) CHECK(nmb::replace_pointer(*c,NMB_RESULT_SLOT,nullptr));
        };
        add("replace");
        d.before=[](NmbFrame* c,void* context) {
            auto& t=*static_cast<PointerCase*>(context);
            CHECK(c->args[0]==uint64_t(t.step!=0 && t.step!=2));
            CHECK(c->result==uint64_t(t.step==3));
            ++t.pre;
        };
        d.after=[](NmbFrame* c,void* context) {
            auto& t=*static_cast<PointerCase*>(context);
            CHECK(c->result==uint64_t(t.step==1 || t.step==3));
            ++t.post;
        };
        add("masked");
        d.pointers.read=NMB_RESULT_BIT;
        d.before=nullptr;
        d.after=[](NmbFrame* c,void* context) {
            auto& t=*static_cast<PointerCase*>(context);
            CHECK(c->args[0]<=1);
            const auto* expected=t.step==1 ? &t.finalValue : t.step==3 ? &t.alternate : nullptr;
            CHECK(nmb::object<Item>(*c,NMB_RESULT_SLOT)==expected);
            CHECK(!nmb::mutable_object<Item>(*c,NMB_RESULT_SLOT));
            if(expected) c->result=0; // read alone cannot replace a result
        };
        add("reader");
    }

    void verify(HMODULE image) {
        auto transit=symbol<void*(*)(void*)>(image,"Passthrough");
        Item* expected[]={nullptr,&finalValue,nullptr,&alternate,nullptr,nullptr};
        for(auto* value:expected) {
            CHECK(transit(step ? &input : nullptr)==value);
            ++step;
        }
        CHECK(pre==6 && post==6 && input.count==12 && alternate.count==12);
        CHECK(symbol<volatile uint32_t*>(image,"hits")[4]==4);
        CHECK(testHost.detours.faults()==8);
        unsigned active=0;
        for(uint32_t i=0;i<testHost.count();++i) {
            NmbHookStatus row{};
            row.size=sizeof row;
            CHECK(testHost.at(i,&row));
            if(row.state!=NMB_GROUP_ACTIVE) continue;
            CHECK(row.installed);
            const bool writer=!std::strcmp(row.owner,"writer") || !std::strcmp(row.owner,"replace");
            CHECK(row.overlapping_writers==uint64_t(writer));
            ++active;
            if(!std::strcmp(row.owner,"forged")) CHECK(row.pointers.observe==1 && row.callback_faults==6);
            else if(!std::strcmp(row.owner,"reader")) CHECK(row.pointers.read==NMB_RESULT_BIT && row.callback_faults==2);
            else if(!std::strcmp(row.owner,"writer")) CHECK(row.pointers.write==1);
            else if(!std::strcmp(row.owner,"replace")) CHECK(row.pointers.replace==(1|NMB_RESULT_BIT));
            else CHECK(!std::strcmp(row.owner,"masked") && !row.pointers.read);
        }
        CHECK(active==5);
    }
};
}
int wmain(int argc,wchar_t** argv) {
    CHECK(argc==5);
    std::wstring mode=argv[1];
    const bool objects=mode==L"objects";
    if(objects) mode.clear();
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
    PointerCase pointerCase;
    if(objects) pointerCase.setup(api,image,base);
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
    CHECK(registry.hooks().size()==(objects ? 1u : 48u));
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
    if(objects) { pointerCase.verify(image); return 0; }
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
