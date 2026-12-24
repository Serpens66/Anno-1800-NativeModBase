#pragma once
#include <cstddef>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace nee::registration {
struct Source {
    std::string modId;
    std::filesystem::path root;
};

struct Definition {
    std::string modId, category, name;
    bool operator==(const Definition&) const = default;
};

struct Result {
    std::vector<Definition> active;
    std::vector<std::string> diagnostics;
};

// ASCII key shared by duplicate checks, allocation and saved-owner lookup.
// Keep the original spelling in the table for XML and inverse conversion.
bool Identifier(std::string_view value);
std::string NameKey(std::string_view name);

// sources must already be selected by the loader. reservedUniqueTypes holds
// the preflighted base table. freeUniqueTypes excludes all saved definitions,
// even ones whose source has been removed. The caller retains those saves.
Result Collect(std::span<const Source> sources, std::span<const char* const> reservedUniqueTypes,
               std::span<const Definition> saved, std::size_t freeUniqueTypes);
}
