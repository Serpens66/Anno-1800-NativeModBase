#include "../region_building_readers.h"
#include <new>

namespace region_index_test {
using namespace nmb::region::buildings;
using pool_test::Byte;
using pool_test::put;
namespace br=nmb::region::bounds;
Byte current[64]{},region[64]{},context[80]{};
unsigned hits{};
bool withdraw{},missingRegion{};
br::SearchWindow* window{};
void* session() { return current; }
uint32_t guid(void*) {
    if (withdraw) window->clear();
    return 222;
}
void* lookup(void*,uint32_t id) {return !missingRegion && id==222 ? current : nullptr;}
void* afterHit() {++hits;return context;}
struct Range { void** first; void** last; };
struct Registry { void** table; Range range; };
const Range* enumerate(const void* self,uint32_t key) {
    return key==0x16b ? &static_cast<const Registry*>(self)->range : nullptr;
}
int run(const nmb_test::OfflineImage& file,bool isSteam) {
    const auto& profile=isSteam?steam:ubisoft;
    // Private image only. Keep the resident cell until this test process exits.
    const auto origin=reinterpret_cast<uintptr_t>(file.base);
    for (auto p=origin+0x1a060000;p<origin+0x7fff0000;p+=65536) {
        auto* mem=VirtualAlloc(reinterpret_cast<void*>(p),sizeof(br::SearchWindow),
                               MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
        if (mem) {window=new(mem) br::SearchWindow;break;}
    }
    VERIFY(window);
    br::ReaderPlan plan(file.base,isSteam,*window);
    nmb::HookRegistry registryHooks,conflict;
    conflict.reserve(file.base+(isSteam?0xc67c8e:0xc642ee));
    VERIFY(plan.ready() && !br::ReaderPlan(file.base,!isSteam,*window).ready());
    VERIFY(!plan.reserve(conflict) && !plan.reserve(conflict) && plan.reserve(registryHooks));
    VERIFY(registryHooks.reservations().size()==6 && plan.install(conflict)!=MH_OK);
    VERIFY(plan.install(registryHooks)==MH_OK && plan.matches(31) && !plan.ready());
    pool_test::bind(current,0x2bf,region);
    using Inline=void(*)(void*,void*,void*,void*);
    auto search=reinterpret_cast<Inline>(file.base+(isSteam?0x7c4830:0x7c0ec0));
    auto hit=[&](uint16_t ordinal) {
        put(region,0x18,ordinal);
        hits=0;
        search(nullptr,nullptr,nullptr,nullptr);
        return hits;
    };
    auto build=reinterpret_cast<void(*)(void*)>(file.base+profile.build);
    auto native=reinterpret_cast<Query>(file.base+profile.query);
    alignas(16) Byte cache[0xc8]{};
    cache[0xc0]=0xa5;
    struct Fixture {
        Byte asset[64],standard[32],filter[112],building[128];
    } rows[12]{};
    void* assets[12]{};
    for (unsigned i=0;i<12;++i) {
        auto& r=rows[i];
        assets[i]=r.asset;
        pool_test::bind(r.asset,3,r.standard);
        put(r.asset,10,uint16_t{0x16b});
        put(r.asset,12,uint16_t{0x114});
        put(r.asset,0x18,r.filter);
        put(r.asset,0x20,r.building);
        put(r.asset,0x28,uint64_t{3});
        put(r.standard,0x10,100u+i);
        put(r.building,0x70,0xffffffffu);
        put(r.filter,0x50,0xeeeeeeee81234567ull);
        r.filter[0x5c]=0x82;
        r.filter[0x5d]=3;
        r.filter[0x69]=4;
        r.filter[0x62]=5;
        r.filter[0x63]=6;
    }
    rows[0].filter[0x5e]=1;
    for (unsigned i=1;i<=3;++i) put(rows[i].asset,6+i*2,uint16_t{99});
    for (unsigned i=6;i<12;++i) {
        memset(rows[i].filter+0x5c,0,14);
        if (i<11) {
            const unsigned flags[]{0x5d,0x69,0x62,0x63,0x5c};
            rows[i].filter[flags[i-6]]=i==10?0x82:1;
        }
    }
    put(rows[6].building,0x70,0x81818181u);
    void* table[6]{};
    table[3]=reinterpret_cast<void*>(lookup);
    table[5]=reinterpret_cast<void*>(enumerate);
    Registry registry{table,{assets,assets+12}};
    VERIFY(pool_test::install(file,profile.registry,&registry));
    Source pass{cache,&registry,42,~0u};
    VERIFY(pool_test::install(file,profile.cache,cache));
    build(cache);
    std::unique_ptr<const Snapshot> copy;
    auto refresh=[&]{ return Snapshot::rebuild(copy,file.base,profile,pass); };
    VERIFY(!Snapshot::rebuild(copy,file.base,profile,{rows,&registry,42,~0u}));
    VERIFY(!Snapshot::rebuild(copy,file.base,profile,{cache,table,42,~0u}));
    VERIFY(!Snapshot::rebuild(copy,file.base,profile,{cache,&registry,0,~0u}));
    VERIFY(!Snapshot::rebuild(copy,file.base,profile,{cache,&registry,42,255}));
    VERIFY(refresh());
    VERIFY(copy && cache[0xc0]==0xa5);
    VERIFY(!hit(0) && !hit(8) && !hit(31));
    VERIFY(window->publish(*copy,pass));
    for (unsigned i=0;i<65536;++i)
        VERIFY(hit(static_cast<uint16_t>(i))==unsigned(i<32 && (i%8==0 || i%8==7)));
    missingRegion=true;
    VERIFY(!hit(31)); // Native fallback uses region1 without a matching row.
    missingRegion=false;
    withdraw=true;
    VERIFY(!hit(31));
    withdraw=false;
    VERIFY(!hit(0) && !hit(31));
    VERIFY(window->publish(*copy,pass) && hit(31)==1);
    VERIFY(!window->publish(*copy,{cache,&registry,43,~0u}) && !hit(31));
    VERIFY(copy->headers(pass) && !memcmp(copy->headers(pass),cache,0xc0));
    VERIFY(!copy->headers({cache,&registry,43,~0u}));
    // The unmodified selector accepts eight headers. Inspect each group
    // of eight in the fixture only, independently of Snapshot::query.
    auto projected=[&](unsigned i,uint64_t token,Byte a,Byte b,Byte c,Byte d) {
        auto* base=static_cast<const Byte*>(copy->headers(pass));
        return native(base+(i/8)*0xc0,i%8,token,a,b,c,d);
    };
    constexpr uint64_t key=0xabc1238281234567ull;
    for (unsigned i=0;i<32;++i) {
        auto check=[&](uint64_t token,Byte a,Byte b,Byte c,Byte d,uint32_t expected) {
            return native(cache,i%8,token,a,b,c,d)==expected && projected(i,token,a,b,c,d)==expected &&
                Snapshot::query(copy.get(),pass,native,static_cast<uint16_t>(i),token,a,b,c,d)==expected;
        };
        VERIFY(check(key,3,4,5,6,104) && check(key^0xffffff0000000000ull,3,4,5,6,104));
        VERIFY(check(key^1,3,4,5,6,0) && check(key^(1ull<<32),3,4,5,6,0));
        VERIFY(check(key,0,4,5,6,0) && check(key,3,0,5,6,0));
        VERIFY(check(key,3,4,0,6,0) && check(key,3,4,5,0,0));
        VERIFY(check(7,1,0,0,0,(i%8==0 || i%8==7)?106u:0u));
        VERIFY(check(7,0,1,0,0,107) && check(7,0,0,1,0,108));
        VERIFY(check(7,0,0,0,1,109) && check(key,0,0,0,0,110));
        VERIFY(check(0,0,0,0,0,0));
    }
    auto find=[&](Source s,uint16_t ordinal) {
        return Snapshot::query(copy.get(),s,native,ordinal,key,3,4,5,6);
    };
    VERIFY(!find(pass,32) && !find(pass,65535) && !find({cache,&registry,43,~0u},8));
    VERIFY(!find({rows,&registry,42,~0u},8) && !find({cache,table,42,~0u},8));
    VERIFY(!find({cache,&registry,42,0x80000000u},31));
    rows[4].filter[0x5c]=0;
    VERIFY(find(pass,0)==105 && find(pass,8)==105 && projected(31,key,3,4,5,6)==105);
    put(rows[4].filter,0x50,7u);
    rows[4].filter[0x5c]=0x82;
    VERIFY(find(pass,0)==105 && find(pass,8)==105 && projected(8,key,3,4,5,6)==105);
    put(rows[4].filter,0x50,0x81234567u);
    rows[4].filter[0x5c]=0;
    copy.reset();
    ++pass.generation;
    build(cache);
    pass.eligible=0x80000000u;
    VERIFY(refresh());
    VERIFY(copy && !find(pass,8) && find(pass,31)==105);
    VERIFY(window->publish(*copy,pass) && hit(0)==1 && !hit(8) && hit(31)==1);
    window->clear();
    VERIFY(!projected(8,key,3,4,5,6) && projected(31,key,3,4,5,6)==105);
    put(rows[5].standard,0x10,0u);
    rows[4].filter[0x5c]=0x82;
    std::swap(assets[4],assets[5]);
    copy.reset();
    ++pass.generation;
    build(cache);
    pass.eligible=~0u;
    VERIFY(refresh());
    VERIFY(copy && !find(pass,0) && !find(pass,8));
    copy.reset();
    ++pass.generation;
    // Each non-empty criteria tuple has a distinct GUID. Suppression
    // forces a zero comparison, it does not wildcard the corresponding byte.
    Fixture criteriaRows[32]{};
    void* indexed[32]{};
    for (unsigned i=0;i<32;++i) {
        auto& r=criteriaRows[i];
        indexed[i]=r.asset;
        pool_test::bind(r.asset,3,r.standard);
        put(r.asset,10,uint16_t{0x16b});
        put(r.asset,12,uint16_t{0x114});
        put(r.asset,0x18,r.filter);
        put(r.asset,0x20,r.building);
        put(r.asset,0x28,uint64_t{3});
        put(r.standard,0x10,500u+i);
        put(r.building,0x70,~0u);
        put(r.filter,0x50,0xabu);
        const unsigned flags[]{0x5c,0x5d,0x69,0x62,0x63};
        for (unsigned j=0;j<5;++j) r.filter[flags[j]]=(i>>j)&1;
    }
    registry.range={indexed,indexed+32};
    build(cache);
    VERIFY(refresh());
    const auto select=reinterpret_cast<Select>(file.base+profile.select);
    for (unsigned i=0;i<16;++i) {
        Byte input[64]{};
        put(input,0x20,0xffffffaBu);
        input[0x34]=static_cast<Byte>(0xbd | ((i&1)<<1) | ((i&2)<<5));
        input[0x35]=static_cast<Byte>(0xfc | (i>>2));
        for (unsigned mask=0;mask<256;++mask) {
            const unsigned id=((i<<1)|1)&~mask;
            const auto expected=id?500u+id:0;
            const auto bits=static_cast<Byte>(mask);
            VERIFY(select(7,input,bits)==expected);
            VERIFY(projected(31,0xabu | (uint64_t{id&1}<<32),(id>>1)&1,(id>>2)&1,
                             (id>>3)&1,(id>>4)&1)==expected);
            VERIFY(Snapshot::select(copy.get(),pass,select,7,input,bits)==expected);
            VERIFY(Snapshot::select(copy.get(),pass,select,31,input,bits)==expected);
            VERIFY(!Snapshot::select(copy.get(),pass,select,65535,input,bits));
            input[0x20]=0xaa;
            VERIFY(select(7,input,bits)==((id&1)?0:expected));
            VERIFY(Snapshot::select(copy.get(),pass,select,8,input,bits)==select(7,input,bits));
            input[0x20]=0xab;
        }
    }
    copy.reset();
    ++pass.generation;
    registry.range={assets,assets};
    build(cache);
    pass.eligible=~0u;
    VERIFY(refresh());
    VERIFY(copy && !find(pass,0) && !find(pass,31) && cache[0xc0]==0xa5);
    for (unsigned i=0;i<32;++i) VERIFY(!projected(i,key,3,4,5,6));
    copy.reset();
    for (unsigned i=0;i<8;++i) {
        put(cache,24*i+8,uintptr_t{16});
        VERIFY(!refresh() && !copy);
        put(cache,24*i+8,uintptr_t{0});
    }
    VERIFY(refresh());
    registry.range={assets+1,assets};
    VERIFY(!refresh() && !copy);
    registry.range={assets,assets+1};
    assets[0]=nullptr;
    VERIFY(!refresh() && !copy);
    printf("Region building index passed original rebuild and lookup controls\n");
    return 0;
}
}
