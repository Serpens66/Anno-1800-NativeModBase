#pragma once
#include "source_registration.h"
#include "region_menus.h"
#include "item_allocation_mapping.h"
#include "free_area_mapping.h"
#include "enum_archive_api.h"
#include "save_data_api.h"
#include <memory>

namespace nee {
// Internal to the module. The host serializes source changes and the owner
// lifecycle. Workers only receive immutable, generation-specific leases.
class WorldDirectory {
public:
    struct Editor {
        Editor(uint64_t generation,uint64_t receipt,const saved::RegionMapping& names,
               const saved::Directory& unique,const saved::Directory& allocations,const saved::Directory& freeAreas,
               const saved::Directory& overlaps,const saved::Directory& exclusives)
            : menus(generation,receipt,names,unique,allocations,freeAreas,overlaps,exclusives) {}
        saved::MenuEditor menus;
        std::array<std::string,saved::FirstOrdinal> reserved;
    };
    struct World {
        uint64_t generation{};
        saved::Mapping mapping;
        saved::RegionMapping regions;
        saved::ItemAllocationMapping allocations;
        // World-only rows have no authority over the next source pass.
        saved::FreeAreaMapping freeAreas;
        // Stored definitions do not publish new names into the XML reader.
        saved::Directory overlaps,exclusives;
        struct Prefix { size_t size{}; bool compatible{}; };
        Prefix regionPrefix,allocationPrefix,freeAreaPrefix;
        bool combined{},freeAreaTrial{};
        bool omit() const {
            return mapping.Saved().empty() && regions.Saved().empty() &&
                   allocations.Saved().empty() && freeAreas.Saved().empty() &&
                   overlaps.empty() && exclusives.empty() && original.empty();
        }
        std::shared_ptr<const Editor> editor;
        saved::Bytes original, encoded;
    };
    using Lease = std::shared_ptr<const World>;
    explicit WorldDirectory(SourceRegistration& source) : source_(source) {}
    WorldDirectory(const WorldDirectory&) = delete;
    WorldDirectory& operator=(const WorldDirectory&) = delete;

    static uint32_t __cdecl Receive(const NmbEvent*,void*) noexcept;
    // Stage before the first object. Only the host can supply the verified
    // table and apply the addition. A source proposal is never a receipt.
    bool Stage(const NmbSaveDataRecord& input, std::span<const NmbEnumAddition> table,uint64_t receipt);
    std::span<const NmbEnumAddition> Tail(uint64_t generation) const;
    Lease Confirm(uint64_t generation, std::span<const NmbEnumAddition> published,uint64_t receipt);
    void Abort(uint64_t generation);
    bool Commit(const NmbSaveDataRecord& loaded,uint64_t receipt);
    void Retire(uint64_t generation);
    Lease Active(uint64_t generation) const;
    // Require this positive result on the final host record before export.
    bool Frozen(const NmbSaveDataRecord& record) const;
    static uint32_t __cdecl Capture(const NmbSaveDataRecord*, void*, uint32_t,
                                    uint32_t*, uint32_t*, void*) noexcept;
private:
    bool Exchange(const NmbEnumArchive&,const NmbRegionArchive*,const NmbAllocationArchive*,const NmbFreeAreaArchive*);
    bool EditPin(const NmbEnumPin&,const NmbEnumWheel*,const NmbEnumMenu*);
    // An in-flight edit must never deny the next source pass or world load.
    std::atomic<std::shared_ptr<const Editor>> editor_;
    std::atomic_flag exchanging_{};
    struct Pending {
        Lease world;
        uint64_t revision{};
        size_t first{};
        bool confirmed{};
        std::vector<NmbEnumAddition> expected;
        saved::Directory process;
    } pending_;
    SourceRegistration& source_;
    uint64_t last_{};
    Lease active_;
};
}
