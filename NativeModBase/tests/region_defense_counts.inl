// The selectors compute actual counts before asking for the floating-point targets.
// This test runs the original lookup, area accounting, sorted insertion and sum.
// Only the uninitialized allocator of the private offline image needs scratch space.
namespace actual_count {
struct Entry { uint32_t guid; int32_t count; };
struct Result {
    Entry *begin,*end,*limit;
    Byte extra; // Both native return paths also copy this byte. Its value has no asserted meaning.
    Byte guard[7];
};
static_assert(sizeof(Entry)==8 && offsetof(Result,extra)==0x18);
using Calculate=Result*(*)(Byte*,Result*,uint32_t,uint32_t,int32_t*);
alignas(16) Entry first[1]{},second[2]{};
unsigned acquired{},released{};
void* acquire(size_t bytes,size_t alignment) {
    if (alignment!=16) std::abort();
    if (acquired==0 && bytes==sizeof first) { ++acquired; return first; }
    if (acquired==1 && bytes==sizeof second) { ++acquired; return second; }
    std::abort();
}
void release(void* p) {
    if (p!=first || acquired!=2 || released) std::abort();
    ++released;
}

int check(Byte* base,bool steam,const sessions::Sessions& registry) {
    auto calculate=reinterpret_cast<Calculate>(base+(steam?0x146b780:0x1467dc0));
    auto* caller=base+(steam?0x146b7d6:0x1467e16);
    auto* desiredCaller=base+(steam?0x146ae33:0x1467473);
    VERIFY(MH_Initialize()==MH_OK);
    VERIFY(MH_CreateHook(base+(steam?0x1453af0:0x1450130),reinterpret_cast<void*>(&readOwner),
        reinterpret_cast<void**>(&originalOwner))==MH_OK);
    VERIFY(MH_CreateHook(base+(steam?0x43f72a0:0x43f39c0),reinterpret_cast<void*>(&acquire),nullptr)==MH_OK);
    VERIFY(MH_CreateHook(base+(steam?0x43f7284:0x43f39a4),reinterpret_cast<void*>(&release),nullptr)==MH_OK);
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);

    Byte self[16]{},layer[0x18]{},context[0x100]{},runtime[0x368]{},config[0x11b0]{};
    put(self,8,layer);
    put(layer,0,context);
    put(context,0xd0,runtime);
    put(runtime,0x360,config);

    // One bucket per table, with both inclusive ends pointing at its only node.
    constexpr uint32_t area=0x10001;
    Byte root[0xe8]{},areaSession[0xd8]{},areas[0x50]{},node[0x20]{},state[0x1b8]{};
    Byte end[0x20]{};
    Byte* areaBucket[]{node,node};
    put(layer,8,root);
    put(root,0xc0,areaSession);
    put(areaSession,0xd0,areas);
    put(areas,0x20,end);
    put(areas,0x30,areaBucket);
    put(node,0x10,area);
    put(node,0x18,state);

    // Two qualifying areas share seven global units. GUID 42 has two local
    // units, so its native count is 2 + floor(7/2) = 5. Other GUIDs are absent.
    Byte local[0x18]{},global[0x18]{},manager[0xc8]{},parent[0x28]{},world[0x98]{};
    Byte* localBucket[]{local,local};
    Byte* globalBucket[]{global,global};
    put(state,0,parent);
    put(state,0x50,end);
    put(state,0x60,localBucket);
    put(local,0x10,42u);
    put(local,0x14,2);
    put(parent,8,root);
    put(root,0xe0,world);
    put(world,0x90,layer);
    put(layer,0x10,manager);
    put(manager,0x98,end);
    put(manager,0xa8,globalBucket);
    put(global,0x10,42u);
    put(global,0x14,7);
    Byte other[0x1b8]{},head[0x20]{},link[0x20]{};
    put(parent,0x20,head);
    put(head,0,node);
    put(node,0,link);
    put(link,0,head);
    put(link,0x18,other);
    state[0x1b0]=other[0x1b0]=1;

