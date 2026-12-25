namespace consumption {
using namespace nmb::region::children;
unsigned joined{},notified{};
using Contains=bool(*)(Byte*,uint16_t);
Contains contains{};
Byte participantAsset[64]{},participantProperty[32]{};
Byte* expectedCreation{};
Byte* expectedMembers{};
Byte* expectedContext{};
uint16_t expectedParticipant{};
uint32_t guid{};
uint32_t sessionKey(Byte*,bool) {return guid;}
bool ordinary(Byte*) {return false;}
void join(Byte* members,uint16_t participant,bool add,bool extra,uint32_t profile) {
    auto tls=reinterpret_cast<Byte*>(*reinterpret_cast<uintptr_t*>(__readgsqword(0x58)));
    if (members!=expectedMembers || participant!=expectedParticipant || !add || extra || profile ||
        read<Byte*>(tls,0x1580)!=expectedContext || read<Byte*>(tls,0x1568)!=expectedContext+0x100)
        std::abort();
    ++joined;
}
Byte* instanceResult{};
unsigned componentCalls{},eventCalls{},refreshCalls{};
Byte* componentLookup(Byte* instance,uint32_t key,bool enabled) {
    if (instance!=instanceResult || key!=0x2c8 || !enabled) std::abort();
    ++componentCalls;
    return nullptr;
}
void recordEvent(void*,uint16_t participant,uint32_t asset) {
    if (participant!=expectedParticipant || asset!=766 || !contains(expectedMembers,participant) ||
        componentCalls!=1 || refreshCalls!=0)
        std::abort();
    ++eventCalls;
}
void recordRefresh(Byte* members,uint16_t participant) {
    if (members!=expectedMembers || participant!=expectedParticipant || !contains(members,participant) ||
        eventCalls!=1)
        std::abort();
    ++refreshCalls;
}
Byte* createInstance(Byte* creation,uint32_t asset,uint32_t kind,uint16_t participant,
                     const Byte* position,float scale,uint32_t count,uint16_t angle,
                     uint64_t options,void* extra) {
    if (!position || read<uint64_t>(position,0) || read<uint32_t>(position,8) ||
        std::bit_cast<uint32_t>(scale)!=0x3dfcd680u || count!=1 || angle || options || extra)
        std::abort();
    if (creation!=expectedCreation || asset!=766 || kind || participant!=expectedParticipant ||
        !contains(expectedMembers,participant) || read<uint64_t>(expectedMembers,0x48)!=1)
        std::abort();
    ++joined;
    return instanceResult;
}
void notify(void*,uintptr_t,const Byte* type,uintptr_t,const uint32_t* key) {
    if (*type!=1 || read<uint32_t>(type,4)!=8 || *key!=guid) std::abort();
    ++notified;
}
int run(Byte* base,bool isSteam,Byte* list,Byte* queue,Byte* state,Byte* profile) {
    auto update=reinterpret_cast<void(*)(Byte*)>(base+(isSteam?0x18c49f0:0x18c1030));
    auto joinSite=base+(isSteam?0x2655c0:0x2622d0);
    auto notifySite=base+(isSteam?0x18fe880:0x18faec0);
    VERIFY(MH_CreateHook(joinSite,reinterpret_cast<void*>(join),nullptr)==MH_OK &&
        MH_CreateHook(notifySite,reinterpret_cast<void*>(notify),nullptr)==MH_OK &&
        MH_EnableHook(joinSite)==MH_OK && MH_EnableHook(notifySite)==MH_OK);
    auto simulationSlot=base+(isSteam?0x62bc260:0x62b6f80);
    auto clockSlot=base+(isSteam?0x62bc248:0x62b6f68);
    auto originalSimulation=read<Byte*>(simulationSlot,0);
    auto originalClock=read<Byte*>(clockSlot,0);
    DWORD previous{},nested{},ignored{};
    VERIFY(VirtualProtect(simulationSlot,8,PAGE_READWRITE,&previous));
    VERIFY(VirtualProtect(clockSlot,8,PAGE_READWRITE,&nested));
    auto tls=reinterpret_cast<Byte*>(*reinterpret_cast<uintptr_t*>(__readgsqword(0x58)));
    auto priorSession=read<Byte*>(tls,0x1580);
    auto priorMeta=read<Byte*>(tls,0x1568);
    VERIFY(!priorSession && !priorMeta);
    Byte simulation[0x428]{},clock[0x88]{},context[0x528]{},rating[0x50]{},members[0x90]{};
    Byte end[32]{},node[32]{},member[32]{};
    Byte* bucket[]{node,node};
    Byte* membership[]{end,end};
    void* methods[]{nullptr,reinterpret_cast<void*>(sessionKey),nullptr,reinterpret_cast<void*>(ordinary)};
    put(simulationSlot,0,simulation+8);
    put(clockSlot,0,clock);
    put(simulation,0x3f8,end);
    put(simulation,0x408,bucket);
    put(simulation,0x48,context);
    put(context,0,methods);
    put(context,0x18,context+0x100);
    put(context,0x208,rating);
    put(context,0x3e0,members);
    put(members,0x40,end);
    put(members,0x50,membership);
    expectedMembers=members;
    expectedContext=context;
    guid=read<uint32_t>(queue,8);
    VERIFY(guid==602 && !read<uint64_t>(queue,16));
    put(node,0x10,guid);
    put(context,0x20,4u);
    put(clock,0x78,uint64_t{900});
    put(queue,16,uint64_t{1001});
    auto tick=[&](unsigned expectedJoins,unsigned events,bool retained) {
        joined=notified=0;
        expectedParticipant=read<uint16_t>(profile,0xa8);
        update(list);
        return joined==expectedJoins && notified==events &&
            read<uint32_t>(queue,8)==(retained?guid:0u) &&
            read<Byte*>(tls,0x1580)==priorSession && read<Byte*>(tls,0x1568)==priorMeta;
    };
    VERIFY(tick(0,0,true) && !rating[0x48]);
    put(clock,0x78,uint64_t{901});
    put(state,0x10,1u<<23);
    VERIFY(tick(0,0,true) && !rating[0x48]);
    put(state,0x10,0u);
    put(context,0x20,7u);
    VERIFY(tick(0,0,true) && !rating[0x48]);
    put(context,0x20,5u);
    put(context,0x208,uintptr_t{});
    VERIFY(tick(0,0,true));
    put(context,0x208,rating);
    put(context,0x3e0,uintptr_t{});
    VERIFY(tick(0,0,true) && rating[0x48]==1);
    put(context,0x3e0,members);
    VERIFY(tick(1,0,false) && read<uint64_t>(queue,16)==1001);
    // Already present. The normal case clears the request without joining.
    put(member,0x10,uint16_t{1});
    membership[0]=membership[1]=member;
    put(queue,8,guid);
    VERIFY(tick(0,0,false));
    // The participant 10 exception is restricted to this specific GUID.
    put(member,0x10,uint16_t{10});
    put(profile,0xa8,uint16_t{10});
    put(queue,8,guid);
    VERIFY(tick(0,0,false));
    guid=0x2bf45;
    put(node,0x10,guid);
    put(queue,8,guid);
    VERIFY(tick(1,0,false));
    put(profile,0xa8,uint16_t{1});
    bucket[0]=bucket[1]=end;
    put(queue,8,guid);
    VERIFY(tick(0,1,true));
    // Run the real participant insertion, forcing a failed instance
    // creation at the boundary. The original code must erase its node.
    auto factorySite=base+(isSteam?0x88ae60:0x887510);
    VERIFY(MH_RemoveHook(joinSite)==MH_OK);
    VERIFY(MH_CreateHook(factorySite,reinterpret_cast<void*>(createInstance),nullptr)==MH_OK &&
        MH_EnableHook(factorySite)==MH_OK);
    auto managerSlot=base+(isSteam?0x62da320:0x62d5050);
    auto oldManager=read<Byte*>(managerSlot,0);
    Byte catalog[0xfc0]{},description[32]{},creation[16]{};
    DWORD savedProtection{};
    VERIFY(VirtualProtect(managerSlot,8,PAGE_READWRITE,&savedProtection));
    put(catalog,0xf60,description);
    put(catalog,0xf68,description+32);
    put(description,0,uint16_t{1});
    put(description,8,766u);
    put(description,0x18,1);
    put(managerSlot,0,catalog);
    VERIFY(!read<Byte>(base,isSteam?0x62bc2b0:0x62b6fc8));
    bind(participantAsset,0x2db,participantProperty);
    put(context,0x2e8,creation);
    expectedCreation=creation;
    joined=0;
    contains=reinterpret_cast<Contains>(base+(isSteam?0x265530:0x262240));
    Byte* slots[16]{};
    for (auto& entry:slots) entry=end;
    put(end,0,end);
    put(end,8,end);
    put(members,0x38,1.0f);
    put(members,0x50,slots);
    put(members,0x58,slots+16);
    put(members,0x60,slots+16);
    put(members,0x68,uint64_t{7});
    put(members,0x70,uint64_t{8});
    bucket[0]=bucket[1]=node;
    guid=602;
    put(node,0x10,guid);
    auto beforeIssued=issued,beforeReleased=released;
    for (unsigned attempt=0;attempt<2;++attempt) {
        put(queue,8,guid);
        VERIFY(!contains(members,1) && tick(1,0,false));
        VERIFY(!contains(members,1) && !read<uint64_t>(members,0x48));
        VERIFY(read<Byte*>(end,0)==end && read<Byte*>(end,8)==end);
        for (auto entry:slots) VERIFY(entry==end);
        VERIFY(issued==beforeIssued+attempt+1 && released==beforeReleased+attempt+1 && intact());
    }
    // A real membership entry, with a synthetic instance and no optional
    // 2C8 component. Observe the two downstream notifications separately.
    auto eventSite=base+(isSteam?0x9bb290:0x9b7940);
    auto refreshSite=base+(isSteam?0x264440:0x261150);
    auto logSite=base+(isSteam?0x128970:0x1279f0);
    auto intercept=[](Byte* site,auto fn) {
        return MH_CreateHook(site,reinterpret_cast<void*>(fn),nullptr)==MH_OK &&
            MH_EnableHook(site)==MH_OK;
    };
    VERIFY(intercept(eventSite,recordEvent) && intercept(refreshSite,recordRefresh) &&
        intercept(logSite,+[](){return false;}));
    auto listeners=base+(isSteam?0x62bed90:0x62b9ac0);
    VERIFY(read<uintptr_t>(listeners,0)==read<uintptr_t>(listeners,8));
    Byte instance[0x30]{};
    void* vtable[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(componentLookup)};
    put(instance,0,vtable);
    put(instance,0x28,uint64_t{0x8765432112345678ull});
    instanceResult=instance;
    put(queue,8,guid);
    VERIFY(tick(1,0,false) && contains(members,1) && read<uint64_t>(members,0x48)==1);
    auto created=read<Byte*>(end,0);
    VERIFY(created!=end && read<Byte*>(end,8)==created && read<uint16_t>(created,0x10)==1 &&
        read<uint64_t>(created,0x14)==read<uint64_t>(instance,0x28));
    VERIFY(componentCalls==1 && eventCalls==1 && refreshCalls==1);
    put(queue,8,guid);
    VERIFY(tick(0,0,false) && contains(members,1) && read<Byte*>(end,0)==created &&
        componentCalls==1 && eventCalls==1 && refreshCalls==1);
    using Erase=void*(*)(Byte*,Byte**,Byte*);
    auto erase=reinterpret_cast<Erase>(base+(isSteam?0x2b5000:0x2b1d10));
    Byte* successor{};
    VERIFY(erase(members+0x38,&successor,created)==&successor && successor==end);
    VERIFY(!contains(members,1) && issued==beforeIssued+3 && released==beforeReleased+3 && intact());
    instanceResult=nullptr;
    VERIFY(MH_RemoveHook(eventSite)==MH_OK && MH_RemoveHook(refreshSite)==MH_OK &&
        MH_RemoveHook(logSite)==MH_OK);
    put(managerSlot,0,oldManager);
    VERIFY(VirtualProtect(managerSlot,8,savedProtection,&ignored));
    VERIFY(MH_RemoveHook(factorySite)==MH_OK);
    expectedCreation=nullptr;
    contains=nullptr;
    expectedContext=expectedMembers=nullptr;
    put(clockSlot,0,originalClock);
    put(simulationSlot,0,originalSimulation);
    VERIFY(VirtualProtect(clockSlot,8,nested,&ignored) && VirtualProtect(simulationSlot,8,previous,&ignored));
    VERIFY(MH_RemoveHook(notifySite)==MH_OK);
    return 0;
}
}
