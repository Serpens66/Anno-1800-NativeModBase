#pragma once
#include "enum_cache.h"
#include "region_reward_property_hooks.h"
#include "hook_registry.h"
#include <algorithm>
#include <atomic>

namespace nmb::enum_sources::scheduler {
using P=region::RewardPass;
using Ticket=P::Ticket;
using Insert=Byte(*)(Byte*,Byte*,Byte**);
using Execute=void(*)(Byte*,Byte*);
inline Insert insert{};
inline Execute execute{};
inline uintptr_t (*starter)(Byte*){};
inline uintptr_t (*builder)(Byte*,uintptr_t){};
inline void (*finalize)(Byte*){};
inline Byte (*first)(Byte*,Byte*,uintptr_t){};
inline Byte (*second)(Byte*,Byte*,uintptr_t,Byte){};
inline Byte (*third)(Byte*,Byte*,uintptr_t,Byte*,Byte*,Byte){};

// Staged only for private tests. Bind before enabling delivery, unbind
// after draining the hooks. Never resolve a producer by job address alone.
inline std::atomic<SelectedCache*> binding{};
inline const HookRegistry* checked{};
inline Byte* base{};
inline bool steam{};
inline thread_local Ticket startup;
inline thread_local unsigned expectedBuild{};
inline thread_local Ticket root;
struct RootScope {
    Ticket previous;
    explicit RootScope(Ticket producer):previous(std::exchange(root,std::move(producer))) {}
    ~RootScope(){ root=std::move(previous); }
    RootScope(const RootScope&)=delete;
};
inline unsigned shift() noexcept { return steam?0x39b0u:0; }
inline bool site(const void* pc,unsigned rva) noexcept {return pc==base+rva+shift();}
template<class T>
inline T field(const void* p,size_t offset) noexcept {
    T value{};
    if (!p || !read(static_cast<const Byte*>(p)+offset,&value,sizeof value)) return {};
    return value;
}
inline P::Sample sample(Byte* cache) noexcept {
    auto owner=field<Byte*>(base,steam?0x62da320:0x62d5050);
    auto worker=field<Byte*>(cache,0x15f8);
    Byte* registry{};
    if (!read(base+unique_types::layout(steam).registry,&registry,sizeof registry)) return {};
    P::Sample result{cache,owner,worker,registry};
    if (!worker || !read(worker+0x40,&result.local,8) ||
        !read(worker+0x48,&result.issued,4) || !read(worker+0x4c,&result.done,4)) return {};
    return result;
}
inline P::Job describe(Byte* job) noexcept {
    P::Job result{job};
    if (!job || !read(job+0x38,&result.buffer,8) || !read(job+0x48,&result.worker,8) ||
        !read(job+0x50,&result.kind,4) || !read(job+0x58,&result.argument,8)) return {};
    return result;
}
// The wrapper tail-jumps to the starter. Its caller and the later
// wait must still be intact even in a host with no regional hooks.
inline bool coldRoute(Byte* imageBase,bool isSteam) noexcept {
    const auto delta=isSteam?0x39b0u:0;
    const auto jump=isSteam?0xdf689u:0xdf3e9u;
    return direct(imageBase,isSteam?0xe1397u:0xe041fu,isSteam?0xdf2d0u:0xdf030u) &&
           field<Byte>(imageBase,jump)==0xe9 &&
           jump+5+field<int32_t>(imageBase,jump+1)==0x2037db0u+delta &&
           direct(imageBase,isSteam?0xe14c8u:0xe0550u,0x2037e40u+delta);
}
inline uintptr_t startAt(const void* pc,Byte* cache) {
    auto error=GetLastError();
    const auto cold=steam?0xe139cu:0xe0424u;
    const auto caller=pc==base+cold?cold:(steam?0xa67f04u:0xa645b4u);
    auto active=binding.load(std::memory_order_acquire);
    if (!active) return starter(cache);
    auto selected=caller==cold?publishedCatalog():nullptr;
    if (pc!=base+caller || (caller==cold && (!selected || !selected->fixed ||
        !selected->regions.isFixed() || !coldRoute(base,steam)))) {
        RootScope noRoot(nullptr);
        P::Dispatch::Suspend suspend;
        P::Load foreign(active->worker());
        SetLastError(error);
        return starter(cache);
    }
    Ticket ticket;
    try { ticket=active->start(caller,sample(cache)); }
    catch (const std::bad_alloc&) {}
    startup=ticket;
    expectedBuild=caller==cold?(steam?0xe14cdu:0xe0555u):caller+8;
    RootScope scope(ticket);
    SetLastError(error);
    const auto value=starter(cache);
    error=GetLastError();
    if (ticket) active->worker().started(ticket,sample(cache));
    SetLastError(error);
    return value;
}
__declspec(noinline) inline uintptr_t Start(Byte* cache) {
    return startAt(_ReturnAddress(),cache);
}
inline Byte insertAt(const void* pc,Byte* queue,Byte* key,Byte** entry) {
    auto error=GetLastError();
    if (auto active=binding.load(std::memory_order_acquire); active && site(pc,0x1f74c62)) {
        auto& worker=active->worker();
        auto job=describe(field<Byte*>(entry,0));
        auto producer=job.kind?P::Dispatch::producer(worker):root;
        if (producer && worker.owns(producer,job.worker)) {
            unsigned kind{};
            if (!key || !read(key,&kind,4) || kind!=job.kind ||
                field<Byte*>(key,8)!=job.argument) worker.retire(producer);
            else worker.enqueue(producer,job);
        }
    }
    // The scheduler continues on both AL values. Do not retry insertion
    // or dereference the submitted job after handing it to the original.
    SetLastError(error);
    return insert(queue,key,entry);
}
__declspec(noinline) inline Byte InsertJob(Byte* queue,Byte* key,Byte** entry) {
    return insertAt(_ReturnAddress(),queue,key,entry);
}
inline void executeAt(const void* pc,Byte* self,Byte* entry) {
    auto active=binding.load(std::memory_order_acquire);
    if (!active) return execute(self,entry);
    auto error=GetLastError();
    {
        auto job=describe(entry);
        if (!site(pc,0x1fbb91c) || self!=job.worker) job.address=nullptr;
        P::Dispatch executing(active->worker(),job);
        SetLastError(error);
        execute(self,entry);
        error=GetLastError();
    }
    SetLastError(error);
}
__declspec(noinline) inline void ExecuteJob(Byte* self,Byte* entry) {
    executeAt(_ReturnAddress(),self,entry);
}
template<class F,class... Args>
inline Byte loadAt(const void* pc,unsigned caller,F original,Byte* registry,Args... args) {
    auto active=binding.load(std::memory_order_acquire);
    if (!active) return original(registry,args...);
    if (!site(pc,caller)) {
        RootScope noRoot(nullptr);
        P::Dispatch::Suspend suspend;
        P::Load foreign(active->worker());
        return original(registry,args...);
    }
    auto error=GetLastError();
    Byte result{};
    {
        P::Load frame(active->worker(),caller+shift(),registry);
        SetLastError(error);
        result=original(registry,args...);
        error=GetLastError();
        frame.returned(result!=0);
    }
    SetLastError(error);
    return result;
}
__declspec(noinline) inline Byte First(Byte* a,Byte* b,uintptr_t c) {
    return loadAt(_ReturnAddress(),0x20448e0,first,a,b,c);
}
__declspec(noinline) inline Byte Second(Byte* a,Byte* b,uintptr_t c,Byte d) {
    return loadAt(_ReturnAddress(),0x2044b7a,second,a,b,c,d);
}
__declspec(noinline) inline Byte Third(Byte* a,Byte* b,uintptr_t c,Byte* d,Byte* e,Byte f) {
    return loadAt(_ReturnAddress(),0x2044ea5,third,a,b,c,d,e,f);
}
inline void joinAt(const void* pc,Byte* worker) {
    auto error=GetLastError();
    if (auto active=binding.load(std::memory_order_acquire); active && startup && site(pc,0x2037ede)) {
        auto state=sample(field<Byte*>(base,steam?0x62da320:0x62d5050));
        if (state.worker!=worker) active->worker().retire(startup);
        else active->worker().join(startup,0x2037edeu+shift(),state);
    }
    SetLastError(error);
    finalize(worker);
}
__declspec(noinline) inline void Join(Byte* worker) {joinAt(_ReturnAddress(),worker);}
inline uintptr_t buildAt(const void* pc,Byte* cache,uintptr_t aux) {
    auto error=GetLastError();
    const auto caller=expectedBuild;
    if (auto active=binding.load(std::memory_order_acquire); active && startup && pc==base+caller) {
        auto ticket=std::exchange(startup,{});
        try {
            if (!active->worker().finish(ticket,caller,sample(cache))) active->worker().retire(ticket);
        } catch (const std::bad_alloc&) { active->worker().retire(ticket); }
    }
    SetLastError(error);
    return builder(cache,aux);
}
__declspec(noinline) inline uintptr_t Build(Byte* cache,uintptr_t aux) {
    return buildAt(_ReturnAddress(),cache,aux);
}

// The same completion count can arise with or without a loader call.
// Check both routes before accepting any of the cache hooks.
inline bool jobRoutes(Byte* imageBase,bool isSteam) {
    const unsigned delta=isSteam?0x39b0u:0;
    const auto table=imageBase+(isSteam?0x52abf78:0x52a7300);
    if (field<Byte*>(table,0x18)!=imageBase+0x6b010 ||
        field<Byte*>(table,0x28)!=imageBase+0x2044830+delta ||
        field<Byte*>(table,0x68)!=imageBase+0x20448a0+delta ||
        field<Byte*>(table,0x70)!=imageBase+0x783c0) return false;
    auto exact=[]<size_t N>(Byte* address,const char (&bytes)[N]) {
        Byte actual[N-1]{};
        return read(address,actual,sizeof actual) && !memcmp(actual,bytes,sizeof actual);
    };
    if (!exact(imageBase+0x6b010,"\xb0\x01\xc3") || !exact(imageBase+0x783c0,"\x32\xc0\xc3")) return false;
    auto code=imageBase+delta;
    if (!exact(code+0x1fbb8cd,"\xff\x50\x18") || !exact(code+0x1fbb919,"\xff\x50\x28") ||
        !exact(code+0x1fbb923,"\xff\x50\x70") || !exact(code+0x1f7513b,"\xff\x50\x68") ||
        !exact(code+0x1f755e2,"\xff\x50\x68") || !exact(code+0x20448a0,"\xf0\xff\x41\x4c\xc3"))
        return false;
    return exact(code+0x2037dd5,"\xf0\xff\x47\x48") && exact(code+0x2043692,"\xf0\xff\x47\x48") &&
        exact(code+0x2043968,"\xf0\xff\x46\x48") && exact(code+0x2044adf,"\xf0\xff\x46\x48") &&
        exact(code+0x2044b31,"\xf0\xff\x46\x4c") && exact(code+0x2044e1e,"\xf0\xff\x46\x4c") &&
        exact(code+0x2043d6d,"\xf0\xff\x46\x4c") &&
        exact(code+0x2037e86,"\x8b\x4b\x4c\x8b\x43\x48\x3b\xc8\x7d\x46") &&
        exact(code+0x2037eeb,"\xe9\x70\x8d\x00\x00");
}

using Guard=item_allocation::HookCheck;
using Phase=Guard::Phase;

// The two reload spans have no detour. Claim them separately so later
// startup edits cannot change the call sequence or bypass the wait.
inline bool dependencies(const HookRegistry& registry,HookRegistry* stage,Byte* imageBase,bool steamProfile,
                         bool regions=true) {
    auto claim=[&](unsigned rva,size_t length) {
        auto target=imageBase+rva;
        auto start=reinterpret_cast<uintptr_t>(target);
        auto overlaps=[&](HookRange r){return r.begin<start+length && start<r.end;};
        for (const auto& spec:registry.hooks()) if (overlaps(*guarded_range(spec))) return false;
        bool found=false;
        for (auto r:registry.reservations()) if (overlaps(r)) {
            if (stage || found || r.begin!=start || r.end!=start+length) return false;
            found=true;
        }
        if (stage) stage->reserve(target,0,length);
        return stage || found;
    };
    auto delta=steamProfile?0x39b0u:0;
    auto table=steamProfile?0x52abf78u:0x52a7300u;
#if defined(NMB_ENUM_REGION_TRIAL) || defined(NMB_FIXED_REGION_TRIAL)
    if (regions && (!claim(steamProfile?0xe1397u:0xe041fu,5) || !claim(steamProfile?0xdf689u:0xdf3e9u,5) ||
        !claim(steamProfile?0xe14c8u:0xe0550u,5) || !coldRoute(imageBase,steamProfile))) return false;
#else
    (void)regions;
#endif
    for (unsigned slot:{0x18,0x28,0x68,0x70}) if (!claim(table+slot,8)) return false;
    for (unsigned site:{0x1fbb8cd,0x1fbb919,0x1fbb923,0x1f7513b,0x1f755e2})
        if (!claim(site+delta,3)) return false;
    if (!claim(0x6b010,3) || !claim(0x783c0,3) || !claim(0x20448a0+delta,5)) return false;
    for (unsigned site:{0x2043692,0x2043968,0x2044adf,0x2044b31,0x2044e1e,0x2043d6d})
        if (!claim(site+delta,4)) return false;
    for (unsigned site:{0x20448cc,0x20436d4,0x20439aa,0x2044b2c,0x2044e19,0x2045159,
                        0x1f74c5d,0x1f7515a,0x1fbb982,0x20448db,0x2044b75,0x2044ea0})
        if (!claim(site+delta,5)) return false;
    Byte code[176];
    auto check=[&](unsigned rva,size_t length,const char* hash) {
        HookSpec spec{"enum.cache.route",imageBase+rva,nullptr,nullptr,0,length};
        return claim(rva,length) && Guard::verify(spec,code,length,hash,Phase::Original);
    };
    return check(steamProfile?0xa67ea7:0xa64557,101,steamProfile?
        "91e24a8afc9726d70d17918fa8864176f28c36a8fe97a70c10fdb635cab1d317":
        "8fb6cf4ff376b6055905309fc4603cc1082f97bfd325464d9a4c6ff57943df18") &&
        check(0x2037e40+delta,176,steamProfile?
        "d3f61e32ad1ab9bae7b101e8f52bed140cfa8484ecf575745b783cbf2add20aa":
        "b870cbfd5ab55ef36fa8b447200d0b15dce5af02367bb0157891c1c934005e1e");
}

// Repeat the same checks before creation, after creation and after
// enablement. Only the original phase can extend a registry.
inline bool validate(const HookRegistry& registry,Byte* imageBase,bool steamProfile,
                     Phase phase,HookRegistry* stage=nullptr,bool regions=true) {
    if (!imageBase || binding || registry.rejection() || (phase==Phase::Original)!=bool(stage)) return false;
    const auto delta=steamProfile?0x39b0u:0;
    Byte code[0x1f8f];
    auto add=[&]<class F>(unsigned rva,size_t length,const char* ubisoftHash,const char* steamHash,
                          const char* name,F detour,F& original) {
        auto target=imageBase+rva+delta;
        // Execute starts immediately after Finalize. Its 4+3 byte
        // prologue admits the regular entry jump only. The backend
        // metadata and trampoline checks reject a hotpatch above it.
        HookSpec spec{name,target,reinterpret_cast<void*>(detour),reinterpret_cast<void**>(&original),
                      rva==0x2044830?0u:5u,length};
        auto range=guarded_range(spec);
        if (!range) return false;
        for (auto prior:registry.reservations())
            if (range->begin<prior.end && prior.begin<range->end) return false;
        if (!stage) {
            if (!original || std::none_of(registry.hooks().begin(),registry.hooks().end(),[&](const HookSpec& h){
                return h.target==target && h.detour==spec.detour && h.original==spec.original &&
                       h.guarded_before==spec.guarded_before && h.guarded_after==length && !strcmp(h.id,name);
            })) return false;
        }
        auto entry=rva==0x2044830?Guard::Entry::Seven:Guard::Entry::Five;
        return Guard::verify(spec,code,length,steamProfile?steamHash:ubisoftHash,phase,entry) &&
               (!stage || stage->require(spec));
    };
    if (!add(0x2037db0,0x8c,
        "71f3eda01fee4f7d60cedb39752532a2718faa3a5cf989e6837850c5114d1c32",
        "a3e7d152ca8eb90e2d0d4ea64a7c0c7646d5cc6c692622b6124dba9cf974fa33",
        "enum.cache.starter",Start,starter)) return false;
    if (!add(0x1f75630,0x176,
        "ff6277571e8eb0e507044694808b7b4f53e178c9edd7ecd0865dd81b31822c8c",
        "c272f9db23c55fa88472268071e54388c444cb1a26559305d6e7632bd911344f",
        "enum.cache.insert",InsertJob,insert)) return false;
    if (!add(0x2044830,0x69,
        "a1c95ec288eec7b855cf2ac9795a310ac76207fda24fd88e98ef4d20322f0766",
        "a1c95ec288eec7b855cf2ac9795a310ac76207fda24fd88e98ef4d20322f0766",
        "enum.cache.execute",ExecuteJob,execute)) return false;
    if (!add(0x2031cc0,0x104,
        "750375cbb0c12b6ece27ecda29502235b8f5e20a5060618a6e6586df5c558fd4",
        "0dc5306d52a7ba59f6cf020d9e0adce459c0c42ae88203365bd12d228472d193",
        "enum.cache.first",First,first)) return false;
    if (!add(0x2031dd0,0x697,
        "934da9f4c25cbb7ea3454b02d3a8886392572c8ab00f543820bf0d97e86fe95e",
        "81fe73096247b0c27f3dc635f71408fde7841e78425440b5a87ff8b140c5de48",
        "enum.cache.second",Second,second)) return false;
    if (!add(0x20324a0,0x4bc,
        "e57732822bd5025716cddcd5bfedbb1e04563317fd7357bf6a89237560012471",
        "3a854f89a395819ce080a50ee31bcd525056e8585d27eb65751dd49f86b6179c",
        "enum.cache.third",Third,third)) return false;
    if (!add(0x2044040,0x7f0,
        "765735819ad1f0526339c91e42960f70249ad43b3c9071c7978513645b38be1b",
        "678731bd52055e6afb23cd4429ef20c90bd58d912dd41e5536f136f461869009",
        "enum.cache.finalize",Join,finalize)) return false;
    if (!add(0x2040c60,0x1f8f,
        "8cfcad34bc10dcc1279a25c329ebfb178b030ffa08f52b4984cc09e97c9ac2f6",
        "19bf4906312a9b9d970c6313a4a37b4da5a7cc01ac9bcfaf20df390d3f88147c",
        "enum.cache.builder",Build,builder)) return false;
    if (!dependencies(registry,stage,imageBase,steamProfile,regions)) return false;
    constexpr unsigned edges[][2]{{0x2037dd0,0x2043d90},{0x20448cc,0x2033790},
        {0x2037e24,0x1f74ae0},{0x20436d4,0x1f74ae0},{0x20439aa,0x1f74ae0},{0x2044b2c,0x1f74ae0},
        {0x2044e19,0x2043710},{0x2045159,0x2043a80},{0x1f74c5d,0x1f75630},
        {0x1f7515a,0x1f757b0},{0x1fbb982,0x1f757b0},
        {0x20448db,0x2031cc0},{0x2044b75,0x2031dd0},{0x2044ea0,0x20324a0},{0x2037ed9,0x2044040}};
    for (auto& edge:edges) if (!direct(imageBase,edge[0]+delta,edge[1]+delta)) return false;
    return jobRoutes(imageBase,steamProfile);
}

inline bool stagedRegions{};
inline bool prepare(HookRegistry& registry,Byte* imageBase,bool steamProfile,bool regions=true) {
    auto staged=registry;
    if (!validate(registry,imageBase,steamProfile,Phase::Original,&staged,regions)) return false;
    stagedRegions=regions;
    registry=std::move(staged);
    base=imageBase;
    steam=steamProfile;
    checked=nullptr;
    return true;
}
inline bool prepared(const HookRegistry& registry) {
    checked=nullptr;
    if (!validate(registry,base,steam,Phase::Created,nullptr,stagedRegions)) return false;
    checked=&registry;
    return true;
}
inline P* propertyOwner() noexcept {
    auto active=binding.load(std::memory_order_acquire);
    return active?&active->worker():nullptr;
}
inline bool publish(const HookRegistry& registry,SelectedCache& cache,bool publishReaders=false,
                    region::property_hooks::Group* properties=nullptr,bool expandAllocations=false) {
    if (checked!=&registry || !cache.matches(base,steam) ||
        !validate(registry,base,steam,Phase::Enabled,nullptr,stagedRegions)) return false;
    // The provider stays inert until the final binding store. Validate
    // both groups before publishing even the first XML reader.
    auto activate=[&]{return cache.activate(publishReaders,expandAllocations);};
    if (properties ? !properties->publish(registry,propertyOwner,activate) : !activate()) return false;
    checked=nullptr;
#ifdef NMB_ENUM_REGION_TRIAL
    region::property_hooks::pinGameplay=[](P* owner) {
        auto ticket=owner->lookupTicket();
        auto manager=field<Byte*>(base,steam?0x62da320:0x62d5050);
        return ticket && manager && owner->pin(ticket,sample(manager))?ticket:Ticket{};
    };
#endif
    binding.store(&cache,std::memory_order_release);
    return true;
}
}
