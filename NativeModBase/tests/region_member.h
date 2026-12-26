#pragma once
#include "../region_bounds.h"
namespace pool_test::replacement_test {
namespace bounds=nmb::region::bounds;
// Private runs only. Never widen D150D0 on a live eight-column resolver.
inline constexpr std::array<bounds::Bound,1> memberU{{
    {0xd150d0,0xd15206,0xd15119,0x272c916513866e3bULL,0,{0xd1516f}}
}};
inline constexpr std::array<bounds::Bound,1> memberS{{
    {0xd18a70,0xd18ba6,0xd18ab9,0x066713eaf9f3d38eULL,0,{0xd18b0f}}
}};
using bounds::filtersU;
using bounds::filtersS;
using FilterBounds=bounds::MaskPlan<filtersU,filtersS>;
// The widened consumer requires an expanded owner at the same time.
inline constexpr std::array<bounds::Bound,1> workforceU{{
    {0xa66c60,0xa679ba,0xa66e46,0x86d17f0c33522ff6ULL,0,{0xa66e68}}
}};
inline constexpr std::array<bounds::Bound,1> workforceS{{
    {0xa6a5b0,0xa6b30a,0xa6a796,0xa570a63d4bc785dcULL,0,{0xa6a7b8}}
}};
using WorkforceBounds=bounds::MaskPlan<workforceU,workforceS>;
using MemberBounds=bounds::MaskPlan<memberU,memberS>;
}
