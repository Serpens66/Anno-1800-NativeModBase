#pragma once
#include "enum_sources_api.h"
#include "saved_directory.h"
#include <atomic>

namespace nee {
class SourceRegistration {
public:
    using Log = void (__cdecl *)(const char*);
    explicit SourceRegistration(Log log) : log_(log) {}
    static uint32_t __cdecl Receive(const NmbEvent* event, void* context) noexcept;

    // Provisional, module-owned data. Only inspect between callbacks. A save
    // transaction must confirm publication before using this process mapping.
    const saved::Directory& ProposedProcess() const { return proposed_; }
    const std::vector<registration::Definition>& ProposedActive() const { return active_; }

private:
    friend class WorldDirectory;
    uint64_t revision_{};
    uint32_t limit_{};
    uint32_t confirmed_ = saved::FirstOrdinal;
    bool submitted_{}, archiveTail_{};
    void Collect(const NmbEnumSources& pass,const NmbRegionSources* regions);
    size_t regionConfirmed_{};
    saved::Directory regionProcess_;
    std::vector<registration::Definition> regionActive_;
    Log log_;
    std::atomic_flag collecting_{};
    std::vector<NmbEnumAddition> prefix_;
    saved::Directory proposed_;
    std::vector<registration::Definition> active_;
};
}
