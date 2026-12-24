// Exercise the real decision path with synthetic native services and independent
// fixture offsets. No game code, live hooks or consumer headers are required.
#include "../combat_hooks.cpp"
#include <cstdio>

namespace {
int failures{}, calls{}, votes{}, queries{};
#define CHECK(x) do { if (!(x)) { ++failures; std::printf("FAIL %d: %s\n",__LINE__,#x); } } while(false)
using namespace nmb;
bool allowed = true;
uint32_t vote = NMB_VOTE_DENY;
int16_t kind = 4, targetKind = 0;
bool valid = true;
alignas(8) unsigned char balance[0x58]{}, list[0x20]{}, first[0x28]{}, second[0x28]{};
void* entries[]{first,second};
void* table[4]{};
void** source = table;
void** target = table;
NmbAreaOnlyFire seen{};
template<class T> void Put(unsigned char* ptr, size_t offset, T value) {
    std::memcpy(ptr+offset,&value,sizeof value);
}
void* FixtureProperty(void* object, uint16_t id, bool required) {
    CHECK(required);
    if (id==0x13b && object==&target) return object;
    CHECK(id==0x34e && object==&source);
    return list;
}
bool Original(void* self, void* victim, int) {
    ++calls;
    CHECK(self==&source && victim==&target);
    SetLastError(472);
    return allowed;
}
AttackType* Type(AttackType* out,void* self,int mode) {
    ++queries;
    CHECK(self==&source && mode==5);
    *out={kind,static_cast<uint8_t>(valid),0};
    SetLastError(11);
    return out;
}
uint32_t Dispatch(const char* id,const void* ptr,uint32_t size) noexcept {
    CHECK(!std::strcmp(id,NMB_CAP_AREA_ONLY_FIRE) && size==sizeof seen);
    ++votes;
    std::memcpy(&seen,ptr,sizeof seen);
    return vote;
}
bool Run(uintptr_t caller=1, int mode=5) {
    const auto before=calls;
    const bool result=fire::Invoke(caller,&source,&target,mode);
    CHECK(calls==before+1 && GetLastError()==472);
    return result;
}
}

