namespace parties {
using pool_test::put;
using pool_test::bind;
Byte optionsAsset[64]{},options[0x5e8]{},partyAsset[64]{},personAsset[64]{},party[0x48]{},person[64]{};
Byte sessions[33][64]{},worlds[32][64]{};
unsigned observed{},visits{};
Byte* observe(Byte* target,Byte* source) {
    // The final copy is outside the verified offline range. Inspect its
    // input and leave the destination empty for the original builder.
    using nmb::region::children::read;
    ++visits;
    observed=unsigned(read<size_t>(source,8));
    auto data=read<uint16_t*>(source,0x10);
    if (observed>32 || read<size_t>(target,8)!=0) std::abort();
    for (unsigned j=0;j<observed;++j) if (data[j]!=j) std::abort();
    return target;
}
Byte* allocateWords(size_t size,size_t alignment) {
    if (alignment!=2) std::abort();
    return pool_test::child_test::acquire(size);
}
void* lookup(void*,uint32_t guid) {
    if (guid>=1000 && guid<1033) return sessions[guid-1000];
    if (guid>=2000 && guid<2032) return worlds[guid-2000];
    if (guid==0x1e8e12) return optionsAsset;
    return guid==900?partyAsset:nullptr;
}
struct Range {Byte *first,*last,*end;};
int build(const nmb_test::OfflineImage& file,bool isSteam,const uint32_t (&masks)[32]) {
    // The full generator list builder runs on a private registry. The
    // participant has no island reservation history or active Session.
    auto base=file.base;
    nmb::HookRegistry claims;
    nmb::region::bounds::Plan plan(base,isSteam);
    VERIFY(MH_Initialize()==MH_OK && plan.reserve(claims) && plan.install(claims)==MH_OK);
    auto replace=[&](size_t rva,auto target) {
        return MH_CreateHook(base+rva,reinterpret_cast<void*>(target),nullptr)==MH_OK;
    };
    using namespace pool_test::child_test;
    VERIFY(replace(isSteam?0x43d5968:0x43d2088,acquire));
    VERIFY(replace(isSteam?0x43d5960:0x43d2080,pool_test::child_test::release));
    VERIFY(replace(isSteam?0x43d82b0:0x43d49d0,moveBytes));
    VERIFY(replace(isSteam?0x43f72a0:0x43f39c0,allocateWords));
    VERIFY(replace(isSteam?0x43f7284:0x43f39a4,alignedFree));
    VERIFY(replace(isSteam?0x1190d30:0x118d390,observe));
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    void* vtable[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(lookup)};
    auto table=vtable;
    Byte environment[0x68]{},setup[0x98]{},mapDefaults[0x80]{};
    put(environment,0x30,setup);
    put(environment,0x38,mapDefaults);
    auto registry=isSteam?0x62da330u:0x62d5060u;
    auto manager=isSteam?0x62d5b88u:0x62d08b0u;
    VERIFY(pool_test::install(file,registry,&table));
    VERIFY(pool_test::install(file,manager,environment+8));
    bind(optionsAsset,0x1fb,options);
    bind(partyAsset,0x2cd,party);
    bind(personAsset,0x2db,person);
    put(party,8,personAsset);
    put(party,0x14,uint16_t{1});
    put(person,0x20,uint16_t{2});
    put(person,0x2c,uint16_t{0xffff});
    uint32_t ids[]{900,900};
    put(options,0x5d0,ids);
    put(options,0x5d8,ids+2);
    auto generate=reinterpret_cast<Range*(*)(Range*,uint16_t)>(base+(isSteam?0x118aad0:0x1187130));
    auto destroy=reinterpret_cast<void(*)(Range*)>(base+(isSteam?0x118c090:0x11886f0));
    auto check=[&](unsigned ordinal,bool expected) {
        Range result{};
        VERIFY(generate(&result,uint16_t(ordinal))==&result);
        if (expected) {
            VERIFY(result.first && result.last==result.first+0x30 && result.end==result.last);
            VERIFY(nmb::region::children::read<uint32_t>(result.first,0)==900);
            VERIFY(!nmb::region::children::read<uint64_t>(result.first,0x10));
        } else VERIFY(!result.first && !result.last && !result.end);
        destroy(&result);
        VERIFY(issued==pool_test::child_test::released && intact());
        return 0;
    };
    for (unsigned bit=0;bit<32;++bit) {
        put(party,0x10,masks[bit]);
        for (unsigned ordinal=0;ordinal<32;++ordinal) VERIFY(check(ordinal,ordinal==bit)==0);
    }
    put(party,0x10,UINT32_MAX);
    put(party,0x14,uint16_t{0});
    VERIFY(check(31,false)==0);
    put(party,0x14,uint16_t{1});
    put(person,0x20,uint16_t{1});
    VERIFY(check(8,false)==0);
    put(person,0x20,uint16_t{2});
    setup[0x90]=1;
    VERIFY(check(8,false)==0);
    put(options,0x5b8,ids);
    put(options,0x5c0,ids+1);
    VERIFY(check(8,true)==0);
    VERIFY(!visits);
    Byte catalog[0x40]{},row[16]{},owners[0x70]{},node[32]{},sentinel[32]{};
    Byte owner[0xb0]{},links[0x28]{},head[24]{},elements[34][24]{};
    Byte sessionData[33][0x18]{},worldData[32][0x20]{};
    auto catalogSlot=isSteam?0x62d5bf0u:0x62d0920u;
    auto ownerSlot=isSteam?0x62d5c58u:0x62d0988u;
    VERIFY(pool_test::install(file,catalogSlot,catalog+8));
    VERIFY(pool_test::install(file,ownerSlot,owners+8));
    put(catalog,0x30,row);
    put(catalog,0x38,row+16);
    put(person,0x2c,uint16_t{168});
    put(row,0,uint16_t{168});
    put(row,8,uint64_t{1111});
    Byte* bucket[]{node,node};
    put(owners,0x40,sentinel);
    put(owners,0x50,bucket);
    put(node,0x10,uint64_t{1111});
    put(node,0x18,owner);
    put(owner,8,links);
    put(links,0x20,head);
    for (unsigned j=0;j<33;++j) {
        bind(sessions[j],0x2c0,sessionData[j]);
        put(sessionData[j],0x10,2000u+j%32);
        if (j<32) {
            bind(worlds[j],0x2bf,worldData[j]);
            put(worldData[j],0x18,uint16_t(j));
        }
    }
    // A missing Session and two distinct GUIDs resolving to Region 0.
    for (unsigned n:{0u,1u,8u,9u,12u,13u,32u}) {
        put(head,0,elements[0]);
        for (unsigned j=0;j<=n+1;++j) {
            put(elements[j],0,j==n+1?head:elements[j+1]);
            put(elements[j],0x10,j<n?1000u+j:(j==n && n?1032u:9999u));
        }
        visits=0;
        VERIFY(check(31,true)==0 && visits==1 && observed==n);
    }
    owner[0xaa]=1;
    visits=0;
    VERIFY(check(31,true)==0 && visits==0);
    owner[0xaa]=0;
    put(person,0x2c,uint16_t{169});
    put(row,0,uint16_t{169});
    VERIFY(check(31,true)==0 && visits==0);
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    for (auto slot:{registry,manager,catalogSlot,ownerSlot}) {
        DWORD old{},ignored{};
        VERIFY(VirtualProtect(base+slot,8,PAGE_READWRITE,&old));
        put(base,slot,uintptr_t{});
        VERIFY(VirtualProtect(base+slot,8,old,&ignored));
    }
    return 0;
}
}
