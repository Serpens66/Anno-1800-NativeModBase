#pragma once
#include "enum_archive_world.h"
#include <atomic>
#include <mutex>
#include <unordered_map>
#include <unordered_set>

namespace nmb::enum_archive {
// Private handoff only. The meta writer supplies its frozen directory
// after emitting the host field and before dispatching SessionSaveJobs.
// The native owner is stack storage. Compare it only within this batch.
class SessionWrites {
    struct Batch {
        const void* owner;
        WorldKey key;
        Lease directory;
        std::atomic<bool> open{true};
        std::atomic<size_t> completed{};
        size_t producing{}; // protected by childGuard
        std::mutex childGuard;
        std::unordered_set<const void*> callbacks,childDbs;
        std::atomic<bool> rejected{};
        Batch(const void* token,WorldKey world,Lease frozen)
            : owner(token),key(world),directory(std::move(frozen)) {}
    };
    std::mutex guard_;
    std::shared_ptr<Batch> active_;
    std::unordered_map<const void*,uint32_t> queued_;
public:
    class Producer;
    class Deferred;
    class Ticket {
        friend class Deferred;
        friend class Producer;
        friend class SessionWrites;
        std::shared_ptr<Batch> batch_;
        uint32_t guid_{};
    public:
        Ticket()=default;
        Ticket(Ticket&&)=default;
        Ticket& operator=(Ticket&&)=default;
        explicit operator bool() const {
            return batch_ && batch_->open.load();
        }
    };
    // This private path permits one parent at a time. Close it after
    // Vanilla joins the job group and before owner storage can be reused.
    Ticket begin(const void* owner,WorldKey key,Lease directory,uint64_t receipt) {
        if (!owner || !key.loader || !key.manager || !key.selected || !key.generation ||
            !receipt || !directory || directory->opaque || (!directory->regions && !directory->freeAreas) ||
            directory->generation!=key.generation || directory->receipt!=receipt) return {};
        std::lock_guard lock(guard_);
        if (active_) return {};
        Ticket token;
        token.batch_=active_=std::make_shared<Batch>(owner,key,std::move(directory));
        return token;
    }
    // Register the copied callable before submission, not the temporary
    // source. The worker receives the address of the capture after its vptr.
    bool schedule(const Ticket& parent,const void* capture,const void* owner,uint32_t guid) {
        std::lock_guard lock(guard_);
        if (!active_ || parent.guid_ || parent.batch_!=active_) return false;
        // Count a rejected mandatory registration even when no entry
        // made it into the map. A stale parent cannot poison a new batch.
        try {
            if (capture && active_->owner==owner && guid && queued_.emplace(capture,guid).second)
                return true;
        } catch (const std::bad_alloc&) {}
        active_->rejected=true;
        return false;
    }
    Ticket worker(const void* capture,const void* owner,uint32_t guid,bool executing=false) {
        std::lock_guard lock(guard_);
        Ticket ticket;
        auto found=queued_.find(capture);
        if (found==queued_.end()) return {};
        if (!found->second) {
            // A second actual invocation can overwrite the result of the
            // first. Reject the batch even when its original ticket finished.
            if (executing && active_) active_->rejected=true;
            return {};
        }
        if (active_ && active_->owner==owner && found->second==guid) {
            ticket.batch_=active_;
            ticket.guid_=guid;
        }
        // Keep the address reserved until the group joins.
        found->second=0;
        return ticket;
    }
    bool close(const Ticket& parent) {
        std::lock_guard lock(guard_);
        if (!active_ || parent.guid_ || parent.batch_!=active_) return false;
        bool consumed;
        {
            std::lock_guard children(active_->childGuard);
            active_->open.store(false);
            Deferred::retire(active_);
            consumed=!active_->rejected && !active_->producing && active_->completed.load()==queued_.size()+active_->callbacks.size();
        }
        active_.reset();
        queued_.clear();
        return consumed;
    }
    ~SessionWrites() {
        if (active_) {
            active_->open.store(false);
            Deferred::retire(active_);
        }
    }

    // Bind at B3280 before submission, using the retained callback pair
    // and its own FileDB. The child can run after manager +A8 returns.
    struct Identity {
        Pair callback;
        const void *db, *manager, *context;
        uint32_t insertion{};
        bool operator==(const Identity&) const = default;
    };
    class Frame;
    class Child {
        friend class Frame;
        Ticket ticket_;
        Identity identity_{};
    public:
        Child()=default;
        Child(Child&&)=default;
        Child& operator=(Child&&)=default;
        explicit operator bool() const { return bool(ticket_); }
    };

