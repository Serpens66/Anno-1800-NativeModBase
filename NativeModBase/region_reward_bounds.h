#pragma once
#include "region_bounds.h"

namespace nmb::region::walks {
namespace bounds=nmb::region::bounds;
// Never let a patched walk read a native vtable as a count.
// Expand includes the third unwind range entered when 2BA is absent.
using Count=bounds::Bound::Count;
inline constexpr std::array<bounds::Bound,3> ubisoft{{
    {0xa61440,0xa61910,0xa6165c,0xe92c00f35d56996eULL,0,{},Count::CompareR14,0xa6160e},
    {0xada160,0xada36f,0xada24a,0x652b2e2d4cf58a89ULL,0,{},Count::LoadRax,0xada239},
    {0xada4a0,0xada690,0xada54d,0xaf2745aeb6ee72b7ULL,0,{},Count::LoadRax,0xada533}
}};
inline constexpr std::array<bounds::Bound,3> steamSites{{
    {0xa64d90,0xa65260,0xa64fac,0x7da4812f8579f303ULL,0,{},Count::CompareR14,0xa64f5e},
    {0xaddb00,0xaddd0f,0xaddbea,0x8c2e58e26ad29268ULL,0,{},Count::LoadRax,0xaddbd9},
    {0xadde40,0xade030,0xaddeed,0x3981bd2c400489a4ULL,0,{},Count::LoadRax,0xadded3}
}};
using Plan=bounds::MaskPlan<ubisoft,steamSites>;
}
