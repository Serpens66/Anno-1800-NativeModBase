#pragma once
#include "region_bounds.h"

namespace nmb::item_allocation {
// Only the one-QWORD mask readers. Never apply these in isolation to a
// running game: parsing, text, search and reward arrays have separate bounds.
using MaskSites=std::array<region::bounds::Bound,6>;
inline constexpr MaskSites ubisoft{{
    {0x4018a0,0x4018cf,0x4018aa,0xdbda0ec1c867b8a9ULL},
    {0x245fbc0,0x245fc62,0x245fc0e,0xe587159fd0586224ULL},
    {0x2405ec0,0x240603d,0x2405f27,0x62c662d9e18225c1ULL},
    {0x2f6680,0x2f6806,0x2f67bd,0xaceb83d8febf2943ULL},
    {0xadb598,0xadb842,0xadb672,0x77e4ca165faa0c67ULL,0,{0xadb79a}},
    // The equipment picker checks both cargo and the second inventory.
    {0x2405a20,0x2405ebb,0x2405aeb,0x68e8627e3dc436d7ULL,0,{0x2405ce5}}
}};
inline constexpr MaskSites steam{{
    {0x404c20,0x404c4f,0x404c2a,0x78529c5be1b7b9acULL},
    {0x2463570,0x2463612,0x24635be,0x821c0c5da75f9589ULL},
    {0x2409870,0x24099ed,0x24098d7,0x0077d63cedb76e42ULL},
    {0x2f9970,0x2f9af6,0x2f9aad,0x81c239011758fdecULL},
    {0xadef38,0xadf1e2,0xadf012,0x07bf4896d39e0159ULL,0,{0xadf13a}},
    {0x24093d0,0x240986b,0x240949b,0xb90076230a99f73eULL,0,{0x2409695}}
}};
using MaskPlan=region::bounds::MaskPlan<ubisoft,steam,43,64>;
}
