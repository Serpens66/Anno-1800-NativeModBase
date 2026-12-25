struct CityConfig {
    Byte enabled;
    Byte spare[7];
    CitySize *first,*last,*limit;
    float factor;
    uint32_t tail;
};
static_assert(sizeof(CityConfig)==40 && offsetof(CityConfig,first)==8 &&
    offsetof(CityConfig,factor)==32);
const CityConfig* defaultConfig() {
    static constexpr CityConfig row{};
    return &row;
}
const CitySize* defaultSize() {
    static constexpr CitySize row{};
    return &row;
}
double realNumber(const char* text) { return std::atof(text); }

template<class Node>
int readCities(const nmb_test::OfflineImage& file,bool steam,Byte* reader,Node& root) {
    using Read=void(*)(CityConfig*,void*,const CityConfig*);
    auto readRegions=reinterpret_cast<Read>(file.base+(steam?0x2269e20:0x2266470));
    auto readOne=reinterpret_cast<Read>(file.base+(steam?0x2269800:0x2265e50));
    using Copy=CityConfig*(*)(CityConfig*,const CityConfig*);
    auto copy=reinterpret_cast<Copy>(file.base+(steam?0x226a020:0x2266670));
    CitySize sizes[9][2]{}, inherited[]{{123,1,6,9},{321,4,8,7}};
    CityConfig src[9]{},dst[9]{};
    for (unsigned i=0;i<9;++i) {
        src[i]={1,{},inherited,inherited+2,inherited+2,float(i+1),0};
        dst[i]={0,{},sizes[i],sizes[i],sizes[i]+2,0.f,1234};
        sizes[i][0].padding=55;
    }
    VERIFY(copy(dst,src)==dst);
    VERIFY(dst[8].last==dst[8].first && !dst[8].enabled && dst[8].factor==0.f);
    Node regions{0,"Region"},stock{0,"Mod3"},extra{0,"Extra"},
        enabled{0,"FeatureEnabled","0"},group{0,"CitySizes"},item{0,"Item"},
        vectorNode{0,"VectorElement"},index{0,"InheritedIndex","1"},
        amount{0,"Amount","9"},level{0,"RequiredAttractivenessLevel","Grand"},
        factor{0,"HappinessPerAttractivenessLevelDif","2.5"},pop{0,"Population","456"};
    root.child=&regions;
    regions.child=&stock;
    stock.next=&extra;
    stock.child=&enabled;
    extra.child=&enabled;
    enabled.next=&group;
    group.next=&factor;
    group.child=&item;
    item.child=&vectorNode;
    vectorNode.child=&index;
    vectorNode.next=&amount;
    amount.next=&level;
    auto restored=[&](Node* node) {
        Node* current{};
        memcpy(&current,reader+0x20,8);
        return node==current && !memcmp(reader+8,reader+0x10,8);
    };
    readRegions(dst,reader,src);
    VERIFY(restored(&root));
    for (unsigned i=0;i<7;++i) {
        VERIFY(dst[i].enabled && dst[i].factor==float(i+1) && dst[i].last==sizes[i]+2);
        VERIFY(dst[i].first==sizes[i] && sizes[i][0].population==123 && sizes[i][0].padding==55);
        VERIFY(sizes[i][1].population==321 && sizes[i][1].amount==4 && sizes[i][1].required==8);
    }
    auto overridden=[&](unsigned i) {
        return !dst[i].enabled && dst[i].factor==2.5f && dst[i].tail==1234 &&
            dst[i].first==sizes[i] && dst[i].last==sizes[i]+1 && dst[i].limit==sizes[i]+2 &&
            sizes[i][0].population==321 && sizes[i][0].amount==9 &&
            sizes[i][0].required==19 && sizes[i][0].padding==55;
    };
    VERIFY(overridden(7) && dst[8].last==sizes[8] && dst[8].factor==0.f);
    // Call the original single-row reader on independent preallocated
    // storage. The fixed eight-row loop never sees this destination.
    using Open=bool(*)(void*,const char*,uint32_t);
    auto open=reinterpret_cast<Open>(file.base+0x8c250);
    VERIFY(open(reader,"Region",0));
    VERIFY(!open(reader,"Absent",0));
    VERIFY(open(reader,"Extra",0));
    auto atExtra=[&] {
        Node* current{};
        memcpy(&current,reader+0x20,8);
        uintptr_t bottom{},top{};
        memcpy(&bottom,reader+8,8);
        memcpy(&top,reader+0x10,8);
        return current==&extra && top==bottom+16;
    };
    VERIFY(atExtra());
    readOne(dst+8,reader,src+8);
    VERIFY(atExtra() && overridden(8));
    enabled.value="1";
    item.child=&pop;
    pop.next=&amount;
    readOne(dst+8,reader,src+8);
    VERIFY(atExtra() && dst[8].enabled && dst[8].last==sizes[8]+1);
    VERIFY(sizes[8][0].population==456 && sizes[8][0].amount==9 && sizes[8][0].required==19);
    const HappinessRules rules{true,{dst[8].first,dst[8].last},dst[8].factor};
    const auto value=rules.evaluate({0.f,0,-1},10,[](uint32_t id){ return id==456?9:0; });
    VERIFY(value && value->contribution==-22.5f && value->required==19 && value->index==0);
    group.child=nullptr;
    readOne(dst+8,reader,src+8);
    VERIFY(atExtra() && dst[8].first==dst[8].last);
    // Mirror the original inline read-mode pops on the fixture stack.
    void** begin{};
    memcpy(&begin,reader+8,8);
    VERIFY(begin[0]==&root && begin[1]==&regions);
    put(reader,0x20,begin[0]);
    put(reader,0x10,begin);
    VERIFY(restored(&root));
    root.child=nullptr;
    return 0;
}