namespace {
alignas(8) unsigned char shooter[0x60]{}, victim[0x60]{}, attackable[0x68]{}, weapon[0x10]{};
bool visible{},aligned=true;
int32_t trackingSlot=2;
int trackingCalls{},sightCalls{},reservationVotes{};
uint32_t indexNow=11,decision=NMB_VOTE_DENY;
void* victimProperty(void* object,uint16_t id,bool required) {
    CHECK(object==victim && id==0x13b && !required);
    return attackable;
}
bool tracking(void* w,void* t,int32_t* slot,uint8_t* reserved) {
    CHECK(w==weapon && t==victim);
    ++trackingCalls;
    if (reserved) *reserved=1;
    *slot=trackingSlot;
    SetLastError(318);
    return aligned;
}
bool visibility(void* object,const float* pos,uint8_t,void* from) {
    ++sightCalls;
    CHECK(object==attackable && pos[0]==12.f && pos[1]==34.f && from==shooter);
    SetLastError(119);
    return visible;
}
uint32_t ReservationVote(const char* id,const void* ptr,uint32_t size) noexcept {
    ++reservationVotes;
    const auto& data=*static_cast<const NmbFireReservation*>(ptr);
    CHECK(!std::strcmp(id,NMB_CAP_FIRE_RESERVATION) && size==sizeof data && data.size==size);
    CHECK(data.slot==uint32_t(trackingSlot) && !data.native_has_los && !data.reserved);
    return decision;
}
void TestReservation() {
    alignas(8) unsigned char frame[0x380]{};
    void* vtable[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(&victimProperty)};
    Put(victim,0,vtable);
    Put(victim,0x28,uint64_t{0x8001004000000001ull});
    Put(weapon,8,shooter);
    Put(shooter,0x28,uint64_t{1});
    Put(shooter,0x40,12.f); Put(shooter,0x48,34.f);
    Put(attackable,8,victim);
    Put(frame,0x58,victim); Put(frame,0x360,weapon);
    frame[0x44]=frame[0x378]=frame[0x368]=1;
    void* clock=shooter;
    reservation::clockSlot=reinterpret_cast<unsigned char*>(&clock);
    reservation::nextIndex=+[](void* object){CHECK(object==shooter); return indexNow;};
    reservation::returnSite=123;
    reservation::original=tracking;
    reservation::sight=visibility;
    SetCombatDispatch(ReservationVote);
    const auto run=[&](bool expected,uintptr_t caller=123,bool secondary=false) {
        auto* slot=reinterpret_cast<int32_t*>(frame+0x64);
        const auto before=trackingCalls;
        CHECK(reservation::Invoke(caller,reinterpret_cast<uintptr_t>(frame),weapon,victim,
              slot,secondary?nullptr:frame+0x61)==expected);
        CHECK(trackingCalls==before+1 && GetLastError()==318);
        const bool released=aligned && !expected;
        CHECK(*slot==(released ? (trackingSlot==2?-1:2) : trackingSlot));
        if (released && trackingSlot!=2) {
            CHECK(frame[0x61]==1 && *slot==2);
            CHECK(*slot!=0 && *slot!=1);
        }
    };
    run(true); // Cold cache must stay with Vanilla.
    Put(attackable,0x60,weapon);
    run(true,124); run(true,123,true);
    aligned=false; run(false); aligned=true;
    for (auto off:{0x44,0x378,0x368}) { frame[off]=0; run(true); frame[off]=1; }
    indexNow=12; run(true); indexNow=11;
    // A non-empty cache does not make an early identity rejection a terrain obstruction.
    Put(victim,0x28,uint64_t{}); run(true);
    Put(victim,0x28,uint64_t{0xc001004000000001ull}); run(true);
    Put(victim,0x28,uint64_t{0x8001004000000001ull});
    CHECK(!sightCalls && !reservationVotes);
    visible=true; run(true); visible=false;
    CHECK(sightCalls==1 && !reservationVotes);
    decision=0; run(true);
    decision=NMB_VOTE_DENY; run(false);
    CHECK(sightCalls==3 && reservationVotes==2);
    for (trackingSlot=0;trackingSlot<2;++trackingSlot) {
        const auto readyOffset=trackingSlot?0x378:0x44;
        const auto otherOffset=trackingSlot?0x44:0x378;
        frame[readyOffset]=0; run(true); frame[readyOffset]=1;
        frame[otherOffset]=0; run(false); frame[otherOffset]=1;
        run(false);
    }
    trackingSlot=3; run(true);
    CHECK(sightCalls==7 && reservationVotes==6);
    reservation::clockSlot=nullptr;
}
}

