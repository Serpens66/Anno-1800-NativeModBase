#pragma once
#include "offline_image.h"
#include <cstdint>
#include <cstdio>
#include <array>

// Isolated C4/C5 PE tests only. Inputs are fixture-owned and never passed to a live game.
namespace combat_matrix {
using Byte=unsigned char;
using Id=uint16_t;
using Mask=uint32_t;
#define C45_EXPECT(x) do { if (!(x)) { std::fprintf(stderr,"combat_matrix:%d: %s\n",__LINE__,#x); return false; } } while (false)

// Same fixture convention as tests/slot_ore_native.cpp InstallTestThunk.
// Retain each prior value so this test can also share an already edited OfflineImage.
struct Doubles {
    nmb_test::OfflineImage& image;
    struct Cell { Byte* p; size_t length; Byte saved[24]; };
    Cell cells[20]{};
    size_t count{};
    static bool copy(Byte* p,const void* source,size_t length) {
        DWORD old{},unused{};
        if (!VirtualProtect(p,length,PAGE_READWRITE,&old)) return false;
        std::memcpy(p,source,length);
        return VirtualProtect(p,length,old,&unused) && FlushInstructionCache(GetCurrentProcess(),p,length);
    }
    bool replace(size_t rva,const void* bytes,size_t length) {
        if (count>=std::size(cells) || length>sizeof cells[0].saved || !image.Contains(rva,length)) return false;
        auto& c=cells[count++];
        c.p=image.base+rva;
        c.length=length;
        std::memcpy(c.saved,c.p,length);
        return copy(c.p,bytes,length);
    }
    template<class Fn> bool mock(size_t rva,Fn fn) {
        auto to=reinterpret_cast<uint64_t>(fn);
        Byte jump[]{0x48,0xb8,0,0,0,0,0,0,0,0,0xff,0xe0};
        std::memcpy(jump+2,&to,sizeof to);
        return replace(rva,jump,sizeof jump);
    }
    bool restore() {
        bool ok=true;
        while (count) {
            auto& c=cells[--count];
            if (!copy(c.p,c.saved,c.length) || std::memcmp(c.p,c.saved,c.length)) ok=false;
        }
        return ok;
    }
    ~Doubles(){ if (!restore()) std::abort(); }
};

struct Small {
    void* reserved{};
    Id ids[4]{};
    void* entries[3]{};
    size_t count{};
    Byte mode{};
};
static_assert(offsetof(Small,mode)==0x30);
struct Object;
struct Property {
    void* reserved{};
    Object* owner{};
    Id type{};
    Byte rest[0xb0-18]{};
};
struct Object {
    void** methods{};
    Byte pad[0x10]{};
    Small* asset{};
    Byte extra[0x60]{};
};
static_assert(offsetof(Object,asset)==0x18 && offsetof(Property,type)==0x10);
template<class T> inline void put(void* dst,size_t off,const T& x) {
    std::memcpy(static_cast<Byte*>(dst)+off,&x,sizeof x);
}
template<class T> inline T get(const void* src,size_t off) {
    T x{};
    std::memcpy(&x,static_cast<const Byte*>(src)+off,sizeof x);
    return x;
}
struct Weak { uint64_t id; Object* owner; uint64_t pad; };
struct Profile { Byte pad[0x10]; Weak *first,*last; };
struct Row { Byte tag,pad; Id participant; Mask pad2; Byte grid[32]; };
static_assert(sizeof(Row)==0x28 && sizeof(Weak)==0x18);
struct State {
    alignas(16) Byte military[0x9a8]{};
    Small balance{},configuredSource{},configuredTarget{};
    void* access[4]{};
    void* lookup[4]{};
    void** registry{};
    Object source{},target{},participant{};
    Property attacker{},attackable{},victim{},evaluator{};
    Property sourceType{},targetType{};
    Byte special[0x240]{};
    Id owner{168},selected{1};
    bool missingAsset{},mine{},bomb{},canEngage{true};
    unsigned adds{},frees{},wrong{},deltas{},reads{};
    void* grid{};
    int delta{},radius{};
    float range{12.0f};
    Byte manager[0x228]{},path[0x80]{},rows[0x38]{};
    Row channels[2]{};
    Weak weak{};
    Profile profile{};
};
inline State* state{};
inline Small* asset(void*,unsigned guid) {
    return guid==140999 && !state->missingAsset ? &state->balance : nullptr;
}
inline void* property(Object* o,unsigned id,bool) {
    auto& s=*state;
    if (o==&s.participant && id==0x2db) return &s.profile;
    if (o==&s.target) return id==0x13b?&s.victim:nullptr;
    if (o!=&s.source) return nullptr;
    if (id==0x13c) return &s.attacker;
    if (id==0x13b) return &s.attackable;
    if ((s.mine && id==0x164) || (s.bomb && id==0x13d)) return &s.source;
    return nullptr;
}
inline Id participant(Object* o,bool) { return o==&state->source?1:state->owner; }
inline Byte* special(Object*) { return state->special; }
inline bool noFlag(void*) { return false; }
inline State* context() { return state; }
inline State* relation(Id) { return state; }
inline bool permit(State*,Id) { return state->canEngage; }
inline Byte* pathManager() { ++state->reads; return state->manager; }
inline float attackRange(void*) { return state->range; }
inline void gridDelta(void* grid,int,int,int delta,int radius) {
    ++state->deltas;
    state->grid=grid;
    state->radius=radius;
    state->delta=delta;
}
inline void* selection(void*,Id** v,bool) {
    v[0]=&state->selected;
    v[1]=v[2]=v[0]+1;
    return v;
}
inline Object* lookupParticipant(State* s,int n) { return n==s->selected?&s->participant:nullptr; }
inline bool valid(Weak* w) { return w==&state->weak; }
inline bool eligible(Property*,Object* o,void*) { return o==&state->source && state->canEngage; }
inline void* insert(State* s,void* out,Weak* w) {
    if (s!=state || w!=&state->weak) ++state->wrong;
    ++state->adds;
    return out;
}
inline void release(void* v,size_t bytes) {
    if (v!=&state->selected || bytes!=2) ++state->wrong;
    ++state->frees;
}

inline bool run(nmb_test::OfflineImage& image,bool steam,bool extended) {
    State fixture{};
    State& s=fixture;
    state=&s;
    struct Reset { ~Reset(){state=nullptr;} } reset;
    Doubles m{image};
    auto* b=image.base;
    C45_EXPECT(image.Contains(0x62da330,sizeof(void*)));
    // No calls to the original logging helpers or to an unavailable TLS manager.
    C45_EXPECT(b[steam?0x62bc2b0:0x62b6fc8]==0);
    s.access[3]=reinterpret_cast<void*>(&property);
    s.lookup[3]=reinterpret_cast<void*>(&asset);
    s.registry=s.lookup;
    auto registry=&s.registry;
    C45_EXPECT(m.replace(steam?0x62da330:0x62d5060,&registry,sizeof registry));
    s.source.methods=s.target.methods=s.participant.methods=s.access;
    s.source.asset=&s.configuredSource;
    s.target.asset=&s.configuredTarget;
    s.attacker.owner=s.attackable.owner=s.evaluator.owner=&s.source;
    s.victim.owner=&s.target;
    s.balance={nullptr,{0x1a8,0,0,0},{s.military,nullptr,nullptr},1,0};
    s.configuredSource={nullptr,{0x13c,0,0,0},{&s.sourceType,nullptr,nullptr},1,0};
    s.configuredTarget={nullptr,{0x13b,0,0,0},{&s.targetType,nullptr,nullptr},1,0};
    s.weak.owner=&s.source;
    s.profile.first=&s.weak;
    s.profile.last=&s.weak+1;
    s.channels[0].tag=2;
    s.channels[1].tag=3;
    s.channels[0].participant=s.channels[1].participant=s.owner;
    put(s.manager,0x220,+s.path);
    put(s.path,0x78,+s.rows);
    put(s.rows,0x18,+s.channels);
    put(s.rows,0x20,s.channels+2);
    put(s.rows,0x28,s.channels+2);
    put(&s.source,0x40,8.0f);
    put(&s.source,0x48,16.0f);
    auto choose=[steam](unsigned u,unsigned t){return steam?t:u;};
    C45_EXPECT(m.mock(choose(0xc19bb0,0xc1d550),participant));
    C45_EXPECT(m.mock(choose(0xc1be40,0xc1f7e0),special));
    C45_EXPECT(m.mock(choose(0xcec460,0xcefe00),noFlag));
    C45_EXPECT(m.mock(choose(0xe2e580,0xe31f20),relation));
    C45_EXPECT(m.mock(choose(0xe2d650,0xe30ff0),permit));
    C45_EXPECT(m.mock(choose(0x8c7ee0,0x8cb830),pathManager));
    C45_EXPECT(m.mock(choose(0xcf7230,0xcfabd0),attackRange));
    C45_EXPECT(m.mock(choose(0x1bee590,0x1bf1f50),gridDelta));
    C45_EXPECT(m.mock(choose(0x2af7d0,0x2b2ac0),context));
    C45_EXPECT(m.mock(choose(0x10783f0,0x107bd90),selection));
    C45_EXPECT(m.mock(choose(0x261bd0,0x264ec0),lookupParticipant));
    C45_EXPECT(m.mock(choose(0xade000,0xae19a0),valid));
    C45_EXPECT(m.mock(choose(0x107bbe0,0x107f580),eligible));
    C45_EXPECT(m.mock(choose(0x73a5b0,0x73de70),insert));
    C45_EXPECT(m.mock(choose(0x43d2080,0x43d5960),release));
    const auto attacks=reinterpret_cast<bool(*)(Object*,Object*,unsigned)>(b+choose(0x13b14c0,0x13b4e60));
    const auto filter=reinterpret_cast<void(*)(Property*,State*,void*,Id)>(b+choose(0x1078540,0x107bee0));
    const auto influence=reinterpret_cast<void(*)(Property*,bool,Id,bool)>(b+choose(0xcfb3d0,0xcfed70));
    const auto respect=reinterpret_cast<Mask*(*)(Mask*,Object*)>(b+choose(0x13b1e90,0x13b5830));
    const Id A=extended?128:6,T=extended?32:5;
    const size_t base=extended?0x168:0x10;
    const size_t inf=base+12*A,res=inf+2*A;
    auto can=[&](unsigned mode){ return attacks(&s.source,&s.target,mode); };
    auto masks=[&](Id a,Mask direct,Mask automatic,Mask splash){
        put(s.military,base+12*a,direct);
        put(s.military,base+12*a+4,automatic);
        put(s.military,base+12*a+8,splash);
    };
    // These are original bodies in a copied image, with actual typed getters
    // and source substitution. Each bit and each row is selected in isolation.
    for (Id a=0;a<A;++a) {
        s.sourceType.type=a;
        for (Id t=0;t<T;++t) {
            s.targetType.type=t;
            const Mask bit=Mask(1)<<t;
            for (unsigned flags=0;flags<8;++flags) {
                masks(a,flags&1?bit:0,flags&2?bit:0,flags&4?bit:0);
                constexpr unsigned select[]{1,2,4,1,1,7};
                for (unsigned mode=0;mode<6;++mode) C45_EXPECT(can(mode)==bool(flags&select[mode]));
                s.targetType.type=Id((t+1)%T);
                C45_EXPECT(!can(5));
                s.targetType.type=t;
                s.sourceType.type=Id((a+1)%A);
                C45_EXPECT(!can(5));
                s.sourceType.type=a;
            }
        }
        masks(a,0,0,0);
    }
    s.sourceType.type=A-1;
    s.targetType.type=2;
    masks(A-1,4,0,4);
    C45_EXPECT(!can(1) && can(2) && !can(6));
    s.special[0x230]=1;
    C45_EXPECT(can(1));
    s.special[0x230]=0;
    s.bomb=true;
    C45_EXPECT(!can(2));
    masks(2,0,0,4);
    C45_EXPECT(can(2));
    masks(2,0,0,0);
    s.mine=true;
    masks(5,0,0,4);
    C45_EXPECT(can(2));
    s.mine=s.bomb=false;
    for (Id a=0;a<A;++a) masks(a,~Mask{},~Mask{},~Mask{});
    C45_EXPECT(can(0));
    s.canEngage=false;
    C45_EXPECT(!can(0));
    s.canEngage=true;
    s.missingAsset=true;
    C45_EXPECT(!can(0));
    s.missingAsset=false;
    // The configuration remains authoritative even if runtime components exist.
    s.configuredSource.entries[0]=nullptr;
    C45_EXPECT(!can(0));
    s.configuredSource.entries[0]=&s.sourceType;
    s.configuredTarget.entries[0]=nullptr;
    C45_EXPECT(!can(0));
    s.configuredTarget.entries[0]=&s.targetType;
    put(&s.source,0x2e,Id(0x4000));
    C45_EXPECT(!can(0));
    put(&s.source,0x2e,Id(0));
    put(&s.victim,0x3c,Byte(4));
    C45_EXPECT(!can(0));
    put(&s.victim,0x3c,Byte(0));
    for (Id bad : {Id(0xffff),Id(0x8000),Id(0x7fff)}) {
        s.sourceType.type=bad;
        C45_EXPECT(!can(5));
        s.sourceType.type=0;
        s.targetType.type=bad;
        C45_EXPECT(!can(5));
        s.targetType.type=0;
    }
    put(s.military,base+12*A,~Mask{});
    s.sourceType.type=A;
    C45_EXPECT(!can(5));
    s.sourceType.type=0;
    s.targetType.type=T;
    C45_EXPECT(!can(5));
    s.targetType.type=0;
    // R9W=FFFF is ALL. R9W=4 keeps the exact stock role.
    unsigned count{};
    for (Id a=0;a<A;++a) {
        s.sourceType.type=a;
        for (unsigned t=0;t<=A;++t) {
            s.adds=0;
            filter(&s.evaluator,&s,&s,t==A?Id(0xffff):Id(t));
            C45_EXPECT(s.adds==unsigned(t==A || a==t) && s.frees==++count && !s.wrong);
        }
    }
    s.canEngage=false;
    s.adds=0;
    filter(&s.evaluator,&s,&s,0xffff);
    C45_EXPECT(!s.adds && s.frees==count+1 && !s.wrong);
    s.canEngage=true;
    // Every target maps to both native tags or the full zero failure key.
    std::memset(s.military,0xff,sizeof s.military);
    auto key=[&](Id type,Id owner) {
        s.targetType.type=type;
        s.owner=owner;
        Mask value=0xffffffff;
        if (respect(&value,&s.target)!=&value) return Mask(-1);
        return value;
    };
    for (Id t=0;t<T;++t) {
        for (Id layer : {Id(0),Id(1),Id(2),Id(0xffff)}) {
            put(s.military,res+2*t,layer);
            for (Id owner : {Id(0),Id(168),Id(169),Id(0xffff)}) {
                const auto k=key(t,owner);
                if (owner<=168 && layer<=1) C45_EXPECT((k&0xffff00ff)==(Mask(owner)<<16 | Mask(layer+2)));
                else C45_EXPECT(k==0);
            }
            C45_EXPECT(key(Id((t+1)%T),168)==0);
        }
    }
    put(s.military,res+2*T,Id(1));
    for (Id invalid : {T,Id(0xffff),Id(0x8000)}) C45_EXPECT(key(invalid,168)==0);
    // Force bypasses the context test. Direct participant 168 avoids any TLS
    // enumeration. The real grid lookup, radius and three-QWORD mask execute.
    s.owner=168;
    auto change=[&](bool active){ influence(&s.attacker,active,s.owner,true); };
    auto registered=[&](){return get<uint64_t>(&s.attacker,0x58)==(uint64_t(1)<<40);};
    for (Id a=0;a<A;++a) {
        s.sourceType.type=a;
        for (Id layer : {Id(0),Id(1),Id(2),Id(0xffff)}) {
            s.deltas=s.reads=0;
            put(s.military,inf+2*a,layer);
            change(true);
            if (layer>1) {
                C45_EXPECT(!s.reads && !s.deltas && !registered());
                continue;
            }
            C45_EXPECT(s.deltas==1 && s.reads==1 && s.grid==s.channels[layer].grid);
            C45_EXPECT(s.delta==10 && s.radius==2 && registered());
            change(true);
            C45_EXPECT(s.deltas==1);
            change(false);
            C45_EXPECT(s.deltas==2 && s.delta==-10 && !registered());
            C45_EXPECT(get<uint32_t>(&s.attacker,0x60)==0xe3d0e3d0);
            change(false);
            C45_EXPECT(s.deltas==2);
        }
    }
    put(s.military,inf+2*A,Id(1));
    s.deltas=s.reads=0;
    for (Id invalid : {A,Id(0xffff),Id(0x8000)}) {
        s.sourceType.type=invalid;
        change(true);
        C45_EXPECT(!s.deltas && !s.reads);
    }
    // A missing participant row does not establish a registration. Restoring
    // it allows a different layer, but each source owns only one mask bit.
    s.sourceType.type=A-1;
    put(s.military,inf+2*(A-1),Id(1));
    s.channels[1].participant=167;
    change(true);
    C45_EXPECT(!registered() && s.reads==1 && !s.deltas);
    s.channels[1].participant=168;
    s.range=256.0f;
    change(true);
    C45_EXPECT(registered() && s.deltas==1 && s.radius==30 && s.grid==s.channels[1].grid);
    change(false);
    C45_EXPECT(!registered() && s.deltas==2 && s.radius==30 && s.delta==-10);
    C45_EXPECT(m.restore());
    std::printf("PASS: %s %s A%u/T%u, six modes, ALL/Flak, projected keys, danger registration\n",
        steam?"Steam":"Ubisoft",extended?"extended":"stock",unsigned(A),unsigned(T));
    return true;
}
#undef C45_EXPECT
} // namespace combat_matrix
