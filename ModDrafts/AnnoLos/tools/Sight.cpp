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
    Obj ctx,mgr,ship;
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
    for(int dist:{20,40,80,106})for(int open:{0,1}){
        std::memset(mask,open?255:0,sizeof mask);
        float pos[]{256.f+dist,256.f};
        for(int count:{16,1000,16000}){
            std::vector<double> cold,warm;
            for(int trial=0;trial<11;++trial){
                for(int i=0;i<count;++i){
                    auto& q=targets[i];q.cache.set(0x30,-1);std::memset(q.bits,0,sizeof q.bits);
                }
                for(int pass=0;pass<2;++pass){
                    int total=0;
                    auto start=std::chrono::steady_clock::now();
                    for(int i=0;i<16000;++i)total+=sight(&targets[i%count].attack,pos,0,&ship);
                    double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
                    if(total!=open*16000){printf("wrong %d %d %d\n",dist,open,total);return 5;}
                    (pass?warm:cold).push_back(ms);
                }
            }
            std::sort(cold.begin(),cold.end());std::sort(warm.begin(),warm.end());
            printf("%d %d %d %.3f %.3f\n",dist,open,count,cold[5],warm[5]);fflush(stdout);
        }
    }
}
