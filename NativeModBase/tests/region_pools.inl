#include "../region_pools.h"
#include "../region_building_readers.h"
#include "../region_reward_hooks.h"
#include "../region_reward_pass.h"
#include "../region_reward_property_hooks.h"
#include "../region_pool_selection.h"
#include "../region_workforce.h"
#include "../region_defense.h"
#include "../region_child_config.h"
#include "../region_child_selection.h"
#include "../region_requests.h"
#include "../region_child_graph.h"
#include "../region_child_ornaments.h"
#include "../region_ornament_catalog.h"
#include <barrier>
#include <functional>
#include "../region_xml.h"
#include "../region_replacements.h"
#include "region_member.h"
#include "region_reward_bounds.h"
#include "region_window.h"
#include "../region_bounds.h"
#include "../region_newspaper.h"
#include "../region_happiness.h"
#include <intrin.h>
#include <cstdlib>
#include <cmath>

// Runs in a separate process against a hash-checked private image. The
// native lookup, scope, session -> region traversal and selector all run.
namespace pool_test {
using namespace nmb::region;
using Byte=unsigned char;
__declspec(thread) Byte storage[0x2000]{};
template<class T> void put(Byte* base,size_t offset,T value) {
    memcpy(base+offset,&value,sizeof value);
}
bool install(const nmb_test::OfflineImage& image,size_t offset,void* value,uintptr_t expected=0) {
    if (!image.Contains(offset,8)) return false;
    uintptr_t before{};
    memcpy(&before,image.base+offset,8);
    DWORD old{},ignored{};
    if (before!=expected || !VirtualProtect(image.base+offset,8,PAGE_READWRITE,&old)) return false;
    put(image.base,offset,value);
    return VirtualProtect(image.base+offset,8,old,&ignored)!=FALSE;
}
Byte happinessAsset[64]{},tourism[64]{},session[64]{},regionAsset[64]{};
bool missing{};
Byte buildingAsset[64]{},replacementAsset[64]{},lastAsset[64]{},paper[64]{};
Byte derivedAsset[64]{};
bool derivedActive{};
bool missingPaper{};
void* (*rewardLookup)(uint32_t){};
void (*duringRegion)(){};
thread_local const Byte* walkLookupSite{};
thread_local unsigned walkLookups{};
thread_local const Byte* leafSite{};
thread_local uint32_t walkLeaves[8]{};
thread_local unsigned leafCount{};
thread_local const std::function<void()>* openingLink{};
void* noGroup(void*,uint32_t) {
    if (auto action=std::exchange(openingLink,nullptr)) (*action)();
    return nullptr;
}
void* lookup(void*,uint32_t guid) {
    if (walkLookupSite && _ReturnAddress()==walkLookupSite) ++walkLookups;
    // Keep the original 2BD walk and intercept only its terminal assets.
    if (leafSite && (guid==190615 || guid==190617)) {
        if (_ReturnAddress()==leafSite && leafCount<std::size(walkLeaves)) walkLeaves[leafCount++]=guid;
        return nullptr;
    }
    if (guid==222 && duringRegion) duringRegion();
    if (rewardLookup) if (auto result=rewardLookup(guid)) return result;
    if (guid==0x22920 && derivedActive) return derivedAsset;
    if (guid==0x1e8915) return tourism;
    if (guid==141576) return happinessAsset;
    if (guid==111) return session;
    if (guid==333) return buildingAsset;
    if (guid==444 || guid==1008) return replacementAsset;
    if (guid==1031) return lastAsset;
    if (guid==0x22322 && !missingPaper) return paper;
    return guid==222 && !missing ? regionAsset : nullptr;
}
bool inactive(void*) { return false; }
uint32_t sessionId(void*) { return 111; }
void bind(Byte* asset,uint16_t key,const void* property) {
    put(asset,8,key);
    put(asset,0x10,property);
    put(asset,0x28,uint64_t{1});
}
// The generated reader first copies the inherited rows, then reads an
// optional group. Only the preallocated, no-item read paths run here.
int inheritance(const nmb_test::OfflineImage& file,bool steam) {
    using Copy=void(*)(PoolHeader*,const SpecialistPool*,const SpecialistPool*);
    using Read=void(*)(PoolHeader*,void*,const PoolHeader*);
    auto copy=reinterpret_cast<Copy>(file.base+(steam?0x20ab0c0:0x20a7710));
    auto read=reinterpret_cast<Read>(file.base+(steam?0x21022c0:0x20fe910));
    const SpecialistPool parent[]{{5,0,123},{6,0,456}};
    const PoolHeader base{parent,parent+2,parent+2};
    SpecialistPool rows[]{{0,42,0},{0,43,0}};
    PoolHeader child{rows,rows,rows+2};
    Byte reader[0x140]{},root[0x38]{},node[0x38]{};
    void* stack[4]{};
    put(reader,8,stack);
    put(reader,0x10,stack);
    put(reader,0x18,stack+4);
    put(reader,0x20,root);
    reader[0x91]=1;
    put(root,0x20,node);
    for (const char* name:{"Unrelated","SpecialistPools","SpecialistPools ","specialistpools"}) {
        copy(&child,base.first,base.last);
        VERIFY(child.first==rows && child.last==rows+2 && child.limit==rows+2);
        VERIFY(rows[0].level==5 && rows[0].guid==123 && rows[0].padding==42);
        VERIFY(rows[1].level==6 && rows[1].guid==456 && rows[1].padding==43);
        put(node,8,name);
        read(&child,reader,&base);
        const bool present=!strcmp(name,"SpecialistPools") || !strcmp(name,"SpecialistPools ");
        VERIFY(child.first==rows && child.last==(present?rows:rows+2) && child.limit==rows+2);
        if (!present) {
            VERIFY(rows[0].level==5 && rows[0].guid==123 && rows[0].padding==42);
            VERIFY(rows[1].level==6 && rows[1].guid==456 && rows[1].padding==43);
        }
        void *cursor{},*top{};
        memcpy(&cursor,reader+0x20,8);
        memcpy(&top,reader+0x10,8);
        VERIFY(cursor==root && top==stack);
    }
    return 0;
}
// The private image has no initialized locale, CRT or local-static
// machinery. Substitute these dependencies in the private image only.
unsigned folded{},numbers{},defaults{};
unsigned char fold(unsigned char ch) {
    ++folded;
    return ch>='A' && ch<='Z' ? static_cast<unsigned char>(ch+32) : ch;
}
thread_local const std::function<void()>* duringNumber{};
int decimal(const char* text) {
    ++numbers;
    if (auto callback=std::exchange(duringNumber,nullptr)) (*callback)();
    return std::atoi(text);
}
const SpecialistPool* zeroRow() {
    ++defaults;
    static constexpr SpecialistPool zero{};
    return &zero;
}
#include "region_columns.inl"
#include "region_workforce.inl"
#include "region_cities.inl"
#include "region_defense.inl"
#include "region_child_lifetime.inl"
#include "region_map.inl"
#include "region_priorities.inl"
#include "region_reward_pool.inl"
#include "region_visitor_rewards.inl"
const void* (*getTourism)(void*){};
const Byte* afterTourism{};
bool routing{};
uint32_t (*originalSpecialist)(void*){};
SpecialistVisitors* visitors{};
uint32_t specialistHook(void* state) {
    if (!visitors) return originalSpecialist(state);
    return visitors->select([&]{return originalSpecialist(state);});
}
uint32_t forcedPool{},receivedPool{},resolverCalls{};
uint32_t overridePool(void*) {return forcedPool;}
__declspec(noinline) void resolvePool(Byte* output,uint32_t guid,Byte a,Byte b,Byte c,Byte d,Byte e,Byte f) {
    if (!reward_regions::routes->ready()) {
        reward_regions::nativeResolve(output,guid,a,b,c,d,e,f);
        return;
    }
    if (reward_regions::forward) {
        reward_regions::dispatch(_ReturnAddress(),output,guid,a,b,c,d,e,f);
        return;
    }
    ++resolverCalls;
    receivedPool=guid;
    auto first=child_test::acquire(24);
    put(first,4,guid+1);
    put(first,16,guid+2);
    put(output,0,first);
    put(output,8,first+24);
    put(output,16,first+24);
}
std::shared_ptr<SpecialistCatalog> nextTourismCatalog;
bool switched{};
std::barrier<>* parallelLookup{};
std::weak_ptr<const SpecialistLists> previousRows;
std::weak_ptr<SpecialistCatalog> previousCatalog;
const Byte* boundProperty{};
void switchDuringLookup() {
    duringRegion=nullptr;
    switched=visitors->replace(2,std::move(nextTourismCatalog),boundProperty) &&
        !previousRows.expired() && !previousCatalog.expired();
    // Even an extra owner cannot bring back the closed catalog.
    if (visitors->replace(3,previousCatalog.lock(),boundProperty)) switched=false;
}
__declspec(noinline) const void* tourismHook(void* asset) {
    auto caller=_ReturnAddress();
    auto native=getTourism(asset);
    return routing?SpecialistSelection::property(caller,afterTourism,native):native;
}
size_t largePoolBlocks{};
SpecialistCatalog* retiring{};
const Byte* retiringTarget{};
Byte* poolAllocate(size_t size) {
    // At 4096 bytes the native helper requests an extra 39 bytes.
    if (size>=4096+39) ++largePoolBlocks;
    if (retiring) {
        retiring->retire(retiringTarget);
        retiring=nullptr;
    }
    return child_test::acquire(size);
}
template<class Check,class Route>
int items(const nmb_test::OfflineImage& file,bool steam,bool expanded,Byte* context,Byte* regionData,Check checkPool,Route route) {
    struct Node {
        uintptr_t unused{};
        const char* name;
        const char* value{};
        int32_t mode{-1};
        int32_t pad{};
        Node* child{};
        Node* next{};
    };
    static_assert(offsetof(Node,child)==0x20 && offsetof(Node,next)==0x28);
    Node root{0,"Extra"},group{0,"SpecialistPools"},item{0,"Item"},
        vectorNode{0,"VectorElement"},index{0,"InheritedIndex","1"},
        level{0,"CityLevel","Fair"},pool{0,"Pool","4000"};
    root.child=&group;
    group.child=&item;
    item.child=&vectorNode;
    vectorNode.child=&index;
    vectorNode.next=&level;
    level.next=&pool;
    Byte reader[0x140]{};
    void* stack[8]{};
    put(reader,8,stack);
    put(reader,0x10,stack);
    put(reader,0x18,stack+8);
    put(reader,0x20,&root);
    put(reader,0x138,&root);
    reader[0x91]=1;
    const SpecialistPool parent[]{{5,0,123},{6,0,456}};
    const PoolHeader base{parent,parent+2,parent+2};
    using Read=void(*)(PoolHeader*,void*,const PoolHeader*);
    auto read=reinterpret_cast<Read>(file.base+(steam?0x21022c0:0x20fe910));
    VERIFY(MH_Initialize()==MH_OK);
    auto replace=[&](size_t rva,auto target) {
        return file.Contains(rva,16) && MH_CreateHook(file.base+rva,
            reinterpret_cast<void*>(target),nullptr)==MH_OK;
    };
    for (auto rva:{0x21875d0,0x2188200})
        VERIFY(replace(rva+(steam?0x39b0:0),defense_test::defaultItem));
    for (auto rva:{0x2187650,0x2188280})
        VERIFY(replace(rva+(steam?0x39b0:0),defense_test::defaultPhase));
    VERIFY(workforce_test::exits(file.base,steam)==0);
    VERIFY(replace(steam?0x2261630:0x225dc80,workforce_test::defaultTier));
    VERIFY(replace(steam?0x22594d0:0x2255b20,column_test::getScalar));
    VERIFY(replace(steam?0x43d8d00:0x43d5420,child_test::compareBytes));
    VERIFY(replace(steam?0x43d8b60:0x43d5280,child_test::zero));
    VERIFY(replace(steam?0x43d82b0:0x43d49d0,child_test::moveBytes));
    const auto sites=steam?SpecialistSelection::steam:SpecialistSelection::ubisoft;
    afterTourism=file.base+sites.after;
    VERIFY(MH_CreateHook(file.base+sites.selector,reinterpret_cast<void*>(specialistHook),
        reinterpret_cast<void**>(&originalSpecialist))==MH_OK);
    VERIFY(replace(steam?0x2368630:0x2364c80,reward_regions::zero));
    VERIFY(replace(steam?0xaddd10:0xada370,reward_regions::observe));
    reward_regions::walkers={file.base+(steam?0xa64f5e:0xa6160e),file.base+(steam?0xaddbd9:0xada239),
        file.base+(steam?0xadded3:0xada533)};
    auto& routes=reward_regions::routes.emplace(file.base,steam,resolvePool,reward_regions::nativeResolve,
        reward_regions::get,reward_regions::original,reward_regions::guardRegion,reward_regions::nativeRegion);
    nmb::HookRegistry registry,conflict,competing;
    auto readIndex=file.base+(steam?0xf6c60a:0xf68c6a);
    conflict.reserve(readIndex,0,5);
    VERIFY(!routes.prepare(conflict) && conflict.hooks().empty());
    void* otherOriginal{};
    VERIFY(competing.require({"competitor",file.base+(steam?0x2026190:0x20227e0),
        reinterpret_cast<void*>(reward_regions::get),&otherOriginal}));
    VERIFY(!routes.prepare(competing) && competing.rejection() &&
        !competing.create_all([](const nmb::HookSpec&){return true;}));
    VERIFY(routes.prepare(registry) && registry.hooks().size()==3 && !routes.ready());
    property_hooks::Group properties(file.base,steam);
    auto blocked=registry;
    blocked.reserve(file.base+(steam?0x2368a10:0x2365060),0,1);
    VERIFY(!properties.prepare(blocked) && blocked.hooks().size()==3 && blocked.reservations().size()==1);
    VERIFY(properties.prepare(registry) && registry.hooks().size()==6);
    auto provide=[]() noexcept -> RewardPass* {
        SetLastError(219);
        return reward_regions::propertyOwner;
    };
    VERIFY(registry.create_all([](const nmb::HookSpec& spec){
        return MH_CreateHook(spec.target,spec.detour,spec.original)==MH_OK;
    }));
    VERIFY(routes.prepared() && !routes.publish());
    VERIFY(properties.prepared(registry) && !properties.publish(registry,provide));
    VERIFY(MH_EnableHook(registry.hooks()[3].target)==MH_OK &&
        MH_EnableHook(registry.hooks()[4].target)==MH_OK && !properties.publish(registry,provide));
    std::swap(reward_regions::nativeRegion,reward_regions::original);
    VERIFY(!routes.prepared());
    std::swap(reward_regions::nativeRegion,reward_regions::original);
    VERIFY(routes.prepared());
    // Simulate each incomplete combination before final publication.
    for (unsigned mask=1;mask<7;++mask) {
        for (size_t j=0;j<3;++j) {
            auto target=registry.hooks()[j].target;
            VERIFY(((mask>>j)&1?MH_QueueEnableHook(target):MH_QueueDisableHook(target))==MH_OK);
        }
        VERIFY(MH_ApplyQueued()==MH_OK && !routes.publish() && !routes.ready());
    }
    for (const auto& spec:registry.hooks()) VERIFY(MH_QueueDisableHook(spec.target)==MH_OK);
    VERIFY(MH_ApplyQueued()==MH_OK && routes.unchanged());
    for (const auto& spec:registry.hooks()) VERIFY(MH_QueueEnableHook(spec.target)==MH_OK);
    VERIFY(routes.prepared() && MH_ApplyQueued()==MH_OK);
    // Both getters start with identical bytes. A crossed trampoline
    // must also fail the continuation address check.
    std::swap(reward_regions::nativeRegion,reward_regions::original);
    VERIFY(!routes.publish() && !routes.ready());
    std::swap(reward_regions::nativeRegion,reward_regions::original);
    // Alter only a private image byte beyond the three entry patches.
    DWORD previous{},discard{};
    VERIFY(VirtualProtect(readIndex,1,PAGE_READWRITE,&previous));
    *readIndex^=1;
    auto rejected=!routes.publish() && !routes.ready();
    *readIndex^=1;
    VERIFY(VirtualProtect(readIndex,1,previous,&discard) &&
        FlushInstructionCache(GetCurrentProcess(),readIndex,1) && rejected);
    VERIFY(replace(steam?0x1009140:0x10057a0,overridePool));
    VERIFY(MH_CreateHook(file.base+sites.getter,reinterpret_cast<void*>(tourismHook),
        reinterpret_cast<void**>(&getTourism))==MH_OK);
    VERIFY(replace(steam?0x43d5968:0x43d2088,poolAllocate));
    VERIFY(replace(steam?0x43d5960:0x43d2080,child_test::release));
    VERIFY(replace(0x51370,fold));
    VERIFY(replace(steam?0x43f1ee0:0x43ee600,decimal));
    VERIFY(replace(steam?0x2102220:0x20fe870,zeroRow));
    VERIFY(replace(steam?0x43f3c8c:0x43f03ac,realNumber));
    VERIFY(replace(steam?0x2269d50:0x22663a0,defaultConfig));
    VERIFY(replace(steam?0x2269750:0x2265da0,defaultSize));
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    VERIFY(routes.publish() && routes.ready() && !routes.publish());
    auto wrongRegistry=registry;
    VERIFY(!properties.publish(wrongRegistry,provide) && properties.publish(registry,provide) &&
           !properties.publish(registry,provide));
    SetLastError(220);
    VERIFY(!property_hooks::current() && GetLastError()==220);
    // Earlier XML fixtures use the same number and case-fold helpers.
    const auto startNumbers=numbers,startDefaults=defaults,startFolded=folded;
    auto check=[&](uint16_t expected,uint32_t guid) {
        SpecialistPool rows[]{{1,42,1},{2,43,2}};
        PoolHeader child{rows,rows+2,rows+2};
        read(&child,reader,&base);
        void *cursor{},*top{};
        memcpy(&cursor,reader+0x20,8);
        memcpy(&top,reader+0x10,8);
        return cursor==&root && top==stack && child.first==rows && child.last==rows+1 &&
            child.limit==rows+2 && rows[0].level==expected && rows[0].padding==42 &&
            rows[0].guid==guid && rows[1].guid==2;
    };
    const char* levels[]{"Hideous","Revolting","Foul","Funereal","Dreary","Ordinary",
        "Fair","Quaint","Curious","Pleasant","Appealing","Picturesque","Attractive",
        "Beguiling","Enticing","Delightful","Beautiful","Glamorous","Impeccable",
        "Grand","Superior","Exquisite"};
    for (uint16_t i=0;i<22;++i) {
        level.value=levels[i];
        VERIFY(check(i,4000));
    }
    level.next=nullptr;
    level.value="[NONE]";
    VERIFY(check(65535,456));
    level.value="Unknown";
    VERIFY(check(6,456));
    index.value="0";
    VERIFY(check(5,123));
    index.value="2";
    VERIFY(check(0,0));
    index.value="-2";
    VERIFY(check(0,0));
    item.child=&level;
    level.value="fAiR";
    VERIFY(check(6,0));
    VERIFY(defaults-startDefaults==3 && numbers-startNumbers==49 && folded>startFolded);
    {
        const auto allocated=child_test::issued,freed=child_test::released;
        Node regions{0,"RegionSpecialistPools"},extra{0,"North"},second{0,"Item"},
             other{0,"CityLevel","Quaint"},reward{0,"Pool","4100"};
        root.name="TourismFeature";
        root.child=&regions;
        regions.child=&extra;
        extra.child=&group;
        item.next=&second;
        second.child=&other;
        other.next=&reward;
        level.next=&pool;
        RegionTable names;
        names.count=1;
        auto& row=names.rows[0];
        row.ordinal=8;
        row.id=12;
        strcpy_s(row.name,"North");
        strcpy_s(row.owner,"creator");
        auto parse=[&](const SpecialistRows* inherited=nullptr) {
            return SpecialistRows::parse(file.base,steam,reader,names,inherited);
        };
        SpecialistPool stock[]{{6,0,5000}};
        std::array<SpecialistLists::List,8> fixed{};
        fixed[7]=stock;
        auto enter=reinterpret_cast<decltype(replacements::XmlColumns::enter)>(file.base+0x8c250);
        void* relocated[16]{};
        try {
            PoolCursor cursor(reader);
            VERIFY(enter(reader,"RegionSpecialistPools",0) && enter(reader,"North",0));
            memcpy(relocated,stack,2*sizeof(void*));
            put(reader,8,relocated);
            put(reader,16,relocated+2);
            put(reader,24,relocated+16);
            throw std::bad_alloc{};
        } catch (const std::bad_alloc&) {}
        void *node{},*top{};
        memcpy(&node,reader+0x20,8);
        memcpy(&top,reader+16,8);
        VERIFY(node==&root && top==relocated);
        put(reader,8,stack);
        put(reader,16,stack);
        put(reader,24,stack+8);
        {
            auto image=file.base;
            using Make=Byte*(*)(Byte*,void*);
            using Clone=Byte*(*)(Byte*,void*);
            using Destroy=void*(*)(Byte*,unsigned);
            using Assign=void(*)(Byte*,const SpecialistPool*,const SpecialistPool*);
            auto make=reinterpret_cast<Make>(image+(steam?0x2103620:0x20ffc70));
            auto assign=reinterpret_cast<Assign>(image+(steam?0x20ab0c0:0x20a7710));
            alignas(16) Byte property[0x3c0]{};
            VERIFY(make(property,&root)==property);
            auto methods=children::read<Byte**>(property,0);
            VERIFY(reinterpret_cast<Byte*>(methods)==image+(steam?0x52c0f58:0x52bd768));
            auto clone=reinterpret_cast<Clone>(methods[8]);
            auto destroy=reinterpret_cast<Destroy>(methods[0]);
            assign(property+0x1f8+7*24,stock,stock+1);
            for (unsigned j=0;j<4;++j) put(property,0x2b8+4*j,0x10000u+j);
            SpecialistCatalog catalog(image,steam,names);
            VERIFY(catalog.decode(property,nullptr,reader));
            auto copy=catalog.clone(property,&regions,clone);
            VERIFY(copy && copy!=property && children::read<void*>(copy,8)==&regions);
            auto entry=children::read<SpecialistPool*>(copy,0x1f8+7*24);
            VERIFY(entry && entry!=children::read<SpecialistPool*>(property,0x1f8+7*24));
            VERIFY(entry->guid==5000 && entry->level==6);
            VERIFY(!memcmp(copy+0x2b8,property+0x2b8,16));
            VERIFY(catalog.pin(copy) && catalog.pin(copy)==catalog.pin(property));
            VERIFY(route(catalog,property,copy)==0);
            {
                SpecialistVisitors generations;
                auto first=std::make_shared<SpecialistCatalog>(image,steam,names);
                nextTourismCatalog=std::make_shared<SpecialistCatalog>(image,steam,names);
                VERIFY(first->decode(copy,nullptr,reader));
                pool.value="8000";
                VERIFY(nextTourismCatalog->decode(copy,nullptr,reader));
                pool.value="4000";
                previousRows=first->pin(copy);
                previousCatalog=first;
                boundProperty=copy;
                VERIFY(!generations.replace(1,first,property));
                VERIFY(generations.replace(1,std::move(first),copy));
                SpecialistVisitors otherVisitors;
                VERIFY(!otherVisitors.replace(1,previousCatalog.lock(),copy));
                VERIFY(!generations.replace(1,nextTourismCatalog,copy));
                visitors=&generations;
                routing=true;
                auto generate=reinterpret_cast<void(*)(void*)>(image+(steam?0x10064a0:0x1002b00));
                alignas(16) Byte state[0x80]{};
                put(state,8,uint16_t{129});
                auto participant=reinterpret_cast<Byte*>(*reinterpret_cast<uintptr_t*>(__readgsqword(0x58)))+0x1574;
                auto prior=children::read<uint16_t>(participant,0);
                put(participant,0,uint16_t{5});
                auto exercise=[&](uint32_t expected) {
                    resolverCalls=receivedPool=0;
                    put(state,0x58,0xfeedu);
                    generate(state);
                    return resolverCalls==(expected?1u:0u) && receivedPool==expected &&
                        children::read<uint32_t>(state,0x58)==(expected?expected+2:0xfeedu) &&
                        children::read<uint16_t>(participant,0)==5;
                };
                VERIFY(exercise(4000));
                forcedPool=15000;
                VERIFY(exercise(15000));
                forcedPool=0;
                duringRegion=switchDuringLookup;
                VERIFY(exercise(0) && switched && previousRows.expired() && previousCatalog.expired());
                VERIFY(exercise(8000));
                VERIFY(generations.replace(3,nullptr,nullptr) && exercise(0));
                // The worker never calls the game. It changes the generation
                // while the actual selector still owns the other thread's lease.
                auto left=std::make_shared<SpecialistCatalog>(image,steam,names);
                auto right=std::make_shared<SpecialistCatalog>(image,steam,names);
                VERIFY(left->decode(copy,nullptr,reader));
                pool.value="9000";
                VERIFY(right->decode(copy,nullptr,reader));
                pool.value="4000";
                previousRows=left->pin(copy);
                previousCatalog=left;
                VERIFY(generations.replace(4,std::move(left),copy));
                std::barrier handoff(2);
                parallelLookup=&handoff;
                bool published=false,held=false;
                std::thread worker([&]{
                    handoff.arrive_and_wait();
                    published=generations.replace(5,std::move(right),copy);
                    held=!previousRows.expired() && !previousCatalog.expired();
                    handoff.arrive_and_wait();
                });
                duringRegion=+[]{
                    duringRegion=nullptr;
                    parallelLookup->arrive_and_wait();
                    parallelLookup->arrive_and_wait();
                };
                auto discarded=exercise(0);
                if (duringRegion) {
                    duringRegion=nullptr;
                    handoff.arrive_and_drop();
                }
                worker.join();
                parallelLookup=nullptr;
                VERIFY(discarded && held && published && previousRows.expired() && previousCatalog.expired());
                VERIFY(exercise(9000) && generations.replace(6,nullptr,nullptr));
                auto real=std::make_shared<SpecialistCatalog>(image,steam,names);
                pool.value="190130";
                VERIFY(real->decode(copy,nullptr,reader));
                pool.value="4000";
                VERIFY(generations.replace(7,std::move(real),copy));
                VERIFY(visitor_rewards::run(image,steam,generate,state,participant,expanded,reader,root,context,regionData)==0);
                VERIFY(generations.replace(8,nullptr,nullptr));
                put(participant,0,prior);
                visitors=nullptr;
                routing=false;
            }
            bool republished=false;
            auto another=catalog.clone(property,&root,[&](Byte* source,void* owner) {
                auto result=clone(source,owner);
                catalog.retire(source);
                republished=catalog.decode(source,nullptr,reader);
                return result;
            });
            VERIFY(another && republished && !catalog.pin(another));
            destroy(another,1);
            catalog.retire(property);
            destroy(property,0);
            auto pinned=catalog.pin(copy);
            VERIFY(pinned && !catalog.pin(property));
            VERIFY(checkPool(pinned->forSelector(),8,7,4100) && checkPool(pinned->forSelector(),7,6,5000));
            VERIFY(!catalog.decode(copy,property,reader) && !catalog.pin(copy));
            VERIFY(catalog.decode(copy,nullptr,reader));
            VERIFY(!catalog.decode(copy,copy,reader) && !catalog.pin(copy));
            retiringTarget=copy;
            retiring=&catalog;
            VERIFY(!catalog.decode(copy,nullptr,reader) && !retiring && !catalog.pin(copy));
            VERIFY(catalog.decode(copy,nullptr,reader));
            catalog.close();
            VERIFY(!catalog.pin(copy) && !catalog.decode(copy,nullptr,reader));
            destroy(copy,1);
            VERIFY(checkPool(pinned->forSelector(),8,6,4000) && checkPool(pinned->forSelector(),7,6,5000));
        }
        auto before=parse();
        VERIFY(before);
        auto original=before->snapshot(fixed);
        item.next=nullptr;
        item.child=&vectorNode;
        index.value="1";
        level.value="Pleasant";
        level.next=nullptr;
        auto after=parse(before.get());
        VERIFY(after);
        strcpy_s(row.owner,"other");
        VERIFY(!parse(after.get()));
        strcpy_s(row.owner,"creator");
        group.child=nullptr;
        auto empty=parse(after.get());
        VERIFY(empty);
        regions.child=nullptr;
        auto absent=parse(after.get());
        VERIFY(absent);
        root.child=nullptr;
        auto copied=parse(absent.get());
        VERIFY(copied);
        auto changed=copied->snapshot(fixed),cleared=empty->snapshot(fixed);
        copied.reset(); absent.reset(); empty.reset(); after.reset(); before.reset();
        stock[0].guid=0;
        VERIFY(child_test::issued>allocated && child_test::issued-allocated==child_test::released-freed &&
            !child_test::invalid && child_test::intact());
        VERIFY(checkPool(original->forSelector(),8,6,4000) && checkPool(original->forSelector(),8,7,4100));
        VERIFY(checkPool(changed->forSelector(),8,9,4100) && checkPool(changed->forSelector(),8,7,0));
        VERIFY(checkPool(cleared->forSelector(),8,9,0) && checkPool(cleared->forSelector(),7,6,5000));
        // Cross the native aligned-allocation threshold twice, on growth
        // and on a fresh copy. Only the last item has a different level.
        for (unsigned i=1;i<24;++i) {
            auto& next=names.rows[i];
            next.ordinal=static_cast<uint16_t>(8+i);
            next.id=static_cast<uint16_t>(12+i);
            sprintf_s(next.name,"Extra%u",i);
            strcpy_s(next.owner,"creator");
        }
        names.count=24;
        std::vector<Node> many(513,Node{0,"Item"});
        for (size_t j=0;j+1<many.size();++j) {
            many[j].child=&level;
            many[j].next=&many[j+1];
        }
        level.next=&pool;
        many.back().child=&other;
        root.child=&regions;
        regions.child=&extra;
        extra.name="Extra23";
        group.child=many.data();
        Node north{0,"North"},local{0,"SpecialistPools"},one{0,"Item"},
             fair{0,"CityLevel","Fair"},special{0,"Pool","7200"};
        extra.next=&north;
        north.child=&local;
        local.child=&one;
        one.child=&fair;
        fair.next=&special;
        largePoolBlocks=0;
        auto large=parse();
        VERIFY(large && largePoolBlocks>0);
        const auto grown=largePoolBlocks;
        regions.child=nullptr;
        auto inherited=parse(large.get());
        VERIFY(inherited);
        VERIFY(largePoolBlocks>grown);
        auto full=inherited->snapshot(fixed);
        inherited.reset(); large.reset();
        PoolHeader last{};
        memcpy(&last,static_cast<const Byte*>(full->forSelector())+0x1f8+31*sizeof last,sizeof last);
        VERIFY(last.first && last.last-last.first==513 && last.last==last.limit);
        for (size_t j=0;j<512;++j) VERIFY(last.first[j].level==9 && last.first[j].guid==4000);
        VERIFY(last.first[512].level==7 && last.first[512].guid==4100);
        VERIFY(checkPool(full->forSelector(),31,9,4000) && checkPool(full->forSelector(),31,7,4100));
        VERIFY(checkPool(full->forSelector(),8,6,7200) && checkPool(full->forSelector(),31,6,0));
        VERIFY(checkPool(full->forSelector(),8,7,0) && checkPool(full->forSelector(),30,9,0));

        // Reuse the two XML lists with the fixed catalog. Only Mod4 and
        // Mod27 have data. Mod28 must not populate the adjacent slot.
        names={};
        VERIFY(RegionTable::makeFixed(file.base,steam,names));
        extra.name="Mod27";
        north.name="Mod4";
        regions.child=&extra;
        group.child=&second;
        stock[0].guid=5000;
        auto numbered=parse();
        VERIFY(numbered);
        regions.child=nullptr;
        auto inheritedFixed=parse(numbered.get());
        VERIFY(inheritedFixed);
        auto lists=inheritedFixed->snapshot(fixed);
        VERIFY(checkPool(lists->forSelector(),7,6,5000) && checkPool(lists->forSelector(),8,6,7200));
        VERIFY(checkPool(lists->forSelector(),31,7,4100) && checkPool(lists->forSelector(),30,7,0));
        regions.child=&extra;
        extra.name="Mod28";
        auto outside=parse();
        VERIFY(outside);
        auto limited=outside->snapshot(fixed);
        VERIFY(checkPool(limited->forSelector(),31,7,0) && checkPool(limited->forSelector(),8,6,7200));
        names.rows.back().name[4]='8';
        VERIFY(!parse());
        names.rows.back().name[4]='7';
        --names.count;
        VERIFY(!parse());
        ++names.count;
        ++names.rows[1].id;
        VERIFY(!parse());
        --names.rows[1].id;
        strcpy_s(names.rows[1].owner,"creator");
        VERIFY(!parse());
        VERIFY(child_test::issued-allocated==child_test::released-freed && child_test::intact());
        root.child=nullptr;
        root.name="Extra";
    }
    VERIFY(readCities(file,steam,reader,root)==0);
    VERIFY(workforce_test::xml(file.base,steam,reader,root,expanded)==0);
    VERIFY(child_test::xml(file.base,steam,reader,root)==0);
    VERIFY(defense_test::xml(file.base,steam,reader,root)==0);
    VERIFY(column_test::exercise(file.base,steam,reader,root)==0);
    // Single-threaded private fixture, after all resolver entries returned.
    VERIFY(!reward_regions::depth && !RewardCatalog::Scope::resolving());
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && routes.prepared());
    VERIFY(MH_Uninitialize()==MH_OK && routes.unchanged());
    reward_regions::routes.reset();
    reward_regions::nativeRegion=nullptr;
    reward_regions::original=nullptr;
    reward_regions::nativeResolve=nullptr;
    return 0;
}
// The happiness contribution is a different consumer of the same
// Session -> Region chain. A rejected ordinal leaves the old result.
int population{};
int residents(void*,uint32_t guid) { return guid==123 ? population : 0; }
int happiness(const nmb_test::OfflineImage& file,bool steam,Byte* area,
              Byte* rating,Byte* regionData) {
    auto update=reinterpret_cast<void(*)(void*)>(file.base+(steam?0xab78f0:0xab3f50));
    void* methods[52]{};
    methods[51]=reinterpret_cast<void*>(&residents);
    auto table=methods;
    put(area,0xf8,&table);
    put(rating,0x1ec,uint16_t{10});
    // The third row is backed storage outside the logical two-row
    // span. No test ever addresses unallocated memory.
    CitySize rules[]{{123,1,6,0},{123,5,12,0},{123,50,17,0}};
    std::array<Byte,0x1a8> feature{};
    bind(happinessAsset,0x19e,feature.data());
    for (unsigned i=0;i<8;++i) {
        const auto offset=0x40+40*i;
        put(feature.data(),offset,Byte{1});
        put(feature.data(),offset+8,rules);
        put(feature.data(),offset+16,rules+2);
        put(feature.data(),offset+24,rules+3);
        put(feature.data(),offset+32,float(i+1));
    }
    auto check=[&](uint16_t ordinal,int cached,float expected,uint16_t level,int index) {
        put(regionData,0x18,ordinal);
        std::array<Byte,0xb0> state{};
        put(state.data(),0x54,999.f);
        put(state.data(),0x58,uint16_t{77});
        put(state.data(),0xa4,cached);
        auto after=state;
        put(after.data(),0x54,expected);
        put(after.data(),0x58,level);
        put(after.data(),0xa4,index);
        update(state.data());
        return state==after;
    };
    for (uint16_t i=0;i<8;++i) {
        population=1;
        VERIFY(check(i,-1,4.f*(i+1),6,0));
        population=5;
        VERIFY(check(i,-1,-2.f*(i+1),12,1));
        population=1;
        VERIFY(check(i,1,-2.f*(i+1),12,1));
        population=0;
        VERIFY(check(i,1,-2.f*(i+1),12,1));
        VERIFY(check(i,2,-7.f*(i+1),17,2));
        VERIFY(check(i,-1,0.f,10,-1));
    }
    population=1;
    for (uint16_t i:std::array<uint16_t,4>{8,31,0x8000,0xffff})
        VERIFY(check(i,-1,999.f,77,-1));
    missing=true;
    VERIFY(check(8,-1,8.f,6,0));
    missing=false;
    feature[0x40]=0;
    VERIFY(check(0,1,0.f,77,1));
    feature[0x40]=1;
    // Compare each valid cached state with the original receiver, down
    // to the float bit pattern, including signed levels and negative zero.
    for (uint16_t i=0;i<8;++i) {
        const size_t offset=0x40+40*i;
        const float factor=(float(i)-3.f)*0.25f;
        put(feature.data(),offset+32,factor);
        for (size_t size=0;size<=2;++size) {
            put(feature.data(),offset+16,rules+size);
            const HappinessRules config{true,{rules,size},factor};
            for (int bad:{-2,static_cast<int>(size),INT32_MIN,INT32_MAX}) {
                for (int n:{0,1,5}) {
                    int queries=0;
                    auto restored=config.evaluate({999.f,77,bad},10,[&](uint32_t id){
                        ++queries;
                        return id==123?n:0;
                    });
                    int expected=n<1 || !size?-1:n>=5 && size==2?1:0;
                    uint16_t level=expected<0?10:expected==0?6:12;
                    VERIFY(restored && queries==static_cast<int>(size) && restored->index==expected &&
                           restored->required==level && restored->contribution==(10-level)*factor);
                }
            }
            for (int cached=-1;cached<static_cast<int>(size);++cached) {
                for (uint16_t current:std::array<uint16_t,5>{0,6,21,0xffff,0x8000}) {
                    put(rating,0x1ec,current);
                    for (int n:{-1,0,1,4,5,INT32_MAX}) {
                        population=n;
                        auto result=config.evaluate({999.f,77,cached},current,
                            [](uint32_t id){return residents(nullptr,id);});
                        VERIFY(result && check(i,cached,result->contribution,result->required,result->index));
                    }
                }
            }
        }
    }
    // An unallocated list is also a valid empty configuration.
    put(feature.data(),0x48,uintptr_t{});
    put(feature.data(),0x50,uintptr_t{});
    put(feature.data(),0x58,uintptr_t{});
    put(rating,0x1ec,uint16_t{6});
    VERIFY(check(0,-1,-0.f,6,-1));
    rules[0]={123,-2,0xffff,0};
    rules[1]={123,0,0x8000,0};
    const HappinessRules signedLevels{true,{rules,2},1.f};
    for (int n:{-3,-2,-1,0}) {
        population=n;
        const auto result=signedLevels.evaluate({999.f,77,-1},6,
            [](uint32_t id){return residents(nullptr,id);});
        VERIFY(result && check(7,-1,result->contribution,result->required,result->index));
    }
    const HappinessRules disabled{false,{},1.f};
    const auto kept=disabled.evaluate({999.f,77,1},10,[](uint32_t){return 0;});
    VERIFY(kept && kept->contribution==0.f && kept->index==1 && kept->required==77);
    put(area,0xf8,uintptr_t{});
    return 0;
}
namespace news {
using namespace nmb::region::newspaper;
const Layout* profile{};
Byte* image{};
Query vanilla{};
Property property{};
uint32_t eligible{};
const void* get(void* asset) {
    auto output=property(asset);
    Capture::observed(_ReturnAddress(),output);
    return output;
}
Byte query(void* self,int32_t guid) {
    return Capture::query(image,*profile,vanilla,self,guid,eligible);
}
int test(const nmb_test::OfflineImage& file,bool isSteam) {
    profile=isSteam?&nmb::region::newspaper::steam:&nmb::region::newspaper::ubisoft;
    image=file.base;
    struct Row {int32_t guid;uint16_t ordinal,pad;} row{200,0,0};
    static_assert(sizeof(Row)==8);
    struct Directory {Byte unused[0x160];Row* first;Row* last;};
    static Directory directory{};
    directory.first=&row;
    directory.last=&row+1;
    static Byte setup[0x100]{},manager[0x80]{},data[0x180]{};
    put(manager,0x30,setup);
    VERIFY(install(file,isSteam?0x62d5b88:0x62d08b0,manager+8));
    const auto direct=reinterpret_cast<Query>(image+profile->query);
    VERIFY(!direct(nullptr,200));
    VERIFY(install(file,profile->manager,&directory));
    bind(paper,0x1df,data);
    VERIFY(MH_Initialize()==MH_OK);
    VERIFY(MH_CreateHook(image+profile->property,reinterpret_cast<void*>(get),
        reinterpret_cast<void**>(&property))==MH_OK);
    VERIFY(MH_CreateHook(image+profile->query,reinterpret_cast<void*>(query),
        reinterpret_cast<void**>(&vanilla))==MH_OK);
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    auto active=reinterpret_cast<Query>(image+profile->query);
    for(unsigned i=0;i<65536;++i) {
        row.ordinal=static_cast<uint16_t>(i);
        put(data,0x178,UINT32_MAX);
        eligible=0xffffff00u;
        VERIFY(vanilla(nullptr,200)==Byte(i<8));
        VERIFY(active(nullptr,200)==Byte(i<32));
        if (i>=32) continue;
        VERIFY(!active(nullptr,199) && !active(nullptr,201));
        eligible=~(uint32_t{1}<<i);
        VERIFY(active(nullptr,200)==Byte(i<8));
        eligible=uint32_t{1}<<i;
        VERIFY(active(nullptr,200));
        eligible=0;
        VERIFY(active(nullptr,200)==Byte(i<8));
        eligible=0xffffff00u;
        put(data,0x178,~(uint32_t{1}<<i));
        VERIFY(!active(nullptr,200));
        put(data,0x178,uint32_t{1}<<i);
        VERIFY(active(nullptr,200));
        setup[0x93]=1;
        VERIFY(!active(nullptr,200));
        setup[0x93]=0;
        missingPaper=true;
        VERIFY(!active(nullptr,200));
        missingPaper=false;
        put(paper,8,uint16_t{1});
        VERIFY(!active(nullptr,200));
        put(paper,8,uint16_t{0x1df});
    }
    row.ordinal=31;
    eligible=1u<<31;
    put(data,0x178,eligible);
    // An inner query can see an enabled property without authorizing
    // an outer query which never reached its own property getter.
    auto nested=[](void*,int32_t guid)->Byte {
        Capture::observed(image+profile->afterProperty+1,data);
        return query(nullptr,guid)?0:2;
    };
    VERIFY(!Capture::query(image,*profile,nested,nullptr,200,eligible));
    auto previous=[](void*,int32_t)->Byte {
        Capture::observed(image+profile->afterProperty,data);
        return 0;
    };
    VERIFY(Capture::query(image,*profile,previous,nullptr,200,eligible));
    // Swap only the synthetic global during the simulated query.
    DWORD prior{},ignored{};
    auto* cell=image+profile->manager;
    VERIFY(VirtualProtect(cell,sizeof(void*),PAGE_READWRITE,&prior));
    auto swapped=[](void*,int32_t)->Byte {
        Capture::observed(image+profile->afterProperty,data);
        put(image,profile->manager,uintptr_t{});
        return 0;
    };
    VERIFY(!Capture::query(image,*profile,swapped,nullptr,200,eligible));
    VERIFY(!active(nullptr,200));
    put(image,profile->manager,&directory);
    VERIFY(VirtualProtect(cell,sizeof(void*),prior,&ignored));
    VERIFY(active(nullptr,200));
    directory.first=directory.last=nullptr;
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    return 0;
}
}
struct AssetRange { Byte** first; Byte** last; };
AssetRange buildings{};
AssetRange* byType(void*,uint32_t key) {return key==0x12d?&buildings:nullptr;}
int buildingMasks(const nmb_test::OfflineImage& file,bool steam,Byte* regionData,bool expanded) {
    auto member=reinterpret_cast<Byte(*)(uint32_t)>(file.base+(steam?0xee1560:0xeddbc0));
    auto select=reinterpret_cast<uint32_t(*)()>(file.base+(steam?0x1006030:0x1002690));
    Byte building[0x158]{},type[0x40]{},standard[0x20]{};
    Byte* entries[]{nullptr,buildingAsset};
    buildings={entries,entries+2};
    bind(buildingAsset,0x114,building);
    put(buildingAsset,10,uint16_t{0x12c});
    put(buildingAsset,12,uint16_t{3});
    put(buildingAsset,0x18,type);
    put(buildingAsset,0x20,standard);
    put(buildingAsset,0x28,uint64_t{3});
    put(standard,0x10,333u);
    put(type,0x30,1u);
    for (unsigned raw=0;raw<65536;++raw) {
        put(regionData,0x18,static_cast<uint16_t>(raw));
        put(building,0x70,UINT32_MAX);
        const bool valid=raw<(expanded?32u:8u);
        VERIFY(member(333)==static_cast<Byte>(valid) && select()==(valid?333u:0u));
        if (raw>=32) continue;
        put(building,0x70,~(uint32_t{1}<<raw));
        VERIFY(!member(333) && select()==0);
        put(building,0x70,uint32_t{1}<<raw);
        VERIFY(select()==(valid?333u:0u));
        put(type,0x30,2u);
        VERIFY(member(333)==static_cast<Byte>(valid) && select()==0);
        put(type,0x30,1u);
        VERIFY(!member(444));
    }
    for (auto ord:{uint16_t{1},uint16_t{31}}) {
        put(regionData,0x18,ord);
        put(building,0x70,uint32_t{1}<<ord);
        missing=true;
        VERIFY(!member(333) && select()==0);
        missing=false;
        VERIFY(member(333)==Byte(expanded || ord==1));
    }
    buildings={};
    memset(buildingAsset,0,sizeof buildingAsset);
    return 0;
}
#include "region_replacements.inl"
#include "region_filters.inl"
int run(const nmb_test::OfflineImage& file,bool steam,bool expanded=false) {
    if (expanded) {
        nmb::HookRegistry registry;
        replacement_test::MemberBounds member(file.base,steam);
        replacement_test::FilterBounds filters(file.base,steam);
        replacement_test::WorkforceBounds work(file.base,steam);
        VERIFY(member.reserve(registry) && filters.reserve(registry) && work.reserve(registry));
        using Call=nmb::region::bounds::WalkCall;
        auto* cell=testWindow<Call::Target>(file.base);
        VERIFY(cell);
        reward_regions::native=reinterpret_cast<Call::Target>(file.base+(steam?0x2025c90:0x20222e0));
        *cell=reward_regions::walk;
        DWORD old{};
        VERIFY(VirtualProtect(cell,sizeof *cell,PAGE_READONLY,&old));
        reward_regions::Plan rewards(file.base,steam,{cell,reward_regions::walk});
        VERIFY(rewards.reserve(registry));
        nmb::region::bounds::Plan plan(file.base,steam);
        VERIFY(MH_Initialize()==MH_OK && plan.reserve(registry));
        VERIFY(plan.install(registry)==MH_OK && member.install(registry)==MH_OK &&
               member.matches(32) && filters.install(registry)==MH_OK && filters.matches(32) &&
               work.install(registry)==MH_OK && work.matches(32) &&
               rewards.install(registry)==MH_OK && rewards.matches(32) &&
               MH_Uninitialize()==MH_OK);
    }
    auto tls=*reinterpret_cast<uintptr_t*>(__readgsqword(0x58));
    auto start=reinterpret_cast<uintptr_t>(storage);
    VERIFY(tls+0x1568>=start && tls+0x15b0<=start+sizeof storage);
    auto clear=[&] {
        for (auto offset:{0x1568,0x1580,0x15a8}) {
            uintptr_t value{};
            memcpy(&value,storage+(tls+offset-start),8);
            if (value) return false;
        }
        return true;
    };
    VERIFY(clear());
    VERIFY(filter_test::check(file.base,steam,expanded)==0);
    VERIFY(priority_test::check(file.base,steam)==0);
    VERIFY(defense_test::check(file.base,steam)==0);
    VERIFY(workforce_test::check(file.base,steam,expanded)==0);
    VERIFY(inheritance(file,steam)==0);
    uintptr_t guard{};
    memcpy(&guard,file.base+(steam?0x62bc230:0x62b6f50),8);
    VERIFY(!guard);
    void* methods[6]{},*contextTable[4]{},*managerTable[62]{};
    methods[3]=reinterpret_cast<void*>(&lookup);
    methods[5]=reinterpret_cast<void*>(&byType);
    contextTable[3]=reinterpret_cast<void*>(&inactive);
    managerTable[61]=reinterpret_cast<void*>(&sessionId);
    auto table=methods;
    Byte meta[0x350]{},context[0x3f0]{},manager[0x158]{},area[0x100]{},rating[0x200]{};
    Byte sessionData[32]{},regionData[0x1240]{},visitor[16]{};
    bind(session,0x2c0,sessionData);
    bind(regionAsset,0x2bf,regionData);
    put(sessionData,0x10,222u);
    put(visitor,8,uint16_t{129});
    put(meta,0x50,context);
    put(context,0,contextTable);
    put(context,0x18,meta);
    put(context,0x20,4u);
    put(context,0x208,manager);
    put(manager,0,managerTable);
    struct Row {uint16_t areaId,pad; uint32_t unused; Byte* object;} row{129,0,0,area};
    put(manager,0x58,&row);
    put(manager,0x60,&row+1);
    // The generator finds the area owner via the map at manager+50,
    // separately from the specialist selector's list above.
    alignas(8) Byte areaNode[0x68]{},sentinel[0x18]{};
    Byte* bucket[]{areaNode,areaNode};
    put(areaNode,0x10,row.areaId);
    put(areaNode,0x18+0x4e,uint16_t{17});
    put(manager,0x50+0xd8,sentinel);
    put(manager,0x50+0xe8,bucket);
    auto ownerArea=reinterpret_cast<Byte*(*)(Byte*,uint16_t)>(file.base+(steam?0xafdf50:0xafa5b0));
    VERIFY(ownerArea(manager+0x50,129)==areaNode+0x18 && !ownerArea(manager+0x50,130));
    put(area,0x58,rating);
    VERIFY(install(file,steam?0x62da330:0x62d5060,&table));
    VERIFY(install(file,steam?0x62bc260:0x62b6f80,meta+8));
    VERIFY(map_test::run(file,steam,sessionData,regionData)==0);
    VERIFY(child_test::run(file,steam,methods)==0);
    VERIFY(defense_test::factory(file,steam,methods)==0);
    VERIFY(priority_test::producer(file,steam,methods)==0);
    VERIFY(priority_test::filters(file,steam,methods)==0);
    VERIFY(priority_test::lists(file.base,steam,methods)==0);
    auto select=reinterpret_cast<uint32_t(*)(void*)>(file.base+(steam?0x1008dc0:0x1005420));
    std::array<Byte,0x300> stock{};
    for (size_t i=0;i<4;++i) put(stock.data(),0x2b8+4*i,0xdead0000u+uint32_t(i));
    std::array<std::vector<SpecialistPool>,32> source;
    std::array<SpecialistLists::List,33> lists{};
    for (unsigned i=0;i<32;++i) {
        auto& v=source[i];
        if (i!=9) {
            for (uint16_t j=0;j<22;++j) v.push_back({j,0xaaaa,1000*i+j});
            v.push_back({0,0,99999});
        }
        lists[i]=v;
        if (i<8) put(stock.data(),0x1f8+24*i,PoolHeader{v.data(),v.data()+v.size(),v.data()+v.size()});
    }
    const auto original=stock;
    const auto input=std::span(lists);
    const SpecialistLists shortLists(input.first(7)),full(input.first(32)),
        nine(input.first(9)),longLists(input);
    VERIFY(!shortLists.forSelector() && !longLists.forSelector());
    VERIFY(nine.forSelector() && full.forSelector());
    // Poison live source rows before releasing anything. Borrowed rows
    // would otherwise still appear correct if the heap were not reused.
    for (size_t i=8;i<32;++i) for (auto& r:source[i]) r.guid=0xdeadbeef;
    auto snapshot=[](const SpecialistLists& owner,size_t count) {
        std::array<PoolHeader,32> headers{};
        memcpy(headers.data(),static_cast<const Byte*>(owner.forSelector())+0x1f8,
            count*sizeof(PoolHeader));
        return headers;
    };
    const auto fullHeaders=snapshot(full,32),nineHeaders=snapshot(nine,9);
    auto unchanged=[&](const SpecialistLists& owner,const auto& headers,size_t count) {
        const auto now=snapshot(owner,count);
        if (memcmp(now.data(),headers.data(),sizeof now)) return false;
        for (unsigned i=0;i<count;++i) {
            const auto& h=now[i];
            if (i==9) {
                if (h.first || h.last || h.limit) return false;
                continue;
            }
            if (!h.first || h.last!=h.first+23 || h.limit!=h.last) return false;
            for (unsigned j=0;j<23;++j) {
                const auto& row=h.first[j];
                if (row.level!=(j==22?0:j) || row.padding!=(j==22?0:0xaaaa) ||
                    row.guid!=(j==22?99999:1000*i+j)) return false;
            }
        }
        return true;
    };
    auto check=[&](const void* prop,uint16_t i,uint16_t j,uint32_t expected) {
        if (!prop) return false;
        bind(tourism,0x1b8,prop);
        put(regionData,0x18,i);
        put(rating,0x1ec,j);
        const auto result=select(visitor);
        return clear() && stock==original && result==expected &&
            unchanged(full,fullHeaders,32) && unchanged(nine,nineHeaders,9);
    };
    for (uint16_t i=0;i<32;++i) {
        for (uint16_t j=0;j<=22;++j) {
            const auto expected=(i==9 || j==22)?0u:1000u*i+j;
            if (i<8) VERIFY(check(stock.data(),i,j,expected));
            if (i<9) VERIFY(check(nine.forSelector(),i,j,expected));
            VERIFY(check(full.forSelector(),i,j,expected));
        }
    }
    for (size_t i=0;i<8;++i) for (auto& r:source[i]) r.guid=0xdeadbeef;
    VERIFY(unchanged(full,fullHeaders,32) && unchanged(nine,nineHeaders,9));
    // Exercise every possible late WORD in the original addressing
    // instruction, including the two extremes of the signed domain.
    bind(tourism,0x1b8,nine.forSelector());
    put(rating,0x1ec,uint16_t{1});
    for (unsigned raw=9;raw<65536;++raw) {
        put(regionData,0x18,static_cast<uint16_t>(raw));
        VERIFY(select(visitor)==0 && clear());
    }
    VERIFY(unchanged(nine,nineHeaders,9) && stock==original);
    missing=true;
    VERIFY(check(nine.forSelector(),8,2,0));
    missing=false;
    put(area,0x58,uintptr_t{});
    VERIFY(check(nine.forSelector(),8,2,0));
    put(area,0x58,rating);
    put(visitor,8,uint16_t{65});
    VERIFY(check(nine.forSelector(),8,2,0));
    put(visitor,8,uint16_t{});
    VERIFY(check(nine.forSelector(),8,2,0));
    put(visitor,8,uint16_t{129});
    auto route=[&](SpecialistCatalog& catalog,Byte* property,Byte* copy) {
        using Selection=SpecialistSelection;
        const auto sites=steam?Selection::steam:Selection::ubisoft;
        auto get=reinterpret_cast<const void*(*)(void*)>(file.base+sites.getter);
        VERIFY(reinterpret_cast<void*>(select)==file.base+sites.selector);
        bind(tourism,0x1b8,copy);
        routing=true;
        put(regionData,0x18,uint16_t{8});
        put(rating,0x1ec,uint16_t{7});
        auto invoke=[&]{return select(visitor);};
        // A direct getter from an unrelated PC must return the actual property.
        VERIFY(get(tourism)==copy && invoke()==0 && clear());
        VERIFY(Selection::select(nullptr,invoke)==0 && clear());
        VERIFY(Selection::select(&catalog,invoke)==4100 && clear());
        put(regionData,0x18,uint16_t{7});
        put(rating,0x1ec,uint16_t{6});
        VERIFY(Selection::select(&catalog,invoke)==5000 && clear());
        put(regionData,0x18,uint16_t{0x8000});
        VERIFY(Selection::select(&catalog,invoke)==0 && clear());
        put(regionData,0x18,uint16_t{8});
        VERIFY(Selection::select(&catalog,[&]{
            if (get(tourism)!=copy || Selection::select(nullptr,invoke)!=0 ||
                Selection::select(&catalog,invoke)!=4000) return 0u;
            return invoke();
        })==4000 && clear());
        VERIFY(Selection::select(&catalog,[&]{invoke();return invoke();})==0 && clear());
        // Retire while the selector still holds its own list pointer in RSI.
        retiringTarget=copy;
        retiring=&catalog;
        duringRegion=+[]{retiring->retire(retiringTarget);};
        auto lost=Selection::select(&catalog,invoke);
        duringRegion=nullptr;
        retiring=nullptr;
        VERIFY(!lost && !catalog.pin(copy) && clear());
        VERIFY(!Selection::select(&catalog,invoke) && clear());
        // Model reusing the address for another copy of the same source.
        auto reuse=[&]{return catalog.clone(property,nullptr,[&](Byte*,void*){return copy;});};
        VERIFY(reuse()==copy && catalog.pin(property)==catalog.pin(copy));
        auto stale=Selection::select(&catalog,[&]{
            auto value=invoke();
            catalog.retire(copy);
            reuse();
            SetLastError(7711);
            return value;
        });
        VERIFY(GetLastError()==7711 && !stale && clear());
        VERIFY(Selection::select(&catalog,invoke)==4000 && clear());
        routing=false;
        return 0;
    };
    VERIFY(items(file,steam,expanded,context,regionData,check,route)==0);
    put(visitor,8,uint16_t{});
    // Seed only the reserved test TLS range verified above.
    put(storage,tls+0x1568-start,meta);
    put(storage,tls+0x1580-start,context);
    put(storage,tls+0x15a8-start,area);
    VERIFY(buildingMasks(file,steam,regionData,expanded)==0);
    VERIFY(replacement_test::run(file,steam,regionData,context,expanded)==0);
    const int result=happiness(file,steam,area,rating,regionData);
    for (auto off:{0x1568,0x1580,0x15a8}) put(storage,tls+off-start,uintptr_t{});
    VERIFY(clear() && result==0);
    VERIFY(news::test(file,steam)==0);
    return 0;
}
}