namespace {
unsigned char tower[0x60]{},queueData[0x60]{},gun[0x20]{},objects[3][0x60]{},properties[3][0x68]{};
void* node{};
bool mobile{}, fixedTarget{};
unsigned char mover[0x38]{};
unsigned mask=6, ranked{}, checked{}, ballots{};
float reach=30;
void* SearchProperty(void* obj,uint16_t id,bool required) {
    CHECK(!required);
    if (obj==tower && id==0x141) return queueData;
    if (obj==tower && id==0x16f) return mobile?mover:nullptr;
    if (id==0x16f) return fixedTarget?nullptr:obj;
    for (int i=0;i<3;++i) if (obj==objects[i] && id==0x13b) return properties[i];
    CHECK(false);
    return nullptr;
}
void TestSearch() {
    void* vtable[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(&SearchProperty)};
    node=&node;
    Put(tower,0,vtable); Put(queueData,8,tower); Put(queueData,0x18,&node); Put(gun,8,tower);
    void* items[]{objects[0],objects[1],objects[2]};
    void** bounds[]{items,items+3};
    unsigned char input[0x48]{};
    Put(input,0x40,bounds);
    for (int i=0;i<3;++i) {
        Put(objects[i],0x28,uint64_t(1+i));
        Put(objects[i],0,vtable); Put(objects[i],0x40,float(i+1)*10);
        Put(properties[i],8,objects[i]); Put(properties[i],0x60,items);
    }
    Put(mover,8,tower);
    idle::walkingConfig=+[](const void* asset)->const void* { CHECK(asset==tower); return mover; };
    idle::waterReady=true;
    SetIdleSearchDelivery(true,false);
    idle::returnSite=7;
    idle::rangeOf=+[](void* obj){ CHECK(obj==gun); return reach; };
    idle::sight=+[](void* obj,const float* pos,uint8_t flag,void* src) {
        ++checked;
        CHECK(src==tower && !pos[0] && !pos[1] && !flag);
        return obj==properties[0]?bool(mask&1):obj==properties[1]?bool(mask&2):bool(mask&4);
    };
    idle::original=+[](void* obj,void* candidates,uintptr_t a,uintptr_t b,uint8_t gate)->void* {
        ++ranked;
        CHECK(obj==gun && a==42 && b==23 && gate==1 && GetLastError()==971);
        auto* rows=fire::Read<void*>(candidates,0x40);
        auto** begin=fire::Read<void**>(rows,0);
        auto** end=fire::Read<void**>(rows,8);
        if (*begin==objects[1]) CHECK(end==begin+2 && begin[1]==objects[2]);
        return *begin;
    };
    SetCombatDispatch(+[](const char* id,const void* ptr,uint32_t size) noexcept {
        ++ballots;
        const auto* event=static_cast<const NmbIdleSearch*>(ptr);
        CHECK(!std::strcmp(id,mobile?NMB_CAP_IDLE_WATER_SEARCH:NMB_CAP_IDLE_SEARCH) && size==sizeof *event &&
              event->candidates==3 && event->visible==2);
        return decision;
    });
    const auto run=[&](uintptr_t caller=7) {
        const auto before=ranked;
        SetLastError(971);
        auto* result=idle::Invoke(caller,gun,input,42,23,1);
        CHECK(ranked==before+1 && items[0]==objects[0] && items[1]==objects[1] && items[2]==objects[2]);
        return result;
    };
    CHECK(run()==objects[0]); // Missing owner asset.
    Put(tower,0x18,tower);
    CHECK(run(8)==objects[0]);
    mobile=true; CHECK(run()==objects[0]); mobile=false;
    for (auto off:{0x20,0x28,0x39,0x50}) {
        queueData[off]=1; CHECK(run()==objects[0]); queueData[off]=0;
    }
    node=items; CHECK(run()==objects[0]); node=&node;
    gun[0x18]=1; CHECK(run()==objects[0]); gun[0x18]=0;
    objects[1][0x2f]=0x40; CHECK(run()==objects[0]); objects[1][0x2f]=0;
    void* many[9]{};
    bounds[0]=many; bounds[1]=many+9; many[0]=objects[0]; CHECK(run()==objects[0]);
    bounds[0]=items; bounds[1]=items+3;
    reach=29; CHECK(run()==objects[0]); reach=30;
    Put(properties[2],0x60,uintptr_t{}); CHECK(run()==objects[0]); Put(properties[2],0x60,items);
    bounds[1]=items+1; CHECK(run()==objects[0]); bounds[1]=items+3;
    CHECK(!checked && !ballots);
    mask=0; CHECK(run()==objects[0]);
    mask=7; CHECK(run()==objects[0]);
    CHECK(!ballots);
    mask=6; decision=NMB_VOTE_NONE; CHECK(run()==objects[0]);
    decision=NMB_VOTE_DENY; CHECK(run()==objects[1]);
    CHECK(checked==12 && ballots==2);
    fixedTarget=true; CHECK(run()==objects[0]);
    SetIdleSearchDelivery(false,true);
    fixedTarget=false; CHECK(run()==objects[0]);
    mobile=true; fixedTarget=true;
    for (int layer=0;layer<8;++layer) {
        mover[0x30]=static_cast<unsigned char>(layer);
        CHECK(run()==objects[layer==2?1:0]);
    }
    mover[0x30]=2;
    properties[1][0x3c]=4; CHECK(run()==objects[0]); properties[1][0x3c]=0;
    Put(objects[1],0x28,uint64_t{0x4000000000000002ull}); CHECK(run()==objects[0]);
    Put(objects[1],0x28,uint64_t{2});
    for (auto off:{0x20,0x28,0x39,0x50}) {
        queueData[off]=1; CHECK(run()==objects[0]); queueData[off]=0;
    }
    CHECK(checked==15 && ballots==3);
    SetIdleSearchDelivery(true,true);
    CHECK(run()==objects[1]);
    mobile=false; fixedTarget=false; CHECK(run()==objects[1]);
    // Exercise the real idle adapter, with synthetic native layouts and services.
    static unsigned char manager[0x240]{},planner[0xd8]{},updates[16]{},layer[64]{},grid[160]{},
        world[0xa8]{},fine[32]{},padded[32]{},coarse[32]{};
    static unsigned cells[128*128],bits[512],pad[512],tiles[16];
    static unsigned reads=0;
    std::fill_n(cells,128*128,0x3ffffffdu);
    std::fill_n(bits,512,~0u); std::fill_n(pad,512,~0u); std::fill_n(tiles,16,~0u);
    auto bind=[](unsigned char* map,unsigned size,unsigned* data) {
        Put(map,8,size); Put(map,12,size); Put(map,16,(size+31)/32); Put(map,24,data);
    };
    bind(fine,128,bits); bind(padded,128,pad); bind(coarse,16,tiles);
    Put(world,0x70,fine); Put(world,0x78,padded); Put(world,0xa0,coarse);
    Put(manager,0x220,planner); manager[0x238]=1;
    unsigned mapping=0;
    void* layers[]{layer};
    Put(planner,0xa8,&mapping); Put(planner,0xb0,layers); Put(planner,0xb8,layers+1); Put(planner,0xc8,updates);
    Put(layer,8,1u); Put(layer,12,1.f); Put(layer,16,.5f); Put(layer,24,grid);
    Put(layer,40,128u); Put(layer,44,128u);
    Put(grid,0,grid); Put(grid,32,128u); Put(grid,36,128u); Put(grid,56,cells);
    idle::maps={+[]()->const void*{return world;},+[]()->const void*{++reads;return manager;},
        +[](const void* a)->const void*{return a==objects[0]?a:nullptr;},grid,grid+1,grid+2};
    idle::inlandReady=true;
    mobile=true; fixedTarget=true;
    Put(objects[0],0x18,objects[0]); Put(objects[0],0x40,64.f); Put(objects[0],0x48,64.f);
    idle::original=+[](void*,void* candidates,uintptr_t,uintptr_t,uint8_t)->void* {
        ++ranked;
        CHECK(GetLastError()==971);
        auto rows=fire::Read<void*>(candidates,0x40);
        return *fire::Read<void**>(rows,0);
    };
    SetCombatDispatch(+[](const char* id,const void* ptr,uint32_t size) noexcept {
        const auto* event=static_cast<const NmbIdleSearch*>(ptr);
        CHECK(!std::strcmp(id,NMB_CAP_IDLE_INLAND_SEARCH) && size==sizeof *event &&
              event->candidates==3 && event->visible==2);
        return decision;
    });
    auto pick=[&](unsigned expected,uint8_t gate=0) {
        auto before=ranked;
        SetLastError(971);
        CHECK(idle::Invoke(7,gun,input,0,0,gate)==objects[expected]);
        CHECK(ranked==before+1 && items[0]==objects[0] && items[1]==objects[1] && items[2]==objects[2]);
    };
    pick(0);
    SetIdleSearchDelivery(false,false,true);
    pick(0,1);
    fixedTarget=false; pick(0); fixedTarget=true;
    Put(objects[0],0x18,tower); pick(0); Put(objects[0],0x18,objects[0]);
    queueData[0x20]=1;
    for (unsigned i=0;i<1000;++i) pick(0);
    queueData[0x20]=0;
    for (auto off:{0x28,0x39,0x50}) { queueData[off]=1; pick(0); queueData[off]=0; }
    gun[0x18]=1; pick(0); gun[0x18]=0;
    CHECK(!reads);
    pick(1);
    decision=0; pick(0); decision=NMB_VOTE_DENY;
    mask=0; pick(0); mask=6;
    reach=100; pick(0); reach=30;
    planner[0xd0]=1; pick(0); planner[0xd0]=0;
    updates[8]=1; pick(0); updates[8]=0;
    manager[0x238]=0; pick(0); manager[0x238]=1;
    mapping=1; pick(0); mapping=0;
    for (auto word:{bits+258,pad+258,tiles+8}) { *word=0; pick(0); *word=~0u; }
    for (unsigned i=0;i<128;++i) {
        cells[64*128+i]=2; pick(i>=33 && i<=95?0:1); cells[64*128+i]=1;
    }
    Put(grid,0,grid+3); pick(0);
    Put(grid,0,grid+1);
    unsigned page[256],*pages[64];
    std::fill_n(page,256,1u); std::fill_n(pages,64,&page[0]);
    Put(grid,60,8u); Put(grid,72,pages);
    pick(1); pages[36]=nullptr; pick(0); pages[36]=page;
    page[2]=0; pick(0);
    Put(grid,0,grid+2);
    unsigned char roots[64]{},children[64]{};
    for (auto off:{0,16,32,48}) roots[off]=children[off]=1;
    Put(grid,56,roots); Put(grid,128,6u); Put(grid,136,6u); Put(grid,140,2u);
    pick(1); roots[48]=3; pick(0); Put(roots,56,children); pick(1);
    children[0]=2; pick(0); children[0]=1; children[48]=2; pick(1);
    // A real list can contain many more entries than the visibility budget.
    // First is the simulated original winner. Later entries must remain intact.
    static unsigned char group[256][0x60]{},receivers[256][0x68]{};
    static bool armed[256]{},visibleFlags[256]{};
    static unsigned visits=0,reported=0;
    void* groupTable[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(
        +[](void* obj,uint16_t id,bool required)->void* {
            const auto idx=(reinterpret_cast<uintptr_t>(obj)-reinterpret_cast<uintptr_t>(group))/sizeof(group[0]);
            CHECK(idx<256);
            if (id==0x13c && required) return armed[idx]?obj:nullptr;
            if (id==0x16f && !required) return nullptr;
            if (id==0x13b && !required) return receivers[idx];
            CHECK(false); return nullptr;
        })};
    void* all[256]{};
    for (unsigned i=0;i<256;++i) {
        all[i]=group[i];
        Put(group[i],0,groupTable); Put(group[i],0x18,objects[0]); Put(group[i],0x28,uint64_t(100+i));
        Put(group[i],0x40,i<224?64.f:float(i-223)*.5f); Put(group[i],0x48,i<224?64.f:0.f);
        Put(receivers[i],8,all[i]); Put(receivers[i],0x60,items);
    }
    bounds[0]=all; bounds[1]=all+256;
    Put(grid,0,grid); Put(grid,56,cells);
    idle::sight=+[](void* obj,const float*,uint8_t,void*) {
        ++visits; SetLastError(42);
        return visibleFlags[(reinterpret_cast<uintptr_t>(obj)-reinterpret_cast<uintptr_t>(receivers))/sizeof(receivers[0])];
    };
    SetCombatDispatch(+[](const char* id,const void* ptr,uint32_t size) noexcept {
        const auto* e=static_cast<const NmbIdleWinner*>(ptr);
        CHECK(!std::strcmp(id,NMB_CAP_IDLE_WINNER) && size==sizeof *e && !e->reserved);
        CHECK(e->sight_queries==visits && e->remote_building==reads);
        ++reported; return decision;
    });
    SetIdleSearchDelivery(false,false,false,true);
    auto verify=[&](unsigned expected,unsigned windows,unsigned expectedQueries,unsigned events,uint8_t gate=0) {
        visits=reads=reported=0;
        auto before=ranked;
        SetLastError(971);
        CHECK(idle::Invoke(7,gun,input,0,0,gate)==group[expected]);
        CHECK(ranked==before+1 && reads==windows && visits==expectedQueries && reported==events && GetLastError()==971);
        for (unsigned i=0;i<256;++i) CHECK(all[i]==group[i]);
    };
    visibleFlags[240]=true; verify(0,1,16,0);
    visibleFlags[239]=true; verify(239,1,16,1);
    decision=0; verify(0,1,16,1); decision=NMB_VOTE_DENY;
    visibleFlags[224]=true; verify(224,1,1,1);
    verify(0,0,0,0,1);
    cells[64*128+90]=2; verify(0,1,0,0); cells[64*128+90]=1;
    planner[0xd0]=1; verify(0,1,0,0); planner[0xd0]=0;
    for (auto off:{0x20,0x28,0x39,0x50}) { queueData[off]=1; verify(0,0,0,0); queueData[off]=0; }
    gun[0x18]=1; verify(0,0,0,0); gun[0x18]=0;
    Put(group[255],0x40,.25f); visibleFlags[255]=true; verify(255,1,1,1);
    Put(group[255],0x40,.5f); verify(224,1,1,1); // Equal distance keeps native order.
    Put(group[0],0x40,.1f); Put(group[0],0x48,0.f);
    visibleFlags[0]=true; verify(0,0,1,0);
    visibleFlags[0]=false; armed[0]=armed[255]=true; verify(255,0,2,1);
    armed[255]=false; visibleFlags[224]=visibleFlags[255]=false; Put(group[255],0x40,16.f);
    visibleFlags[238]=true; verify(238,0,16,1);
    visibleFlags[238]=false; verify(0,0,16,0);
    Put(receivers[224],0x60,uintptr_t{}); verify(0,0,1,0);
    SetIdleSearchDelivery(false,false);
    idle::maps={}; idle::inlandReady=false;
}
}

