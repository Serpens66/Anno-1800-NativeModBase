#pragma once
#include <stdint.h>

/* Capability payload version 1. Host-owned scalar snapshots; no native pointer
   or allocator crosses the module ABI. DENY is monotonic across subscribers. */
#define NMB_CAP_CHAIN_REPLACEMENT "combat.status_chain_replacement.v1"
#define NMB_CAP_FIRE_TARGET "combat.fire_target.v1"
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
