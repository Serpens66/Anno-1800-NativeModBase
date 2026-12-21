#include "typed_hook.h"
#include <cstdio>
#include <cstring>

// Two independently built consumers. The harness supplies only the fixture's
// RVAs and expected bytes. Neither consumer depends on libffi or the other DLL.
namespace {
#ifdef FIXTURE_A
constexpr bool first=true;
#else
constexpr bool first=false;
#endif
struct Site { unsigned index; uint32_t rva; uint8_t bytes[20]; };
Site sites[48];
bool conflict;
unsigned errors{},preCount{},postCount{},vetoCount{},pointers{};
void expect(bool test) { if(!test) ++errors; }

NmbSignature layout(unsigned i) {
    switch (i) {
    case 0:
        if constexpr(!first) if(conflict) return nmb::signature<double(uint32_t,float,double,void*,uint64_t,double,float)>();
        return nmb::signature<double(int32_t,float,double,void*,uint64_t,double,float)>();
    case 1:return nmb::signature<uint64_t()>();
    case 2:return nmb::signature<bool(bool)>();
    case 3:return nmb::signature<void(int32_t)>();
    case 4:return nmb::signature<void*(void*)>();
    case 5:return nmb::signature<int8_t(int8_t,int16_t,uint8_t,uint16_t)>();
    case 6:return nmb::signature<int64_t(int64_t,uint32_t)>();
    case 7:return nmb::signature<float(float,double,float)>();
    default:return nmb::signature<int32_t(int32_t)>();
    }
}
constexpr uint64_t marker=first ? 1000 : 2000;
void before(NmbFrame* c,void* context) {
    const auto i=static_cast<Site*>(context)->index;
    ++preCount;
    expect(!c->post && !c->state);
    c->state=marker+i;
    switch(i) {
    case 0:
        // A opts in for slot 3 only. B must still receive a masked snapshot.
        if constexpr(first) {
            auto target=nmb::object<int>(*c,3);
            expect(target && *target==0 && !nmb::mutable_object<int>(*c,3));
        } else expect(c->args[3]==1 && !nmb::object<int>(*c,3));
        expect(nmb::argument<float>(*c,1)==1.25f &&
            nmb::argument<double>(*c,2)==2.25 && nmb::argument<uint64_t>(*c,4)==0xfedcba9876543210ULL &&
            nmb::argument<double>(*c,5)==3.125);
        if(nmb::argument<int32_t>(*c,0)==99) {
            if constexpr(first) nmb::skip(*c,100.0);
        } else {
            const float v=nmb::argument<float>(*c,6);
            nmb::set_argument(*c,6,first ? v+1.f : v*2.f);
        }
        break;
    case 2:nmb::set_argument(*c,0,!nmb::argument<bool>(*c,0)); break;
    case 3:
        if(nmb::argument<int32_t>(*c,0)==99) nmb::skip(*c);
        else nmb::set_argument(*c,0,nmb::argument<int32_t>(*c,0)+(first ? 1 : 2));
        break;
    case 4:expect(c->args[0]==pointers); ++pointers; break;
    case 5:
        expect(nmb::argument<int16_t>(*c,1)==-30000 && nmb::argument<uint8_t>(*c,2)==250 &&
            nmb::argument<uint16_t>(*c,3)==62000);
        nmb::set_argument(*c,0,static_cast<int8_t>(nmb::argument<int8_t>(*c,0)+1));
        break;
    case 6:expect(nmb::argument<uint32_t>(*c,1)==0xfedcba98u); break;
    }
}
void after(NmbFrame* c,void* context) {
    const auto i=static_cast<Site*>(context)->index;
    ++postCount;
    expect(c->post && c->state==marker+i);
    if(c->skipped) ++vetoCount;
    switch(i) {
    case 0:{
        const double current=nmb::result<double>(*c);
        nmb::set_result(*c,first ? current+10.0 : current*2.0);
        break;
    }
    case 1:nmb::set_result(*c,uint64_t(nmb::result<uint64_t>(*c)+1)); break;
    case 2:expect(c->result<=1); break;
    case 3:expect(!c->has_result); break;
    case 4:expect(c->result==c->args[0] && c->result<=1);break;
    case 5:expect(nmb::result<int8_t>(*c)<0); break;
    case 6:nmb::set_result(*c,int64_t(nmb::result<int64_t>(*c)-3));break;
    case 7:nmb::set_result(*c,nmb::result<float>(*c)+0.25f);break;
    default:nmb::set_result(*c,nmb::result<int32_t>(*c)+(first ? 1 : 2));break;
    }
}
int init(const NmbApi* api) {
    if(!api || api->version!=NMB_ABI_VERSION || !api->begin_group("generic")) return 0;
    for(auto& site:sites) {
        char id[32];
        sprintf_s(id,"site.%u",site.index);
        NmbDetour d{};
        d.size=sizeof d;
        d.id=id;
        d.rva=site.rva;
        d.signature=NMB_GENERIC;
        d.layout=layout(site.index);
        if constexpr(first) if(site.index==0) d.pointers.read=1u<<3;
        d.permissions=site.index==4 ? 0u : static_cast<unsigned>(NMB_EDIT_ARGS|NMB_SKIP);
        if(site.index!=4 && site.index!=3) d.permissions|=NMB_EDIT_RESULT;
        d.sha256=api->host_info()->executable_sha256;
        d.bytes=site.bytes;
        d.length=sizeof site.bytes;
        d.before=before;
        d.after=after;
        d.user=&site;
        if(!api->add_detour(&d)) return 0;
    }
    return api->submit_group(1);
}
const NmbModule module{sizeof(NmbModule),NMB_ABI_VERSION,NMB_ABI_VERSION,0,
    first ? "proof.a" : "proof.b","1",init};
}
extern "C" __declspec(dllexport) const NmbModule* NativeModDescribe(){return &module;}
extern "C" __declspec(dllexport) void FixtureTarget(unsigned i,uint32_t rva,const uint8_t* bytes,bool incompatible) {
    sites[i].index=i;
    sites[i].rva=rva;
    std::memcpy(sites[i].bytes,bytes,sizeof sites[i].bytes);
    conflict=incompatible;
}
extern "C" __declspec(dllexport) bool Verify(unsigned total,unsigned vetoes) {
    return !errors && preCount==total && postCount==total && vetoCount==vetoes;
}
