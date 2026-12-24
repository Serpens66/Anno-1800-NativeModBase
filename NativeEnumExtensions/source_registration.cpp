#include "source_registration.h"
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

void SourceRegistration::Collect(const NmbEnumSources& pass) {
    if (pass.size < sizeof pass || pass.version != NMB_ENUM_SOURCES_VERSION ||
        !pass.source || !pass.entry || !pass.submit || pass.registered < saved::FirstOrdinal ||
        pass.registered > pass.limit || pass.limit > saved::CountLimit ||
        pass.registered != saved::FirstOrdinal + proposed_.size()) {
        log_("serp.nativeenumextensions: invalid source API or unexpected table length");
        return;
    }

    // Only the host knows the original image. Check the fixed API contract
    // and require every previously submitted name and ID to remain in place.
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

    std::vector<registration::Source> sources;
    if (!ReadSources(pass, sources)) {
        log_("serp.nativeenumextensions: incomplete or ambiguous active source list");
        return;
    }
    std::vector<registration::Definition> known;
    for (const auto& entry : proposed_) known.push_back(entry.definition);
    auto claims = registration::Collect(sources, reserved, known, pass.limit - pass.registered);
    for (const auto& message : claims.diagnostics) log_(message.c_str());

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
    if (!pass.submit(count ? table.data() + pass.registered : nullptr, count)) {
        log_("serp.nativeenumextensions: host rejected UniqueType submission");
        return;
    }
    prefix_.swap(table);
    proposed_.swap(process);
    active_.swap(claims.active);
}

uint32_t __cdecl SourceRegistration::Receive(const NmbEvent* event, void* context) noexcept {
    auto* self = static_cast<SourceRegistration*>(context);
    if (!self || !self->log_ || self->collecting_.test_and_set()) return NMB_VOTE_NONE;
    try {
        if (!event || event->size < sizeof(NmbEvent) || !event->capability ||
            std::strcmp(event->capability, NMB_CAP_ENUM_SOURCES) || !event->payload ||
            event->payload_size < sizeof(NmbEnumSources)) {
            self->log_("serp.nativeenumextensions: invalid source event");
        } else {
            NmbEnumSources pass{};
            std::memcpy(&pass, event->payload, sizeof pass);
            self->Collect(pass);
        }
    } catch (...) {
        self->log_("serp.nativeenumextensions: source collection failed");
    }
    self->collecting_.clear();
    return NMB_VOTE_NONE;
}
}
