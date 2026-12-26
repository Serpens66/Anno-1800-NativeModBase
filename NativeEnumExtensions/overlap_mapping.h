#pragma once
#include "saved_directory.h"
#include <array>

namespace nee::saved {
// The Socket field stores a WORD ordinal. None is zero, [NONE] is FFFF.
// The XML IDs of the first four names differ from their ordinals.
class OverlapMapping {
    Mapping mapping_;
public:
    static constexpr std::array Names{"None","Guildhouse","Townhall","HarborOffice","Postbox","PassengerKiosk",
        "Mod1","Mod2","Mod3","Mod4","Mod5","Mod6","Mod7","Mod8","Mod9","Mod10",
        "Mod11","Mod12","Mod13","Mod14","Mod15","Mod16","Mod17","Mod18","Mod19","Mod20"};
    static constexpr unsigned Width=0xffff;
    Status Build(const Directory& saved,const Directory& process,std::span<const Definition> active) {
        return Mapping::Build(saved,process,active,Names,mapping_,Family::SocketScopeRadiusOverlapCategory);
    }
    const Directory& Saved() const { return mapping_.Saved(); }
    const Directory& Process() const { return mapping_.Process(); }
    std::optional<Numbers> ReadOrdinal(std::uint32_t value) const { return mapping_.ReadOrdinal(value); }
    std::optional<Numbers> WriteOrdinal(std::uint32_t value) const { return mapping_.FromProcessOrdinal(value); }
};
}
