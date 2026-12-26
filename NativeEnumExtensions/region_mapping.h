#pragma once
#include "flag_mapping.h"

namespace nee::saved {
// Map settings store the ordinal. AI stores the persistent ID.
// The native fixed arrays and count sentinel still prevent live registration.
struct RegionStock {
    using Mask=std::uint32_t;
    static constexpr Family family=Family::Region;
    static constexpr std::array<const char*,8> Names{
        "Meta","Moderate","Colony01","Arctic","Africa","Mod1","Mod2","Mod3"};
    static constexpr std::array<std::uint32_t,8> Ids{0,1,2,3,4,9,10,11};
};
using RegionMapping=FlagMapping<RegionStock>;
}
