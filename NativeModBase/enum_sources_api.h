#pragma once
#include "module_api.h"
#include <string.h>
#include <stddef.h>

#define NMB_CAP_ENUM_SOURCES "enum.active_sources.v1"
#define NMB_ENUM_SOURCES_VERSION 1u

/* Subscribe after requesting parent selection and UniqueType in this group.
   Called before the modded ToolOne pass. Borrowed functions work only during
   this callback and on this thread. Copy source data before returning.
   Source indices contain only filesystem mods accepted by the final filter.
   The registered prefix includes the 38 original names followed by any published additions.
   Submit the whole new tail once. The host checks it again before publishing.
   No persistent state may be committed on the strength of submit alone. */
typedef struct NmbEnumAddition {
    char name[64];
    uint16_t id;
} NmbEnumAddition;

typedef struct NmbEnumSources {
    uint32_t size, version, sources, registered, limit;
    int (__cdecl *source)(uint32_t index, char* id, uint32_t idBytes,
                          wchar_t* root, uint32_t rootChars);
    int (__cdecl *entry)(uint32_t index, NmbEnumAddition* out);
    int (__cdecl *submit)(const NmbEnumAddition* rows, uint32_t count);
} NmbEnumSources;

/* Optional private extension for paired Region trials. Prefix rows exclude
   Vanilla. A successful tail submission is provisional until the same
   source sequence is published. Ordinary v1 passes omit this extension. */
typedef struct NmbRegionAddition {
    char owner[256], name[64];
    uint16_t id, ordinal;
} NmbRegionAddition;

typedef struct NmbRegionSources {
    NmbEnumSources base;
    uint32_t region_version, regions;
    int (__cdecl *region_entry)(uint32_t index, NmbRegionAddition* out);
    int (__cdecl *region_submit)(const NmbRegionAddition* rows, uint32_t count);
} NmbRegionSources;

/* Private combined trial. Prefixes contain only added rows. Stage the
   Region, ItemAllocation and UniqueType tails in that order. A failure
   cancels all three. No additional gameplay capability is implied. */
typedef struct NmbItemAllocationAddition {
    char owner[256], name[64];
    uint16_t id, ordinal;
} NmbItemAllocationAddition;

typedef struct NmbAllocationSources {
    NmbRegionSources regional;
    uint32_t allocation_version, allocations;
    int (__cdecl *allocation_entry)(uint32_t index, NmbItemAllocationAddition* out);
    int (__cdecl *allocation_submit)(const NmbItemAllocationAddition* rows, uint32_t count);
} NmbAllocationSources;

/* Fourth private trial. Submit FreeAreaType after ItemAllocation and
   before UniqueType, even for an empty tail. All four publish together. */
typedef struct NmbFreeAreaAddition {
    char owner[256], name[64];
    uint16_t id, ordinal;
} NmbFreeAreaAddition;

typedef struct NmbFreeAreaSources {
    NmbAllocationSources combined;
    uint32_t free_area_version, free_areas;
    int (__cdecl *free_area_entry)(uint32_t index, NmbFreeAreaAddition* out);
    int (__cdecl *free_area_submit)(const NmbFreeAreaAddition* rows, uint32_t count);
} NmbFreeAreaSources;

/* Fifth private source pass. The Socket overlap ordinal is independent
   of the allocation mask, even though both use the same XML reader. */
typedef struct NmbOverlapAddition {
    char owner[256], name[64];
    uint16_t id, ordinal;
} NmbOverlapAddition;

typedef struct NmbOverlapSources {
    NmbFreeAreaSources fourth;
    uint32_t overlap_version, overlaps;
    int (__cdecl *overlap_entry)(uint32_t index, NmbOverlapAddition* out);
    int (__cdecl *overlap_submit)(const NmbOverlapAddition* rows, uint32_t count);
} NmbOverlapSources;

/* Sixth private trial. Submit after overlap and before UniqueType.
   Item.ExclusiveGroup stores the ordinal, not the dataset ID. */
typedef struct NmbExclusiveAddition {
    char owner[256], name[64];
    uint16_t id, ordinal;
} NmbExclusiveAddition;

/* Restricted modes still include UniqueType. Disallowed categories submit empty tails. */
#define NMB_SOURCE_ALL 0u
#define NMB_SOURCE_SOCKETS 1u
#define NMB_SOURCE_SOCKETS_TREES 2u
#define NMB_SOURCE_SOCKETS_ITEMS 3u
#define NMB_SOURCE_SOCKETS_TREES_ITEMS 4u

static inline int NmbSourceHasTrees(uint32_t mode) {
    return mode==NMB_SOURCE_ALL || mode==NMB_SOURCE_SOCKETS_TREES || mode==NMB_SOURCE_SOCKETS_TREES_ITEMS;
}
static inline int NmbSourceHasItems(uint32_t mode) {
    return mode==NMB_SOURCE_ALL || mode==NMB_SOURCE_SOCKETS_ITEMS || mode==NMB_SOURCE_SOCKETS_TREES_ITEMS;
}

typedef struct NmbExclusiveSources {
    NmbOverlapSources fifth;
    uint32_t exclusive_version, exclusives;
    int (__cdecl *exclusive_entry)(uint32_t index, NmbExclusiveAddition* out);
    int (__cdecl *exclusive_submit)(const NmbExclusiveAddition* rows, uint32_t count);
    uint32_t source_mode;
} NmbExclusiveSources;

static inline int NmbRequestEnumSources(const NmbApi* api,NmbPolicy callback,void* user) {
    if (!api || api->size < sizeof(NmbApi) || api->version != NMB_ABI_VERSION ||
        !api->find_capability || !api->subscribe || !callback) return 0;
    const NmbCapability* cap=api->find_capability(NMB_CAP_ENUM_SOURCES);
    if (!cap || cap->size < sizeof(NmbCapability) || !cap->id ||
        strcmp(cap->id,NMB_CAP_ENUM_SOURCES) || cap->state!=NMB_CAP_PREPARED ||
        cap->payload_version!=NMB_ENUM_SOURCES_VERSION || cap->allowed_votes!=NMB_VOTE_NONE) return 0;
    return api->subscribe(NMB_CAP_ENUM_SOURCES,callback,user);
}
