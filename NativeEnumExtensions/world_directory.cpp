#include "world_directory.h"
#include "overlap_mapping.h"
#include "exclusive_mapping.h"
#include "directory_budget.h"
#include "region_menus.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <set>

namespace nee {
namespace {
void ReportMismatch(SourceRegistration::Log log,const char* category,saved::Status status,
                    const saved::Directory& prior,const saved::Directory& process) {
    std::string message="serp.nativeenumextensions: saved directory category=";
    message+=category;
    if (status==saved::Status::OwnerConflict) {
        message+=" reason=owner conflict";
        // A cold start may publish a different owner before the save is known.
        // Include inactive process entries too. The first pair identifies the clash.
        for (const auto& row:prior) {
            const auto key=registration::NameKey(row.definition.name);
            auto it=std::find_if(process.begin(),process.end(),[&](const auto& candidate) {
                return candidate.definition.modId!=row.definition.modId &&
                    registration::NameKey(candidate.definition.name)==key;
            });
            if (it==process.end()) continue;
            auto quote=[](std::string value) {
                for (char& ch:value) if (ch=='"' || static_cast<unsigned char>(ch)<32 || ch==127) ch='?';
                return '"'+value+'"';
            };
            message+=" name="+row.definition.name+" savedOwner="+quote(row.definition.modId)+
                     " processOwner="+quote(it->definition.modId);
            break;
        }
    } else if (status==saved::Status::Full) message+=" reason=table full";
    else if (status==saved::Status::IdExhausted) message+=" reason=ID space exhausted";
    else message+=" reason=invalid mapping";
    log(message.c_str());
}

// These two fields come from assets. A saved-only group never needs
// a runtime slot. Keep conflicting historical owners untouched while
// allowing unrelated new names in the same category to be saved.
template<class Mapping>
bool MergeSocketNames(SourceRegistration::Log log,const char* category,saved::Directory& prior,
                      const saved::Directory& process,const std::vector<saved::Definition>& active) {
    if (active.empty()) return true;
    Mapping mapping;
    auto status=mapping.Build(prior,process,active);
    if (status==saved::Status::OwnerConflict) {
        ReportMismatch(log,category,status,prior,process);
        std::set<std::string> recorded;
        for (const auto& row:prior) recorded.insert(registration::NameKey(row.definition.name));
        std::vector<saved::Definition> additions;
        for (const auto& claim:active)
            if (!recorded.contains(registration::NameKey(claim.name))) additions.push_back(claim);
        if (additions.empty()) return true;
        // Only the saved directory is used. Do not retry the conflict
        // through a different process owner or alter the asset catalog.
        status=mapping.Build(prior,{},additions);
    }
    if (status==saved::Status::Ok) {
        prior=mapping.Saved();
        return true;
    }
    ReportMismatch(log,category,status,prior,process);
    return status==saved::Status::Full || status==saved::Status::IdExhausted;
}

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
template<class Addition,class Mapping,class Freeze>
bool FreezeRoutes(const Mapping& mapping,WorldDirectory::World::Prefix prefix,uint32_t registered,Freeze freeze) {
    constexpr auto first=Mapping::Ids.size();
    constexpr auto capacity=Mapping::Width-first;
    if (registered!=prefix.size) return false;
    if (!prefix.compatible) return freeze(0,nullptr,0,nullptr,0)!=0;
    const auto& saved=mapping.Saved();
    const auto& process=mapping.Process();
    if (process.size()>capacity || process.size()<prefix.size || saved.size()>process.size()) return false;
    std::vector<Addition> table(process.size());
    std::array<NmbEnumRoute,capacity> routes{};
    for (size_t i=0;i<process.size();++i) {
        const auto& row=process[i];
        auto& dst=table[i];
        if (row.id!=Mapping::Ids.back()+1+i || row.ordinal!=first+i || row.definition.modId.size()>=sizeof dst.owner ||
            row.definition.name.size()>=sizeof dst.name) return false;
        dst.id=static_cast<uint16_t>(row.id);
        dst.ordinal=static_cast<uint16_t>(row.ordinal);
        std::memcpy(dst.owner,row.definition.modId.c_str(),row.definition.modId.size()+1);
        std::memcpy(dst.name,row.definition.name.c_str(),row.definition.name.size()+1);
        // Inactive process entries may belong only to a different world.
        auto target=mapping.WriteOrdinal(row.ordinal);
        if (!target) continue;
        if (target->ordinal<first || target->ordinal-first>=saved.size()) return false;
        auto& route=routes[target->ordinal-first];
        if (route.saved_id) return false;
        route={static_cast<uint16_t>(target->id),static_cast<uint16_t>(target->ordinal),
            dst.ordinal,static_cast<uint16_t>(mapping.ReadId(target->id).has_value())};
    }
    for (size_t i=0;i<saved.size();++i) if (routes[i].saved_id!=saved[i].id) return false;
    return freeze(1,table.empty()?nullptr:table.data(),static_cast<uint32_t>(table.size()),
        saved.empty()?nullptr:routes.data(),static_cast<uint32_t>(saved.size()))!=0;
}
bool ValidMenuRequest(const NmbEnumMenu& menu) {
    const auto& pin=menu.target;
    if (pin.index || pin.left || pin.production_chain || pin.building || !menu.submit ||
        menu.wheel>9 || uint64_t{menu.left}+menu.right>NMB_ENUM_RECORD_LIMIT/5) return false;
    if (menu.mode==NMB_MENU_LOOKUP)
        return !menu.defaults && !menu.valid && !menu.wheel && !menu.left && !menu.right;
    return menu.defaults && ((menu.mode==NMB_MENU_DEFAULTS && !menu.valid) ||
                             (menu.mode==NMB_MENU_REPAIR && menu.valid));
}

bool ApplyMenu(const NmbEnumMenu& request,saved::RegionMenu& value,bool exists) {
    if (request.mode==NMB_MENU_LOOKUP) return exists;
    const auto count=request.wheel+request.left+request.right;
    std::vector<NmbMenuButton> batch(count,NmbMenuButton{0,0,2,0});
    if (count && request.defaults(batch.data(),count)!=1) return false;
    std::vector<saved::MenuDefaults::Slot> slots(count);
    for (size_t i=0;i<batch.size();++i) {
        const auto& button=batch[i];
        if (button.reserved || button.production_chain || button.present>1 ||
            (!button.present && button.building)) return false;
        if (button.present) slots[i]=button.building;
    }
    const std::span<const saved::MenuDefaults::Slot> all(slots);
    const saved::MenuDefaults defaults{all.first(request.wheel),all.subspan(request.wheel,request.left),
                                      all.last(request.right)};
    if (!exists) saved::ApplyMenuDefaults(value,defaults);
    else if (request.mode==NMB_MENU_REPAIR) {
        bool failed=false;
        saved::RepairMenu(value,defaults,[&](uint32_t guid) {
            if (failed) return false;
            const auto result=request.valid(guid);
            failed=result!=0 && result!=1;
            return result==1;
        });
        if (failed) return false;
    }
    return true;
}

bool SubmitMenu(const NmbEnumMenu& request,const saved::RegionMenu& value) {
    std::vector<NmbMenuButton> batch;
    batch.reserve(value.buttons.size()+value.left.size()+value.right.size());
    auto append=[&](const auto& buttons) {
        for (const auto& button:buttons)
            batch.push_back({button.building,button.productionChain,1,0});
    };
    append(value.buttons);
    append(value.left);
    append(value.right);
    return request.submit(value.lockPosition,batch.data(),static_cast<uint32_t>(value.left.size()),
                          static_cast<uint32_t>(value.right.size()))==1;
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
        if (event->payload_size!=pass.size) return NMB_VOTE_NONE;
        // An edit failure must never abort an unrelated pending load.
        try {
            if (pass.size==sizeof(NmbEnumMenu)) {
                NmbEnumMenu menu{};
                std::memcpy(&menu,event->payload,sizeof menu);
                self->EditPin(menu.target,nullptr,&menu);
            } else if (pass.size==sizeof(NmbEnumWheel) || pass.size==sizeof(NmbEnumPin)) {
                NmbEnumWheel edit{};
                std::memcpy(&edit,event->payload,pass.size);
                const bool wheel=pass.size==sizeof edit;
                if (!wheel || NmbValidWheelEdit(&edit))
                    self->EditPin(edit.target,wheel?&edit:nullptr,nullptr);
            }
        } catch (...) {}
        return NMB_VOTE_NONE;
    }
    if (self->exchanging_.test_and_set()) return NMB_VOTE_NONE;
    Release guard{self->exchanging_};
    try {
        NmbRegionArchive regional{};
        NmbAllocationArchive combined{};
        NmbFreeAreaArchive fourth{};
        const bool trees=pass.size==sizeof fourth && pass.phase==NMB_ENUM_CONFIRM;
        const bool items=trees || (pass.size==sizeof combined && pass.phase==NMB_ENUM_CONFIRM);
        const bool trial=items || (pass.size==sizeof regional && pass.phase==NMB_ENUM_CONFIRM);
        if (pass.size!=event->payload_size || (!trial && pass.size!=sizeof pass)) {
            self->Abort(pass.generation);
            return NMB_VOTE_NONE;
        }
        if (trial) std::memcpy(&regional,event->payload,sizeof regional);
        if (items) std::memcpy(&combined,event->payload,sizeof combined);
        if (trees) std::memcpy(&fourth,event->payload,sizeof fourth);
        if (!self->Exchange(pass,trial?&regional:nullptr,items?&combined:nullptr,trees?&fourth:nullptr))
            self->Abort(pass.generation);
    } catch (...) { self->Abort(pass.generation); }
    return NMB_VOTE_NONE;
}

bool WorldDirectory::EditPin(const NmbEnumPin& pin,const NmbEnumWheel* wheel,const NmbEnumMenu* menu) {
    const auto& pass=pin.header;
    const auto editor=editor_.load();
    if (!editor || pass.size!=(menu?sizeof *menu:wheel?sizeof *wheel:sizeof pin) ||
        (menu && !ValidMenuRequest(*menu)) || pass.version!=NMB_ENUM_ARCHIVE_VERSION ||
        !pass.generation || !pass.source_sequence || pass.registered || pass.record_version!=1 ||
        !pass.bytes || pass.bytes>NMB_ENUM_RECORD_LIMIT || pass.entry || pass.extend ||
        !pass.copy_record || !pass.freeze || pin.peer>=16 || pin.left>1 || pin.index<0 ||
        pin.reserved || !std::memchr(pin.owner,0,sizeof pin.owner) ||
        !std::memchr(pin.name,0,sizeof pin.name)) return false;
    saved::Bytes input(pass.bytes),output;
    if (!pass.copy_record(input.data(),pass.bytes)) return false;
    std::array<const char*,saved::FirstOrdinal> reserved{};
    for (size_t i=0;i<reserved.size();++i) reserved[i]=editor->reserved[i].c_str();
    if (menu) {
        saved::RegionMenu result;
        auto apply=[&](saved::RegionMenu& value,bool exists) {
            if (editor_.load()!=editor || !ApplyMenu(*menu,value,exists)) return false;
            result=value;
            return true;
        };
        if (!editor->menus.updateNamed(pass.generation,pass.source_sequence,input,reserved,pin.owner,pin.name,
                                       pin.peer,menu->mode!=NMB_MENU_LOOKUP,apply,output) ||
            editor_.load()!=editor || !SubmitMenu(*menu,result)) return false;
    } else {
        saved::PinEdit edit{pin.peer,0,pin.left!=0,pin.index,{pin.building,pin.production_chain}};
        if (wheel) {
            edit.kind=wheel->operation==NMB_WHEEL_BUTTON?saved::MenuAction::Button:saved::MenuAction::Position;
            edit.position=wheel->position;
        }
        if (!editor->menus.editNamed(pass.generation,pass.source_sequence,input,reserved,pin.owner,pin.name,edit,output))
            return false;
    }
    if (editor_.load()!=editor) return false;
    return pass.freeze(output.data(),static_cast<uint32_t>(output.size()),nullptr,0)!=0;
}

bool WorldDirectory::Exchange(const NmbEnumArchive& pass,const NmbRegionArchive* regional,
                              const NmbAllocationArchive* items,
                              const NmbFreeAreaArchive* trees) {
    if (trees && (!items || trees->free_area_version!=1 || !trees->freeze_free_areas ||
        trees->registered_free_areas>saved::FreeAreaMapping::Width-saved::FreeAreaMapping::Names.size())) return false;
    if (items && (!regional || items->allocation_version!=1 || !items->freeze_allocations ||
        items->registered_allocations>21)) return false;
    if (regional && (regional->region_version!=1 || !regional->freeze_regions ||
        regional->registered_regions>24)) return false;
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
    if (!world || world->combined!=bool(items) || world->freeAreaTrial!=bool(trees) || pass.bytes!=world->original.size()) return false;
    Abort(pass.generation); // Process slots survive. The host now owns publication.
    const auto& mapping=world->mapping;
    std::array<NmbEnumRoute,saved::MaxEntries> routes{};
    uint32_t count=0;
    for (const auto& entry:mapping.Saved()) {
        auto process=mapping.FromSavedOrdinal(entry.ordinal);
        if (!process) continue;
        routes[count++]={static_cast<uint16_t>(entry.id),static_cast<uint16_t>(entry.ordinal),
            static_cast<uint16_t>(process->ordinal),static_cast<uint16_t>(mapping.ReadId(entry.id).has_value())};
    }
    if (regional && !FreezeRoutes<NmbRegionAddition>(world->regions,world->regionPrefix,
            regional->registered_regions,regional->freeze_regions)) return false;
    if (items && !FreezeRoutes<NmbItemAllocationAddition>(world->allocations,world->allocationPrefix,
            items->registered_allocations,items->freeze_allocations)) return false;
    if (trees && !FreezeRoutes<NmbFreeAreaAddition>(world->freeAreas,world->freeAreaPrefix,
            trees->registered_free_areas,trees->freeze_free_areas)) return false;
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
    source_.allocationConfirmed_=source_.allocationProcess_.size();
    source_.overlapConfirmed_=source_.overlapProcess_.size();
    source_.exclusiveConfirmed_=source_.exclusiveProcess_.size();
    source_.freeAreaConfirmed_=source_.freeAreaProcess_.size();
    std::array<const char*,saved::FirstOrdinal> reserved{};
    for (size_t i=0; i<reserved.size(); ++i) reserved[i]=source_.prefix_[i].name;
    source_.confirmed_=static_cast<uint32_t>(table.size());
    auto world=std::make_shared<World>();
    world->generation=last_;
    // Carry Region definitions through a save even while live Region
    // consumers remain disabled. Only the private CONFIRM trial receives
    // a projection. Never publish its world-only suffix as process names.
    // ItemAllocation's process prefix is distinct from this world's
    // saved order. Never assign a saved-only name to an active owner.
    saved::Directory prior,regions,allocations,trees;
    std::vector<saved::SavedMenu> menus;
    if (input.status == NMB_SAVE_DATA_PRESENT) {
        auto bytes=static_cast<const uint8_t*>(input.payload);
        world->original.assign(bytes,bytes+input.payload_size);
        if (saved::DecodeWorld(world->original,reserved,prior,regions,menus,&allocations,&trees,
                               &world->overlaps,&world->exclusives)!=saved::Status::Ok) return false;
    }
    auto exclusiveActive=source_.exclusiveActive_;
    auto overlapActive=source_.overlapActive_;
    const bool sockets=!world->exclusives.empty() || !world->overlaps.empty() ||
                       !exclusiveActive.empty() || !overlapActive.empty();
    saved::DirectoryBudget budget(source_.log_,world->original.size(),!menus.empty());
    // Filter a world-local copy. Charge only the accepted rows after each
    // mapping, since a rejected proposal must not reduce the next budget.
    const auto fit=[&](auto active,const saved::Directory& existing) {
        if (sockets) {
            auto remaining=budget;
            remaining.Filter(active,existing);
        }
        return active;
    };
    auto uniqueActive=fit(source_.active_,prior);
    std::vector<saved::Skipped> omissions;
    const auto unique=saved::Reconcile(prior,source_.proposed_,uniqueActive,reserved,world->mapping,&omissions);
    if (unique!=saved::Status::Ok) {
        ReportMismatch(source_.log_,"UniqueType",unique,prior,source_.proposed_);
        return false;
    }
    for (auto& [row,owner]:omissions) {
        for (auto* id:{&row.modId,&owner})
            for (char& ch:*id) if (ch=='"' || static_cast<unsigned char>(ch)<32 || ch==127) ch='?';
        if (!owner.empty())
            source_.log_(("ERROR enum archive category=UniqueType reason=owner conflict name="+row.name+
                " savedOwner=\""+row.modId+"\" processOwner=\""+owner+"\"").c_str());
        else
            source_.log_(("ERROR enum archive ModID=\""+row.modId+"\" category=UniqueType name=\""+row.name+
                          "\" reason=table full, no object translation").c_str());
    }
    if (sockets) budget.ReserveTail(world->mapping.Saved(),prior.size());
    auto regionActive=fit(source_.regionActive_,regions);
    const auto status=saved::RegionMapping::Build(regions,source_.regionProcess_,regionActive,world->regions);
    world->combined=source_.combined_;
    world->regionPrefix={source_.regionProcess_.size(),status==saved::Status::Ok};
    if (status!=saved::Status::Ok) {
        ReportMismatch(source_.log_,"Region",status,regions,source_.regionProcess_);
        // A valid but incompatible Region directory stays intact. Disable
        // edits for this world without losing independent UniqueType routes.
        if ((status!=saved::Status::OwnerConflict && status!=saved::Status::Full &&
             status!=saved::Status::IdExhausted) ||
            saved::RegionMapping::Build(regions,{},{},world->regions)!=saved::Status::Ok) return false;
        source_.log_("serp.nativeenumextensions: incompatible Region registrations, preserving saved regions without edits");
    }
    if (sockets) budget.ReserveTail(world->regions.Saved(),regions.size());
    auto allocationActive=fit(source_.allocationActive_,allocations);
    auto allocationStatus=saved::ItemAllocationMapping::Build(allocations,source_.allocationProcess_,
                                                              allocationActive,world->allocations);
    world->allocationPrefix={source_.allocationProcess_.size(),allocationStatus==saved::Status::Ok};
    if (allocationStatus!=saved::Status::Ok) {
        ReportMismatch(source_.log_,"ItemAllocation",allocationStatus,allocations,source_.allocationProcess_);
        // The private trial has no gameplay routes. Preserve the existing
        // directory without accepting an incompatible set of additions.
        if ((allocationStatus!=saved::Status::OwnerConflict && allocationStatus!=saved::Status::Full &&
             allocationStatus!=saved::Status::IdExhausted) ||
            saved::ItemAllocationMapping::Build(allocations,{},{},world->allocations)!=saved::Status::Ok) return false;
    }
    if (sockets) budget.ReserveTail(world->allocations.Saved(),allocations.size());
    auto freeAreaActive=fit(source_.freeAreaActive_,trees);
    world->freeAreaTrial=source_.freeAreaTrial_;
    const auto treeStatus=world->freeAreas.Build(trees,source_.freeAreaProcess_,freeAreaActive);
    world->freeAreaPrefix={source_.freeAreaProcess_.size(),treeStatus==saved::Status::Ok};
    if (treeStatus!=saved::Status::Ok) {
        ReportMismatch(source_.log_,"FreeAreaType",treeStatus,trees,source_.freeAreaProcess_);
        // As with the allocation trial, an incompatible world keeps its original
        // directory without publishing any translation for this category.
        if ((treeStatus!=saved::Status::OwnerConflict && treeStatus!=saved::Status::Full &&
             treeStatus!=saved::Status::IdExhausted) ||
            world->freeAreas.Build(trees,{},{})!=saved::Status::Ok) return false;
    }
    if (sockets) {
        budget.ReserveTail(world->freeAreas.Saved(),trees.size());
        budget.Filter(exclusiveActive,world->exclusives);
        budget.Filter(overlapActive,world->overlaps);
        if (!MergeSocketNames<saved::OverlapMapping>(source_.log_,"SocketScopeRadiusOverlapCategory",
                world->overlaps,source_.overlapProcess_,overlapActive) ||
            !MergeSocketNames<saved::ExclusiveMapping>(source_.log_,"SocketExclusiveGroup",
                world->exclusives,source_.exclusiveProcess_,exclusiveActive)) return false;
    }
    // The first tree or allocation switches the legacy directory version.
    // Preserve decoded menus even if no socket additions survived the merge.
    if (!menus.empty() && world->overlaps.empty() && world->exclusives.empty()) {
        if (trees.empty() && !world->freeAreas.Saved().empty() &&
            !saved::LegacyMenusFit(menus,!world->allocations.Saved().empty(),true)) {
            budget.RejectAdditions(freeAreaActive);
            if (world->freeAreas.Build(trees,source_.freeAreaProcess_,freeAreaActive)!=saved::Status::Ok) return false;
        }
        if (allocations.empty() && !world->allocations.Saved().empty() &&
            !saved::LegacyMenusFit(menus,true,!world->freeAreas.Saved().empty())) {
            budget.RejectAdditions(allocationActive);
            if (saved::ItemAllocationMapping::Build(allocations,source_.allocationProcess_,
                                                    allocationActive,world->allocations)!=saved::Status::Ok) return false;
        }
    }
    if (saved::EncodeWorld(world->mapping.Saved(),world->regions.Saved(),menus,reserved,world->encoded,world->allocations.Saved(),
                           world->freeAreas.Saved(),world->overlaps,world->exclusives)!=saved::Status::Ok)
        return false;
    // The first visit must be able to seed a row even in a world without any menus.
    if (status==saved::Status::Ok && !world->regions.Saved().empty()) {
        auto editor=std::make_shared<Editor>(last_,receipt,world->regions,world->mapping.Saved(),world->allocations.Saved(),
                           world->freeAreas.Saved(),world->overlaps,world->exclusives);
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