int main() {
    TestSearch();
    TestReservation();
    table[3]=reinterpret_cast<void*>(&FixtureProperty);
    fire::original=Original;
    fire::returns={1,2};
    fire::api={Type, +[](void*){return targetKind;}, +[]()->const void*{return balance;},
        +[](const void* asset){return asset;},
        +[](const void* asset)->const void*{return asset==first ? asset : nullptr;},
        +[](const void* asset)->const void*{return asset==second ? asset : nullptr;}};
    SetCombatDispatch(Dispatch);
    // Flak row 4, Ship only in Untargeted. A failed original is final.
    Put(balance,0x40,2u); Put(balance,0x44,2u); Put(balance,0x48,0x15u);
    CHECK(fire::Hook(&source,&target,5) && calls==1 && !queries);
    CHECK(Run(3) && Run(1,2) && Run(2,0) && !queries && !votes);
    allowed=false;
    CHECK(!Run() && !queries && !votes);
    allowed=true;
    CHECK(!Run(1) && !Run(2) && votes==2 && !seen.projectile_override);
    CHECK(seen.attack_type==4 && seen.target_type==0 && seen.size==sizeof seen);
    vote=NMB_VOTE_NONE;
    CHECK(Run() && votes==3);
    vote=NMB_VOTE_DENY;
    targetKind=1;
    CHECK(Run() && votes==3);
    targetKind=0;
    Put(balance,0x44,3u); CHECK(Run() && votes==3);
    Put(balance,0x44,2u); Put(balance,0x40,3u); CHECK(Run() && votes==3);
    Put(balance,0x40,2u);
    valid=false; CHECK(Run() && votes==3);
    valid=true; kind=6; CHECK(Run() && votes==3);
    kind=4; targetKind=-1; CHECK(Run() && votes==3);
    targetKind=0;
    Put(list,0x10,entries); Put(list,0x18,entries+2);
    Put(second,0x20,111134u);
    CHECK(!Run() && votes==4 && seen.projectile_override==111134 && seen.override_is_buff && !seen.override_is_item);
    // Same projectile, different source. First nonzero wins, then expires.
    Put(first,0x20,111134u);
    CHECK(!Run() && votes==5 && seen.override_is_item && !seen.override_is_buff);
    Put(list,0x18,entries);
    CHECK(!Run() && votes==6 && !seen.projectile_override && !seen.override_is_item && !seen.override_is_buff);
    Put(list,0x18,reinterpret_cast<uintptr_t>(entries)+1);
    CHECK(Run() && votes==6);
    std::printf("fire adapter: %d originals, %d snapshots, %d failures\n",calls,votes,failures);
    return failures ? 1 : 0;
}