    class Frame {
        friend class Producer;
        friend class Deferred;
        inline static thread_local Frame* top_{};
        Frame* outer_=top_;
        Ticket ticket_;
        const void* db_{};
        const void* context_{};
        const void* childManager_{};
        // Preserve only the identity after ticket rejection. Subsequent
        // fields must still fail validation instead of writing raw IDs.
        WorldKey treeKey_=ticket_ && ticket_.batch_->directory->freeAreas
            ? ticket_.batch_->key : WorldKey{};
        bool valid(WorldKey key,uint64_t receipt) const {
            return ticket_ && key==ticket_.batch_->key && receipt==ticket_.batch_->directory->receipt &&
                context_ && read<uint32_t>(context_,off::SaveContext::mode.offset)==11 &&
                db_ && !read<uint8_t>(db_,off::FileDb::reading.offset);
        }
    public:
        // Only at the producer's manager +A8 call. A rejected nested
        // manager must also mask the enclosing writer.
        Frame(Ticket ticket,uint32_t actualGuid,const void* expectedManager,const void* manager,
              const void* db,const void* context,WorldKey key,uint64_t receipt)
            : ticket_(std::move(ticket)),db_(db),context_(context) {
            top_=this;
            if (!actualGuid || !manager || manager!=expectedManager || ticket_.guid_!=actualGuid || !valid(key,receipt))
                ticket_={};
        }
        Child dispatch(const void* parentDb,Identity id,WorldKey key,uint64_t receipt) {
            Child child;
            if (!ticket_) return child;
            if (top_!=this || parentDb!=db_ || !id.callback || !id.manager ||
                !id.db || id.db==db_ || id.context!=context_ || !valid(key,receipt) ||
                read<uint8_t>(id.db,off::FileDb::reading.offset)) {
                ticket_.batch_->rejected=true;
                return child;
            }
            auto& batch=*ticket_.batch_;
            try {
                std::lock_guard lock(batch.childGuard);
                if (!batch.open || !batch.callbacks.emplace(id.callback.object).second ||
                    !batch.childDbs.emplace(id.db).second) {
                    batch.rejected=true;
                    return child;
                }
            } catch (const std::bad_alloc&) {
                batch.rejected=true;
                return child;
            }
            child.ticket_.batch_=ticket_.batch_;
            child.ticket_.guid_=ticket_.guid_;
            child.identity_=id;
            return child;
        }
        // The worker must compare all live arguments before using any
        // captured pointer. A mismatch leaves an outstanding obligation.
        Frame(Child child,Identity actual,WorldKey key,uint64_t receipt)
            : ticket_(std::move(child.ticket_)),db_(actual.db),context_(actual.context),childManager_(actual.manager) {
            top_=this;
            if (actual!=child.identity_ || !valid(key,receipt)) ticket_={};
        }
        Frame(const Frame&)=delete;
        Frame& operator=(const Frame&)=delete;
        ~Frame() { top_=outer_; }
        WorldKey world() const {
            if (top_!=this || !ticket_) return {};
            auto& batch=*ticket_.batch_;
            return valid(batch.key,batch.directory->receipt) ? batch.key : WorldKey{};
        }
        uint64_t receipt() const { return world().generation ? ticket_.batch_->directory->receipt : 0; }
        bool finish(WorldKey key,uint64_t receipt) {
            const bool ok=top_==this && valid(key,receipt);
            if (ok) ++ticket_.batch_->completed;
            ticket_={};
            return ok;
        }
        static const region::ArchiveProjection* construction(const void* db) {
            auto frame=top_;
            if (!frame || frame->db_!=db || !frame->ticket_) return nullptr;
            auto& batch=*frame->ticket_.batch_;
            return current(db,batch.key,batch.directory->receipt);
        }
        static void rejectField(const void* db) noexcept {
            if (top_ && top_->db_==db) top_->ticket_={};
        }
        static WorldKey treeWorld(const void* db) noexcept {
            return top_ && top_->db_==db ? top_->treeKey_ : WorldKey{};
        }
        // Only a child callback for this exact manager may write its grid.
        static const FreeAreaProjection* trees(const void* db,WorldKey key,uint64_t receipt,
                                                const void* manager,const void* context) {
            if (!manager || !directoryFor(db,key,receipt) || top_->childManager_!=manager ||
                top_->context_!=context) return nullptr;
            return top_->ticket_.batch_->directory->freeAreas.get();
        }
        static const region::ArchiveProjection* current(const void* db,WorldKey key,uint64_t receipt) {
            auto activeDirectory=directoryFor(db,key,receipt);
            return activeDirectory ? activeDirectory->regions.get() : nullptr;
        }
    private:
        static const Directory* directoryFor(const void* db,WorldKey key,uint64_t receipt) {
            auto frame=top_;
            if (!frame || frame->db_!=db) return nullptr;
            if (!frame->valid(key,receipt)) {
                frame->ticket_={};
                return nullptr;
            }
            return frame->ticket_.batch_->directory.get();
        }
    };
    // From the copied worker payload to the result of the synchronous
    // producer. The returned archive must be the one passed to manager +A8.
    class Producer {
        inline static thread_local Producer* top_{};
        Producer* outer_=top_;
        Frame* outerFrame_=Frame::top_;
        Ticket ticket_;
        const uint32_t guid_;
        std::shared_ptr<Batch> batch_;
        const uint8_t* image_;
        bool steam_;
        const void* manager_{};
        const void* result_{};
        const void* db_{};
        enum class State { Invalid, Selecting, Selected, Writing, Invoked, Serialized, Done };
        State state_=State::Invalid;
        bool reject() {
            if (batch_) batch_->rejected=true;
            state_=State::Invalid;
            return false;
        }
        bool at(State state,const void* caller,size_t ubi,size_t steam) const {
            return top_==this && batch_ && batch_->open && state_==state && caller==image_+(steam_?steam:ubi);
        }
    public:
        Producer(Ticket ticket,const uint8_t* image,bool steam)
            : ticket_(std::move(ticket)),guid_(ticket_.guid_),image_(image),steam_(steam) {
            if (ticket_ && ticket_.guid_ && image_) {
                std::lock_guard lock(ticket_.batch_->childGuard);
                if (ticket_) {
                    batch_=ticket_.batch_;
                    ++batch_->producing;
                    state_=State::Selecting;
                }
            }
            // Even an unrecognized nested worker must not inherit the
            // surrounding session's manager or child callback.
            Frame::top_=nullptr;
            top_=this;
        }
        Producer(const Producer&)=delete;
        Producer& operator=(const Producer&)=delete;
        ~Producer() {
            top_=outer_;
            Frame::top_=outerFrame_;
            if (batch_) {
                std::lock_guard lock(batch_->childGuard);
                if (state_!=State::Done) batch_->rejected=true;
                --batch_->producing;
            }
        }
        static Producer* current() { return top_; }
        WorldKey world() const {
            return top_==this && batch_ && batch_->open && state_!=State::Invalid && state_!=State::Done
                ? batch_->key : WorldKey{};
        }
        uint64_t receipt() const { return world().generation ? batch_->directory->receipt : 0; }
        // The same pre-save routine also has two non-worker callers.
        bool workerSite(const void* caller) const {
            return image_ && caller==image_+(steam_?0x727b4c:0x72486c);
        }
        // Capture the first manager at the worker's pre-save call.
        bool select(const void* caller,const void* manager) {
            if (!manager || !at(State::Selecting,caller,0x72486c,0x727b4c)) return reject();
            manager_=manager;
            state_=State::Selected;
            return true;
        }
        bool start(const void* caller,const void* result) {
            if (!result || !at(State::Selected,caller,0x72487d,0x727b5d) ||
                read<void*>(result,off::ArchivePair::data.offset) ||
                read<void*>(result,off::ArchivePair::control.offset)) return reject();
            result_=result;
            state_=State::Writing;
            return true;
        }
    private:
        Frame bindAt(bool qualified,const void* manager,const void* db,const void* context) {
            if (!qualified || !db || manager!=manager_) {
                reject();
                return Frame({},0,nullptr,nullptr,nullptr,nullptr,{},0);
            }
            state_=State::Invoked;
            db_=db;
            return Frame(std::move(ticket_),guid_,manager_,manager,db,context,batch_->key,batch_->directory->receipt);
        }
    public:
        Frame bind(const void* caller,const void* manager,const void* db,const void* context) {
            return bindAt(at(State::Writing,caller,0x736394,0x739c54),manager,db,context);
        }
        Frame bindGroup(const void* caller,const void* manager,const void* db,const void* context) {
            return bindAt(at(State::Writing,caller,0x723729,0x726a09),manager,db,context);
        }
        bool complete(Frame& frame) {
            if (top_!=this || state_!=State::Invoked || !batch_ || frame.ticket_.batch_!=batch_ ||
                frame.childManager_ || frame.db_!=db_ || frame.ticket_.guid_!=guid_ ||
                !frame.finish(batch_->key,batch_->directory->receipt)) return reject();
            state_=State::Serialized;
            return true;
        }
        bool finish(const void* caller,const void* result,bool succeeded) {
            if (!succeeded || !at(State::Serialized,caller,0x72487d,0x727b5d) || result!=result_) return reject();
            const auto pair=native::RequestPair(result);
            if (!pair || pair.object!=db_) return reject();
            state_=State::Done;
            return true;
        }
    };

