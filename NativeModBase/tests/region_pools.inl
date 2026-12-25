#include "../region_pools.h"
#include "../region_bounds.h"
#include "../region_newspaper.h"
#include "../region_happiness.h"
#include <intrin.h>
#include <cstdlib>

// Runs in a separate process against a hash-checked private image. The
// native lookup, scope, session -> region traversal and selector all run.
namespace pool_test {
using namespace nmb::region;
using Byte=unsigned char;
__declspec(thread) Byte storage[0x2000]{};
template<class T> void put(Byte* base,size_t offset,T value) {
    memcpy(base+offset,&value,sizeof value);
}
bool install(const nmb_test::OfflineImage& image,size_t offset,void* value) {
    if (!image.Contains(offset,8)) return false;
    uintptr_t before{};
    memcpy(&before,image.base+offset,8);
    DWORD old{},ignored{};
    if (before || !VirtualProtect(image.base+offset,8,PAGE_READWRITE,&old)) return false;
    put(image.base,offset,value);
    return VirtualProtect(image.base+offset,8,old,&ignored)!=FALSE;
}
Byte happinessAsset[64]{},tourism[64]{},session[64]{},regionAsset[64]{};
bool missing{};
Byte buildingAsset[64]{},paper[64]{};
bool missingPaper{};
void* lookup(void*,uint32_t guid) {
    if (guid==0x1e8915) return tourism;
    if (guid==141576) return happinessAsset;
    if (guid==111) return session;
    if (guid==333) return buildingAsset;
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
int decimal(const char* text) {
    ++numbers;
    return std::atoi(text);
}
const SpecialistPool* zeroRow() {
    ++defaults;
    static constexpr SpecialistPool zero{};
    return &zero;
}
#include "region_cities.inl"
int items(const nmb_test::OfflineImage& file,bool steam) {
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
    VERIFY(replace(0x51370,fold));
    VERIFY(replace(steam?0x43f1ee0:0x43ee600,decimal));
    VERIFY(replace(steam?0x2102220:0x20fe870,zeroRow));
    VERIFY(replace(steam?0x43f3c8c:0x43f03ac,realNumber));
    VERIFY(replace(steam?0x2269d50:0x22663a0,defaultConfig));
    VERIFY(replace(steam?0x2269750:0x2265da0,defaultSize));
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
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
    VERIFY(defaults==3 && numbers==49 && folded>0);
    VERIFY(readCities(file,steam,reader,root)==0);
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK);
    VERIFY(MH_Uninitialize()==MH_OK);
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
                bool queried=false;
                VERIFY(!config.evaluate({999.f,77,bad},10,[&](uint32_t){queried=true;return 0;}));
                VERIFY(!queried);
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
int run(const nmb_test::OfflineImage& file,bool steam,bool expanded=false) {
    if (expanded) {
        nmb::HookRegistry registry;
        nmb::region::bounds::Plan plan(file.base,steam);
        VERIFY(MH_Initialize()==MH_OK && plan.reserve(registry));
        VERIFY(plan.install(registry)==MH_OK && MH_Uninitialize()==MH_OK);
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
    Byte meta[0x60]{},context[0x210]{},manager[0x70]{},area[0x100]{},rating[0x200]{};
    Byte sessionData[32]{},regionData[32]{},visitor[16]{};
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
    put(area,0x58,rating);
    VERIFY(install(file,steam?0x62da330:0x62d5060,&table));
    VERIFY(install(file,steam?0x62bc260:0x62b6f80,meta+8));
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
    VERIFY(items(file,steam)==0);
    // Seed only the reserved test TLS range verified above.
    put(storage,tls+0x1568-start,meta);
    put(storage,tls+0x1580-start,context);
    put(storage,tls+0x15a8-start,area);
    VERIFY(buildingMasks(file,steam,regionData,expanded)==0);
    const int result=happiness(file,steam,area,rating,regionData);
    for (auto off:{0x1568,0x1580,0x15a8}) put(storage,tls+off-start,uintptr_t{});
    VERIFY(clear() && result==0);
    VERIFY(news::test(file,steam)==0);
    return 0;
}
}
