// The native second pass consumes a retained copy of the session buffer.
// Replace the manager, not the parser, dictionary or pair release.
namespace session_test {
namespace archive=nmb::enum_archive;
extern "C" void SessionCall(void*,void*);
extern "C" void SessionExit();
extern "C" Byte SessionLoad(void*,void*,void*,void*);
extern "C" void SessionLoadExit();
extern "C" Byte SessionLoadPath(void*,void*,void*);
extern "C" void SessionLoadPathExit();
extern "C" Byte SessionOuter(void*,void*,void*,void*);
extern "C" void SessionOuterExit();
extern "C" void SessionRegion(void*,void*,Word*);
extern "C" void SessionRegionExit();
void constructionAt(void* pc,void* db,Word& ordinal,uint32_t session=0) {
    struct Context { Byte prefix[0xbc]; uint32_t guid; Word value,guard; };
    static_assert(offsetof(Context,value)==0xc0);
    Context context{{},session,ordinal,0x7654};
    SessionRegion(static_cast<Byte*>(pc)-15,db,&context.value);
    if (context.guid!=session || context.guard!=0x7654) std::abort();
    ordinal=context.value;
}
thread_local std::function<void(void*,void*,void*)> managerBody;
thread_local std::function<Byte(void*,void*)> worldBody;
thread_local const char* writeLog{};
alignas(16) Byte setupManager[0x80]{};
using Frame=archive::SessionRead;
using pool_test::put;
struct OptionalRegion {
    Word value;
    Byte present;
    Byte padding{};
    uint32_t guard=0x12345678;
};
static_assert(offsetof(OptionalRegion,guard)==4);
using Transfer=void(*)(void*,void*,OptionalRegion*,void*);
struct Trial {
    Byte job[0x90]{},desc[0x48]{};
    archive::native::FileDbBuffer& data;
    void* node[3]{};
    void* slots[1]{node};
    archive::Pair pair{};
    archive::World world;
    Frame* frame{};
    Word expected{};
    bool refuse{};
    int outcome=-1;
    std::barrier<>* overlap{};
    Transfer transfer{};
    bool transferPresent{},revokeTransfer{};
    Trial(archive::Pair retained,const List& list,Word wanted,const RegionTable* fixedTable=nullptr):
        data(*static_cast<archive::native::FileDbBuffer*>(const_cast<void*>(retained.object))),
        pair(retained),expected(wanted) {
        node[1]=&data;
        node[2]=const_cast<void*>(pair.control);
        node[0]=desc;
        put(job,0x68,slots+0);
        put(job,0x70,uint64_t{1});
        put(job,0x80,uint64_t{1});
        put(desc,8,180023u);
        auto directory=std::make_shared<archive::Directory>();
        directory->generation=1ull+wanted;
        directory->receipt=17;
        directory->regions=std::make_shared<ArchiveProjection>(
            ArchiveProjection{fixedTable?*fixedTable:RegionTable{},list,fixedTable?fixedTable->count:0u,{}});
        world.key={directory->generation,job,desc,{job,pair.control}};
        world.directory=directory;
        world.job=job;
        world.queue.push_back(archive::node(job,0));
    }
    int inside(void* self,void* db,void* context) {
        auto key=world.key;
        auto get=[&](){return Frame::current(world,job,key,17,db);};
        VERIFY(!get());
        VERIFY(frame->enter(world,job,key,17,&pair,self,self,db,context));
        auto phase=std::exchange(overlap,nullptr);
        phase->arrive_and_wait();
        VERIFY(get() && !Frame::current(world,job,key,17,job));
        {
            Frame nested(world,job,node,&pair,key,18);
            VERIFY(!get() && !nested.enter(world,job,key,17,&pair,self,self,db,context));
        }
        if (transfer) {
            OptionalRegion field{0x7777,1};
            if(revokeTransfer) nmb::deliveryEnabled.store(false);
            transfer(db,nullptr,&field,nullptr);
            if(revokeTransfer) nmb::deliveryEnabled.store(true);
            VERIFY(field.present==Byte(transferPresent) && (!transferPresent || field.value==expected));
            VERIFY(field.guard==0x12345678);
            if (refuse) {
                VERIFY(!get() && !frame->leave(world,job,key,17,self,db));
                return 0;
            }
            VERIFY(get());
            VERIFY(frame->leave(world,job,key,17,self,db) && !get());
            return 0;
        }
        VERIFY(get() && codec.open(db,"Region"));
        Word ordinal=0;
        constructionAt(constructionRead,db,ordinal);
        if (refuse) {
            codec.pop(db);
            VERIFY(!get() && ordinal==UINT16_MAX && !frame->leave(world,job,key,17,self,db));
            return 0;
        }
        VERIFY(get() && ordinal==expected);
        codec.pop(db);
        VERIFY(frame->leave(world,job,key,17,self,db) && !get());
        for (unsigned k=0;k<14;++k) {
            Frame attempt(world,job,node,&pair,key,17);
            auto copy=pair;
            if (k==0) copy.control=job;
            if (k==1) copy.object=desc;
            if (k<3) {
                VERIFY(!attempt.enter(world,job,key,17,&copy,self,k==2?db:self,db,context));
                continue;
            }
            VERIFY(attempt.enter(world,job,key,17,&copy,self,self,db,context));
            auto savedDirectory=world.directory;
            if (k==3) ++key.generation;
            if (k==4) put(desc,8,180024u);
            if (k==5) world.directory=std::make_shared<archive::Directory>(*savedDirectory);
            if (k==6) world.reject();
            if (k==7) slots[0]=nullptr;
            if (k==8) VERIFY(!attempt.enter(world,job,key,17,&copy,self,self,db,context));
            const auto buffer=data;
            if (k==10) ++data.begin;
            if (k==11) --data.end;
            if (k==12) --data.capacity;
            if (k==13) put(static_cast<Byte*>(context),16,11u);
            VERIFY(!Frame::current(world,job,key,k==9?18:17,db));
            data=buffer;
            if (k==13) put(static_cast<Byte*>(context),16,7u);
            key=world.key;
            put(desc,8,180023u);
            world.directory=savedDirectory;
            world.state=archive::World::State::Reading;
            slots[0]=node;
            VERIFY(!get() && !attempt.leave(world,job,key,17,self,db));
        }
        return 0;
    }
};
thread_local Trial* trial{};
void* methods[34]{};
void** manager=methods;
void* pc{};
void* (*selectedManager)(){};
thread_local bool enumerating{};
void* currentManager() {
    if(enumerating) return selectedManager();
    return archive::SessionWrites::Producer::current()?selectedManager():&manager;
}
const char* name(void*) {return "GameSessionManager";}
void inspect(void* self,void* db,void* context) {
    if (self!=&manager || _ReturnAddress()!=pc || !trial || trial->outcome!=-1) std::abort();
    trial->outcome=trial->inside(self,db,context);
}
using Writes=archive::SessionWrites;
thread_local Writes::Ticket writing;
archive::WorldKey writeKey{};
void* writerPC{};
void* nestedMethods[22]{};
void** nestedManager=nestedMethods;
void* nestedPC{};
unsigned nestedCalls{};
void emitNested(void* self,void* db,void* context) {
    auto route=Writes::Frame::current(db,writeKey,17);
    Word value=31;
    if (self!=&nestedManager || _ReturnAddress()!=nestedPC || !route ||
        archive::read<uint32_t>(context,16)!=11 || ++nestedCalls!=1) std::abort();
    constructionAt(constructionWrite,db,value);
    if(value!=31 || Writes::Frame::current(db,writeKey,17)!=route) std::abort();
}
void exerciseChild(Writes::Frame& bound,void* db,void* context,Byte* base,bool steamProfile) {
    alignas(16) Byte child[0xd8]{},referenceDb[0xd8]{};
    auto init=reinterpret_cast<void*(*)(void*)>(base+0x982f0);
    auto finish=reinterpret_cast<void(*)(void*)>(base+0x993e0);
    auto dispose=reinterpret_cast<void(*)(void*)>(base+0x98580);
    for (auto out : {child,referenceDb}) {
        init(out);
        out[0x40]=0; out[0x42]=1; out[0x78]=1;
    }
    auto route=Writes::Frame::current(db,writeKey,17);
    codec.begin(referenceDb,"Region");
    Word ordinal=31;
    if (!route || !route->active.writeConstruction(codec,originalRow,referenceDb,&ordinal)) std::abort();
    codec.end(referenceDb);
    alignas(16) Byte callback[0xb8]{};
    auto table=base+(steamProfile?0x50e2e98:0x50df808);
    put(callback,0,table);
    std::memcpy(callback+8,"Region",7);
    put(callback,0x18,size_t{6});
    put(callback,0x20,size_t{15});
    put(callback,0x28,&nestedManager);
    put(callback,0x30,context);
    nestedMethods[21]=reinterpret_cast<void*>(&emitNested);
    nestedCalls=0;
    nestedPC=base+(steamProfile?0x91a4b7:0x916b67);
    Writes::Identity id{{callback,&nestedCalls},child,&nestedManager,context};
    auto request=bound.dispatch(db,id,writeKey,17);
    if (!request) std::abort();
    std::thread nested([&,token=std::move(request)]() mutable {
        if (Writes::Frame::current(db,writeKey,17)) std::abort();
        auto actual=id;
        actual.manager=archive::read<void*>(callback,0x28);
        actual.context=archive::read<void*>(callback,0x30);
        Writes::Frame scope(std::move(token),actual,writeKey,17);
        if (token || Writes::Frame::current(db,writeKey,17) ||
            Writes::Frame::current(child,writeKey,17)!=route) std::abort();
        auto run=archive::read<void(*)(void*,void*)>(table,8);
        run(callback,child);
        if (!scope.finish(writeKey,17) || scope.finish(writeKey,17)) std::abort();
    });
    nested.join();
    if (request || nestedCalls!=1 || Writes::Frame::current(db,writeKey,17)!=route) std::abort();
    finish(child);
    finish(referenceDb);
    auto a=archive::read<Byte**>(child,0x58);
    auto b=archive::read<Byte**>(referenceDb,0x58);
    if (a[0]==a[1] || Buffer(a[0],a[1])!=Buffer(b[0],b[1])) std::abort();
    dispose(child);
    dispose(referenceDb);
}
// The original 9D090 builds the descriptor. Only the scheduler is
// replaced. Keep the synthetic callback alive until the outer merge.
alignas(16) Byte controlBlock[16]{},callbackBody[0xb8]{};
Byte* nestedBase{};
bool nestedSteam{};
namespace worker_test {
struct Blocking {
    CRITICAL_SECTION mutex{};
    CONDITION_VARIABLE ready{};
    std::atomic<bool> entered{};
    Blocking() { InitializeCriticalSection(&mutex); InitializeConditionVariable(&ready); }
    ~Blocking() { DeleteCriticalSection(&mutex); }
};
thread_local Blocking* blocking{};
BOOL WINAPI sleepGroup(PCONDITION_VARIABLE cv,PCRITICAL_SECTION cs,DWORD timeout) {
    if(!blocking || cv!=&blocking->ready || cs!=&blocking->mutex || timeout!=INFINITE) std::abort();
    blocking->entered.store(true);
    blocking->entered.notify_one();
    return SleepConditionVariableCS(cv,cs,timeout);
}
}
thread_local Byte* submittingDb{};
alignas(16) Byte childGroup[0x20]{};
thread_local std::thread delayedChild;
void submitChild(Byte* nativeJob) {
    auto task=archive::read<Byte*>(nativeJob,0x50);
    auto job=archive::read<void*>(task,8);
    if (!submittingDb || task!=nativeJob+0x18 || archive::read<void*>(nativeJob,8)!=childGroup ||
        archive::read<unsigned>(childGroup,16)!=1 ||
        archive::read<uint32_t>(job,0)!=archive::read<uint32_t>(submittingDb,0x70))
        std::abort();
    auto identify=[](void* desc) {
        auto body=archive::read<void*>(desc,0x10);
        return Writes::Identity{{body,archive::read<void*>(desc,0x18)},archive::read<void*>(desc,8),
            archive::read<void*>(body,0x28),archive::read<void*>(body,0x30)};
    };
    auto id=identify(job);
    if (id.callback!=archive::Pair{callbackBody,controlBlock} || !id.db ||
        archive::read<uint32_t>(id.db,0x78) || archive::read<uint32_t>(id.db,0x70) ||
        archive::read<void*>(id.db,0x48)!=archive::read<void*>(submittingDb,0x48) ||
        archive::read<void*>(id.db,0x50)!=archive::read<void*>(submittingDb,0x50)) std::abort();
    auto table=archive::read<void*>(nativeJob,0);
    auto run=archive::read<void(*)(void*)>(table,16);
    if(reinterpret_cast<void*>(run)!=nestedBase+0xc8860) std::abort();
    auto barrier=worker_test::blocking;
    if (!barrier || delayedChild.joinable()) std::abort();
    delayedChild=std::thread([=] {
        // Start only once the parent has left its manager and is waiting
        // inside 722ED0 / 7261B0. The submission stack no longer exists.
        barrier->entered.wait(false);
        if (Writes::Frame::current(id.db,writeKey,17) || archive::read<void*>(job,0x20)!=nativeJob)
            std::abort();
        run(nativeJob);
        if (Writes::Frame::current(id.db,writeKey,17) || archive::read<unsigned>(childGroup,16) ||
            archive::read<void*>(id.db,0x48) || archive::read<void*>(id.db,0x50) ||
            !archive::read<uint32_t>(id.db,0x70) || archive::read<uint32_t>(id.db,0x78)) std::abort();
    });
}
void mergeChild(void* db,void* context) {
    put(callbackBody,0,nestedBase+(nestedSteam?0x50e2e98:0x50df808));
    std::memcpy(callbackBody+8,"Region",7);
    put(callbackBody,0x18,size_t{6});
    put(callbackBody,0x20,size_t{15});
    put(callbackBody,0x28,&nestedManager);
    put(callbackBody,0x30,context);
    put(controlBlock,8,1u);
    nestedCalls=0;
    archive::Pair payload{callbackBody,controlBlock},empty{};
    submittingDb=static_cast<Byte*>(db);
    // The test group stays alive through native job destruction.
    if (archive::read<void*>(db,0xa0)) std::abort();
    put(submittingDb,0xa0,+childGroup);
    using Dispatch=void(*)(void*,archive::Pair*,unsigned,archive::Pair*);
    reinterpret_cast<Dispatch>(nestedBase+0x9d090)(db,&payload,0,&empty);
    submittingDb=nullptr;
    if (nestedCalls || !delayedChild.joinable() || archive::read<uint32_t>(controlBlock,8)!=2) std::abort();
}
// Challenge descriptor lookup independently of the direct token tests.
int deferredCases(Writes& handoff,archive::Lease directory,void* owner,void* capture) {
    struct Data {
        Byte control[16]{},callback[0xb8]{},job[0x28]{},task[0x20]{},child[0xd8]{};
    } jobs[2];
    // Always use the same two addresses. The final clean pass must be
    // able to register and finish both jobs again after cancellation.
    for (unsigned variant=0;variant<23;++variant) {
        for(auto& row:jobs) row=Data{};
        auto parent=handoff.begin(owner,writeKey,directory,17);
        VERIFY(parent && handoff.schedule(parent,capture,owner,180023));
        Byte db[0xd8]{},context[0x30]{};
        put(context,16,11u);
        put(db,0x70,24u);
        using Pending=Writes::Deferred;
        {
            Writes::Frame scope(handoff.worker(capture,owner,180023),180023,&manager,&manager,db,context,writeKey,17);
            for (auto& row:jobs) {
                put(row.callback,0,nestedMethods+0);
                put(row.callback,0x28,&nestedManager);
                put(row.callback,0x30,context+0);
                put(row.job,0,24u);
                put(row.job,8,row.child+0);
                put(row.job,16,row.callback+0);
                put(row.job,24,row.control+0);
                put(row.task,8,row.job+0);
            }
            if (variant==1) put(jobs[0].job,0,25u);
            if (variant==2) put(jobs[0].callback,0,methods+0);
            bool registered=Pending::schedule(nestedMethods,db+(variant==3?0xb0:0xa0),jobs[0].job);
            VERIFY(registered==(variant==0 || variant>=4));
            if (registered && variant!=16)
                VERIFY(Pending::link(jobs[0].job,jobs[variant==18].task)==(variant!=18));
            if (variant==12) put(jobs[1].job,8,jobs[0].child+0);
            if (variant!=14) VERIFY(Pending::schedule(nestedMethods,db+0xa0,jobs[1].job)==(variant!=12));
            if (variant!=12 && variant!=14) VERIFY(Pending::link(jobs[1].job,jobs[1].task));
            if (variant==11) VERIFY(!Pending::schedule(nestedMethods,db+0xa0,jobs[1].job));
            VERIFY(scope.finish(writeKey,17));
        }
        if (variant==4) put(jobs[0].callback,0,methods+0);
        if (variant==5) put(jobs[0].job,8,jobs[1].child+0);
        if (variant==6) put(jobs[0].job,16,jobs[1].callback+0);
        if (variant==7) put(jobs[0].job,24,jobs[1].control+0);
        if (variant==8) put(jobs[0].callback,0x28,&manager);
        if (variant==9) put(jobs[0].callback,0x30,db+0);
        if (variant==10) put(jobs[0].task,8,db+0);
        if (variant==13) put(jobs[0].job,0,25u);
        if (variant==15) put(jobs[0].task,8,+jobs[1].job);
        if (variant==17) {
            Byte alias[32]{};
            put(alias,8,+jobs[0].job);
            auto denied=Pending::claim(alias);
            VERIFY(!denied.world().generation && !denied.receipt());
        }
        std::barrier both(2);
        if (variant>=19 && variant<=21) {
            // Cancellation must invalidate a borrowed child and remove
            // unclaimed routes before these same addresses can be reused.
            std::thread racing([&]{
                if (variant!=20) both.arrive_and_wait();
                auto frame=Pending::claim(jobs[0].task);
                if (variant!=21 && bool(frame.receipt())!=(variant==20)) std::abort();
                if (variant==20) both.arrive_and_wait();
                both.arrive_and_wait();
                if (frame.world().generation || frame.receipt() || frame.finish(writeKey,17)) std::abort();
            });
            if (variant!=19) both.arrive_and_wait();
            const auto closed=handoff.close(parent);
            if (variant==19) both.arrive_and_wait();
            both.arrive_and_wait();
            racing.join();
            VERIFY(!closed);
            auto stale=Pending::claim(jobs[1].task);
            VERIFY(!stale.receipt() && !stale.world().generation);
            continue;
        }
        if (variant==14) {
            std::atomic<unsigned> winners{};
            auto compete=[&] {
                both.arrive_and_wait();
                auto frame=Pending::claim(jobs[0].task);
                auto key=frame.world();
                auto receipt=frame.receipt();
                both.arrive_and_wait();
                bool won=Writes::Frame::current(jobs[0].child,writeKey,17)!=nullptr;
                if (won!=(key==writeKey && receipt==17) || frame.finish(key,receipt)!=won) std::abort();
                if (won) ++winners;
            };
            std::thread contender(compete);
            compete();
            contender.join();
            VERIFY(winners==1 && !handoff.close(parent));
            continue;
        }
        auto run=[&](unsigned i) {
            auto frame=Pending::claim(jobs[i].task);
            auto key=frame.world();
            auto receipt=frame.receipt();
            both.arrive_and_wait();
            const bool wanted=i ? variant!=12 : (!variant || variant==11 || variant==12 || variant==17 || variant==22);
            if (bool(Writes::Frame::current(jobs[i].child,writeKey,17))!=wanted ||
                Writes::Frame::current(jobs[1-i].child,writeKey,17) ||
                key!=(wanted?writeKey:archive::WorldKey{}) || receipt!=(wanted?17u:0u) ||
                frame.finish(key,receipt)!=wanted) std::abort();
        };
        std::thread other(run,1);
        run(0);
        other.join();
        VERIFY(handoff.close(parent)==(variant==0 || variant==22));
        auto stale=Pending::claim(jobs[0].task);
        VERIFY(!stale.world().generation && !stale.receipt() && !stale.finish(writeKey,17));
    }
    std::puts("Session jobs: 23 deferred cases with exact task and descriptor binding");
    return 0;
}
unsigned emitted{};
void emit(void* self,void* db,void* context) {
    if (self!=&manager || _ReturnAddress()!=writerPC || !writing || ++emitted!=1 ||
        archive::read<uint32_t>(context,16)!=11 || archive::read<Byte>(db,0x40)) std::abort();
    Writes::Frame bound(std::move(writing),180023,&manager,self,db,context,writeKey,17);
    auto active=[&]{return Writes::Frame::current(db,writeKey,17);};
    if (!active()) std::abort();
    {
        Writes::Frame nested({},180024,&manager,self,db,context,writeKey,17);
        if (active()) std::abort();
    }
    exerciseChild(bound,db,context,nestedBase,nestedSteam);
    mergeChild(db,context);
    if (!bound.finish(writeKey,17) || bound.finish(writeKey,17) || active()) std::abort();
}
using Reader=Byte(*)(void*,void*,uint32_t*);
int execute(Reader reader,Trial& t) {
    if (!t.world.enter(t.job,false)) { t.overlap->arrive_and_drop(); return __LINE__; }
    trial=&t;
    Frame readerScope(t.world,t.job,t.node,&t.pair,t.world.key,17);
    t.frame=&readerScope;
    uint32_t version=0;
    auto result=reader(nullptr,&t.pair,&version);
    if (t.overlap) t.overlap->arrive_and_drop();
    VERIFY(result==1);
    trial=nullptr;
    VERIFY(version==29 && archive::read<uint32_t>(t.pair.control,8)==1 && t.outcome==0 && readerScope.complete()!=t.refuse);
    return 0;
}
}

