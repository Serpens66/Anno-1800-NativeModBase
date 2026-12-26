#pragma once
#include "saved_directory.h"
#include <array>
#include <algorithm>

namespace nee::saved {
// Private sparse tree grid projection. A zero cell is the original None.
// The byte ceiling says nothing about other FreeAreaType consumers.
class FreeAreaMapping {
    Mapping mapping_;
public:
    static constexpr std::array Names{"None","Lumberjack","Hunter","Hunter2","Coconut","Camphor",
        "Citrus","LeafTrees","FirTrees","CypressTrees","Mod1","Mod2","Mod3","Mod4","Mod5","Mod6",
        "Mod7","Mod8","Mod9","Mod10"};
    static constexpr std::array<std::uint16_t,20> Ids{4,0,1,2,3,5,6,8,9,10,11,12,13,14,15,16,17,18,19,20};
    static_assert(Ids.size()==Names.size());
    static constexpr unsigned Width=256;
    std::optional<Numbers> WriteOrdinal(std::uint32_t ordinal) const {
        return mapping_.FromProcessOrdinal(ordinal);
    }
    std::optional<Numbers> ReadId(std::uint32_t id) const { return mapping_.ReadId(id); }
    const Directory& Saved() const { return mapping_.Saved(); }
    const Directory& Process() const { return mapping_.Process(); }

    Status Build(const Directory& saved,const Directory& process,std::span<const Definition> active) {
        return Mapping::Build(saved,process,active,Names,mapping_,Family::FreeAreaType);
    }
    // Build the whole result before touching the destination, even in-place.
    bool TranslatePage(std::span<const std::uint8_t,256> source,
                       std::span<std::uint8_t,256> target,bool reading) const {
        std::array<std::uint8_t,256> page;
        for (size_t i=0;i<page.size();++i) {
            const auto value=source[i];
            if (value<Names.size()) {
                page[i]=value;
                continue;
            }
            const auto mapped=reading ? mapping_.ReadOrdinal(value) : mapping_.FromProcessOrdinal(value);
            if (!mapped || mapped->ordinal<Names.size() || mapped->ordinal>=Width) return false;
            page[i]=static_cast<std::uint8_t>(mapped->ordinal);
        }
        std::copy(page.begin(),page.end(),target.begin());
        return true;
    }
};
}
