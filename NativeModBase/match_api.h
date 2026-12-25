#pragma once
#include "place_api.h"

#define NMB_CAP_MATCH "match.v1"
#define NMB_MATCH_VERSION 1u

/* Every accepted module takes part in the multiplayer comparison with its ID,
   version, file hash and disabled groups. This needs no call at all.
   Call the table only during module init. Each call returns 1 on success.
   A failed module init discards its entries. */
typedef struct NmbMatchApiV1 {
    uint32_t size, version;
    /* Only for modules that never influence the simulation, for example pure
       display. Peers may then differ in this module and its settings. */
    int (__cdecl *local_only)(void);
    /* One readable line per setting. Peers must have equal text. Printable
       ASCII without <>[]&%\"| and without leading or trailing space.
       Label 1..40, value 1..40 characters, 32 settings per module. */
    int (__cdecl *setting)(const char* label, const char* value);
    /* Same, but shows a short hash. For rule files and other long data.
       Normalize the data first, for example line ends and order. */
    int (__cdecl *setting_data)(const char* label, const void* data, uint32_t size);
} NmbMatchApiV1;

typedef struct NmbApiWithMatch {
    NmbApiWithPlace prefix;
    const NmbMatchApiV1* match;
} NmbApiWithMatch;

/* Not a dependency. Older hosts return 0, the module can still run. */
static inline const NmbMatchApiV1* NmbGetMatch(const NmbApi* api) {
    const NmbMatchApiV1* table;
    if (!api || api->version != NMB_ABI_VERSION || api->size < sizeof(NmbApiWithMatch)) return 0;
    table = ((const NmbApiWithMatch*)api)->match;
    if (!table || table->size < sizeof(*table) || table->version != NMB_MATCH_VERSION
        || !table->local_only || !table->setting || !table->setting_data) return 0;
    return table;
}
