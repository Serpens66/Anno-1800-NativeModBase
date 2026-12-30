# Session, area and island queries

Request `place.v1` through `place_api.h` once per group during module initialization. The returned table answers where something happens: session asset GUID, area under a tile or under the cursor, the map file path and label of an island, and the building behind a tree command. It adds no hook and changes nothing.

```c
#include "place_api.h"
static const NmbPlaceApiV1* place;

/* Inside init, within the group that registers the callbacks */
static int request_place(const NmbApi* api) {
    place = NmbRequestPlace(api);
    return place != 0;
}

/* Inside a callback */
static int on_crown_falls(uint16_t area) {
    NmbPlaceIsland island = {sizeof(NmbPlaceIsland)};
    return place->island(area, &island) == NMB_PLACE_OK
        && strcmp(island.label, "continental_island") == 0;
}
```

| Result | Meaning |
|---|---|
| OK | All outputs are set |
| NONE | The query worked, but there is no session, area or island |
| UNAVAILABLE | Called outside a callback, before activation, with invalid outputs, or a string exceeds its buffer |

- **When to call.** Only synchronously inside a policy or shared detour callback of this host. While the original function runs, the table is unavailable. The answer concerns the session selected on the calling thread, which can differ from the visible one.
- **`cursor_area` is local UI state.** Use it for menus. Using it for simulation decisions causes desyncs. `tile_area`, `island`, `planter` and `region` read session data.
- **`planter`** translates the tree type of a BuildTrees command into the building GUID, using the region of the selected session. An unused type returns NONE. Types 0–19 use the original table. In the experimental FreeAreaType path, values 20–255 require a registered name and a matching row for the current Region in the same source pass. Missing or stale rows and larger values return NONE and clear the output. The default host has no active extra rows.
- **`region`** returns the region asset GUID of the selected session, such as 5000000 for Moderate or 114327 for Africa. It also reads session data. Commands without a building GUID need it, because one command builds a different street type in each region.
- **Keys.** Area and island IDs belong to one game. Across games use the session GUID with the map path, or the label where one exists. Compare paths without case. Two islands of a session can share a path.
- **Strings are copies** with terminator. A path over 511 or a label over 127 characters returns UNAVAILABLE and no partial text.
- **Cost.** Each call runs Vanilla's lookup again. Check cheap conditions first in frequent callbacks.

The host calls Vanilla's own getters and lookups. Their code is verified by hash for both executable profiles before use. See the [island identity audit](../../Documentation/reverse-engineering/island-identity-20261224.md).

Offline tests run the original getter, tile, cursor, island and tree lookup functions of both executables on synthetic objects. In a live single-player test on the Ubisoft build, all queries that existed then delivered matching sessions, paths and labels in menu and placement callbacks, also after a session change and after loading a second save. `region` was used live by a rail command. The queries also gave both computers the same decisions in a short multiplayer game. Steam was not run live.
