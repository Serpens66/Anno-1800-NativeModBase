#pragma once
#include <cstddef>

// The host has already checked the executable and target before dispatch.
// Its adapters need the field descriptors, not another runtime profile choice.
#ifdef NMB_SHARED_CATALOG
#include <Anno1800Types/catalog.h>
namespace anno1800 { namespace game = catalog; }
#else
// A standalone checkout has only the host records. Expose the same .offset
// interface, with no second table and no dependency on generated SDK files.
namespace anno1800::game {
struct HostField { std::size_t offset; };
#define NMB_LAYOUT_Both(owner) struct owner {
#define NMB_LAYOUT(owner, builds, evidence) NMB_LAYOUT_##builds(owner)
#define NMB_FIELD(member, displacement, storage) inline static constexpr HostField member{displacement};
#define NMB_END() };
#include "buildings.def"
#include "combat.def"
#include "ore.def"
#include "loader.def"
#include "simulation.def"
#include "items.def"
#include "region.def"
#include "place.def"
#include "match.def"
#include "quests.def"
#undef NMB_END
#undef NMB_FIELD
#undef NMB_LAYOUT
}
#undef NMB_LAYOUT_Both
#endif
