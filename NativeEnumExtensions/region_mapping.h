#pragma once
#include "saved_directory.h"
#include <array>

namespace nee::saved {
// One DWORD of membership bits. This is a translation limit only. The
// native fixed arrays and count sentinel still prevent live registration.
class RegionMapping {
    Mapping rows_;
public:
    static constexpr std::array<const char*,8> Names{
        "Meta","Moderate","Colony01","Arctic","Africa","Mod1","Mod2","Mod3"};
    static constexpr std::array<std::uint32_t,8> Ids{0,1,2,3,4,9,10,11};
    static constexpr std::uint32_t Width=32;
    static Status Build(const Directory& saved,const Directory& process,
                        std::span<const Definition> active,RegionMapping& output) {
        return Mapping::Build(saved,process,active,Names,output.rows_,true);
    }
    const Directory& Saved() const { return rows_.Saved(); }
    const Directory& Process() const { return rows_.Process(); }

    // Map settings store the ordinal. AI stores the persistent ID.
    // The distinction also matters for unchanged Mod1 through Mod3.
    std::optional<Numbers> ReadOrdinal(std::uint32_t ordinal) const {
        if (ordinal<Ids.size()) return Numbers{Ids[ordinal],ordinal};
        return rows_.ReadOrdinal(ordinal);
    }
    std::optional<Numbers> ReadId(std::uint32_t id) const {
        for (std::uint32_t i=0;i<Ids.size();++i)
            if (Ids[i]==id) return Numbers{id,i};
        return rows_.ReadId(id);
    }
    std::optional<Numbers> WriteOrdinal(std::uint32_t ordinal) const {
        if (ordinal<Ids.size()) return Numbers{Ids[ordinal],ordinal};
        return rows_.FromProcessOrdinal(ordinal);
    }
    std::optional<std::uint32_t> ReadMask(std::uint32_t mask) const {
        return Translate(mask,true);
    }
    std::optional<std::uint32_t> WriteMask(std::uint32_t mask) const {
        return Translate(mask,false);
    }
private:
    std::optional<std::uint32_t> Translate(std::uint32_t mask,bool reading) const {
        // Empty masks remain empty. A missing route invalidates the whole
        // mask rather than dropping a restriction or aliasing a new family.
        std::uint32_t result=0;
        for (std::uint32_t i=0;i<Width;++i) {
            if (!(mask & (std::uint32_t{1}<<i))) continue;
            const auto row=reading ? ReadOrdinal(i) : WriteOrdinal(i);
            if (!row || row->ordinal>=Width) return std::nullopt;
            result|=std::uint32_t{1}<<row->ordinal;
        }
        return result;
    }
};
}
