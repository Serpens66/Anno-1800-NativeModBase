#pragma once
#include "enum_archive_world.h"

namespace nmb::enum_archive {
// Private, synchronous reader only. The caller qualifies Execute's restored
// branch, the second reader and its manager call by their return addresses.
// No scope is inherited from Finalize or shared with a sibling worker.
// The caller serializes access to a World and keeps the job and buffer
// alive for the call. A completed frame does not certify the whole load.
class SessionRead {
    inline static thread_local SessionRead* top_{};
    SessionRead* outer_=top_;
    Lease directory_;
    WorldKey key_{};
    Node front_{};
    // Borrowed only for the synchronous reader's lifetime.
    const World* world_{};
    void* job_{};
    const void* manager_{};
    const void* db_{};
    const void* context_{};
    const uint8_t* bytes_{};
    size_t size_{};
    enum class State { Invalid, Waiting, Inside, Done };
    State state_=State::Invalid;

    bool invalidate() noexcept { state_=State::Invalid; return false; }
    bool matches(const World& world,void* job,WorldKey now,uint64_t receipt) const {
        return world.state==World::State::Reading && now==key_ && job==job_ &&
            world.directory==directory_ && world.bound(now,receipt) && world.front(job) &&
            world.queue[world.index]==front_;
    }
    bool member(const void* db) const noexcept {
        if (!db || !context_ || read<uint32_t>(context_,off::SaveContext::mode.offset)!=7 ||
            read<uint32_t>(db,off::FileDb::length.offset)!=size_) return false;
        auto buffer=read<void*>(db,off::FileDb::buffer.offset);
        if (!buffer || buffer!=front_.pair.object ||
            read<const uint8_t*>(buffer,off::FileDbBytes::begin.offset)!=bytes_ ||
            read<uintptr_t>(buffer,off::FileDbBytes::end.offset)!=reinterpret_cast<uintptr_t>(bytes_)+size_ ||
            read<uintptr_t>(buffer,off::FileDbBytes::end.offset)>
                read<uintptr_t>(buffer,off::FileDbBytes::capacity.offset)) return false;
        const auto data=native::CurrentMember(db);
        return data.data()==bytes_ && data.size()==size_;
    }
public:
    struct Mask {
        SessionRead* outer=std::exchange(top_,nullptr);
        Mask()=default;
        Mask(const Mask&)=delete;
        ~Mask() { top_=outer; }
    };
    // Even an invalid nested entry must hide its outer scope. Pass only
    // currently retained native arguments, never a pointer cached on enqueue.
    SessionRead(const World& world,void* job,const void* entry,const void* retained,
                WorldKey now,uint64_t receipt)
        : directory_(world.directory),key_(now),world_(&world),job_(job) {
        top_=this;
        if (!entry || !now.manager || !now.loader || !world.bound(now,receipt) ||
            (!directory_->regions && !directory_->freeAreas) || directory_->opaque || world.state!=World::State::Reading ||
            !world.front(job)) return;
        front_=world.queue[world.index];
        auto pair=native::RequestPair(retained);
        if (!front_ || !pair || front_.address!=entry || front_.pair!=pair) return;
        auto beginAddress=read<uintptr_t>(pair.object,off::FileDbBytes::begin.offset);
        auto end=read<uintptr_t>(pair.object,off::FileDbBytes::end.offset);
        if (!beginAddress || end<=beginAddress || end-beginAddress<24 || end-beginAddress>UINT32_MAX ||
            end>read<uintptr_t>(pair.object,off::FileDbBytes::capacity.offset)) return;
        bytes_=reinterpret_cast<const uint8_t*>(beginAddress);
        size_=end-beginAddress;
        state_=State::Waiting;
    }
    SessionRead(const SessionRead&)=delete;
    SessionRead& operator=(const SessionRead&)=delete;
    ~SessionRead() { top_=outer_; }

    bool enter(const World& world,void* job,WorldKey now,uint64_t receipt,const void* retained,
               const void* expectedManager,const void* manager,const void* db,const void* context) {
        context_=context;
        if (top_!=this || state_!=State::Waiting || !matches(world,job,now,receipt) ||
            native::RequestPair(retained)!=front_.pair || !manager || manager!=expectedManager ||
            !member(db))
            return invalidate();
        manager_=manager;
        db_=db;
        state_=State::Inside;
        return true;
    }
private:
    static const Directory* directoryFor(const World& world,void* job,WorldKey now,
                                                     uint64_t receipt,const void* db) {
        auto frame=top_;
        if (!frame || frame->state_!=State::Inside || frame->db_!=db) return nullptr;
        if (!frame->matches(world,job,now,receipt) || !frame->member(db)) {
            frame->invalidate();
            return nullptr;
        }
        return frame->directory_.get();
    }
public:
    static const region::ArchiveProjection* current(const World& world,void* job,WorldKey now,
                                                     uint64_t receipt,const void* db) {
        auto activeDirectory=directoryFor(world,job,now,receipt,db);
        return activeDirectory ? activeDirectory->regions.get() : nullptr;
    }
    static const region::ArchiveProjection* construction(const void* db) {
        auto frame=top_;
        if (!frame || frame->state_!=State::Inside || frame->db_!=db ||
            !frame->directory_->regions) return nullptr;
        return current(*frame->world_,frame->job_,frame->key_,frame->directory_->receipt,db);
    }
    static void rejectField(const void* db) noexcept {
        if (top_ && top_->db_==db) top_->invalidate();
    }
    // Borrow only for the synchronous nested manager. trees() still
    // verifies the current member, source receipt, context and queue.
    static const World* treeWorld(const void* db) noexcept {
        // A rejected field must not make a later call look unbound.
        return top_ && top_->db_==db && top_->state_!=State::Done && top_->directory_ &&
            top_->directory_->freeAreas ? top_->world_ : nullptr;
    }
    // The nested manager uses the same FileDB and context as GameSessionManager.
    static const FreeAreaProjection* trees(const World& world,void* job,WorldKey now,
                                            uint64_t receipt,const void* db,const void* context) {
        if (!directoryFor(world,job,now,receipt,db) || top_->context_!=context) return nullptr;
        return top_->directory_->freeAreas.get();
    }
    bool leave(const World& world,void* job,WorldKey now,uint64_t receipt,
               const void* manager,const void* db) {
        if (top_!=this || state_!=State::Inside || manager!=manager_ || db!=db_ ||
            !matches(world,job,now,receipt) || !member(db)) return invalidate();
        state_=State::Done;
        return true;
    }
    bool complete() const noexcept { return state_==State::Done; }
};
} // namespace nmb::enum_archive
