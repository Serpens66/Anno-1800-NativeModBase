namespace map_test {
extern "C" int RunMapSettings(Byte*,Byte*,uint32_t);
using defense_test::PrioritySortExit;
Byte input[0x22]{},normal[0x50]{},alternate[0x50]{};
bool explicitInput{};
unsigned templates{};
Byte* fromSession(Byte* asset) {
    if (asset!=session) std::abort();
    return explicitInput?input:nullptr;
}
Byte* fromTemplate(uint32_t guid) {
    if (++templates>2) std::abort();
    return guid==501?normal:guid==502?alternate:nullptr;
}

int run(const nmb_test::OfflineImage& file,bool isSteam,Byte* sessionRow,Byte* regionRow) {
    // Only the fresh-settings branch, with two property adapters and
    // an exit before the subsequent generator logic. No live hooks.
    auto base=file.base;
    auto entry=base+(isSteam?0x7259e7:0x722707);
    auto slot=isSteam?0x62d5b88u:0x62d08b0u;
    Byte env[0x68]{},options[0x98]{},mapDefaults[0x80]{},desc[0x40]{};
    put(env,0x30,options);
    put(env,0x38,mapDefaults);
    VERIFY(install(file,slot,env+8));
    VERIFY(MH_Initialize()==MH_OK);
    auto replace=[&](size_t rva,auto target) {
        return MH_CreateHook(base+rva,reinterpret_cast<void*>(target),nullptr)==MH_OK &&
            MH_EnableHook(base+rva)==MH_OK;
    };
    VERIFY(replace(isSteam?0x2016690:0x2012ce0,fromSession));
    VERIFY(replace(isSteam?0x22ae5d0:0x22aac20,fromTemplate));
    VERIFY(replace(isSteam?0x725c19:0x722939,PrioritySortExit));
    Byte fullSession[0xe8]{};
    bind(session,0x2c0,fullSession);
    put(fullSession,0x10,222u);
    put(input,0x1e,uint16_t{61});
    put(normal,0x48,uint16_t{62});
    put(alternate,0x48,uint16_t{63});
    for (uint16_t ordinal:{uint16_t{0},uint16_t{7},uint16_t{8},uint16_t{31},uint16_t{0xffff}}) {
        put(input,0x1a,ordinal);
        put(normal,0x42,ordinal);
        put(alternate,0x42,ordinal);
        put(regionRow,0x18,uint16_t{5});
        for (unsigned flags=0;flags<128;++flags) {
            explicitInput=(flags&1)!=0;
            env[0x62]=(flags>>1)&1;
            options[0x90]=(flags>>2)&1;
            missing=(flags&8)!=0;
            put(fullSession,0x14,flags&16?501u:0u);
            put(fullSession,0xe0,flags&32?(flags&64?503u:502u):0u);
            uint16_t settings[16]{};
            settings[6]=1;
            settings[3]=settings[13]=0xbeef;
            put(desc,0x30,settings);
            templates=0;
            VERIFY(RunMapSettings(entry,desc,111)==64);
            const bool special=env[0x62] && (flags&32);
            const bool resolved=special?!(flags&64):bool(flags&16);
            VERIFY(templates==(explicitInput?0u:special?2u:1u));
            VERIFY(settings[6]==(explicitInput || resolved?ordinal:missing?1:5));
            VERIFY(settings[7]==(explicitInput?61:resolved?(special?63:62):0));
            VERIFY(settings[12]==(env[0x62]?1:options[0x90]?2:0));
            VERIFY(settings[3]==0xbeef && settings[13]==0xbeef);
        }
        missing=false;
        explicitInput=false;
        put(regionRow,0x18,ordinal);
        put(fullSession,0x14,0u);
        put(fullSession,0xe0,0u);
        uint16_t settings[16]{};
        settings[6]=1;
        put(desc,0x30,settings);
        templates=0;
        VERIFY(RunMapSettings(entry,desc,111)==64 && settings[6]==ordinal && !settings[7]);
        // A missing Session leaves both fields untouched. Seeding the
        // usual default alone would also pass an unconditional reset.
        for (auto seed:{uint16_t{1},uint16_t{0xace}}) {
            settings[6]=seed;
            settings[7]=0xcafe;
            templates=0;
            VERIFY(RunMapSettings(entry,desc,9999)==64 && settings[6]==seed &&
                settings[7]==0xcafe && !templates);
        }
    }
    bind(session,0x2c0,sessionRow);
    put(regionRow,0x18,uint16_t{});
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    DWORD old{},ignored{};
    VERIFY(VirtualProtect(base+slot,8,PAGE_READWRITE,&old));
    put(base,slot,uintptr_t{});
    VERIFY(VirtualProtect(base+slot,8,old,&ignored));
    return 0;
}
}
