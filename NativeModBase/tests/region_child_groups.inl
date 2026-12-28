namespace groups {
#include "region_requests.inl"
extern "C" uint32_t RunRequest(Byte*,Byte*,const uint16_t*);
extern "C" uint32_t RequestMask(),RequestCovered(),RequestRejected();
Byte assets[2][64]{},properties[2][48]{},info[2][32]{},region[32][64]{},definition[32][0x2000]{};
namespace rx=nmb::region::xml;
using Text=Byte(*)(void*,const char*,void*);
Text originalText{};
RegionTable::Conversion conversion{};
Byte text(void* reader,const char* key,void* out) {
    auto result=originalText(reader,key,out);
    if (result) rx::Capture::regionText(conversion,_ReturnAddress(),out);
    return result;
}
void reset(void*) {}
const void* blank(void*) {
    static Byte empty[0x2000]{};
    return empty;
}
bool parse(Byte* base,const RegionTable& names,const rx::Choice& choice,Byte* target,
           const char* field,const char* name,uint16_t expected) {
    struct Node {
        uintptr_t unused{};
        const char* key;
        const char* value{};
        int32_t mode{-1};
        int32_t pad{};
        Node* child{};
        Node* next{};
    };
    Node root{0,"Extra"},item{0,field,name};
    root.child=&item;
    Byte input[0x140]{};
    void* stack[8]{};
    static void* vtable[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(reset)};
    put(input,8,stack);
    put(input,0x10,stack);
    put(input,0x18,stack+8);
    put(input,0x20,&root);
    put(input,0x138,&root);
    input[0x91]=1;
    put(target,0,vtable);
    put(target,choice.offset,uint16_t{UINT16_MAX});
    auto invoke=reinterpret_cast<rx::Reader>(base+choice.reader);
    return rx::Capture::choice(names,base,choice,target,[&]{return invoke(target,input);}) &&
        children::read<uint16_t>(target,choice.offset)==expected &&
        children::read<void*>(input,0x20)==&root && children::read<void*>(input,0x10)==stack;
}
Byte levelAsset[64]{},level[0x50]{},needAsset[64]{},need[0x20]{};
bool withLevel{};
Byte worldAsset[64]{},worldProperty[0x90]{};
Byte* swapContext{};
Byte* entries[]{assets[0],assets[1]};
struct Range {Byte **begin,**end;} range{};
Range buildingRange{};
Range* enumerate(void*,uint32_t key) {
    if (key==0x16b) return &buildingRange;
    if (key!=0x312) std::abort();
    return &range;
}
uint32_t regionMask=UINT32_MAX;
bool revokeLookup{};
void* asset(void*,uint32_t id) {
    if (revokeLookup && id==1031) {
        revokeLookup=false;
        return reinterpret_cast<void*>(uintptr_t{1});
    }
    if (id==0x2bf44) return batch::settingsAsset;
    if (id==765) return batch::profileAsset;
    if (id==766) return batch::consumption::participantAsset;
    if (id>=600 && id<=602) return batch::sessionAssets[id-600];
    if (id==222) {
        if (swapContext) put(swapContext,0xd0,uintptr_t{});
        return worldAsset;
    }
    if (id>=1000 && id<=1031) return (regionMask&(1u<<(id-1000)))?region[id-1000]:nullptr;
    if (withLevel && id==118745) return levelAsset;
    if (withLevel && id==66) return needAsset;
    if (id==122785) return assets[0];
    if (id==15000082) return assets[1];
    return nullptr;
}
int fixedBindings(Byte* base,bool steam,Byte* manager,Byte* parent) {
    using namespace nmb::region::children;
    RegionTable catalog;
    VERIFY(RegionTable::makeFixed(base,steam,catalog) && catalog.count==24);
    const auto& choice=(steam?rx::steam:rx::ubisoft).choices[0];
    VERIFY(parse(base,catalog,choice,definition[8],"RegionID","Mod4",8));
    VERIFY(parse(base,catalog,choice,definition[31],"RegionID","Mod27",31));
    // Both manager indices still contain all ordinals. Only the registry
    // can disprove a stale candidate here, even after a previous success.
    Group group(base,steam?children::steam:children::ubisoft);
    Source source{parent,manager,0};
    Byte owner[0x370];
    memcpy(owner,parent,sizeof owner);
    // Even an all-ones Building mask must not fill unbound Region slots.
    Byte record[64]{},standard[32]{},filter[112]{},building[128]{};
    Byte* records[]{record};
    bind(record,3,standard);
    put(record,10,uint16_t{0x16b});
    put(record,12,uint16_t{0x114});
    put(record,0x18,+filter);
    put(record,0x20,+building);
    put(record,0x28,uint64_t{3});
    put(standard,0x10,4711u);
    put(building,0x70,UINT32_MAX);
    filter[anno1800::game::RegionBuildingFilter::flag4.offset]=1;
    buildingRange={records,records+1};
    nmb::region::bounds::SearchWindow window;
    auto& layout=steam?buildings::steam:buildings::ubisoft;
    auto registry=children::read<const void*>(base,layout.registry);
    constexpr uint16_t sequence[]{0,8,31,0};
    for (auto active:sequence) {
        ++source.generation;
        regionMask=0xffu|(active?(1u<<active):0u);
        VERIFY(window.refresh(base,layout,{manager,registry,source.generation,0xffffff00u},true)==bool(active));
        VERIFY(window.indexed(base,layout)==(regionMask&0xffffff00u));
        for (uint16_t i=8;i<32;++i)
            VERIFY(window.query(base,layout,nullptr,manager,i,0,1,0,0,0)==(active==i?4711u:0u));
        auto indexed=[&]{return buildings::indexedMask(base,steam,manager,[]{return true;});};
        VERIFY(indexed()==(regionMask&0xffffff00u));
        if (active) {
            auto offset=choice.offset;
            put(definition[active],offset,uint16_t{1});
            VERIFY(!indexed());
            put(definition[active],offset,active);
            revokeLookup=true;
            VERIFY(!buildings::indexedMask(base,steam,manager,[]{return revokeLookup;}) && !revokeLookup);
            // The AI Session set may be empty even with a valid Region asset.
            auto previous=children::read<uint64_t>(manager,0x250);
            put(manager,0x250,uint64_t{});
            VERIFY(indexed()==(1u<<active));
            put(manager,0x250,previous);
        }
        auto bindings=Bindings::collect(base,steam,source,catalog);
        VERIFY(bindings && bindings->identities().size()==(active?1u:0u));
        auto baseline=issued-released;
        VERIFY(bindings->build(group,source) && intact());
        VERIFY(issued-released==baseline+(active?23u:0u));
        for (const auto& row:catalog.rows) {
            Identity id{1000u+row.ordinal,row.ordinal};
            auto child=group.get(source,id);
            if (row.ordinal!=active) {
                VERIFY(!child);
                continue;
            }
            auto entry=bindings->identities().front();
            VERIFY(entry.ordinal==active && entry.guid==id.guid && row.id==active+4);
            VERIFY(child && identity(child,parent,active,id.guid));
            VERIFY(!group.get(source,{row.id,active}));
            VERIFY(!group.get({parent,manager,source.generation+1},id));
        }
        VERIFY(group.closing(source) && intact() && issued-released==baseline);
        for (auto id:bindings->identities()) VERIFY(!group.get(source,id));
        VERIFY(!memcmp(owner,parent,sizeof owner));
    }
    buildingRange={};
    regionMask=UINT32_MAX;
    return 0;
}
int run(Byte* base,bool steam,Byte* manager,void** methods,Byte* parent,Make make,Reset destroy) {
    using namespace nmb::region::children;
    auto oldLookup=methods[3],oldRange=methods[5];
    const auto& layout=steam?rx::steam:rx::ubisoft;
    conversion.compare=reinterpret_cast<decltype(conversion.compare)>(base+layout.compare);
    RegionTable names;
    for (unsigned i=0;i<24;++i) {
        NmbRegionAddition row{"test","",uint16_t(12+i),uint16_t(8+i)};
        sprintf_s(row.name,"Extra%02u",i);
        VERIFY(names.append(&row,1));
    }
    methods[3]=reinterpret_cast<void*>(&asset);
    methods[5]=reinterpret_cast<void*>(&enumerate);
    auto build=reinterpret_cast<Reset>(base+(steam?0xfb4b990:0x72d6790));
    auto init=reinterpret_cast<Reset>(base+(steam?0x18ceb70:0x18cb1b0));
    using Find=Byte*(*)(Byte*,uint64_t);
    auto find=reinterpret_cast<Find>(base+(steam?0x145e830:0x145ae70));
    auto fallback=base+(steam?0x62d7048:0x62d1d70);
    BuildingSelection selection(base,steam);
    Byte heads[5][48]{};
    Byte* buckets[5][16]{};
    unsigned index=0;
    for (auto off:{0x458,0x548,0x588,0x608,0x788}) {
        auto map=manager+off;
        auto head=heads[index];
        auto slots=buckets[index++];
        put(head,0,head);
        put(head,8,head);
        for (int j=0;j<16;++j) slots[j]=head;
        put(map,0,1.0f);
        put(map,8,head);
        put(map,24,slots);
        put(map,32,slots+16);
        put(map,40,slots+16);
        put(map,48,uint64_t{7});
        put(map,56,uint64_t{8});
    }
    uint32_t scholar[]{118745},standard[]{15000000,15000001,15000002,15000003,15000004};
    for (unsigned j=0;j<32;++j) bind(region[j],0x2bf,definition[j]);
    VERIFY(fixedBindings(base,steam,manager,parent)==0);
    for (int i=0;i<2;++i) {
        auto data=i?standard:scholar;
        auto last=i?standard+5:scholar+1;
        put(info[i],0x10,i?15000082u:122785u);
        put(properties[i],0x10,data);
        put(properties[i],0x18,last);
        put(properties[i],0x20,last);
        bind(assets[i],3,info[i]);
        put(assets[i],10,uint16_t{0x312});
        put(assets[i],0x18,properties[i]);
        put(assets[i],0x28,uint64_t{2});
    }
    auto previous=read<Byte*>(parent,0x50);
    auto oldConfig=read<Byte*>(parent,0x360);
    Byte sentinel[48]{},building[0x1e0]{},config[0x380]{};
    put(sentinel,0,building);
    put(building,0,sentinel);
    put(building,0x10,971u);
    put(building,0x160,66u);
    put(building,0x16c,1);
    put(parent,0x50,sentinel);
    put(parent,0x58,uint64_t{1});
    put(parent,0x360,config);
    range={entries,entries+2};
    for (uint16_t j=0;j<32;++j) {
        auto name=j<8?RegionTable::fixed[j]:names.rows[j-8].name;
        VERIFY(parse(base,names,layout.choices[0],definition[j],"RegionID",name,j));
        put(building,0x184,1u<<j);
        for (auto& property:properties)
            VERIFY(parse(base,names,layout.choices[3],property,"Regional",name,j));
        build(manager);
        VERIFY(intact() && read<uint64_t>(manager,0x618)==1);
        auto child=make(acquire(0x9b0),parent,j);
        init(child);
        VERIFY(intact() && read<uint64_t>(child,0x3d8)==(j==1?2u:1u));
        for (unsigned k=0;k<5;++k) {
            auto row=find(child,uint64_t(k)<<32);
            VERIFY(row!=fallback && read<uint32_t>(row,0x1c4)==standard[k]);
            VERIFY(read<uint16_t>(row,0x1e4)==k && !read<unsigned>(row,0x1e0));
            // The real level asset is absent. Supply only the downstream
            // weights to distinguish visiting all rows from selecting one.
            put(row,0x14c,k==0?0.0f:1.0f);
            put(row,0x150,66u+k);
            put(row,0x1a8,1);
            put(row,0x1c8,401u+k);
            put(row,0x1dc,1);
        }
        VERIFY(find(child,uint64_t{5}<<32)==fallback);
        auto second=find(child,1);
        if (j==1) {
            VERIFY(second!=fallback && read<unsigned>(second,0x1c4)==118745);
            put(second,0x14c,1.0f);
            put(second,0x150,100u);
            put(second,0x1a8,1);
        } else VERIFY(second==fallback);
        put(child,8,123u);
        VERIFY(selection.refresh(child) && read<unsigned>(child,8)==123);
        VERIFY(read<uint64_t>(child,0x2e8)==(j==1?6u:5u));
        put(find(child,0),0x14c,1.0f);
        VERIFY(selection.refresh(child) && read<unsigned>(child,8)==971);
        destroy(child);
        release(child,0x9b0);
        VERIFY(intact());
    }
    // Two simultaneous regions, with different level counts. Moderate
    // has no scholar group here, while the extra starts with the scholar.
    // A single synthetic level requirement now feeds the actual weight
    // producer. No writes to the constructed source row in this case.
    Byte requirement[0x60]{};
    put(requirement,0,66u);
    put(requirement,8,0.25f);
    put(requirement,0x28,1u);
    requirement[0x58]=1;
    bind(levelAsset,0x313,level);
    put(level,0x10,requirement);
    put(level,0x18,requirement+sizeof requirement);
    put(level,0x20,requirement+sizeof requirement);
    bind(needAsset,0x316,need);
    need[0x1c]=1;
    Byte end[48]{};
    Byte* empty[]{end,end};
    put(manager,0x3e0,end);
    put(manager,0x3f0,empty);
    put(building,0x184,1u<<31);
    withLevel=true;
    VERIFY(parse(base,names,layout.choices[3],properties[0],"Regional","Extra23",31));
    VERIFY(parse(base,names,layout.choices[3],properties[1],"Regional","Moderate",1));
    build(manager);
    VERIFY(read<uint64_t>(manager,0x618)==2);
    auto moderate=make(acquire(0x9b0),parent,1);
    init(moderate);
    VERIFY(find(moderate,1)==fallback && read<unsigned>(find(moderate,0),0x1c4)==standard[0]);
    Group group(base,steam?children::steam:children::ubisoft);
    Source source{parent,manager,17};
    Identity ids[]{{1031,31},{1008,8}};
    auto bindings=Bindings::collect(base,steam,source,names);
    VERIFY(bindings && !bindings->build(group,{parent,manager,18}));
    VERIFY(bindings->build(group,source));
    Byte context[0xe0]{};
    put(context,0xd0,parent);
    put(context,0xbc,222u);
    put(context,0xc0,uint16_t{8});
    auto resolve=[&]{return bindings->resolve(group,source,context);};
    VERIFY(!resolve()); // Missing Session property and a cached sentinel.
    auto request=[&](Identity target,std::span<const SessionEntry> list){
        return bindings->request(group,source,target,list);
    };
    auto native=[&](uint16_t ordinal,std::span<const SessionEntry> list){
        Byte storageList[0xa8]{};
        if (list.size()>10) put(storageList,0,list.data());
        else if (!list.empty()) memcpy(storageList,list.data(),list.size_bytes());
        put(storageList,0xa0,static_cast<int>(list.size()));
        return RunRequest(base+(steam?0x18bf420:0x18bba60),storageList,&ordinal);
    };
    SessionEntry flagged{222,0x20,0,0};
    for (auto size:{0u,1u,10u,11u}) {
        SessionEntry rows[11]{};
        if (size) rows[size-1]=flagged;
        std::span<const SessionEntry> list(rows,size);
        VERIFY(native(8,list)==(size?0u:UINT32_MAX));
        VERIFY(request(ids[1],list)==256u);
        for (uint16_t j=0;j<8;++j) VERIFY(native(j,list)==(1u<<j));
    }
    VERIFY(!request({1031,8},{}) && !request({1001,1},{}) && !request({1008,32},{}));
    VERIFY(!bindings->request(group,{parent,manager,18},ids[1],{}));
    bind(worldAsset,0x2c0,worldProperty);
    put(worldProperty,0x10,999u);
    VERIFY(!resolve());
    VERIFY(native(8,{&flagged,1})==0u && request(ids[1],{&flagged,1})==256u);
    put(worldProperty,0x10,1008u);
    for (unsigned flags=0;flags<256;++flags) {
        SessionEntry rows[11]{};
        rows[10]={222,flags,0,0};
        VERIFY(native(8,rows)==((flags&32)?0u:UINT32_MAX));
        VERIFY(request(ids[1],rows)==((flags&32)?0u:256u));
        VERIFY(request(ids[0],rows)==0x80000000u);
    }
    put(worldProperty,0x10,1001u);
    put(definition[1],0x18,uint16_t{8});
    VERIFY(native(8,{&flagged,1})==0u && !request(ids[1],{&flagged,1}));
    put(definition[1],0x18,uint16_t{1});
    put(worldProperty,0x10,1008u);
    auto eight=resolve();
    VERIFY(eight && eight->ordinal==8 && eight->guid==1008);
    VERIFY(!bindings->resolve(group,{parent,manager,18},context));
    swapContext=context;
    VERIFY(!resolve() && !read<Byte*>(context,0xd0));
    swapContext=nullptr;
    put(context,0xd0,parent);
    put(worldProperty,0x10,1031u);
    VERIFY(!resolve());
    put(context,0xc0,uint16_t{31});
    VERIFY(native(31,{&flagged,1})==0u && request(ids[0],{&flagged,1})==0u);
    VERIFY(native(8,{&flagged,1})==UINT32_MAX && request(ids[1],{&flagged,1})==256u);
    auto high=resolve();
    VERIFY(high && high->guid==1031 && high->ordinal==31);
    put(context,0xc0,uint16_t{1});
    put(worldProperty,0x10,1001u);
    VERIFY(!resolve()); // Original slot remains on the original path.
    put(context,0xc0,uint16_t{31});
    put(worldProperty,0x10,1031u);
    auto last=group.get(source,ids[0]);
    auto absent=group.get(source,ids[1]);
    VERIFY(last && absent);
    put(definition[31],0x18,uint16_t{1});
    VERIFY(!request(ids[0],{}));
    VERIFY(!selection.initialize(group,source,ids[0]) && !read<uint64_t>(last,0x3d8));
    VERIFY(parse(base,names,layout.choices[0],definition[31],"RegionID","Extra23",31));
    put(building,0x16c,-1);
    VERIFY(request(ids[0],{})==0x80000000u);
    VERIFY(!selection.initialize(group,source,ids[0]) && !read<uint64_t>(last,0x3d8));
    put(building,0x16c,1);
    VERIFY(!selection.initialize(group,{parent,manager,16},ids[0]));
    VERIFY(selection.initialize(group,source,ids[0]));
    VERIFY(read<unsigned>(find(last,0),0x1c4)==scholar[0] && find(last,1)==fallback);
    auto produced=find(last,0);
    VERIFY(read<uint32_t>(produced,0x1a8)==1 && read<uint32_t>(produced,0x148)==1);
    VERIFY(read<float>(produced,0x14c)==0.25f && read<uint32_t>(produced,0x150)==66);
    VERIFY(read<uint32_t>(last,8)==971 && read<uint64_t>(last,0x2e8)==1);
    VERIFY(find(last,uint64_t{1}<<32)==fallback && selection.initialize(group,source,ids[0]));
    produced=find(last,0);
    VERIFY(produced!=fallback && read<uint32_t>(produced,0x1a8)==1 &&
        read<float>(produced,0x14c)==0.25f && read<uint32_t>(produced,0x150)==66);
    VERIFY(read<uint32_t>(last,8)==971 && read<uint64_t>(last,0x2e8)==1 && read<uint64_t>(last,0x3d8)==1);
    VERIFY(selection.initialize(group,source,ids[1]) && find(absent,0)==fallback);
    // Start from the manager built by the original Regional XML readers.
    // The producer writes 12 bytes including padding, with no count.
    using ResolveLevel=Byte*(*)(Byte*,uint32_t);
    auto resolveLevel=reinterpret_cast<ResolveLevel>(base+(steam?0x18c7100:0x18c3740));
    Byte key[12]{};
    VERIFY(resolveLevel(key,999999)==key && read<uint16_t>(key,0)==0xffff &&
        read<uint16_t>(key,8)==0xffff);
    VERIFY(resolveLevel(key,scholar[0])==key && read<uint16_t>(key,0)==31 &&
        read<uint32_t>(key,4)==0 && read<uint16_t>(key,8)==0);
    using Collect=void(*)(void*,uint32_t,Byte*);
    auto collect=reinterpret_cast<Collect>(base+(steam?0x148cb80:0x14891c0));
    UnlockRequirement merged[4]{};
    struct List {UnlockRequirement *first,*last,*end;} output{merged,merged,merged+4};
    Byte sourceRows[4*20]{};
    for (unsigned j=0;j<4;++j) {
        auto row=sourceRows+20*j;
        put(row,0,j==1?2u:0u);
        memcpy(row+4,key,sizeof key);
        put(row,16,j==0?-5:j==1?99:j==2?7:2);
    }
    auto oldSlots=read<Byte**>(parent,0x60);
    auto oldMask=read<uint64_t>(parent,0x78);
    Byte* slots[]{building,building};
    put(parent,0x60,slots);
    put(parent,0x78,uint64_t{});
    for (size_t count:{2u,4u}) {
        output.last=merged;
        if (count==2) memcpy(building+0x1b0,sourceRows,40);
        else put(building,0x1b0,sourceRows);
        put(building,0x1d8,count);
        collect(&output,971,parent);
        VERIFY(output.last==merged+1 && merged[0].threshold==(count==2?-5:7));
        auto unlock=bindings->unlock(group,source,merged[0]);
        VERIFY(unlock && unlock->region.guid==1031 && unlock->levelGuid==scholar[0]);
        VERIFY(request(unlock->region,{})==0x80000000u);
        VERIFY(request(unlock->region,{&flagged,1})==0u);
    }
    memset(building+0x1b0,0,48);
    put(parent,0x60,oldSlots);
    put(parent,0x78,oldMask);
    auto badRequirement=merged[0];
    badRequirement.ordinal=8;
    VERIFY(!bindings->unlock(group,source,badRequirement));
    badRequirement=merged[0];
    badRequirement.level=1;
    VERIFY(!bindings->unlock(group,source,badRequirement));
    badRequirement.level=0xffff;
    VERIFY(!bindings->unlock(group,source,badRequirement));
    badRequirement=merged[0];
    badRequirement.group=1;
    VERIFY(!bindings->unlock(group,source,badRequirement));
    put(produced,0x1c4,standard[0]);
    VERIFY(!bindings->unlock(group,source,merged[0]));
    put(produced,0x1c4,scholar[0]);
    VERIFY(read<unsigned>(find(moderate,0),0x1c4)==standard[0]);
    group.retire();
    VERIFY(!resolve() && !request(ids[1],{}));
    // Claims beyond the published range cannot create children even
    // when the engine has both a matching manager key and a Region.
    RegionTable narrow=names;
    narrow.count=1;
    auto restricted=Bindings::collect(base,steam,source,narrow);
    VERIFY(restricted && restricted->build(group,source));
    VERIFY(!group.get(source,ids[0]) && group.get(source,ids[1]));
    VERIFY(!restricted->resolve(group,source,context));
    group.retire();
    destroy(moderate);
    release(moderate,0x9b0);
    withLevel=false;
    reinterpret_cast<Reset>(base+(steam?0x232740:0x22f350))(manager+0x788);
    put(manager,0x3e0,uintptr_t{});
    put(manager,0x3f0,uintptr_t{});
    // New publication, five levels in the ninth Region. Check the
    // reverse level index independently of the Region lookup.
    source.generation++;
    put(building,0x184,1u<<8);
    VERIFY(parse(base,names,layout.choices[3],properties[1],"Regional","Extra00",8));
    build(manager);
    auto publication=Bindings::collect(base,steam,source,names);
    VERIFY(publication && publication->build(group,source));
    auto ninth=group.get(source,ids[1]);
    VERIFY(ninth && selection.initialize(group,source,ids[1]));
    put(parent,0x60,slots);
    put(parent,0x78,uint64_t{});
    for (unsigned j=0;j<5;++j) {
        VERIFY(resolveLevel(key,standard[j])==key && read<uint16_t>(key,0)==8 &&
               !read<uint32_t>(key,4) && read<uint16_t>(key,8)==j);
        put(building,0x1b0,0u);
        memcpy(building+0x1b4,key,sizeof key);
        put(building,0x1c0,19);
        put(building,0x1d8,uint64_t{1});
        output.last=merged;
        collect(&output,971,parent);
        VERIFY(output.last==merged+1 && merged[0].threshold==19);
        auto unlock=publication->unlock(group,source,merged[0]);
        VERIFY(unlock && unlock->region.guid==1008 && unlock->levelGuid==standard[j]);
        put(worldProperty,0x10,999u);
        VERIFY(native(8,{&flagged,1})==0u && publication->request(group,source,unlock->region,{&flagged,1})==256u);
        put(worldProperty,0x10,1008u);
        VERIFY(publication->request(group,source,unlock->region,{&flagged,1})==0u);
        auto expected=find(ninth,uint64_t(j)<<32);
        VERIFY(expected!=fallback && read<uint32_t>(expected,0x1c4)==standard[j]);
        put(expected,0x1c4,standard[(j+1)%5]);
        VERIFY(!publication->unlock(group,source,merged[0]));
        put(expected,0x1c4,standard[j]);
    }
    // The test executable reserves and checks this TLS range before
    // entering the child fixture. Restore it before any other consumer.
    auto participant=reinterpret_cast<Byte*>(*reinterpret_cast<uintptr_t*>(__readgsqword(0x58)))+0x1574;
    auto previousParticipant=read<uint16_t>(participant,0);
    Byte statistics[0x68]{},people[2*0x28]{};
    struct Point {uint32_t guid; int32_t value;} points[2][5]{};
    for (unsigned i=0;i<2;++i) {
        auto person=people+0x28*i;
        put(person,0,uint16_t(i+1));
        put(person,8,points[i]);
        put(person,16,points[i]+5);
        for (unsigned j=0;j<5;++j) points[i][j]={standard[j],i?19:18};
    }
    put(statistics,0x58,people);
    put(statistics,0x60,people+sizeof people);
    auto valuesSlot=base+(steam?0x62d5bd0:0x62d0900);
    DWORD initialProtection{},temporaryProtection{};
    VERIFY(!read<uintptr_t>(valuesSlot,0) &&
        VirtualProtect(valuesSlot,8,PAGE_READWRITE,&initialProtection));
    auto pending=[&] {return publication->pending(group,source,merged[0],{&flagged,1});};
    VERIFY(!pending());
    put(valuesSlot,0,statistics+8);
    for (unsigned j=0;j<5;++j) {
        merged[0].level=uint16_t(j);
        put(worldProperty,0x10,999u);
        put(participant,0,uint16_t{1});
        VERIFY(pending()==256u);
        put(participant,0,uint16_t{2});
        VERIFY(pending()==0u);
        put(participant,0,uint16_t{3});
        VERIFY(pending()==256u);
        put(participant,0,uint16_t{1});
        put(worldProperty,0x10,1008u);
        VERIFY(pending()==0u);
        put(worldProperty,0x10,999u);
        points[0][j].value=-2;
        merged[0].threshold=-1;
        VERIFY(pending()==256u);
        merged[0].threshold=-2;
        VERIFY(pending()==0u);
        points[0][j].value=18;
        merged[0].threshold=19;
    }
    VERIFY(batch::run(base,steam,*publication,group,source,ninth,participant,worldProperty)==0);
    VERIFY(batch::queueTest(base,steam,*publication,group,source,worldProperty,participant)==0);
    // An empty nested range must not reuse the previous lookup.
    put(worldProperty,0x10,999u);
    put(participant,0,uint16_t{2});
    VERIFY(pending()==0u);
    put(people+0x28,16,points[1]);
    VERIFY(pending()==256u);
    merged[0].threshold=0;
    VERIFY(pending()==0u);
    merged[0].threshold=19;
    put(people+0x28,16,points[1]+5);
    for (auto keyId:{0xa8u,0xa9u,0xffffu}) {
        put(people+0x28,0,uint16_t(keyId));
        put(participant,0,uint16_t(keyId));
        VERIFY(pending()==(keyId==0xa8?0u:256u));
    }
    put(participant,0,previousParticipant);
    put(valuesSlot,0,uintptr_t{});
    VERIFY(VirtualProtect(valuesSlot,8,initialProtection,&temporaryProtection));
    memset(building+0x1b0,0,48);
    put(parent,0x60,oldSlots);
    put(parent,0x78,oldMask);
    group.retire();
    range.end=entries;
    build(manager);
    for (auto off:{0x458,0x548,0x588,0x608,0x788}) {
        VERIFY(!read<uint64_t>(manager,off+16));
        memset(manager+off,0,64);
    }
    put(parent,0x50,previous);
    put(parent,0x58,uint64_t{});
    put(parent,0x360,oldConfig);
    methods[3]=oldLookup;
    methods[5]=oldRange;
    return 0;
}
}
