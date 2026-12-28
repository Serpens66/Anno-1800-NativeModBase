#pragma once
#include "save_data_meta_archive.h"
#include "save_data_provider.h"
#include <utility>

namespace nmb::save_data::native {
// These are comparison keys for one synchronous invocation only. The caller
// must establish the live manager, SP generation and allowed return sites.
// A matching pair alone does not establish a successful load.
struct Pair {
    const void* object{};
    const void* control{};
    explicit operator bool() const noexcept { return object && control; }
    bool operator==(const Pair&) const = default;
};
inline Pair RequestPair(const void* pair) noexcept {
    if (!pair) return {};
    return {read<void*>(pair,off::ArchivePair::data.offset),read<void*>(pair,off::ArchivePair::control.offset)};
}
inline Pair Selected(const void* loader) noexcept {
    if (!loader) return {};
    return {read<void*>(loader,off::MetaGameLoader::selected.offset),
            read<void*>(loader,off::MetaGameLoader::selectedControl.offset)};
}
struct WorldKey {
    uint64_t generation{};
    const void *loader{}, *manager{};
    Pair selected{};
    bool operator==(const WorldKey&) const = default;
};

// Create once for the concrete request on the provider owner thread.
// Keep with the live request until its one writer invocation. The native
// owner must pin both identities until consumption or cancellation.
class Admission {
    const WorldKey owner_;
    const Pair request_;
    SaveRequest ticket_;
    bool attempted_{};
    std::shared_ptr<const Snapshot> frozen_;
public:
    Admission(Provider& provider,WorldKey owner,const void* request) noexcept
        : owner_(owner),request_(RequestPair(request)),ticket_(provider.admit_save()) {}
    bool freeze(Provider& provider) noexcept {
        if (std::exchange(attempted_,true) || !request_ || !ticket_.belongs_to(owner_.generation) ||
            !owner_.manager || !owner_.selected || Selected(owner_.loader)!=owner_.selected) return false;
        auto value=provider.before_jobs(ticket_);
        if (!value || value->generation!=owner_.generation) return false;
        frozen_=std::move(value);
        return true;
    }
    std::shared_ptr<const Snapshot> consume(WorldKey now,Pair request) noexcept {
        auto result=std::move(frozen_);
        return now==owner_ && request==request_ ? std::move(result) : nullptr;
    }
};

// Construct at entry to A8A060 / A8DA00. The request pair is released by
// that function. Only compare inside its synchronous +A8 manager callback.
class Writer {
    const WorldKey owner_;
    const Pair request_;
    const std::shared_ptr<const Snapshot> snapshot_;
    Pair archive_{};
    const void* context_{};
    enum class State { Rejected, Ready, Inside, Appending, Done };
    State state_=State::Rejected;

    bool matches(WorldKey now,const void* request,const void* db,const void* context) const noexcept {
        return owner_==now && Selected(now.loader)==owner_.selected &&
            RequestPair(request)==request_ && db && context &&
            read<uint32_t>(context,off::SaveContext::mode.offset)==11 &&
            !read<uint8_t>(db,off::FileDb::reading.offset) &&
            !read<uint8_t>(request_.object,off::SaveRequest::ready.offset);
    }
    Pair slot() const noexcept {
        return {read<void*>(request_.object,off::SaveRequest::dataArchive.offset),
                read<void*>(request_.object,off::SaveRequest::dataArchiveControl.offset)};
    }
    void validate(bool allowMissing=false) noexcept {
        const auto& owner=owner_;
        if (owner.generation && owner.loader && owner.manager && owner.selected &&
            Selected(owner.loader)==owner.selected && request_ && snapshot_ && snapshot_->id &&
            snapshot_->generation==owner.generation && !snapshot_->budget_rejected &&
            ((snapshot_->field==FieldStatus::Present && !snapshot_->bytes.empty() &&
              snapshot_->bytes.size()<=MaxEnvelopeBytes) ||
             (allowMissing && snapshot_->field==FieldStatus::Missing && snapshot_->bytes.empty())) &&
            !read<uint8_t>(request_.object,off::SaveRequest::ready.offset))
            state_=State::Ready;
    }
public:
    Writer(WorldKey owner,const void* request,Admission& admission) noexcept
        : owner_(owner),request_(RequestPair(request)),snapshot_(admission.consume(owner,request_)) { validate(); }
    // A generation-constant directory requires no owner-thread capture.
    // Bind this invocation to the concrete pair before the original takes it.
    enum class Policy { RequireField, AllowMissing };
    Writer(WorldKey owner,const void* request,Pair expected,std::shared_ptr<const Snapshot> immutable,
           Policy policy=Policy::RequireField) noexcept
        : owner_(owner),request_(RequestPair(request)),snapshot_(std::move(immutable)) {
        if (request_==expected) validate(policy==Policy::AllowMissing);
    }
    Writer(const Writer&)=delete;
    Writer& operator=(const Writer&)=delete;
    bool enter(WorldKey now,const void* request,const void* db,const void* context) noexcept {
        const auto previous=std::exchange(state_,State::Rejected);
        if (previous!=State::Ready || !matches(now,request,db,context)) return false;
        archive_=slot();
        if (!archive_ || archive_.object!=db) return false;
        context_=context;
        state_=State::Inside;
        return true;
    }
    // Must run before calling the original manager, even for an empty session.
    bool writeBeforeChildren(WorldKey now,const void* request,void* db,const void* context,Lookup lookup,BlobWriter write) {
        const auto previous=std::exchange(state_,State::Rejected);
        if (previous!=State::Inside || context!=context_ || !matches(now,request,db,context) ||
            db!=archive_.object || slot()!=archive_) return false;
        state_=State::Appending;
        // Fixed Region IDs need a qualified session batch even when
        // there are no host records. Leave both dictionaries untouched.
        const bool ok=snapshot_->field==FieldStatus::Missing ? InitialManager(db,lookup) :
            AppendMeta(db,lookup,write,snapshot_->bytes);
        if (!ok || state_!=State::Appending) {
            state_=State::Rejected;
            return false;
        }
        state_=State::Done;
        return true;
    }
    bool completed() const noexcept { return state_==State::Done; }
    // Only on the manager thread, while all original arguments are live.
    // A generation can have multiple menu revisions. Bind the exact snapshot.
    bool emittedFor(WorldKey now,const void* request,const void* db,const void* context,
                    const std::shared_ptr<const Snapshot>& snapshot) const noexcept {
        return completed() && snapshot==snapshot_ && context_==context && archive_.object==db &&
            matches(now,request,db,context) && slot()==archive_;
    }
};
} // namespace nmb::save_data::native
