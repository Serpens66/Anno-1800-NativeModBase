extern "C" void AllocationAggregate(void*,void*,const void*);
extern "C" void AllocationAggregateExit();
extern "C" uint32_t AllocationCandidate(void*,const void*,const void*,uint32_t);

namespace rewards {
using namespace nmb::item_allocation;
using pool_test::put;
struct Upgrade { Byte* property; const Weights* rows; };
unsigned calls{};
const Byte* getter(const Upgrade* asset) {
    RewardWeights::collect(_ReturnAddress(),asset->property,[&](const Byte* p) {
        if (p!=asset->property) std::abort();
        ++calls;
        return asset->rows;
    });
    return asset->property;
}
int run(Byte* image,bool steamBuild,Byte* bell,const Weights& isolated,Byte* other,const Weights& weights,
        Byte* increasing,const Weights& distinct) {
    auto code=image+(steamBuild?0x39a0:0);
    VERIFY(MH_Initialize()==MH_OK);
    auto hook=[](Byte* address,auto target) {
        return MH_CreateHook(address,reinterpret_cast<void*>(target),nullptr)==MH_OK;
    };
    VERIFY(hook(image+(steamBuild?0x202d790:0x2029de0),getter));
    VERIFY(hook(code+0xf69781,AllocationAggregateExit));
    VERIFY(hook(code+0xf69231,AllocationWeightResult));
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    alignas(8) Byte context[0x128]{},independent[0x128]{},item[0x58]{};
    memset(context+0x110,0xa5,24);
    put(context,0x40,99u);
    for (unsigned i=1;i<7;++i) put(bell,0x1c+4*i,i*13);
    put(bell,0x38,0xfffffffdu);
    put(bell,0xe4,0x80000001u);
    Upgrade a{bell,&isolated},b{other,&weights},missing{},stock{other,nullptr};
    Upgrade* entries[]{&a,nullptr,&missing,&b,&a,&stock};
    Upgrade** list[]{entries,entries+6};
    auto adjust=[&](int allocation,int rarity,const Byte* request) {
        put(item,0x10,int16_t(allocation));
        put(item,0x18,int16_t(rarity));
        return RewardWeights::adjustment(request,item);
    };
    {
        RewardWeights frame(image,steamBuild,context);
        calls=0;
        for (auto rva:{0xf6968b,0xf69698,0xf696a6,0xf696b4})
            RewardWeights::collect(code+rva,bell,[&](const Byte*) {++calls;return &isolated;});
        AllocationAggregate(code+0xf69717,context,list);
        VERIFY(calls==4 && field<uint32_t>(context,0x60)==uint32_t(-6));
        for (unsigned i=0;i<7;++i) VERIFY(field<uint32_t>(context,0x44+4*i)==i*26);
        for (int i=0;i<43;++i)
            VERIFY(field<uint32_t>(context,0x64+4*i)==2u*(201+i)+(i==42?2u:0u));
        for (int i=-1;i<43;++i) for (int rarity=-1;rarity<8;++rarity) {
            auto expected=adjust(i,rarity,context);
            VERIFY(AllocationCandidate(code+0xf6921b,context,item,UINT32_MAX)==UINT32_MAX+expected);
        }
        for (int i=43;i<64;++i) {
            VERIFY(adjust(i,7,context)==uint32_t(i==63?-27:45));
            VERIFY(!adjust(i,7,independent));
        }
        for (int i:{-32768,-2,64,32767}) VERIFY(adjust(i,7,context)==uint32_t(-6));
        {
            RewardWeights nested(image,steamBuild,independent);
            VERIFY(adjust(63,0,context)==uint32_t(-21) && !adjust(63,0,independent));
        }
        VERIFY(adjust(63,0,context)==uint32_t(-21));
    }
    VERIFY(!adjust(63,0,context));
    {
        RewardWeights next(image,steamBuild,context);
        VERIFY(!adjust(63,0,context));
        memset(context+0x44,0,0xcc);
        Upgrade c{increasing,&distinct};
        entries[0]=&c;
        list[1]=entries+1;
        AllocationAggregate(code+0xf69717,context,list);
        for (int i=43;i<64;++i) VERIFY(adjust(i,0,context)==unsigned(i+1));
    }
    for (unsigned i=0x110;i<sizeof context;++i) VERIFY(context[i]==0xa5);
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    return 0;
}

namespace diving {
using D=DivingRewards;
D::Generate generate{};
D::Notify notify{};
D::Getter original{};
Byte* base{};
bool isSteam{};
Catalog<Weights>* catalog{};
Byte *configuration{},*recipient{},*equipmentList{};
unsigned observations{},notifications{},removed{},awarded{};
uint32_t results[8]{},amounts[8]{};
bool invalid{};

void produce(uint32_t guid,const Byte* bell,const Byte* list,Byte* owner) {
    D frame(base,isSteam,owner,catalog);
    generate(guid,bell,list,owner);
}
void changed(Byte* owner,Byte a,Byte b) {
    auto caller=_ReturnAddress();
    notify(owner,a,b);
    ++notifications;
    D::notified(caller,owner);
}
const Byte* readUpgrade(const Byte* asset) {
    auto caller=_ReturnAddress();
    auto property=original(asset);
    if (D::equipment(caller,property)) ++observations;
    return property;
}
Byte* config(const Byte* asset) {
    return asset==pool_test::visitor_rewards::pools[3].asset?configuration:nullptr;
}
void take(void*,uint32_t,Byte) { ++removed; }
void award(Byte* owner,uint32_t guid,uint32_t count,uint32_t limit) {
    if (owner!=recipient || !count || limit!=UINT32_MAX || awarded>=8) {invalid=true;return;}
    amounts[awarded]=count;
    results[awarded++]=guid;
    // The test changes the equipment list only between completed rows.
    if (awarded==1) put(equipmentList,8,field<Byte*>(equipmentList,0));
}
// The session map and item instances are fixture storage. Leave both
// inventory transitions, slot selection and handle resolution to Anno.
namespace inventory_test {
namespace heap=pool_test::child_test;
namespace visitor=pool_test::visitor_rewards;
constexpr uint64_t oldId=(uint64_t{1}<<58)+11,newId=oldId+1;
struct Instance { void** table; uint64_t id; uint32_t guid; uint32_t state{}; uint64_t value{}; };
struct Link {Link* next; Link* previous; uint64_t key; Instance* value;};
#include "item_allocation_overflow.inl"
#include "item_allocation_archive.inl"
uint32_t guid(Instance* item) { return item->guid; }
unsigned created{},consumed{},disposed{};
uint32_t expectedGuid{};
bool bad{};
Byte* create(Byte*,Byte* vector,uint32_t key,uint32_t amount,uint32_t flags) {
    ++created;
    if (key!=expectedGuid || amount!=1 || flags) bad=true;
    auto first=heap::acquire(16);
    put(first,0,newId);
    put(first,8,key);
    memset(vector,0,0x28);
    put(vector,8,first);
    put(vector,16,first+16);
    put(vector,24,first+16);
    return vector;
}
Byte consume(Byte* vector,const Byte* selected) {
    ++consumed;
    auto first=field<Byte*>(vector,8);
    if (field<Byte*>(vector,16)!=first+16 || memcmp(first,selected,12)) bad=true;
    put(vector,16,first);
    return 1;
}
void dispose(Byte*,Instance* item) {
    if (overflow::active) {
        if (item->id!=newId || item->guid!=expectedGuid ||
            _ReturnAddress()!=overflow::disposalPC) overflow::invalid=true;
        ++overflow::destroyed;
        return;
    }
    ++disposed;
    if (item->id!=oldId || item->guid!=231) bad=true;
}
void event(Byte*,uint32_t key) {if (key!=(overflow::active?expectedGuid:231u)) bad=true;}
void update(Byte*,uint32_t key,Byte removing) {
    if (overflow::active) ++overflow::removed;
    if (key!=(overflow::active?expectedGuid:231u) || !removing) bad=true;
}

int run(Byte* image,bool steamBuild,Byte* session,Byte* meta,Byte* random,Byte* container,
        Byte* owner,Byte* object,Byte* source,Byte* bell,Byte* list,Byte** entries,
        const std::array<Parsed,64>& parsed,Byte* candidate,Byte* property,int& baseWeight) {
    auto hook=[&](size_t rva,auto target) {
        return MH_CreateHook(image+rva,reinterpret_cast<void*>(target),nullptr)==MH_OK;
    };
    VERIFY(MH_RemoveHook(image+(steamBuild?0x2eca60:0x2e9770))==MH_OK);
    VERIFY(MH_RemoveHook(image+(steamBuild?0x105b810:0x1057e70))==MH_OK);
    VERIFY(hook(steamBuild?0x43f72a0:0x43f39c0,region_xml_test::parties::allocateWords));
    VERIFY(hook(steamBuild?0x43f7284:0x43f39a4,heap::alignedFree));
    VERIFY(hook(0x51370,+[](Byte c)->Byte {return c>='A' && c<='Z'?Byte(c+32):c;}));
    VERIFY(hook(steamBuild?0xae19a0:0xade000,overflow::validOwner));
    VERIFY(MH_CreateHook(image+(steamBuild?0x10536e0:0x104fd40),
        reinterpret_cast<void*>(overflow::unequip),reinterpret_cast<void**>(&overflow::originalUnequip))==MH_OK);
    VERIFY(hook(steamBuild?0x2e9f20:0x2e6c30,overflow::limit));
    VERIFY(hook(steamBuild?0x2eb8b0:0x2e85c0,overflow::announce));
    VERIFY(hook(steamBuild?0x2339580:0x2335bd0,inspectAsset));
    VERIFY(hook(steamBuild?0x8aac30:0x8a72e0,recreate));
    VERIFY(hook(steamBuild?0x8ab040:0x8a76f0,create));
    VERIFY(hook(steamBuild?0x2f1050:0x2edd60,consume));
    VERIFY(hook(steamBuild?0x8ab670:0x8a7d20,dispose));
    VERIFY(hook(steamBuild?0x2eff10:0x2ecc20,event));
    VERIFY(hook(steamBuild?0x2ed3a0:0x2ea0b0,update));
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    void* vtable[]{nullptr,reinterpret_cast<void*>(&guid)};
    Instance originalItem{vtable,oldId,231},reward{vtable,newId,190615};
    Link head{},first{nullptr,&head,oldId,&originalItem},last{&head,&first,newId,&reward};
    first.next=&last;
    Link* bucket[]{&first,&last};
    Byte registry[0x130]{},socket[0x90]{};
    put(registry,0xf0,&head);
    put(registry,0x100,bucket);
    put(session,0x260,registry);
    put(container,0x3c,192729u);
    put(object,0x2e,uint16_t(0x4000));
    pool_test::bind(visitor::pools[4].asset,0x2e4,socket);
    auto tls=*reinterpret_cast<uintptr_t*>(__readgsqword(0x58));
    auto start=reinterpret_cast<uintptr_t>(pool_test::storage);
    VERIFY(tls+0x1568>=start && !field<uintptr_t>(pool_test::storage,tls+0x1568-start));
    put(pool_test::storage,tls+0x1568-start,meta);
    auto lookup=reinterpret_cast<Instance*(*)(const uint64_t*)>(image+(steamBuild?0x2e5820:0x2e2530));
    VERIFY(lookup(&oldId)==&originalItem && lookup(&newId)==&reward);
    auto invoke=reinterpret_cast<D::Generate>(image+D::profile(steamBuild).generate);
    // The first slot looks empty but its +20 or +32 blocks insertion.
    // The third slot is outside the active range and guards the end.
    auto blocked=source;
    source+=0x38;
    put(container,8,source+0x38);
    memset(source+0x38,0xa5,0x38);
    std::array<Byte,0x38> guard{};
    guard.fill(0xa5);
    // Final pass retires the XML contribution. The extra item then has
    // zero total weight and the other leaf (stock 42) must be delivered.
    for (unsigned trial=42;trial<=64;++trial) {
        const bool retired=trial==64;
        if (retired) catalog->retire(property);
        const auto i=retired?63u:trial;
        baseWeight=i==42?1:0;
        reward.guid=expectedGuid=retired?190617u:190615u;
        auto allocation=retired?42u:i;
        for (bool allowed:{false,true}) {
            created=consumed=disposed=0;
            std::array<Byte,0x38> locked{};
            locked[trial%2?0x32:0x20]=1;
            memcpy(blocked,locked.data(),locked.size());
            memcpy(candidate,parsed[i].item,sizeof parsed[i].item);
            put(candidate,0x18,uint16_t(0));
            put(candidate,0x1e,uint16_t(0));
            candidate[0x39]=0;
            memcpy(socket,parsed[allowed?allocation:(allocation==42?43:42)].socket,sizeof socket);
            memset(source,0,0x38);
            put(source,0,uint64_t(0x76543210));
            put(source,8,231u);
            put(source,0x10,oldId);
            put(source,0x18,231u);
            put(source,0x20,UINT64_MAX);
            put(source,0x28,UINT64_MAX);
            put(source,0x30,uint16_t(55));
            source[0x32]=1;
            put(list,8,entries+3);
            memset(random,0,0x90);
            put(random,0,1u);
            put(random,4,2u);
            invoke(192728,bell,list,owner);
            VERIFY(!memcmp(blocked,locked.data(),locked.size()) &&
                   !memcmp(source+0x38,guard.data(),guard.size()));
            VERIFY(!bad && disposed==1 && created==1 && consumed==unsigned(allowed));
            VERIFY(field<uint64_t>(source,0)==0x76543210 && field<uint32_t>(source,8)==(allowed?expectedGuid:0u));
            VERIFY(field<uint64_t>(source,0x10)==(allowed?newId:0) &&
                   field<uint32_t>(source,0x18)==(allowed?expectedGuid:0u));
            VERIFY(!field<uint64_t>(source,0x20) && !field<uint64_t>(source,0x28) &&
                   !field<uint16_t>(source,0x30) && !source[0x32]);
            VERIFY(field<Byte*>(pool_test::storage,tls+0x1568-start)==meta &&
                   field<Byte*>(pool_test::storage,tls+0x1580-start)==session);
            VERIFY(field<uint32_t>(random,0x4c)==(retired?0u:1u));
            VERIFY(!roundTrip(image,steamBuild,blocked,allowed?&reward:nullptr,&originalItem,socket) && !bad);
            VERIFY(heap::intact() && heap::issued==heap::released);
        }
    }
    put(pool_test::storage,tls+0x1568-start,uintptr_t{});
    put(session,0x260,uintptr_t{});
    visitor::pools[4]={};
    return 0;
}
}
int run(Byte* image,bool steamBuild,Byte* random,Catalog<Weights>& pass,Byte* property,
        Byte* session,Byte* meta,const std::array<Parsed,64>& parsed,Byte* candidate,int& baseWeight) {
    namespace visitor=pool_test::visitor_rewards;
    namespace heap=pool_test::child_test;
    auto site=D::profile(steamBuild);
    auto stop=image+(steamBuild?0xf6d121:0xf69781);
    VERIFY(MH_RemoveHook(stop)==MH_OK && MH_RemoveHook(image+site.getter)==MH_OK);
    auto hook=[&](size_t rva,auto target,void** trampoline=nullptr) {
        return MH_CreateHook(image+rva,reinterpret_cast<void*>(target),trampoline)==MH_OK;
    };
    base=image;
    isSteam=steamBuild;
    catalog=&pass;
    VERIFY(hook(site.generate,produce,reinterpret_cast<void**>(&generate)));
    VERIFY(hook(site.notify,changed,reinterpret_cast<void**>(&notify)));
    VERIFY(hook(site.getter,readUpgrade,reinterpret_cast<void**>(&original)));
    VERIFY(hook(steamBuild?0x2028990:0x2024fe0,config));
    VERIFY(hook(steamBuild?0x2eca60:0x2e9770,take));
    VERIFY(hook(steamBuild?0x105b810:0x1057e70,award));
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    auto invoke=reinterpret_cast<D::Generate>(image+site.generate);
    Byte rules[0x30]{},bell[0x20]{},owner[0x20]{},object[0x60]{},asset[0x50]{},empty[0x50]{};
    Byte source[0x38*3]{},inventory[0x80]{},list[0x18]{};
    uint32_t rows[][2]{{231,193231},{232,193231}};
    configuration=rules;
    recipient=owner;
    equipmentList=list;
    put(rules,0x10,rows);
    put(rules,0x18,rows+2);
    put(rules,0x20,rows+2);
    put(bell,0x10,1u);
    put(owner,8,object);
    put(owner,0x10,inventory);
    put(inventory,0,source);
    put(inventory,8,source+sizeof source);
    put(inventory,16,source+sizeof source);
    put(source,8,231u);
    put(source,0x38+8,231u);
    put(source,0x70+8,232u);
    pool_test::bind(asset,0x335,property);
    pool_test::bind(empty,0x2e1,property);
    Byte* entries[]{asset,empty,asset};
    put(list,0,entries);
    put(list,8,entries+3);
    put(list,16,entries+3);
    auto read=reinterpret_cast<D::Getter>(image+site.getter);
    VERIFY(read(asset)==property && !read(empty) && !observations);
    memset(random,0,0x90);
    put(random,0,1u);
    put(random,4,2u);
    invoke(192728,bell,nullptr,owner);
    VERIFY(!notifications && !awarded && !observations);
    invoke(192728,bell,list,owner);
    VERIFY(!invalid && notifications==2 && removed==3 && observations==2 && awarded==2);
    VERIFY(results[0]==190615 && amounts[0]==2 && results[1]==190617 && amounts[1]==1);
    VERIFY(field<uint32_t>(random,0x4c)==2 && heap::intact() && heap::issued==heap::released);
    // A single draw on either side of 128:1 distinguishes two copies
    // of the same XML weight from one, or from the four earlier PCs.
    put(rules,0x18,rows+1);
    put(inventory,8,source+0x38);
    auto single=[&](uint32_t roll,uint32_t expected,unsigned advances) {
        awarded=notifications=observations=removed=0;
        put(list,8,entries+3);
        memset(random,0,0x90);
        put(random,0,1u);
        put(random,4,2u);
        put(random,8,std::rotr(roll,9));
        invoke(192728,bell,list,owner);
        return !invalid && awarded==1 && notifications==1 && observations==2 && removed==1 &&
            results[0]==expected && amounts[0]==1 && field<uint32_t>(random,0x4c)==advances &&
            heap::intact() && heap::issued==heap::released;
    };
    constexpr auto split=uint32_t(((uint64_t{128}<<32)+128)/129);
    VERIFY(single(split-1,190615,1) && single(split,190617,1));
    Catalog<Weights> absent(nullptr);
    catalog=&absent;
    VERIFY(single(0,190617,0));
    catalog=&pass;
    VERIFY(inventory_test::run(image,steamBuild,session,meta,random,inventory,owner,object,
        source,bell,list,entries,parsed,candidate,property,baseWeight)==0);
    // With no matching source left there must be no delivery.
    inventory_test::created=0;
    invoke(192728,bell,list,owner);
    VERIFY(!invalid && !inventory_test::bad && !inventory_test::created);
    configuration=recipient=equipmentList=nullptr;
    catalog=nullptr;
    return 0;
}
}

template<class Seed,class Node>
int draw(Byte* image,bool steamBuild,Seed seed,Byte* bell,const Weights& isolated,
         Byte* increasing,const Weights& distinct,const std::array<Parsed,64>& parsed,
         bool joint,Byte* reader,Node& root,Catalog<Weights>& pass,Byte* equipped) {
    namespace regional=pool_test::reward_regions;
    namespace visitor=pool_test::visitor_rewards;
    namespace heap=pool_test::child_test;
    auto resolve=image+(steamBuild?0xf6c530:0xf68b90);
    auto slot=testWindow<CandidatePlan::Target>(image);
    VERIFY(slot);
    *slot=RewardWeights::adjustment;
    CandidatePlan plan(image,steamBuild,slot),wrong(image,!steamBuild,slot);
    VERIFY(!plan.ready());
    DWORD old{};
    VERIFY(VirtualProtect(slot,sizeof *slot,PAGE_READONLY,&old));
    VERIFY(plan.ready() && !wrong.ready());
    nmb::HookRegistry registry,conflict;
    conflict.reserve(resolve,0,5);
    VERIFY(!plan.reserve(conflict) && MH_Initialize()==MH_OK);
    if (joint) {
        auto& routes=regional::routes.emplace(image,steamBuild,pool_test::resolvePool,regional::nativeResolve,
            regional::get,regional::original,regional::guardRegion,regional::nativeRegion);
        VERIFY(!routes.prepare(conflict) && routes.prepare(registry) && registry.hooks().size()==3);
        VERIFY(!routes.attachAdjustment(conflict,image,steamBuild,*slot) &&
               !routes.attachAdjustment(registry,image,!steamBuild,*slot) &&
               routes.attachAdjustment(registry,image,steamBuild,*slot) &&
               !routes.attachAdjustment(registry,image,steamBuild,*slot));
        VERIFY(!plan.reserve(registry) && routes.installAdjustment(registry)==MH_ERROR_UNSUPPORTED_FUNCTION);
        VERIFY(registry.create_all([](const nmb::HookSpec& spec) {
            return MH_CreateHook(spec.target,spec.detour,spec.original)==MH_OK;
        }));
        VERIFY(routes.prepared() && routes.installAdjustment(conflict)==MH_ERROR_UNSUPPORTED_FUNCTION);
        VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK && !routes.publish(&registry));
        VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && routes.installAdjustment(registry)==MH_OK);
        VERIFY(routes.prepared() && !routes.unchanged() &&
               routes.installAdjustment(registry)==MH_ERROR_UNSUPPORTED_FUNCTION);
    } else {
        VERIFY(plan.reserve(registry) && plan.install(registry)==MH_OK);
    }
    VERIFY(plan.matches(plan.width));
    auto hook=[&](size_t rva,auto target) {
        return MH_CreateHook(image+rva,reinterpret_cast<void*>(target),nullptr)==MH_OK;
    };
    VERIFY(hook(steamBuild?0x43d5968:0x43d2088,heap::acquire));
    VERIFY(hook(steamBuild?0x43d5960:0x43d2080,heap::release));
    VERIFY(hook(steamBuild?0x43d8b60:0x43d5280,heap::zero));
    VERIFY(hook(steamBuild?0x43d82b0:0x43d49d0,heap::moveBytes));
    VERIFY(hook(steamBuild?0x43d8d00:0x43d5420,heap::compareBytes));
    VERIFY(hook(steamBuild?0x202d790:0x2029de0,getter));
    VERIFY(hook(steamBuild?0xf6d121:0xf69781,AllocationAggregateExit));
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    if (joint) {
        auto& routes=*regional::routes;
        for (auto relative:{0x68b,0x693,0x6a0,0x6a1}) {
            auto address=resolve+relative;
            DWORD previous{},discard{};
            VERIFY(VirtualProtect(address,1,PAGE_READWRITE,&previous));
            *address^=1;
            bool rejected=!routes.publish(&registry) && !routes.ready();
            *address^=1;
            VERIFY(VirtualProtect(address,1,previous,&discard) &&
                FlushInstructionCache(GetCurrentProcess(),address,1) && rejected);
        }
        VERIFY(!routes.publish() && !routes.publish(&conflict));
        DWORD previous{},discard{};
        VERIFY(VirtualProtect(slot,sizeof *slot,PAGE_READWRITE,&previous));
        VERIFY(!routes.publish(&registry) && !routes.ready());
        VERIFY(VirtualProtect(slot,sizeof *slot,previous,&discard));
        VERIFY(routes.adjusted(registry) && routes.publish(&registry) && routes.ready() && !routes.publish(&registry));
        regional::forward=true;
    }
    auto tls=*reinterpret_cast<uintptr_t*>(__readgsqword(0x58));
    auto start=reinterpret_cast<uintptr_t>(pool_test::storage);
    VERIFY(tls+0x1580>=start && tls+0x1588<=start+sizeof pool_test::storage &&
           !field<uintptr_t>(pool_test::storage,tls+0x1580-start));
    void* methods[8]{};
    methods[3]=reinterpret_cast<void*>(&pool_test::lookup);
    auto table=methods;
    auto registrySite=steamBuild?0x62da330:0x62d5060;
    auto metaSite=steamBuild?0x62bc260:0x62b6f80;
    alignas(16) Byte meta[0x350]{},random[0x90]{};
    put(meta,0x348,random);
    VERIFY(!field<uintptr_t>(image,registrySite) && !field<uintptr_t>(image,metaSite));
    VERIFY(seed(registrySite,&table) && seed(metaSite,meta+8));
    pool_test::rewardLookup=visitor::asset;
    visitor::Row rows[]{{193230,0,1,1,1,0},{190615,0,1,1,70,0},{190617,0,1,1,30,0}};
    for (unsigned i=0;i<2;++i) {
        auto& pool=visitor::pools[i];
        pool_test::bind(pool.asset,0x2bd,pool.property);
        put(pool.property,0x10,rows+i);
        put(pool.property,0x18,rows+(i?3:1));
        put(pool.property,0x20,rows+(i?3:1));
        auto& entry=visitor::items[i];
        pool_test::bind(entry.asset,0x2e1,entry.property);
        put(entry.property,0x10,uint16_t(i?42:63));
        put(entry.property,0x18,uint16_t(0));
    }
    Byte session[0x3f0]{},manager[0x158]{},data[32]{},region[0x1240]{},property[0x38]{};
    void* sessionTable[4]{},*managerTable[62]{};
    if (joint) {
        // Region 31 selects the linked pool, whose two leaves then use
        // the allocation adjustments from this same resolver invocation.
        nmb::region::RegionTable names;
        VERIFY(nmb::region::RegionTable::makeFixed(image,steamBuild,names));
        Node group{0,"RewardPools"},last{0,"Mod27"},number{0,"RewardPool","190130"};
        auto saved=root.child;
        root.child=&group;
        group.child=&last;
        last.child=&number;
        reader[0x91]=1;
        put(property,0,image+(steamBuild?0x52ef7f0:0x52ec160));
        nmb::region::RewardCatalog builder(image,steamBuild,names);
        VERIFY(builder.decode(property,reader));
        regional::currentRows=builder.finish();
        VERIFY(regional::currentRows);
        root.child=saved;
        reader[0x91]=0;
        pool_test::bind(visitor::pools[2].asset,0x2ba,property);
        pool_test::bind(pool_test::session,0x2c0,data);
        pool_test::bind(pool_test::regionAsset,0x2bf,region);
        put(data,0x10,222u);
        put(region,0x18,uint16_t(31));
        sessionTable[2]=reinterpret_cast<void*>(&diving::inventory_test::sessionId);
        sessionTable[3]=reinterpret_cast<void*>(&pool_test::inactive);
        managerTable[61]=reinterpret_cast<void*>(&pool_test::sessionId);
        put(manager,0,managerTable);
        put(session,0,sessionTable);
        put(session,0x18,meta);
        put(session,0x20,4u);
        put(session,0x208,manager);
        put(meta,0x50,session);
        put(pool_test::storage,tls+0x1580-start,session);
    }
    alignas(16) Byte candidate[sizeof parsed[0].item]{};
    pool_test::bind(visitor::items[0].asset,0x2e1,candidate);
    put(candidate,0x10,uint16_t(63));
    alignas(16) Byte context[0x130]{},output[12]{};
    auto check=[&](uint32_t guid,uint32_t roll,uint32_t expected,unsigned draws) {
        memset(random,0,sizeof random);
        put(random,0,1u);
        put(random,4,2u);
        put(random,8,std::rotr(roll,9));
        put(context,0,output);
        put(context,8,output);
        put(context,16,output+12);
        memset(output,0,sizeof output);
        regional::hits=regional::regionHits=regional::deepest=0;
        reinterpret_cast<nmb::region::RewardHooks::Resolver>(resolve)(context,guid,0,0,0,0,0,0);
        if (joint && (regional::hits!=unsigned(guid==193231) || regional::regionHits!=regional::hits ||
                      !regional::lastValid || regional::depth ||
                      (guid==193231 && regional::deepest<2))) return false;
        return field<Byte*>(context,8)==output+(expected?12:0) && field<uint32_t>(output,4)==expected &&
            field<uint32_t>(random,0x4c)==draws && heap::intact() && heap::issued==heap::released;
    };
    auto split=[&](unsigned left,unsigned right) {
        auto total=left+right;
        auto at=uint32_t(((uint64_t{left}<<32)+total-1)/total);
        for (auto guid:{193230u,190130u,193231u}) {
            if (guid==193231 && !joint) continue;
            VERIFY(check(guid,at-1,190615,1));
            VERIFY(check(guid,at,190617,1));
        }
        return 0;
    };
    VERIFY(split(70,30)==0);
    auto merge=[&](Upgrade& upgrade) {
        Upgrade* entry=&upgrade;
        Upgrade** list[]{&entry,&entry+1};
        AllocationAggregate(image+(steamBuild?0xf6d0b7:0xf69717),context,list);
    };
    {
        RewardWeights frame(image,steamBuild,context);
        Upgrade positive{increasing,&distinct};
        merge(positive);
        // Use the original XML Item reader's output for every new row.
        // Set rarity separately to isolate the allocation adjustment.
        for (unsigned i=43;i<64;++i) {
            memcpy(candidate,parsed[i].item,sizeof candidate);
            put(candidate,0x18,uint16_t(0));
            VERIFY(split(70+i+1,30)==0);
        }
        put(context,0x64+42*4,11u);
        VERIFY(split(134,41)==0);
        put(candidate,0x18,uint16_t(1));
        put(context,0x48,5u);
        VERIFY(split(139,41)==0);
        put(context,0x48,0u);
        put(candidate,0x18,uint16_t(0));
        put(context,0x64+42*4,0u);
    }
    {
        RewardWeights frame(image,steamBuild,context);
        Upgrade negative{bell,&isolated};
        memset(bell+0x1c,0,0xe8-0x1c);
        merge(negative);
        VERIFY(split(63,30)==0);
        rows[1].weight=6;
        VERIFY(check(193230,0,0,0));
        rows[1].weight=7;
        VERIFY(check(193230,0,190617,1));
        rows[1].weight=70;
    }
    VERIFY(split(70,30)==0);
    if (joint) {
        rows[1].weight=0;
        rows[2].weight=1;
        VERIFY(diving::run(image,steamBuild,random,pass,equipped,session,meta,parsed,candidate,rows[1].weight)==0);
        put(pool_test::storage,tls+0x1580-start,uintptr_t{});
        regional::currentRows.reset();
        regional::forward=false;
        memset(pool_test::session,0,sizeof pool_test::session);
        memset(pool_test::regionAsset,0,sizeof pool_test::regionAsset);
    }
    pool_test::rewardLookup=nullptr;
    for (auto& node:visitor::pools) node={};
    for (auto& node:visitor::items) node={};
    VERIFY(seed(registrySite,uintptr_t{}) && seed(metaSite,uintptr_t{}));
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK);
    if (joint) VERIFY(regional::routes->prepared());
    VERIFY(MH_Uninitialize()==MH_OK);
    if (joint) {
        VERIFY(plan.matches(plan.width) && !regional::routes->unchanged());
        regional::routes.reset();
    }
    return 0;
}
}
