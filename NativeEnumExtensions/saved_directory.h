#pragma once
#include "registration.h"
#include <cstdint>
#include <optional>

namespace nee::saved {
using registration::Definition;
using Reserved = std::span<const char* const>;
using Bytes = std::vector<std::uint8_t>;

// Do not recycle IDs 65 and 66 from the earlier fixed-name experiment.
inline constexpr std::uint32_t FirstOrdinal = 38, FirstId = 67, CountLimit = 127;
inline constexpr std::size_t MaxEntries = CountLimit - FirstOrdinal;
inline constexpr std::size_t MaxOwnerBytes = 255;

struct Entry {
    Definition definition;
    std::uint32_t id, ordinal;
    std::uint64_t mask = 0;
    bool operator==(const Entry&) const = default;
};
using Directory = std::vector<Entry>;

enum class Status {
    Ok, InvalidBase, UnsupportedVersion, UnsupportedCategory, Malformed,
    InvalidEntry, Duplicate, OwnerConflict, Full, IdExhausted
};

// Only a live load can retain a saved identity without translating it.
struct Skipped {
    Definition definition;
    std::string conflictingOwner; // Empty for a capacity error.
};

// Supply the preflighted base table (38 stock names).
// All calls preserve the previous output on failure. Missing payload is a
// separate host state. Never treat a failed Decode as an empty directory.
Status Encode(const Directory& saved, Reserved reserved, Bytes& output);
Status Decode(std::span<const std::uint8_t> bytes, Reserved reserved, Directory& output);

// Keep namespaces distinct even if owner, spelling or ID coincide.
// The single-category API rejects any input it cannot return in full.
Status EncodeAll(const Directory& uniqueTypes, const Directory& regions, Reserved reserved, Bytes& output,
                 const Directory& allocations = {}, const Directory& freeAreas = {},
                   const Directory& overlaps = {}, const Directory& exclusives = {});
Status DecodeAll(std::span<const std::uint8_t> bytes, Reserved reserved, Directory& uniqueTypes, Directory& regions,
                 Directory* allocations = nullptr, Directory* freeAreas = nullptr,
                   Directory* overlaps = nullptr, Directory* exclusives = nullptr);

struct Numbers {
    std::uint32_t id, ordinal;
    bool operator==(const Numbers&) const = default;
};

enum class Family { UniqueType, Region, ItemAllocation, FreeAreaType, SocketScopeRadiusOverlapCategory, SocketExclusiveGroup };
struct Mapping {
    // The input domain excludes names allocated during this load. Only
    // these lookups may be used for objects from the original archive.
    std::optional<Numbers> ReadId(std::uint32_t id) const;
    std::optional<Numbers> ReadOrdinal(std::uint32_t ordinal) const;
    const Directory& Saved() const { return saved_; }
    const Directory& Process() const { return process_; }
    // Dynamic entries only. A null result must never fall back to a
    // different identity just because the two numbers happen to match.
    std::optional<Numbers> FromSavedId(std::uint32_t id) const;
    std::optional<Numbers> FromSavedOrdinal(std::uint32_t ordinal) const;
    std::optional<Numbers> FromProcessId(std::uint32_t id) const;
    std::optional<Numbers> FromProcessOrdinal(std::uint32_t ordinal) const;
private:
    friend class FreeAreaMapping;
    friend class OverlapMapping;
    friend class ExclusiveMapping;
    template<class> friend class FlagMapping;
    static Status Build(const Directory&, const Directory&, std::span<const Definition>,
                        Reserved, Mapping&, Family, std::vector<Skipped>* = nullptr);
    std::uint32_t first_ = FirstOrdinal;
    std::size_t inputCount_{};
    Directory saved_, process_;
    std::vector<Numbers> toProcess_, toSaved_;
    friend Status Reconcile(const Directory&, const Directory&, std::span<const Definition>, Reserved, Mapping&, std::vector<Skipped>*);
};

// process contains all previously allocated process slots, including inactive
// names used by other saves. Only active claims may extend the selected save.
// The result is provisional until the caller validates the load generation.
Status Reconcile(const Directory& saved, const Directory& process,
                 std::span<const Definition> active, Reserved reserved, Mapping& output,
                 std::vector<Skipped>* omissions = nullptr);
}
