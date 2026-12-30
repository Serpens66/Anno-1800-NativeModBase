/* The checks of both executables run on the original bytes. The decision, the
   selection and the order of the calls run on synthetic objects with counters in
   place of the game functions. No game code is executed. */
#include "offline_image.h"
#include "../profiles.h"
#include "../takeover.h"
#include <cstdio>

namespace to=nmb::takeover;
namespace {
unsigned checks=0, failures=0;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; std::printf("FAIL line %d: %s\n",__LINE__,#x); } } while(false)
using Byte=unsigned char;
template<class T> void put(Byte* at,size_t offset,T value) { std::memcpy(at+offset,&value,sizeof value); }

constexpr uint16_t Island=0x2202, Ai=25, Human=0;
struct Object {
    alignas(16) Byte raw[0x80]{};
    Byte building[0x40]{}, asset[8]{}, slot[0x20]{}, module[0x40]{}, modules[0x40]{}, attackable[0x40]{}, building2[0x150]{};
    bool hasBuilding=true, excluded=false, hasSlot=false, gone=false, isModule=false, isMain=false, canRuin=false;
};
std::vector<std::string> calls;
std::vector<Object*> world;
Object* removes{};      // disappears when the first building changes its owner
uint32_t vote;
unsigned votes;
NmbTakeoverBuildings seen;
uint16_t mode;
bool profileFound=true;
Byte profileProperty[0x80], asset;

Object* of(const Byte* raw) { for (auto* o:world) if (o->raw==raw) return o; return nullptr; }
void* property(Byte* raw,uint16_t type,uint8_t direct) {
    CHECK(direct==1);
    auto* o=of(raw);
    if (type==276) return o->hasBuilding ? o->building : nullptr;
    if (type==277) return o->isModule ? o->module : nullptr;
    if (type==291) return o->isMain ? o->modules : nullptr;
    if (type==315) return o->canRuin ? o->attackable : nullptr;
    CHECK(type==283);
    return o->excluded ? o->building : nullptr;
}
void* vtable[8]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(&property)};
bool resolve(to::Reference* ref) {
    for (auto* o:world) if (!o->gone && to::load<uint64_t>(o->raw,0x28)==ref->identity) { ref->object=o->raw; return true; }
    ref->object=nullptr;
    return false;
}
const Byte* slotOf(const void* a) { for (auto* o:world) if (o->asset==a) return o->hasSlot ? o->slot : nullptr; return nullptr; }
const Byte* replacementOf(const void* a) { for (auto* o:world) if (o->asset==a) return o->building2; return nullptr; }
std::string name(const Byte* raw) { return std::to_string(to::load<uint32_t>(raw,0x28)); }
void owner(Byte* raw,uint16_t participant) {
    calls.push_back("owner "+name(raw)+" "+std::to_string(participant));
    put(raw,0xc,participant);
    if (removes) { removes->gone=true; removes=nullptr; }
}
void record(void* building,uint8_t removed,uint8_t special) {
    CHECK(removed==1 && special==0);
    auto* raw=to::load<Byte*>(building,8);
    calls.push_back("record "+name(raw)+" of "+std::to_string(to::load<uint16_t>(raw,0xc)));
}
uint32_t profileOf(Byte* game,uint16_t participant) { CHECK(!game && participant==Ai); return 77; }
const void* lookup(Byte*,uint32_t guid) { CHECK(guid==77); return profileFound ? &asset : nullptr; }
const Byte* participantProperty(const void* a) { CHECK(a==&asset); return profileProperty; }
NmbTakeoverModules seenModules;
unsigned moduleVotes;
uint32_t moduleVote;
uint32_t decide(const char* id,const void* data,uint32_t size) noexcept {
    if (!std::strcmp(id,NMB_CAP_TAKEOVER_MODULES)) {
        ++moduleVotes;
        CHECK(size==sizeof seenModules);
        std::memcpy(&seenModules,data,sizeof seenModules);
        return moduleVote;
    }
    ++votes;
    CHECK(calls.size()==1 && !std::strcmp(id,NMB_CAP_TAKEOVER_BUILDINGS) && size==sizeof seen);
    std::memcpy(&seen,data,sizeof seen);
    return vote;
}
Byte thread[0x1600], session[0x100], objects[0x600], lists[0xa0], sentinel[0x28], nodes[2][0x28], area[0x60];
Byte* threadNow=thread;
void add(Object& o,uint32_t number) {
    put(o.raw,0,static_cast<void*>(vtable));
    put<uint16_t>(o.raw,0xc,Ai);
    put(o.raw,0x18,static_cast<void*>(o.asset));
    put(o.raw,0x28,uint64_t(Island)<<32|number);
    put<uint32_t>(o.raw,0x58,5);
    put(o.building,8,static_cast<void*>(o.raw));
    world.push_back(&o);
}
}
int wmain(int argc,wchar_t** argv) {
    if (argc!=3) return 2;
    const bool steam=!std::wcscmp(argv[2],L"steam");
    nmb_test::OfflineImage image;
    if (!image.Load(argv[1],nmb::Profiles[steam].hash)) return 2;
    CHECK(to::hooks(nullptr).empty() && !to::prepare(nullptr,!steam,image.base) && !to::prepare(nullptr,steam,nullptr));
    const auto& s=to::at(steam);
    for (const auto* span:{&s.entry,&s.collector,&s.mode,&s.owner,&s.profile,&s.participant,&s.resolve,&s.slot,&s.record}) {
        auto* last=image.base+span->rva+span->size-1;
        DWORD old=0;
        VirtualProtect(last,1,PAGE_EXECUTE_READWRITE,&old);
        *last^=1;
        CHECK(!to::prepare(nullptr,steam,image.base) && to::hooks(nullptr).empty());
        *last^=1;
        VirtualProtect(last,1,old,&old);
    }
    CHECK(to::prepare(nullptr,steam,image.base) && to::hooks(nullptr).size()==1);
    CHECK(to::hooks(nullptr)[0].target==image.base+s.entry.rva);
    nmb::HookRegistry registry, reserved;
    to::reserve(reserved,image.base,steam);
    CHECK(reserved.reservations().size()==2 && registry.require(to::hooks(nullptr)[0]));
    // The modules need more checks, but their failure leaves the buildings alone.
    CHECK(to::hooks(NMB_CAP_TAKEOVER_MODULES).empty());
    for (const auto* span:{&s.rebuild,&s.attach,&s.link,&s.accepts,&s.scope,&s.ruin,&s.target,&s.replacement}) {
        auto* last=image.base+span->rva+span->size-1;
        DWORD old=0;
        VirtualProtect(last,1,PAGE_EXECUTE_READWRITE,&old);
        *last^=1;
        CHECK(!to::prepare(NMB_CAP_TAKEOVER_MODULES,steam,image.base) && to::hooks(NMB_CAP_TAKEOVER_MODULES).empty());
        CHECK(to::hooks(NMB_CAP_TAKEOVER_BUILDINGS).size()==1);
        *last^=1;
        VirtualProtect(last,1,old,&old);
    }
    CHECK(to::prepare(NMB_CAP_TAKEOVER_MODULES,steam,image.base) && to::hooks(NMB_CAP_TAKEOVER_MODULES).size()==2);
    CHECK(to::hooks(NMB_CAP_TAKEOVER_MODULES)[1].target==image.base+s.rebuild.rva && reserved.reservations().size()==2);
    for (const auto& site:to::hooks(NMB_CAP_TAKEOVER_MODULES)) CHECK(registry.require(site));
    CHECK(registry.hooks().size()==2 && to::hooks(NMB_CAP_TAKEOVER_BUILDINGS).size()==1);
    // The entry keeps clear of the other host sites in the same functions.
    const auto rva=s.entry.rva, collector=s.collector.rva;
    CHECK(rva>collector+0x669 && s.entryCall>collector+16 && s.entryCall<collector+0xa8);
    CHECK(MH_Initialize()==MH_OK && MH_CreateHook(image.base+rva,reinterpret_cast<void*>(&to::hook),reinterpret_cast<void**>(&to::original))==MH_OK
        && to::original && MH_RemoveHook(image.base+rva)==MH_OK
        && MH_CreateHook(image.base+s.rebuild.rva,reinterpret_cast<void*>(&to::rebuildHook),reinterpret_cast<void**>(&to::rebuild))==MH_OK
        && to::rebuild && MH_RemoveHook(image.base+s.rebuild.rva)==MH_OK && MH_Uninitialize()==MH_OK);
    to::rebuild=nullptr;

    Byte* noGame=nullptr;
    void* managerTable[4]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(&lookup)};
    void* manager[1]{managerTable};
    Byte* managerCell=reinterpret_cast<Byte*>(manager);
    to::services={&noGame,&managerCell,profileOf,participantProperty,slotOf,resolve,owner,record,[]{ return threadNow; }};
    to::original=[](Byte* a) { CHECK(a==area); calls.push_back("blueprints"); };
    to::dispatch=decide;
    static std::string logged;
    to::report=[](std::string_view text) { logged=text; };

    Object farm, field, kontor, other, foreign, blueprint, ruined, prop, stuck, freeSlot, usedSlot, vanishing;
    add(farm,1); add(field,2); add(kontor,3); add(other,4); add(foreign,5); add(blueprint,6);
    add(ruined,7); add(prop,8); add(stuck,9); add(freeSlot,10); add(usedSlot,11); add(vanishing,12);
    put(other.raw,0x28,uint64_t(0x2203)<<32|4);
    put<uint16_t>(foreign.raw,0xc,3);
    put<uint32_t>(blueprint.raw,0x58,0x21);
    put<uint32_t>(ruined.raw,0x58,4);
    prop.hasBuilding=false;
    stuck.excluded=true;
    freeSlot.hasSlot=usedSlot.hasSlot=true;
    usedSlot.slot[0x10]=1;

    to::Reference first[6], second[7];
    for (size_t i=0;i<6;++i) first[i]={to::load<uint64_t>(world[i]->raw,0x28),nullptr};
    for (size_t i=0;i<6;++i) second[i]={to::load<uint64_t>(world[i+6]->raw,0x28),nullptr};
    second[6]={uint64_t(Island)<<32|99,nullptr};   // object no longer exists
    put(thread,0x15a8,static_cast<void*>(session));
    put(session,0xe8,static_cast<void*>(objects));
    put(objects,0x5e0,static_cast<void*>(lists));
    put(lists,0x90,static_cast<void*>(sentinel));
    put(sentinel,0,static_cast<void*>(nodes[0]));
    put(nodes[0],0,static_cast<void*>(nodes[1])); put(nodes[0],0x18,static_cast<void*>(first)); put(nodes[0],0x20,static_cast<void*>(first+6));
    put(nodes[1],0,static_cast<void*>(sentinel)); put(nodes[1],0x18,static_cast<void*>(second)); put(nodes[1],0x20,static_cast<void*>(second+7));
    put(area,0x4a,Island);
    put(area,0x58,uint64_t(Island)<<32|3);
    const auto conquer=[&](uint16_t from,uint16_t to) {
        calls.clear(); logged.clear(); votes=0; seen={};
        for (auto* o:{&farm,&field,&usedSlot,&vanishing}) { put(o->raw,0xc,from); o->gone=false; }
        put(area,0x48,to); put(area,0x4e,from);
        SetLastError(1234);
        to::hook(area);
        CHECK(GetLastError()==1234);
    };
    mode=NMB_TAKEOVER_DONT_TOUCH;
    put(profileProperty,0x78,mode);
    put<uint16_t>(profileProperty,0x7a,0xffff);

    vote=NMB_VOTE_DENY;
    conquer(Ai,Human);                                    // no delivery before activation
    CHECK(calls==std::vector<std::string>{"blueprints"} && !votes);
    nmb::deliveryEnabled=true;
    conquer(Ai,Human);
    const std::vector<std::string> expected{"blueprints","record 1 of 25","owner 1 0","record 2 of 25","owner 2 0",
        "record 11 of 25","owner 11 0","record 12 of 25","owner 12 0"};
    CHECK(calls==expected && votes==1);
    CHECK(seen.size==sizeof seen && seen.area==Island && seen.old_owner==Ai && seen.new_owner==Human && seen.behaviour==mode);
    CHECK(logged=="takeover: area 8706 from 25 to 0, 4 of 4 buildings kept\r\n");
    removes=&vanishing;
    conquer(Ai,7);
    CHECK(calls.size()==7 && calls.back()=="owner 11 7" && logged.find("3 of 4")!=std::string::npos);
    conquer(Ai,Human);
    conquer(Ai,8);  CHECK(calls.size()==1 && !votes);     // neutral
    conquer(Ai,26); CHECK(calls.size()==1 && !votes);     // another AI
    conquer(Ai,0xffff); CHECK(calls.size()==1 && !votes); // given up without a new owner
    conquer(Human,Human); CHECK(calls.size()==1 && !votes);
    vote=NMB_VOTE_NONE;
    conquer(Ai,Human);
    CHECK(calls.size()==1 && votes==1 && logged.empty());
    profileFound=false;
    conquer(Ai,Human);
    CHECK(votes==1 && seen.behaviour==NMB_TAKEOVER_DESTROY);
    profileFound=true;
    vote=NMB_VOTE_DENY;
    threadNow=nullptr;
    conquer(Ai,Human);
    CHECK(calls.size()==1 && votes==1);
    threadNow=thread;
    put(session,0xe8,static_cast<void*>(nullptr));
    conquer(Ai,Human);
    CHECK(calls.size()==1 && votes==1);

    // Modules of a rebuilt island. The rebuild below stands in for Vanilla's.
    put(session,0xe8,static_cast<void*>(objects));
    static Object barn, fieldA, fieldB, zoo, newBarn, newA, newB, newZoo, neighbour;
    world.clear();
    const auto spot=[](Object& o,uint32_t guid,float x,float z) { put(o.raw,0x8,guid); put(o.raw,0x40,x); put(o.raw,0x48,z); };
    const auto oid=[](const Object& o) { return to::load<uint64_t>(o.raw,0x28); };
    add(barn,21); add(fieldA,22); add(fieldB,23); add(zoo,24);
    add(newBarn,31); add(newA,32); add(newB,33); add(newZoo,34); add(neighbour,35);
    spot(barn,100,10,20); spot(fieldA,200,11,20); spot(fieldB,200,12,20); spot(zoo,300,50,50);
    spot(newBarn,100,10,20); spot(newA,200,11,20); spot(newB,200,12,20); spot(newZoo,300,50,50);
    spot(neighbour,100,11,20);                            // main building in a module's place
    for (auto* o:{&barn,&zoo,&newBarn,&newZoo,&neighbour}) o->isMain=o->canRuin=true;
    for (auto* o:{&fieldA,&fieldB,&newA,&newB}) o->isModule=true;
    put(fieldA.module,0x10,oid(barn)); put<int32_t>(fieldA.module,0x18,5);
    put(fieldB.module,0x10,oid(barn)); put<int32_t>(fieldB.module,0x18,2);
    const auto target=[](Object& o,uint32_t guid) { put(o.building2,0x14c,guid); };
    static to::Reference all[9];
    for (size_t i=0;i<9;++i) all[i]={oid(*world[i]),nullptr};
    put(sentinel,0,static_cast<void*>(nodes[0]));
    put(nodes[0],0,static_cast<void*>(sentinel)); put(nodes[0],0x18,static_cast<void*>(all)); put(nodes[0],0x20,static_cast<void*>(all+9));
    static Byte previous[0x30], *island=session;
    static bool compatible;
    static unsigned accepted;
    static const auto inScope=[]{ return to::load<uint16_t>(thread,0x1574)==Human && to::load<Byte*>(thread,0x15a8)==island; };
    to::services.attach=[](void* module,uint64_t parent) {
        CHECK(inScope());
        put(static_cast<Byte*>(module),0x10,parent);
        for (auto* o:world) if (o->module==module) calls.push_back("attach "+name(o->raw)+" to "+std::to_string(uint32_t(parent)));
    };
    to::services.link=[](void* module) { CHECK(calls.back().starts_with("attach") && to::load<uint64_t>(module,0x10)); calls.push_back("link"); };
    to::services.accepts=[](void*,uint32_t guid,uint8_t bonus) { CHECK(guid==200 && !bonus); ++accepted; return compatible ? 1 : 0; };
    to::services.replacement=replacementOf;
    static Object* collapses;                             // disappears with the first ruin
    to::services.ruin=[](void* attackable) {
        CHECK(inScope());
        for (auto* o:world) if (o->attackable==attackable) {
            CHECK(to::load<uint16_t>(o->raw,0xc)==Human);
            calls.push_back("ruin "+name(o->raw));
        }
        if (collapses) { collapses->gone=true; collapses=nullptr; }
    };
    to::services.scope=[](void* saved,uint16_t id)->void* {
        CHECK(id==Island);
        put(static_cast<Byte*>(saved),8,to::load<Byte*>(thread,0x15a8));
        put(static_cast<Byte*>(saved),0x10,to::load<Byte*>(thread,0x1580));
        put(thread,0x15a8,island); put(thread,0x1580,static_cast<Byte*>(nullptr));
        return saved;
    };
    static Byte listArgument;
    static bool complete;
    // Vanilla only replaces what still belongs to the old owner.
    to::rebuild=[](Byte* a,void* list,uint8_t,uint16_t) {
        CHECK(a==area && list==&listArgument);
        calls.push_back("rebuild");
        Object* const pairs[][2]{{&barn,&newBarn},{&fieldA,&newA},{&fieldB,&newB},{&zoo,&newZoo}};
        for (const auto& [before,after]:pairs) if (to::load<uint16_t>(before->raw,0xc)==to::load<uint16_t>(area,0x4e)) { before->gone=true; after->gone=false; }
        if (!complete) newA.gone=true;
    };
    const auto conquerAll=[&](uint16_t from,uint16_t to,uint8_t secondParty=0,uint16_t rebuildOwner=0xffff,uint16_t rebuildArea=Island) {
        calls.clear(); logged.clear(); moduleVotes=0; accepted=0; seenModules={};
        for (auto* o:{&barn,&fieldA,&fieldB,&zoo}) { put(o->raw,0xc,from); o->gone=false; }
        for (auto* o:{&newBarn,&newA,&newB,&newZoo,&neighbour}) { put(o->raw,0xc,to); o->gone=true; }
        put<uint64_t>(newA.module,0x10,0); put<uint64_t>(newB.module,0x10,0);
        put(area,0x48,to); put(area,0x4e,from); put(area,0x4a,Island);
        put(thread,0x15a8,static_cast<Byte*>(session));
        to::hook(area);
        put(thread,0x15a8,static_cast<Byte*>(nullptr));   // the conquest may run in another session
        put(thread,0x1580,static_cast<Byte*>(previous));
        put(previous,0x18,static_cast<Byte*>(area)); put<int32_t>(previous,0x20,1);
        put<uint16_t>(thread,0x1574,77);
        put(area,0x4a,rebuildArea);
        SetLastError(4321);
        to::rebuildHook(area,&listArgument,secondParty,rebuildOwner==0xffff ? to : rebuildOwner);
        CHECK(GetLastError()==4321 && to::load<uint16_t>(thread,0x1574)==77 && !to::load<Byte*>(thread,0x15a8));
        CHECK(to::load<Byte*>(thread,0x1580)==previous);
    };
    using Calls=std::vector<std::string>;
    const auto behave=[](uint16_t value) { put<uint16_t>(profileProperty,0x78,value); };
    const Calls vanilla{"blueprints","rebuild"};
    vote=NMB_VOTE_NONE; moduleVote=NMB_VOTE_DENY; complete=true;
    behave(NMB_TAKEOVER_RUIN);
    conquerAll(Ai,Human);                                 // the same objects become ruins, the fields stay as they are
    const Calls kept{"blueprints","record 21 of 25","owner 21 0","record 22 of 25","owner 22 0","record 23 of 25","owner 23 0",
        "record 24 of 25","owner 24 0","rebuild","ruin 21","ruin 24"};
    CHECK(calls==kept && !barn.gone && to::load<uint64_t>(fieldA.module,0x10)==oid(barn));
    CHECK(moduleVotes==1 && seenModules.size==sizeof seenModules && seenModules.area==Island && seenModules.old_owner==Ai
        && seenModules.new_owner==Human && seenModules.behaviour==NMB_TAKEOVER_RUIN && seenModules.ruins==4 && !seenModules.modules);
    CHECK(to::load<Byte*>(thread,0x1568)==area
        && logged=="takeover: area 8706 from 25 to 0, 4 buildings kept, 2 of them ruined, 0 of 0 modules attached again\r\n");
    calls.clear(); to::rebuildHook(area,&listArgument,0,Human);          // used once
    CHECK(calls==Calls{"rebuild"} && moduleVotes==1);
    collapses=&zoo;
    conquerAll(Ai,Human); CHECK(calls.back()=="ruin 21" && logged.find("1 of them")!=std::string::npos);

    target(fieldA,200);                                                 // one replaced field takes the whole farm along
    conquerAll(Ai,Human);
    // Order of the old list, not of the search.
    CHECK((calls==Calls{"blueprints","record 24 of 25","owner 24 0","rebuild","ruin 24","attach 33 to 31","link","attach 32 to 31","link"}));
    CHECK(seenModules.ruins==1 && seenModules.modules==2 && !accepted && logged.find("2 of 2 modules")!=std::string::npos);
    target(fieldA,0); target(barn,100);
    behave(NMB_TAKEOVER_DESTROY);                                       // works for every behaviour
    const Calls attached{"blueprints","rebuild","attach 33 to 31","link","attach 32 to 31","link"};
    conquerAll(Ai,Human); CHECK(calls==attached && !seenModules.ruins && seenModules.modules==2);
    complete=false;
    conquerAll(Ai,Human); CHECK(calls.size()==4 && logged.find("1 of 2")!=std::string::npos);
    complete=true;
    put<uint32_t>(newBarn.raw,8,101);                                   // replaced by another asset
    compatible=true;  conquerAll(Ai,Human); CHECK(accepted==2 && calls==attached);
    compatible=false; conquerAll(Ai,Human); CHECK(accepted==2 && calls==vanilla);
    put<uint32_t>(newBarn.raw,8,100);
    spot(newZoo,300,10,20);                                             // two main buildings in one place
    conquerAll(Ai,Human); CHECK(calls==vanilla);
    spot(newZoo,300,50,50);
    target(barn,0);
    conquerAll(Ai,Human); CHECK(calls==vanilla && !moduleVotes);         // nothing to do
    behave(NMB_TAKEOVER_RUIN);
    moduleVote=NMB_VOTE_NONE;
    conquerAll(Ai,Human); CHECK(calls==vanilla && moduleVotes==1 && logged.empty());
    moduleVote=NMB_VOTE_DENY;
    conquerAll(Ai,26);    CHECK(calls==vanilla && !moduleVotes);         // AI conqueror
    vote=NMB_VOTE_DENY;                                                 // kept buildings stay intact
    conquerAll(Ai,Human); CHECK(!moduleVotes && calls.back()=="rebuild");
    vote=NMB_VOTE_NONE;
    // Only the rebuild of the same conquest uses the notes.
    conquerAll(Ai,Human,1); CHECK(calls.back()=="rebuild");
    conquerAll(Ai,Human,0,8); CHECK(calls.back()=="rebuild");
    conquerAll(Ai,Human,0,0xffff,0x2203); CHECK(calls.back()=="rebuild");
    nmb::deliveryEnabled=false;
    conquerAll(Ai,Human); CHECK(calls==vanilla && !moduleVotes);
    nmb::deliveryEnabled=true;
    to::rebuild=nullptr;                                                // provider for buildings only
    calls.clear(); to::pending={}; moduleVotes=0; put(thread,0x15a8,static_cast<Byte*>(session)); put(area,0x4a,Island);
    for (auto* o:{&barn,&fieldA,&fieldB,&zoo}) { put(o->raw,0xc,Ai); o->gone=false; }
    put(area,0x48,Human); put(area,0x4e,Ai);
    to::hook(area); CHECK(calls==Calls{"blueprints"} && !moduleVotes);

    std::printf("Takeover (%s): %u passed, %u failed\n",steam?"steam":"ubisoft",checks-failures,failures);
    return failures?1:0;
}
