#include "source_registration.h"
#include "region_mapping.h"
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

void SourceRegistration::Collect(const NmbEnumSources& pass,const NmbRegionSources* regions) {
    if (pass.size < sizeof pass || pass.version != NMB_ENUM_SOURCES_VERSION ||
        !pass.source || !pass.entry || !pass.submit || pass.registered < saved::FirstOrdinal ||
        pass.registered > pass.limit || pass.limit > saved::CountLimit ||
        (pass.registered != saved::FirstOrdinal + proposed_.size() && pass.registered != confirmed_)) {
        log_("serp.nativeenumextensions: invalid source API or unexpected table length");
        return;
    }

    // The host dispatches only after verifying its complete physical table.
    // Once it reports a published length, even malformed rows cannot make
    // that suffix eligible for reuse in a later, shorter pass.
    confirmed_ = pass.registered;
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
        table[38].id != 65 || std::strcmp(reserved[38], "Mod21") ||
        table[39].id != 66 || std::strcmp(reserved[39], "Mod22")) {
        log_("serp.nativeenumextensions: incompatible fixed UniqueType entries");
        return;
    }

    // submit can succeed but publication can still roll back. Only discard
    // the entire unconfirmed tail after validating the exact original prefix.
    const auto committed = pass.registered - saved::FirstOrdinal;
    if (committed < proposed_.size()) {
        proposed_.resize(committed);
        prefix_.resize(pass.registered);
        active_.clear();
    }
    std::vector<registration::Source> sources;
    if (!ReadSources(pass, sources)) {
        log_("serp.nativeenumextensions: incomplete or ambiguous active source list");
        return;
    }
    std::vector<registration::Definition> known;
    for (const auto& entry : proposed_) known.push_back(entry.definition);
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
            prefix.push_back({{row.owner,"Region",row.name},row.id,row.ordinal,uint32_t{1}<<row.ordinal});
            known.push_back(prefix.back().definition);
        }
    }
    // A failed host publication may discard its entire tentative tail.
    // Once observed on a later pass or in a world receipt, it is permanent.
    if ((prefix.size()!=regionProcess_.size() && prefix.size()!=regionConfirmed_) ||
        prefix.size()>regionProcess_.size() ||
        !std::equal(prefix.begin(),prefix.end(),regionProcess_.begin())) {
        log_("serp.nativeenumextensions: changed Region prefix");
        return;
    }
    regionConfirmed_=prefix.size();
    regionProcess_.resize(regionConfirmed_);
    const registration::Category categories[]{
        {"UniqueType",reserved,pass.limit-pass.registered},
        {"Region",Region::Names,capacity-prefix.size()}};
    auto claims=registration::CollectCategories(sources,{categories,regions?2u:1u},known);
    for (const auto& message : claims.diagnostics) log_(message.c_str());

    std::vector<registration::Definition> regionActive;
    for (const auto& claim:claims.active)
        if (claim.category=="Region") regionActive.push_back(claim);
    std::erase_if(claims.active,[](const auto& claim){return claim.category=="Region";});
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
    if (!pass.submit(count ? table.data() + pass.registered : nullptr, count)) {
        log_("serp.nativeenumextensions: host rejected UniqueType submission");
        return;
    }
    regionProcess_.swap(regionProcess);
    regionActive_.swap(regionActive);
    prefix_.swap(table);
    proposed_.swap(process);
    active_.swap(claims.active);
    limit_ = pass.limit;
    archiveTail_ = false;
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
            if (pass.size==sizeof(NmbRegionSources) && event->payload_size==pass.size) {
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
