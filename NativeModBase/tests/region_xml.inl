#include "../region_xml.h"
#include "../free_area_access.h"
#include "../free_area_archive_hooks.h"
#include "../enum_xml_tokens.h"
#include "region_index.inl"
#include <intrin.h>
#include <barrier>

// Isolated PE images only. Supply storage and default objects in place
// of the asset manager and the uninitialized locale and heap.
namespace region_xml_test {
using namespace nmb::region;
using namespace nmb::region::xml;
using Byte=unsigned char;
alignas(16) Byte defaults[0x2000]{};
const void* getDefaults(void*) { return defaults; }
const void* regionParent=defaults;
const void* getRegionParent(void*) { return regionParent; }
const void* getTreeDefault() { return defaults; }
void reset(void*) {}
std::atomic<unsigned> allocated{},released{};
void* allocate(size_t n) { ++allocated; return std::malloc(n); }
void release(void* p) { if(p) ++released; std::free(p); }
RegionTable names;
RegionTable::Conversion game{};
Reader original[3]{},properties[4]{};
using Row=void(*)(void*,void*);
using Product=void(*)(void*,void*,const void*);
Row rows[3]{};
Product production{};

const Layout* layout{};
Byte* image{};
using Limit=nmb::region::children::Limit;
using LimitRead=void(*)(Limit*,Byte*,const Limit*);
LimitRead limitOriginal{};
TokenMask limitSites{},thirdSites{},productSites{};
Reader thirdOriginal{},productOriginal{};
Byte productMask(void* property,void* reader) {
    return Capture::tokenMask(names,image,productSites,0x30,productOriginal,property,reader);
}
Byte thirdParty(void* property,void* reader) {
    return Capture::tokenMask(names,image,thirdSites,0x10,thirdOriginal,property,reader);
}
int prepareTokens(Byte* base) {
    using nmb::enum_xml::Tokens;
    nmb::HookRegistry registry,conflict;
    VERIFY(Tokens::require(registry,base) && Tokens::require(registry,base) && registry.hooks().size()==2);
    void* other{};
    VERIFY(conflict.require({"competitor",base+0x506f0,reinterpret_cast<void*>(reset),&other}));
    VERIFY(!Tokens::require(conflict,base));
    VERIFY(registry.create_all([](const nmb::HookSpec& spec){
        return MH_CreateHook(spec.target,spec.detour,spec.original)==MH_OK;
    }));
    VERIFY(!Tokens::require(registry,base));
    return 0;
}
void limitRow(Limit* row,Byte* input,const Limit* parent) {
    Capture::limit(names,image,limitSites,row->mask,[&]{limitOriginal(row,input,parent);});
}
uint16_t convert(const void* token,uint16_t fallback) {
    return Capture::parse(game,_ReturnAddress(),token,fallback);
}

template<unsigned I> Byte choice(void* property,void* reader) {
    return Capture::choice(names,image,layout->choices[I],property,[&]{return properties[I](property,reader);});
}
template<unsigned I> void row(void* property,void* reader) {
    Capture::choice(names,image,layout->choices[I+4],property,[&]{rows[I](property,reader);return Byte{1};});
}
void product(void* property,void* reader,const void* parent) {
    Capture::choice(names,image,layout->choices[7],property,[&]{production(property,reader,parent);return Byte{1};});
}
template<unsigned I> Byte read(void* property,void* reader) {
    return Capture::read(names,image,layout->fields[I],original[I],property,reader);
}

// Force overlapping scopes without touching private-image allocator state.
struct Probe {
    unsigned index;
    const char* text;
    std::barrier<>* sync{};
    Probe* nested{};
    uint32_t mask{1};
    Byte result{1};
};
Byte simulate(void* property,void*) {
    auto& test=*static_cast<Probe*>(property);
    RegionTable::Conversion stub{};
    stub.parse=[](const void*,uint16_t fallback){return fallback;};
    stub.compare=[](const void* a,const char* b){SetLastError(125);return strcmp(static_cast<const char*>(a),b);};
    if (test.sync) test.sync->arrive_and_wait();
    auto here=image+layout->fields[test.index].afterParse;
    Capture::parse(stub,here+1,"Extra04",65535);
    Capture::parse(stub,here,"Extra05",12);
    if (test.nested) {
        Field inner=layout->fields[test.nested->index];
        inner.mask=offsetof(Probe,mask);
        Capture::read(names,image,inner,simulate,test.nested,nullptr);
    }
    SetLastError(42);
    Capture::parse(stub,here,test.text,65535);
    if (GetLastError()!=42) test.mask=0;
    if (test.sync) test.sync->arrive_and_wait();
    return test.result;
}
int isolation() {
    RegionTable::Conversion stub{};
    stub.compare=[](const void* a,const char* b){SetLastError(125);return strcmp(static_cast<const char*>(a),b);};
    auto first=image+limitSites.first;
    auto next=image+limitSites.next;
    uint32_t outside=2,nested=4;
    Capture::token(stub,first,nullptr);
    bool preserved=false;
    Capture::limit(names,image,limitSites,outside,[&]{
        Capture::token(stub,first+1,nullptr);
        Capture::token(stub,next-1,nullptr);
        SetLastError(81);
        Capture::token(stub,first,"Extra00");
        preserved=GetLastError()==81;
        Capture::limit(names,image,limitSites,nested,[&]{
            Capture::token(stub,next,"Extra01");
        });
        Capture::token(stub,next,"Extra02");
    });
    Capture::token(stub,next,nullptr);
    VERIFY(preserved && outside==1282 && nested==516);
    Probe inner{1,"Extra00"},outer{0,"Extra01",nullptr,&inner};
    Field field=layout->fields[0];
    field.mask=offsetof(Probe,mask);
    VERIFY(Capture::read(names,image,field,simulate,&outer,nullptr));
    VERIFY(inner.mask==257 && outer.mask==513);
    Probe rejected{0,"Extra02"};
    rejected.result=0;
    VERIFY(!Capture::read(names,image,field,simulate,&rejected,nullptr) && rejected.mask==1);
    std::barrier sync(2);
    Probe left{0,"Extra02",&sync},right{0,"Extra03",&sync};
    auto invoke=[&](Probe* p){Capture::read(names,image,field,simulate,p,nullptr);};
    std::thread worker(invoke,&left);
    invoke(&right);
    worker.join();
    VERIFY(left.mask==1025 && right.mask==2049);
    return 0;
}

int index(const nmb_test::OfflineImage& file,bool isSteam,bool expanded,bool guarded,bool withCalls) {
    image=file.base;
    VERIFY(MH_Initialize()==MH_OK);
    auto hook=[&](size_t rva,auto target,void** trampoline=nullptr) {
        return file.Contains(rva,16) && MH_CreateHook(image+rva,
            reinterpret_cast<void*>(target),trampoline)==MH_OK;
    };
    if (expanded) {
        namespace indexTest=region_index_test;
        const auto sites=isSteam?buildings::lifetimeSteam:buildings::lifetimeUbisoft;
        indexTest::testImage=image;
        indexTest::testProfile=isSteam?&buildings::steam:&buildings::ubisoft;
        if (withCalls) VERIFY(indexTest::calls(file,isSteam)==0);
        else if (guarded) VERIFY(indexTest::gates(file,isSteam,hook)==0);
        VERIFY(hook(indexTest::testProfile->query,indexTest::query,reinterpret_cast<void**>(&indexTest::nativeQuery)));
        VERIFY(hook(indexTest::testProfile->select,indexTest::selectBuilding,reinterpret_cast<void**>(&indexTest::nativeSelect)));
        VERIFY(hook((isSteam?buildings::steam:buildings::ubisoft).build,indexTest::rebuild,
                    reinterpret_cast<void**>(&indexTest::nativeBuild)));
        VERIFY(hook(sites.clearRegistry,indexTest::resetRegistry,reinterpret_cast<void**>(&indexTest::nativeClear)));
        VERIFY(hook(isSteam?0x2036770:0x2032dc0,indexTest::firstReset));
        VERIFY(hook(isSteam?0x2038a40:0x2035090,indexTest::preserve));
    }
    VERIFY(hook(isSteam?0xea2a0:0xe9320,region_index_test::session));
    VERIFY(hook(isSteam?0x894470:0x890b20,region_index_test::guid));
    VERIFY(hook(isSteam?0x231c50:0x22e860,region_index_test::afterHit));
    VERIFY(hook(isSteam?0xf4afb0:0xf47610,region_index_test::service));
    VERIFY(hook(isSteam?0xc68160:0xc647c0,region_index_test::resolve));
    VERIFY(hook(isSteam?0xc68570:0xc64bd0,region_index_test::consume));
    VERIFY(hook(isSteam?0xb44700:0xb40d60,region_index_test::preserve));
    VERIFY(hook(isSteam?0x783790:0x77fe20,region_index_test::allow));
    VERIFY(hook(isSteam?0x2a8620:0x2a5330,region_index_test::scope));
    VERIFY(hook(isSteam?0x25fd30:0x25ca40,region_index_test::scope));
    VERIFY(hook(isSteam?0x885340:0x8819f0,region_index_test::service));
    VERIFY(hook(isSteam?0x88b900:0x887fb0,region_index_test::points));
    VERIFY(hook(isSteam?0xb441a0:0xb40800,region_index_test::dispatchPath));
    VERIFY(hook(isSteam?0xb21420:0xb1da80,region_index_test::preserve));
    VERIFY(hook(isSteam?0x23aff0:0x237d00,region_index_test::preserve));
    VERIFY(hook(isSteam?0x1fbb6f0:0x1fb7d40,region_index_test::skipPoints));
    VERIFY(hook(isSteam?0xafe650:0xafacb0,region_index_test::sessionWord));
    VERIFY(hook(isSteam?0xb22660:0xb1ecc0,region_index_test::finish));
    VERIFY(hook(isSteam?0xb21000:0xb1d660,region_index_test::preserve));
    VERIFY(hook(isSteam?0xb453e0:0xb41a40,region_index_test::preserve));
    VERIFY(hook(isSteam?0xb47a30:0xb44090,region_index_test::success));
    VERIFY(hook(isSteam?0x2771f0:0x273f00,region_index_test::preserve));
    VERIFY(hook(isSteam?0xb753e0:0xb71a40,region_index_test::output));
    VERIFY(hook(isSteam?0x1b3e10:0x1b2e90,region_index_test::preserve));
    VERIFY(hook(isSteam?0x2b3bf0:0x2b0900,region_index_test::preserve));
    VERIFY(hook(isSteam?0x43d5968:0x43d2088,allocate));
    VERIFY(hook(isSteam?0x43d5960:0x43d2080,release));
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    VERIFY(region_index_test::run(file,isSteam,expanded,guarded)==0);
    VERIFY(allocated && allocated==released);
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    printf("Region index %s passed, %u balanced allocations\n",withCalls?"calls":guarded?"guarded":expanded?"extended":"original",allocated.load());
    return 0;
}
#include "region_third_party.inl"
#include "region_active_archive.inl"
int run(const nmb_test::OfflineImage& file,bool isSteam) {
    uint32_t masks[32]{};
    layout=isSteam?&steam:&ubisoft;
    image=file.base;
    game.compare=reinterpret_cast<decltype(game.compare)>(image+layout->compare);
    VERIFY(MH_Initialize()==MH_OK);
    auto hook=[&](size_t rva,auto target,void** trampoline=nullptr) {
        return file.Contains(rva,16) && MH_CreateHook(image+rva,
            reinterpret_cast<void*>(target),trampoline)==MH_OK;
    };
    VERIFY(hook(0x51370,pool_test::fold));
    VERIFY(hook(isSteam?0x43d5968:0x43d2088,allocate));
    VERIFY(hook(isSteam?0x43d5960:0x43d2080,release));
    for(auto offset:{0x2062910,0x2078fe0,0x22e2790,0x22aa9b0,0x232c790})
        VERIFY(hook(offset+(isSteam?0x39b0:0),getDefaults));
    VERIFY(hook(isSteam?0x2367e40:0x2364490,getRegionParent));
    VERIFY(hook(isSteam?0x2363800:0x235fe50,getTreeDefault));
    limitSites=isSteam?limitSteam:limitUbisoft;
    thirdSites=isSteam?thirdPartySteam:thirdPartyUbisoft;
    productSites=isSteam?productSteam:productUbisoft;
    VERIFY(thirdSites.split==limitSites.split && productSites.split==limitSites.split);
    VERIFY(hook(productSites.reader,productMask,reinterpret_cast<void**>(&productOriginal)));
    VERIFY(hook(thirdSites.reader,thirdParty,reinterpret_cast<void**>(&thirdOriginal)));
    VERIFY(hook(isSteam?0x43d8d00:0x43d5420,pool_test::child_test::compareBytes));
    VERIFY(prepareTokens(image)==0);
    VERIFY(hook(limitSites.reader,limitRow,reinterpret_cast<void**>(&limitOriginal)));

    const Reader propertyHooks[]{choice<0>,choice<1>,choice<2>,choice<3>};
    const Row rowHooks[]{row<0>,row<1>,row<2>};
    for(unsigned i=0;i<4;++i)
        VERIFY(hook(layout->choices[i].reader,propertyHooks[i],reinterpret_cast<void**>(&properties[i])));
    for(unsigned i=0;i<3;++i)
        VERIFY(hook(layout->choices[i+4].reader,rowHooks[i],reinterpret_cast<void**>(&rows[i])));
    VERIFY(hook(layout->choices[7].reader,product,reinterpret_cast<void**>(&production)));
    VERIFY(hook(layout->parse,convert,reinterpret_cast<void**>(&game.parse)));
    const Reader hooks[]{read<0>,read<1>,read<2>};
    for(unsigned i=0;i<3;++i)
        VERIFY(hook(layout->fields[i].reader,hooks[i],reinterpret_cast<void**>(&original[i])));
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    for(unsigned i=0;i<24;++i) {
        NmbRegionAddition row{"test","",uint16_t(12+i),uint16_t(8+i)};
        sprintf_s(row.name,"Extra%02u",i);
        if (i==23) memset(row.name,'Z',63);
        VERIFY(names.append(&row,1));
    }
    const char* keys[]{"AutoSpawn_Regions","AssociatedRegions","ActiveInRegion","AllowedRegions","AssociatedRegion","RegionID","TemplateRegion",
        "SetRegion","Regional","Region","Region","Region","RegionType"};
    const size_t offsets[]{0x30,0x70,0x178,0x10,0x30,0x18,0x42,0x1a,0x28,8,4,4,0};
    struct Node {
        uintptr_t unused{};
        const char* name;
        const char* value{};
        int32_t mode{-1};
        int32_t pad{};
        Node* child{};
        Node* next{};
    };
    // The RegionID adapter shares a reader with the fixed FreeAreaType
    // columns. Compare every byte, including inherited sparse tree rows.
    {
        Node root{0,"Root"},region{0,"RegionID","Extra00"},trees{0,"Trees"};
        root.child=&region;
        Node groups[21]{},fields[21][3]{};
        char text[21][3][12]{};
        const char* keysByIndex[]{"None","Lumberjack","Hunter","Hunter2","Coconut","Camphor",
            "Citrus","LeafTrees","FirTrees","CypressTrees","Mod1","Mod2","Mod3","Mod4",
            "Mod5","Mod6","Mod7","Mod8","Mod9","Mod10","Mod11"};
        const char* columns[]{"GUID","Prio","PlantPercent"};
        using Tree=std::array<int32_t,3>;
        static_assert(sizeof(Tree)==12);
        std::array<Tree,20> inherited{},initial{};
        for (int i=0;i<21;++i) {
            groups[i].name=keysByIndex[i];
            groups[i].child=fields[i];
            for(int j=0;j<3;++j) {
                sprintf_s(text[i][j],"%d",10+i+30*j);
                fields[i][j]={0,columns[j],text[i][j]};
                if(j) fields[i][j-1].next=&fields[i][j];
            }
            if (i<20) {
                inherited[i]={900+i,30+i,60+i};
                initial[i]={1000+i,50+i,80+i};
            }
        }
        constexpr size_t start=0x1140;
        alignas(16) Byte parent[0x2000]{};
        memcpy(parent+start,inherited.data(),sizeof inherited);
        auto regionReader=reinterpret_cast<Reader>(image+layout->choices[0].reader);
        for (bool hasParent:{false,true}) for (unsigned treeCase=0;treeCase<4;++treeCase) {
            // Absent, empty, sparse, full. An unknown 21st key leads both lists.
            region.next=treeCase?&trees:nullptr;
            trees.child=nullptr;
            auto expected=initial;
            if (treeCase) expected=hasParent?inherited:decltype(inherited){};
            if (treeCase>=2) for (int i=0;i<=20;++i) {
                if (treeCase==2 && i%3==1) continue;
                groups[i].next=trees.child;
                trees.child=&groups[i];
                fields[i][0].next=&fields[i][treeCase==2?2:1];
                if(i==20) continue;
                expected[i][0]=10+i;
                if(treeCase==3) expected[i][1]=40+i;
                expected[i][2]=70+i;
            }
            std::array<Byte,0x2000> control{};
            for(unsigned trial=0;trial<3;++trial) {
                // Add the unknown key only after capturing the original result.
                const bool adapted=trial==2;
                if(treeCase>=2) trees.child=trial?&groups[20]:groups[20].next;
                alignas(16) Byte object[0x2000]{},input[0x140]{};
                void* stack[8]{};
                static void* vtable[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(reset)};
                using pool_test::put;
                put(object,0,vtable);
                put(object,0x18,uint16_t{5});
                memcpy(object+start,initial.data(),sizeof initial);
                put(input,8,stack);
                put(input,0x10,stack);
                put(input,0x18,stack+8);
                put(input,0x20,&root);
                put(input,0x138,&root);
                input[0x91]=1;
                PoolCursor cursor(input);
                regionParent=hasParent?parent:nullptr;
                auto ok=(adapted?regionReader:properties[0])(object,input);
                regionParent=defaults;
                VERIFY(ok && cursor.restored() && allocated==released);
                uint16_t id{};
                memcpy(&id,object+0x18,2);
                VERIFY(id==(adapted?8:5));
                VERIFY(!memcmp(object+start,expected.data(),sizeof expected));
                VERIFY(!memcmp(parent+start,inherited.data(),sizeof inherited));
                put(object,0x18,uint16_t{});
                if (!trial) memcpy(control.data(),object,sizeof object);
                else VERIFY(!memcmp(control.data(),object,sizeof object));
            }
        }
        // Retain a repeatable host-only check without depending on the
        // extension DLL. Supply the two resolution events and use the real
        // game XML stack and the three-field row reader for the extra name.
        using nmb::free_area::Names;
        using nmb::free_area::Trees;
        using nmb::free_area::Entry;
        using nmb::free_area::TreeAccess;
        VERIFY(TreeAccess::sites(image,isSteam) && !TreeAccess::sites(image,!isSteam));
        Entry tail[]{{"owner","TreeExtra"},{"owner","OtherTree"}};
        std::vector<Entry> maximum;
        for(unsigned i=0;i<236;++i) maximum.push_back({"owner","Extra"+std::to_string(i)});
        VERIFY(Names::create(image,isSteam,maximum));
        maximum.push_back({"owner","TooMany"});
        VERIFY(!Names::create(image,isSteam,maximum));
        auto definitions=Names::create(image,isSteam,tail);
        VERIFY(definitions && !Names::create(image,!isSteam,tail));
        for(auto invalid:{"None","mod10","_bad!","1leading","treeextra","count","invalid"}) {
            tail[1].name=invalid;
            VERIFY(!Names::create(image,isSteam,tail));
        }
        tail[1].name="OtherTree";
        auto replacement=Names::create(image,isSteam,tail);
        VERIFY(replacement);
        alignas(16) Byte input[0x140]{},child[0x2000]{};
        void* stack[8]{};
        using pool_test::put;
        put(input,8,stack);
        put(input,0x10,stack);
        put(input,0x18,stack+8);
        put(input,0x20,&root);
        put(input,0x138,&root);
        input[0x91]=1;
        PoolCursor cursor(input);
        region.next=&trees;
        trees.child=&groups[20];
        groups[20].name="TreeExtra";
        groups[20].next=nullptr;
        memset(parent+0x1230,0x5a,24);
        memset(child+0x1230,0x5a,24);
        Trees::Pass pass(definitions),otherPass(definitions);
        auto code=image+(isSteam?0x39b0:0);
        auto decode=[&](Byte* target,const Byte* prior,const Trees* source) {
            Trees::Read capture(pass,target);
            capture.observe(target,prior,code+0x2360c50);
            capture.observe(target,prior,code+0x236165d);
            return capture.finish(true,definitions,input,source);
        };
        auto base=decode(parent,nullptr,nullptr);
        VERIFY(base && cursor.restored() && base->row(20) && base->row(20)->guid==30 &&
               base->row(20)->priority==60 && base->row(20)->percent==90);
        trees.child=nullptr;
        auto old=decode(child,parent,base.get());
        VERIFY(old && old->row(20) && old->row(20)->percent==90);
        trees.child=&groups[20];
        groups[20].child=&fields[20][2];
        fields[20][2].value="41";
        auto current=decode(child,parent,base.get());
        VERIFY(current && current->row(20) && !old->row(20) && current->row(20)->percent==41 &&
               current->row(20)->priority==60 && current->firstMatch(pass,child,30)==20);
        VERIFY(current->forward(pass,child,19)==child &&
               !current->forward(pass,child,22) && !current->forward(pass,child,0xffff) &&
               !current->forward(otherPass,child,20) && !current->forward(pass,parent,20));
        VERIFY(pass.find(parent)==base && pass.find(child)==current && !otherPass.find(child));
        auto view=current->forward(pass,child,20);
        VERIFY(view && view!=child);
        Tree extra{};
        memcpy(&extra,view+0x1230,sizeof extra);
        VERIFY(extra[0]==30 && extra[1]==60 && extra[2]==41);
        for(unsigned j=0;j<24;++j) VERIFY(parent[0x1230+j]==0x5a && child[0x1230+j]==0x5a);
        VERIFY(!decode(child,parent,nullptr) && !current->forward(pass,child,20) && !pass.find(child));
        Trees::Read outer(pass,child);
        outer.observe(child,parent,code+0x2360c50);
        auto nested=decode(child,parent,base.get());
        outer.observe(child,parent,code+0x236165d);
        VERIFY(nested && !outer.finish(true,definitions,input,base.get()) && pass.find(child)==nested);
        child[0x1140]^=1;
        VERIFY(!pass.find(child));
        child[0x1140]^=1;
        VERIFY(pass.find(child)==nested);
        Trees::Read foreign(otherPass,child);
        foreign.observe(child,parent,code+0x2360c50);
        foreign.observe(child,parent,code+0x236165d);
        VERIFY(!foreign.finish(true,definitions,input,base.get()));
        Trees::Read wrongNames(otherPass,child);
        wrongNames.observe(child,nullptr,code+0x2360c50);
        wrongNames.observe(child,nullptr,code+0x236165d);
        VERIFY(!wrongNames.finish(true,replacement,input,nullptr));
        pass.retire(parent);
        VERIFY(!pass.find(parent));
        VERIFY(!base->row(20) && !decode(child,parent,base.get()) && !nested->row(20) && cursor.restored());

        // The fixed table uses the same native row and productivity readers.
        auto fixedNames=Names::fixed(image,isSteam);
        VERIFY(fixedNames && !Names::fixed(image,!isSteam) && !Names::fixed(nullptr,isSteam));
        VERIFY(fixedNames->tail().size()==236);
        for(size_t i=0;i<236;++i) {
            const auto& entry=fixedNames->tail()[i];
            VERIFY(entry.owner.empty() && entry.name=="Mod"+std::to_string(i+11));
        }
        tail[0].owner.clear();
        VERIFY(!Names::create(image,isSteam,tail));

        Node firstTree{0,"Mod11"},lastTree{0,"Mod246"},invalidTree{0,"Mod247"};
        Node firstGuid{0,"GUID","1200"},lastGuid{0,"GUID","1500"},invalidGuid{0,"GUID","1700"};
        trees.child=&invalidTree;
        invalidTree.child=&invalidGuid;
        invalidTree.next=&lastTree;
        lastTree.child=&lastGuid;
        lastTree.next=&firstTree;
        firstTree.child=&firstGuid;
        Trees::Pass fixedPass(fixedNames);
        Trees::Read fixedRead(fixedPass,child);
        fixedRead.observe(child,nullptr,code+0x2360c50);
        fixedRead.observe(child,nullptr,code+0x236165d);
        auto fixedRows=fixedRead.finish(true,fixedNames,input,nullptr);
        VERIFY(fixedRows && cursor.restored() && fixedRows->firstMatch(fixedPass,child,1200)==20 &&
               fixedRows->firstMatch(fixedPass,child,1500)==255 && !fixedRows->firstMatch(fixedPass,child,1700));
        VERIFY(!fixedRows->row(256) && !fixedRows->forward(fixedPass,child,256));
        for(unsigned j=0;j<24;++j) VERIFY(child[0x1230+j]==0x5a);

        using nmb::free_area::Productivity;
        VERIFY(Productivity::sites(image,isSteam));
        auto productivity=reinterpret_cast<Productivity::Reader>(image+(isSteam?0x22474a0:0x2243af0));
        Node freeType{0,"FreeAreaType"};
        root.child=&freeType;
        auto checkType=[&](const char* token,uint16_t expected) {
            alignas(16) Byte object[0x80]{};
            void* vtable[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(reset)};
            put(object,0,+vtable);
            put(object,0x1c,uint16_t{7}); // The inert reset preserves the inherited value on a miss.
            freeType.value=token;
            if(!Productivity::read(fixedNames.get(),object,input,productivity) || !cursor.restored()) return false;
            uint16_t result{};
            memcpy(&result,object+0x1c,sizeof result);
            return result==expected;
        };
        VERIFY(checkType("Mod10",19) && checkType("Mod11",20) && checkType("Mod246",255) &&
               checkType("Mod247",7) && checkType("[NONE]",UINT16_MAX) && allocated==released);
    }
    const auto dynamicNames=names;
    RegionTable numbered{};
    VERIFY(!RegionTable::makeFixed(nullptr,isSteam,numbered) &&
           !RegionTable::makeFixed(image,!isSteam,numbered) && !numbered.count);
    VERIFY(RegionTable::makeFixed(image,isSteam,numbered) && numbered.count==24);
    VERIFY(!RegionTable::makeFixed(image,isSteam,names) && names.matchesPrefix(dynamicNames));
    for (unsigned j=0;j<24;++j) {
        const auto& entry=numbered.rows[j];
        VERIFY(!entry.owner[0] && entry.name==("Mod"+std::to_string(j+4)) &&
               entry.ordinal==8+j && entry.id==12+j);
    }
    RegionTable legacy{};
    VERIFY(!legacy.append(numbered.rows.data(),1) && !legacy.count);
    const Reader raw[]{original[0],original[1],original[2],thirdOriginal,productOriginal,properties[0],properties[1],properties[2],properties[3]};
    for(unsigned i=0;i<13;++i) {
        Node root{0,"Extra"},item{0,keys[i]};
        root.child=&item;
        const auto site=i<3?layout->fields[i].reader:i==3?thirdSites.reader:
                        i==4?productSites.reader:layout->choices[i-5].reader;
        auto reader=reinterpret_cast<Reader>(image+site);
        std::array<Byte,0x2000> control{};
        auto test=[&](const char* text,uint32_t expected,bool extended=true,bool compareControl=false) {
            alignas(16) Byte property[0x2000]{},input[0x140]{};
            void* stack[8]{};
            using pool_test::put;
            static void* vtable[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(reset)};
            if(i<9) put(property,0,vtable);
            if (i<5) put(property,offsets[i],uint32_t{0x80000042});
            else put(property,offsets[i],uint16_t{5});
            put(input,8,stack);
            put(input,0x10,stack);
            put(input,0x18,stack+8);
            put(input,0x20,&root);
            put(input,0x138,&root);
            input[0x91]=1;
            item.name=text?keys[i]:"Absent";
            item.value=text?text:"";
            Byte ok=1;
            if (i<9) ok=(extended?reader:raw[i])(property,input);
            else if (i<12) (extended?reinterpret_cast<Row>(image+site):rows[i-9])(property,input);
            else (extended?reinterpret_cast<Product>(image+site):production)(property,input,nullptr);
            uint32_t actual{};
            memcpy(&actual,property+offsets[i],i<5?sizeof actual:sizeof(uint16_t));
            if (i==3 && extended && actual && !(actual&(actual-1))) {
                for (unsigned bit=0;bit<32;++bit) if (actual==(1u<<bit)) masks[bit]=actual;
            }
            void *top{},*cursor{};
            memcpy(&cursor,input+0x20,8);
            memcpy(&top,input+0x10,8);
            if (actual!=expected) printf("field %u value %s got %x expected %x\n",i,item.value,actual,expected);
            // Compare all other bytes against the original reader on
            // the same input. No nested vectors are supplied in this case.
            memset(property+offsets[i],0,i<5?4:2);
            if (!extended) memcpy(control.data(),property,sizeof property);
            else if ((compareControl || (text && !strcmp(text,"Extra00"))) &&
                     memcmp(control.data(),property,sizeof property)) return false;
            return ok && actual==expected && cursor==&root && top==stack && allocated==released;
        };
        // Replay each key through the unadapted reader first. Compare all
        // other property bytes, including the bytes after the high bit.
        names=numbered;
        auto paired=[&](const char* key,uint32_t originalValue,uint32_t fixedValue) {
            return test(key,originalValue,false) && test(key,fixedValue,true,true);
        };
        if (i>=5) {
            VERIFY(paired("Mod3",7,7) && paired("Mod4",5,8) && paired("Mod27",5,31));
            VERIFY(paired("Mod28",5,5) && paired("[NONE]",65535,65535));
        } else {
            VERIFY(paired("Mod3",128,128) && paired("Mod4",0,256) && paired("Mod27",0,0x80000000u));
            VERIFY(paired("Mod28",0,0) && paired("Mod3;Mod4;Mod27;Mod28",128,0x80000180u));
        }
        names=dynamicNames;
        if (i>=5) {
            VERIFY(test(nullptr,5));
            VERIFY(test("",5));
            VERIFY(test("Unknown",5));
            VERIFY(test("[NONE]",65535));
            VERIFY(test("Extra00",5,false));
            VERIFY(test("eXtra00",8));
            for(unsigned j=0;j<32;++j)
                VERIFY(test(j<8?RegionTable::fixed[j]:names.rows[j-8].name,j));
            continue;
        }
        VERIFY(test(nullptr,0x80000042));
        VERIFY(test("",0));
        VERIFY(test("Extra00",0,false));
        VERIFY(test("Extra00",256));
        VERIFY(test("Meta;Mod3;Extra00",129,false));
        VERIFY(test("Meta;Mod3;Extra00",385));
        VERIFY(test("Extra00;extra00;[NONE];Unknown;Moderate",258));
        std::string all;
        for(unsigned j=0;j<32;++j) {
            const auto key=j<8?RegionTable::fixed[j]:names.rows[j-8].name;
            VERIFY(test(key,uint32_t{1}<<j));
            if(j) all+=';';
            all+=key;
        }
        VERIFY(test(all.c_str(),UINT32_MAX));
    }
    Node root{0,"Extra"},item{0,"Regions"};
    auto readLimit=reinterpret_cast<LimitRead>(image+limitSites.reader);
    auto checkLimit=[&](const char* value,uint32_t expected,bool expanded=true) {
        root.child=value?&item:nullptr;
        item.value=value;
        Byte input[0x140]{};
        void* stack[8]{};
        using pool_test::put;
        put(input,8,stack);
        put(input,0x10,stack);
        put(input,0x18,stack+8);
        put(input,0x20,&root);
        put(input,0x138,&root);
        input[0x91]=1;
        Limit row{0x81000011,971,3,7,0.5f,0.25f,1};
        Limit reference=row;
        reference.mask=expected;
        (expanded?readLimit:limitOriginal)(&row,input,nullptr);
        // Feed the high bit from Mod27 or the 63-byte test token into the append path.
        if (expected==0x80000000u) {
            using namespace nmb::region::children;
            Value cell{};
            Byte child[0x9b0]{};
            put(child,0x60,&cell);
            put(child,0x68,&cell);
            put(child,0x70,&cell+1);
            auto noInsert=[](Byte*,Byte*,const Value*){std::abort();};
            for (auto index:{30,31}) {
                put(child,0x9a8,static_cast<uint16_t>(index));
                if (!limits(child,{&row,1},noInsert) ||
                    nmb::region::children::read<Value*>(child,0x68)!=&cell+(index==31)) return false;
            }
            if (cell.guid!=971 || cell.tiny!=3 || cell.huge!=7 || cell.forbid!=1) return false;
        }
        return !memcmp(&row,&reference,sizeof row) && allocated==released &&
            nmb::region::children::read<void*>(input,0x20)==&root &&
            nmb::region::children::read<void*>(input,0x10)==stack;
    };
    names=numbered;
    VERIFY(checkLimit("Mod3",128) && checkLimit("Mod4",256) && checkLimit("Mod27",0x80000000u));
    VERIFY(checkLimit("Mod28",0) && checkLimit("Mod3;Mod4;Mod27;Mod28",0x80000180u));
    names=dynamicNames;
    VERIFY(checkLimit(nullptr,0x81000011));
    VERIFY(checkLimit("",0));
    VERIFY(checkLimit("Extra00;Meta;Extra01",1,false));
    VERIFY(checkLimit("Extra00;Meta;Extra01",769));
    VERIFY(checkLimit("extra00;Extra00;MoD3;[NONE];Unknown",384));
    std::string list;
    for (unsigned j=0;j<32;++j) {
        auto key=j<8?RegionTable::fixed[j]:names.rows[j-8].name;
        VERIFY(checkLimit(key,1u<<j));
        if (j) list+=';';
        list+=key;
    }
    VERIFY(checkLimit(list.c_str(),UINT32_MAX));
    VERIFY(allocated && allocated==released);
    VERIFY(isolation()==0);
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    VERIFY(parties::build(file,isSteam,masks)==0);
    VERIFY(active_test::run(file,isSteam)==0);
    printf("Region XML readers passed, %u balanced allocations\n",allocated.load());
    return 0;
}
}
