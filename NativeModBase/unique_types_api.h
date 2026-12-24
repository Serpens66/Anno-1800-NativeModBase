#pragma once
#include "module_api.h"
#include <string.h>

#define NMB_CAP_UNIQUE_TYPES "enum.unique_type.mod21_mod22"
#define NMB_UNIQUE_TYPES_VERSION 1u

/* Immutable ordinary Mod21 and Mod22, ordinals 38/39 and persistent IDs 65/66. Identical requests share one installation. Startup only, no callback. */
static inline uint32_t __cdecl NmbUniqueTypesNoVote(const NmbEvent* event, void* user) {
    (void)event;
    (void)user;
    return NMB_VOTE_NONE;
}

static inline int NmbRequestUniqueTypes(const NmbApi* api) {
    const NmbCapability* cap;
    if (!api || api->size < sizeof(NmbApi) || api->version != NMB_ABI_VERSION ||
        !api->find_capability || !api->subscribe) return 0;
    cap = api->find_capability(NMB_CAP_UNIQUE_TYPES);
    if (!cap || cap->size < sizeof(NmbCapability) || !cap->id ||
        strcmp(cap->id, NMB_CAP_UNIQUE_TYPES) != 0 ||
        (cap->state != NMB_CAP_PREPARED && cap->state != NMB_CAP_ACTIVE) ||
        cap->payload_version != NMB_UNIQUE_TYPES_VERSION || cap->allowed_votes != NMB_VOTE_NONE) return 0;
    return api->subscribe(NMB_CAP_UNIQUE_TYPES, NmbUniqueTypesNoVote, 0);
}
