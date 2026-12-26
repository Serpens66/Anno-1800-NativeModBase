#include "source_registration.h"
#include "region_mapping.h"
#include "item_allocation_mapping.h"
#include "free_area_mapping.h"
#include "overlap_mapping.h"
#include "exclusive_mapping.h"
#include "directory_budget.h"
#include <Windows.h>
#include <algorithm>
#include <array>
#include <cstring>
#include <set>

namespace nee {
namespace {
bool ReadSources(const NmbEnumSources& pass, std::vector<registration::Source>& sources) {
    std::vector<wchar_t> path(32768);
    std::set<std::string> owners;
    for (uint32_t i = 0; i < pass.sources; ++i) {
        char owner[saved::MaxOwnerBytes + 1]{};
        path.front() = L'\0';
        if (!pass.source(i, owner, sizeof owner, path.data(), static_cast<uint32_t>(path.size())) ||
            !std::memchr(owner, 0, sizeof owner) || !*owner ||
            !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, owner, -1, nullptr, 0) ||
            !owners.insert(owner).second || std::find(path.begin(), path.end(), L'\0') == path.end())
            return false;
        registration::Source source{owner, path.data()};
        if (!source.root.is_absolute()) return false;
        sources.push_back(std::move(source));
    }
    return true;
}
}

