namespace defense_test {
using namespace nmb::region::defense;
extern "C" unsigned RunDefense(Byte*,Byte*,Byte*,Byte*,uint32_t);
unsigned endScan() { return 73; }
const Item* defaultItem() {
    static const Item empty{};
    return &empty;
}
const float* defaultPhase() {
    static const float zero{};
    return &zero;
}
template<class Node> int xml(Byte* base,bool steam,Byte* reader,Node& root) {
    struct NativeRow {
        Item *begin,*end,*limit;
        float security[6],high,radius;
        uint32_t minimum,pad;
    };
    static_assert(sizeof(NativeRow)==0x40 && offsetof(NativeRow,minimum)==0x38);
    using Read=void(*)(NativeRow*,Byte*,const NativeRow*);
    Node list{0,"HarborDefenses"},item{0,"Item"},vector{0,"VectorElement"},
        index{0,"InheritedIndex","1"},building{0,"Building","971"},weight{0,"Weight","2.5"},
        factor{0,"MaintenanceFactor","3.5"},radius{0,"RadiusProtectionFactor","4.5"},
        high{0,"HighProtectIslandSecurityFactor","5.5"},minimum{0,"MinimumHarborDefense","7"},
        phases{0,"SecurityFactor"},phase{0,"EndGame"},value{0,"Factor","6.5"};
    auto saved=root.child;
    root.child=&list;
    list.child=&item;
    item.child=&vector;
    vector.child=&index;
    building.next=&weight;
    weight.next=&factor;
    list.next=&radius;
    radius.next=&high;
    high.next=&minimum;
    minimum.next=&phases;
    phases.child=&phase;
    phase.child=&value;
    Pair parsed[32]{};
    Item copied[2]{};
    for (bool air:{false,true}) {
        if (air) list.name="AirDefenses";
        auto read=reinterpret_cast<Read>(base+(steam?0x39b0:0)+(air?0x2188360:0x2187770));
        Item parent[]{{1,2,3},{4,5,6}};
        NativeRow source{parent,parent+2,parent+2,{10,11,12,13,14,15},16,17,18,19};
        auto parse=[&](const char* inherited,Node* modification,Item expected) {
            index.value=inherited;
            vector.next=modification;
            Item buffer[]{{99,99,99},{98,98,98}};
            NativeRow row=source;
            for (float& field:row.security) field=-99;
            row.begin=buffer;
            row.limit=row.end=buffer+2;
            read(&row,reader,&source);
            void *cursor{},*top{},*first{};
            memcpy(&cursor,reader+0x20,8);
            memcpy(&top,reader+0x10,8);
            memcpy(&first,reader+8,8);
            if (modification) {
                copied[air]=buffer[0];
                (air?parsed[31].air:parsed[8].ground)={{copied+air,1},row.radius};
            }
            return cursor==&root && first==top && row.begin==buffer && row.end==buffer+1 &&
                row.limit==buffer+2 && !memcmp(buffer,&expected,sizeof expected) &&
                row.high==5.5f && row.radius==4.5f && row.minimum==(air?18u:7u) && row.pad==19 &&
                !memcmp(row.security,source.security,5*sizeof(float)) && row.security[5]==6.5f &&
                source.security[5]==15 && parent[1].guid==4;
        };
        VERIFY(parse("1",nullptr,parent[1]));
        VERIFY(parse("-2",nullptr,{}));
        VERIFY(parse("2",nullptr,{}));
        VERIFY(parse("1",&building,{971,2.5f,3.5f}));
    }
    Projection fromXml(parsed);
    memset(copied,0,sizeof copied);
    for (unsigned j:{8u,31u}) {
        auto selected=fromXml.select(1u<<j,j==31?4:3,2);
        VERIFY(selected && selected->amount==9 && fromXml.adjust(1u<<j,971,2)==7);
    }
    root.child=saved;
    return 0;
}
struct Demand { uint32_t guid; float value; };
struct Output { Demand *begin,*end,*limit; };
Demand scratch[4]{};
unsigned allocations{};
// Ordered fixture only. Give the original vector its first allocation.
Demand* allocate(Output* out,Demand* where,const Demand* item) {
    if (out->begin || where || ++allocations!=1) std::abort();
    scratch[0]=*item;
    *out={scratch,scratch+1,scratch+4};
    return scratch;
}
using OwnerGetter=const void*(*)(const void*);
OwnerGetter originalOwner{};
unsigned replacements{},unchangedOwners{};
bool wrongOwner{};
const void* readOwner(const void* context) {
    auto owner=originalOwner(context);
    auto selected=DemandScope::owner(_ReturnAddress(),context,owner);
    if (owner!=selected) {
        ++replacements;
        for (auto offset:{0x50,0x60,0x78})
            if (memcmp(static_cast<const Byte*>(owner)+offset,
                       static_cast<const Byte*>(selected)+offset,8)) wrongOwner=true;
    } else ++unchangedOwners;
    return selected;
}
#include "region_defense_counts.inl"
extern "C" unsigned RunSessionCache(Byte*,uint32_t,Byte*);
extern "C" unsigned PrioritySortExit();
int demand(Byte* base,bool steam,const sessions::Sessions& registry) {
    auto* entry=base+(steam?0x148e471:0x148aab1);
    using Calculate=Output*(*)(Byte*,Output*,int,uint32_t,Byte*);
    auto run=reinterpret_cast<Calculate>(base+(steam?0x146adc0:0x1467400));
    VERIFY(MH_Initialize()==MH_OK);
    VERIFY(MH_CreateHook(base+(steam?0x1453af0:0x1450130),reinterpret_cast<void*>(&readOwner),
        reinterpret_cast<void**>(&originalOwner))==MH_OK);
    VERIFY(MH_CreateHook(entry+0x14,reinterpret_cast<void*>(&PrioritySortExit),nullptr)==MH_OK);
    VERIFY(MH_CreateHook(base+(steam?0x7498c0:0x746000),
        reinterpret_cast<void*>(allocate),nullptr)==MH_OK && MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    Byte self[16]{},layer[0x40]{},source[0x100]{},owner[0x368]{},nodes[3][0x150]{};
    Byte flag[0x48]{},manager[16]{},existing[16]{},original[0x11b0]{};
    uint32_t counts[]{42,2};
    // All three even GUIDs hash into bucket one with this mask.
    Byte endNode[0x150]{};
    Byte* bucket[]{endNode,endNode,nodes[0],nodes[2]};
    put(self,8,layer);
    put(layer,0,source);
    put(layer,0x38,uint16_t{9});
    put(source,0x90,manager);
    put(source,0xd0,owner);
    put(source,0xe8,8u); // Original bit-3 path, skip secondary asset lookup.
    put(owner,0x50,endNode);
    put(owner,0x60,bucket);
    put(owner,0x78,uint64_t{1});
    put(manager,0,flag);
    put(manager,8,flag+sizeof flag);
    put(flag,0,uint16_t{9});
    put(flag,0x10,counts);
    put(flag,0x18,counts+2);
    put(existing,0,counts);
    put(existing,8,counts+2);
    for (unsigned j=0;j<3;++j) {
        put(nodes[j],0x10,42u+2*j);
        if (j) put(nodes[j],8,nodes[j-1]);
    }
    Item lists[32][2][3]{};
    Pair pairs[32]{};
    for (unsigned j=0;j<32;++j) for (unsigned defenseMode=0;defenseMode<2;++defenseMode) {
        auto* list=lists[j][defenseMode];
        list[0]={42,2,7};
        list[1]={44,1.f+j+32*defenseMode,8};
        list[2]={46,1,9};
        (defenseMode?pairs[j].air:pairs[j].ground)={{list,3},0};
        if (j>=8) continue;
        auto* row=original+(defenseMode?0xff0+0x38*j:0xdf0+0x40*j);
        put(row,0,list);
        put(row,8,list+3);
    }
    Projection full(pairs);
    auto confirm=[](uint32_t guid,uint16_t index){return guid==100u+index;};
    auto* caller=base+(steam?0x146ae33:0x1467473);
    auto declined=[&](unsigned kind,auto verifyLink) {
        bool called=false;
        return full.demand(registry,source,kind,verifyLink,caller,original,[&]{called=true;})
            ==DemandResult::Declined && !called;
    };
    auto check=[&](uint16_t j,unsigned defenseMode,bool projected) {
        uint16_t cached{};
        memcpy(&cached,source+0xc0,2);
        if (cached!=j) return false;
        put(owner,0x360,original);
        allocations=0;
        Output out{};
        // Initial shares 8, 4*w, 4. The cap reduces the first by 6.
        float w=1.f+j+32*defenseMode;
        auto before=replacements;
        auto nativeBefore=unchangedOwners;
        Output* result{};
        auto invoke=[&]{result=run(self,&out,static_cast<int>(4*(3+w)),defenseMode,existing);};
        if (!projected) invoke();
        else {
            bool guards=false;
            auto status=full.demand(registry,source,defenseMode,confirm,caller,original,[&] {
                if (DemandScope::owner(caller,source,layer)!=layer ||
                    DemandScope::owner(caller,layer,owner)!=owner ||
                    DemandScope::owner(base,source,owner)!=owner) return;
                invoke();
                guards=DemandScope::owner(caller,source,owner)==owner;
            });
            if (!guards || status!=DemandResult::Substituted) return false;
            if (DemandScope::owner(caller,source,owner)!=owner) return false;
        }
        const void* stored{};
        memcpy(&stored,owner+0x360,8);
        if (stored!=original || replacements!=before+unsigned(projected) || wrongOwner ||
            unchangedOwners!=nativeBefore+6u+unsigned(!projected)) return false;
        return result==&out && allocations==1 && out.begin==scratch && out.end==scratch+3 &&
            scratch[0].guid==42 && scratch[0].value==2 && scratch[1].guid==44 &&
            std::abs(scratch[1].value-(4*w+6*w/(1+w)))<0.0001f && scratch[2].guid==46 &&
            std::abs(scratch[2].value-(4+6/(1+w)))<0.0001f;
    };
    auto cache=[&](uint32_t sessionId,uint16_t expected) {
        put(source,0xc0,0xdeadffffu);
        if (RunSessionCache(source,sessionId,entry)!=64) return false;
        uint32_t guid{},cached{};
        memcpy(&guid,source+0xbc,4);
        memcpy(&cached,source+0xc0,4);
        return guid==sessionId && cached==(0xdead0000u|expected);
    };
    for (uint16_t j=0;j<8;++j) {
        VERIFY(cache(j,j));
        for (unsigned defenseMode:{0u,1u}) VERIFY(check(j,defenseMode,false));
    }
    memset(lists,0,sizeof lists);
    for (uint16_t j=0;j<32;++j) {
        VERIFY(cache(j,j));
        for (unsigned kind:{0u,1u}) VERIFY(check(j,kind,true));
        VERIFY(declined(2,confirm));
    }
    VERIFY(cache(0x80000008u,31));
    VERIFY(check(31,0,true));
    bool called=false;
    VERIFY(full.demand(registry,source,1,confirm,caller,layer,[&]{called=true;})
        ==DemandResult::Declined && !called);
    VERIFY(full.demand(registry,source,1,confirm,caller,original,[]{})==DemandResult::Missed);
    bool unwound=false;
    auto nested=full.demand(registry,source,1,confirm,caller,original,[&] {
        try {
            full.demand(registry,source,0,confirm,caller,original,[&] {
                if (DemandScope::owner(caller,source,owner)!=owner) throw 17;
            });
        } catch (int value) {
            unwound=value==17 && DemandScope::owner(caller,source,owner)!=owner;
        }
    });
    VERIFY(unwound && nested==DemandResult::Substituted && DemandScope::owner(caller,source,owner)==owner);
    put(source,0xd0,uintptr_t{});
    VERIFY(declined(1,confirm));
    put(source,0xd0,owner);
    for (uint32_t missingId:{32u,33u,34u,35u}) {
        VERIFY(cache(missingId,8));
        for (unsigned kind:{0u,1u}) VERIFY(declined(kind,confirm));
    }
    VERIFY(cache(8,8));
    VERIFY(declined(0,[](uint32_t,uint16_t){return false;}));
    VERIFY(declined(1,[&](uint32_t,uint16_t){put(source,0xbc,9u);return true;}));
    VERIFY(declined(0,confirm));
    VERIFY(cache(8,8));
    VERIFY(declined(0,[&](uint32_t,uint16_t){put(source,0xc0,uint16_t{31});return true;}));
    for (unsigned j=32;j<65536;++j) {
        put(source,0xc0,static_cast<uint16_t>(j));
        for (unsigned kind:{0u,1u}) VERIFY(declined(kind,confirm));
    }
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    VERIFY(actual_count::check(base,steam,registry)==0);
    return 0;
}
extern "C" unsigned RunChildFactory(Byte*,Byte*);
extern "C" unsigned RunChildIdentity(Byte*,Byte*,uint16_t,Byte*);
alignas(8) Byte childStorage[8][0x9b0]{};
Byte* identity{};
unsigned allocated{};
Byte* allocateChild(size_t size) {
    if (size!=0x9b0 || allocated>=8) std::abort();
    return childStorage[allocated++];
}
Byte* constructChild(Byte* target,Byte* parent,uint16_t ordinal) {
    if (RunChildIdentity(target,parent,ordinal,identity)!=64) std::abort();
    return target;
}
extern "C" unsigned RunChildSet(Byte*,Byte*);
alignas(8) Byte setNodes[40][24]{};
unsigned inserted{};
Byte* allocateForFactory(size_t size) {
    if (size==0x9b0) return allocateChild(size);
    if (size!=24 || inserted>=40) std::abort();
    return setNodes[inserted++];
}
int sessionLinks(Byte* base,bool isSteam,Byte* directory,void** methods) {
    // The real +200 getter selects 1008. The second Region asset also
    // reports ordinal 8 but is not the winner of the manager lookup.
    static Byte assets[5][64]{},info[5][32]{},links[5][32]{},regions[2][64]{},data[2][32]{};
    static constexpr uint32_t ids[]{0x80000008u,600,601,602,603};
    for (unsigned j=0;j<5;++j) {
        bind(assets[j],3,info[j]);
        put(info[j],0x10,ids[j]);
        put(assets[j],10,uint16_t{0x2c0});
        put(assets[j],0x18,+links[j]);
        put(assets[j],0x28,uint64_t{2});
        put(links[j],0x10,j==2?1009u:1008u);
    }
    for (unsigned j=0;j<2;++j) {
        bind(regions[j],0x2bf,data[j]);
        put(data[j],0x18,uint16_t{8});
    }
    // 602 lacks a Session property, 603 is absent from the GUID lookup.
    put(assets[3],0x28,uint64_t{1});
    static Byte* list[]{assets[0],assets[1],assets[2],assets[3],assets[4],nullptr,assets[0]};
    static Byte** range[2]{};
    static bool live,withdraw;
    static uint32_t interrupt;
    const auto priorLookup=methods[3],priorRange=methods[5];
    methods[3]=reinterpret_cast<void*>(+[](void*,uint32_t guid)->void* {
        if (guid==interrupt) live=false;
        if (guid==1008 || guid==1009) return regions[guid-1008];
        for (unsigned j=0;j<4;++j) if (ids[j]==guid) return assets[j];
        return nullptr;
    });
    methods[5]=reinterpret_cast<void*>(+[](const void*,uint32_t key)->const Byte* {
        if (key!=0x2c0) std::abort();
        if (withdraw) live=false;
        return reinterpret_cast<const Byte*>(range);
    });
    const auto& layout=isSteam?sessions::steamLayout:sessions::ubisoftLayout;
    auto registry=children::read<const void*>(base,layout.registry);
    auto current=[] {return live;};
    auto collect=[&]{return sessions::mod4Sessions(base,isSteam,registry,directory,current);};
    live=true;
    withdraw=false;
    interrupt=0;
    range[0]=range[1]=nullptr;
    auto empty=collect();
    VERIFY(empty && empty->empty());
    range[0]=list+1;
    range[1]=list;
    VERIFY(!collect());
    range[0]=list;
    range[1]=list+std::size(list);
    VERIFY(!sessions::mod4Sessions(base,isSteam,nullptr,directory,current));
    VERIFY(!sessions::mod4Sessions(base,isSteam,registry,nullptr,current));
    auto linked=collect();
    VERIFY(linked && linked->size()==2 && linked->front()==600 && linked->back()==ids[0]);
    put(data[0],0x18,uint16_t{31});
    empty=collect();
    VERIFY(empty && empty->empty() && linked->size()==2);
    put(data[0],0x18,uint16_t{8});
    withdraw=true;
    VERIFY(!collect() && !live);
    withdraw=false;
    for (auto id:{600u,1008u}) {
        live=true;
        interrupt=id;
        VERIFY(!collect() && !live);
    }
    interrupt=0;
    live=true;
    VERIFY(collect()==linked);
    methods[3]=priorLookup;
    methods[5]=priorRange;
    return 0;
}
int sessionSet(Byte* base,bool isSteam,Byte* directory,void** methods) {
    static Byte entryAsset[64]{},entryData[32]{};
    uint32_t ids[40]{};
    for (unsigned j=0;j<40;++j) ids[j]=100+j;
    ids[36]=108; // duplicate
    bind(entryAsset,0x2c2,entryData);
    put(entryData,0x10,ids);
    auto find=[](void*,uint32_t guid)->void* {
        static Byte s[64]{},r[64]{},sp[0x90]{},rp[32]{};
        if (guid==0x2bf44) return entryAsset;
        if (guid==137 || guid==238) {
            static Byte noProperty[64]{};
            return noProperty;
        }
        if (guid>=100 && guid<139 && guid!=132) {
            bind(s,0x2c0,sp);
            put(sp,0x10,guid+100);
            sp[0x82]=guid==133?0:1;
            return s;
        }
        if (guid>=200 && guid<236 && guid!=234) {
            bind(r,0x2bf,rp);
            put(rp,0x18,static_cast<uint16_t>(guid==235?65535:guid-200));
            return r;
        }
        return nullptr;
    };
    void* priorLookup=methods[3];
    methods[3]=reinterpret_cast<void*>(+find);
    auto* loop=base+(isSteam?0x2044bee:0x204123e);
    for (unsigned excluded:{0u,1u}) for (unsigned length:{0u,1u,8u,9u,32u,37u,39u}) {
        put(entryData,0x18,ids+length);
        directory[0x15b1]=static_cast<Byte>(excluded);
        Byte root[24]{};
        put(root,0,root);
        put(root,8,root);
        Byte* buckets[128];
        for (auto& b:buckets) b=root;
        put(directory,0x240,1.0f);
        put(directory,0x248,root);
        put(directory,0x250,uint64_t{});
        put(directory,0x258,buckets);
        put(directory,0x260,buckets+128);
        put(directory,0x268,buckets+128);
        put(directory,0x270,uint64_t{63});
        put(directory,0x278,uint64_t{64});
        inserted=0;
        VERIFY(RunChildSet(loop,directory)==64);
        unsigned expected{};
        for (unsigned j=0;j<length;++j) {
            if ((excluded && (j==3 || j==4)) || (j>=32 && j!=35)) continue;
            uint16_t key{};
            VERIFY(expected<inserted);
            memcpy(&key,setNodes[expected++]+0x10,2);
            VERIFY(key==(j==35?65535:j));
        }
        uint64_t count{};
        memcpy(&count,directory+0x250,8);
        VERIFY(expected==inserted && count==expected);
        for (uint16_t j=0;j<32;++j) {
            auto exists=children::eligible(directory,j);
            VERIFY(exists && *exists==(j<length && !(excluded && (j==3 || j==4))));
        }
        VERIFY(!children::eligible(directory,65535));
        // Verify the actual linked set, including the two ends of each
        // bucket. Allocation order alone does not establish membership.
        auto next=[](Byte* node,unsigned offset) {
            Byte* value{};
            memcpy(&value,node+offset,8);
            return value;
        };
        auto* current=root;
        for (unsigned j=0;j<=expected;++j) {
            auto* previous=current;
            current=next(previous,0);
            VERIFY(current && next(current,8)==previous && (current==root)==(j==expected));
        }
        for (unsigned j=0;j<expected;++j) {
            auto* node=setNodes[j];
            uint64_t hash=14695981039346656037ull;
            for (auto k:{0x10,0x11}) hash=(hash^node[k])*1099511628211ull;
            auto** bucket=buckets+2*(hash&63);
            current=bucket[1];
            for (unsigned n=0;n<expected && current!=node && current!=bucket[0];++n)
                current=next(current,8);
            VERIFY(current==node);
        }
        Byte owner[0x370]{};
        allocated=0;
        VERIFY(RunChildFactory(base+(isSteam?0x18c5c73:0x18c22b3),owner)==64);
        for (unsigned j=0;j<8;++j) {
            Byte* value{};
            memcpy(&value,owner+8+8*j,8);
            VERIFY(bool(value)==(j<length && !(excluded && (j==3 || j==4))));
        }
    }
    methods[3]=priorLookup;
    return 0;
}
int factory(const nmb_test::OfflineImage& file,bool isSteam,void** methods) {
    auto* base=file.base;
    auto* code=base+(isSteam?0x39c0:0);
    const auto cell=isSteam?0x62da320u:0x62d5050u;
    identity=code+0x18ca83f;
    Byte directory[0x15c0]{},sentinel[24]{},owner[0x370]{};
    Byte eligibility[9][24]{},guids[9][24]{};
    Byte *first[2]{},*second[2]{};
    put(directory,0x208,sentinel);
    put(directory,0x218,first);
    put(directory,0x248,sentinel);
    put(directory,0x258,second);
    VERIFY(install(file,cell,directory));
    VERIFY(MH_Initialize()==MH_OK);
    auto hook=[&](Byte* address,auto fn) {
        return MH_CreateHook(address,reinterpret_cast<void*>(fn),nullptr)==MH_OK;
    };
    VERIFY(hook(base+(isSteam?0x43d5968:0x43d2088),allocateForFactory));
    VERIFY(hook(code+0x18ca3b0,constructChild));
    VERIFY(hook(base+(isSteam?0x2044cbd:0x204130d),PrioritySortExit));
    VERIFY(hook(code+0x18ca862,PrioritySortExit) && hook(code+0x18c2384,PrioritySortExit));
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    auto build=[&](unsigned mask,Byte nodes[][24],Byte** bucket) {
        bucket[0]=bucket[1]=sentinel;
        for (uint16_t j=0;j<=8;++j) if (mask&(1u<<j)) {
            put(nodes[j],8,bucket[1]);
            put(nodes[j],0x10,j);
            put(nodes[j],0x14,(bucket==first?1000u:9000u)+j);
            if (bucket[0]==sentinel) bucket[0]=nodes[j];
            bucket[1]=nodes[j];
        }
    };
    for (unsigned bits=0;bits<256;++bits) for (unsigned links:{0u,255u,bits,255u^bits}) {
        build(bits|256u,eligibility,second);
        build(links|256u,guids,first);
        memset(owner,0xaa,sizeof owner);
        memset(childStorage,0xcc,sizeof childStorage);
        allocated=0;
        VERIFY(RunChildFactory(code+0x18c22b3,owner)==64);
        unsigned count{};
        for (unsigned j=0;j<8;++j) {
            Byte* child{};
            memcpy(&child,owner+8+8*j,8);
            if (!(bits&(1u<<j))) { VERIFY(!child); continue; }
            VERIFY(child==childStorage[count++]);
            Byte* parent{};
            uint32_t cached{},guid{};
            memcpy(&parent,child+0x9a0,8);
            memcpy(&cached,child+0x9a8,4);
            memcpy(&guid,child+0x9ac,4);
            VERIFY(parent==owner && cached==(0xcccc0000u|j) && guid==((links&(1u<<j))?1000u+j:0));
        }
        VERIFY(count==allocated && owner[7]==0xaa && owner[0x48]==0xaa);
    }
    build(256u,guids,first);
    VERIFY(sessionLinks(base,isSteam,directory,methods)==0);
    VERIFY(sessionSet(base,isSteam,directory,methods)==0);
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    DWORD old{},ignored{};
    VERIFY(VirtualProtect(base+cell,8,PAGE_READWRITE,&old));
    put(base,cell,uintptr_t{});
    VERIFY(VirtualProtect(base+cell,8,old,&ignored));
    identity=nullptr;
    return 0;
}
int children(Byte* base,bool steam) {
    using Select=void*(*)(void*,uint16_t);
    auto select=reinterpret_cast<Select>(base+(steam?0x18c6f50:0x18c3590));
    // Bypass only the two constructors in the private image. The lookup
    // runs unchanged including its TLS epoch checks and static pointer read.
    auto* cells=base+(steam?0x6420060:0x641ae30);
    Byte saved[32]{},fallback{},tokens[9]{};
    memcpy(saved,cells,sizeof saved);
    DWORD old{},ignored{};
    VERIFY(VirtualProtect(cells,sizeof saved,PAGE_READWRITE,&old));
    put(cells,0,INT32_MIN);
    put(cells,0x10,INT32_MIN);
    put(cells,0x18,&fallback);
    VERIFY(VirtualProtect(cells,sizeof saved,old,&ignored));
    Byte owner[0x370]{};
    for (unsigned j=0;j<9;++j) put(owner,8+8*j,tokens+j);
    for (unsigned raw=0;raw<65536;++raw) {
        auto expected=raw<8?tokens+raw:&fallback;
        VERIFY(select(owner,static_cast<uint16_t>(raw))==expected);
    }
    for (uint16_t j=0;j<8;++j) {
        put(owner,8+8*j,uintptr_t{});
        VERIFY(select(owner,j)==&fallback);
    }
    VERIFY(VirtualProtect(cells,sizeof saved,PAGE_READWRITE,&old));
    memcpy(cells,saved,sizeof saved);
    VERIFY(VirtualProtect(cells,sizeof saved,old,&ignored));
    return 0;
}
int check(Byte* base,bool steam) {
    VERIFY(children(base,steam)==0);
    auto* code=base+(steam?0x39c0:0);
    VERIFY(MH_Initialize()==MH_OK);
    for (auto exit:{0x18c995a,0x18c9a0f})
        VERIFY(MH_CreateHook(code+exit,reinterpret_cast<void*>(&endScan),nullptr)==MH_OK);
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    Byte property[0x11b0]{},record[0x188]{},type[0x28]{};
    Item items[32][2][3]{};
    Pair pairs[33]{};
    for (unsigned j=0;j<32;++j) for (unsigned air=0;air<2;++air) {
        auto* list=items[j][air];
        list[0]={17,1,2};
        list[1]={air || j%3==2 ? 42u:777u,100,air?2.f:3.f};
        list[2]={list[1].guid,200,7};
        const auto scale=static_cast<float>(j+1+40*air);
        (air?pairs[j].air:pairs[j].ground)={{list,3},scale};
        if (j>=8) continue;
        auto* row=property+(air?0xff0+0x38*j:0xdf0+0x40*j);
        put(row,0,list);
        put(row,8,list+3);
        put(row,0x34,scale);
    }
    const std::span<const Pair> all(pairs);
    Projection eight(all.first(8)),full(all.first(32)),small(all.first(7)),large(all);
    VERIFY(!small.select(0,4,0) && !large.adjust(0,0,0) && !eight.adjust(257,42,1) &&
        !eight.select(0x80000001u,4,1));
    for (unsigned mask=0;mask<256;++mask) {
        put(record,0x184,mask);
        for (auto guid:{17u,42u,777u,99u}) {
            put(record,0x134,1.25f);
            VERIFY(RunDefense(code+0x18c9884,record,property,nullptr,guid)==73);
            float actual{};
            memcpy(&actual,record+0x134,4);
            VERIFY(eight.adjust(mask,guid,1.25f)==actual && full.adjust(mask,guid,1.25f)==actual);
            // Continue from the native result without applying air factors twice
            // or resuming after a terminating ground hit.
            for (auto extra:{0x100u,0x80000000u,0x80000100u}) {
                VERIFY(!eight.continueScan(mask|extra,guid,actual));
                VERIFY(full.continueScan(mask|extra,guid,actual)==full.adjust(mask|extra,guid,1.25f));
            }
        }
        for (auto kind:{0u,3u,4u,5u,65535u}) for (float amount:{-10.5f,11.75f,
            std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()}) {
            put(type,0x10,static_cast<uint16_t>(kind));
            put(type,0x20,amount);
            put(record,0x130,0xffffffffu);
            put(record,0x154,0xffffffffu);
            VERIFY(RunDefense(code+0x18c9962,record,property,type,0)==73);
            uint32_t defenseMode{};
            memcpy(&defenseMode,record+0x154,4);
            for (auto* projection:{&eight,&full}) {
                auto selected=projection->select(mask,static_cast<uint16_t>(kind),amount);
                VERIFY(selected && selected->mode==defenseMode && selected->amount==record[0x152] &&
                    record[0x130]==1 && record[0x131]==0);
            }
        }
    }
    Byte untouched[sizeof record];
    memcpy(untouched,record,sizeof record);
    VERIFY(RunDefense(code+0x18c9962,record,property,nullptr,0)==73 &&
        !memcmp(record,untouched,sizeof record));
    memset(property,0,sizeof property);
    Pair empty[8]{};
    Projection none(empty);
    put(record,0x184,255u);
    put(record,0x134,3.25f);
    VERIFY(RunDefense(code+0x18c9884,record,property,nullptr,42)==73);
    float unchanged{};
    memcpy(&unchanged,record+0x134,4);
    VERIFY(unchanged==3.25f && none.adjust(255,42,3.25f)==unchanged);
    memset(items,0,sizeof items);
    VERIFY(full.adjust(0x80000101u,42,1)==6 && full.adjust(0x80000001u,42,1)==4);
    for (unsigned i=8;i<32;++i) {
        auto ground=full.select(1u<<i,3,1),air=full.select(1u<<i,4,1);
        VERIFY(ground && ground->amount==i+1 && air && air->amount==i+41);
        VERIFY(full.adjust(1u<<i,42,1)==(i%3==2?3.f:2.f));
    }
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    return 0;
}
}
