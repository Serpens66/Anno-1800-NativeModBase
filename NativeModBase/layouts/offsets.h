#pragma once
#include <cstddef>

// The same records generate Anno1800Types. Keep host-only builds independent
// of that optional project and of the research checkout.
namespace anno1800::offsets {
#define NMB_LAYOUT(owner, builds, evidence) namespace owner {
#define NMB_FIELD(member, displacement, storage) inline constexpr std::size_t member = displacement;
#define NMB_END() }
#include "buildings.def"
#include "combat.def"
#include "ore.def"
#undef NMB_END
#undef NMB_FIELD
#undef NMB_LAYOUT
}
