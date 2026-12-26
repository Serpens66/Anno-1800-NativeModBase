#pragma once
#include "enum_archive_session_writer.h"

namespace nmb::enum_archive {
// One local instance per qualified meta manager call. The submitting thread
// owns the ordered job list. Workers only consume synchronized tickets.
// End after the original group wait, before the owner releases the jobs.
class SessionJobs {
    using Owner=off::ArchiveSessionOwner;
    using Job=off::ArchiveSessionJob;
    using Payload=off::SessionSavePayload;
    const uint8_t* image_;
    bool steam_;
    const uint8_t* owner_{};
    Pair group_{};
    const native::Writer* writer_{};
    WorldKey key_{};
    uint64_t receipt_{};
    std::shared_ptr<const sd::Snapshot> snapshot_;
    SessionWrites writes_;
    SessionWrites::Ticket parent_;
    std::vector<const void*> jobs_;
    bool failed_{};

    // Only the copied payload address is known on the worker thread.
    // Never return the submitting thread's SessionJobs or its native owner.
    // The guard covers the whole borrow of writes_, including retirement.
    struct Route {
        SessionWrites* writes;
        const uint8_t* image;
        bool steam;
    };
    inline static std::mutex guard_;
    inline static std::unordered_map<uintptr_t,Route> routes_;
    bool retired_{};
    void retire() {
        if (retired_) return;
        std::lock_guard lock(guard_);
        for (auto job:jobs_) {
            auto pos=routes_.find(reinterpret_cast<uintptr_t>(job)+Job::payload.offset);
            if (pos!=routes_.end() && pos->second.writes==&writes_) routes_.erase(pos);
        }
        retired_=true;
    }
    struct Profile { const uint8_t* image{}; bool steam{}; };
    static SessionWrites::Ticket claim(const void* payload,Profile& profile,SessionWrites* expected) {
        std::lock_guard lock(guard_);
        auto pos=routes_.find(reinterpret_cast<uintptr_t>(payload));
        if (pos==routes_.end() || (expected && pos->second.writes!=expected)) return {};
        profile={pos->second.image,pos->second.steam};
        return pos->second.writes->worker(payload,read<void*>(payload,Payload::ownerToken.offset),
                                    read<uint32_t>(payload,Payload::discriminator.offset),expected==nullptr);
    }

    bool reject() noexcept { failed_=true; return false; }
    Pair group(const void* owner) const noexcept {
        return {read<void*>(owner,Owner::group.offset),read<void*>(owner,Owner::control.offset)};
    }
    bool matchesList(const void* owner) const noexcept {
        auto listBegin=read<uintptr_t>(owner,Owner::first.offset);
        auto last=read<uintptr_t>(owner,Owner::last.offset);
        auto listLimit=read<uintptr_t>(owner,Owner::limit.offset);
        if (last<listBegin || listLimit<last || (last-listBegin)!=jobs_.size()*sizeof(void*) ||
            (listLimit-listBegin)%sizeof(void*) || (!listBegin && listLimit)) return false;
        for (size_t i=0;i<jobs_.size();++i) {
            const void* job{};
            if (!unique_types::read(reinterpret_cast<const void*>(listBegin+i*sizeof(job)),&job,sizeof job) ||
                job!=jobs_[i]) return false;
        }
        return true;
    }
public:
    SessionJobs(const uint8_t* image,bool steam) : image_(image),steam_(steam) {}
    ~SessionJobs() { retire(); }
    bool begin(const void* caller,const uint8_t* owner,WorldKey key,Lease directory,uint64_t receipt,
               const native::Writer& writer,const void* request,const void* db,const void* context,
               std::shared_ptr<const sd::Snapshot> snapshot) {
        if (failed_ || owner_ || !owner || !image_ || caller!=image_+(steam_?0x363232:0x35ff42) ||
            !writer.emittedFor(key,request,db,context,snapshot) || !matchesList(owner)) return reject();
        group_=group(owner);
        if (!group_ || read<uint32_t>(group_.object,off::ArchiveSessionGroup::pending.offset)) return reject();
        try { parent_=writes_.begin(owner,key,std::move(directory),receipt); }
        catch (const std::bad_alloc&) { return reject(); }
        if (!parent_) return reject();
        owner_=owner;
        writer_=&writer;
        key_=key;
        receipt_=receipt;
        snapshot_=std::move(snapshot);
        return true;
    }
    // Immediately after C8720 returns. No worker has been submitted yet.
    bool submit(const void* caller,const uint8_t* job,const void* pairSlot) {
        if (failed_ || retired_ || !parent_ || !job || caller!=image_+(steam_?0x73f808:0x73bf48) ||
            pairSlot!=owner_+Owner::group.offset || group(owner_)!=group_ ||
            read<void*>(job,Job::table.offset)!=image_+(steam_?0x5052c90:0x504fc10) ||
            read<void*>(job,Job::group.offset)!=group_.object ||
            read<void*>(job,Job::control.offset)!=group_.control ||
            read<void*>(job,Job::active.offset)!=job+Job::callable.offset ||
            read<void*>(job,Job::callable.offset)!=image_+(steam_?0x50c4e18:0x50c1788)) return reject();
        // A failed allocation must not leave a consumable worker ticket.
        try { jobs_.push_back(job); }
        catch (const std::bad_alloc&) { return reject(); }
        auto payload=job+Job::payload.offset;
        try {
            std::lock_guard lock(guard_);
            auto [pos,added]=routes_.try_emplace(reinterpret_cast<uintptr_t>(payload),Route{&writes_,image_,steam_});
            if (!added) return reject();
            if (!writes_.schedule(parent_,payload,read<void*>(payload,Payload::ownerToken.offset),
                                  read<uint32_t>(payload,Payload::discriminator.offset))) {
                routes_.erase(pos);
                return reject();
            }
        } catch (const std::bad_alloc&) { return reject(); }
        return true;
    }
    // The native worker supplies its own live payload. Never follow the owner
    // pointer from the worker or use a pointer into the original temporary.
    SessionWrites::Ticket enter(const void* payload) {
        Profile route{};
        return claim(payload,route,&writes_);
    }
    static SessionWrites::Producer producer(const void* payload) {
        Profile route{};
        auto ticket=claim(payload,route,nullptr);
        return SessionWrites::Producer(std::move(ticket),route.image,route.steam);
    }
    bool join(const void* caller,const void* waited,const uint8_t* owner,WorldKey key,uint64_t receipt,
              const native::Writer& writer,const void* request,const void* db,const void* context) {
        if (!parent_) return false;
        retire();
        const bool consumed=writes_.close(parent_);
        return consumed && !failed_ && caller==image_+(steam_?0x363e45:0x360b55) && owner==owner_ &&
            writer_==&writer && key==key_ && receipt==receipt_ && waited==group_.object && group(owner)==group_ &&
            writer.emittedFor(key,request,db,context,snapshot_) &&
            !read<uint32_t>(waited,off::ArchiveSessionGroup::pending.offset) &&
            read<uint8_t>(owner,Owner::success.offset)==1 && matchesList(owner);
    }
};
}
