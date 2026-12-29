#pragma once
#include "module_api.h"
#include <string.h>

#define NMB_CAP_UNIQUE_TYPES "enum.unique_type.dynamic.v1"
#define NMB_UNIQUE_TYPES_VERSION 1u

/* Reserve the ordinary table with all 38 original entries. Active sources append names. Identical requests share one installation. Startup only, no callback. */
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

/* Fixed, append-only ModN ranges. No payload, source registration or
   saved owner. The process shares one installation per capability. */
#define NMB_CAP_FIXED_UNIQUE_TYPES "enum.unique_type.fixed.v1"
#define NMB_CAP_FIXED_SOCKETS "enum.sockets.fixed.v1"
#define NMB_CAP_FIXED_TREES "enum.free_area.fixed.v1"
#define NMB_CAP_FIXED_ITEMS "enum.item_allocation.fixed.v1"
#define NMB_FIXED_UNIQUE_COUNT 89u
#define NMB_FIXED_EXCLUSIVE_COUNT 65450u
#define NMB_FIXED_OVERLAP_COUNT 65509u
#define NMB_FIXED_TREE_COUNT 236u
#define NMB_FIXED_ITEM_COUNT 21u
#define NMB_FIXED_REGION_COUNT 24u
#define NMB_CAP_FIXED_FESTIVALS "enum.festival.fixed.v1"
#define NMB_FIXED_FESTIVAL_COUNT 7u
#define NMB_CAP_FIXED_POPUPS "enum.generic_popup.fixed.v1"
#define NMB_FIXED_POPUP_COUNT 60u
/* One MilitaryFeature owns both domains. Their activation is indivisible. */
#define NMB_CAP_FIXED_BATTLE "enum.battle.fixed.v1"
#define NMB_FIXED_ATTACK_COUNT 122u
#define NMB_FIXED_ATTACKABLE_COUNT 27u
/* Request all three quest domains at startup. Each has its own ModN positions. */
#define NMB_CAP_FIXED_QUESTS "enum.quests.fixed.v1"
#define NMB_FIXED_QUEST_CATEGORY_COUNT 111u
#define NMB_FIXED_TRACKER_CATEGORY_COUNT 116u
#define NMB_FIXED_BOOK_CATEGORY_COUNT 115u

static inline int NmbRequestFixedTable(const NmbApi* api,const char* id) {
    const NmbCapability* cap;
    if (!api || api->size < sizeof(NmbApi) || api->version != NMB_ABI_VERSION ||
        !id || !api->find_capability || !api->subscribe) return 0;
    cap=api->find_capability(id);
    return cap && cap->size>=sizeof(NmbCapability) && cap->id && !strcmp(cap->id,id) &&
        cap->state==NMB_CAP_PREPARED && cap->payload_version==1u && cap->allowed_votes==NMB_VOTE_NONE &&
        api->subscribe(id,NmbUniqueTypesNoVote,0);
}
static inline int NmbRequestFixedUniqueTypes(const NmbApi* api) {
    return NmbRequestFixedTable(api,NMB_CAP_FIXED_UNIQUE_TYPES);
}
static inline int NmbRequestFixedSockets(const NmbApi* api) {
    return NmbRequestFixedTable(api,NMB_CAP_FIXED_SOCKETS);
}
static inline int NmbRequestFixedTrees(const NmbApi* api) {
    return NmbRequestFixedTable(api,NMB_CAP_FIXED_TREES);
}
static inline int NmbRequestFixedBattle(const NmbApi* api) {
    return NmbRequestFixedTable(api,NMB_CAP_FIXED_BATTLE);
}
static inline int NmbRequestFixedQuests(const NmbApi* api) {
    return NmbRequestFixedTable(api,NMB_CAP_FIXED_QUESTS);
}
static inline int NmbRequestFixedPopups(const NmbApi* api) {
    return NmbRequestFixedTable(api,NMB_CAP_FIXED_POPUPS);
}
static inline int NmbRequestFixedFestivals(const NmbApi* api) {
    return NmbRequestFixedTable(api,NMB_CAP_FIXED_FESTIVALS);
}
static inline int NmbRequestFixedItems(const NmbApi* api) {
    return NmbRequestFixedTable(api,NMB_CAP_FIXED_ITEMS);
}
