#pragma once
#include "blueprint_hooks.h"
#include "combat_hooks.h"
#include "notify_hooks.h"
#include "module_parent_hooks.h"
#include "slot_ore_mode.h"
#include "slot_ore_world.h"

namespace nmb {
// Use the exact profile selected by the host. A failed prepare or an unused
// capability must not make its entry available under a different contract.
// Observer sites are already reserved by the host.
inline void reserve_builtin_sites(HookRegistry& reserved, unsigned char* base, bool steam) {
    ReserveBlueprintSites(reserved,base,steam);
    ReserveCombatSites(reserved,base,steam);
    ReserveNotifySites(reserved,base,steam);
    ReserveModuleParentSites(reserved,base,steam);
    const auto& m = steam ? slot_ore::mode::Steam : slot_ore::mode::Ubisoft;
    const auto& r = steam ? slot_ore::registry::Steam : slot_ore::registry::Ubisoft;
    const auto& c = steam ? slot_ore::capture::Steam : slot_ore::capture::Ubisoft;
    for (size_t rva : {m.promote,m.zero,m.accept,m.pump,
                       r.bind,r.erase,r.drop,r.flush,r.clear,c.change,c.variant,
                       slot_ore::world::dtor_rva(steam),slot_ore::world::allocate_rva(steam),
                       slot_ore::archive::component_rva(steam)})
        reserved.reserve(base + rva);
}
} // namespace nmb
