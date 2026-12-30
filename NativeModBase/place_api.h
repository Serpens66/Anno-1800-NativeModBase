#pragma once
#include "session_data_api.h"
#include <string.h>

#define NMB_CAP_PLACE "place.v1"
#define NMB_PLACE_VERSION 1u

enum NmbPlaceResult {
    /* No result. Wrong moment, thread or image, or a value exceeds its buffer. */
    NMB_PLACE_UNAVAILABLE = 0,
    NMB_PLACE_OK = 1,
    /* The query worked, but there is no session, area or island. */
    NMB_PLACE_NONE = 2
};

/* Set size before each call. Outputs are copies and are cleared on any other
   result than OK. An area ID and an island ID are valid in one game only.
   Use session GUID and map path as the key across games. */
typedef struct NmbPlaceSession {
    uint32_t size;
    uint32_t session_guid;
    uint16_t participant; /* acting participant of this thread */
    uint16_t reserved;
} NmbPlaceSession;

typedef struct NmbPlaceIsland {
    uint32_t size;
    uint32_t session_guid;
    uint16_t area, island;
    uint32_t path_length, label_length; /* without terminator, label may be empty */
    wchar_t map_path[512];              /* original spelling, compare without case */
    char label[128];
} NmbPlaceIsland;

/* Read-only queries for the session selected on the calling thread. Valid
   only inside a callback of this host, synchronously on the callback's thread. */
typedef struct NmbPlaceApiV1 {
    uint32_t size, version;
    uint32_t (__cdecl *session)(NmbPlaceSession* out);
    /* Area of a tile. NONE over water and outside the map. */
    uint32_t (__cdecl *tile_area)(int32_t x, int32_t z, uint16_t* area);
    /* Area under the local cursor, else the stored area, as in the build menu.
       Local UI state. Use only in UI callbacks, never for simulation decisions. */
    uint32_t (__cdecl *cursor_area)(uint16_t* area);
    uint32_t (__cdecl *island)(uint16_t area, NmbPlaceIsland* out);
    /* Building GUID behind the tree type of a BuildTrees command, in the region
       of the selected session. NONE for an unused type. */
    uint32_t (__cdecl *planter)(uint16_t tree_type, uint32_t* guid);
    /* Region asset of the selected session, for example 5000000 for Moderate. */
    uint32_t (__cdecl *region)(uint32_t* guid);
} NmbPlaceApiV1;

typedef struct NmbApiWithPlace {
    NmbApiWithSessionData prefix;
    const NmbPlaceApiV1* place;
} NmbApiWithPlace;

static inline uint32_t __cdecl NmbPlaceNoVote(const NmbEvent* event, void* user) {
    (void)event;
    (void)user;
    return NMB_VOTE_NONE;
}

/* Request once in each group that calls the table, during module init. */
static inline const NmbPlaceApiV1* NmbRequestPlace(const NmbApi* api) {
    const NmbPlaceApiV1* table;
    if (!api || api->version != NMB_ABI_VERSION || api->size < sizeof(NmbApiWithPlace)
        || !api->subscribe) return 0;
    table = ((const NmbApiWithPlace*)api)->place;
    if (!table || table->size < sizeof(*table) || table->version != NMB_PLACE_VERSION
        || !table->session || !table->tile_area || !table->cursor_area || !table->island || !table->planter || !table->region
        || !api->subscribe(NMB_CAP_PLACE, NmbPlaceNoVote, 0)) return 0;
    return table;
}
