namespace filter_test {
extern "C" unsigned RunFilter(Byte*,Byte*,uint16_t);
unsigned reject() { return 0; }
unsigned accept() { return 1; }
unsigned outside() { return 2; }
int check(Byte* base,bool steam,bool expanded) {
    struct Branch {size_t start,hit,miss,error,mask=0x70;};
    constexpr Branch branches[]{
        {0xee1af0,0xee1b15,0xee1b2a,0xee38dd},
        {0xee1bf0,0xee1c16,0xee1c4a,0xee38e9},
        {0xee1cfb,0xee1d21,0xee1d36,0xee38ef},
        {0xee1d7e,0xee1da6,0xee1dd6,0xee38f5},
        // ThirdParty uses the same sign-extended R12 and property in RAX.
        {0x1187329,0x1187352,0x11877b5,0x1187a6f,0x10}
    };
    const auto offset=steam?0x39a0:0;
    VERIFY(MH_Initialize()==MH_OK);
    auto hook=[&](size_t address,auto target) {
        return MH_CreateHook(base+address+offset,reinterpret_cast<void*>(target),nullptr)==MH_OK;
    };
    for (auto site:branches)
        VERIFY(hook(site.hit,accept) && hook(site.miss,reject) && hook(site.error,outside));
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    Byte building[0x158]{};
    for (auto site:branches) {
        for (unsigned bit=0;bit<32;++bit) {
            put(building,site.mask,1u<<bit);
            for (unsigned j=0;j<32;++j) {
                unsigned expected=j<(expanded?32u:8u)?unsigned(j==bit):2;
                VERIFY(RunFilter(base+site.start+offset,building,static_cast<uint16_t>(j))==expected);
            }
        }
        for (auto mask:{0x80000180u,0x7ffffe7fu}) {
            put(building,site.mask,mask);
            put(building,site.mask+4,~mask);
            for (unsigned j=0;j<=65535;++j) {
                unsigned expected=j<(expanded?32u:8u)?((mask>>j)&1):2;
                VERIFY(RunFilter(base+site.start+offset,building,static_cast<uint16_t>(j))==expected);
            }
        }
    }
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    return 0;
}
}
