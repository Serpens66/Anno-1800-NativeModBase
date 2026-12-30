#include "profiles.h"
#include "tests/offline_image.h"
#include <intrin.h>
#include <chrono>
#include <algorithm>
#include <cstdio>
#include <cstdint>

__declspec(thread) unsigned char fixture[0x3000];
struct Obj {
    unsigned char data[0x300]{};
    template<class T> void set(int off,T v){std::memcpy(data+off,&v,sizeof v);}
};
static bool local(void*) {return false;}
static void* absent(void*,int,unsigned char) {return nullptr;}
struct Target {
    Obj owner,attack,cache;
    unsigned bits[111*4]{};
};
int wmain(int argc,wchar_t**argv){
    nmb_test::OfflineImage img;
    if(argc!=2||!img.Load(argv[1],nmb::Profiles[0].hash,true))return 2;
    auto t=nmb_test::ReadAll(L"los.bin");
    if(nmb_test::Sha256(t)!="2028e21b989cd7aeb46709039a2babc9e1ed46257250d8494487c59c7835a336")return 3;
    // Populate only data pages in our own offline copy.
    auto data=[&](size_t off,auto v){
        DWORD old,tmp;
        if(!VirtualProtect(img.base+off,sizeof v,PAGE_READWRITE,&old))std::abort();
        std::memcpy(img.base+off,&v,sizeof v);
        if(!VirtualProtect(img.base+off,sizeof v,old,&tmp))std::abort();
    };
    data(0x62d1b64,55);data(0x62bc3a8,t.data()+12);data(0x62bc3b0,t.data()+48892);
    data(0x62bc3c0,t.data()+48892);data(0x62bc3c8,t.data()+t.size());
    auto tls=*reinterpret_cast<unsigned char**>(__readgsqword(0x58))+0x1580;
    if(tls<fixture||tls+8>fixture+sizeof fixture)return 4;
    Obj ctx,mgr;
    void* cv[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(&local)};
    void* ov[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(&absent)};
    ctx.set(0,cv);ctx.set(0x2c0,&mgr);auto ptr=&ctx;std::memcpy(tls,&ptr,8);
    unsigned mask[256*8];mgr.set(0xd0,256);mgr.set(0xd4,256);mgr.set(0xd8,8);mgr.set(0xe0,mask);
    using Sight=bool(*)(void*,const float*,unsigned char,void*);
    auto sight=reinterpret_cast<Sight>(img.base+0xcf3550);
    std::vector<Target> targets(16000);
    for(auto& q:targets){
        q.owner.set(0,ov);q.owner.set(0x40,256.f);q.owner.set(0x48,256.f);
        q.attack.set(8,&q.owner);q.attack.set(0x60,&q.cache);
        q.cache.set(0,256.f);q.cache.set(4,256.f);q.cache.set(8,128);q.cache.set(12,128);
        q.cache.set(0x18,111);q.cache.set(0x1c,111);q.cache.set(0x20,4);q.cache.set(0x28,q.bits);
    }
    // Identical fleet queries, opposite peer traversal order. Compare per-query results
    // and final grids, including partial growth and an obstacle mask.
    std::vector<unsigned char> results(16000);
    std::vector<unsigned> saved;
    unsigned hits=0;
    std::vector<Obj> fleet(1000);
    for(int id=0;id<1000;++id){
        fleet[id].set(0x40,230.f+float(id%40)*2.f);
        fleet[id].set(0x48,232.f+float(id/40)*2.f);
    }
    std::vector<double> cold,warm;
    for(int trial=0;trial<51;++trial){
    hits=0;
    for(unsigned i=0;i<2048;++i) mask[i]=~((i*2654435761u)&(i*1299827u)&(i*12347u)&0x11111111u);
    for(int peer=0;peer<2;++peer){
        for(int i=0;i<16;++i){
            auto& q=targets[i]; q.cache.set(0x30,-1); std::memset(q.bits,0,sizeof q.bits);
            float x=256.f+2.f*i;q.owner.set(0x40,x);q.cache.set(0,x);q.cache.set(8,128+i);
        }
        for(int pass=0;pass<2;++pass){
        auto start=std::chrono::steady_clock::now();
        for(int i=0;i<16000;++i){
            int k=peer?15999-i:i;
            int id=k/16;
            float pos[]{230.f+float(id%40)*2.f,232.f+float(id/40)*2.f};

            bool result=sight(&targets[k%16].attack,pos,0,&fleet[id]);
            if(!peer&&!pass){results[k]=result;hits+=result;}
            else if((results[k]!=0)!=result){printf("mismatch at %d\n",k);return 6;}
        }
        (pass?warm:cold).push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
        }
        std::vector<unsigned> bits;
        for(int i=0;i<16;++i)bits.insert(bits.end(),targets[i].bits,targets[i].bits+444);
        if(peer && saved!=bits)return 7;
        saved=bits;
    }
    }
    for(auto& series:{&cold,&warm}){
        std::sort(series->begin(),series->end());
        printf("p50 %.4f p95 %.4f ms\n",(*series)[51],(*series)[96]);
    }
    printf("reverse order matched %u/16000 visible, grids equal\n",hits);
    return hits==0||hits==16000?8:0;
}
