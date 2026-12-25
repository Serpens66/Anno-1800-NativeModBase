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
    class Ticket {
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
            !receipt || !directory || directory->opaque || !directory->regions ||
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
    Ticket worker(const void* capture,const void* owner,uint32_t guid) {
        std::lock_guard lock(guard_);
        Ticket ticket;
        auto found=queued_.find(capture);
        if (found==queued_.end() || !found->second) return {};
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
            consumed=!active_->rejected && active_->completed.load()==queued_.size()+active_->callbacks.size();
        }
        active_.reset();
        queued_.clear();
        return consumed;
    }
    ~SessionWrites() { if (active_) active_->open.store(false); }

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
        inline static thread_local Frame* top_{};
        Frame* outer_=top_;
        Ticket ticket_;
        const void* db_{};
        const void* context_{};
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
            : ticket_(std::move(child.ticket_)),db_(actual.db),context_(actual.context) {
            top_=this;
            if (actual!=child.identity_ || !valid(key,receipt)) ticket_={};
        }
        Frame(const Frame&)=delete;
        Frame& operator=(const Frame&)=delete;
        ~Frame() { top_=outer_; }
        bool finish(WorldKey key,uint64_t receipt) {
            const bool ok=top_==this && valid(key,receipt);
            if (ok) ++ticket_.batch_->completed;
            ticket_={};
            return ok;
        }
        static const region::ArchiveProjection* current(const void* db,WorldKey key,uint64_t receipt) {
            auto frame=top_;
            if (!frame || frame->db_!=db) return nullptr;
            if (!frame->valid(key,receipt)) {
                frame->ticket_={};
                return nullptr;
            }
            return frame->ticket_.batch_->directory->regions.get();
        }
    };
    // One instance per joined batch. Only qualified B3280 and B3570
    // calls may supply live descriptors. No saved address is dereferenced.
    class Deferred {
        using Job=off::ArchiveChildDescriptor;
        using Callback=off::ArchiveGroupCallback;
        const void* table_;
        std::mutex guard_;
        std::unordered_map<const void*,Child> children_;

        Identity identify(const void* job) const {
            if (!job || !table_) return {};
            Pair pair{read<void*>(job,Job::callback.offset),read<void*>(job,Job::control.offset)};
            if (!pair || read<void*>(pair.object,Callback::table.offset)!=table_) return {};
            return {pair,read<void*>(job,Job::db.offset),read<void*>(pair.object,Callback::manager.offset),
                read<void*>(pair.object,Callback::context.offset),read<uint32_t>(job,Job::insertion.offset)};
        }
    public:
        explicit Deferred(const void* groupTable) : table_(groupTable) {}
        bool submit(Frame& frame,const void* db,const void* queue,const void* job,
                    WorldKey key,uint64_t receipt) {
            auto id=identify(job);
            if (!db || queue!=static_cast<const uint8_t*>(db)+off::ArchiveParentWriter::childQueue.offset ||
                !id.callback || id.insertion!=read<uint32_t>(db,off::FileDb::length.offset))
                id={};
            auto child=frame.dispatch(db,id,key,receipt);
            if (!child) return false;
            // A dropped or duplicate obligation keeps close() false.
            try {
                std::lock_guard lock(guard_);
                return children_.try_emplace(job,std::move(child)).second;
            } catch (const std::bad_alloc&) { return false; }
        }
        Frame enter(const void* task,WorldKey key,uint64_t receipt) {
            auto job=task ? read<void*>(task,off::ArchiveChildTask::descriptor.offset) : nullptr;
            Child child;
            {
                std::lock_guard lock(guard_);
                auto found=children_.find(job);
                if (found!=children_.end()) child=std::move(found->second);
            }
            // Even a rejected invocation masks any outer worker frame.
            auto live=child ? identify(job) : Identity{};
            return Frame(std::move(child),live,key,receipt);
        }
    };
};
} // namespace nmb::enum_archive
