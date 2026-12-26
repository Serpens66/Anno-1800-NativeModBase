// Included inside allocation_test. Use the original closure invocation,
// keyword insertion, normalization, duplicate scan and merge loops. Only
// the game services and backing storage are supplied by the fixture.
namespace keyword {
using namespace nmb::item_allocation;
using pool_test::put;
struct Record {
    Byte asset[64]{};
    const Byte *text{};
};
TextState state;
auto& originals=state.originals;
auto& routes=state.routes;
nmb::HookRegistry registryHooks;
struct Node {
    Node *next{},*prior{};
    uint32_t key{},value{};
    uint32_t *begin{},*end{},*capacity{};
    uint32_t ids[16]{};
};
struct Label { wchar_t text[8]; uint64_t size,capacity; };
struct Entry { uint32_t id,pad; Label name; };
static_assert(offsetof(Node,begin)==0x18 && sizeof(Entry)==0x28);
struct Index {
    alignas(8) Byte helper[0x180]{};
    Node head{},keywords[8]{},links[16]{},aliases[8]{};
    Node* bucket[2]{};
    uint32_t items[16]{};
    Entry labels[8]{};
    unsigned used{},linked{},mapped{},other{};
    Index() {
        head.next=head.prior=&head;
        put(helper,0x10,&head);
        put(helper,0x20,bucket);
        put(helper,0x48,items);
        put(helper,0x50,items);
        put(helper,0x58,items+16);
        put(helper,0xa8,labels);
        put(helper,0xb0,labels);
        put(helper,0xb8,labels+8);
    }
    template<size_t N> Node* slot(Node (&rows)[N],unsigned& size,uint32_t key) {
        for (unsigned i=0;i<size;++i) if (rows[i].key==key) return rows+i;
        if (size>=N) std::abort();
        auto n=&rows[size++];
        n->key=key;
        n->begin=n->end=n->ids;
        n->capacity=n->ids+16;
        return n;
    }
};
Index* index{};
Byte* base{};
bool isSteam{};
auto& original=originals.visit;
const Byte* text(const Record* record) {return record->text;}
const Byte* absent(const void*) {return nullptr;}
const Byte* (*firstSibling)(const Byte*){};
const Byte* countVisit(const Byte* asset) {
    ++index->other;
    return firstSibling(asset);
}
Record* linkedRecord{};
const Record* linkedLookup(void*,uint32_t guid) {
    if (guid!=190615) std::abort();
    return linkedRecord;
}
Node** keywordSlot(Byte* map,Node** out,const uint32_t* key) {
    if (map!=index->helper+8) std::abort();
    auto n=index->slot(index->keywords,index->used,*key);
    if (!n->next) {
        n->prior=index->head.prior;
        n->next=&index->head;
        n->prior->next=n;
        index->head.prior=n;
        index->bucket[0]=index->head.next;
        index->bucket[1]=n;
    }
    *out=n;
    return out;
}
Node** mapping(Byte* map,Node** out,const uint32_t* key) {
    if (map==index->helper+0x100) *out=index->slot(index->links,index->linked,*key);
    else if (map==index->helper+0x140) *out=index->slot(index->aliases,index->mapped,*key);
    else std::abort();
    return out;
}
void clear(Byte* where) {if (where!=index->helper+0x90) std::abort();}
wchar_t fold(wchar_t c) {return c>=L'A' && c<=L'Z'?wchar_t(c+32):c;}
const void* localize(uint32_t key) {
    static const Label a{L"Ship",4,7},b{L"sHIP",4,7},empty{L"",0,7},other{L"town",4,7};
    if (key==810) return &a;
    if (key==811) return &b;
    if (key==812) return &empty;
    return &other;
}
// Run the producer while the same checked getter and search visitor
// remain installed. Inspect the adjustment at the original resolver call.
namespace equipment {
const Byte* configuration{};
const Byte* find(void*,uint32_t guid) {return guid==192728?configuration:nullptr;}
unsigned taken{},draws{};
uint32_t contribution{};
bool withdraw{};
void take(void*,uint32_t slot,Byte flag) {
    if (slot || !flag) std::abort();
    ++taken;
    if (withdraw && !routes->withdraw(routes->current())) std::abort();
}
void resolve(Byte* context,uint32_t guid,Byte,Byte,Byte,Byte,Byte,Byte) {
    auto caller=_ReturnAddress();
    if (guid!=193231) std::abort();
    DivingRewards::resolving(caller,context);
    Byte item[0x58]{};
    put(item,0x10,uint16_t(63));
    contribution=RewardWeights::adjustment(context,item);
    ++draws;
}
template<class Seed>
int check(Byte* equipped,Byte* lastOnly,Seed seed,bool published=true,bool retain=false) {
    auto manager=isSteam?0x62da330:0x62d5060;
    void* vtable[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(find)};
    auto instance=vtable;
    VERIFY(!field<void*>(base,manager) && seed(manager,&instance));
    Byte configAsset[0x40]{},rules[0x30]{},bellProperty[0x20]{},list[0x18]{};
    Byte owner[0x20]{},object[0x60]{},inventory[0x80]{},source[0x38]{};
    Byte asset[0x40]{},other[0x40]{};
    uint32_t row[2]{231,193231};
    configuration=configAsset;
    pool_test::bind(configAsset,0x2e7,rules);
    pool_test::bind(asset,0x335,equipped);
    pool_test::bind(other,0x335,lastOnly);
    Byte* entries[]{asset,other,asset};
    put(rules,0x10,row);
    put(rules,0x18,row+2);
    put(rules,0x20,row+2);
    put(owner,8,object);
    put(owner,0x10,inventory);
    put(inventory,0,source);
    put(inventory,8,source+sizeof source);
    put(inventory,16,source+sizeof source);
    put(source,8,231u);
    put(bellProperty,0x10,1u);
    put(list,0,entries);
    put(list,16,entries+3);
    auto invoke=reinterpret_cast<DivingRewards::Generate>(base+DivingRewards::profile(isSteam).generate);
    constexpr uint32_t expected[]{0,64,57,121,0};
    for (unsigned step=0;step<std::size(expected);++step) {
        if (retain && step==4) break;
        auto n=(std::min)(step,3u);
        put(list,8,entries+n);
        VERIFY(bool(routes->current())==(published && step<4));
        withdraw=published && !retain && step==3;
        taken=draws=0;
        contribution=UINT32_MAX;
        invoke(192728,bellProperty,list,owner);
        VERIFY(taken==1 && draws==1 && contribution==(published?expected[step]:0));
    }
    configuration=nullptr;
    VERIFY(bool(routes->current())==(retain && published) && seed(manager,uintptr_t{}));
    return 0;
}
}
int install(Byte* image,bool steamBuild) {
    isSteam=steamBuild;
    base=image;
    auto hook=[&](size_t rva,auto target){
        return MH_CreateHook(base+rva,reinterpret_cast<void*>(target),nullptr)==MH_OK;
    };
    VERIFY(hook(isSteam?0x2eca60:0x2e9770,equipment::take));
    VERIFY(hook(isSteam?0xf6c530:0xf68b90,equipment::resolve));
    VERIFY(hook(isSteam?0x1ffa5b0:0x1ff6c00,text));
    VERIFY(MH_CreateHook(base+(isSteam?0x202d090:0x20296e0),reinterpret_cast<void*>(countVisit),
                         reinterpret_cast<void**>(&firstSibling))==MH_OK);
    VERIFY(hook(isSteam?0x918410:0x914ac0,keywordSlot));
    VERIFY(hook(isSteam?0x23d5c0:0x23a2d0,mapping));
    VERIFY(hook(isSteam?0xae0b40:0xadd1a0,clear));
    VERIFY(hook(0x53610,fold));
    return 0;
}
const Weights* upgradeRows{};
const Byte* nativeUpgrade{};
unsigned routed{};
const Byte* upgrade(const Byte* asset) {
    return UpgradeSearch::property(base,isSteam,_ReturnAddress(),asset,nativeUpgrade,[](const Byte* p) {
        if (p!=nativeUpgrade) std::abort();
        ++routed;
        return upgradeRows;
    });
}
int upgrades(Byte* image,bool steamBuild,unsigned count,const Weights& rows,Byte* bell) {
    base=image;
    isSteam=steamBuild;
    auto site=UpgradeSearch::profile(isSteam);
    auto hook=[&](size_t rva,auto target) {
        return MH_CreateHook(base+rva,reinterpret_cast<void*>(target),nullptr)==MH_OK;
    };
    VERIFY(MH_Initialize()==MH_OK);
    for (unsigned id:{0x96,0x97,0x99,0x9b,0x9c,0xa0,0xa1,0xa2,0xa3,0xa4,0xa5,0xa6,
                      0xa7,0xa8,0xa9,0xac,0xad,0xae,0xaf,0xb1,0xb2,0xb4,0xb5,0xb7,0xb8,0xba})
        VERIFY(hook(0x20200e0+id*256+(isSteam?0x39b0:0),absent));
    VERIFY(hook(site.getter,upgrade));
    VERIFY(hook(isSteam?0x918410:0x914ac0,keywordSlot));
    VERIFY(hook(isSteam?0x23d5c0:0x23a2d0,mapping));
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    auto invoke=reinterpret_cast<UpgradeSearch::Visit>(base+site.visit);
    Byte asset[8]{},labels[0x178]{};
    put(labels,0xd8,830u);
    put(labels,0xdc,831u);
    put(labels,0x130,832u);
    put(labels,0xe4,833u);
    nativeUpgrade=bell;
    auto getter=reinterpret_cast<const Byte*(*)(const Byte*)>(base+site.getter);
    VERIFY(getter(asset)==bell);
    auto project=[&](const Byte* owner) {
        return UpgradeSearch::property(base,isSteam,base+site.after,owner,bell,
            [](const Byte*) {return upgradeRows;});
    };
    VERIFY(!project(asset));
    {
        UpgradeSearch outer(base,isSteam,asset);
        upgradeRows=&rows;
        auto pinned=project(asset);
        VERIFY(pinned && field<uint32_t>(pinned,0x138)==uint32_t(-7));
        {
            UpgradeSearch nested(base,isSteam,labels);
            upgradeRows=nullptr;
            VERIFY(!project(asset));
            auto inner=project(labels);
            VERIFY(inner && inner!=pinned && !field<uint32_t>(inner,0x138));
        }
        VERIFY(field<uint32_t>(pinned,0x138)==uint32_t(-7));
        VERIFY(project(asset)==pinned && !field<uint32_t>(pinned,0x138));
    }
    VERIFY(!project(asset));
    for (unsigned test=0;test<6;++test) {
        Index store;
        index=&store;
        routed=0;
        nativeUpgrade=test==5?nullptr:bell;
        upgradeRows=test==1 || test==3?&rows:nullptr;
        put(bell,0x10,uint16_t(test==3));
        put(bell,0x14,uint16_t(test==4));
        put(bell,0x18,uint16_t(test==3));
        put(bell,0x38,test==3?1u:0u);
        put(bell,0xe4,test==2?7u:0u);
        {
            UpgradeSearch scope(base,isSteam,asset);
            invoke(store.helper,asset,706,9011,labels);
        }
        index=nullptr;
        VERIFY(routed==(test==5?0u:1u));
        auto prefix=test==3?3u:0u;
        auto found=test==2 || (count==64 && upgradeRows);
        if (test==4) {
            VERIFY(store.used==1 && store.keywords[0].key==830);
            continue;
        }
        VERIFY(store.used==prefix+unsigned(found));
        for (unsigned i=0;i<prefix;++i) VERIFY(store.keywords[i].key==830+i);
        if (found) VERIFY(store.keywords[prefix].key==833 && store.keywords[prefix].ids[0]==706 &&
                         store.linked==1 && store.links[0].value==9011);
    }
    nativeUpgrade=nullptr;
    upgradeRows=nullptr;
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    return 0;
}
template<class Seed>
int run(Byte* config,const std::shared_ptr<ColumnPass>& pass,const std::array<Parsed,64>& parsed,
        Byte* equipped,Byte* lastOnly,bool expanded,Seed seed) {
    auto table=base+(isSteam?0x51043c0:0x5100d30);
    struct Closure { Byte* table; Search::Captures captures; };
    auto invoke=field<void(*)(Closure*,const Record*,const uint32_t*)>(table,16);
    VERIFY(reinterpret_cast<Byte*>(invoke)==base+(isSteam?0xaed7d0:0xae9e30));
    Byte registry[0xe18]{},itemBytes[0x58]{},textBytes[0x18]{};
    Byte* slots[2]{};
    put(registry,0xdf8,slots);
    Byte* manager=registry;
    Byte labels[0x1c0]{};
    put(labels,0xe4,833u);
    const Byte *property=config,*unused=nullptr,*upgradeLabels=labels;
    Record record{};
    pool_test::bind(record.asset,0x2e1,itemBytes);
    record.text=textBytes;
    VERIFY(pass && routes->current()==pass);
    auto add=[&](Index& store,unsigned ordinal,uint32_t label,uint32_t key,uint32_t extra=0,bool raw=false,uint16_t rarity=UINT16_MAX) {
        index=&store;
        Closure closure{table,{store.helper,&manager,&property,&upgradeLabels,&unused}};
        if (ordinal<64) memcpy(itemBytes,parsed[ordinal].item,sizeof itemBytes);
        else put(itemBytes,0x10,uint16_t(ordinal));
        put(itemBytes,0x18,rarity);
        put(itemBytes,0x20,extra);
        put(textBytes,0x10,label);
        auto before=store.other;
        if (raw) original(&closure.captures,reinterpret_cast<const Byte*>(&record),key);
        else invoke(&closure,&record,&key);
        index=nullptr;
        return store.other==before+1+unsigned(linkedRecord!=nullptr) && closure.captures.balancing==&property && property==config &&
            field<uint16_t>(itemBytes,0x10)==ordinal;
    };
    for (unsigned i=0;i<64;++i) {
        Index single;
        VERIFY(add(single,i,700,4000+i));
        if (!i) {VERIFY(!single.used && !single.linked);continue;}
        auto expected=i==63?810u:i==62?811u:i==61?812u:i+1;
        VERIFY(single.used==1 && single.keywords[0].key==expected && single.items[0]==700 &&
            single.linked==1 && single.links[0].key==700 && single.links[0].value==4000+i);
    }
    // Use all three inline property slots and the real sibling getters.
    // 2E2 may reference another record. 335 belongs to either record.
    Byte link[0x50]{},linkedText[0x18]{};
    put(link,0x48,190615u);
    put(record.asset,0xa,uint16_t(0x2e2));
    put(record.asset,0x18,link);
    put(record.asset,0xc,uint16_t(0x335));
    put(record.asset,0x28,uint64_t(3));
    Record linked{};
    linked.text=linkedText;
    put(linkedText,8,linked.asset);
    void* vtable[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(linkedLookup)};
    auto instance=vtable;
    auto registryRva=isSteam?0x62da330:0x62d5060;
    VERIFY(!field<void*>(base,registryRva) && seed(registryRva,&instance));
    for (bool reverse:{false,true}) for (unsigned sourcesMask=0;sourcesMask<4;++sourcesMask) {
        Index store;
        linkedRecord=(sourcesMask&1)?&linked:nullptr;
        pool_test::bind(linked.asset,0x335,reverse?equipped:lastOnly);
        put(record.asset,0x20,(sourcesMask&2)?(reverse?lastOnly:equipped):nullptr);
        VERIFY(add(store,63,708,9100+sourcesMask));
        VERIFY(store.used==1+unsigned(expanded && sourcesMask) && store.keywords[0].key==810);
        if (expanded && sourcesMask) {
            const auto& row=store.keywords[1];
            VERIFY(row.key==833 && row.ids[0]==708 && row.end==row.begin+1);
            VERIFY(store.linked==1 && store.links[0].value==9100+sourcesMask);
        }
    }
    linkedRecord=nullptr;
    pool_test::bind(record.asset,0x2e1,itemBytes);
    VERIFY(seed(registryRva,uintptr_t{}));
    // The signed allocation -1 still looks up a pair just before row 0.
    // Compare the unmodified visitor with the projected one on both paths.
    const auto prefix=field<uint64_t>(config,0x168);
    const auto rarity=field<uint32_t>(config,0x10);
    put(config,0x10,820u);
    put(config,0x168,821u);
    for (auto second:{0u,822u}) {
        put(config,0x16c,second);
        for (bool raw:{true,false}) {
            Index negative;
            VERIFY(add(negative,65535,705,9010,0,raw,0));
            VERIFY(negative.used==2 && negative.keywords[0].key==820 &&
                negative.keywords[1].key==(second?second:821u));
        }
    }
    put(config,0x168,prefix);
    put(config,0x10,rarity);
    Index combined;
    VERIFY(add(combined,63,701,9001) && add(combined,63,701,9999));
    VERIFY(add(combined,62,702,9002) && add(combined,62,701,9003));
    VERIFY(add(combined,61,703,0) && add(combined,43,704,9004));
    VERIFY(combined.used==4 && combined.linked==3 && combined.links[0].value==9001);
    auto& first=combined.keywords[0];
    VERIFY(first.end==first.begin+1 && first.ids[0]==701);
    VERIFY(field<uint32_t*>(combined.helper,0x50)==combined.items+4);
    index=&combined;
    reinterpret_cast<void(*)(Byte*)>(base+(isSteam?0xade940:0xadafa0))(combined.helper);
    index=nullptr;
    VERIFY(field<Entry*>(combined.helper,0xb0)==combined.labels+2);
    VERIFY(combined.labels[0].id==810 && !wcscmp(combined.labels[0].name.text,L"ship"));
    VERIFY(combined.labels[1].id==44 && !wcscmp(combined.labels[1].name.text,L"town"));
    VERIFY(combined.mapped==3 && combined.aliases[1].key==811 && combined.aliases[1].value==810);
    VERIFY(first.end==first.begin+2 && first.ids[0]==701 && first.ids[1]==702);
    VERIFY(routes->current()==pass && equipment::check(equipped,lastOnly,seed)==0);
    // The widened loop is permanent. A retired catalog must still
    // provide enough storage while preserving the original 43 values.
    put(record.asset,0xa,uint16_t(0x335));
    put(record.asset,0x18,lastOnly);
    put(record.asset,0x28,uint64_t(2));
    Index retired;
    VERIFY(add(retired,42,706,9050) && retired.used==1 && retired.keywords[0].key==43);
    alignas(8) Byte stockBell[0xe8]{};
    put(stockBell,0xe4,1u);
    put(record.asset,0x18,stockBell);
    Index retained;
    VERIFY(add(retained,42,706,9051) && retained.used==2 && retained.keywords[1].key==833);
    pool_test::bind(record.asset,0x2e1,itemBytes);
    for (unsigned missing:{43u,63u,64u,32768u,65534u}) {
        Index fallback;
        VERIFY(add(fallback,missing,702,9002,813));
        VERIFY(fallback.used==1 && fallback.keywords[0].key==813);
    }
    Index stock;
    VERIFY(add(stock,42,704,0) && stock.used==1 && stock.keywords[0].key==43);
    return 0;
}
}