void SourceRegistration::Collect(const NmbEnumSources& pass,const NmbRegionSources* regions,
                                 const NmbAllocationSources* allocations,
                                 const NmbFreeAreaSources* freeAreas,const NmbOverlapSources* overlaps,
                                 const NmbExclusiveSources* exclusives) {
    if (pass.size < sizeof pass || pass.version != NMB_ENUM_SOURCES_VERSION ||
        !pass.source || !pass.entry || !pass.submit || pass.registered < saved::FirstOrdinal ||
        pass.registered > pass.limit || pass.limit > saved::CountLimit ||
        (pass.registered != saved::FirstOrdinal + proposed_.size() && pass.registered != confirmed_)) {
        log_("serp.nativeenumextensions: invalid source API or unexpected table length");
        return;
    }

    const auto sourceMode=exclusives ? exclusives->source_mode : NMB_SOURCE_ALL;
    if (sourceMode && (sourceMode>NMB_SOURCE_SOCKETS_TREES_ITEMS || !regions || !allocations || !freeAreas ||
        regions->regions || (!NmbSourceHasItems(sourceMode) && allocations->allocations) ||
        (!NmbSourceHasTrees(sourceMode) && freeAreas->free_areas))) {
        log_("serp.nativeenumextensions: invalid restricted source prefix");
        return;
    }
    // Publication is atomic across all offered categories. Accept either
    // the complete proposal or the last confirmed tuple, never a mixture.
    auto matches=[&](size_t unique,size_t regional,size_t items,size_t trees,size_t radii,size_t groups) {
        return pass.registered==unique && (regions?regions->regions:0u)==regional &&
               (allocations?allocations->allocations:0u)==items &&
               (freeAreas?freeAreas->free_areas:0u)==trees && (overlaps?overlaps->overlaps:0u)==radii &&
               (exclusives?exclusives->exclusives:0u)==groups;
    };
    if (!matches(saved::FirstOrdinal+proposed_.size(),regionProcess_.size(),
                 allocationProcess_.size(),freeAreaProcess_.size(),overlapProcess_.size(),exclusiveProcess_.size()) &&
        !matches(confirmed_,regionConfirmed_,allocationConfirmed_,freeAreaConfirmed_,overlapConfirmed_,exclusiveConfirmed_)) {
        log_("serp.nativeenumextensions: inconsistent source prefix lengths");
        return;
    }
    // The host dispatches only after verifying its complete physical table.
    // Once it reports a published length, even malformed rows cannot make
    // that suffix eligible for reuse in a later, shorter pass.
    confirmed_ = pass.registered;
    regionConfirmed_=regions?regions->regions:0u;
    allocationConfirmed_=allocations?allocations->allocations:0u;
    overlapConfirmed_=overlaps?overlaps->overlaps:0u;
    freeAreaConfirmed_=freeAreas?freeAreas->free_areas:0u;
    exclusiveConfirmed_=exclusives?exclusives->exclusives:0u;
    std::vector<NmbEnumAddition> table(pass.registered);
    std::array<const char*,saved::FirstOrdinal> reserved{};
    std::set<uint16_t> ids;
    for (uint32_t i = 0; i < pass.registered; ++i) {
        auto& row = table[i];
        if (!pass.entry(i, &row) || !std::memchr(row.name, 0, sizeof row.name) ||
            !registration::Identifier(row.name) || !ids.insert(row.id).second ||
            (i < reserved.size() && row.id >= saved::FirstId) ||
            (!prefix_.empty() && (prefix_[i].id != row.id || std::strcmp(prefix_[i].name, row.name)))) {
            log_("serp.nativeenumextensions: invalid or changed UniqueType prefix");
            return;
        }
        if (i < reserved.size()) reserved[i] = row.name;
    }
    if (table[0].id || std::strcmp(reserved[0], "None") ||
        table[37].id != 64 || std::strcmp(reserved[37], "Mod20")) {
        log_("serp.nativeenumextensions: incompatible stock UniqueType entries");
        return;
    }

    // submit can succeed but publication can still roll back. Only discard
    // the entire unconfirmed tail after validating the exact original prefix.
    const auto committed = pass.registered - saved::FirstOrdinal;
    std::vector<registration::Source> sources;
    if (!ReadSources(pass, sources)) {
        log_("serp.nativeenumextensions: incomplete or ambiguous active source list");
        return;
    }
    std::vector<registration::Definition> known;
    for (size_t i=0;i<committed;++i) known.push_back(proposed_[i].definition);
    using Region=saved::RegionMapping;
    constexpr auto capacity=Region::Width-Region::Names.size();
    saved::Directory prefix;
    if (regions) {
        if (regions->region_version!=1 || regions->regions>capacity ||
            !regions->region_entry || !regions->region_submit) {
            log_("serp.nativeenumextensions: invalid Region source extension");
            return;
        }
        for (uint32_t i=0;i<regions->regions;++i) {
            NmbRegionAddition row{};
            if (!regions->region_entry(i,&row) || !std::memchr(row.owner,0,sizeof row.owner) ||
                !std::memchr(row.name,0,sizeof row.name) || row.ordinal!=8+i || row.id!=12+i) {
                log_("serp.nativeenumextensions: invalid Region prefix");
                return;
            }
            prefix.push_back({{row.owner,"Region",row.name},row.id,row.ordinal,uint64_t{1}<<row.ordinal});
            known.push_back(prefix.back().definition);
        }
    }
    using Allocation=saved::ItemAllocationMapping;
    constexpr auto slots=Allocation::Width-Allocation::Names.size();
    saved::Directory allocationPrefix;
    if (allocations) {
        if (!regions || allocations->allocation_version!=1 || allocations->allocations>slots ||
            !allocations->allocation_entry || !allocations->allocation_submit) {
            log_("serp.nativeenumextensions: invalid ItemAllocation source extension");
            return;
        }
        for (uint32_t i=0;i<allocations->allocations;++i) {
            NmbItemAllocationAddition row{};
            if (!allocations->allocation_entry(i,&row) || !std::memchr(row.owner,0,sizeof row.owner) ||
                !std::memchr(row.name,0,sizeof row.name) || row.ordinal!=Allocation::Names.size()+i ||
                row.id!=Allocation::Ids.back()+1+i) {
                log_("serp.nativeenumextensions: invalid ItemAllocation prefix");
                return;
            }
            allocationPrefix.push_back({{row.owner,"ItemAllocation",row.name},row.id,row.ordinal,
                                        uint64_t{1}<<row.ordinal});
            known.push_back(allocationPrefix.back().definition);
        }
    }
    using FreeArea=saved::FreeAreaMapping;
    constexpr auto treeSlots=FreeArea::Width-FreeArea::Names.size();
    saved::Directory freeAreaPrefix;
    if (freeAreas) {
        if (!allocations || freeAreas->free_area_version!=1 || freeAreas->free_areas>treeSlots ||
            !freeAreas->free_area_entry || !freeAreas->free_area_submit) {
            log_("serp.nativeenumextensions: invalid FreeAreaType source extension");
            return;
        }
        for (uint32_t i=0;i<freeAreas->free_areas;++i) {
            NmbFreeAreaAddition row{};
            if (!freeAreas->free_area_entry(i,&row) || !std::memchr(row.owner,0,sizeof row.owner) ||
                !std::memchr(row.name,0,sizeof row.name) || row.ordinal!=FreeArea::Names.size()+i ||
                row.id!=21u+i) {
                log_("serp.nativeenumextensions: invalid FreeAreaType prefix");
                return;
            }
            // Tree cells store byte ordinals, including ordinals above 63.
            freeAreaPrefix.push_back({{row.owner,"FreeAreaType",row.name},row.id,row.ordinal,0});
            known.push_back(freeAreaPrefix.back().definition);
        }
    }
    if (freeAreaPrefix.size()>freeAreaProcess_.size() ||
        !std::equal(freeAreaPrefix.begin(),freeAreaPrefix.end(),freeAreaProcess_.begin())) {
        log_("serp.nativeenumextensions: changed FreeAreaType prefix");
        return;
    }
    using Overlap=saved::OverlapMapping;
    constexpr auto radiusSlots=Overlap::Width-Overlap::Names.size();
    saved::Directory overlapPrefix;
    if (overlaps) {
        if (!freeAreas || overlaps->overlap_version!=1 || overlaps->overlaps>radiusSlots ||
            !overlaps->overlap_entry || !overlaps->overlap_submit) {
            log_("serp.nativeenumextensions: invalid SocketScopeRadiusOverlapCategory source extension");
            return;
        }
        for (uint32_t i=0;i<overlaps->overlaps;++i) {
            NmbOverlapAddition row{};
            if (!overlaps->overlap_entry(i,&row) || !std::memchr(row.owner,0,sizeof row.owner) ||
                !std::memchr(row.name,0,sizeof row.name) || row.ordinal!=Overlap::Names.size()+i ||
                row.id!=row.ordinal) {
                log_("serp.nativeenumextensions: invalid SocketScopeRadiusOverlapCategory prefix");
                return;
            }
            // The Socket field uses a WORD, independent of the allocation mask.
            overlapPrefix.push_back({{row.owner,"SocketScopeRadiusOverlapCategory",row.name},row.id,row.ordinal,0});
            known.push_back(overlapPrefix.back().definition);
        }
    }
    if (overlapPrefix.size()>overlapProcess_.size() ||
        !std::equal(overlapPrefix.begin(),overlapPrefix.end(),overlapProcess_.begin())) {
        log_("serp.nativeenumextensions: changed SocketScopeRadiusOverlapCategory prefix");
        return;
    }
    using Exclusive=saved::ExclusiveMapping;
    // Mod20 is ordinal 79 but dataset ID 84. The reserved FFFF ID
    // limits the tail before the ordinal space runs out.
    static_assert(Exclusive::Names.size()==80);
    constexpr unsigned firstGroupId=85;
    constexpr unsigned groupSlots=0xffffu-firstGroupId;
    saved::Directory exclusivePrefix;
    if (exclusives) {
        if (!overlaps || exclusives->exclusive_version!=1 || exclusives->exclusives>groupSlots ||
            !exclusives->exclusive_entry || !exclusives->exclusive_submit) {
            log_("serp.nativeenumextensions: invalid SocketExclusiveGroup source extension");
            return;
        }
        for (uint32_t i=0;i<exclusives->exclusives;++i) {
            NmbExclusiveAddition row{};
            if (!exclusives->exclusive_entry(i,&row) || !std::memchr(row.owner,0,sizeof row.owner) ||
                !std::memchr(row.name,0,sizeof row.name) || row.ordinal!=Exclusive::Names.size()+i ||
                row.id!=firstGroupId+i) {
                log_("serp.nativeenumextensions: invalid SocketExclusiveGroup prefix");
                return;
            }
            // The Item field uses a WORD, independent of the allocation mask.
            exclusivePrefix.push_back({{row.owner,"SocketExclusiveGroup",row.name},row.id,row.ordinal,0});
            known.push_back(exclusivePrefix.back().definition);
        }
    }
    if (exclusivePrefix.size()>exclusiveProcess_.size() ||
        !std::equal(exclusivePrefix.begin(),exclusivePrefix.end(),exclusiveProcess_.begin())) {
        log_("serp.nativeenumextensions: changed SocketExclusiveGroup prefix");
        return;
    }
    if (allocationPrefix.size()>allocationProcess_.size() ||
        !std::equal(allocationPrefix.begin(),allocationPrefix.end(),allocationProcess_.begin())) {
        log_("serp.nativeenumextensions: changed ItemAllocation prefix");
        return;
    }
    // A failed host publication may discard its entire tentative tail.
    // Once observed on a later pass or in a world receipt, it is permanent.
    if (prefix.size()>regionProcess_.size() ||
        !std::equal(prefix.begin(),prefix.end(),regionProcess_.begin())) {
        log_("serp.nativeenumextensions: changed Region prefix");
        return;
    }
    if (committed < proposed_.size()) {
        proposed_.resize(committed);
        prefix_.resize(pass.registered);
        active_.clear();
    }
    overlapProcess_.resize(overlapConfirmed_);
    exclusiveProcess_.resize(exclusiveConfirmed_);
    freeAreaProcess_.resize(freeAreaConfirmed_);
    allocationProcess_.resize(allocationConfirmed_);
    regionProcess_.resize(regionConfirmed_);
    const registration::Category categories[]{
        {"UniqueType",reserved,pass.limit-pass.registered},
        {"Region",Region::Names,capacity-prefix.size()},
        {"ItemAllocation",Allocation::Names,slots-allocationPrefix.size()},
        {"FreeAreaType",FreeArea::Names,treeSlots-freeAreaPrefix.size()},
        {"SocketScopeRadiusOverlapCategory",Overlap::Names,radiusSlots-overlapPrefix.size()},
        {"SocketExclusiveGroup",Exclusive::Names,groupSlots-exclusivePrefix.size()}};
    registration::Category sockets[]{categories[0],categories[4],categories[5],categories[3],categories[2]};
    size_t offered=3;
    if (NmbSourceHasTrees(sourceMode)) ++offered;
    if (NmbSourceHasItems(sourceMode)) sockets[offered++]=categories[2];
    auto claims=sourceMode ? registration::CollectCategories(sources,
        {sockets,offered},known)
        : registration::CollectCategories(sources,{categories,exclusives?6u:overlaps?5u:freeAreas?4u:allocations?3u:regions?2u:1u},known);
    for (const auto& message : claims.diagnostics) log_(message.c_str());

    std::vector<registration::Definition> regionActive,allocationActive,freeAreaActive,overlapActive,exclusiveActive;
    for (const auto& claim:claims.active) {
        if (claim.category=="Region") regionActive.push_back(claim);
        if (claim.category=="ItemAllocation") allocationActive.push_back(claim);
        if (claim.category=="SocketScopeRadiusOverlapCategory") overlapActive.push_back(claim);
        if (claim.category=="SocketExclusiveGroup") exclusiveActive.push_back(claim);
        if (claim.category=="FreeAreaType") freeAreaActive.push_back(claim);
    }
    std::erase_if(claims.active,[](const auto& claim){return claim.category!="UniqueType";});
    // A long owner is repeated in every record. Limit the socket additions
    // before allocating process slots, without rejecting unrelated claims.
    if (!exclusiveActive.empty() || !overlapActive.empty()) {
        saved::DirectoryBudget budget(log_);
        budget.Reserve(claims.active);
        budget.Reserve(regionActive);
        budget.Reserve(allocationActive);
        budget.Reserve(freeAreaActive);
        budget.Filter(exclusiveActive);
        budget.Filter(overlapActive);
    }
    Allocation itemNames;
    if (allocations && Allocation::Build({},allocationPrefix,allocationActive,itemNames)!=saved::Status::Ok) {
        log_("serp.nativeenumextensions: ItemAllocation mapping rejected");
        return;
    }
    saved::Directory allocationProcess=itemNames.Process();
    std::vector<NmbItemAllocationAddition> items;
    for (size_t i=allocationPrefix.size();i<allocationProcess.size();++i) {
        const auto& row=allocationProcess[i];
        NmbItemAllocationAddition item{};
        std::memcpy(item.owner,row.definition.modId.c_str(),row.definition.modId.size()+1);
        std::memcpy(item.name,row.definition.name.c_str(),row.definition.name.size()+1);
        item.ordinal=static_cast<uint16_t>(row.ordinal);
        item.id=static_cast<uint16_t>(row.id);
        items.push_back(item);
    }
    FreeArea treeNames;
    if (freeAreas && treeNames.Build({},freeAreaPrefix,freeAreaActive)!=saved::Status::Ok) {
        log_("serp.nativeenumextensions: FreeAreaType mapping rejected");
        return;
    }
    saved::Directory freeAreaProcess=treeNames.Process();
    std::vector<NmbFreeAreaAddition> trees;
    for (size_t i=freeAreaPrefix.size();i<freeAreaProcess.size();++i) {
        const auto& row=freeAreaProcess[i];
        NmbFreeAreaAddition tree{};
        std::memcpy(tree.owner,row.definition.modId.c_str(),row.definition.modId.size()+1);
        std::memcpy(tree.name,row.definition.name.c_str(),row.definition.name.size()+1);
        tree.ordinal=static_cast<uint16_t>(row.ordinal);
        tree.id=static_cast<uint16_t>(row.id);
        trees.push_back(tree);
    }
    Overlap radiusNames;
    if (overlaps && radiusNames.Build({},overlapPrefix,overlapActive)!=saved::Status::Ok) {
        log_("serp.nativeenumextensions: SocketScopeRadiusOverlapCategory mapping rejected");
        return;
    }
    saved::Directory overlapProcess=radiusNames.Process();
    std::vector<NmbOverlapAddition> radii;
    for (size_t i=overlapPrefix.size();i<overlapProcess.size();++i) {
        const auto& row=overlapProcess[i];
        NmbOverlapAddition radius{};
        std::memcpy(radius.owner,row.definition.modId.c_str(),row.definition.modId.size()+1);
        std::memcpy(radius.name,row.definition.name.c_str(),row.definition.name.size()+1);
        radius.ordinal=static_cast<uint16_t>(row.ordinal);
        radius.id=static_cast<uint16_t>(row.id);
        radii.push_back(radius);
    }
    Exclusive groupNames;
    if (exclusives && groupNames.Build({},exclusivePrefix,exclusiveActive)!=saved::Status::Ok) {
        log_("serp.nativeenumextensions: SocketExclusiveGroup mapping rejected");
        return;
    }
    saved::Directory exclusiveProcess=groupNames.Process();
    std::vector<NmbExclusiveAddition> groups;
    for (size_t i=exclusivePrefix.size();i<exclusiveProcess.size();++i) {
        const auto& row=exclusiveProcess[i];
        if (i>=groupSlots || row.id!=firstGroupId+i || row.ordinal!=Exclusive::Names.size()+i) {
            log_("serp.nativeenumextensions: invalid SocketExclusiveGroup assignment");
            return;
        }
        NmbExclusiveAddition group{};
        std::memcpy(group.owner,row.definition.modId.c_str(),row.definition.modId.size()+1);
        std::memcpy(group.name,row.definition.name.c_str(),row.definition.name.size()+1);
        group.ordinal=static_cast<uint16_t>(row.ordinal);
        group.id=static_cast<uint16_t>(row.id);
        groups.push_back(group);
    }
    Region names;
    if (regions && Region::Build({},prefix,regionActive,names)!=saved::Status::Ok) {
        log_("serp.nativeenumextensions: Region mapping rejected");
        return;
    }
    saved::Directory regionProcess=names.Process();
    std::vector<NmbRegionAddition> additions;
    for (size_t i=prefix.size();i<regionProcess.size();++i) {
        const auto& row=regionProcess[i];
        NmbRegionAddition addition{};
        std::memcpy(addition.owner,row.definition.modId.c_str(),row.definition.modId.size()+1);
        std::memcpy(addition.name,row.definition.name.c_str(),row.definition.name.size()+1);
        addition.ordinal=static_cast<uint16_t>(row.ordinal);
        addition.id=static_cast<uint16_t>(row.id);
        additions.push_back(addition);
    }
    saved::Mapping next;
    if (saved::Reconcile({}, proposed_, claims.active, reserved, next) != saved::Status::Ok) {
        log_("serp.nativeenumextensions: UniqueType mapping rejected");
        return;
    }
    // Check the final wire representation before any host submission.
    if (!overlapActive.empty() || !exclusiveActive.empty()) {
        saved::Bytes probe;
        if (saved::EncodeAll(next.Saved(),names.Saved(),reserved,probe,itemNames.Saved(),
                             treeNames.Saved(),radiusNames.Saved(),groupNames.Saved())!=saved::Status::Ok) {
            log_("serp.nativeenumextensions: active enum directory exceeds the new-world record budget");
            return;
        }
    }
    // Complete all allocations before borrowing the host transaction. Even
    // an empty tail matters when a mod has been removed or reactivated.
    saved::Directory process = next.Process();
    for (size_t i = proposed_.size(); i < process.size(); ++i) {
        const auto& entry = process[i];
        NmbEnumAddition addition{};
        std::memcpy(addition.name, entry.definition.name.c_str(), entry.definition.name.size() + 1);
        addition.id = static_cast<uint16_t>(entry.id);
        table.push_back(addition);
    }
    const auto count = static_cast<uint32_t>(table.size() - pass.registered);
    if (regions && !regions->region_submit(additions.empty()?nullptr:additions.data(),
                                           static_cast<uint32_t>(additions.size()))) {
        log_("serp.nativeenumextensions: host rejected Region submission");
        return;
    }
    if (allocations && !allocations->allocation_submit(items.empty()?nullptr:items.data(),
                                                       static_cast<uint32_t>(items.size()))) {
        log_("serp.nativeenumextensions: host rejected ItemAllocation submission");
        return;
    }
    if (freeAreas && !freeAreas->free_area_submit(trees.empty()?nullptr:trees.data(),
                                                 static_cast<uint32_t>(trees.size()))) {
        log_("serp.nativeenumextensions: host rejected FreeAreaType submission");
        return;
    }
    if (overlaps && !overlaps->overlap_submit(radii.empty()?nullptr:radii.data(),
                                                 static_cast<uint32_t>(radii.size()))) {
        log_("serp.nativeenumextensions: host rejected SocketScopeRadiusOverlapCategory submission");
        return;
    }
    if (exclusives && !exclusives->exclusive_submit(groups.empty()?nullptr:groups.data(),
                                                 static_cast<uint32_t>(groups.size()))) {
        log_("serp.nativeenumextensions: host rejected SocketExclusiveGroup submission");
        return;
    }
    if (!pass.submit(count ? table.data() + pass.registered : nullptr, count)) {
        log_("serp.nativeenumextensions: host rejected UniqueType submission");
        return;
    }
    overlapProcess_.swap(overlapProcess);
    overlapActive_.swap(overlapActive);
    exclusiveProcess_.swap(exclusiveProcess);
    exclusiveActive_.swap(exclusiveActive);
    freeAreaProcess_.swap(freeAreaProcess);
    freeAreaActive_.swap(freeAreaActive);
    allocationProcess_.swap(allocationProcess);
    allocationActive_.swap(allocationActive);
    regionProcess_.swap(regionProcess);
    regionActive_.swap(regionActive);
    prefix_.swap(table);
    proposed_.swap(process);
    active_.swap(claims.active);
    limit_ = pass.limit;
    archiveTail_ = false;
    combined_ = allocations!=nullptr;
    freeAreaTrial_ = freeAreas!=nullptr;
    submitted_ = true;
}

