#pragma once
#include "enum_sources_api.h"

/* Capability v4 adds a named pin edit for an existing menu.
   The borrowed callback layout and outer module record remain at version 1. */
#define NMB_CAP_ENUM_ARCHIVE "enum.archive.v4"
#define NMB_ENUM_ARCHIVE_VERSION 1u
/* Header and CRC plus up to 89 UniqueType and 24 Region definitions.
   This byte budget grants no additional live routes. */
#define NMB_ENUM_DIRECTORY_LIMIT 39131u
#define NMB_ENUM_RECORD_LIMIT 1048576u

/* A single owner in the active sources group. Synchronous, thread-scoped
   copies only. Stage supplies the module's own original record or version=0,
   bytes=0 for a positively missing record. Confirm sees the published table.
   The host owns the resulting immutable directory and numeric translations.
   Confirmation alone does not publish the world or permit saving. */
enum { NMB_ENUM_STAGE=1, NMB_ENUM_CONFIRM=2, NMB_ENUM_PIN=3, NMB_ENUM_FIXED_MENU=4 };
/* Fixed Region menus. Three PIN sizes, saved menu repair and optional tracker state.
   owner is empty and name is the canonical ModN. A missing record
   requires copy_record(NULL,0) before creating the first menu. */
#define NMB_CAP_FIXED_REGION_MENUS "enum.region.fixed.menus.v1"
/* A new single-player game supplies one index per fixed difficulty slot.
   The receiver returns a nonempty module record. On load, copy the existing
   record and return only the indices. Never change the bytes during load.
   Missing records and fresh games without choices need no callback.
   All arrays are in Mod1..Mod66 order. -1 means absent, zero is a choice.
   Calls are synchronous and valid only inside this event. */
#define NMB_CAP_FIXED_DIFFICULTY "enum.difficulty.fixed.v1"
#define NMB_FIXED_DIFFICULTY_COUNT 66u
enum { NMB_DIFFICULTY_NEW=1, NMB_DIFFICULTY_LOAD=2 };
typedef struct NmbDifficultyRecord {
    uint32_t size, version, mode, bytes;
    uint64_t generation, source_sequence;
    int16_t choices[NMB_FIXED_DIFFICULTY_COUNT];
    uint32_t reserved;
    int (__cdecl *copy_record)(void* output,uint32_t bytes);
    int (__cdecl *submit_record)(const void* input,uint32_t bytes);
    int (__cdecl *submit_choices)(const int16_t* indices,uint32_t count);
} NmbDifficultyRecord;

/* A full UniqueType process table or a conflicting owner may leave
   saved entries without a route. Keep the actual saved ordinal, including any resulting gap.
   Appended entries still form a contiguous suffix. */
typedef struct NmbEnumRoute {
    uint16_t saved_id, saved_ordinal, process_ordinal, incoming;
} NmbEnumRoute;

typedef struct NmbEnumArchive {
    uint32_t size, version, phase, registered;
    uint64_t generation, source_sequence;
    uint32_t record_version, bytes;
    int (__cdecl *entry)(uint32_t index,NmbEnumAddition* out);
    int (__cdecl *copy_record)(void* output,uint32_t bytes);
    int (__cdecl *extend)(const NmbEnumAddition* rows,uint32_t count);
    int (__cdecl *freeze)(const void* record,uint32_t bytes,const NmbEnumRoute* routes,uint32_t count);
} NmbEnumArchive;

/* Optional fourth NMB_ENUM_FIXED_MENU payload on the same single owner.
   Both sizes must equal sizeof(NmbTrackerState). Peer is 0..15. READ
   requires slot=minimized=0. SET addresses Mod1..Mod116 by index 0..115.
   Call copy_record, submit_bits and freeze once each, synchronously, in
   order. Return the resulting peer row, low bit first, 1 for minimized,
   unused high bits zero. READ and unchanged SET preserve the exact bytes
   (NULL,0 if absent). No routes or registration are allowed. */
enum { NMB_TRACKER_READ=0, NMB_TRACKER_SET=1, NMB_TRACKER_BYTES=15 };
typedef struct NmbTrackerState {
    NmbEnumArchive header;
    uint32_t peer, mode, slot, minimized;
    int (__cdecl *submit_bits)(const uint8_t* bits,uint32_t bytes);
} NmbTrackerState;

/* Optional private CONFIRM trial only. The receiver supplies its complete
   world-local table, starting with the registered source prefix. The host
   verifies that prefix before retaining a copy. The tail has no authority
   outside this world and never publishes a gameplay Region. Incompatible
   registrations use compatible=0 with empty arrays to preserve the record
   without issuing routes. Call once before the ordinary freeze. */
typedef struct NmbRegionArchive {
    NmbEnumArchive header;
    uint32_t region_version, registered_regions;
    int (__cdecl *freeze_regions)(uint32_t compatible,const NmbRegionAddition* table,uint32_t entries,
                                  const NmbEnumRoute* routes,uint32_t count);
} NmbRegionArchive;

/* Private combined CONFIRM. Copy Region, then ItemAllocation, then the
   ordinary record. World-only rows must never extend the asset tables. */
