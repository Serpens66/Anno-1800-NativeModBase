// The native second pass consumes a retained copy of the session buffer.
// Replace the manager, not the parser, dictionary or pair release.
namespace session_test {
namespace archive=nmb::enum_archive;
using Frame=archive::SessionRead;
using pool_test::put;
struct Trial {
    Byte job[0x90]{},desc[0x48]{};
    archive::native::FileDbBuffer& data;
    void* node[3]{};
    void* slots[1]{node};
    archive::Pair pair{};
    archive::World world;
    Frame* frame{};
    Word expected{};
    int outcome=-1;
    std::barrier<>* overlap{};
    Trial(archive::Pair retained,const List& list,Word wanted):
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
        directory->generation=wanted;
        directory->receipt=17;
        directory->regions=std::make_shared<ArchiveProjection>(ArchiveProjection{{},list});
        world.key={wanted,job,desc,{job,pair.control}};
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
        VERIFY(get() && codec.open(db,"Region"));
        Word ordinal=0;
        VERIFY(get()->active.readConstruction(codec,originalRow,db,&ordinal) && ordinal==expected);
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
void* currentManager() {return &manager;}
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
        archive::read<uint32_t>(context,16)!=11 || ++nestedCalls!=1 ||
        !route->active.writeConstruction(codec,originalRow,db,&value) || value!=31) std::abort();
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
thread_local Writes::Frame* submitting{};
thread_local Byte* submittingDb{};
void submitChild(void* job,void* queue,void*) {
    if (!submitting || !submittingDb || _ReturnAddress()!=nestedBase+0x9d387 ||
        queue!=submittingDb+0xa0 || archive::read<uint32_t>(job,0)!=archive::read<uint32_t>(submittingDb,0x70))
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
    auto table=archive::read<void*>(callbackBody,0);
    Writes::Deferred pending(table);
    if (!pending.submit(*submitting,submittingDb,queue,job,writeKey,17)) std::abort();
    void* task[]{nullptr,job,nullptr};
    std::thread nested([&] {
        if (Writes::Frame::current(id.db,writeKey,17)) std::abort();
        auto scope=pending.enter(task,writeKey,17);
        if (!Writes::Frame::current(id.db,writeKey,17)) std::abort();
        {
            auto replay=pending.enter(task,writeKey,17);
            if (Writes::Frame::current(id.db,writeKey,17) || replay.finish(writeKey,17)) std::abort();
        }
        reinterpret_cast<void(*)(void*)>(nestedBase+0xb3570)(task);
        if (!scope.finish(writeKey,17) || scope.finish(writeKey,17)) std::abort();
    });
    nested.join();
    if (archive::read<void*>(id.db,0x48) || archive::read<void*>(id.db,0x50) ||
        !archive::read<uint32_t>(id.db,0x70) || archive::read<uint32_t>(id.db,0x78)) std::abort();
}
void mergeChild(Writes::Frame& bound,void* db,void* context) {
    put(callbackBody,0,nestedBase+(nestedSteam?0x50e2e98:0x50df808));
    std::memcpy(callbackBody+8,"Region",7);
    put(callbackBody,0x18,size_t{6});
    put(callbackBody,0x20,size_t{15});
    put(callbackBody,0x28,&nestedManager);
    put(callbackBody,0x30,context);
    put(controlBlock,8,1u);
    nestedCalls=0;
    archive::Pair payload{callbackBody,controlBlock},empty{};
    submitting=&bound;
    submittingDb=static_cast<Byte*>(db);
    // Stand in for a prepared queue. Never let the sentinel reach
    // Vanilla's join or release. The substitute joins before returning.
    if (archive::read<void*>(db,0xa0)) std::abort();
    put(submittingDb,0xa0,&payload);
    using Dispatch=void(*)(void*,archive::Pair*,unsigned,archive::Pair*);
    reinterpret_cast<Dispatch>(nestedBase+0x9d090)(db,&payload,0,&empty);
    put(submittingDb,0xa0,static_cast<void*>(nullptr));
    submitting=nullptr;
    submittingDb=nullptr;
    if (nestedCalls!=1 || archive::read<uint32_t>(controlBlock,8)!=2) std::abort();
}
// Challenge descriptor lookup independently of the direct token tests.
int deferredCases(Writes& handoff,archive::Lease directory,void* owner,void* capture) {
    for (unsigned variant=0;variant<15;++variant) {
        auto parent=handoff.begin(owner,writeKey,directory,17);
        VERIFY(parent && handoff.schedule(parent,capture,owner,180023));
        Byte db[0xd8]{},context[0x30]{};
        put(context,16,11u);
        put(db,0x70,24u);
        Writes::Deferred pending(nestedMethods);
        struct Data {
            Byte control[16]{},callback[0xb8]{},job[0x28]{},task[0x20]{},child[0xd8]{};
        } jobs[2];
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
            bool registered=pending.submit(scope,db,db+(variant==3?0xb0:0xa0),jobs[0].job,writeKey,17);
            VERIFY(registered==(variant==0 || variant>=4));
            if (variant==12) put(jobs[1].job,8,jobs[0].child+0);
            if (variant!=14) VERIFY(pending.submit(scope,db,db+0xa0,jobs[1].job,writeKey,17)==(variant!=12));
            if (variant==11) VERIFY(!pending.submit(scope,db,db+0xa0,jobs[1].job,writeKey,17));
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
        std::barrier both(2);
        if (variant==14) {
            std::atomic<unsigned> winners{};
            auto compete=[&] {
                both.arrive_and_wait();
                auto frame=pending.enter(jobs[0].task,writeKey,17);
                both.arrive_and_wait();
                bool won=Writes::Frame::current(jobs[0].child,writeKey,17)!=nullptr;
                if (frame.finish(writeKey,17)!=won) std::abort();
                if (won) ++winners;
            };
            std::thread contender(compete);
            compete();
            contender.join();
            VERIFY(winners==1 && handoff.close(parent));
            continue;
        }
        auto run=[&](unsigned i) {
            auto frame=pending.enter(jobs[i].task,writeKey,17);
            both.arrive_and_wait();
            const bool wanted=i ? variant!=12 : (!variant || variant==11 || variant==12);
            if (bool(Writes::Frame::current(jobs[i].child,writeKey,17))!=wanted ||
                Writes::Frame::current(jobs[1-i].child,writeKey,17) ||
                frame.finish(writeKey,17)!=wanted) std::abort();
        };
        std::thread other(run,1);
        run(0);
        other.join();
        VERIFY(handoff.close(parent)==(variant==0));
    }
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
    mergeChild(bound,db,context);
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
    VERIFY(version==29 && archive::read<uint32_t>(t.pair.control,8)==1 && t.outcome==0 && readerScope.complete());
    return 0;
}
}
