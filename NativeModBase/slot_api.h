#pragma once
#include "module_api.h"
#include <string.h>

#define NMB_CAP_DLC_SLOT_ORE_PERSISTENCE "dlc_slot_ore_persistence"
#define NMB_DLC_SLOT_ORE_PERSISTENCE_VERSION 1u

/* Subscription requests the host's fixed persistence operation. Version 1
   has no callback payload or votes; callers subscribe with a NONE policy. */

/* Use during NativeModDescribe's init transaction. Each interested module
   requests this once. The host owns the single installation and archive
   field even when multiple modules request it. Success is provisional
   until the capability becomes active. No gameplay callback is delivered. */
static inline uint32_t __cdecl NmbDlcSlotNoVote(const NmbEvent* event, void* user) {
    (void)event;
    (void)user;
    return NMB_VOTE_NONE;
}

static inline int NmbRequestDlcSlotOrePersistence(const NmbApi* api) {
    const NmbCapability* cap;
    if (!api || api->size < sizeof(NmbApi) || api->version != NMB_ABI_VERSION ||
        !api->find_capability || !api->subscribe) return 0;
    cap = api->find_capability(NMB_CAP_DLC_SLOT_ORE_PERSISTENCE);
    if (!cap || cap->size < sizeof(NmbCapability) || !cap->id ||
        strcmp(cap->id, NMB_CAP_DLC_SLOT_ORE_PERSISTENCE) != 0 ||
        (cap->state != NMB_CAP_PREPARED && cap->state != NMB_CAP_ACTIVE) ||
        cap->payload_version != NMB_DLC_SLOT_ORE_PERSISTENCE_VERSION ||
        cap->allowed_votes != NMB_VOTE_NONE) return 0;
    return api->subscribe(NMB_CAP_DLC_SLOT_ORE_PERSISTENCE, NmbDlcSlotNoVote, 0);
}
