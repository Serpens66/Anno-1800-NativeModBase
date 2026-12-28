#pragma once
#include "enum_archive_live.h"
#include "enum_archive_session.h"

// Tree replay shares the session hooks. Only fixed Regions need the extra field readers.
namespace nmb::enum_archive::live::sessions {
using Producer=SessionWrites::Producer;
inline Unary worker{},before{};
inline Byte (*produce)(void*,Pair*){};
inline void (*group)(void*,const char*,void*,void*){};

// Only the synchronous enumeration may associate a copied callable with
// its submitting batch. The worker gets no pointer into this stack frame.
class Submission {
    inline static thread_local Submission* top_{};
    Submission* previous_=top_;
    SessionJobs* jobs_;
public:
    explicit Submission(SessionJobs* jobs) : jobs_(jobs) { top_=this; }
    Submission(const Submission&)=delete;
    ~Submission() { top_=previous_; }
    static SessionJobs* current() { return top_ ? top_->jobs_ : nullptr; }
};
inline Unary enumerate{},wait{};
using Phase=Scope::Phase;
inline void Enumerate(void* token) {
    auto error=GetLastError();
    auto pc=_ReturnAddress();
    auto frame=Scope::top;
    SessionJobs* issuing{};
    if (frame && frame->sessionContext && site(pc,0x35ff42,0x363232)) {
        if (frame->phase==Phase::Idle) {
            frame->sessionOwner=static_cast<const Byte*>(token);
            try {
                frame->jobs=std::make_unique<SessionJobs>(image,steam);
                if (sessionBatch(*frame->jobs,false,pc,frame->sessionOwner,nullptr,frame->sessionContext))
                    issuing=frame->jobs.get();
            } catch (const std::bad_alloc&) {}
        }
        frame->phase=issuing ? Phase::Enumerating : Phase::Failed;
    }
    {
        Submission submitting(issuing);
        SetLastError(error);
        enumerate(token);
        error=GetLastError();
    }
    if (issuing && frame->phase==Phase::Enumerating) frame->phase=Phase::Waiting;
    SetLastError(error);
}
inline void Wait(void* waited) {
    auto pc=_ReturnAddress();
    wait(waited);
    auto error=GetLastError();
    auto frame=Scope::top;
    if (frame && frame->sessionContext && site(pc,0x360b55,0x363e45)) {
        bool ok=frame->phase==Phase::Waiting && frame->jobs &&
            sessionBatch(*frame->jobs,true,pc,frame->sessionOwner,waited,frame->sessionContext);
        frame->phase=ok ? Phase::Joined : Phase::Failed;
    }
    SetLastError(error);
}
inline Byte* (*construct)(Byte*,void*,void*){};
inline Byte* Construct(Byte* storage,void* slot,void* capture) {
    auto result=construct(storage,slot,capture);
    auto error=GetLastError();
    if (auto jobs=Submission::current()) jobs->submit(_ReturnAddress(),result,slot);
    SetLastError(error);
    return result;
}

inline void Worker(void* payload) {
    DWORD error=GetLastError();
    {
        auto scope=SessionJobs::producer(payload);
        SetLastError(error);
        worker(payload);
        error=GetLastError();
    }
    SetLastError(error);
}
inline void Before(void* manager) {
    auto error=GetLastError();
    auto currentProducer=Producer::current();
    auto pc=_ReturnAddress();
    if (currentProducer && currentProducer->workerSite(pc)) currentProducer->select(pc,manager);
    SetLastError(error);
    before(manager);
}
inline Byte Produce(void* opaque,Pair* output) {
    auto error=GetLastError();
    auto currentProducer=Producer::current();
    auto pc=_ReturnAddress();
    bool started=currentProducer && currentProducer->start(pc,output);
    SetLastError(error);
    auto result=produce(opaque,output);
    error=GetLastError();
    if (started) currentProducer->finish(pc,output,result!=0);
    SetLastError(error);
    return result;
}
inline void Group(void* db,const char* label,void* manager,void* context) {
    auto error=GetLastError();
    auto currentProducer=Producer::current();
    if (!currentProducer) {
        SetLastError(error);
        return group(db,label,manager,context);
    }
    {
        auto frame=currentProducer->bindGroup(_ReturnAddress(),manager,db,context);
        SetLastError(error);
        group(db,label,manager,context);
        error=GetLastError();
        currentProducer->complete(frame);
    }
    SetLastError(error);
}

inline Codec submit{};
inline Unary child{};
inline void* (*copyTask)(void*,void*){};
struct CopyScope {
    inline static thread_local const void* descriptor{};
    const void* previous;
    explicit CopyScope(const void* job) : previous(std::exchange(descriptor,job)) {}
    ~CopyScope() { descriptor=previous; }
};
inline void* CopyTask(void* source,void* destination) {
    auto copied=copyTask(source,destination);
    auto error=GetLastError();
    if (CopyScope::descriptor && site(_ReturnAddress(),0xb33d1,0xb33d1))
        SessionWrites::Deferred::link(CopyScope::descriptor,copied==destination ? copied : nullptr);
    SetLastError(error);
    return copied;
}
inline void Submit(void* descriptor,void* queue,void* extra) {
    auto error=GetLastError();
    bool tracked=image && site(_ReturnAddress(),0x9d387,0x9d387) &&
        SessionWrites::Deferred::schedule(image+(steam?0x50e2e98:0x50df808),queue,descriptor);
    CopyScope scope(tracked ? descriptor : nullptr);
    SetLastError(error);
    submit(descriptor,queue,extra);
}
inline void Child(void* task) {
    auto error=GetLastError();
    {
        auto qualified=image && site(_ReturnAddress(),0xc8878,0xc8878);
        auto frame=SessionWrites::Deferred::claim(qualified ? task : nullptr);
        auto key=frame.world();
        auto receipt=frame.receipt();
        SetLastError(error);
        child(task);
        error=GetLastError();
        frame.finish(key,receipt);
    }
    SetLastError(error);
}

#ifdef NMB_FIXED_REGION_TRIAL
// Only the synchronous manager may lend its selected projection. Session
// jobs use separate FileDBs, even when they run on the submitting thread.
inline const region::ActiveRegions* metaRegions(void* db,bool reading) {
    auto frame=Scope::top;
    if (!frame || !frame->outer || frame->db!=db || !frame->directory ||
        !fixedSessions(*frame->directory) || !enabled()) return nullptr;
    auto& dir=*frame->directory;
    if (reading) {
        auto load=frame->outer->loading;
        if (dir.receipt!=src::pass.published() || !load || !load->seen || load->invalid ||
            load->path!=mode::Path::Saved ||
            load->world.directory.get()!=&dir || load->world.key.generation!=dir.generation) return nullptr;
    } else {
        auto save=frame->outer->saving;
        // Manager already pinned this SP writer and its immutable ID table.
        // Losing the XML receipt cannot change IDs in the open FileDB. This
        // does not renew the world, authorize jobs or confirm the save.
        if (!save || save->directory.get()!=&dir || !frame->sessionContext ||
            save->key.generation!=dir.generation ||
            !save->writer.emittedFor(save->key,save->request,db,frame->sessionContext,save->snapshot)) return nullptr;
    }
    return &dir.regions->active;
}
inline void rejectMetaRegion(bool reading) {
    if (reading) Scope::top->outer->loading->invalid=true;
    else Scope::top->invalidRegion=true;
    log("enum archive invalid Region field");
}
inline region::ActiveRegions::Numeric requirement{};
inline void Requirement(void* db,const char* key,uint16_t* value,uint16_t fallback) {
    auto error=GetLastError();
    if (image && site(_ReturnAddress(),0x14631c0,0x1466b80) && db && value && key &&
        fallback==1 && !std::strcmp(key,"Region")) {
        const bool reading=read<uint8_t>(db,off::FileDb::reading.offset)!=0;
        if (auto routes=metaRegions(db,reading)) {
            SetLastError(error);
            auto integer=reinterpret_cast<region::ActiveRegions::Integer>(image+0x99720);
            if (!(reading ? routes->readRequirement(codec,integer,db,*value) :
                  routes->writeRequirement(codec,requirement,db,*value))) rejectMetaRegion(reading);
            return;
        }
    }
    SetLastError(error);
    requirement(db,key,value,fallback);
}
#endif
inline region::ActiveRegions::Original regionRow{};
template<bool fixedRegions> inline void RegionRow(void* db,uint16_t* ordinal) {
    auto error=GetLastError();
    auto pc=_ReturnAddress();
    if (image && db && ordinal) {
#ifdef NMB_FIXED_REGION_TRIAL
        if constexpr (fixedRegions) {
            // AssociatedRegion is optional. Its outer "value" is already open.
            // The native caller owns presence and stores the returned WORD.
            const bool transferRead=site(pc,0x1025e93,0x1029833);
            if ((transferRead || site(pc,0x10261e9,0x1029b89)) &&
                transferRead==bool(read<uint8_t>(db,off::FileDb::reading.offset))) {
                auto route=transferRead?SessionRead::construction(db):SessionWrites::Frame::construction(db);
                if (route && route->names.isFixed()) {
                    if (!enabled()) {
                        if (transferRead) SessionRead::rejectField(db);
                        else SessionWrites::Frame::rejectField(db);
                        SetLastError(error);
                        return regionRow(db,ordinal);
                    }
                    SetLastError(error);
                    if (transferRead) {
                        if (!route->active.readOptional(codec,regionRow,db,ordinal,"value"))
                            SessionRead::rejectField(db);
                    } else if (!route->active.writeConstruction(codec,regionRow,db,ordinal))
                        SessionWrites::Frame::rejectField(db);
                    return;
                }
            }
            const bool importing=site(pc,0x1190cf9,0x1194699);
            if ((importing || site(pc,0x1191636,0x1194fd6)) &&
                importing==bool(read<uint8_t>(db,off::FileDb::reading.offset))) {
                if (auto routes=metaRegions(db,importing)) {
                    SetLastError(error);
                    if (!(importing ? routes->read(codec,regionRow,db,ordinal) :
                          routes->write(codec,regionRow,db,ordinal))) rejectMetaRegion(importing);
                    return;
                }
            }
        }
#endif
        if (site(pc,0x148bdef,0x148f7af)) {
            if (auto route=SessionWrites::Frame::construction(db)) {
                SetLastError(error);
#ifdef NMB_FIXED_REGION_TRIAL
                if constexpr (fixedRegions) {
                    // The exact LEA at this call supplies context+C0. An absent
                    // Session link also caches 8. Keep its stock empty group.
                    if (route->names.isFixed() && !enabled()) {
                        SessionWrites::Frame::rejectField(db);
                        SetLastError(error);
                        return regionRow(db,ordinal);
                    }
                    if (*ordinal==8 && route->names.isFixed()) {
                        using C=off::RegionConstructionContext;
                        static_assert(C::cachedRegion.offset==C::sessionGuid.offset+sizeof(uint32_t));
                        uint32_t guid{};
                        std::memcpy(&guid,reinterpret_cast<const Byte*>(ordinal)-sizeof guid,sizeof guid);
                        if (!guid || !std::binary_search(route->mod4Sessions.begin(),route->mod4Sessions.end(),guid)) {
                            SetLastError(error);
                            return regionRow(db,ordinal);
                        }
                    }
                    SetLastError(error);
                }
#endif
                if (!route->active.writeConstruction(codec,regionRow,db,ordinal))
                    SessionWrites::Frame::rejectField(db);
                return;
            }
        } else if (site(pc,0x148bdb1,0x148f771)) {
            if (auto route=SessionRead::construction(db)) {
                SetLastError(error);
                if (!route->active.readConstruction(codec,regionRow,db,ordinal))
                    SessionRead::rejectField(db);
                return;
            }
        }
    }
    SetLastError(error);
    regionRow(db,ordinal);
}

using ReadPhase=ReadVisit::Phase;
inline Byte (*restore)(void*,void*,void*){};
inline Byte (*restorePath)(void*,void*,void*){};
inline Byte (*parse)(void*,void*,uint32_t*){};
inline Codec deserialize{};

template<bool path> __declspec(noinline) inline Byte Restore(void* token,void* entry,void* pair) {
    auto error=GetLastError();
    auto original=path ? restorePath : restore;
    auto visit=ReadVisit::top;
    if (!visit || visit->phase==ReadPhase::Idle || !site(_ReturnAddress(),path?0x72eaec:0x72eb3a,path?0x7323ac:0x7323fa)) {
        if (visit && visit->phase!=ReadPhase::Idle) {
            ReadVisit nested;
            SetLastError(error);
            return original(token,entry,pair);
        }
        SetLastError(error);
        return original(token,entry,pair);
    }
    auto& w=visit->world;
    bool accepted=visit->phase==ReadPhase::Waiting && token==visit->job && w.front(token) &&
        (path ? static_cast<const Byte*>(w.queue[w.index].descriptor)+off::SessionDescriptor::path.offset
              : w.queue[w.index].address)==entry && w.queue[w.index].pair==native::RequestPair(pair);
    visit->fromPath=path;
    visit->phase=accepted ? ReadPhase::Restoring : ReadPhase::Failed;
    SetLastError(error);
    auto result=original(token,entry,pair);
    error=GetLastError();
    visit->phase=result && visit->phase==ReadPhase::Parsed ? ReadPhase::Done : ReadPhase::Failed;
    SetLastError(error);
    return result;
}

inline Byte Parse(void* opaque,void* pair,uint32_t* version) {
    auto error=GetLastError();
    auto visit=ReadVisit::top;
    if (!visit || visit->phase==ReadPhase::Idle || !site(_ReturnAddress(),visit->fromPath?0x72a16c:0x72afad,visit->fromPath?0x72da2c:0x72e86d)) {
        if (visit && visit->phase!=ReadPhase::Idle) {
            ReadVisit nested;
            SetLastError(error);
            return parse(opaque,pair,version);
        }
        SetLastError(error);
        return parse(opaque,pair,version);
    }
    auto& w=visit->world;
    if (visit->phase!=ReadPhase::Restoring || !version || !w.front(visit->job) ||
        native::RequestPair(pair)!=w.queue[w.index].pair) {
        visit->phase=ReadPhase::Failed;
        SessionRead::Mask mask;
        SetLastError(error);
        return parse(opaque,pair,version);
    }
    Byte result{};
    {
        SessionRead reader(w,visit->job,w.queue[w.index].address,pair,w.key,src::pass.published());
        visit->reader=&reader;
        visit->retained=pair;
        visit->phase=ReadPhase::Parsing;
        SetLastError(error);
        result=parse(opaque,pair,version);
        error=GetLastError();
        // Vanilla releases its pair before returning. Only inspect the
        // synchronously recorded outcome from this point onwards.
        visit->retained=nullptr;
        visit->reader=nullptr;
        visit->phase=result && visit->phase==ReadPhase::Left && reader.complete()
            ? ReadPhase::Parsed : ReadPhase::Failed;
    }
    SetLastError(error);
    return result;
}

inline const void* selectedSessionManager(const ReadVisit& visit) {
    if (!visit.currentJob() || !visit.world.front(visit.job)) return nullptr;
    uintptr_t tls{},session{},expected{};
    uint32_t state{};
    const void* ownerJob{};
    auto& nodeInfo=visit.world.queue[visit.world.index];
    const void* manager{};
    if (!mode::scalar(__readgsqword(0x58),0,tls) ||
        !mode::scalar(tls,off::GameThreadBlock::context.offset,session) || session<=1 ||
        !mode::scalar(reinterpret_cast<uintptr_t>(nodeInfo.descriptor),off::SessionDescriptor::session.offset,expected) ||
        expected!=session || !mode::scalar(session,off::ArchiveSessionContext::loadState.offset,state) || state!=2 ||
        !mode::scalar(session,off::ArchiveSessionContext::loadJob.offset,ownerJob) ||
        ownerJob!=visit.job || !mode::scalar(session,off::ArchiveSessionContext::manager.offset,manager) || !manager) return nullptr;
    // The parser's getter only proves TLS membership. Independently resolve
    // the queued GUID exactly as the original session writer does.
    auto lookup=reinterpret_cast<const void*(*)(const void*,uint32_t)>(image+(steam?0x366b40:0x363850));
    auto& w=visit.world;
    return lookup(w.key.manager,w.queue[w.index].guid)==reinterpret_cast<const void*>(session)
        ? manager : nullptr;
}
inline void Deserialize(void* manager,void* db,void* context) {
    auto error=GetLastError();
    auto visit=ReadVisit::top;
    if (!visit || visit->phase==ReadPhase::Idle || !site(_ReturnAddress(),0x72b85a,0x72f11a)) {
        if (visit && visit->phase!=ReadPhase::Idle) {
            ReadVisit nested;
            SetLastError(error);
            return deserialize(manager,db,context);
        }
        SetLastError(error);
        return deserialize(manager,db,context);
    }
    auto& w=visit->world;
    auto frame=visit->reader;
    auto table=manager ? read<void*>(manager,0) : nullptr;
    if (!frame || visit->phase!=ReadPhase::Parsing ||
        (!site(table,0x50e7c60,0x50eb2f0) && !site(table,0x50e9518,0x50ecba8)) ||
        !frame->enter(w,visit->job,w.key,src::pass.published(),visit->retained,
                      selectedSessionManager(*visit),manager,db,context)) {
        visit->phase=ReadPhase::Failed;
        SessionRead::Mask mask;
        SetLastError(error);
        return deserialize(manager,db,context);
    }
    visit->phase=ReadPhase::Inside;
    SetLastError(error);
    deserialize(manager,db,context);
    error=GetLastError();
    visit->phase=visit->phase==ReadPhase::Inside && manager==selectedSessionManager(*visit) &&
        frame->leave(w,visit->job,w.key,src::pass.published(),manager,db) ? ReadPhase::Left : ReadPhase::Failed;
    SetLastError(error);
}

inline const Entry targets[]{
#ifdef NMB_FIXED_REGION_TRIAL
    target(0xbd7d80,0xbdb720,"\x48\x89\x5c\x24\x10\x48\x89\x74\x24\x18\x57\x48\x83\xec\x20\x80","enum.meta.requirement",Requirement,requirement),
#endif
    target(0x72a340,0x72dc00,"\x4c\x89\x44\x24\x18\x48\x89\x54\x24\x10\x48\x89\x4c\x24\x08\x55","enum.session.restore",Restore<false>,restore),
    target(0x72a060,0x72d920,"\x48\x89\x5c\x24\x08\x48\x89\x74\x24\x10\x4c\x89\x44\x24\x18\x55","enum.session.restorePath",Restore<true>,restorePath),
    target(0x72b090,0x72e950,"\x4c\x89\x44\x24\x18\x48\x89\x54\x24\x10\x48\x89\x4c\x24\x08\x55","enum.session.parse",Parse,parse),
    target(0x88b300,0x88ec50,"\x48\x89\x5c\x24\x10\x4c\x89\x44\x24\x18\x48\x89\x4c\x24\x08\x55","enum.session.deserialize",Deserialize,deserialize),
    target(0xb3660,0xb3660,"\x48\x89\x54\x24\x08\x48\x8d\x05\xe4\xae\xf9\x04\x48\x89\x02\x4c","enum.session.copy",CopyTask,copyTask),
    target(0x724760,0x727a40,"\x40\x55\x53\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8b\xec","enum.session.worker",Worker,worker),
    target(0x88f2d0,0x892c20,"\x48\x89\x5c\x24\x20\x56\x48\x83\xec\x20\x48\x8b\x59\x58\x48\x8b","enum.session.before",Before,before),
    target(0x722ed0,0x7261b0,"\x48\x89\x54\x24\x10\x48\x89\x4c\x24\x08\x55\x53\x56\x57\x41\x54","enum.session.produce",Produce,produce),
    target(0x736310,0x739bd0,"\x4d\x85\xc0\x0f\x84\x92\x00\x00\x00\x48\x89\x5c\x24\x08\x48\x89","enum.session.group",Group,group),
    target(0xc8720,0xc8720,"\x48\x89\x5c\x24\x18\x48\x89\x4c\x24\x08\x57\x48\x83\xec\x20\x48","enum.session.construct",Construct,construct),
    target(0x7244f0,0x7277d0,"\x40\x55\x53\x56\x57\x41\x54\x41\x56\x41\x57\x48\x8d\x6c\x24\xd9","enum.session.enumerate",Enumerate,enumerate),
    target(0xb31f0,0xb31f0,"\x48\x89\x5c\x24\x10\x57\x48\x83\xec\x20\x48\x8b\xf9\x48\x8d\x59","enum.session.wait",Wait,wait),
    target(0xb3280,0xb3280,"\x48\x89\x5c\x24\x10\x55\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57","enum.session.submit",Submit,submit),
    target(0xb3570,0xb3570,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\x51\x08\x48\x8b","enum.session.child",Child,child),
    target(0xbd50e0,0xbd8a80,"\x48\x89\x74\x24\x10\x57\x48\x83\xec\x20\x48\x8b\xfa\x4c\x8b\xc2","enum.session.regionRow",RegionRow<true>,regionRow),
};
inline constexpr unsigned edges[][4]{
#ifdef NMB_FIXED_REGION_TRIAL
    {0x1025e8e,0x102982e,0xbd50e0,0xbd8a80},
    {0x10261e4,0x1029b84,0xbd50e0,0xbd8a80},
    {0x1190cf4,0x1194694,0xbd50e0,0xbd8a80},
    {0x1191631,0x1194fd1,0xbd50e0,0xbd8a80},
    {0x14631bb,0x1466b7b,0xbd7d80,0xbdb720},
#endif
    {0x72eae7,0x7323a7,0x72a060,0x72d920},
    {0x72a167,0x72da27,0x72b090,0x72e950},
    {0x72eb35,0x7323f5,0x72a340,0x72dc00},
    {0x72afa8,0x72e868,0x72b090,0x72e950},
    {0x72b817,0x72f0d7,0xe9320,0xea2a0},
    {0x148bdac,0x148f76c,0xbd50e0,0xbd8a80},
    {0x148bdea,0x148f7aa,0xbd50e0,0xbd8a80},
    {0x9d382,0x9d382,0xb3280,0xb3280},
    {0xb342d,0xb342d,0xca070,0xca070},
    {0x35ff3d,0x36322d,0x7244f0,0x7277d0},
    {0x360b50,0x363e40,0xb31f0,0xb31f0},
    {0x73bf43,0x73f803,0xc8720,0xc8720},
    {0x73bf94,0x73f854,0xca070,0xca070},
    {0x724790,0x727a70,0x363850,0x366b40},
    {0x724867,0x727b47,0x88f2d0,0x892c20},
    {0x724878,0x727b58,0x722ed0,0x7261b0},
    {0x723724,0x726a04,0x736310,0x739bd0},
    {0x73637d,0x739c3d,0x98f20,0x98f20},
    {0x736397,0x739c57,0x98ec0,0x98ec0}
};
inline const char* expectedEntry(const Entry& e,bool s) {
    return s && e.u==0xb3660
            ? "\x48\x89\x54\x24\x08\x48\x8d\x05\x64\xdf\xf9\x04\x48\x89\x02\x4c" : e.bytes;
}
// Only the leading requirement hook and five additional call sites belong
// exclusively to fixed Regions. Use the same slices for staging and guards.
inline std::span<const Entry> selectedTargets(bool fixedRegions) {
#ifdef NMB_FIXED_REGION_TRIAL
    if (!fixedRegions) return std::span(targets).subspan(1);
#else
    (void)fixedRegions;
#endif
    return targets;
}
inline std::span<const unsigned[4]> selectedEdges(bool fixedRegions) {
#ifdef NMB_FIXED_REGION_TRIAL
    if (!fixedRegions) return std::span(edges).subspan(5);
#else
    (void)fixedRegions;
#endif
    return edges;
}
inline bool dependencies(Byte* base,bool s,bool fixedRegions=true) {
    if (!base) return false;
    for (auto& edge:selectedEdges(fixedRegions))
        if (!src::direct(base,edge[s],edge[2+s])) return false;
#ifdef NMB_FIXED_REGION_TRIAL
    if (fixedRegions) {
        Byte integer[16]{};
        if (!unique_types::read(base+0x99720,integer,sizeof integer) ||
            std::memcmp(integer,"\x48\x89\x5c\x24\x08\x48\x89\x6c\x24\x10\x48\x89\x74\x24\x18\x57",sizeof integer)) return false;
        Byte field[10]{};
        if (!unique_types::read(base+(s?0x148f7a0:0x148bde0),field,sizeof field) ||
            std::memcmp(field,"\x49\x8d\x97\xc0\0\0\0\x48\x8b\xcf",sizeof field)) return false;
    }
#endif
    // The session group trampoline branches here on a null manager.
    Byte terminal{};
    if (!unique_types::read(base+(s?0x739c6b:0x7363ab),&terminal,1) || terminal!=0xc3) return false;
    Byte lookup[16]{};
    if (!unique_types::read(base+(s?0x366b40:0x363850),lookup,sizeof lookup) ||
        std::memcmp(lookup,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\xf9\x8b\xda\x44",16)) return false;
    Byte dispatch[6]{};
    if (!unique_types::read(base+(s?0x739c4e:0x73638e),dispatch,sizeof dispatch) ||
        std::memcmp(dispatch,"\xff\x90\xa8\0\0\0",sizeof dispatch)) return false;
    auto pointer=[&](size_t slot,size_t rva) {
        void* value{};
        return unique_types::read(base+slot,&value,sizeof value) && value==base+rva;
    };
    for (auto v:{s?0x50eb2f0:0x50e7c60,s?0x50ecba8:0x50e9518})
        if (!pointer(v+0xa8,s?0x88ec50:0x88b300) || !pointer(v+0x108,s?0xea3b0:0xe9430))
            return false;
    if (!unique_types::read(base+(s?0x72f114:0x72b854),dispatch,6) ||
        std::memcmp(dispatch,"\xff\x90\xa8\0\0\0",6)) return false;
    if (!pointer(s?0x50515d0:0x504e550,0xb3660) ||
        !unique_types::read(base+0xb33cf,dispatch,2) || std::memcmp(dispatch,"\xff\x10",2) ||
        !pointer((s?0x50515d0:0x504e550)+0x10,0xb3570) ||
        !pointer((s?0x50e2e98:0x50df808)+8,s?0x91a420:0x916ad0) ||
        !unique_types::read(base+0xc8875,dispatch,3) || std::memcmp(dispatch,"\xff\x50\x10",3)) return false;
    return true;
}
inline bool prepare(HookRegistry& registry,Byte* base,bool s,bool fixedRegions=true) {
    if (!dependencies(base,s,fixedRegions)) return false;
    auto staged=registry;
    for (auto& e:selectedTargets(fixedRegions)) {
        auto spec=e.hook;
#ifdef NMB_FIXED_REGION_TRIAL
        // Do not inspect unchecked Region call sites in the tree-only path.
        if (!fixedRegions && spec.original==reinterpret_cast<void**>(&regionRow))
            spec.detour=reinterpret_cast<void*>(static_cast<decltype(regionRow)>(RegionRow<false>));
#endif
        spec.target=base+(s?e.s:e.u);
        Byte bytes[16]{};
        auto expected=expectedEntry(e,s);
        if (!unique_types::read(spec.target,bytes,sizeof bytes) ||
            std::memcmp(bytes,expected,sizeof bytes) || !staged.require(spec)) return false;
    }
    registry=std::move(staged);
    return true;
}
} // namespace nmb::enum_archive::live::sessions
