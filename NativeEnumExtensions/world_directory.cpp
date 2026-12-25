#include "world_directory.h"
#include "region_menus.h"
#include <algorithm>
#include <array>
#include <cstring>

namespace nee {
namespace {
bool Valid(const NmbSaveDataRecord& record) {
    if (record.size < sizeof record || !record.world_generation) return false;
    if (record.status == NMB_SAVE_DATA_MISSING)
        return !record.payload_version && !record.payload && !record.payload_size;
    return record.status == NMB_SAVE_DATA_PRESENT && record.payload_version == 1 &&
        record.payload && record.payload_size && record.payload_size <= NMB_SAVE_DATA_MAX_MODULE_BYTES;
}
bool Matches(const NmbSaveDataRecord& record, const WorldDirectory::Lease& world) {
    return world && Valid(record) && record.world_generation == world->generation &&
        record.payload_size == world->original.size() && (!record.payload_size ||
        !std::memcmp(record.payload,world->original.data(),record.payload_size));
}
bool Same(std::span<const NmbEnumAddition> table, std::span<const NmbEnumAddition> expected) {
    return table.size() == expected.size() &&
        std::equal(table.begin(),table.end(),expected.begin(),[](const auto& a,const auto& b) {
            return a.id == b.id && !std::strncmp(a.name,b.name,sizeof a.name);
        });
}
struct Release {
    std::atomic_flag& flag;
    ~Release() { flag.clear(); }
};
}

uint32_t __cdecl WorldDirectory::Receive(const NmbEvent* event,void* context) noexcept {
    auto* self=static_cast<WorldDirectory*>(context);
    if (!self || !event || event->size<sizeof *event || !event->capability ||
        std::strcmp(event->capability,NMB_CAP_ENUM_ARCHIVE) || !event->payload ||
        event->payload_size<sizeof(NmbEnumArchive)) return NMB_VOTE_NONE;
    NmbEnumArchive pass{};
    std::memcpy(&pass,event->payload,sizeof pass);
    if (pass.phase==NMB_ENUM_PIN) {
        if (event->payload_size!=sizeof(NmbEnumPin)) return NMB_VOTE_NONE;
        NmbEnumPin pin{};
        std::memcpy(&pin,event->payload,sizeof pin);
        // An edit failure must never abort an unrelated pending load.
        try { self->EditPin(pin); } catch (...) {}
        return NMB_VOTE_NONE;
    }
    if (self->exchanging_.test_and_set()) return NMB_VOTE_NONE;
    Release guard{self->exchanging_};
    try {
        if (!self->Exchange(pass)) self->Abort(pass.generation);
    } catch (...) { self->Abort(pass.generation); }
    return NMB_VOTE_NONE;
}

bool WorldDirectory::EditPin(const NmbEnumPin& pin) {
    const auto& pass=pin.header;
    const auto editor=editor_.load();
    if (!editor || pass.size!=sizeof pin || pass.version!=NMB_ENUM_ARCHIVE_VERSION ||
        !pass.generation || !pass.source_sequence || pass.registered || pass.record_version!=1 ||
        !pass.bytes || pass.bytes>NMB_ENUM_RECORD_LIMIT || pass.entry || pass.extend ||
        !pass.copy_record || !pass.freeze || pin.peer>=16 || pin.left>1 || pin.index<0 ||
        pin.reserved || !std::memchr(pin.owner,0,sizeof pin.owner) ||
        !std::memchr(pin.name,0,sizeof pin.name)) return false;
    saved::Bytes input(pass.bytes),output;
    if (!pass.copy_record(input.data(),pass.bytes)) return false;
    std::array<const char*,saved::FirstOrdinal> reserved{};
    for (size_t i=0;i<reserved.size();++i) reserved[i]=editor->reserved[i].c_str();
    if (!editor->menus.editNamed(pass.generation,pass.source_sequence,input,reserved,pin.owner,pin.name,
        {pin.peer,0,pin.left!=0,pin.index,{pin.building,pin.production_chain}},output) ||
        editor_.load()!=editor) return false;
    return pass.freeze(output.data(),static_cast<uint32_t>(output.size()),nullptr,0)!=0;
}

bool WorldDirectory::Exchange(const NmbEnumArchive& pass) {
    if (pass.size<sizeof pass || pass.version!=NMB_ENUM_ARCHIVE_VERSION || !pass.generation ||
        !pass.source_sequence || !pass.entry || pass.registered<saved::FirstOrdinal ||
        pass.registered>saved::CountLimit || pass.bytes>NMB_ENUM_RECORD_LIMIT ||
        (pass.bytes ? pass.record_version!=1 : pass.record_version!=0)) return false;
    std::vector<NmbEnumAddition> table(pass.registered);
    for (uint32_t i=0;i<pass.registered;++i)
        if (!pass.entry(i,&table[i])) return false;
    if (pass.phase==NMB_ENUM_STAGE) {
        if (!pass.extend || !pass.copy_record || pass.freeze) return false;
        saved::Bytes bytes(pass.bytes);
        if (!pass.copy_record(bytes.empty()?nullptr:bytes.data(),pass.bytes)) return false;
        NmbSaveDataRecord input{sizeof input,static_cast<uint32_t>(pass.bytes ? NMB_SAVE_DATA_PRESENT : NMB_SAVE_DATA_MISSING),
            pass.generation,pass.record_version,pass.bytes,bytes.empty()?nullptr:bytes.data(),0};
        if (!Stage(input,table,pass.source_sequence)) return false;
        auto tail=Tail(pass.generation);
        if (tail.empty()) return pass.extend(nullptr,0)!=0;
        // Publication can outlive a canceled confirmation. Retain the proposed
        // suffix before returning to the host, just like an active-source pass.
        auto prefix=pending_.expected;
        auto process=pending_.process;
        if (source_.collecting_.test_and_set()) return false;
        Release guard{source_.collecting_};
        if (!source_.submitted_ || source_.revision_!=pass.source_sequence ||
            !pass.extend(tail.data(),static_cast<uint32_t>(tail.size()))) return false;
        source_.prefix_.swap(prefix);
        source_.proposed_.swap(process);
        source_.archiveTail_=true;
        return true;
    }
    if (pass.phase!=NMB_ENUM_CONFIRM || !pass.freeze || pass.extend || pass.copy_record) return false;
    auto world=Confirm(pass.generation,table,pass.source_sequence);
    if (!world || pass.bytes!=world->original.size()) return false;
    Abort(pass.generation); // Process slots survive. The host now owns publication.
    const auto& mapping=world->mapping;
    std::array<NmbEnumRoute,saved::MaxEntries> routes{};
    uint32_t count=0;
    for (const auto& entry:mapping.Saved()) {
        auto process=mapping.FromSavedOrdinal(entry.ordinal);
        if (!process) return false;
        routes[count++]={static_cast<uint16_t>(entry.id),static_cast<uint16_t>(entry.ordinal),
            static_cast<uint16_t>(process->ordinal),static_cast<uint16_t>(mapping.ReadId(entry.id).has_value())};
    }
    const bool omit=world->omit();
    if (!pass.freeze(omit?nullptr:world->encoded.data(),
        omit?0u:static_cast<uint32_t>(world->encoded.size()),count?routes.data():nullptr,count)) return false;
    editor_.store(world->editor);
    return true;
}

bool WorldDirectory::Stage(const NmbSaveDataRecord& input, std::span<const NmbEnumAddition> table,uint64_t receipt) {
    if (input.size < sizeof input || !input.world_generation || input.world_generation <= last_) return false;
    last_ = input.world_generation;
    editor_.store(nullptr);
    pending_ = {};
    if (!Valid(input) || input.snapshot_id || source_.collecting_.test_and_set()) return false;
    Release guard{source_.collecting_};
    if (!receipt || !source_.submitted_ || receipt!=source_.revision_ ||
        source_.prefix_.size()!=saved::FirstOrdinal+source_.proposed_.size() ||
        (table.size()!=source_.prefix_.size() && (!source_.archiveTail_ || table.size()!=source_.confirmed_)) ||
        table.size()>source_.prefix_.size() || table.size()<saved::FirstOrdinal ||
        !Same(table,std::span<const NmbEnumAddition>(source_.prefix_).first(table.size()))) return false;
    // A verified source receipt already covers active entries. Only a
    // tentative archive suffix can be discarded after a physical rollback.
    if (table.size()!=source_.prefix_.size()) {
        source_.prefix_.resize(table.size());
        source_.proposed_.resize(table.size()-saved::FirstOrdinal);
    }
    source_.archiveTail_=false;
    source_.regionConfirmed_=source_.regionProcess_.size();
    std::array<const char*,saved::FirstOrdinal> reserved{};
    for (size_t i=0; i<reserved.size(); ++i) reserved[i]=source_.prefix_[i].name;
    source_.confirmed_=static_cast<uint32_t>(table.size());
    auto world=std::make_shared<World>();
    world->generation=last_;
    // Carry Region definitions through a save even while live Region
    // consumers remain disabled. Only UniqueType can publish host routes.
    saved::Directory prior,regions;
    std::vector<saved::SavedMenu> menus;
    if (input.status == NMB_SAVE_DATA_PRESENT) {
        auto bytes=static_cast<const uint8_t*>(input.payload);
        world->original.assign(bytes,bytes+input.payload_size);
        if (saved::DecodeWorld(world->original,reserved,prior,regions,menus)!=saved::Status::Ok) return false;
    }
    const auto status=saved::RegionMapping::Build(regions,source_.regionProcess_,source_.regionActive_,world->regions);
    if (status!=saved::Status::Ok) {
        // A valid but incompatible Region directory stays intact. Disable
        // edits for this world without losing independent UniqueType routes.
        if ((status!=saved::Status::OwnerConflict && status!=saved::Status::Full &&
             status!=saved::Status::IdExhausted) ||
            saved::RegionMapping::Build(regions,{},{},world->regions)!=saved::Status::Ok) return false;
        source_.log_("serp.nativeenumextensions: incompatible Region registrations, preserving saved regions without edits");
    }
    if (saved::Reconcile(prior,source_.proposed_,source_.active_,reserved,world->mapping)!=saved::Status::Ok ||
        saved::EncodeWorld(world->mapping.Saved(),world->regions.Saved(),menus,reserved,world->encoded)!=saved::Status::Ok)
        return false;
    if (!menus.empty() && status==saved::Status::Ok) {
        auto editor=std::make_shared<Editor>(last_,receipt,world->regions,world->mapping.Saved());
        for (size_t i=0;i<reserved.size();++i) editor->reserved[i]=reserved[i];
        world->editor=std::move(editor);
    }
    Pending next;
    next.revision=source_.revision_;
    next.first=table.size();
    next.expected=source_.prefix_;
    next.process=world->mapping.Process();
    if (saved::FirstOrdinal+next.process.size()>source_.limit_) return false;
    for (size_t i=source_.proposed_.size(); i<next.process.size(); ++i) {
        const auto& row=next.process[i];
        NmbEnumAddition addition{};
        addition.id=static_cast<uint16_t>(row.id);
        std::memcpy(addition.name,row.definition.name.c_str(),row.definition.name.size()+1);
        next.expected.push_back(addition);
    }
    next.world=std::move(world);
    pending_=std::move(next);
    return true;
}

std::span<const NmbEnumAddition> WorldDirectory::Tail(uint64_t generation) const {
    if (!pending_.world || pending_.world->generation!=generation || pending_.confirmed) return {};
    return std::span<const NmbEnumAddition>(pending_.expected).subspan(pending_.first);
}

WorldDirectory::Lease WorldDirectory::Confirm(uint64_t generation,std::span<const NmbEnumAddition> published,uint64_t receipt) {
    if (!pending_.world || pending_.world->generation!=generation || pending_.confirmed) return {};
    if (source_.collecting_.test_and_set()) { pending_={}; return {}; }
    Release guard{source_.collecting_};
    if (!source_.submitted_ || receipt!=pending_.revision || source_.revision_!=pending_.revision || !Same(published,pending_.expected)) {
        pending_={};
        return {};
    }
    // A canceled world must not recycle a process slot the host already exposed.
    source_.confirmed_=static_cast<uint32_t>(pending_.expected.size());
    source_.archiveTail_=false;
    source_.prefix_.swap(pending_.expected);
    source_.proposed_.swap(pending_.process);
    pending_.confirmed=true;
    return pending_.world;
}

void WorldDirectory::Abort(uint64_t generation) {
    if (pending_.world && pending_.world->generation==generation) pending_={};
}
bool WorldDirectory::Commit(const NmbSaveDataRecord& loaded,uint64_t receipt) {
    if (loaded.size<sizeof loaded || !pending_.world || loaded.world_generation!=pending_.world->generation)
        return false;
    if (active_ || !pending_.confirmed || loaded.snapshot_id || !Matches(loaded,pending_.world) ||
        source_.collecting_.test_and_set()) {
        pending_={};
        return false;
    }
    Release guard{source_.collecting_};
    if (source_.submitted_ && receipt==pending_.revision && source_.revision_==pending_.revision)
        active_=std::move(pending_.world);
    pending_={};
    return bool(active_);
}
void WorldDirectory::Retire(uint64_t generation) {
    if (Active(generation)) active_.reset();
}
WorldDirectory::Lease WorldDirectory::Active(uint64_t generation) const {
    return active_ && active_->generation==generation ? active_ : Lease{};
}
bool WorldDirectory::Frozen(const NmbSaveDataRecord& record) const {
    if (!Valid(record) || !record.snapshot_id) return false;
    auto world=Active(record.world_generation);
    if (!world) return false;
    if (world->omit())
        return record.status==NMB_SAVE_DATA_MISSING;
    return record.payload_size==world->encoded.size() &&
        !std::memcmp(record.payload,world->encoded.data(),record.payload_size);
}
uint32_t __cdecl WorldDirectory::Capture(const NmbSaveDataRecord* view,void* out,uint32_t capacity,
                                        uint32_t* length,uint32_t* version,void* user) noexcept {
    if (!view || !user || view->size<sizeof *view || !view->snapshot_id || !out || !length || !version)
        return NMB_SAVE_DATA_KEEP;
    auto world=static_cast<WorldDirectory*>(user)->Active(view->world_generation);
    if (!Matches(*view,world) || world->encoded.size()>capacity || world->encoded==world->original ||
        world->omit()) return NMB_SAVE_DATA_KEEP;
    std::memcpy(out,world->encoded.data(),world->encoded.size());
    *length=static_cast<uint32_t>(world->encoded.size());
    *version=1;
    return NMB_SAVE_DATA_REPLACE;
}
}