typedef struct NmbAllocationArchive {
    NmbRegionArchive regional;
    uint32_t allocation_version, registered_allocations;
    int (__cdecl *freeze_allocations)(uint32_t compatible,const NmbItemAllocationAddition* table,
                                     uint32_t entries,const NmbEnumRoute* routes,uint32_t count);
} NmbAllocationArchive;

/* Private fourth category. Supply the process prefix and the saved-only
   suffix after allocations. Only an incoming row can justify that suffix. */
typedef struct NmbFreeAreaArchive {
    NmbAllocationArchive combined;
    uint32_t free_area_version, registered_free_areas;
    int (__cdecl *freeze_free_areas)(uint32_t compatible,const NmbFreeAreaAddition* table,
                                     uint32_t entries,const NmbEnumRoute* routes,uint32_t count);
} NmbFreeAreaArchive;

/* PIN uses the same event capability with a larger value payload.
   header.size is sizeof(NmbEnumPin). Only copy_record and freeze are
   valid, once each, in that order. Return the complete owner record
   with zero routes. No table access or live registration is granted.
   owner and name are terminated UTF-8 ModID and ASCII Region name. */
typedef struct NmbEnumPin {
    NmbEnumArchive header;
    char owner[256], name[64];
    uint32_t peer, building;
    int32_t index;
    uint8_t left, production_chain;
    uint16_t reserved;
} NmbEnumPin;

/* Optional NMB_ENUM_PIN payload for an existing right-click menu.
   Both sizes must equal sizeof(NmbEnumWheel). A button edit changes
   just its GUID. Position is an opaque pair of native DWORDs. */
enum { NMB_WHEEL_BUTTON=1, NMB_WHEEL_POSITION=2 };
typedef struct NmbEnumWheel {
    NmbEnumPin target;
    uint32_t operation,reserved;
    uint64_t position;
} NmbEnumWheel;

static inline int NmbValidWheelEdit(const NmbEnumWheel* edit) {
    if (!edit || edit->reserved || edit->target.reserved || edit->target.left ||
        edit->target.production_chain) return 0;
    if (edit->operation==NMB_WHEEL_BUTTON)
        return edit->target.index>=0 && edit->target.index<9 && !edit->position;
    return edit->operation==NMB_WHEEL_POSITION && !edit->target.index && !edit->target.building;
}

/* NMB_ENUM_PIN with sizeof(NmbEnumMenu). The target contains only
   identity and peer. LOOKUP reads an existing row. DEFAULTS creates a
   missing one. REPAIR also checks existing choices once after loading.
   Values in each batch are ordered wheel, left bar, right bar. A missing
   default is different from a resolved building GUID of zero.
   After copy_record, fetch all nonempty defaults once, then optionally
   validate up to wheel GUIDs (1 valid, 0 absent, -1 abort). Submit one
   position and 9+left+right present buttons before freeze. LOOKUP must
   return the original record unchanged. All callbacks are synchronous. */
enum { NMB_MENU_LOOKUP=0, NMB_MENU_DEFAULTS=1, NMB_MENU_REPAIR=2 };
typedef struct NmbMenuButton {
    uint32_t building;
    uint8_t production_chain,present;
    uint16_t reserved;
} NmbMenuButton;
typedef struct NmbEnumMenu {
    NmbEnumPin target;
    uint32_t mode,wheel,left,right;
    int (__cdecl *defaults)(NmbMenuButton* out,uint32_t count);
    int (__cdecl *valid)(uint32_t guid);
    int (__cdecl *submit)(uint64_t position,const NmbMenuButton* buttons,uint32_t left,uint32_t right);
} NmbEnumMenu;

/* Optional NMB_ENUM_FIXED_MENU payload on a saved world, before publication.
   Copy once. For saved rows only, ask defaults once per ordinal (8..31)
   with NULL,0 and sizes[3] for wheel, left, right. 0 skips an unbound
   region, -1 aborts. On 1 fetch a nonempty result once at exact capacity.
   valid(guid) checks a nonzero existing wheel GUID (1 keep, 0 replace,
   -1 abort). Freeze one complete record without routes. Synchronous only. */
typedef struct NmbMenuRestore {
    NmbEnumArchive header;
    int (__cdecl *defaults)(uint32_t ordinal,uint32_t* sizes,NmbMenuButton* out,uint32_t capacity);
    int (__cdecl *valid)(uint32_t guid);
} NmbMenuRestore;

static inline int NmbRequestEnumArchive(const NmbApi* api,NmbPolicy callback,void* user) {
    if (!api || api->size < sizeof(NmbApi) || api->version != NMB_ABI_VERSION ||
        !api->find_capability || !api->subscribe || !callback) return 0;
    const NmbCapability* cap=api->find_capability(NMB_CAP_ENUM_ARCHIVE);
    if (!cap || cap->size < sizeof(NmbCapability) || !cap->id ||
        strcmp(cap->id,NMB_CAP_ENUM_ARCHIVE) || cap->state!=NMB_CAP_PREPARED ||
        cap->payload_version!=NMB_ENUM_ARCHIVE_VERSION || cap->allowed_votes!=NMB_VOTE_NONE) return 0;
    return api->subscribe(NMB_CAP_ENUM_ARCHIVE,callback,user);
}
