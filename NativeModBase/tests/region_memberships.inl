namespace derived {
// Observe the arguments to both insertions without constructing the
// game's hash tables or relying on their allocators in the private PE.
using Pair=std::pair<uint32_t,uint32_t>;
std::vector<Pair> events;
Byte owner[0x90]{},entry[0x60]{};
unsigned clears{},keys{};
uint32_t key{};
bool valid{};
void resetMap(void* map) {
    valid=valid && map==owner+0x38;
    ++clears;
    events.clear();
}
void* index(void* map,void* out,const uint32_t* input) {
    valid=valid && map==owner+0x38 && clears && !key;
    key=*input;
    ++keys;
    put(static_cast<Byte*>(out),0,entry);
    return out;
}
void* insert(void* set,void* out,const uint32_t* input) {
    valid=valid && set==entry+0x18 && key && *input;
    events.emplace_back(key,*input);
    key=0;
    return out;
}
int exercise(Byte* config,Original* rows,const Groups& snapshot,const Expanded* values) {
    const auto build=reinterpret_cast<void(*)(void*)>(base+(otherBuild?0x1169010:0x1165670));
    Byte property[0x80]{};
    bind(derivedAsset,0x1b2,property);
    VERIFY(MH_Initialize()==MH_OK);
    auto hook=[](size_t rva,auto target) {
        return MH_CreateHook(base+rva,reinterpret_cast<void*>(target),nullptr)==MH_OK;
    };
    VERIFY(hook(otherBuild?0x2417c0:0x23e4d0,resetMap));
    VERIFY(hook(otherBuild?0x9ebd60:0x9e8410,index));
    VERIFY(hook(otherBuild?0x148770:0x1477f0,insert));
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    valid=true;
    build(owner);
    VERIFY(!clears && events.empty());
    derivedActive=true;
    build(owner);
    std::vector<Pair> expected;
    auto collect=[&](uint32_t k,uint32_t v){expected.emplace_back(k,v);};
    snapshot.memberships(false,collect);
    VERIFY(valid && clears==1 && keys==15 && !key && events==expected);
    snapshot.memberships(true,collect);
    for (size_t j=0;j<2;++j)
        for (size_t i=8;i<32;++i)
            if (values[j][i]) events.emplace_back(rows[j][1],values[j][i]);
    VERIFY(events==expected && expected.size()==62);
    Original alternate[]{rows[0],rows[1],rows[0]};
    alternate[0][1]=0;
    alternate[2][1]=alternate[1][1];
    Expanded wide[3]{};
    for (size_t i=0;i<3;++i) {
        memcpy(wide[i].data(),alternate[i].data(),sizeof(Original));
        wide[i][31]=345;
    }
    put(config,0x10c8,alternate);
    put(config,0x10d0,alternate+3);
    put(config,0x10d8,alternate+3);
    build(owner);
    auto next=Groups::make(alternate,wide,~0u);
    VERIFY(next && valid && clears==2 && keys==30 && !key);
    expected.clear();
    next->memberships(false,collect);
    VERIFY(expected==events);
    expected.clear();
    next->memberships(true,collect);
    const Pair repeated{201,345};
    VERIFY(expected.size()==2 && expected[0]==repeated && expected[1]==repeated);
    put(derivedAsset,8,uint16_t{77});
    build(owner);
    VERIFY(clears==2 && events.size()==15);
    derivedActive=false;
    build(owner);
    VERIFY(clears==2 && events.size()==15);
    bind(derivedAsset,0x1b2,property);
    derivedActive=true;
    put(config,0x10d0,alternate);
    build(owner);
    VERIFY(valid && clears==3 && events.empty());
    derivedActive=false;
    bind(derivedAsset,0,nullptr);
    put(config,0x10c8,rows);
    put(config,0x10d0,rows+2);
    put(config,0x10d8,rows+2);
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    return 0;
}
}
