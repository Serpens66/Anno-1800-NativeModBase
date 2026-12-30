# Data files from other mods

`mods.active.v1` tells a module which mods are active and where they are. The module can then read its own kind of data file from each of them, so that ordinary mods without native code can add content for it.

**Status:** tested offline against both executables and live on 30.12.2026 with two Ubisoft clients. Steam was not run live. The selection pass it observes is the one described in [native modules in ordinary mods](mod-modules.md).

```c
#include "active_mods_api.h"

uint32_t __cdecl on_mods(const NmbEvent* event, void* user) {
    const NmbActiveMods* mods = (const NmbActiveMods*)event->payload;
    if (event->payload_size < sizeof(*mods)) return NMB_VOTE_NONE;
    for (uint32_t i = 0; i < mods->mods; ++i) {
        char id[256];
        wchar_t root[1024];
        if (!mods->mod(i, id, sizeof id, root, 1024)) continue;
        /* read root + L"\\MyModule.ini" */
    }
    return NMB_VOTE_NONE;
}

/* during init */
api->subscribe(NMB_CAP_ACTIVE_MODS, on_mods, 0);
```

- The first event comes after module init, when the game has selected its mods. It runs on the mod loader's thread. Publish the result in a way your hooks can read at any time.
- Every further pass sends a new event, for example after a change in the mod browser. Replace the earlier data completely.
- Without the event a module only has its own files. This is also the case with the mod loader switched off.
- Mods in ZIP files are left out. A pass that ends incompletely sends nothing.
- `mod()` works only during the callback.
- Do not let the load order decide unless you want it to. Sort by mod ID otherwise.

Data that influences the simulation must be equal for all players. Register a value with `NmbMatchLive`, see [multiplayer comparison](match.md). A value from `setting` would still describe the state at init.

Request the capability in its own group if the module also works without it. Older hosts do not offer it.