namespace session_test {
// Run the actual inline callable and TLS selector on a private thread. Only
// the session objects, the +A8 body and the pre-existing map entries are fake.
namespace worker_test {
using Producer=Writes::Producer;
thread_local archive::WorldKey expectedWorld{};
thread_local Byte* expectedManager{};
thread_local std::barrier<>* rendezvous{};
thread_local Word localOrdinal{};
thread_local unsigned visits{};
void serialize(void* self,void* db,void* context) {
    auto active=Producer::current();
    if(!active || self!=expectedManager || ++visits!=1) std::abort();
    const bool bound=expectedWorld.generation!=0;
    if(_ReturnAddress()!=writerPC || active->world()!=expectedWorld || active->receipt()!=(bound?17u:0u) ||
       archive::read<uint32_t>(context,16)!=11) std::abort();
    auto route=Writes::Frame::current(db,active->world(),active->receipt());
    Word value=localOrdinal;
    if(bool(route)!=bound) std::abort();
    // An unrelated invocation of the shared pre-save entry must pass
    // through without invalidating the in-progress manager.
    reinterpret_cast<void(*)(void*)>(nestedBase+(nestedSteam?0x892c20:0x88f2d0))(self);
    if(Writes::Frame::current(db,active->world(),active->receipt())!=route) std::abort();
    if(rendezvous) rendezvous->arrive_and_wait();
    codec.begin(db,"Region");
    constructionAt(constructionWrite,db,value,archive::read<uint32_t>(self,8));
    if(value!=localOrdinal || Writes::Frame::current(db,active->world(),active->receipt())!=route) std::abort();
    codec.end(db);
}
uint32_t guid(void* self,Byte flag) {
    if(flag!=1) std::abort();
    return archive::read<uint32_t>(self,8);
}
Byte restricted(void*) { return 0; }
alignas(16) Byte simulation[0x430]{};
struct Fixture {
    alignas(8) Byte sessions[2][0x210]{},managers[2][0x210]{};
    alignas(8) Byte indexes[2][0x18]{},nodes[2][0x28]{},head[0x28]{},sentinel[0x18]{};
    void* lookups[2]{indexes[0],indexes[1]};
    void* results[2]{nodes[0],nodes[1]};
    void* sessionTable[4]{nullptr,reinterpret_cast<void*>(guid),nullptr,reinterpret_cast<void*>(restricted)};
    void* managerTable[62]{};
    void setup(Byte* owner) {
        managerTable[61]=reinterpret_cast<void*>(+[](void* self){return archive::read<unsigned>(self,8);});
        managerTable[21]=reinterpret_cast<void*>(serialize);
        managerTable[33]=reinterpret_cast<void*>(name);
        put(simulation,0x3f8,+sentinel);
        put(simulation,0x408,+lookups);
        put(owner,0x10,+head);
        put(owner,0x20,+results);
        for(unsigned i=0;i<2;++i) {
            const auto slot=uint16_t(i?63:1);
            put(simulation,0x48+slot*8,+sessions[i]);
            put(indexes[i],8,i?+indexes[0]:+sentinel);
            put(indexes[i],16,180023u+i);
            put(indexes[i],20,slot);
            put(sessions[i],0,+sessionTable);
            put(sessions[i],8,180023u+i);
            put(sessions[i],0x18,+simulation);
            put(sessions[i],0x208,+managers[i]);
            put(managers[i],0,+managerTable);
            put(managers[i],8,180023u+i);
            put(nodes[i],8,i?+nodes[0]:+head);
            put(nodes[i],16,180023u+i);
        }
    }
    int execute(unsigned index,archive::WorldKey world,Byte* job,bool expectVisit,std::barrier<>* sync=nullptr) {
        const auto tls=*reinterpret_cast<uintptr_t*>(__readgsqword(0x58));
        const auto storageStart=reinterpret_cast<uintptr_t>(pool_test::storage);
        VERIFY(tls+0x1568>=storageStart && tls+0x1588<=storageStart+sizeof pool_test::storage);
        auto meta=reinterpret_cast<Byte*>(tls+0x1568);
        auto session=reinterpret_cast<Byte*>(tls+0x1580);
        VERIFY(!archive::read<void*>(meta,0) && !archive::read<void*>(session,0));
        // A non-null prior context catches a worker that clears instead of restoring.
        put(meta,0,+simulation);
        put(session,0,+sessions[1-index]);
        expectedWorld=world;
        expectedManager=managers[index];
        localOrdinal=index?8:31;
        rendezvous=sync;
        visits=0;
        auto callable=archive::read<void*>(job,0x50);
        auto table=archive::read<void*>(callable,0);
        archive::read<void(*)(void*)>(table,16)(callable);
        VERIFY(visits==unsigned(expectVisit) && !Producer::current());
        // Vanilla clears both slots if the previous session has state 7.
        if(archive::read<unsigned>(sessions[1-index],0x20)==7) {
            VERIFY(!archive::read<void*>(session,0) && !archive::read<void*>(meta,0));
        } else {
            VERIFY(archive::read<void*>(session,0)==sessions[1-index] && archive::read<void*>(meta,0)==simulation);
        }
        expectedWorld={};
        put(meta,0,uintptr_t{});
        put(session,0,uintptr_t{});
        return 0;
    }
};
// Replace only scheduler submission. Exercise completion both before
// list insertion and after the manager blocks on the job group.
alignas(16) Byte scheduler[0x1370]{};
struct Dispatch {
    Fixture* fixture;
    archive::WorldKey key;
    Byte* owner;
    Byte* image;
    Byte* pc;
    void** retained;
    bool delay{};
    unsigned count{};
};
thread_local Dispatch* dispatch{};
void enqueue(void* queue,unsigned lane,Byte* job,void* extra,Byte flag) {
    if(_ReturnAddress()==nestedBase+0xb3432 && queue==scheduler && lane==3 && !extra && !flag)
        return submitChild(job);
    auto state=dispatch;
    if(!state || _ReturnAddress()!=state->pc || queue!=scheduler || lane!=3 || extra || flag ||
       state->count>=2 || archive::read<void*>(job,0x20)!=state->owner ||
       archive::read<void*>(state->owner,0x68)!=state->retained+state->count ||
       state->retained[state->count] || archive::read<unsigned>(job,0x28)!=180023+state->count) std::abort();
    if(bool(archive::live::sessions::Submission::current())!=(state->key.generation!=0)) std::abort();
    if(state->delay && state->count==1) {
        ++state->count;
        return;
    }
    int status=-1;
    std::thread run([&]{
        if(archive::live::sessions::Submission::current()) std::abort();
        status=state->fixture->execute(state->count,state->key,job,true);
        reinterpret_cast<void(*)(void*)>(state->image+0xb3150)(archive::read<void*>(job,8));
    });
    run.join();
    if(status) std::abort();
    ++state->count;
}
}
thread_local std::function<void(void*)> executeBody;
thread_local std::function<Byte(void*,void*,void*)> restoreBody;
int loadCases(Byte* imageBase,bool steamProfile,Buffer& bytes,Buffer& other,const List& left,const List& right) {
    namespace adapter=archive::live;
    namespace hooks=adapter::sessions;
    namespace mode=archive::mode;
    auto first=imageBase+(steamProfile?0x7323ee:0x72eb2e);
    auto second=imageBase+(steamProfile?0x72e85e:0x72af9e);
    VERIFY(!std::memcmp(first,"\x4c\x8d\x45\xe8\x49\x8b\xcd",7));
    VERIFY(!std::memcmp(second,"\x4c\x8d\x85\x98\x02\0\0\x48\x8b\xd0",10));
    auto oldSites=std::exchange(mode::sites,steamProfile?mode::Steam:mode::Ubisoft);
    auto oldImage=std::exchange(mode::image,imageBase);
    auto oldDelivery=nmb::deliveryEnabled.exchange(true);
    auto oldEnabled=archive::src::enabled.exchange(true);
    auto oldLog=std::exchange(archive::src::logLine,+[](const char* line){writeLog=line;});
    const std::string sourceOwner="session-load-test";
    auto oldOwner=std::exchange(adapter::owner,&sourceOwner);
    auto oldReceipt=archive::src::pass.receipt.exchange(17u);
    auto oldCandidate=std::move(adapter::candidate);
    auto oldEpoch=mode::selected;
    auto oldExecute=std::exchange(adapter::execute,+[](void* job){executeBody(job);});
    auto oldRestore=std::exchange(hooks::restore,+[](void* job,void* entry,void* pair){return restoreBody(job,entry,pair);});
    auto oldPath=std::exchange(hooks::restorePath,hooks::restore);
    auto oldManager=std::exchange(hooks::deserialize,+[](void* self,void* data,void* ctx){managerBody(self,data,ctx);});
    const auto tls=*reinterpret_cast<uintptr_t*>(__readgsqword(0x58));
    const auto low=reinterpret_cast<uintptr_t>(pool_test::storage);
    VERIFY(tls+0x1568>=low && tls+0x1588<=low+sizeof pool_test::storage);
    auto slot=reinterpret_cast<Byte*>(tls+0x1580);
    VERIFY(!archive::read<void*>(slot,0));
    auto sessionTable=imageBase+(steamProfile?0x5074278:0x5070c00);
    VERIFY(archive::read<void*>(sessionTable,8)==imageBase+(steamProfile?0x2a8210:0x2a4f20));
    VERIFY(archive::read<void*>(sessionTable,0x18)==imageBase+(steamProfile?0x2a8450:0x2a5160));
    VERIFY(!archive::read<void*>(imageBase,steamProfile?0x62bc230:0x62b6f50));
    for(unsigned k=0;k<28;++k) {
        const bool real=k>=19;
        const bool path=k==20 || k==22 || k==23 || k==25;
        if(k==19) {
            VERIFY(MH_DisableHook(imageBase+(steamProfile?0x7323fa:0x72eb3a))==MH_OK);
            adapter::execute=oldExecute;
        }
        auto& payload=k==2 || k==22?other:bytes;
        archive::native::FileDbBuffer body{payload.data(),payload.data()+payload.size(),payload.data()+payload.size()};
        uint32_t refs[]{0,0,2,1},foreign[]{0,0,2,1};
        Trial t({&body,refs},k==1?right:left,k==1?8:31);
        worker_test::Fixture fixture;
        Byte scratch[0x80]{},loader[0x140]{};
        fixture.setup(scratch);
        void* slots[]{nullptr,t.node};
        if(k==12) {
            put(t.job,0x68,slots+0);
            put(t.job,0x70,uint64_t{2});
            put(t.job,0x78,uint64_t{1});
            t.world.queue.insert(t.world.queue.begin(),archive::Node{});
            t.world.index=1;
        }
        for(auto& session:fixture.sessions) put(session,0,sessionTable);
        put(t.desc,0,+fixture.sessions[0]);
        put(t.desc,0x40,uint16_t{1});
        if(real) {
            put(fixture.sessions[0],0x20,3u);
            put(t.job,0x48,Byte{1});
            if(path || k==21) {
                std::memcpy(t.desc+0x10,k==21?L"x.a7t":L"x.a7m",12);
                put(t.desc,0x20,uint64_t{5});
                put(t.desc,0x28,uint64_t{7});
            }
        } else {
            put(fixture.sessions[0],0x20,2u);
            put(fixture.sessions[0],0x28,+t.job);
        }
        auto self=fixture.managers[k==11];
        put(self,0,imageBase+(steamProfile?(k==1?0x50ecba8:0x50eb2f0):(k==1?0x50e9518:0x50e7c60)));
        put(self,8,"GameSessionManager");
        if(!real) put(slot,0,+fixture.sessions[k==11]);
        put(worker_test::simulation,0x2d0,+t.job);
        if(k==13) put(fixture.sessions[0],8,180024u);
        put(worker_test::simulation,0,imageBase+(steamProfile?0x50bcf80:0x50b98f0));
        put(loader,0x110,loader+1);
        put(loader,0x118,loader+2);
        mode::selected={t.world.key.generation,mode::observe(true),mode::Path::Saved};
        t.world.key=adapter::identify(loader);
        VERIFY(t.world.key.manager==worker_test::simulation);
        adapter::candidate=std::make_shared<archive::World>(t.world);
        archive::src::pass.receipt=17;
        unsigned visitsToManager{};
        bool mapped{};
        uint32_t version{};
        bool nested{};
        managerBody=[&](void* managerSelf,void* db,void* ctx) {
            if(nested) {
                if(Frame::construction(db) || !adapter::ReadVisit::top ||
                   adapter::ReadVisit::top->phase!=adapter::ReadVisit::Phase::Idle) std::abort();
                return;
            }
            if(k==18) {
                nested=true;
                hooks::Deserialize(managerSelf,db,ctx);
                nested=false;
            }
            if(managerSelf!=self || ++visitsToManager!=1 || archive::read<unsigned>(ctx,16)!=7) std::abort();
            mapped=Frame::construction(db)!=nullptr;
            if(mapped) {
                if(!codec.open(db,"Region")) std::abort();
                Word value{};
                constructionAt(constructionRead,db,value);
                if(value!=t.expected) std::abort();
                codec.pop(db);
            }
            if(k==14) put(slot,0,+fixture.sessions[1]);
            if(k==15) ++mode::selected.id;
            if(k==16) put(worker_test::simulation,0x2d0,+scratch);
            if(k==6) ++archive::src::pass.receipt;
            if(k==7) put(t.desc,8,180024u);
        };
        restoreBody=[&](void* job,void* entry,void* retained)->Byte {
            if(job!=t.job || (!real && retained!=&t.pair) ||
               entry!=(path?static_cast<void*>(t.desc+0x10):k==3?static_cast<void*>(scratch):t.node)) std::abort();
            if(real) {
                if(archive::native::RequestPair(retained)!=t.pair || refs[2]!=3 ||
                   archive::read<void*>(slot,0)!=fixture.sessions[0]) std::abort();
                ++refs[2]; // Restore retains its own copy for the second reader.
                if(k==27) {
                    put(fixture.sessions[0],0x20,7u);
                    auto lookup=reinterpret_cast<void*(*)(void*,uint32_t)>(
                        imageBase+(steamProfile?0x366b40:0x363850));
                    if(lookup(worker_test::simulation,180023u)) std::abort();
                }
                if(k==26) put(fixture.sessions[0],0x20,3u);
                if(k==24) put(fixture.sessions[0],0x28,+scratch);
                if(k==25) put(t.desc,0,+fixture.sessions[1]);
            }
            if(k==8) return 1;
            auto copy=t.pair;
            if(k==4) copy.control=foreign;
            auto clone=body;
            if(k==17) copy.object=&clone;
            auto ok=path && k!=23 ? SessionLoadPath(imageBase+(steamProfile?0x72da1b:0x72a15b),&copy,&version)
                               : SessionLoad(second,&copy,&version,nullptr);
            if(real) {
                if(k>=26) put(fixture.sessions[0],0x20,2u);
                if(k==24) put(fixture.sessions[0],0x28,+t.job);
                if(k==25) put(t.desc,0,+fixture.sessions[0]);
                if(refs[2]!=3) std::abort();
                --refs[2]; // Release the separate incoming Execute copy.
            }
            return k==9?Byte{}:ok;
        };
        executeBody=[&](void* job) {
            if(job!=t.job) std::abort();
            if(k!=10) {
                auto pair=t.pair;
                if(k==5) t.pair.control=foreign;
                auto ok=SessionLoad(first,k==3?+scratch:reinterpret_cast<Byte*>(t.node),&t.pair,job);
                if(ok!=Byte(k!=9)) std::abort();
                t.pair=pair;
            }
            // Even a positive simulated outer result must not publish
            // a missing or failed restored branch.
            put(t.job,0x48,Byte{1});
            put(t.job,0x4c,5u);
            SetLastError(771);
        };
        enumerating=true;
        writeLog=nullptr;
        reinterpret_cast<void(*)(void*)>(imageBase+(steamProfile?0x731c40:0x72e380))(t.job);
        VERIFY((real || GetLastError()==771) && !adapter::ReadVisit::top);
        if(real) VERIFY(!archive::read<void*>(slot,0) && !archive::read<void*>(fixture.sessions[0],0x28) &&
                        archive::read<unsigned>(fixture.sessions[0],0x20)==3 && refs[2]==2);
        enumerating=false;
        put(slot,0,uintptr_t{});
        VERIFY(visitsToManager==unsigned(k!=2 && k!=8 && k!=10 && k!=22));
        const bool accepted=k<2 || k==12 || (k>=18 && k<=21);
        VERIFY(mapped==(accepted || k==6 || k==7 || k==9 || (k>=14 && k<=16)));
        VERIFY(adapter::candidate->state==(accepted?archive::World::State::Parsed:archive::World::State::Failed));
        VERIFY(bool(writeLog)==!accepted);
        if(k!=8 && k!=10) VERIFY(version==29 && (k==4 || k==5?foreign:refs)[2]==(real?2u:1u));
        adapter::candidate.reset();
    }
    put(worker_test::simulation,0x2d0,uintptr_t{});
    executeBody={}; restoreBody={}; managerBody={};
    adapter::execute=oldExecute;
    hooks::restore=oldRestore;
    hooks::restorePath=oldPath;
    hooks::deserialize=oldManager;
    adapter::candidate=oldCandidate;
    mode::selected=oldEpoch;
    mode::sites=oldSites;
    mode::image=oldImage;
    adapter::owner=oldOwner;
    archive::src::logLine=oldLog;
    archive::src::pass.receipt=oldReceipt;
    archive::src::enabled=oldEnabled;
    nmb::deliveryEnabled=oldDelivery;
    std::puts("Session load: queue, restored branch, second parse and manager, 28 cases");
    return 0;
}
int producerCases(Byte* jobImage,bool steamImage,const archive::Lease& directory,archive::WorldKey key) {
    using Producer=Writes::Producer;
    const auto selectPC=jobImage+(steamImage?0x727b4c:0x72486c);
    const auto createPC=jobImage+(steamImage?0x727b5d:0x72487d);
    const auto serializePC=jobImage+(steamImage?0x739c54:0x736394);
    const auto receipt=directory->receipt;
    Byte db[0xd8]{},context[0x30]{},owner[8]{},capture[16]{};
    auto runOwner=owner+1;
    Writes batch;
    for(unsigned variant=0;variant<=17;++variant) {
        auto parent=batch.begin(owner,key,directory,receipt);
        VERIFY(parent && batch.schedule(parent,capture,owner,180023));
        auto exercise=[&]()->int {
            Producer scope(batch.worker(capture,owner,180023),jobImage,steamImage);
            VERIFY(Producer::current()==&scope);
            if(variant==1) { VERIFY(!scope.select(selectPC+1,runOwner)); return 0; }
            if(variant==2) { VERIFY(!scope.select(selectPC,nullptr)); return 0; }
            VERIFY(scope.select(selectPC,runOwner));
            archive::Pair output{};
            if(variant==3) output.control=owner;
            if(variant==4) output.object=db;
            if(variant>=3 && variant<=5) {
                VERIFY(!scope.start(createPC+(variant==5),&output));
                return 0;
            }
            VERIFY(scope.start(createPC,&output));
            put(context,0x10,variant==8?7u:11u);
            auto bound=scope.bind(serializePC+(variant==6),variant==7?owner:runOwner,db,context);
            if(variant>=6 && variant<=8) {
                VERIFY(!Writes::Frame::current(db,key,receipt) && !scope.complete(bound));
                return 0;
            }
            VERIFY(Writes::Frame::current(db,key,receipt));
            if(variant==9) {
                VERIFY(bound.finish(key,receipt) && !scope.complete(bound));
                return 0;
            }
            if(variant==10) {
                {
                    Producer nested({},jobImage,steamImage);
                    VERIFY(!Writes::Frame::current(db,key,receipt) && !scope.complete(bound));
                }
                VERIFY(Producer::current()==&scope && Writes::Frame::current(db,key,receipt));
                return 0;
            }
            VERIFY(scope.complete(bound) && !Writes::Frame::current(db,key,receipt));
            output={variant==11?db+1:db,variant==12?nullptr:owner};
            auto other=output;
            if(variant==13) return 0;
            if(variant==14) { VERIFY(!batch.close(parent)); return 0; }
            const auto ok=scope.finish(createPC+(variant==15),variant==16?&other:&output,variant!=17);
            VERIFY(ok==(variant==0));
            return 0;
        };
        VERIFY(!exercise() && !Producer::current());
        VERIFY(batch.close(parent)==(variant==0));
    }
    return 0;
}
// The outer write uses the real manager call window. On input supply the
// manager scope around the same FileDB records, without a world bootstrap.
int metaFields(Byte* base,bool steamImage,void* db,const archive::Lease& directory,Buffer* bytes,
               bool invalidWrite=false,bool withdrawn=false,bool validOnly=false) {
    namespace live=archive::live;
    auto settings=reinterpret_cast<void(*)(Settings*,void*)>(base+(steamImage?0x118a890:0x1186ef0));
    auto requirement=reinterpret_cast<void(*)(void*,void*,Requirement*)>(base+(steamImage?0x190cb40:0x1909180));
    if (!bytes) {
        Word values[]{1,7,8,31};
        Row row{73,0,8,4,values,{}};
        Settings object{0,2,3,31,8,5,8,9,10,3,0,1234,17,0,&row,&row+1,&row+1,2,1,{}};
        VERIFY(live::sessions::metaRegions(db,false)==(withdrawn?nullptr:&directory->regions->active));
        {
            live::Scope nested;
            VERIFY(!live::sessions::metaRegions(db,false));
        }
        codec.begin(db,"MapGeneratorSettings");
        settings(&object,db);
        codec.end(db);
        codec.begin(db,"Requirements");
        const Word ordinal=invalidWrite?32:8;
        Requirement source{ordinal,0,2,3,0,17};
        requirement(db,nullptr,&source);
        codec.end(db);
        VERIFY(live::Scope::top->invalidRegion==invalidWrite && source.region==ordinal && values[2]==8 && values[3]==31);
        if (validOnly) return 0;
        // Deliberately malformed second input, isolated from the good row.
        codec.begin(db,"InvalidRequirements");
        codec.begin(db,"");
        codec.begin(db,"Region");
        Word outside=36;
        codec.field(db,"id",&outside,1);
        codec.end(db);
        codec.end(db);
        codec.end(db);
        return 0;
    }
    alignas(16) Byte input[0xd8]{};
    reinterpret_cast<void*(*)(void*)>(base+0x982f0)(input);
    auto parse=reinterpret_cast<bool(*)(void*,const void*,uint32_t)>(base+0x99120);
    VERIFY(parse(input,bytes->data(),uint32_t(bytes->size())) && codec.open(input,"MetaGameManager"));
    live::Loading load;
    load.path=archive::mode::Path::Saved;
    load.seen=true;
    load.world.key.generation=directory->generation;
    load.world.directory=directory;
    live::Scope parent;
    parent.loading=&load;
    live::Scope frame;
    frame.db=input;
    frame.directory=directory.get();
    VERIFY(!live::sessions::metaRegions(db,true) && !live::sessions::metaRegions(input,false));
    load.world.key.generation++;
    VERIFY(!live::sessions::metaRegions(input,true));
    load.world.key.generation--;
    // A pinned writer does not extend an expired reader's authority.
    if (!withdrawn && validOnly) {
        ++archive::src::pass.receipt;
        VERIFY(!live::sessions::metaRegions(input,true));
        --archive::src::pass.receipt;
    }
    // With delivery disabled, read through the stock codecs alone.
    VERIFY(live::sessions::metaRegions(input,true)==(withdrawn?nullptr:&directory->regions->active));
    Word values[4]{};
    Row row{0,0,8,4,values,{}};
    Settings result{};
    result.begin=&row;
    result.end=result.capacity=&row+1;
    VERIFY(codec.open(input,"MapGeneratorSettings"));
    settings(&result,input);
    codec.pop(input);
    VERIFY(!load.invalid && result.region==31 && row.profile==73 && row.count==4 &&
           values[0]==1 && values[1]==7 && values[2]==(withdrawn?UINT16_MAX:8) &&
           values[3]==(withdrawn?UINT16_MAX:31));
    VERIFY(codec.open(input,"Requirements"));
    Requirement dest{};
    requirement(input,nullptr,&dest);
    codec.pop(input);
    VERIFY(!load.invalid && dest.region==(withdrawn?1:8) && dest.type==2 && dest.level==3 && dest.amount==17);
    if (!validOnly) {
        VERIFY(codec.open(input,"InvalidRequirements"));
        requirement(input,nullptr,&dest);
        codec.pop(input);
        VERIFY(load.invalid && dest.region==1 && !live::sessions::metaRegions(input,true));
    }
    codec.pop(input);
    reinterpret_cast<void(*)(void*)>(base+0x98580)(input);
    return 0;
}
// Use the original job constructor, counter and completed wait. The test
// supplies the owner, nonblocking group storage and submission order.
int jobCases(Byte* jobImage,bool steamImage,const archive::Lease& directory,const Buffer& expectedBytes,const Buffer& otherBytes,const Buffer& fixedLast) {
    namespace io=archive::native;
    namespace store=nmb::save_data;
    alignas(16) Byte loader[0x140]{},request[0x88]{},db[0xd8]{},context[0x30]{};
    reinterpret_cast<void*(*)(void*)>(jobImage+0x982f0)(db);
    db[0x40]=0;
    db[0x42]=db[0x78]=1;
    codec.begin(db,io::ManagerName);
    void* pair[]{request,request+1};
    put(loader,0x110,loader+1);
    put(loader,0x118,loader+2);
    put(request,0x78,+db);
    put(request,0x80,db+1);
    put(context,0x10,11u);
    archive::WorldKey key{directory->generation,loader,worker_test::simulation,io::Selected(loader)};
    VERIFY(!producerCases(jobImage,steamImage,directory,key));
    auto snap=std::make_shared<store::Snapshot>();
    snap->generation=key.generation;
    snap->id=1;
    snap->field=store::FieldStatus::Present;
    VERIFY(store::Encode({},snap->bytes));
    io::Writer output(key,pair,io::RequestPair(pair),snap);
    VERIFY(output.enter(key,pair,db,context));
    VERIFY(!output.emittedFor(key,pair,db,context,snap));
    VERIFY(output.writeBeforeChildren(key,pair,db,context,codec.lookup,reinterpret_cast<io::BlobWriter>(jobImage+0xb1840)));
    VERIFY(!output.emittedFor(key,pair,db,context,std::make_shared<store::Snapshot>(*snap)));
    const auto start=jobImage+(steamImage?0x363232:0x35ff42);
    const auto submit=jobImage+(steamImage?0x73f808:0x73bf48);
    const auto joined=jobImage+(steamImage?0x363e45:0x360b55);
    auto construct=reinterpret_cast<Byte*(*)(void*,void*,void*)>(jobImage+0xc8720);
    // Two live producers share a key and GUID. They must be identified by
    // the actual capture, and a rejected alias cannot remove the first route.
    alignas(16) Byte copies[2][0x58]{};
    for(unsigned round=0;round<5;++round) {
        alignas(16) Byte owners[2][0x80]{},groups[2][0x30]{},scratch[0x40]{};
        std::memset(copies,0,sizeof copies);
        std::optional<archive::SessionJobs> firstBatch(std::in_place,jobImage,steamImage);
        auto& a=*firstBatch;
        archive::SessionJobs b(jobImage,steamImage);
        for(unsigned i=0;i<2;++i) {
            auto owner=owners[i];
            auto& target=i?b:a;
            auto alternate=std::make_shared<archive::Directory>(*directory);
            alternate->receipt=51+i;
            put(groups[i],8,1u);
            put(owner,0x48,groups[i]+16);
            put(owner,0x50,+groups[i]);
            VERIFY(target.begin(start,owner,key,alternate,alternate->receipt,output,pair,db,context,snap));
            archive::SessionJobs alias(jobImage,steamImage);
            VERIFY(alias.begin(start,owner,key,alternate,alternate->receipt,output,pair,db,context,snap));
            put(scratch,0,jobImage+(steamImage?0x50c4e18:0x50c1788));
            put(scratch,8,owner);
            put(scratch,16,180023u);
            put(scratch,0x38,+scratch);
            VERIFY(construct(copies[i],owner+0x48,scratch)==copies[i]);
            VERIFY(target.submit(submit,copies[i],owner+0x48));
            VERIFY(!alias.submit(submit,copies[i],owner+0x48) && !alias.enter(copies[i]+0x20));
            auto wrong=archive::SessionJobs::producer(scratch+8);
            VERIFY(!wrong.receipt() && !wrong.world().generation);
        }
        VERIFY(!a.enter(copies[1]+0x20) && !b.enter(copies[0]+0x20));
        if(round>=2) {
            // Unpublish before, during or after the claim. Job storage
            // stays live until the thread has returned in all three cases.
            std::barrier race(2);
            uint64_t before{},after{};
            std::thread racing([&]{
                if(round!=2) race.arrive_and_wait();
                auto token=archive::SessionJobs::producer(copies[0]+0x20);
                before=token.receipt();
                if(round==2) race.arrive_and_wait();
                race.arrive_and_wait();
                after=token.receipt();
            });
            if(round==4) firstBatch.reset();
            race.arrive_and_wait();
            if(round!=4) firstBatch.reset();
            race.arrive_and_wait();
            racing.join();
            VERIFY(!after && (round==2?before==51:round==4?!before:(!before || before==51)));
            auto retired=archive::SessionJobs::producer(copies[0]+0x20);
            VERIFY(!retired.receipt());
            auto survivor=archive::SessionJobs::producer(copies[1]+0x20);
            VERIFY(survivor.receipt()==52);
        } else if(round) {
            auto firstJob=archive::SessionJobs::producer(copies[1]+0x20);
            VERIFY(firstJob.receipt()==52 && firstJob.world()==key);
            {
                auto secondJob=archive::SessionJobs::producer(copies[0]+0x20);
                VERIFY(secondJob.receipt()==51 && secondJob.world()==key && !firstJob.receipt());
            }
            VERIFY(firstJob.receipt()==52);
            auto duplicate=archive::SessionJobs::producer(copies[1]+0x20);
            VERIFY(!duplicate.receipt());
        }
        // No join on this deliberate cancellation. The next iteration must
        // be able to reuse the same storage even with unclaimed tickets.
    }
    auto fixedDir=std::make_shared<archive::Directory>();
    fixedDir->generation=key.generation;
    fixedDir->receipt=directory->receipt;
    nmb::region::RegionTable fixedNames;
    VERIFY(nmb::region::RegionTable::makeFixed(jobImage,steamImage,fixedNames));
    auto fixed=nmb::region::ActiveRegions::makeFixed(jobImage,steamImage,&fixedNames);
    VERIFY(fixed);
    fixedDir->regions=std::make_shared<nmb::region::ArchiveProjection>(
        nmb::region::ArchiveProjection{fixedNames,*fixed,fixedNames.count,{180024u}});
    auto trialCatalog=archive::src::Catalog::makeFixed(jobImage,steamImage,NMB_SOURCE_SOCKETS_TREES_ITEMS);
    VERIFY(trialCatalog && trialCatalog->trees);
    trialCatalog->regions=fixedNames;
    auto missing=archive::live::freezeWorld(*fixedDir);
    VERIFY(missing && missing->field==store::FieldStatus::Missing && missing->bytes.empty());
    io::Writer strict(key,pair,io::RequestPair(pair),missing);
    VERIFY(!strict.enter(key,pair,db,context));
    for(unsigned invalidSnapshot=0;invalidSnapshot<4;++invalidSnapshot) {
        auto wrong=std::make_shared<store::Snapshot>(*missing);
        if (!invalidSnapshot) wrong->field=store::FieldStatus::Unreadable;
        if (invalidSnapshot==1) wrong->bytes.push_back(1);
        if (invalidSnapshot==2) wrong->field=store::FieldStatus::Present;
        if (invalidSnapshot==3) wrong->budget_rejected=true;
        io::Writer rejected(key,pair,io::RequestPair(pair),wrong,io::Writer::Policy::AllowMissing);
        VERIFY(!rejected.enter(key,pair,db,context));
    }
    io::Writer occupied(key,pair,io::RequestPair(pair),missing,io::Writer::Policy::AllowMissing);
    VERIFY(occupied.enter(key,pair,db,context) &&
           !occupied.writeBeforeChildren(key,pair,db,context,codec.lookup,nullptr));
    // An unbound worker uses the stock writer. Construct the expected
    // empty value group independently, without either Region helper.
    alignas(16) Byte emptyDb[0xd8]{};
    reinterpret_cast<void*(*)(void*)>(jobImage+0x982f0)(emptyDb);
    emptyDb[0x40]=0; emptyDb[0x42]=emptyDb[0x78]=1;
    uint32_t version=29;
    integer(emptyDb,"SessionFileVersion",&version,0);
    codec.begin(emptyDb,"GameSessionManager");
    codec.begin(emptyDb,"Region");
    codec.begin(emptyDb,"value");
    codec.end(emptyDb);
    codec.end(emptyDb);
    codec.end(emptyDb);
    reinterpret_cast<void(*)(void*)>(jobImage+0x993e0)(emptyDb);
    auto emptyData=archive::read<Byte**>(emptyDb,0x58);
    const Buffer noId(emptyData[0],emptyData[1]);
    reinterpret_cast<void(*)(void*)>(jobImage+0x98580)(emptyDb);
    VERIFY(noId!=expectedBytes && noId!=fixedLast);
    Buffer goodMeta;
    for(bool numbered:{false,true}) for(unsigned path=0;path<(numbered?10u:4u);++path) {
        // 6 before the fields, 7 before the manager, 8 before the writer.
        const bool withdrawn=path>=5 && path<=8;
        const bool missingLink=path==9;
        if (missingLink) {
            auto other=std::make_shared<nmb::region::ArchiveProjection>(*fixedDir->regions);
            other->mod4Sessions={180024u+65536u}; // same low WORD, different Session
            fixedDir->regions=std::move(other);
        }
        const bool disabled=path==5;
        const bool validOnly=path==1 || withdrawn;
        const archive::Lease currentDir=numbered?fixedDir:directory;
        const auto currentSnapshot=numbered?missing:snap;
        namespace hooks=archive::live::sessions;
        alignas(16) Byte owner[0x80]{},control[0x30]{};
        auto group=control+16;
        put(control,8,1u);
        put(owner,0x48,group);
        put(owner,0x50,+control);
        void* retained[2]{};
        put(owner,0x60,+retained);
        put(owner,0x68,+retained);
        put(owner,0x70,retained+2);
        owner[0x78]=1;
        worker_test::Fixture fixture;
        fixture.setup(owner);
        namespace adapter=archive::live;
        using Phase=adapter::Scope::Phase;
        auto previousImage=std::exchange(adapter::image,jobImage);
        auto previousSteam=std::exchange(adapter::steam,steamImage);
        auto previousReceipt=archive::src::pass.receipt.exchange(directory->receipt);
        auto previousWorld=std::exchange(adapter::active,std::make_shared<archive::World>());
        adapter::active->key=key;
        adapter::active->directory=currentDir;
        adapter::active->state=archive::World::State::Ready;
        adapter::active->frozen=currentSnapshot;
        namespace mode=archive::mode;
        auto oldSites=std::exchange(mode::sites,steamImage?mode::Steam:mode::Ubisoft);
        auto oldImage=std::exchange(mode::image,jobImage);
        auto oldDelivery=nmb::deliveryEnabled.exchange(true);
        auto oldEnabled=archive::src::enabled.exchange(true);
        auto oldLog=std::exchange(archive::src::logLine,+[](const char* line){writeLog=line;});
        const std::string sourceOwner="session-test";
        auto oldOwner=std::exchange(adapter::owner,numbered?nullptr:&sourceOwner);
        auto oldCatalog=archive::src::catalog.load();
        if (numbered) archive::src::catalog.store(trialCatalog);
        VERIFY(adapter::enabled());
        auto oldCodec=std::exchange(adapter::codec,codec);
        put(setupManager,0x48,key.generation);
        put(setupManager,0x70,key.generation);
        auto oldEpoch=std::exchange(mode::selected,mode::Epoch{key.generation,mode::observe(true),mode::Path::Saved});
        alignas(16) Byte outerDb[0xd8]{};
        reinterpret_cast<void*(*)(void*)>(jobImage+0x982f0)(outerDb);
        outerDb[0x40]=0;
        outerDb[0x42]=outerDb[0x78]=1;
        put(request,0x78,+outerDb);
        put(request,0x80,outerDb+1);
        codec.begin(outerDb,io::ManagerName);
        auto oldWrite=std::exchange(adapter::write,+[](void* source,void* arg){return worldBody(source,arg);});
        auto oldMeta=std::exchange(adapter::meta,+[](void* self,void* data,void* ctx){managerBody(self,data,ctx);});
        auto table=jobImage+(steamImage?0x50bcf80:0x50b98f0);
        put(worker_test::simulation,0,table);
        VERIFY(adapter::identify(loader)==key && !adapter::Scope::top);
        const auto outerCall=jobImage+(steamImage?0xa8d82f:0xa89e8f);
        const auto managerCall=jobImage+(steamImage?0xa8e22b:0xa8a88b);
        VERIFY(!std::memcmp(outerCall,"\x48\x8d\x55\xc0\x48\x8b\xcf",7));
        VERIFY(!std::memcmp(managerCall,"\x49\x8b\x04\x24\x4c\x8d\x45\x40\x48\x8b\xd7\x49\x8b\xcc\xff\x90\xa8\0\0\0",20));
        VERIFY(!std::memcmp(start-12,"\x48\x8d\x8d\xf0\x01\0\0",7));
        VERIFY(!std::memcmp(joined-12,"\x48\x8b\x8d\x38\x02\0\0",7));
        auto exercise=[&]() -> int {
            VERIFY(adapter::Scope::top && adapter::Scope::top->outer);
            auto& managerFrame=*adapter::Scope::top;
            VERIFY(managerFrame.db==outerDb && managerFrame.directory==currentDir.get() &&
                   managerFrame.sessionContext==context && managerFrame.outer->saving &&
                   managerFrame.outer->saving->writer.emittedFor(key,pair,outerDb,context,currentSnapshot));
            if (numbered) {
                VERIFY(io::InitialManager(outerDb,codec.lookup));
                // Unlike path 2, withdraw before either the meta fields or
                // the worker tickets. The original manager still runs.
                if (path==6) ++archive::src::pass.receipt;
                if (disabled) archive::src::enabled=false;
                VERIFY(!metaFields(jobImage,steamImage,outerDb,currentDir,nullptr,path==4,disabled,validOnly));
            }
            worker_test::Blocking barrier;
            worker_test::blocking=&barrier;
            put(group,0,&barrier.ready);
            put(group,8,&barrier.mutex);
            worker_test::Dispatch state{&fixture,disabled?archive::WorldKey{}:key,owner,
                jobImage,jobImage+(steamImage?0x73f859:0x73bf99),retained,path==1};
            worker_test::dispatch=&state;
            auto enumerate=archive::read<void(*)(void*,void*,Byte)>(table,0x1a8);
            VERIFY(reinterpret_cast<void*>(enumerate)==jobImage+(steamImage?0x70a410:0x707130));
            const auto tls=*reinterpret_cast<uintptr_t*>(__readgsqword(0x58));
            const auto low=reinterpret_cast<uintptr_t>(pool_test::storage);
            VERIFY(tls+0x1568>=low && tls+0x1588<=low+sizeof pool_test::storage);
            auto metaSlot=reinterpret_cast<Byte*>(tls+0x1568);
            auto sessionSlot=reinterpret_cast<Byte*>(tls+0x1580);
            VERIFY(!archive::read<void*>(metaSlot,0) && !archive::read<void*>(sessionSlot,0));
            // Neither the last selected session nor its simulation may
            // accidentally satisfy the restoration check.
            alignas(16) Byte previousSession[0x210]{},previousSimulation[0x430]{};
            put(previousSession,0x18,+previousSimulation);
            put(previousSession,0x20,4u);
            put(sessionSlot,0,+previousSession);
            put(metaSlot,0,+previousSimulation);
            {
                VERIFY(!hooks::Submission::current());
                // Only 4 and 5 are eligible. With R8B set the simulation
                // also excludes 180039 before resolving the manager.
                put(fixture.sessions[0],0x20,4u);
                put(fixture.sessions[1],0x20,5u);
                enumerating=true;
                auto runLoop=[&]() {
                    void* callback[8]{jobImage+(steamImage?0x50c4e50:0x50c17c0),owner};
                    callback[7]=+callback;
                    enumerate(worker_test::simulation,callback,1);
                    return !callback[7] && archive::read<void*>(sessionSlot,0)==previousSession &&
                        archive::read<void*>(metaSlot,0)==previousSimulation;
                };
                for(auto& obj:fixture.managers) obj[0x1f9]=1;
                VERIFY(runLoop() && !state.count);
                for(auto& obj:fixture.managers) obj[0x1f9]=0;
                put(fixture.sessions[0],8,180039u);
                put(fixture.sessions[1],0x20,3u);
                VERIFY(runLoop() && !state.count);
                put(fixture.sessions[0],8,180023u);
                put(fixture.sessions[1],0x20,5u);
                owner[0x78]=0;
                SessionCall(start-12,owner);
                VERIFY(owner[0x78]==1 && managerFrame.phase==(disabled?Phase::Failed:Phase::Waiting) &&
                       archive::read<void*>(sessionSlot,0)==previousSession &&
                       archive::read<void*>(metaSlot,0)==previousSimulation &&
                       state.count==2 && retained[0] && retained[1] &&
                       archive::read<void*>(owner,0x68)==retained+2);
                enumerating=false;
            }
            put(sessionSlot,0,uintptr_t{});
            put(metaSlot,0,uintptr_t{});
            worker_test::dispatch=nullptr;
            VERIFY(!hooks::Submission::current() && archive::read<unsigned>(group,16)==unsigned(state.delay));
            alignas(16) Byte otherOwner[0x80]{},otherGroup[0x20]{};
            put(otherOwner,0x48,+otherGroup);
            reinterpret_cast<void(*)(void*)>(jobImage+0xb31f0)(otherGroup);
            VERIFY(managerFrame.phase==(disabled?Phase::Failed:Phase::Waiting));
            {
                adapter::Scope nested;
                SessionCall(joined-12,otherOwner);
                VERIFY(nested.phase==Phase::Idle && managerFrame.phase==(disabled?Phase::Failed:Phase::Waiting));
            }
            // Force a real blocking wait. The signal cannot race ahead of
            // SleepConditionVariableCS since the waiting thread holds the lock.
            std::thread signal;
            if(state.delay) signal=std::thread([&]{
                barrier.entered.wait(false);
                if(fixture.execute(1,key,static_cast<Byte*>(retained[1]),true)) std::abort();
                reinterpret_cast<void(*)(void*)>(jobImage+0xb3150)(group);
            });
            if(path==2) ++archive::src::pass.receipt;
            SessionCall(joined-12,path==3?otherOwner:owner);
            if(signal.joinable()) signal.join();
            VERIFY(barrier.entered==state.delay && !archive::read<unsigned>(group,16));
            const auto expectedPhase=path<2 || path==4 || missingLink?Phase::Joined:Phase::Failed;
            VERIFY(managerFrame.phase==expectedPhase);
            put(group,0,uintptr_t{});
            put(group,8,uintptr_t{});
            worker_test::blocking=nullptr;
            reinterpret_cast<void(*)(void*)>(jobImage+0xb31f0)(group);
            VERIFY(managerFrame.phase==expectedPhase);
            if(path==3) {
                SessionCall(joined-12,owner);
                VERIFY(managerFrame.phase==Phase::Failed);
            }
            return 0;
        };
        unsigned managers{},writers{};
        managerBody=[&](void* self,void* data,void* ctx) {
            if(self!=key.manager || data!=outerDb || ctx!=context || ++managers!=1 || exercise()) std::abort();
            SetLastError(142);
        };
        worldBody=[&](void* source,void* arg)->Byte {
            if(source!=loader || arg!=pair || ++writers!=1) std::abort();
            if (path==7) ++archive::src::pass.receipt;
            SessionOuter(managerCall,outerDb,context,worker_test::simulation);
            auto root=adapter::Scope::top;
            if(GetLastError()!=142 || !root || !root->saving || root->saving->sessionsConfirmed!=(path<2 || missingLink))
                std::abort();
            SetLastError(413);
            return 1;
        };
        writeLog=nullptr;
        if (path==8) {
            ++archive::src::pass.receipt;
            VERIFY(!adapter::stillActive(key,currentDir,currentDir->receipt) && adapter::exportBound(key,currentDir));
            auto wrong=key;
            ++wrong.generation;
            VERIFY(!adapter::exportBound(wrong,currentDir));
            wrong=key;
            wrong.selected.control=loader+3;
            VERIFY(!adapter::exportBound(wrong,currentDir) &&
                   !adapter::exportBound(key,std::make_shared<archive::Directory>(*currentDir)));
        }
        VERIFY(SessionOuter(outerCall,loader,pair,nullptr)==1);
        VERIFY(GetLastError()==413 && managers==1 && writers==1 && !adapter::Scope::top && writeLog &&
               !std::strcmp(writeLog,path<2 || missingLink?(numbered?"enum sessions joined without host field":
                   "enum archive emitted before children"):"enum archive write incomplete"));
        managerBody={};
        worldBody={};
        adapter::write=oldWrite;
        adapter::meta=oldMeta;
        codec.end(outerDb);
        if (numbered && (path<2 || withdrawn)) {
            reinterpret_cast<void(*)(void*)>(jobImage+0x993e0)(outerDb);
            auto data=archive::read<Byte**>(outerDb,0x58);
            Buffer records(data[0],data[1]);
            if (path==1) goodMeta=records;
            if (withdrawn) VERIFY((records==goodMeta)==!disabled);
            if (withdrawn && !disabled) archive::src::pass.receipt=directory->receipt;
            VERIFY(!metaFields(jobImage,steamImage,outerDb,currentDir,&records,false,disabled,validOnly));
        }
        reinterpret_cast<void(*)(void*)>(jobImage+0x98580)(outerDb);
        put(request,0x78,+db);
        put(request,0x80,db+1);
        mode::selected=oldEpoch;
        mode::sites=oldSites;
        mode::image=oldImage;
        adapter::codec=oldCodec;
        adapter::owner=oldOwner;
        if (numbered) archive::src::catalog.store(oldCatalog);
        archive::src::logLine=oldLog;
        archive::src::enabled=oldEnabled;
        nmb::deliveryEnabled=oldDelivery;
        adapter::active=previousWorld;
        archive::src::pass.receipt=previousReceipt;
        adapter::image=previousImage;
        adapter::steam=previousSteam;
        for(unsigned i=0;i<2;++i) {
            auto result=io::RequestPair(fixture.nodes[i]+0x18);
            VERIFY(result);
            auto out=const_cast<void*>(result.object);
            reinterpret_cast<void(*)(void*)>(jobImage+0x993e0)(out);
            auto data=archive::read<Byte**>(out,0x58);
            // The first worker writes ordinal 31, the second writes 8.
            const auto& expected=numbered?(i?expectedBytes:fixedLast):(i?otherBytes:expectedBytes);
            // Compare the entire member, including the empty value group.
            VERIFY(Buffer(data[0],data[1])==(disabled || (missingLink && i)?noId:expected));
            reinterpret_cast<void(*)(void*)>(jobImage+0x53fe0)(fixture.nodes[i]+0x18);
            release(retained[i]);
        }
        if(withdrawn && !disabled) std::printf("Early withdrawal %u: fixed meta bytes retained, active 8/31, requirement 8, session IDs 35/12\n",path);
        if(missingLink) std::puts("Missing Session link: cached 8 remains empty, ID 35 retained");
        if(disabled) std::puts("Disabled delivery: map 31, active 8/31 -> FFFF, requirement 8 -> 1, both session IDs absent, native success");
        if(path==4) std::puts("Meta Region: invalid ordinal rejected, native success preserved, session join unconfirmed");
        if(!path && numbered) std::puts("Session jobs: no host field, fixed IDs 35 and 12");
        if(!path) std::puts("Session jobs: native 64-slot enumeration at 1 and 63, both workers completed before list insertion");
        if(path==1) std::puts("Session jobs: second worker completed during native blocking wait");
        if(path==3) std::puts("Session jobs: stale receipt and foreign wait rejected");
    }
    for(unsigned jobFault=0;jobFault<=32;++jobFault) {
        alignas(16) Byte owner[0x80]{},control[0x30]{},jobs[2][0x58]{},scratch[0x40]{},sessionDb[0xd8]{};
        auto group=control+16;
        put(control,8,1u);
        put(owner,0x48,group);
        put(owner,0x50,+control);
        archive::SessionJobs batch(jobImage,steamImage);
        const auto receipt=directory->receipt;
        bool started=batch.begin(start+(jobFault==1),owner,key,directory,receipt,output,pair,db,context,snap);
        if(jobFault==1) { VERIFY(!started); continue; }
        VERIFY(started);
        void* retained[]{jobs[0],jobs[1]};
        owner[0x78]=1;
        for(unsigned i=0;i<2;++i) {
            auto job=jobs[i];
            put(scratch,0,jobImage+(steamImage?0x50c4e18:0x50c1788));
            put(scratch,8,+owner);
            put(scratch,16,180023u+i);
            put(scratch,0x38,+scratch);
            VERIFY(construct(job,owner+0x48,scratch)==job);
            if(!i && jobFault==2) put(job,0,jobImage);
            if(!i && jobFault==3) put(job,8,+control);
            if(!i && jobFault==4) put(job,16,group);
            if(!i && jobFault==5) put(job,0x18,jobImage);
            if(!i && jobFault==6) put(job,0x20,owner+1);
            if(!i && jobFault==7) put(job,0x28,0u);
            if(!i && jobFault==8) put(job,0x50,+scratch);
            if(!i && jobFault==9) continue; // Missed the first job entirely.
            const auto accepted=batch.submit(submit+(!i && jobFault==10),job,owner+0x48+(!i && jobFault==11));
            if(jobFault>=2 && jobFault<=11 && jobFault!=9) {
                VERIFY(!accepted && !batch.enter(job+0x20));
                continue;
            }
            VERIFY(accepted);
        }
        VERIFY(archive::read<unsigned>(group,16)==2 && archive::read<unsigned>(control,8)==3);
        put(owner,0x60,+retained);
        put(owner,0x68,retained+2);
        put(owner,0x70,retained+2);
        worker_test::Fixture fixture;
        const bool realWorker=!jobFault || (jobFault>=26 && jobFault<=31);
        if(realWorker) {
            fixture.setup(owner);
            if(jobFault==26 || jobFault==31) put(fixture.indexes[0],16,180099u);
            if(jobFault==27) put(fixture.sessions[0],8,180099u);
            if(jobFault==28) put(fixture.sessions[0],0x20,7u);
            if(jobFault==29) put(fixture.sessions[0],0x208,uintptr_t{});
        }
        if(realWorker && jobFault>=30) {
            std::barrier sync(2);
            int status[2]{-1,-1};
            auto run=[&](unsigned i){
                status[i]=fixture.execute(i,key,jobs[i],i || jobFault==30,&sync);
                // A failed session lookup or early TLS check bypasses +A8.
                if(!worker_test::visits) sync.arrive_and_drop();
            };
            std::thread a(run,0),b(run,1);
            a.join();
            b.join();
            VERIFY(!status[0] && !status[1] && owner[0x78]==Byte(jobFault==30));
        }
        // Workers can arrive in the opposite order from the retained list.
        for(int i=1;i>=0;--i) {
            auto payload=jobs[i]+0x20;
            if(!i && jobFault==12) put(payload,8,180024u);
            if(realWorker && jobFault<30) {
                int status=-1;
                const bool valid=i || !jobFault;
                std::thread thread([&]{status=fixture.execute(i,key,jobs[i],valid);});
                thread.join();
                VERIFY(!status && owner[0x78]==Byte(valid) && !batch.enter(payload));
                if(i) VERIFY(!io::RequestPair(fixture.nodes[0]+0x18));
            }
            if(realWorker) {
                reinterpret_cast<void(*)(void*)>(jobImage+0xb3150)(group);
                continue;
            }
            auto token=batch.enter(payload);
            if(token) {
                Writes::Frame scope(std::move(token),180023u+i,owner,owner,sessionDb,context,key,receipt);
                if(i || jobFault!=13) VERIFY(scope.finish(key,receipt));
            } else VERIFY((jobFault>=2 && jobFault<=11) || (!i && jobFault==12));
            reinterpret_cast<void(*)(void*)>(jobImage+0xb3150)(group);
        }
        VERIFY(!archive::read<unsigned>(group,16));
        reinterpret_cast<void(*)(void*)>(jobImage+0xb31f0)(group);
        if(realWorker) {
            auto a=io::RequestPair(fixture.nodes[0]+0x18);
            auto b=io::RequestPair(fixture.nodes[1]+0x18);
            VERIFY(b && b.object!=a.object && b.control!=a.control);
            for(unsigned i=0;i<2;++i) {
                auto result=io::RequestPair(fixture.nodes[i]+0x18);
                if(!i && jobFault && jobFault!=30) {
                    VERIFY(!result.object && !result.control);
                    continue;
                }
                VERIFY(result && archive::read<uint32_t>(result.control,8)==1);
                auto out=const_cast<void*>(result.object);
                reinterpret_cast<void(*)(void*)>(jobImage+0x993e0)(out);
                auto data=archive::read<Byte**>(out,0x58);
                VERIFY(Buffer(data[0],data[1])==(i?otherBytes:expectedBytes));
                reinterpret_cast<void(*)(void*)>(jobImage+0x53fe0)(fixture.nodes[i]+0x18);
            }
        }
        if(jobFault==32) {
            auto replay=archive::SessionJobs::producer(jobs[0]+0x20);
            VERIFY(!replay.receipt());
        }
        if(jobFault==14) std::swap(retained[0],retained[1]);
        if(jobFault==15) retained[1]=retained[0];
        if(jobFault==16) owner[0x78]=0;
        if(jobFault==17) put(owner,0x50,control+1);
        if(jobFault==18) put(owner,0x68,retained+1);
        if(jobFault==19) put(group,16,1u);
        if(jobFault==20) put(request,0x80,db+2);
        if(jobFault==23) {
            // A correctly sized list still cannot be trusted without readable entries.
            put(owner,0x60,uintptr_t{8});
            put(owner,0x68,uintptr_t{24});
            put(owner,0x70,uintptr_t{24});
        }
        if(jobFault==24) put(owner,0x70,retained+1);
        if(jobFault==25) put(owner,0x60,retained+1);
        VERIFY(batch.join(joined+(jobFault==21),group,owner,key,receipt+(jobFault==22),output,pair,db,context)==(jobFault==0 || jobFault==30));
        put(request,0x80,db+1);
        VERIFY(!batch.join(joined,group,owner,key,receipt,output,pair,db,context));
    }
    std::puts("Session jobs: native constructor and group counter, 33 handoff cases, native worker and TLS restoration");
    codec.end(db);
    reinterpret_cast<void(*)(void*)>(jobImage+0x98580)(db);
    return 0;
}
}
