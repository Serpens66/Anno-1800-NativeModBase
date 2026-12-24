#pragma once
#include <stdint.h>

/* Capability payload version 1. Host-owned scalar snapshots; no native pointer
   or allocator crosses the module ABI. DENY is monotonic across subscribers. */
#define NMB_CAP_CHAIN_REPLACEMENT "combat.status_chain_replacement.v1"
#define NMB_CAP_FIRE_RESERVATION "combat.fire_reservation.v1"
#define NMB_CAP_FIRE_TARGET "combat.fire_target.v1"
#define NMB_CAP_AREA_ONLY_FIRE "combat.area_only_fire.v1"
#define NMB_CAP_ORDERED_TARGET "combat.ordered_target.v1"
enum { NMB_ATTACK_HUNTER_AIRSHIP = 1, NMB_ATTACK_FLAK = 4 };

typedef struct NmbChainReplacement {
    uint32_t size;
    int32_t exclusive_group, current_step;
    uint32_t step_count;
    int32_t effect_guid;
    uint32_t reserved;
} NmbChainReplacement; /* DENY retires the old, already-ended chain once. */

typedef struct NmbFireTarget {
    uint32_t size, native_has_los, stationary, reserved;
} NmbFireTarget; /* DENY holds this tick's primary shot; it does not retarget. */

typedef struct NmbOrderedTarget {
    uint32_t size;
    int32_t attack_type;
    uint32_t attack_type_valid, native_can_attack;
} NmbOrderedTarget; /* DENY refuses this order before native queue mutation. */

/* Only successful primary/secondary mode-5 checks admitted solely by the
   untargeted column. DENY removes this firing permission, never the order.
   Override flags describe the first effective UseProjectile asset, not the
   action that installed it. No borrowed pointers or persisted state. */
typedef struct NmbAreaOnlyFire {
    uint32_t size;
    int32_t attack_type;
    uint32_t target_type, projectile_override;
    uint32_t override_is_item, override_is_buff;
} NmbAreaOnlyFire;

/* DENY releases only the local primary reservation for native fallback.
   No order, stored target or cooldown is changed by the vote. */
typedef struct NmbFireReservation {
    uint32_t size, slot, native_has_los, reserved;
} NmbFireReservation;

/* DENY excludes obstructed candidates only at an idle stationary search
   with at least one visible in-range alternative. No stored target changes. */
#define NMB_CAP_IDLE_SEARCH "combat.idle_search.v1"
typedef struct NmbIdleSearch {
    uint32_t size, candidates, visible, reserved;
} NmbIdleSearch;

/* Same count snapshot and vote as idle_search, exclusively for unassigned
   water movers. Shares the original ranker with the stationary capability. */
#define NMB_CAP_IDLE_WATER_SEARCH "combat.idle_water_search.v1"

/* NmbIdleSearch for mixed initial water searches only. DENY prefers visible
   in-range candidates when every distant entry is a stationary building
   without a current water firing cell. Never changes an existing order. */
#define NMB_CAP_IDLE_INLAND_SEARCH "combat.idle_inland_search.v1"

/* After native idle ranking, DENY substitutes the first verified visible
   alternative. One current water check at most, no changes to orders.
   sight_queries includes a local winner if its visibility was tested. */
#define NMB_CAP_IDLE_WINNER "combat.idle_winner.v1"
typedef struct NmbIdleWinner {
    uint32_t size, sight_queries, remote_building, reserved;
} NmbIdleWinner;
