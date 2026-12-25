// Included from pool_test after the private Session -> Region fixture.
namespace replacement_test {
using namespace nmb::region::replacements;
const Groups* active{};
Byte* base{};
bool otherBuild{};
uint32_t byOrdinal(uint32_t guid,uint16_t ordinal) {
    return active->select(guid,ordinal);
}
uint32_t bySession(uint32_t guid) {
    auto* manager=reinterpret_cast<void*(*)()>(base+(otherBuild?0xea2a0:0xe9320))();
    if (!manager) return guid;
    const auto id=reinterpret_cast<uint32_t(*)(void*)>(base+(otherBuild?0x894470:0x890b20))(manager);
    void* registry{};
    memcpy(&registry,base+(otherBuild?0x62da330:0x62d5060),8);
    const auto table=*static_cast<void***>(registry);
    auto* asset=reinterpret_cast<void*(*)(void*,uint32_t)>(table[3])(registry,id);
    auto* prop=asset?reinterpret_cast<const Byte*(*)(void*)>(base+(otherBuild?0x2026190:0x20227e0))(asset):nullptr;
    uint16_t ordinal=1;
    if (prop) memcpy(&ordinal,prop+0x18,2);
    return byOrdinal(guid,ordinal);
}
#include "region_memberships.inl"
#include "region_text_targets.inl"
int run(const nmb_test::OfflineImage& file,bool isSteam,Byte* regionData,Byte* context,bool expanded) {
    base=file.base;
    otherBuild=isSteam;
    const auto direct=reinterpret_cast<uint32_t(*)(uint32_t,uint16_t)>(base+(isSteam?0x203da70:0x203a0c0));
    const auto current=reinterpret_cast<uint32_t(*)(uint32_t)>(base+(isSteam?0xb27fe0:0xb24640));
    const auto member=reinterpret_cast<Byte(*)(uint16_t,uint32_t,Byte)>(base+(isSteam?0xd18a70:0xd150d0));
    // Keep sentinel reads inside allocated backing storage even when the
    // unmodified code reads outside the logical two-row vector.
    Original padded[6]{};
    auto* rows=padded+1;
    padded[0][7]=7700;
    padded[4][7]=7731;
    rows[0]={333,444,0,103,104,105,106,107};
    rows[1]={200,201,202,203,204,205,206,107};
    static Byte config[0x1198]{};
    put(config,0x10c8,rows);
    put(config,0x10d0,rows+2);
    put(config,0x10d8,rows+2);
    VERIFY(install(file,isSteam?0x62da328:0x62d5058,config));
    auto both=[&](uint32_t input,uint16_t ordinal,uint32_t expected) {
        put(regionData,0x18,ordinal);
        return direct(input,ordinal)==expected && current(input)==expected;
    };
    auto originals=[&] {
        for (uint16_t i=0;i<8;++i) {
            if (!both(333,i,rows[0][i]) || !both(107,i,rows[0][i]) ||
                !both(206,i,rows[1][i]) || !both(999,i,999) || !both(0,i,0)) return false;
        }
        missing=true;
        const bool fallback=current(333)==444;
        missing=false;
        put(regionAsset,8,uint16_t{77});
        const bool noProperty=current(333)==444;
        put(regionAsset,8,uint16_t{0x2bf});
        put(context,0x208,uintptr_t{});
        const bool unchanged=current(333)==333;
        return fallback && noProperty && unchanged;
    };
    void* manager{};
    memcpy(&manager,context+0x208,8);
    VERIFY(originals());
    put(context,0x208,manager);
    VERIFY(both(333,8,200) && both(333,31,7731) && both(333,65535,7700));
    Byte building[0x158]{},replacement[0x158]{};
    bind(buildingAsset,0x114,building);
    bind(replacementAsset,0x114,replacement);
    Byte lastBuilding[0x158]{};
    bind(lastAsset,0x114,lastBuilding);
    put(building,0x70,1u);
    put(replacement,0x70,2u);
    auto contains=[&] {
        return member(0,333,0) && !member(1,333,0) && member(1,333,1) && !member(2,333,1);
    };
    VERIFY(contains());
    Expanded values[2]{};
    for (unsigned j=0;j<2;++j) {
        memcpy(values[j].data(),rows[j].data(),sizeof(Original));
        for (unsigned i=8;i<32;++i) values[j][i]=1000+j*100+i;
    }
    const std::span<const Original> source(rows,2);
    VERIFY(!Groups::make(source,{},~0u) && !Groups::make(source,values,~2u));
    VERIFY(!Groups::make(source,values,0x7fffffffu));
    values[0][1]=555;
    VERIFY(!Groups::make(source,values,~0u));
    values[0][1]=444;
    const auto empty=Groups::make({},{},255);
    VERIFY(empty && empty->select(333,8)==333 && empty->select(0,7)==0);
    Expanded partial[2]{};
    for (unsigned j=0;j<2;++j) memcpy(partial[j].data(),rows[j].data(),sizeof(Original));
    partial[0][31]=3141;
    auto sparse=Groups::make(source,partial,0x800000ffu);
    VERIFY(sparse && sparse->select(333,31)==3141 && !sparse->select(333,8) &&
           sparse->select(3141,1)==444 && sparse->select(999,65535)==999);
    values[0][9]=206; // Must not shadow the native source in row two.
    values[0][10]=0;
    values[1][11]=1008; // Existing first match wins.
    auto snapshot=Groups::make(source,values,~0u);
    VERIFY(snapshot);
    VERIFY(derived::exercise(config,rows,*snapshot,values)==0);
    VERIFY(text_test::exercise(*snapshot,values,rows)==0);
    active=&*snapshot;
    values[0].fill(0);
    values[1].fill(0);
    VERIFY(MH_Initialize()==MH_OK);
    VERIFY(MH_CreateHook(reinterpret_cast<void*>(direct),reinterpret_cast<void*>(byOrdinal),nullptr)==MH_OK);
    VERIFY(MH_CreateHook(reinterpret_cast<void*>(current),reinterpret_cast<void*>(bySession),nullptr)==MH_OK);
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    VERIFY(originals());
    put(context,0x208,manager);
    VERIFY(contains());
    for (unsigned i=0;i<65536;++i) {
        const auto ord=static_cast<uint16_t>(i);
        const auto first=i<8?rows[0][i]:i==9?206u:i==10 || i>=32?0u:1000u+i;
        const auto second=i<8?rows[1][i]:i==11?1008u:i>=32?0u:1100u+i;
        VERIFY(both(333,ord,first) && both(1008,ord,first));
        VERIFY(both(206,ord,second) && both(1131,ord,second));
        VERIFY(both(0,ord,0) && both(999,ord,999));
    }
    if (expanded) {
        for (auto i:{uint16_t{8},uint16_t{31}}) {
            const uint32_t bit=uint32_t{1}<<i;
            put(building,0x70,bit);
            auto* candidate=i==8?replacement:lastBuilding;
            put(i==8?lastBuilding:replacement,0x70,bit);
            put(candidate,0x70,0u);
            VERIFY(member(i,333,0) && member(i,333,1));
            put(building,0x70,~bit);
            VERIFY(!member(i,333,1));
            put(candidate,0x70,bit);
            VERIFY(!member(i,333,0) && member(i,333,1));
        }
    }
    // A missing Building follows a separate WORD-keyed map, then the
    // original twenty entries on the resolved Region asset.
    alignas(8) Byte directory[0x240]{},node[24]{},other[24]{},sentinel[24]{};
    alignas(8) Byte high[24]{};
    Byte* bucket[]{node,other,high,high};
    put(high,0x10,uint16_t{0x107});
    put(high,0x14,456789u);
    put(directory,0x230,uint64_t{1});
    put(directory,0x208,sentinel);
    put(directory,0x218,bucket);
    put(other,8,node);
    put(other,0x10,uint16_t{7});
    put(other,0x14,123456u);
    put(node,0x10,uint16_t{31});
    put(node,0x14,222u);
    const auto cell=isSteam?0x62da320u:0x62d5050u;
    VERIFY(install(file,cell,directory));
    auto regionGuid=reinterpret_cast<uint32_t(*)(void*,uint16_t)>(base+(isSteam?0x203d520:0x2039b70));
    for (unsigned i=0;i<65536;++i) {
        const auto expected=i==31?222u:i==7?123456u:i==0x107?456789u:0u;
        VERIFY(regionGuid(directory,static_cast<uint16_t>(i))==expected);
    }
    for (unsigned slot=0;slot<=20;++slot) {
        put(regionData,0x1140+12*slot,999u);
        VERIFY(member(31,999,0)==(slot<20) && member(31,999,1)==(slot<20));
        VERIFY(!member(7,999,1) && !member(8,999,1));
        put(regionData,0x1140+12*slot,0u);
    }
    DWORD old{},ignored{};
    VERIFY(VirtualProtect(base+cell,8,PAGE_READWRITE,&old));
    put(base,cell,uintptr_t{});
    VERIFY(VirtualProtect(base+cell,8,old,&ignored));
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    active=nullptr;
    VERIFY(both(333,8,200));
    memset(config,0,sizeof config);
    memset(buildingAsset,0,sizeof buildingAsset);
    memset(replacementAsset,0,sizeof replacementAsset);
    memset(lastAsset,0,sizeof lastAsset);
    return 0;
}
}
