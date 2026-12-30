#pragma once
#include "fixed_region_menus.h"
#include <cstdio>
#include <cstring>

// Exercise the loaded DLL through the public SDK. The fake host supplies
// only its owner's bytes, never a path, menu pointer or global save buffer.
namespace world_test {
using namespace nee::saved;
inline Bytes input,output;
inline TrackerBits reply{};
inline DifficultyChoices loaded{};
inline unsigned copies{},freezes{},answers{};
inline uint64_t generation{};
inline int copy(void* p,uint32_t n) {
    if (++copies!=1 || !p || n!=input.size()) return 0;
    std::memcpy(p,input.data(),n);
    return 1;
}
inline int freeze(const void* p,uint32_t n,const NmbEnumRoute* routes,uint32_t count) {
    if (++freezes!=1 || !p || !n || routes || count || n>NMB_ENUM_RECORD_LIMIT) return 0;
    auto first=static_cast<const uint8_t*>(p);
    output.assign(first,first+n);
    return 1;
}
inline void begin(const Bytes& data) {
    ++generation;
    input=data;
    output.clear();
    copies=freezes=answers=0;
}
inline NmbEnumArchive header(uint32_t size) {
    return {size,1,NMB_ENUM_FIXED_MENU,0,generation,generation,1,uint32_t(input.size()),
            nullptr,copy,nullptr,freeze};
}
template<class T>
bool send(NmbPolicy policy,T& request,const char* cap=NMB_CAP_FIXED_REGION_MENUS) {
    NmbEvent event{sizeof event,sizeof request,cap,generation,&request};
    return policy && policy(&event,nullptr)==NMB_VOTE_NONE && copies==1;
}
inline bool load(NmbPolicy policy,const Bytes& data) {
    begin(data);
    NmbDifficultyRecord request{};
    request.size=sizeof request;
    request.version=1;
    request.mode=NMB_DIFFICULTY_LOAD;
    request.generation=request.source_sequence=generation;
    request.bytes=uint32_t(data.size());
    request.copy_record=copy;
    request.submit_choices=[](const int16_t* values,uint32_t n)->int {
        if (++answers!=1 || !values || n!=66) return 0;
        loaded={};
        for (unsigned i=0;i<n;++i) {
            if (values[i]<-1) return 0;
            if (values[i]>=0) loaded[i]=uint16_t(values[i]);
        }
        return 1;
    };
    return send(policy,request,NMB_CAP_FIXED_DIFFICULTY) && answers==1;
}
inline bool track(NmbPolicy policy,const Bytes& data,unsigned peer,bool change) {
    begin(data);
    NmbTrackerState request{};
    request.header=header(sizeof request);
    request.peer=peer;
    if (change) {
        request.mode=NMB_TRACKER_SET;
        request.slot=115;
        request.minimized=1;
    }
    request.submit_bits=[](const uint8_t* bits,uint32_t n)->int {
        if (++answers!=1 || !bits || n!=reply.size()) return 0;
        std::memcpy(reply.data(),bits,n);
        return 1;
    };
    return send(policy,request) && answers==1 && freezes==1;
}
inline bool pin(NmbPolicy policy,const Bytes& data) {
    begin(data);
    NmbEnumPin request{};
    request.header=header(sizeof request);
    std::memcpy(request.name,"Mod27",6);
    request.peer=15;
    request.left=1;
    request.building=98765;
    return send(policy,request) && freezes==1;
}
#define WORLD_CHECK(x) do { if (!(x)) { std::fprintf(stderr,"world:%d: %s\n",__LINE__,#x); return false; } } while(false)
inline bool run(NmbPolicy menu,NmbPolicy difficulty) {
    DifficultyChoices choices{};
    for (unsigned i=0;i<66;++i) choices[i]=uint16_t(i==65?32767:i);
    begin({});
    NmbDifficultyRecord start{};
    start.size=sizeof start;
    start.version=1;
    start.mode=NMB_DIFFICULTY_NEW;
    start.generation=start.source_sequence=generation;
    for (unsigned i=0;i<66;++i) start.choices[i]=int16_t(*choices[i]);
    start.submit_record=[](const void* p,uint32_t n)->int {return freeze(p,n,nullptr,0);};
    NmbEvent event{sizeof event,sizeof start,NMB_CAP_FIXED_DIFFICULTY,generation,&start};
    WORLD_CHECK(difficulty && difficulty(&event,nullptr)==NMB_VOTE_NONE && !copies && freezes==1);
    const auto fresh=output;
    WORLD_CHECK(load(difficulty,fresh) && loaded==choices);
    WORLD_CHECK(track(menu,fresh,15,true));
    const auto withTracker=output;
    WORLD_CHECK(load(difficulty,withTracker) && loaded==choices);
    WORLD_CHECK(track(menu,withTracker,15,false) && reply.back()==8 && output==withTracker);
    std::vector<SavedMenu> rows;
    TrackerRows flags{};
    for (unsigned peer=0;peer<16;++peer) {
        flags[peer][0]=uint8_t(peer);
        for (unsigned id=12;id<=35;++id) {
            RegionMenu value{};
            value.lockPosition=(uint64_t(peer)<<32)|id;
            value.buttons[8]={71000+id,1};
            value.left.push_back({81000+peer,1});
            value.right.push_back({91000+id,0});
            rows.push_back({peer,id,value});
        }
    }
    Bytes a,b;
    WORLD_CHECK(EncodeFixedRecord(choices,rows,flags,a)==Status::Ok);
    WORLD_CHECK(EncodeFixedMenus(std::span<const SavedMenu>(rows).first(1),b)==Status::Ok);
    const auto legacy=b;
    // A -> B -> A. The second world lacks both choices and tracker data.
    for (unsigned pass=0;pass<3;++pass) {
        WORLD_CHECK(load(difficulty,a) && loaded==choices);
        for (unsigned peer=0;peer<16;++peer)
            WORLD_CHECK(track(menu,a,peer,false) && reply==flags[peer] && output==a);
        WORLD_CHECK(load(difficulty,b) && loaded==DifficultyChoices{});
        WORLD_CHECK(track(menu,b,15,false) && reply==TrackerBits{} && output==legacy);
        WORLD_CHECK(!pin(menu,b) && !freezes && b==legacy);
        WORLD_CHECK(track(menu,a,15,true));
        flags[15][14]=8;
        WORLD_CHECK(reply==flags[15]);
        a=output;
        WORLD_CHECK(pin(menu,a));
        rows.back().value.left.front()={98765,0};
        a=output;
        Bytes expected;
        WORLD_CHECK(EncodeFixedRecord(choices,rows,flags,expected)==Status::Ok && a==expected);
    }
    // Repair outer checksums to ensure validation reaches the damaged
    // inner record, even when the caller only wants a tracker bit.
    for (unsigned fault=0;fault<5;++fault) {
        auto bad=a;
        if (fault==0) bad.pop_back();
        if (fault==1) bad[8]^=1;
        if (fault==2) bad[4]=2;
        if (fault==3) bad[trackerPrefix+12]=0;
        if (fault==4) bad[bad.size()-13]^=1;
        auto seal=[&](size_t first,size_t last) {
            auto sum=menu_wire::Checksum(std::span<const uint8_t>(bad).subspan(first,last-first-4));
            for (unsigned i=0;i<4;++i) bad[last-4+i]=uint8_t(sum>>(8*i));
        };
        if (fault>=3) seal(trackerPrefix,bad.size()-4);
        if (fault>=2) seal(0,bad.size());
        WORLD_CHECK(!load(difficulty,bad) && !answers && copies==1);
        WORLD_CHECK(!track(menu,bad,0,true) && !answers && !freezes && copies==1);
        WORLD_CHECK(!pin(menu,bad) && !freezes && copies==1);
    }
    WORLD_CHECK(load(difficulty,a) && loaded==choices && b==legacy);
    return true;
}
#undef WORLD_CHECK
} // namespace world_test