    // One registry across submitting threads. Only qualified B3280 and B3570
    // calls may supply live descriptors. No saved address is dereferenced.
    class Deferred {
        using Job=off::ArchiveChildDescriptor;
        using Callback=off::ArchiveGroupCallback;

        // Shared only for native worker callbacks. The original task can
        // run before its job pointer is stored in the descriptor.
        struct Route {
            std::shared_ptr<Batch> batch;
            const void* table;
            Child child;
            const void* task{};
        };
        inline static std::mutex routesGuard_;
        inline static std::unordered_map<const void*,Route> routes_;
        static Identity identify(const void* job,const void* table) {
            if (!job || !table) return {};
            Pair pair{read<void*>(job,Job::callback.offset),read<void*>(job,Job::control.offset)};
            if (!pair || read<void*>(pair.object,Callback::table.offset)!=table) return {};
            return {pair,read<void*>(job,Job::db.offset),read<void*>(pair.object,Callback::manager.offset),
                read<void*>(pair.object,Callback::context.offset),read<uint32_t>(job,Job::insertion.offset)};
        }
    public:
        Deferred()=delete;
        static void retire(const std::shared_ptr<Batch>& batch) {
            std::lock_guard lock(routesGuard_);
            std::erase_if(routes_,[&](const auto& entry){return entry.second.batch==batch;});
        }
        static bool schedule(const void* table,const void* queue,const void* job) {
            auto frame=Frame::top_;
            if (!frame || !frame->ticket_) return false;
            auto batch=frame->ticket_.batch_;
            auto child=capture(table,*frame,frame->db_,queue,job,batch->key,batch->directory->receipt);
            if (!child) return false;
            try {
                std::lock_guard lock(routesGuard_);
                if (!batch->open) return false;
                if (routes_.try_emplace(job,Route{batch,table,std::move(child)}).second) return true;
            } catch (const std::bad_alloc&) {}
            batch->rejected=true;
            return false;
        }
        // The inline copy returns before the scheduler can see this job.
        // A different live task must never consume the descriptor's ticket.
        static bool link(const void* job,const void* task) {
            std::lock_guard lock(routesGuard_);
            auto pos=routes_.find(job);
            if (pos==routes_.end()) return false;
            auto& route=pos->second;
            if (!task || !route.child || route.task ||
                read<void*>(task,off::ArchiveChildTask::descriptor.offset)!=job) {
                route.batch->rejected=true;
                return false;
            }
            route.task=task;
            return true;
        }
        static Frame claim(const void* task) {
            WorldKey key{};
            uint64_t receipt{};
            auto job=task ? read<void*>(task,off::ArchiveChildTask::descriptor.offset) : nullptr;
            Child child;
            const void* table{};
            {
                std::lock_guard lock(routesGuard_);
                auto pos=routes_.find(job);
                if (pos!=routes_.end()) {
                    auto& route=pos->second;
                    if (route.task!=task || !route.child) route.batch->rejected=true;
                    else {
                        key=route.batch->key;
                        receipt=route.batch->directory->receipt;
                        table=route.table;
                        child=std::move(route.child);
                    }
                }
            }
            // Never inspect a descriptor supplied by an unrelated task.
            auto live=child ? identify(job,table) : Identity{};
            return Frame(std::move(child),live,key,receipt);
        }
    private:
        static Child capture(const void* table,Frame& frame,const void* db,const void* queue,
                             const void* job,WorldKey key,uint64_t receipt) {
            auto id=identify(job,table);
            if (!db || queue!=static_cast<const uint8_t*>(db)+off::ArchiveParentWriter::childQueue.offset ||
                !id.callback || id.insertion!=read<uint32_t>(db,off::FileDb::length.offset))
                id={};
            return frame.dispatch(db,id,key,receipt);
        }
    };
};
} // namespace nmb::enum_archive
