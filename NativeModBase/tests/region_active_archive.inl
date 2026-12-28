namespace active_test {
using Word=uint16_t;
using List=ActiveRegions;
List::Original originalRow{};
nmb::enum_archive::TypeCodec codec{};
const List* routes{};
void* readPC{};
void* writePC{};
unsigned reads{},writes{},errors{};
void* constructionRead{};
void* constructionWrite{};
unsigned visits{};
void item(void* db,Word* ordinal) {
    if (routes && _ReturnAddress()==readPC) {
        ++reads;
        if (!routes->read(codec,originalRow,db,ordinal)) ++errors;
    } else if (routes && _ReturnAddress()==writePC) {
        ++writes;
        if (!routes->write(codec,originalRow,db,ordinal)) ++errors;
    } else if (routes && _ReturnAddress()==constructionRead) {
        ++visits;
        if (!routes->readConstruction(codec,originalRow,db,ordinal)) ++errors;
    } else if (routes && _ReturnAddress()==constructionWrite) {
        ++visits;
        if (!routes->writeConstruction(codec,originalRow,db,ordinal)) ++errors;
    } else originalRow(db,ordinal);
}
struct Row {
    uint32_t profile,pad;
    size_t flags,count;
    Word* data;
    Word local[8];
};
static_assert(sizeof(Row)==48 && offsetof(Row,data)==24);
List::Numeric numeric{};
List::Integer integer{};
void* mapPC{};
unsigned maps{};
bool nativeMap{};
void mapField(void* db,const char* key,Word* value,Word fallback) {
    if (!routes || _ReturnAddress()!=mapPC) return numeric(db,key,value,fallback);
    ++maps;
    if (nativeMap) return numeric(db,key,value,fallback);
    if (std::strcmp(key,"region") || fallback!=1) { ++errors; return; }
    if (static_cast<Byte*>(db)[0x40]) {
        if (!routes->readMap(codec,integer,db,*value)) ++errors;
    } else if (!routes->writeMap(numeric,db,*value)) ++errors;
}
struct Requirement {
    Word region,pad;
    uint32_t type;
    Word level,pad2;
    uint32_t amount;
};
static_assert(sizeof(Requirement)==16);
List::Numeric direct{};
void* requirementPC{};
void requirementField(void* db,const char* key,Word* value,Word fallback) {
    if (!routes || _ReturnAddress()!=requirementPC) return direct(db,key,value,fallback);
    ++visits;
    if (std::strcmp(key,"Region") || fallback!=1) { ++errors; return; }
    if (static_cast<Byte*>(db)[0x40]) {
        if (!routes->readRequirement(codec,integer,db,*value)) ++errors;
    } else if (!routes->writeRequirement(codec,direct,db,*value)) ++errors;
}
struct Settings {
    uint64_t pad;
    Word size,type,region,subregion,difficulty,fertility,resources,islands,game,pad2;
    uint32_t seed,maxCount,pad3;
    Row *begin,*end,*capacity;
    uint32_t priority,first;
    void* enforced[3];
};
static_assert(offsetof(Settings,region)==12 && offsetof(Settings,begin)==40 &&
              offsetof(Settings,enforced)==72 && sizeof(Settings)==96);
using Buffer=std::vector<Byte>;
#include "region_session_archive.inl"
int run(const nmb_test::OfflineImage& file,bool isSteam) {
    using nmb::save_data::native::read;
    auto base=file.base;
    auto shift=isSteam?0x39a0:0;
    readPC=base+0x1190cf9+shift;
    writePC=base+0x1191636+shift;
    codec={reinterpret_cast<decltype(codec.lookup)>(base+0xb1f40),
        reinterpret_cast<decltype(codec.begin)>(base+0x98f20),
        reinterpret_cast<decltype(codec.field)>(base+0x99860),
        reinterpret_cast<decltype(codec.end)>(base+0x98ec0),
        reinterpret_cast<decltype(codec.open)>(base+0x99350),
        reinterpret_cast<decltype(codec.pop)>(base+0x9c440)};
    auto init=reinterpret_cast<void*(*)(void*)>(base+0x982f0);
    auto parse=reinterpret_cast<bool(*)(void*,const void*,uint32_t)>(base+0x99120);
    auto finish=reinterpret_cast<void(*)(void*)>(base+0x993e0);
    auto dispose=reinterpret_cast<void(*)(void*)>(base+0x98580);
    auto serialize=reinterpret_cast<void(*)(void*,void*,Row*)>(base+0x1196f10+shift);
    VERIFY(MH_Initialize()==MH_OK);
    auto hook=[&](size_t address,auto fn,void** out=nullptr) {
        return MH_CreateHook(base+address,reinterpret_cast<void*>(fn),out)==MH_OK;
    };
    VERIFY(hook(isSteam?0x43d5968:0x43d2088,allocate));
    VERIFY(hook(isSteam?0x43d5960:0x43d2080,release));
    VERIFY(hook(isSteam?0x43d8b60:0x43d5280,pool_test::child_test::zero));
    VERIFY(hook(isSteam?0x43f72a0:0x43f39c0,parties::allocateWords));
    VERIFY(hook(isSteam?0x43f7284:0x43f39a4,pool_test::child_test::alignedFree));
    VERIFY(hook(isSteam?0x43d82b0:0x43d49d0,pool_test::child_test::moveBytes));
    VERIFY(hook(0x51370,+[](Byte c)->Byte {return c>='A' && c<='Z'?Byte(c+32):c;}));
    static Byte selection[0x350]{},clockState[0x90]{};
    clockState[0x18]=1;
    session_test::put(selection,0x2a8,+selection);
    VERIFY(pool_test::install(file,isSteam?0x62bc248:0x62b6f68,clockState));
    VERIFY(hook(0xd2230,+[]()->void* {return nullptr;}));
    VERIFY(pool_test::install(file,isSteam?0x62bc250:0x62b6f70,selection+8));
    namespace workerPath=session_test::worker_test;
    VERIFY(pool_test::install(file,isSteam?0x62bc260:0x62b6f80,workerPath::simulation+8));
    VERIFY(!read<void*>(base,isSteam?0x62bc230:0x62b6f50));
    session_test::put(workerPath::scheduler,0x136c,3u);
    VERIFY(pool_test::install(file,isSteam?0x62bc210:0x62b6f30,workerPath::scheduler));
    VERIFY(hook(0xca070,workerPath::enqueue));
    // Resolve only the pinned synchronization imports on the offline copy.
    auto syncImport=[&](size_t offset,uintptr_t hint,auto fn) {
        return pool_test::install(file,(isSteam?0x4ec95c0:0x4ec65b0)+offset,
            reinterpret_cast<void*>(fn),hint+(isSteam?0x4880:0));
    };
    VERIFY(syncImport(0,0x5e4cdd6,&InitializeCriticalSection));
    VERIFY(syncImport(8,0x5e4cdf2,&DeleteCriticalSection));
    VERIFY(syncImport(0x10,0x5e4ce0a,&EnterCriticalSection));
    VERIFY(syncImport(0x18,0x5e4ce22,&TryEnterCriticalSection));
    VERIFY(syncImport(0x20,0x5e4ce3c,&LeaveCriticalSection));
    VERIFY(syncImport(0x80,0x5e4cf2e,&InitializeConditionVariable));
    VERIFY(syncImport(0x88,0x5e4cf4c,&workerPath::sleepGroup));
    VERIFY(syncImport(0x90,0x5e4cf68,&WakeConditionVariable));
    VERIFY(hook(isSteam?0xea2a0:0xe9320,session_test::currentManager,reinterpret_cast<void**>(&session_test::selectedManager)));
    namespace sessionHooks=nmb::enum_archive::live::sessions;
    nmb::HookRegistry physical;
    VERIFY(!sessionHooks::prepare(physical,base,!isSteam) && physical.hooks().empty());
    VERIFY(sessionHooks::prepare(physical,base,isSteam));
    VERIFY(sessionHooks::prepare(physical,base,isSteam) && physical.hooks().size()==std::size(sessionHooks::targets));
    nmb::HookRegistry conflict;
    void* otherSlot{};
    auto otherHook=physical.hooks().back();
    otherHook.original=&otherSlot;
    VERIFY(conflict.require(otherHook) && !sessionHooks::prepare(conflict,base,isSteam) && conflict.hooks().size()==1);
    // Require the real tree and session groups together on both images.
    // A conflict at the last tree target must leave earlier requests intact.
    namespace treeHooks=nmb::enum_archive::live::tree;
    const auto sessionCount=physical.hooks().size();
    auto treeConflict=physical;
    VERIFY(!treeHooks::prepare(physical,base,!isSteam) && physical.hooks().size()==sessionCount);
    VERIFY(treeHooks::prepare(physical,base,isSteam) && treeHooks::prepare(physical,base,isSteam));
    VERIFY(physical.hooks().size()==sessionCount+std::size(treeHooks::targets));
    auto otherTree=physical.hooks().back();
    otherTree.original=&otherSlot;
    VERIFY(treeConflict.require(otherTree));
    const auto priorHooks=treeConflict.hooks();
    VERIFY(!treeHooks::prepare(treeConflict,base,isSteam) && treeConflict.hooks().size()==priorHooks.size());
    for(size_t i=0;i<priorHooks.size();++i) {
        const auto& prior=priorHooks[i];
        const auto& actual=treeConflict.hooks()[i];
        VERIFY(prior.id==actual.id && prior.target==actual.target && prior.original==actual.original &&
               prior.detour==actual.detour && prior.guarded_before==actual.guarded_before &&
               prior.guarded_after==actual.guarded_after && treeConflict.require(prior));
    }
    for(auto& spec:physical.hooks()) VERIFY(MH_CreateHook(spec.target,spec.detour,spec.original)==MH_OK);
    namespace adapter=nmb::enum_archive::live;
    VERIFY(adapter::verified(base,isSteam));
    VERIFY(pool_test::install(file,isSteam?0x62d5b88:0x62d08b0,session_test::setupManager+8));
    for(auto i:{1,2,5}) {
        auto& e=adapter::entries[i];
        VERIFY(hook(isSteam?e.s:e.u,e.hook.detour,e.hook.original));
    }
    VERIFY(hook(isSteam?0xa8d83b:0xa89e9b,session_test::SessionOuterExit));
    VERIFY(hook(isSteam?0xa8e23f:0xa8a89f,session_test::SessionOuterExit));
    VERIFY(hook(isSteam?0x363232:0x35ff42,session_test::SessionExit));
    VERIFY(hook(isSteam?0x363e45:0x360b55,session_test::SessionExit));
    VERIFY(hook(isSteam?0x7323fa:0x72eb3a,session_test::SessionLoadExit));
    VERIFY(hook(isSteam?0x72e86d:0x72afad,session_test::SessionLoadExit));
    VERIFY(hook(isSteam?0x72da2c:0x72a16c,session_test::SessionLoadPathExit));
    session_test::pc=base+(isSteam?0x72f11a:0x72b85a);
    session_test::methods[33]=reinterpret_cast<void*>(&session_test::name);
    session_test::methods[21]=reinterpret_cast<void*>(&session_test::inspect);
    constructionRead=base+(isSteam?0x148f771:0x148bdb1);
    constructionWrite=base+(isSteam?0x148f7af:0x148bdef);
    // Private image only. Skip unrelated AI managers after Region and
    // retain the original SessionRole tail and matching epilogue.
    VERIFY(hook(isSteam?0x148f7b7:0x148bdf7,base+(isSteam?0x14900ad:0x148c6ed)));
    requirementPC=base+(isSteam?0x1466b80:0x14631c0);
    auto requirementTarget=base+(isSteam?0xbdb720:0xbd7d80);
    mapPC=base+0x1186f61+shift;
    integer=reinterpret_cast<List::Integer>(base+0x99720);
    VERIFY(hook(isSteam?0x7d4930:0x7d0fc0,mapField,reinterpret_cast<void**>(&numeric)));
    for(auto pc:{constructionRead,constructionWrite}) {
        VERIFY(!std::memcmp(static_cast<Byte*>(pc)-15,"\x49\x8d\x97\xc0\0\0\0\x48\x8b\xcf",10));
        VERIFY(hook(static_cast<Byte*>(pc)-base,session_test::SessionRegionExit));
    }
    originalRow=sessionHooks::regionRow;
    VERIFY(originalRow);
    auto previousArchive=std::exchange(adapter::image,base);
    auto previousProfile=std::exchange(adapter::steam,isSteam);
    auto previousCodec=std::exchange(adapter::codec,codec);
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    std::array<NmbEnumRoute,24> a{},b{};
    for (unsigned j=0;j<24;++j) {
        Word id=j==0?Word{12}:j==23?Word{65534}:Word(500+j);
        a[j]={id,Word(8+j),Word(31-j),1};
        b[j]={id,Word(8+j),Word(8+j),1};
    }
    auto left=List::make(a,32),right=List::make(b,32);
    VERIFY(left && right && !List::make(a,31));
    auto fixedRoutes=List::makeFixed(base,isSteam);
    VERIFY(fixedRoutes && !List::makeFixed(base,!isSteam));
    auto fixed=&*fixedRoutes;
    for (Word i=8;i<32;++i) {
        Word value{};
        VERIFY(fixed->outgoing(i)==i+4 && fixed->incoming(Word(i+4),value) && value==i);
    }
    Word missingId{};
    VERIFY(!fixed->incoming(36,missingId) && !fixed->outgoing(32));
    {
        alignas(16) Byte db[0xd8]{};
        init(db);
        db[0x40]=0; db[0x42]=1; db[0x78]=1;
        uint32_t version=29;
        integer(db,"SessionFileVersion",&version,0);
        codec.begin(db,"GameSessionManager");
        codec.begin(db,"Region");
        Word value=8;
        VERIFY(right->writeConstruction(codec,originalRow,db,&value));
        codec.end(db);
        codec.end(db);
        finish(db);
        auto data=read<Byte**>(db,0x58);
        Buffer bytes(data[0],data[1]);
        dispose(db);
        auto reader=reinterpret_cast<session_test::Reader>(base+(isSteam?0x72e950:0x72b090));
        using Pair=nmb::enum_archive::Pair;
        auto transfer=reinterpret_cast<void(*)(void*,const char*,Pair*)>(base+(isSteam?0x739c70:0x7363b0));
        auto retain=reinterpret_cast<Pair*(*)(Pair*,const Pair*)>(base+(isSteam?0x135210:0x134290));
        auto drop=reinterpret_cast<void(*)(Pair*)>(base+0x53fe0);
        nmb::save_data::native::FileDbBuffer blob{bytes.data(),bytes.data()+bytes.size(),bytes.data()+bytes.size()};
        Pair source{&blob,nullptr};
        std::memset(db,0,sizeof db);
        init(db);
        db[0x40]=0; db[0x42]=1; db[0x78]=1;
        codec.begin(db,"GameSessions");
        transfer(db,"SessionData",&source);
        codec.end(db);
        finish(db);
        data=read<Byte**>(db,0x58);
        Buffer outer(data[0],data[1]);
        dispose(db);
        // The deferred callback serializes a child FileDB already
        // populated by its producer. It does not revisit the AI objects.
        alignas(16) Byte child[0xd8]{};
        init(child);
        child[0x40]=0; child[0x42]=1; child[0x78]=1;
        integer(child,"SessionFileVersion",&version,0);
        codec.begin(child,"GameSessionManager");
        codec.begin(child,"Region");
        VERIFY(right->writeConstruction(codec,originalRow,child,&value));
        codec.end(child);
        codec.end(child);
        void* closure[]{base+(isSteam?0x50c4d48:0x50c16b8),child,nullptr};
        void* wrapper[9]{};
        wrapper[8]=closure;
        VERIFY(read<void*>(closure[0],16)==base+(isSteam?0x73f910:0x73c050));
        std::memset(db,0,sizeof db);
        init(db);
        db[0x40]=0; db[0x42]=1; db[0x78]=1;
        codec.begin(db,"GameSessions");
        reinterpret_cast<void(*)(void*,void*)>(base+0xb3720)(wrapper,db);
        VERIFY(!read<uint32_t>(child,0x70) && read<uint32_t>(db,0x78)==2);
        codec.end(db);
        finish(db);
        data=read<Byte**>(db,0x58);
        VERIFY(Buffer(data[0],data[1])==outer);
        dispose(db);
        dispose(child);
        // Enter the producer before the child FileDB exists. Supply
        // only the manager callback and let Vanilla create the version,
        // group, shared output, and deferred SessionData payload.
        session_test::nestedBase=base;
        session_test::nestedSteam=isSteam;
        session_test::writerPC=base+(isSteam?0x739c54:0x736394);
        session_test::methods[21]=reinterpret_cast<void*>(&session_test::emit);
        session_test::Writes handoff;
        auto& key=session_test::writeKey;
        key={41,child,db,{db,child}};
        auto directory=std::make_shared<nmb::enum_archive::Directory>();
        directory->generation=41;
        directory->receipt=17;
        directory->regions=std::make_shared<ArchiveProjection>(ArchiveProjection{{},*left});
        // Independent expected bytes for the second session. Emit its
        // saved ID directly, without using the directory under test.
        auto sessionBytes=[&](Word lastId) {
            std::memset(db,0,sizeof db);
            init(db);
            db[0x40]=0; db[0x42]=1; db[0x78]=1;
            integer(db,"SessionFileVersion",&version,0);
            codec.begin(db,"GameSessionManager");
            codec.begin(db,"Region");
            codec.begin(db,"value");
            codec.field(db,"id",&lastId,UINT16_MAX);
            codec.end(db);
            codec.end(db);
            codec.end(db);
            finish(db);
            data=read<Byte**>(db,0x58);
            Buffer result(data[0],data[1]);
            dispose(db);
            return result;
        };
        auto otherBytes=sessionBytes(65534);
        VERIFY(sessionBytes(12)==bytes);
        auto fixedLast=sessionBytes(35);
        VERIFY(otherBytes!=bytes && !session_test::jobCases(base,isSteam,directory,bytes,otherBytes,fixedLast));
        auto parent=handoff.begin(wrapper,key,directory,17);
        VERIFY(parent && !handoff.begin(wrapper,key,directory,17));
        struct Closure { Byte* table; void* owner; uint32_t guid,pad; };
        Closure sourceTask{base+(isSteam?0x50c4e18:0x50c1788),wrapper,180023,0},task{};
        auto copyTask=read<Closure*(*)(const Closure*,Closure*)>(sourceTask.table,0);
        VERIFY(copyTask(&sourceTask,&task)==&task && task.owner==wrapper && task.guid==180023);
        VERIFY(handoff.schedule(parent,&task.owner,task.owner,task.guid));
        VERIFY(!handoff.worker(&sourceTask.owner,task.owner,task.guid));
        session_test::emitted=0;
        Pair generated{};
        auto produce=reinterpret_cast<Byte(*)(void*,Pair*)>(base+(isSteam?0x7261b0:0x722ed0));
        Byte produced{};
        auto oldArchiveImage=std::exchange(adapter::image,base);
        auto oldArchiveSteam=std::exchange(adapter::steam,isSteam);
        std::thread producer([&]{
            workerPath::Blocking childBarrier;
            workerPath::blocking=&childBarrier;
            auto group=session_test::childGroup;
            session_test::put(group,0,&childBarrier.ready);
            session_test::put(group,8,&childBarrier.mutex);
            session_test::writing=handoff.worker(&task.owner,task.owner,task.guid);
            produced=produce(nullptr,&generated);
            if (session_test::writing || !childBarrier.entered || !session_test::delayedChild.joinable() ||
                read<void*>(generated.object,0xa0)!=group) std::abort();
            session_test::delayedChild.join();
            if(session_test::nestedCalls!=1 || read<unsigned>(group,16)) std::abort();
            session_test::put(group,0,uintptr_t{});
            session_test::put(group,8,uintptr_t{});
            workerPath::blocking=nullptr;
        });
        producer.join();
        adapter::image=oldArchiveImage;
        adapter::steam=oldArchiveSteam;
        VERIFY(produced==1 && generated && session_test::emitted==1);
        std::puts("Session jobs: native child worker completed after manager return");
        VERIFY(!handoff.worker(&task.owner,task.owner,task.guid));
        VERIFY(handoff.close(parent));
        VERIFY(!session_test::writing && !handoff.worker(&task.owner,task.owner,task.guid));
        auto next=handoff.begin(wrapper,key,directory,17);
        VERIFY(next && !handoff.close(parent) && !session_test::writing);
        VERIFY(!handoff.schedule(parent,&task.owner,task.owner,task.guid));
        VERIFY(!handoff.worker(&task.owner,task.owner,task.guid));
        VERIFY(handoff.schedule(next,&task.owner,task.owner,task.guid));
        VERIFY(!handoff.worker(&task.owner,task.owner,task.guid+1));
        VERIFY(!handoff.worker(&task.owner,task.owner,task.guid));
        VERIFY(!handoff.schedule(next,&task.owner,task.owner,task.guid));
        VERIFY(handoff.schedule(next,&sourceTask.owner,task.owner,task.guid));
        auto stale=handoff.worker(&sourceTask.owner,task.owner,task.guid);
        VERIFY(stale && !handoff.close(stale));
        VERIFY(!handoff.close(next) && !next && !stale && !handoff.worker(&task.owner,task.owner,task.guid));
        auto reused=handoff.begin(wrapper,key,directory,17);
        VERIFY(reused && !stale && !handoff.schedule(parent,&task.owner,task.owner,task.guid));
        VERIFY(handoff.close(reused));
        for (unsigned badInput=0;badInput<3;++badInput) {
            auto bad=handoff.begin(wrapper,key,directory,17);
            VERIFY(bad && !handoff.schedule(bad,badInput==0?nullptr:&task.owner,
                badInput==1?child:task.owner,badInput==2?0:task.guid));
            VERIFY(!handoff.close(bad) && !bad);
        }
        // Keep the child alive beyond the submitting manager. Only the
        // exact callback, FileDB, manager and context may consume it.
        for (unsigned variant=0;variant<14;++variant) {
            using Writes=session_test::Writes;
            Byte saveContext[0x30]{},parentDb[0xd8]{},nestedDb[0xd8]{};
            pool_test::put(saveContext,16,uint32_t{11});
            Writes::Identity actual{{wrapper,&task},nestedDb,&session_test::nestedManager,saveContext};
            auto batch=handoff.begin(wrapper,key,directory,17);
            VERIFY(batch && handoff.schedule(batch,&task.owner,task.owner,task.guid));
            Writes::Child pending;
            {
                Writes::Frame scope(handoff.worker(&task.owner,task.owner,task.guid),task.guid,
                    &session_test::manager,&session_test::manager,parentDb,saveContext,key,17);
                pending=scope.dispatch(variant==10?nestedDb:parentDb,actual,key,17);
                VERIFY(bool(pending)==(variant!=10));
                if (variant==11) VERIFY(!scope.dispatch(parentDb,actual,key,17));
                VERIFY(scope.finish(key,17));
            }
            if (variant==1) actual.callback.object=parentDb;
            if (variant==2) actual.callback.control=parentDb;
            if (variant==3) actual.manager=parentDb;
            if (variant==4) actual.context=parentDb;
            if (variant==5) actual.db=parentDb;
            if (variant==6) nestedDb[0x40]=1;
            if (variant==7) pool_test::put(saveContext,16,uint32_t{7});
            auto supplied=key;
            if (variant==8) ++supplied.generation;
            if (variant==12) VERIFY(!handoff.close(batch));
            if (variant!=13) {
                Writes::Frame work(std::move(pending),actual,supplied,variant==9?18:17);
                bool accepted=variant==0 || variant==11;
                VERIFY(bool(Writes::Frame::current(nestedDb,key,17))==accepted);
                VERIFY(work.finish(key,17)==accepted && !work.finish(key,17));
            }
            VERIFY(handoff.close(batch)==(variant==0) && !pending);
        }
        VERIFY(!session_test::deferredCases(handoff,directory,wrapper,&task.owner));
        session_test::methods[21]=reinterpret_cast<void*>(&session_test::inspect);
        VERIFY(read<uint32_t>(generated.control,8)==1);
        std::memcpy(closure+1,&generated,sizeof generated);
        std::memset(db,0,sizeof db);
        init(db);
        db[0x40]=0; db[0x42]=1; db[0x78]=1;
        codec.begin(db,"GameSessions");
        reinterpret_cast<void(*)(void*,void*)>(base+0xb3720)(wrapper,db);
        codec.end(db);
        finish(db);
        data=read<Byte**>(db,0x58);
        // 993E0 writes the parent's +74 counter plus one at trailer +4.
        // The three records inserted by 9CED0 have their own counter.
        Buffer merged(data[0],data[1]);
        constexpr size_t payloadStart=24;
        VERIFY(bytes.size()>=24 && outer.size()>=payloadStart+bytes.size());
        VERIFY(std::equal(bytes.begin(),bytes.end(),outer.begin()+payloadStart));
        auto counter=payloadStart+bytes.size()-20;
        auto expected=outer;
        VERIFY(read<unsigned>(expected.data(),counter)==6);
        pool_test::put(expected.data(),counter,3u);
        VERIFY(merged==expected);
        // Both readers below consume the unmodified output of the merge.
        outer=std::move(merged);
        dispose(db);
        VERIFY(read<unsigned>(session_test::controlBlock,8)==1);
        drop(&generated);
        Pair parents[2]{},retained[2]{};
        for (unsigned i=0;i<2;++i) {
            std::memset(db,0,sizeof db);
            init(db);
            VERIFY(parse(db,outer.data(),uint32_t(outer.size())) && codec.open(db,"GameSessions"));
            transfer(db,"SessionData",&parents[i]);
            codec.pop(db);
            dispose(db);
            VERIFY(parents[i] && retain(&retained[i],&parents[i])==&retained[i] && retained[i]==parents[i]);
            VERIFY(read<uint32_t>(parents[i].control,8)==2);
        }
        VERIFY(parents[0].object!=parents[1].object && parents[0].control!=parents[1].control);
        session_test::Trial reverse(retained[0],*left,31),identity(retained[1],*right,8);
        std::barrier overlap(2);
        reverse.overlap=identity.overlap=&overlap;
        int result=-1;
        std::thread worker([&]{ result=session_test::execute(reader,reverse); });
        auto local=session_test::execute(reader,identity);
        worker.join();
        for (auto& ownerPair:parents) drop(&ownerPair);
        VERIFY(!result && !local && allocated==released);
        // Compare every stock ordinal and the empty sentinel byte-for-byte
        // with the original helper. Extended IDs must survive a different
        // process order. Never confirm a missing write or read route.
        auto fromMember=[&](Buffer& buffer,const List& list,Word expectedValue,bool refuse) {
            nmb::save_data::native::FileDbBuffer body{buffer.data(),buffer.data()+buffer.size(),buffer.data()+buffer.size()};
            uint32_t refs[]{0,0,2,1};
            session_test::Trial check({&body,refs},list,expectedValue);
            std::barrier alone(1);
            check.overlap=&alone;
            check.refuse=refuse;
            return session_test::execute(reader,check);
        };
        auto emptyList=List::make({},8);
        VERIFY(emptyList && !fromMember(bytes,*emptyList,UINT16_MAX,true));
        // Exercise the fixed rows through the installed session hook too.
        // On the second pass emit the expected ID without using the route.
        for(bool numbered:{false,true}) for(unsigned index=0;index<34;++index) {
            if (numbered && !index) {
                auto copy=std::make_shared<nmb::enum_archive::Directory>();
                copy->generation=directory->generation;
                copy->receipt=directory->receipt;
                copy->regions=std::make_shared<ArchiveProjection>(ArchiveProjection{{},*fixed});
                directory=std::move(copy);
            }
            const Word input=index==33?UINT16_MAX:Word(index);
            const bool missingRow=index==32;
            Buffer encoded;
            for(unsigned pass=0;pass<2;++pass) {
                std::memset(db,0,sizeof db);
                init(db);
                db[0x40]=0; db[0x42]=1; db[0x78]=1;
                version=29;
                integer(db,"SessionFileVersion",&version,0);
                codec.begin(db,"GameSessionManager");
                codec.begin(db,"Region");
                auto localValue=input;
                if(!pass) {
                    auto ticket=handoff.begin(wrapper,key,directory,17);
                    VERIFY(ticket && handoff.schedule(ticket,&task.owner,wrapper,180023));
                    Byte ctx[0x30]{};
                    pool_test::put(ctx,16,11u);
                    session_test::Writes::Frame bound(handoff.worker(&task.owner,wrapper,180023),180023,
                        &session_test::manager,&session_test::manager,db,ctx,key,17);
                    session_test::constructionAt(constructionWrite,db,localValue);
                    VERIFY(bound.finish(key,17)!=missingRow && handoff.close(ticket)!=missingRow);
                } else if (numbered && input>=8 && input<32) {
                    Word wire=Word(input+4);
                    codec.begin(db,"value");
                    codec.field(db,"id",&wire,UINT16_MAX);
                    codec.end(db);
                } else originalRow(db,&localValue);
                VERIFY(localValue==input);
                codec.end(db);
                codec.end(db);
                finish(db);
                auto output=read<Byte**>(db,0x58);
                Buffer resultBytes(output[0],output[1]);
                dispose(db);
                if(!pass) encoded=std::move(resultBytes);
                else VERIFY(encoded==resultBytes);
                if(missingRow || (!numbered && input>=8 && input<32)) break;
            }
            if(!missingRow) {
                const auto expectedOrdinal=!numbered && input>=8 && input<32?Word(39-input):input;
                VERIFY(!fromMember(encoded,numbered?*fixed:*right,expectedOrdinal,false));
            }
        }
        std::puts("ConstructionAI session hook: 8 stock, 24 reordered, 24 fixed, empty, missing write and missing read");
        // Use the full native optional serializer inside the actual session
        // frame. Encode the expected double value wrapper independently.
        auto transferRegion=reinterpret_cast<session_test::Transfer>(base+0x1025b90+shift);
        RegionTable numberedNames;
        VERIFY(RegionTable::makeFixed(base,isSteam,numberedNames));
        auto transferDir=std::make_shared<nmb::enum_archive::Directory>();
        transferDir->generation=directory->generation;
        transferDir->receipt=directory->receipt;
        transferDir->regions=std::make_shared<ArchiveProjection>(
            ArchiveProjection{numberedNames,*fixed,numberedNames.count,{}});
        auto transferDelivery=nmb::deliveryEnabled.exchange(true);
        auto transferSource=nmb::enum_archive::src::enabled.exchange(true);
        auto transferCatalog=nmb::enum_archive::src::Catalog::makeFixed(base,isSteam,NMB_SOURCE_SOCKETS_TREES_ITEMS);
        VERIFY(transferCatalog && transferCatalog->trees);
        transferCatalog->regions=numberedNames;
        auto oldTransferCatalog=nmb::enum_archive::src::catalog.exchange(std::move(transferCatalog));
        VERIFY(adapter::enabled());
        for(unsigned index=0;index<36;++index) {
            const bool revoked=index==35;
            const bool badId=index==34;
            const Word input=revoked?Word{8}:index>=32?UINT16_MAX:Word(index);
            const bool present=index!=33;
            Buffer encoded;
            for(unsigned pass=badId?1u:0u;pass<2;++pass) {
                std::memset(db,0,sizeof db);
                init(db);
                db[0x40]=0; db[0x42]=1; db[0x78]=1;
                version=29;
                integer(db,"SessionFileVersion",&version,0);
                codec.begin(db,"GameSessionManager");
                if(!pass) {
                    auto ticket=handoff.begin(wrapper,key,transferDir,17);
                    VERIFY(ticket && handoff.schedule(ticket,&task.owner,wrapper,180023));
                    Byte ctx[0x30]{};
                    pool_test::put(ctx,16,11u);
                    session_test::Writes::Frame bound(handoff.worker(&task.owner,wrapper,180023),180023,
                        &session_test::manager,&session_test::manager,db,ctx,key,17);
                    session_test::OptionalRegion field{input,Byte(present)};
                    if(revoked) nmb::deliveryEnabled.store(false);
                    transferRegion(db,nullptr,&field,nullptr);
                    if(revoked) nmb::deliveryEnabled.store(true);
                    VERIFY(field.value==input && field.present==Byte(present) && field.guard==0x12345678);
                    VERIFY(bound.finish(key,17)!=revoked && handoff.close(ticket)!=revoked);
                } else {
                    codec.begin(db,"AssociatedRegion");
                    if(present) {
                        codec.begin(db,"value");
                        if(badId || (!revoked && input>=8 && input<32)) {
                            Word wire=badId?Word{36}:Word(input+4);
                            codec.begin(db,"value");
                            codec.field(db,"id",&wire,UINT16_MAX);
                            codec.end(db);
                        } else {
                            Word stock=input;
                            originalRow(db,&stock);
                        }
                        codec.end(db);
                    }
                    codec.end(db);
                }
                codec.end(db);
                finish(db);
                auto output=read<Byte**>(db,0x58);
                Buffer resultBytes(output[0],output[1]);
                dispose(db);
                if(!pass || badId) encoded=std::move(resultBytes);
                else {
                    if(encoded!=resultBytes) std::printf("Transfer mismatch %u (%zu vs %zu bytes)\n",index,encoded.size(),resultBytes.size());
                    VERIFY(encoded==resultBytes);
                }
            }
            nmb::save_data::native::FileDbBuffer body{encoded.data(),encoded.data()+encoded.size(),encoded.data()+encoded.size()};
            uint32_t refs[]{0,0,2,1};
            session_test::Trial check({&body,refs},*fixed,revoked?Word{UINT16_MAX}:input,&numberedNames);
            std::barrier alone(1);
            check.overlap=&alone;
            check.transfer=transferRegion;
            check.transferPresent=present;
            check.refuse=badId || revoked;
            check.revokeTransfer=revoked;
            VERIFY(!session_test::execute(reader,check));
        }
        nmb::enum_archive::src::catalog.store(oldTransferCatalog);
        nmb::enum_archive::src::enabled.store(transferSource);
        nmb::deliveryEnabled.store(transferDelivery);
        std::puts("WorkforceTransfer AssociatedRegion: 32 ordinals, FFFF, absent optional, invalid ID 36 and revoked delivery on session writer and parser.");
        // A well-formed session archive can return success without
        // ever reaching the manager. No route may be confirmed by AL.
        std::memset(db,0,sizeof db);
        init(db);
        db[0x40]=0; db[0x42]=1; db[0x78]=1;
        integer(db,"SessionFileVersion",&version,0);
        codec.begin(db,"Other");
        codec.end(db);
        finish(db);
        data=read<Byte**>(db,0x58);
        Buffer other(data[0],data[1]);
        dispose(db);
        nmb::save_data::native::FileDbBuffer missing{other.data(),other.data()+other.size(),other.data()+other.size()};
        uint32_t control[]{0,0,2,1};
        VERIFY(!session_test::loadCases(base,isSteam,bytes,other,*left,*right));
        session_test::Trial skipped({&missing,control},*left,31);
        VERIFY(skipped.world.enter(skipped.job,false));
        session_test::Frame unconfirmed(skipped.world,skipped.job,skipped.node,&skipped.pair,skipped.world.key,17);
        version=0;
        VERIFY(reader(nullptr,&skipped.pair,&version)==1 && version==29 && control[2]==1);
        VERIFY(!unconfirmed.complete() && skipped.outcome==-1);
        printf("Session reader overlap: saved ID 12 resolved to %u and %u\n",reverse.expected,identity.expected);
    }
    // Restore the enclosing serializer for the standalone format matrix.
    adapter::image=previousArchive;
    adapter::steam=previousProfile;
    adapter::codec=previousCodec;
    auto rowTarget=base+(isSteam?0xbd8a80:0xbd50e0);
    for(auto pc:{constructionRead,constructionWrite,static_cast<void*>(rowTarget),static_cast<void*>(requirementTarget)}) {
        VERIFY(MH_DisableHook(pc)==MH_OK && MH_RemoveHook(pc)==MH_OK);
    }
    sessionHooks::regionRow=nullptr;
    sessionHooks::requirement=nullptr;
    VERIFY(hook(requirementTarget-base,requirementField,reinterpret_cast<void**>(&direct)));
    VERIFY(MH_EnableHook(requirementTarget)==MH_OK);
    originalRow=nullptr;
    VERIFY(hook(rowTarget-base,item,reinterpret_cast<void**>(&originalRow)));
    VERIFY(MH_EnableHook(rowTarget)==MH_OK);
    b.back().incoming=0;
    auto appended=List::make(b,32);
    VERIFY(appended);
    b[0].incoming=0;
    VERIFY(!List::make(b,32));
    b[0]=b[1];
    b[0].saved_ordinal=8;
    VERIFY(!List::make(b,32));
    b[0].saved_id=500;
    VERIFY(!List::make(b,32));
    auto settings=reinterpret_cast<void(*)(Settings*,void*)>(base+0x1186ef0+shift);
    auto mapRound=[&](Word ordinal,const List* writer,const List* reader,Word expected,unsigned rejected,Buffer& bytes) {
        Word input[]{1,7,8,31},output[4]{};
        Row src{73,0,8,4,input,{}},dst{0,0,8,4,output,{}};
        Settings a{0,2,3,ordinal,8,5,8,9,10,3,0,1234,17,0,&src,&src+1,&src+1,2,1,{}},b{};
        b.begin=&dst;
        b.end=b.capacity=&dst+1;
        alignas(16) Byte db[0xd8]{};
        init(db);
        db[0x40]=0; db[0x42]=1; db[0x78]=1;
        codec.begin(db,"MapGeneratorSettings");
        routes=writer;
        writes=errors=maps=0;
        settings(&a,db);
        routes=nullptr;
        VERIFY(!errors && writes==4 && maps==1 && a.region==ordinal && read<uint32_t>(db,0x78)==2);
        codec.end(db);
        finish(db);
        auto data=read<Byte**>(db,0x58);
        bytes.assign(data[0],data[1]);
        dispose(db);
        std::memset(db,0,sizeof db);
        init(db);
        VERIFY(parse(db,bytes.data(),uint32_t(bytes.size())) && codec.open(db,"MapGeneratorSettings"));
        auto frame=read<void*>(db,0x90);
        const auto depth=read<uint32_t>(db,0x78);
        routes=reader;
        reads=errors=maps=0;
        settings(&b,db);
        routes=nullptr;
        VERIFY(errors==rejected && maps==1 && reads==4 && b.region==expected);
        VERIFY(frame==read<void*>(db,0x90) && depth==read<uint32_t>(db,0x78));
        VERIFY(dst.count==4 && dst.profile==73 && output[0]==1 && output[1]==7);
        if (reader==fixed) VERIFY(output[2]==8 && output[3]==31);
        else VERIFY(output[2]==(reader==&*appended?UINT16_MAX:31) && output[3]==8);
        b.region=ordinal;
        b.begin=a.begin;
        b.end=b.capacity=a.end;
        VERIFY(!std::memcmp(&a,&b,sizeof a));
        codec.pop(db);
        dispose(db);
        return 0;
    };
    Buffer mapBytes;
    for (Word j=0;j<32;++j) {
        // Leave the numeric map field to Vanilla while retaining the
        // nested ID adapter for the participant row in the same object.
        Buffer nativeBytes;
        nativeMap=true;
        VERIFY(mapRound(j,fixed,fixed,j,0,nativeBytes)==0);
        nativeMap=false;
        VERIFY(mapRound(j,fixed,fixed,j,0,mapBytes)==0 && mapBytes==nativeBytes);
        VERIFY(mapRound(j,&*left,&*right,j<8?j:Word(39-j),0,mapBytes)==0);
        VERIFY(mapRound(j,&*right,&*left,j<8?j:Word(39-j),0,mapBytes)==0);
    }
    VERIFY(mapRound(8,&*left,&*appended,1,2,mapBytes)==0);
    VERIFY(!left->writeMap(nullptr,nullptr,32) && !left->writeMap(nullptr,nullptr,UINT16_MAX));
    // Do not trust the low WORD or a native size-mismatch fallback.
    auto malformed=[&](uint32_t raw,unsigned variantIndex,bool accepted,Word expected) {
        alignas(16) Byte db[0xd8]{};
        init(db);
        db[0x40]=0; db[0x42]=1; db[0x78]=1;
        codec.begin(db,"MapGeneratorSettings");
        if (variantIndex!=1) {
            codec.begin(db,"region");
            if (variantIndex==2) {
                Word narrow=Word(raw);
                codec.field(db,"region",&narrow,1);
            } else {
                integer(db,variantIndex==3?"other":"region",&raw,1);
                if (variantIndex==4) integer(db,"other",&raw,1);
            }
            codec.end(db);
            if (variantIndex==6 || variantIndex==7) {
                if (variantIndex==7) codec.begin(db,"child");
                Word extra=9;
                numeric(db,"region",&extra,1);
                if (variantIndex==7) codec.end(db);
            }
        }
        codec.end(db);
        finish(db);
        auto data=read<Byte**>(db,0x58);
        Buffer bytes(data[0],data[1]);
        if (variantIndex==5) {
            VERIFY(bytes.size()>=32 && read<uint32_t>(bytes.data(),16)==4);
            bytes[22]=1;
        }
        dispose(db);
        std::memset(db,0,sizeof db);
        init(db);
        VERIFY(parse(db,bytes.data(),uint32_t(bytes.size())) && codec.open(db,"MapGeneratorSettings"));
        auto frame=read<void*>(db,0x90);
        const auto depth=read<uint32_t>(db,0x78);
        Word result=0xbeef;
        VERIFY(left->readMap(codec,integer,db,result)==accepted && result==expected);
        VERIFY(frame==read<void*>(db,0x90) && depth==read<uint32_t>(db,0x78));
        codec.pop(db);
        dispose(db);
        return 0;
    };
    VERIFY(malformed(1,0,true,1)==0 && malformed(8,1,true,1)==0 && malformed(8,0,true,31)==0);
    VERIFY(malformed(8,7,true,31)==0);
    for (unsigned variantIndex:{2u,3u,4u,5u,6u}) VERIFY(malformed(8,variantIndex,false,1)==0);
    for (uint32_t raw:{32u,0x45670008u,0xffffu,0xffffffffu}) VERIFY(malformed(raw,0,false,1)==0);
    auto requirement=reinterpret_cast<void(*)(void*,void*,Requirement*)>(base+(isSteam?0x190cb40:0x1909180));
    struct Requirements { Requirement *first,*last,*capacity; };
    auto writeRequirements=reinterpret_cast<void(*)(void*,void*,Requirements*,Byte)>(
        base+(isSteam?0x18f96f0:0x18f5d30));
    auto requirementRound=[&](Word ordinal,const List* writer,const List* reader,Word expected,unsigned rejected) {
        Requirement src{ordinal,0,2,3,0,17},dst{};
        alignas(16) Byte db[0xd8]{};
        init(db);
        db[0x40]=0; db[0x42]=1; db[0x78]=1;
        codec.begin(db,"Requirements");
        routes=writer;
        errors=visits=0;
        requirement(db,nullptr,&src);
        routes=nullptr;
        VERIFY(!errors && visits==unsigned(writer!=nullptr) && src.region==ordinal && read<uint32_t>(db,0x78)==2);
        codec.end(db);
        finish(db);
        auto data=read<Byte**>(db,0x58);
        Buffer bytes(data[0],data[1]);
        dispose(db);
        if (writer==fixed) {
            // The real vector writer creates its own outer and anonymous
            // groups. Compare with the independently framed row above.
            std::memset(db,0,sizeof db);
            init(db);
            db[0x40]=0; db[0x42]=1; db[0x78]=1;
            Requirements single{&src,&src+1,&src+1};
            const auto prior=src;
            routes=writer;
            errors=visits=0;
            writeRequirements(db,nullptr,&single,0);
            routes=nullptr;
            VERIFY(!errors && visits==1 && read<uint32_t>(db,0x78)==1);
            VERIFY(single.first==&src && single.last==&src+1 && single.capacity==single.last &&
                   !memcmp(&prior,&src,sizeof src));
            finish(db);
            data=read<Byte**>(db,0x58);
            VERIFY(Buffer(data[0],data[1])==bytes);
            dispose(db);
        }
        VERIFY(bytes.size()>=48);
        if (ordinal==1 || (!writer && ordinal>=8)) VERIFY(!read<uint64_t>(bytes.data(),24));
        else {
            VERIFY(read<uint32_t>(bytes.data(),24)==2);
            VERIFY(read<Word>(bytes.data(),32)==(ordinal<5?ordinal:ordinal<8?ordinal+4:writer->outgoing(ordinal)));
        }
        std::memset(db,0,sizeof db);
        init(db);
        VERIFY(parse(db,bytes.data(),uint32_t(bytes.size())) && codec.open(db,"Requirements"));
        auto frame=read<void*>(db,0x90);
        const auto depth=read<uint32_t>(db,0x78);
        routes=reader;
        errors=visits=0;
        requirement(db,nullptr,&dst);
        routes=nullptr;
        VERIFY(errors==rejected && visits==unsigned(reader!=nullptr) && dst.region==expected);
        VERIFY(frame==read<void*>(db,0x90) && depth==read<uint32_t>(db,0x78));
        VERIFY(dst.type==src.type && dst.level==src.level && dst.amount==src.amount);
        codec.pop(db);
        dispose(db);
        return 0;
    };
    for (Word j=0;j<32;++j) {
        VERIFY(requirementRound(j,fixed,fixed,j,0)==0);
        VERIFY(requirementRound(j,nullptr,nullptr,j<8?j:1,0)==0);
        VERIFY(requirementRound(j,nullptr,&*left,j<8?j:1,0)==0);
        VERIFY(requirementRound(j,&*left,&*right,j<8?j:Word(39-j),0)==0);
        VERIFY(requirementRound(j,&*right,&*left,j<8?j:Word(39-j),0)==0);
        if (j<8) VERIFY(requirementRound(j,&*right,nullptr,j,0)==0);
    }
    VERIFY(requirementRound(8,&*left,&*appended,1,1)==0);
    {
        // Repeated anonymous rows must keep their own field and default.
        Requirement values[]{{8,0,2,3,0,17},{1,0,2,3,0,21},{31,0,2,3,0,29},{7,0,2,3,0,31}};
        auto expected=std::to_array(values);
        Requirements mixed{values,values+4,values+4};
        alignas(16) Byte db[0xd8]{};
        init(db);
        db[0x40]=0; db[0x42]=1; db[0x78]=1;
        routes=fixed;
        errors=visits=0;
        writeRequirements(db,nullptr,&mixed,0);
        routes=nullptr;
        VERIFY(!errors && visits==4 && read<uint32_t>(db,0x78)==1 &&
               !memcmp(values,expected.data(),sizeof values));
        finish(db);
        auto data=read<Byte**>(db,0x58);
        Buffer bytes(data[0],data[1]);
        dispose(db);
        std::memset(db,0,sizeof db);
        init(db);
        VERIFY(parse(db,bytes.data(),uint32_t(bytes.size())) && codec.open(db,"Requirements"));
        auto depth=read<uint32_t>(db,0x78);
        routes=fixed;
        errors=visits=0;
        for(const auto& row:expected) {
            Requirement dst{};
            requirement(db,nullptr,&dst);
            VERIFY(!errors && read<uint32_t>(db,0x78)==depth && !memcmp(&row,&dst,sizeof dst));
        }
        routes=nullptr;
        VERIFY(visits==4);
        codec.pop(db);
        dispose(db);
    }
    auto legacyRequirement=[&](Word ordinal,Word fallback) {
        alignas(16) Byte db[0xd8]{};
        init(db);
        db[0x40]=0; db[0x42]=1; db[0x78]=1;
        codec.begin(db,"Requirements");
        codec.begin(db,"");
        codec.begin(db,"Region");
        numeric(db,"value",&ordinal,fallback);
        codec.end(db);
        codec.end(db);
        codec.end(db);
        finish(db);
        auto data=read<Byte**>(db,0x58);
        Buffer bytes(data[0],data[1]);
        dispose(db);
        for (bool adapted:{false,true}) {
            std::memset(db,0,sizeof db);
            init(db);
            VERIFY(parse(db,bytes.data(),uint32_t(bytes.size())) && codec.open(db,"Requirements") && codec.open(db,""));
            Word result=0xbeef;
            if (adapted) {
                VERIFY(left->readRequirement(codec,integer,db,result)==(ordinal<8) && result==(ordinal<8?ordinal:1));
            } else {
                direct(db,"Region",&result,1);
                VERIFY(result==ordinal);
            }
            codec.pop(db);
            codec.pop(db);
            dispose(db);
        }
        return 0;
    };
    for (Word j=0;j<32;++j) VERIFY(legacyRequirement(j,1)==0);
    VERIFY(legacyRequirement(1,0)==0);
    using Named=void(*)(void*,void*,Word*,Word);
    auto named=reinterpret_cast<Named>(base+(isSteam?0xbddca0:0xbda300));
    enum class Form { Absent, Duplicate, Name, Nested, Unknown, NestedExtension, ForeignName };
    auto otherRequirement=[&](Form form,Word ordinal,Word expected,bool accepted) {
        alignas(16) Byte db[0xd8]{};
        init(db);
        db[0x40]=0; db[0x42]=1; db[0x78]=1;
        codec.begin(db,"Requirements");
        codec.begin(db,"");
        if (form!=Form::Absent) {
            codec.begin(db,"Region");
            if (form==Form::Name) named(nullptr,db,&ordinal,1);
            else if (form==Form::Nested) originalRow(db,&ordinal);
            else if (form==Form::NestedExtension) {
                codec.begin(db,"value");
                codec.field(db,"id",&ordinal,UINT16_MAX);
                codec.end(db);
            } else if (form==Form::ForeignName) {
                uint32_t text=0x74736554; // Test
                integer(db,"Region",&text,0);
            }
            else codec.field(db,"id",&ordinal,1);
            codec.end(db);
            if (form==Form::Duplicate) direct(db,"Region",&ordinal,1);
        }
        codec.end(db);
        codec.end(db);
        finish(db);
        auto data=read<Byte**>(db,0x58);
        Buffer bytes(data[0],data[1]);
        dispose(db);
        for (bool adapted:{false,true}) {
            std::memset(db,0,sizeof db);
            init(db);
            VERIFY(parse(db,bytes.data(),uint32_t(bytes.size())) && codec.open(db,"Requirements") && codec.open(db,""));
            Word result=0xbeef;
            if (adapted) {
                VERIFY(left->readRequirement(codec,integer,db,result)==accepted);
                VERIFY(result==(accepted?expected:1));
            } else {
                direct(db,"Region",&result,1);
                VERIFY(result==expected);
            }
            codec.pop(db);
            codec.pop(db);
            dispose(db);
        }
        return 0;
    };
    VERIFY(otherRequirement(Form::Absent,0,1,true)==0);
    VERIFY(otherRequirement(Form::Duplicate,2,2,false)==0);
    VERIFY(otherRequirement(Form::Unknown,8,1,false)==0);
    VERIFY(otherRequirement(Form::NestedExtension,12,1,false)==0);
    VERIFY(otherRequirement(Form::ForeignName,0,1,false)==0);
    for (Word j=0;j<8;++j) if (j!=1) {
        VERIFY(otherRequirement(Form::Name,j,j,true)==0);
        VERIFY(otherRequirement(Form::Nested,j,j,true)==0);
    }
    auto construction=reinterpret_cast<void(*)(void*,void*)>(base+(isSteam?0x148f470:0x148bab0));
    auto constructionRound=[&](Word ordinal,const List* writer,const List* reader,Word expected,unsigned rejected) {
        struct State {
            Byte pad[0xa0];
            Word role;
            Byte gap[0x1a];
            uint32_t guid;
            Word region;
        } src{},dst{};
        static_assert(offsetof(State,guid)==0xbc && offsetof(State,region)==0xc0);
        src.role=2;
        src.guid=180023;
        src.region=ordinal;
        alignas(16) Byte db[0xd8]{};
        init(db);
        db[0x40]=0; db[0x42]=1; db[0x78]=1;
        codec.begin(db,"ConstructionAI");
        routes=writer;
        errors=visits=0;
        construction(&src,db);
        routes=nullptr;
        VERIFY(!errors && visits==unsigned(writer!=nullptr) && src.region==ordinal && read<uint32_t>(db,0x78)==2);
        codec.end(db);
        finish(db);
        auto data=read<Byte**>(db,0x58);
        Buffer bytes(data[0],data[1]);
        dispose(db);
        std::memset(db,0,sizeof db);
        init(db);
        VERIFY(parse(db,bytes.data(),uint32_t(bytes.size())) && codec.open(db,"ConstructionAI"));
        auto frame=read<void*>(db,0x90);
        const auto depth=read<uint32_t>(db,0x78);
        routes=reader;
        errors=visits=0;
        construction(&dst,db);
        routes=nullptr;
        VERIFY(errors==rejected && visits==unsigned(reader!=nullptr) && dst.region==expected);
        VERIFY(frame==read<void*>(db,0x90) && depth==read<uint32_t>(db,0x78));
        VERIFY(dst.role==src.role && dst.guid==src.guid);
        codec.pop(db);
        dispose(db);
        return 0;
    };
    for (Word j=0;j<32;++j) {
        VERIFY(constructionRound(j,fixed,fixed,j,0)==0);
        VERIFY(constructionRound(j,nullptr,nullptr,j<8?j:UINT16_MAX,0)==0);
        VERIFY(constructionRound(j,nullptr,&*left,j<8?j:UINT16_MAX,0)==0);
        VERIFY(constructionRound(j,&*left,&*right,j<8?j:Word(39-j),0)==0);
        VERIFY(constructionRound(j,&*right,&*left,j<8?j:Word(39-j),0)==0);
    }
    VERIFY(constructionRound(UINT16_MAX,fixed,fixed,UINT16_MAX,0)==0);
    VERIFY(constructionRound(UINT16_MAX,&*left,&*right,UINT16_MAX,0)==0);
    VERIFY(constructionRound(8,&*left,&*appended,UINT16_MAX,1)==0);
    // The per-value hook cannot detect a missing or repeated outer
    // group. Verify the separate check at the owning serializer entry.
    for (unsigned groups:{0u,1u,2u}) {
        alignas(16) Byte db[0xd8]{};
        init(db);
        db[0x40]=0; db[0x42]=1; db[0x78]=1;
        codec.begin(db,"ConstructionAI");
        for (unsigned i=0;i<groups;++i) {
            codec.begin(db,"Region");
            Word value=Word(2+i);
            originalRow(db,&value);
            codec.end(db);
        }
        codec.end(db);
        finish(db);
        auto data=read<Byte**>(db,0x58);
        Buffer bytes(data[0],data[1]);
        dispose(db);
        std::memset(db,0,sizeof db);
        init(db);
        VERIFY(parse(db,bytes.data(),uint32_t(bytes.size())) && codec.open(db,"ConstructionAI"));
        using Status=nmb::save_data::FieldStatus;
        VERIFY(codec.singleGroup(db,"ConstructionAI","Region")==
            (groups==0?Status::Missing:groups==1?Status::Present:Status::Unreadable));
        alignas(16) Byte state[0xc8]{};
        state[0xc0]=6;
        visits=errors=0;
        routes=&*left;
        construction(state,db);
        routes=nullptr;
        VERIFY(!errors && visits==unsigned(groups!=0));
        VERIFY(read<Word>(state,0xc0)==(groups?2:6));
        codec.pop(db);
        dispose(db);
    }
    Word invalid[]{0,7,8,32};
    VERIFY(!left->writable(invalid));
    invalid[3]=UINT16_MAX;
    VERIFY(!left->writable(invalid));
    auto encode=[&](Row& row,const List* mapping,Buffer& bytes) {
        alignas(16) Byte db[0xd8]{};
        VERIFY(!mapping || mapping->writable({row.data,row.count}));
        init(db);
        db[0x40]=0; db[0x42]=1; db[0x78]=1;
        codec.begin(db,"PossibleThirdParties");
        routes=mapping;
        writes=errors=0;
        serialize(db,nullptr,&row);
        routes=nullptr;
        VERIFY(!errors && writes==(mapping?row.count:0) && read<uint32_t>(db,0x78)==2);
        codec.end(db);
        finish(db);
        auto data=read<Byte**>(db,0x58);
        bytes.assign(data[0],data[1]);
        dispose(db);
        return 0;
    };
    auto decode=[&](const Buffer& bytes,Row& row,const List* mapping,unsigned rejected) {
        alignas(16) Byte db[0xd8]{};
        init(db);
        VERIFY(parse(db,bytes.data(),uint32_t(bytes.size())) && codec.open(db,"PossibleThirdParties"));
        auto frame=read<void*>(db,0x90);
        const auto depth=read<uint32_t>(db,0x78);
        routes=mapping;
        reads=errors=0;
        serialize(db,nullptr,&row);
        routes=nullptr;
        VERIFY(errors==rejected && reads==(mapping?row.count:0) && depth==read<uint32_t>(db,0x78) &&
               frame==read<void*>(db,0x90));
        codec.pop(db);
        dispose(db);
        return 0;
    };
    Row growing{0,0,16,0,nullptr,{}};
    growing.data=growing.local;
    auto destroy=reinterpret_cast<void(*)(Row*,Row*)>(base+(isSteam?0x118f3d0:0x118ba30));
    for (unsigned n:{0u,1u,8u,9u,32u,7u,0u}) {
        Word values[32]{},restored[32]{};
        Row input{73,0,64,n,values,{}},output{0,0,64,0,restored,{}};
        for (unsigned j=0;j<n;++j) values[j]=Word(j);
        Buffer stock,encoded,again;
        VERIFY(encode(input,nullptr,stock)==0 && decode(stock,output,nullptr,0)==0);
        VERIFY(output.count==n && output.profile==73);
        for (unsigned j=0;j<n;++j) VERIFY(restored[j]==(j<8?j:65535u));
        VERIFY(decode(stock,output,&*right,n>8?n-8:0)==0);
        Buffer numbered,rewritten;
        VERIFY(encode(input,fixed,numbered)==0 && decode(numbered,output,fixed,0)==0);
        VERIFY(output.count==n && output.profile==73 && output.data==restored);
        for (unsigned j=0;j<n;++j) VERIFY(restored[j]==j);
        VERIFY(encode(output,fixed,rewritten)==0 && numbered==rewritten);
        VERIFY((stock==numbered)==(n<=8));
        VERIFY(encode(input,&*left,encoded)==0);
        VERIFY((stock==encoded)==(n<=8));
        VERIFY(decode(encoded,output,&*right,0)==0);
        VERIFY(output.count==n && output.data==restored && output.profile==73);
        for (unsigned j=0;j<n;++j) VERIFY(restored[j]==(j<8?j:39-j));
        VERIFY(encode(output,&*right,again)==0 && encoded==again);
        VERIFY(decode(again,output,&*left,0)==0);
        for (unsigned j=0;j<n;++j) VERIFY(values[j]==j && restored[j]==j);
        if (n>8) {
            // An ID assigned only during this load cannot claim old data.
            VERIFY(decode(encoded,output,&*appended,1)==0 && restored[8]==UINT16_MAX);
            VERIFY(!appended->writable({restored,n}));
        }
        VERIFY(decode(encoded,growing,&*left,0)==0 && growing.count==n && growing.profile==73);
        VERIFY((growing.data!=growing.local)==bool(growing.flags&1) && (growing.flags>>1)>=n);
        for (unsigned j=0;j<n;++j) VERIFY(growing.data[j]==j);
        VERIFY(pool_test::child_test::intact() && allocated==released);
    }
    // A missing list does not call the per-item codec at all. Exercise
    // a nonempty destination to distinguish it from an explicit empty one.
    {
        alignas(16) Byte db[0xd8]{};
        init(db);
        db[0x40]=0; db[0x42]=1; db[0x78]=1;
        codec.begin(db,"PossibleThirdParties");
        codec.begin(db,"");
        uint32_t guid=73;
        reinterpret_cast<void(*)(void*,const char*,uint32_t*,uint32_t)>(base+0x99720)(
            db,"ProfileGUID",&guid,0);
        codec.end(db);
        codec.end(db);
        finish(db);
        auto data=read<Byte**>(db,0x58);
        Buffer missingGroup(data[0],data[1]);
        dispose(db);
        growing.count=1;
        growing.data[0]=23;
        VERIFY(decode(missingGroup,growing,nullptr,0)==0 &&
            growing.count==1 && growing.data[0]==23);
    }
    VERIFY(growing.flags==65 && growing.data!=growing.local);
    destroy(&growing,&growing+1);
    VERIFY(pool_test::child_test::issued==pool_test::child_test::released &&
           pool_test::child_test::intact());
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    for(auto& spec:physical.hooks()) *spec.original=nullptr;
    adapter::write=nullptr;
    adapter::meta=nullptr;
    adapter::execute=nullptr;
    return 0;
}
}