uint32_t __cdecl SourceRegistration::Receive(const NmbEvent* event, void* context) noexcept {
    auto* self = static_cast<SourceRegistration*>(context);
    if (!self || !self->log_ || self->collecting_.test_and_set()) return NMB_VOTE_NONE;
    self->submitted_ = false;
    try {
        if (!event || event->size < sizeof(NmbEvent) || !event->sequence ||
            event->sequence <= self->revision_ || !event->capability ||
            std::strcmp(event->capability, NMB_CAP_ENUM_SOURCES) || !event->payload ||
            event->payload_size < sizeof(NmbEnumSources)) {
            self->log_("serp.nativeenumextensions: invalid source event");
        } else {
            self->revision_ = event->sequence;
            NmbEnumSources pass{};
            std::memcpy(&pass, event->payload, sizeof pass);
            if (pass.size==sizeof(NmbExclusiveSources) && event->payload_size==pass.size) {
                NmbExclusiveSources trial{};
                std::memcpy(&trial,event->payload,sizeof trial);
                auto& fourth=trial.fifth.fourth;
                self->Collect(pass,&fourth.combined.regional,&fourth.combined,&fourth,&trial.fifth,&trial);
            } else if (pass.size==sizeof(NmbOverlapSources) && event->payload_size==pass.size) {
                NmbOverlapSources trial{};
                std::memcpy(&trial,event->payload,sizeof trial);
                auto& fourth=trial.fourth;
                self->Collect(pass,&fourth.combined.regional,&fourth.combined,&fourth,&trial);
            } else if (pass.size==sizeof(NmbFreeAreaSources) && event->payload_size==pass.size) {
                NmbFreeAreaSources trial{};
                std::memcpy(&trial,event->payload,sizeof trial);
                self->Collect(pass,&trial.combined.regional,&trial.combined,&trial);
            } else if (pass.size==sizeof(NmbAllocationSources) && event->payload_size==pass.size) {
                NmbAllocationSources combined{};
                std::memcpy(&combined,event->payload,sizeof combined);
                self->Collect(pass,&combined.regional,&combined);
            } else if (pass.size==sizeof(NmbRegionSources) && event->payload_size==pass.size) {
                NmbRegionSources regions{};
                std::memcpy(&regions,event->payload,sizeof regions);
                self->Collect(pass,&regions);
            } else if (pass.size==sizeof pass && event->payload_size==sizeof pass) self->Collect(pass,nullptr);
            else self->log_("serp.nativeenumextensions: malformed extended source event");
        }
    } catch (...) {
        self->log_("serp.nativeenumextensions: source collection failed");
    }
    self->collecting_.clear();
    return NMB_VOTE_NONE;
}
}
