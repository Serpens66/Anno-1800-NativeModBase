// This process loads only the dedicated fixture image and two SDK modules.
// Each CTest invocation starts with a fresh process and leaves hooks installed until exit.
#include "../source_identity.h"
#include "policies.h"
#include "hook_registry.h"
#include "shared_host.h"
#include <MinHook.h>
#include <cstdio>
#include <thread>

namespace {
// ABI is consumed by separately compiled x64 modules.
static_assert(sizeof(NmbCall)==40 && offsetof(NmbCall,state)==32);
static_assert(sizeof(NmbDetour)==264 && offsetof(NmbDetour,pre)==56);
static_assert(sizeof(NmbHookStatus)==112 && offsetof(NmbHookStatus,callback_faults)==64);
[[noreturn]] void fail(const char* expression, int line) {
    std::fprintf(stderr,"Proof failed at line %d: %s\n",line,expression);
    std::exit(1);
}
#define CHECK(x) do { if (!(x)) fail(#x,__LINE__); } while (false)

template<class T> T symbol(HMODULE lib, const char* name) {
    const auto proc = GetProcAddress(lib,name);
    CHECK(proc);
    return reinterpret_cast<T>(proc);
}
const std::vector<NmbCapability> empty;
nmb::Policies policies(empty);
nmb::SharedHost testHost(policies);
auto& engine=testHost.detours;
NmbHostInfo info{};
unsigned char* base;
uint32_t imageSize;
using Binary = int32_t(*)(int32_t,int32_t);
using Unary = void(*)(int32_t);
using Verify = bool(*)(unsigned,unsigned);

uint32_t rva(const unsigned char* address) {
    const auto offset = reinterpret_cast<uintptr_t>(address)-reinterpret_cast<uintptr_t>(base);
    CHECK(offset + 64 <= imageSize);
    return static_cast<uint32_t>(offset);
}
HMODULE load(const wchar_t* path) {
    auto h=LoadLibraryExW(path,nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    CHECK(h);
    return h;
}

NmbApi sdk() {
    NmbApi api{};
    api.size=sizeof(api);
    api.version=NMB_ABI_VERSION;
    api.host_info=[]() -> const NmbHostInfo* { return &info; };
    api.begin_group=[](const char* id) -> uint64_t {
        return testHost.begin(id);
    };
    api.submit_group=[](int accept) -> int { return policies.submit_group(accept != 0); };
    api.add_detour=[](const NmbDetour* d) -> int {
        return testHost.add(d);
    };
    api.hook_count=[](){return testHost.count();};
    api.hook_at=[](uint32_t i,NmbHookStatus* out) -> int {return testHost.at(i,out);};
    api.group_status=[](uint64_t token){return testHost.status(token);};
    api.set_enabled=[](uint64_t token,int enabled) -> int {return testHost.toggle(token,enabled!=0);};
    return api;
}

void noop(NmbCall*,void*) {}
nmb::GroupPtr request(unsigned i, unsigned char* addr, uint32_t sig) {
    auto group=std::make_shared<nmb::Group>("test"+std::to_string(i),"single");
    NmbDetour d{sizeof(NmbDetour),rva(addr),sig,NMB_EDIT_ARGS,
        info.executable_sha256,addr,20,"function",0,noop,nullptr,nullptr};
    CHECK(engine.add(group,d));
    return group;
}

void install(size_t expected) {
    nmb::HookRegistry registry;
    engine.validate(base,imageSize,info.executable_sha256,registry);
    testHost.describe();
    CHECK(engine.require(registry) && registry.hooks().size()==expected);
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
}
struct Context {
    Binary plus, minus;
    nmb::GroupPtr group;
    unsigned outer{}, inner{}, posts{}, recursion{};
};
void nested(HMODULE image) {
    auto countdown=symbol<Binary>(image,"Countdown");
    auto counts=symbol<int32_t*>(image,"counts");
    Context ctx{symbol<Binary>(image,"Plus"),symbol<Binary>(image,"Minus"),
        std::make_shared<nmb::Group>("host","test")};
    const auto add=[&](Binary f,const char* id,int order,NmbCallback pre,NmbCallback post) {
        auto ptr=reinterpret_cast<unsigned char*>(f);
        CHECK(engine.add(ctx.group,NmbDetour{sizeof(NmbDetour),rva(ptr),NMB_I32_I32_I32,
            NMB_EDIT_ARGS|NMB_SKIP|NMB_EDIT_RESULT,info.executable_sha256,ptr,20,id,order,pre,post,&ctx}));
    };
    add(countdown,"recurse",0,[](NmbCall*,void* user){
        ++static_cast<Context*>(user)->recursion;
    },nullptr);
    add(ctx.minus,"inner",0,[](NmbCall* c,void* user){
        ++static_cast<Context*>(user)->inner;
        c->args[0]+=5;
    },nullptr);
    add(ctx.plus,"invalid",1,[](NmbCall* c,void*){
        CHECK(c->skipped && c->result==100);
        c->skipped=0;
        c->result=666;
    },[](NmbCall* c,void*){
        c->args[1]=-999; // No argument changes in Post, discard entire contribution.
        c->result=888;
    });
    add(ctx.plus,"valid",2,[](NmbCall* c,void*){
        CHECK(c->skipped && c->result==100);
        c->skipped=1;
        c->result+=10;
    },[](NmbCall* c,void* user){
        CHECK(c->skipped && c->result==110 && c->args[1]==2);
        CHECK(nmb::Policies::currentStore==nullptr);
        SetLastError(999);
        ++static_cast<Context*>(user)->posts;
        c->result=105;
    });
    add(ctx.plus,"missing-result",-2,[](NmbCall* c,void*){
        c->skipped=1; // An implicit zero must not count as a replacement.
    },nullptr);
    add(ctx.plus,"first",-1,[](NmbCall* c,void* user){
        auto& current=*static_cast<Context*>(user);
        CHECK(!c->skipped && !c->has_result && ++current.outer==1);
        CHECK(current.plus(1,2)==3);
        CHECK(current.minus(2,1)==6);
        current.group->state.store(NMB_GROUP_DISABLED);
        CHECK(NmbSkipWithResult(c,100));
    },nullptr);
    install(3);
    ctx.group->state.store(NMB_GROUP_ACTIVE);
    CHECK(countdown(3,10)==10 && ctx.recursion==4);
    std::string store="fixture";
    nmb::Policies::StoreScope scope(&store);
    SetLastError(55);
    CHECK(ctx.plus(1,2)==105 && ctx.outer==1 && ctx.inner==1 && ctx.posts==1);
    CHECK(GetLastError()==55 && nmb::Policies::currentStore==&store);
    CHECK(engine.faults(*ctx.group,"invalid")==2 && engine.faults(*ctx.group,"first")==0);
    CHECK(counts[0]==1 && counts[1]==1 && engine.faults()==3);
    CHECK(ctx.plus(1,2)==3 && counts[0]==2 && ctx.outer==1);
}

void grouped(HMODULE image) {
    const auto api=sdk();
    auto x=symbol<Binary>(image,"Plus");
    auto y=symbol<Binary>(image,"Minus");
    auto z=symbol<Binary>(image,"Spare");
    int callsA=0,callsBad=0,callsZ=0;
    auto add=[&](Binary f,const char* id,int& calls,bool stale=false){
        auto ptr=reinterpret_cast<unsigned char*>(f);
        uint8_t bytes[20];
        std::memcpy(bytes,ptr,sizeof(bytes));
        if(stale) bytes[0]^=1; // Mismatch in the description only, never alter Y.
        const NmbDetour d{sizeof(NmbDetour),rva(ptr),NMB_I32_I32_I32,NMB_EDIT_ARGS,
            info.executable_sha256,bytes,sizeof(bytes),id,0,
            [](NmbCall* c,void* context){++*static_cast<int*>(context); c->args[0]+=10;},
            nullptr,&calls};
        CHECK(api.add_detour(&d));
    };
    CHECK(policies.begin("a"));
    auto first=api.begin_group("x");
    CHECK(first);
    add(x,"x",callsA);
    CHECK(api.submit_group(1) && policies.finish(true));
    CHECK(policies.begin("b"));
    auto bad=api.begin_group("xy");
    CHECK(bad);
    add(x,"x",callsBad);
    add(y,"y",callsBad,true);
    CHECK(api.submit_group(1));
    auto good=api.begin_group("z");
    CHECK(good);
    add(z,"z",callsZ);
    CHECK(api.submit_group(1) && policies.finish(true));
    CHECK(api.group_status(bad)==NMB_GROUP_PENDING && !api.set_enabled(bad,1));
    CHECK(!api.hook_count());
    install(2);
    CHECK(api.group_status(first)==NMB_GROUP_ACTIVE && api.group_status(good)==NMB_GROUP_ACTIVE);
    CHECK(api.group_status(bad)==NMB_GROUP_REJECTED && !api.set_enabled(bad,1));
    CHECK(api.group_status(0)==NMB_GROUP_UNKNOWN && !api.set_enabled(0,1));
    CHECK(api.hook_count()==4);
    unsigned rejected=0;
    for(unsigned i=0;i<4;++i) {
        NmbHookStatus row{};
        CHECK(!api.hook_at(i,&row));
        row.size=sizeof(row);
        CHECK(api.hook_at(i,&row));
        if(std::strcmp(row.group,"xy")==0) {
            ++rejected;
            CHECK(row.state==NMB_GROUP_REJECTED && *row.reason);
            CHECK(row.installed==uint32_t(!std::strcmp(row.id,"x")));
        } else CHECK(row.installed && row.state==NMB_GROUP_ACTIVE);
    }
    CHECK(rejected==2);
    CHECK(x(5,2)==17 && y(5,2)==3 && z(5,2)==18);
    CHECK(callsA==1 && callsBad==0 && callsZ==1);
    CHECK(api.set_enabled(good,0) && api.group_status(good)==NMB_GROUP_DISABLED);
    CHECK(z(5,2)==8 && callsZ==1 && x(5,2)==17 && callsA==2);
    CHECK(api.set_enabled(good,1) && z(5,2)==18 && callsZ==2);
}

void exclusions(HMODULE image) {
    auto spare=symbol<unsigned char*>(image,"Spare");
    nmb::HookRegistry registry;
    void* original=nullptr;
    CHECK(registry.require({"special",spare+64,reinterpret_cast<void*>(&noop),&original}));
    auto reserved=request(0,spare+64,NMB_I32_I32_I32);
    auto overlap=request(1,spare+128,NMB_I32_I32_I32);
    auto shifted=request(2,spare+129,NMB_I32_I32_I32);
    auto surviving=request(3,spare+192,NMB_I32_I32_I32);
    auto profile=std::make_shared<nmb::Group>("profile","wrong");
    const std::string wrong(64,'x');
    CHECK(engine.add(profile,{sizeof(NmbDetour),rva(spare),NMB_I32_I32_I32,
        0,wrong.c_str(),spare,20,"wrong",0,noop,nullptr,nullptr}));
    engine.validate(base,imageSize,info.executable_sha256,registry);
    CHECK(!reserved->valid() && !overlap->valid() && !shifted->valid() && !profile->valid());
    CHECK(surviving->valid() && engine.require(registry) && registry.hooks().size()==2);
    CHECK(!engine.verify()); // Backend has not populated an original-call slot.
}

void groupCapacity(HMODULE image) {
    auto spare=symbol<unsigned char*>(image,"Spare");
    auto large=std::make_shared<nmb::Group>("a","large");
    for (unsigned i=0;i<33;++i) {
        const auto id="item"+std::to_string(i);
        auto ptr=spare+64*i;
        CHECK(engine.add(large,{sizeof(NmbDetour),rva(ptr),NMB_I32_I32_I32,0,
            info.executable_sha256,ptr,20,id.c_str(),0,noop,nullptr,nullptr}));
    }
    auto small=request(99,spare+64*33,NMB_I32_I32_I32);
    std::vector<nmb::GroupPtr> peers;
    for (unsigned i=0;i<65;++i) peers.push_back(request(i,spare+64*34,NMB_I32_I32_I32));
    nmb::HookRegistry registry;
    engine.validate(base,imageSize,info.executable_sha256,registry);
    CHECK(large->valid() && small->valid());
    CHECK(std::count_if(peers.begin(),peers.end(),[](auto& g){return g->valid();})==64);
    CHECK(engine.require(registry) && registry.hooks().size()==35);
}

void sharedContract(HMODULE image) {
    auto spare=symbol<unsigned char*>(image,"Spare");
    auto x=request(0,spare,NMB_I32_I32_I32);
    auto readonly=std::make_shared<nmb::Group>("watch","observe");
    int observed=0;
    CHECK(engine.add(readonly,{sizeof(NmbDetour),rva(spare),NMB_I32_I32_I32,0,
        info.executable_sha256,spare,64,"watch",0,[](NmbCall* c,void* context){
            ++*static_cast<int*>(context);
            c->args[0]=100; // The peer's permissions must not leak into this listener.
        },nullptr,&observed}));
    // Reserved metadata starts outside the displaced prefix but within the fingerprint.
    nmb::HookRegistry reserved, actual;
    void* original=nullptr;
    CHECK(reserved.require({"reserved",spare+32,reinterpret_cast<void*>(&noop),&original}));
    engine.validate(base,imageSize,info.executable_sha256,reserved);
    CHECK(x->valid() && readonly->valid());
    CHECK(engine.require(actual) && actual.hooks().size()==1);
    CHECK(actual.hooks()[0].guarded_after==20);
    CHECK(MH_Initialize()==MH_OK);
    CHECK(actual.create_all([](const nmb::HookSpec& spec){
        return MH_CreateHook(spec.target,spec.detour,spec.original)==MH_OK &&
            MH_QueueEnableHook(spec.target)==MH_OK;
    }));
    CHECK(engine.verify() && MH_ApplyQueued()==MH_OK);
    readonly->state.store(NMB_GROUP_ACTIVE);
    x->state.store(NMB_GROUP_ACTIVE);
    engine.publish();
    CHECK(reinterpret_cast<Binary>(spare)(2,3)==6);
    CHECK(observed==1 && engine.faults(*readonly,"watch")==1);
}

void preparationFailure(HMODULE image) {
    auto spare=symbol<unsigned char*>(image,"Spare");
    auto healthy=request(1,spare,NMB_I32_I32_I32);
    auto failed=std::make_shared<nmb::Group>("failed","together");
    auto unsupported=symbol<unsigned char*>(image,"TooShort");
    int stale=0;
    for (unsigned i=0;i<3;++i) {
        const auto id="item"+std::to_string(i);
        auto ptr=i==1 ? unsupported : spare+64*i;
        CHECK(engine.add(failed,{sizeof(NmbDetour),rva(ptr),NMB_I32_I32_I32,NMB_EDIT_ARGS,
            info.executable_sha256,ptr,20,id.c_str(),0,[](NmbCall*,void* n){++*static_cast<int*>(n);},nullptr,&stale}));
    }
    nmb::HookRegistry actual;
    engine.validate(base,imageSize,info.executable_sha256,actual);
    CHECK(engine.require(actual) && actual.hooks().size()==3);
    CHECK(!engine.reject_site(spare+192,"unknown"));
    CHECK(MH_Initialize()==MH_OK);
    for (const auto& spec:actual.hooks()) if (spec.target==unsupported) {
        const auto failure=MH_CreateHook(spec.target,spec.detour,spec.original);
        CHECK(failure==MH_ERROR_UNSUPPORTED_FUNCTION);
        CHECK(engine.reject_site(spec.target,MH_StatusToString(failure)));
    }
    CHECK(healthy->valid() && !failed->valid());
    CHECK(engine.needed(spare) && !engine.needed(unsupported) && !engine.needed(spare+128));
    CHECK(actual.create_all([](const nmb::HookSpec& spec){
        if (!engine.needed(spec.target)) return true;
        return MH_CreateHook(spec.target,spec.detour,spec.original)==MH_OK &&
            MH_QueueEnableHook(spec.target)==MH_OK;
    }));
    CHECK(engine.verify() && MH_ApplyQueued()==MH_OK);
    healthy->state.store(NMB_GROUP_ACTIVE);
    engine.publish();
    CHECK(!engine.reject_site(spare,"late rejection"));
    CHECK(reinterpret_cast<Binary>(spare)(1,2)==4 && !stale);
}

void rejectCases(HMODULE image, bool conflict) {
    nmb::HookRegistry registry;
    auto spare=symbol<unsigned char*>(image,"Spare");
    if (conflict) {
        auto a=request(0,spare,NMB_I32_I32_I32);
        auto b=request(1,spare,NMB_VOID_I32);
        engine.validate(base,imageSize,info.executable_sha256,registry);
        CHECK(!a->valid() && !b->valid());
        CHECK(!a->reason.empty() && !b->reason.empty());
        CHECK(engine.require(registry) && registry.hooks().empty());
    } else {
        std::vector<nmb::GroupPtr> sites;
        for (unsigned i=0;i<65;++i) {
            CHECK(std::memcmp(spare,spare+64*i,20)==0);
            sites.push_back(request(i,spare+64*i,NMB_I32_I32_I32));
        }
        NmbDetour typed{sizeof(NmbDetour),rva(spare),NMB_GENERIC,NMB_EDIT_RESULT,
            info.executable_sha256,spare,24,"typed"};
        typed.layout={2,NMB_I32,{NMB_I32,NMB_I32}};
        typed.after=[](NmbFrame* c,void*) { ++c->result; };
        CHECK(engine.add(sites.front(),typed));
        engine.validate(base,imageSize,info.executable_sha256,registry);
        CHECK(engine.require(registry));
        const auto rejected=std::count_if(sites.begin(),sites.end(),[](auto& g){return !g->valid() && !g->reason.empty();});
        CHECK(!rejected && registry.hooks().size()==sites.size());
        CHECK(MH_Initialize()==MH_OK);
        CHECK(registry.create_all([](const nmb::HookSpec& spec){
            return MH_CreateHook(spec.target,spec.detour,spec.original)==MH_OK &&
                MH_QueueEnableHook(spec.target)==MH_OK;
        }));
        CHECK(engine.verify() && MH_ApplyQueued()==MH_OK);
        for (const auto& g:sites) g->state.store(NMB_GROUP_ACTIVE);
        engine.publish();
        for (unsigned i=0;i<65;++i)
            CHECK(reinterpret_cast<Binary>(spare+64*i)(-10,2)==(i==0 ? -6 : -7));
    }
}
}
int wmain(int argc,wchar_t** argv) {
    CHECK(argc==5);
    const std::wstring mode=argv[1];
    const auto hash=nmb_test::Sha256(nmb_test::ReadAll(argv[2]));
    info.size=sizeof(info);
    info.abi_version=NMB_ABI_VERSION;
    info.executable_sha256=hash.c_str();
    auto image=load(argv[2]);
    base=reinterpret_cast<unsigned char*>(image);
    const auto* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    imageSize=reinterpret_cast<const IMAGE_NT_HEADERS64*>(base+dos->e_lfanew)->OptionalHeader.SizeOfImage;
    if (mode==L"group_capacity") { groupCapacity(image); return 0; }
    if (mode==L"contract") { sharedContract(image); return 0; }
    if (mode==L"preparation") { preparationFailure(image); return 0; }
    if (mode==L"exclusions") { exclusions(image); return 0; }
    if (mode==L"groups") { grouped(image); return 0; }
    if (mode==L"nested") { nested(image); return 0; }
    if (mode==L"conflict" || mode==L"capacity") {
        rejectCases(image,mode==L"conflict");
        return 0;
    }

    auto plus=symbol<Binary>(image,"Plus");
    auto minus=symbol<Binary>(image,"Minus");
    auto record=symbol<Unary>(image,"RecordValue");
    auto counts=symbol<int32_t*>(image,"counts");
    const auto api=sdk();
    std::vector<Verify> probes;
    for (auto mod:mode) {
        const auto dll=load(argv[mod==L'A'?3:4]);
        auto setup=symbol<void(*)(unsigned,uint32_t,const uint8_t*)>(dll,"FixtureTarget");
        const char* names[]={"Plus","Minus","RecordValue"};
        for (unsigned i=0;i<3;++i) {
            auto ptr=symbol<unsigned char*>(image,names[i]);
            setup(i,rva(ptr),ptr);
        }
        auto desc=symbol<NmbDescribe>(dll,"NativeModDescribe")();
        CHECK(desc->min_abi<=api.version && desc->max_abi>=api.version);
        CHECK(policies.begin(desc->id));
        CHECK(policies.finish(desc->init(&api)!=0));
        probes.push_back(symbol<Verify>(dll,"Verify"));
    }
    install(3);
    const bool a=mode.find(L'A')!=mode.npos, b=mode.find(L'B')!=mode.npos;
    auto changed=[&](int arg){return (arg+(a?1:0))*(b?2:1);};
    auto result=[&](int value){value+=a?10:0; return b&&value>105 ? 105 : value;};
    CHECK(plus(3,4)==result(changed(3)+4));
    CHECK(plus(99,0)==result(a?100:198));
    CHECK(plus(a?89:50, b?(a?-80:0):10)==result(100));
    CHECK(minus(13,5)==8+(a?50:0)+(b?70:0));
    record(7);
    CHECK(counts[3]==changed(7));
    record(99);
    CHECK(counts[3]==(a?changed(7):198));

    auto exercise=[&]{
        for(int i=0;i<1000;++i) {
            CHECK(plus(-i,2)==result(changed(-i)+2));
            CHECK(minus(5,i)==5-i+(a?50:0)+(b?70:0));
        }
    };
    std::thread workers[]{std::thread(exercise),std::thread(exercise),std::thread(exercise)};
    exercise();
    for(auto& worker:workers) worker.join();
    CHECK(counts[0]==4003-(a?1:0) && counts[1]==4001 && counts[2]==(a?1:2));
    for(auto verify:probes) CHECK(verify(4005,a?2:0));
    CHECK(engine.faults()==0);
    CHECK(api.hook_count()==3*mode.size());
    for(unsigned i=0;i<api.hook_count();++i) {
        NmbHookStatus row{};
        row.size=sizeof(row);
        CHECK(api.hook_at(i,&row) && row.installed && row.state==NMB_GROUP_ACTIVE);
    }
    for(uint64_t token=1;token<=mode.size();++token) CHECK(api.set_enabled(token,0));
    CHECK(plus(99,1)==100 && counts[0]==4004-(a?1:0));
    for(auto verify:probes) CHECK(verify(4005,a?2:0));
    std::printf("PASS proof image %s, %zu modules, 3 physical hooks\n",hash.c_str(),probes.size());
}