    Item lists[32][2][3]{};
    Pair rows[32]{};
    for (unsigned j=0;j<32;++j) for (unsigned kind:{0u,1u}) {
        auto list=lists[j][kind];
        // The extra GUID distinguishes every row and family. Repeated 42
        // contributes twice to the total but occupies one sorted output row.
        list[0]={100+2*j+kind,1,1};
        list[1]=list[2]={42,1,1};
        (kind?rows[j].air:rows[j].ground)={{list,3},0};
        if (j<8) {
            auto row=config+(kind?0xff0+0x38*j:0xdf0+0x40*j);
            put(row,0,list);
            put(row,8,list+3);
        }
    }
    Projection full(rows);
    Pair none[32]{};
    Projection empty(none);
    auto confirm=[](uint32_t guid,uint16_t index){return guid==100u+index;};
    auto select=[&](uint16_t j) {
        put(context,0xbc,uint32_t(j));
        put(context,0xc0,j);
    };
    auto run=[&](uint16_t j,unsigned kind,const Projection* projection,uint32_t key,int expected) {
        select(j);
        Result out{};
        memset(out.guard,0xa5,sizeof out.guard);
        int32_t total=123;
        acquired=released=0;
        const auto before=replacements,nativeBefore=unchangedOwners;
        Result* result{};
        auto invoke=[&]{result=calculate(self,&out,key,kind,&total);};
        if (projection) {
            if (projection->demand(registry,context,kind,confirm,caller,config,[&] {
                if (DemandScope::owner(desiredCaller,context,runtime)==runtime) invoke();
            })!=DemandResult::Substituted) return false;
        } else invoke();
        const void* stored{};
        memcpy(&stored,runtime+0x360,8);
        if (stored!=config || result!=&out || total!=expected || wrongOwner ||
            replacements!=before+unsigned(projection!=nullptr) ||
            unchangedOwners!=nativeBefore+unsigned(projection==nullptr) ||
            DemandScope::owner(caller,context,runtime)!=runtime) return false;
        for (auto v:out.guard) if (v!=0xa5) return false;
        if (key!=area || kind>1 || projection==&empty)
            return !out.begin && !out.end && !out.limit && !acquired && !released;
        return acquired==2 && released==1 && out.begin==second && out.end==second+2 && out.limit==out.end &&
            second[0].guid==42 && second[0].count==expected/2 && second[1].guid==100u+2*j+kind && !second[1].count;
    };
    for (uint16_t j=0;j<32;++j) for (unsigned kind:{0u,1u}) {
        if (j<8) VERIFY(run(j,kind,nullptr,area,10));
        VERIFY(run(j,kind,&full,area,10));
    }
    VERIFY(run(0,2,nullptr,area,0));
    VERIFY(run(0,0,nullptr,1,123));
    for (unsigned kind:{0u,1u}) {
        VERIFY(run(31,kind,&empty,area,0));
        VERIFY(run(31,kind,&full,1,123)); // Same low WORD as area. A miss leaves the total untouched.
    }
    other[0x1b0]=0;
    VERIFY(run(31,0,&full,area,18)); // The entire global amount now goes to one area.
    state[0x1b0]=0;
    VERIFY(run(31,1,&full,area,4));
    state[0x1b0]=1;
    put(global,0x14,-3);
    VERIFY(run(8,0,&full,area,4));
    auto declined=[&](unsigned kind,const void* expectedConfig) {
        bool called=false;
        return full.demand(registry,context,kind,confirm,caller,expectedConfig,[&]{called=true;})
            ==DemandResult::Declined && !called;
    };
    select(31); // The conflicting Session below resolves to 8, not the cached 31.
    VERIFY(declined(2,config));
    VERIFY(declined(0,layer));
    put(context,0xbc,34u);
    VERIFY(declined(1,config));
    put(context,0xbc,8u);
    VERIFY(declined(0,config));
    put(context,0xc0,uint16_t{32});
    VERIFY(declined(1,config));
    put(context,0xc0,uint16_t{0xffff});
    VERIFY(declined(0,config));
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    std::puts("defense counts: stock, projected, area totals and rejection controls passed");
    return 0;
}
} // namespace actual_count
