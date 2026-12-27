extern "C" unsigned PrioritySortExit();
extern "C" unsigned RunChildRows(Byte*,Byte**);
Byte* alignedAllocate(size_t size,size_t alignment) {
    auto* p=acquire(size);
    if (alignment!=16 || reinterpret_cast<uintptr_t>(p)%16) invalid=true;
    return p;
}
void alignedFree(Byte* p) {release(p,0);}
int compareBytes(const void* a,const void* b,size_t count) {return memcmp(a,b,count);}
template<class Node> int xml(Byte* base,bool isSteam,Byte* reader,Node& root) {
    using namespace nmb::region::children;
    Node roads[]{
        {0,"StreetNormal","114523"},{0,"StreetFast","119029"},{0,"Quay","117729"},
        {0,"IrrigationPipe","112842"},{0,"Railroad","33"},{0,"Crossing_Railroad_StreetNormal","34"},
        {0,"Crossing_Railroad_StreetFast","35"},{0,"Crossing_Pipe_StreetNormal","36"},
        {0,"Crossing_Pipe_StreetFast","37"}
    };
    auto saved=root.child;
    for (size_t j=1;j<std::size(roads);++j) roads[j-1].next=&roads[j];
    root.child=roads;
    using Road=void(*)(Streets*,Byte*);
    auto road=reinterpret_cast<Road>(base+(isSteam?0x225f1b0:0x225b800));
    Streets parsed{};
    road(&parsed,reader);
    Streets expected{114523,119029,117729,112842,33,34,35,36,37};
    VERIFY(!memcmp(&parsed,&expected,sizeof expected));
    root.child=roads+8;
    parsed.normal=123;
    parsed.pipeFast=99;
    road(&parsed,reader);
    VERIFY(parsed.normal==123 && parsed.pipeFast==37);
    Node members[]{
        {0,"Regions","Meta;moD3"},{0,"Building","971"},{0,"CountTinyIsland","3"},
        {0,"CountHugeIsland","18"},{0,"HugeIslandRelative","0.75"},
        {0,"TinyIslandRelative","0.25"},{0,"ForbidSettlingIslandsOnlyForThis","1"}
    };
    for (size_t j=1;j<std::size(members);++j) members[j-1].next=&members[j];
    using Read=void(*)(Limit*,Byte*,const Limit*);
    auto limit=reinterpret_cast<Read>(base+(isSteam?0x2182ea0:0x217f4f0));
    Limit result{};
    root.child=members+1;
    result.mask=0x80000000u;
    limit(&result,reader,nullptr);
    VERIFY(result.mask==0x80000000u && result.guid==971 && result.tiny==3 && result.huge==18 &&
        result.tinyRelative==0.25f && result.hugeRelative==0.75f && result.forbid==1);
    root.child=members;
    limit(&result,reader,nullptr);
    VERIFY(result.mask==129);
    members[0].value="Mod1;[NONE]";
    members[6].value="0";
    limit(&result,reader,nullptr);
    VERIFY(result.mask==32 && !result.forbid);
    root.child=saved;
    return 0;
}
Byte balancing[0xd8+32*36]{};
void* configLookup(void*,uint32_t guid) {
    static Byte asset[64]{},road[64]{},bridge[64]{};
    uint32_t target{};
    switch (guid) {
        case 141032: bind(asset,0x36f,balancing); return asset;
        case 1000178: case 112113: target=101328; break;
        case 1010035: target=101587; break;
        case 1010136: target=101384; break;
        case 114523: target=117654; break;
        case 119029: target=122988; break;
        case 101328: case 101587: case 101384: case 117654: case 122988:
            put(bridge,0x10,3u);
            put(bridge,0x14,16u);
            bind(asset,0x113,bridge);
            return asset;
        case 21: case 22: bind(asset,1,road); return asset;
        case 23: target=22; break;
        case 24: target=25; break;
        default: return nullptr;
    }
    put(road,0x28,target);
    bind(asset,0x16b,road);
    return asset;
}
int config(Byte* base,bool isSteam,void** methods,Byte* parent,Make make,Reset reset,Reset destroy) {
    using namespace nmb::region::children;
    auto* code=base+(isSteam?0x39c0:0);
    auto previous=methods[3];
    methods[3]=reinterpret_cast<void*>(&configLookup);
    sessions::Sessions registry(base,isSteam?sessions::steamLayout:sessions::ubisoftLayout);
    auto saved=read<Byte*>(parent,0x360);
    Byte params[0x200]{};
    put(parent,0x360,params);
    const Streets roads[]{
        {1000178,1010035,1010567,0,1010136,1010165,1010183,0,0},
        {112113,0,113459,0,0,0,0,0,0},
        {114523,119029,117729,112842,0,0,0,117786,117786},
        {21,23,0,0,24,0,0,0,0},{99,0,0,0,0,0,0,0,0},{}
    };
    for (uint16_t j=0;j<32;++j) {
        // Mirror the high mask bit into a legal reference slot. Never
        // ask the original eight-bit selector to consume an extra bit.
        auto low=uint16_t(j%8);
        Byte* ref=make(acquire(0x9b0),parent,low);
        Byte* extra=make(acquire(0x9b0),parent,j);
        for (auto& row:roads) {
            put(balancing,0xd8+36*low,row);
            memset(ref+0x408,0xab,36);
            memset(extra+0x408,0xab,36);
            VERIFY(RunChildRows(code+0x18c2edb,&ref)==64);
            streets(extra,&row,registry);
            VERIFY(!memcmp(ref+0x3c,extra+0x3c,36) && !memcmp(ref+0x408,extra+0x408,36));
            if (row.normal==112113) {
                VERIFY(read<unsigned>(ref,0x408)==101328 && read<unsigned>(ref,0x414)==101328);
                VERIFY(!read<unsigned>(ref,0x420) && read<unsigned>(ref,0x424)==0xabababab);
            }
        }
        auto bit=1u<<j;
        Limit rows[]{
            {~bit,9,10,12,1,2,1},{bit,9,-3,15,0.75f,0.25f,1},
            {bit,-12,1,2,0,1,0},{0,10,1,1,1,1,1},
            {bit,9,20,30,1,1,0},{bit,5,21,22,3,4,0},
            {bit,1,23,24,5,6,1},{bit,100,25,26,7,8,1},{bit,101,27,28,9,10,0}};
        Limit copy[std::size(rows)]{};
        memcpy(copy,rows,sizeof rows);
        for (auto& row:copy) row.mask=(row.mask&bit)?1u<<low:0;
        put(params,0x1d8,copy);
        put(params,0x1e0,copy+std::size(copy));
        for (int pass=0;pass<3;++pass) {
            VERIFY(RunChildRows(code+0x18c3101,&ref)==64);
            VERIFY(limits(extra,rows,insertion(base,isSteam)) && intact());
            auto* a=read<Byte*>(ref,0x60);
            auto* b=read<Byte*>(extra,0x60);
            VERIFY(a && b && read<Byte*>(ref,0x68)==a+144 && read<Byte*>(extra,0x68)==b+144);
            const int keys[]{-12,1,5,9,100,101};
            for (size_t i=0;i<6;++i) {
                VERIFY(read<int>(a,24*i)==keys[i]);
                VERIFY(!memcmp(a+24*i,b+24*i,21)); // Padding is undefined in the original.
            }
            auto v=read<Value>(a,72);
            VERIFY(v.tiny==-3 && v.huge==15 && v.tinyRelative==0.25f && v.hugeRelative==0.75f && v.forbid==1);
            if (pass==1) {
                reset(ref);
                reset(extra);
                VERIFY(read<Byte*>(ref,0x68)==a && read<Byte*>(extra,0x68)==b);
            }
        }
        for (auto p:{ref,extra}) {
            destroy(p);
            release(p,0x9b0);
        }
        VERIFY(intact());
    }
    put(parent,0x360,saved);
    methods[3]=previous;
    return 0;
}
