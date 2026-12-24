#pragma once
#include "module_api.h"
#include <string.h>

#define NMB_CAP_MODULE_PARENT "module_parent.area_mod_types"
#define NMB_MODULE_PARENT_VERSION 1u

/* A subscription requests the fixed, host-owned Area-parent correction for
   Mod1 through Mod20 and published ordinary extensions. The host resolves at most one candidate per menu call,
   regardless of the number or order of subscribers. There is no payload,
   gameplay callback or vote. Registration is provisional until activation. */
static inline uint32_t __cdecl NmbModuleParentNoVote(const NmbEvent* event, void* user) {
    (void)event;
    (void)user;
    return NMB_VOTE_NONE;
}

static inline int NmbRequestModuleParent(const NmbApi* api) {
    const NmbCapability* cap;
    if (!api || api->size < sizeof(NmbApi) || api->version != NMB_ABI_VERSION ||
        !api->find_capability || !api->subscribe) return 0;
    cap = api->find_capability(NMB_CAP_MODULE_PARENT);
    if (!cap || cap->size < sizeof(NmbCapability) || !cap->id ||
        strcmp(cap->id, NMB_CAP_MODULE_PARENT) != 0 ||
        (cap->state != NMB_CAP_PREPARED && cap->state != NMB_CAP_ACTIVE) ||
        cap->payload_version != NMB_MODULE_PARENT_VERSION || cap->allowed_votes != NMB_VOTE_NONE) return 0;
    return api->subscribe(NMB_CAP_MODULE_PARENT, NmbModuleParentNoVote, 0);
}
