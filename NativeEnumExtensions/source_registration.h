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
    bool submitted_{}, archiveTail_{}, combined_{};
    void Collect(const NmbEnumSources& pass,const NmbRegionSources* regions,
                 const NmbAllocationSources* allocations=nullptr,
                 const NmbFreeAreaSources* freeAreas=nullptr,
                 const NmbOverlapSources* overlaps=nullptr,
                 const NmbExclusiveSources* exclusives=nullptr);
    size_t regionConfirmed_{};
    saved::Directory regionProcess_;
    std::vector<registration::Definition> regionActive_;
    size_t allocationConfirmed_{};
    saved::Directory allocationProcess_;
    std::vector<registration::Definition> allocationActive_;
    size_t freeAreaConfirmed_{};
    saved::Directory freeAreaProcess_;
    std::vector<registration::Definition> freeAreaActive_;
    bool freeAreaTrial_{};
    size_t overlapConfirmed_{};
    saved::Directory overlapProcess_;
    std::vector<registration::Definition> overlapActive_;
    size_t exclusiveConfirmed_{};
    saved::Directory exclusiveProcess_;
    std::vector<registration::Definition> exclusiveActive_;
    Log log_;
    std::atomic_flag collecting_{};
    std::vector<NmbEnumAddition> prefix_;
    saved::Directory proposed_;
    std::vector<registration::Definition> active_;
};
}
