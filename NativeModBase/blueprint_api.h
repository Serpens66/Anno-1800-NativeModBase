#pragma once
#include <stdint.h>

/* Broad native predicates, not an AI-only event. No native object addresses
   cross this ABI. Each snapshot is valid only for its synchronous callback. */
#define NMB_CAP_TARGET_ELIGIBILITY "game.target_eligibility.v1"
#define NMB_CAP_OBJECT_STRENGTH "game.object_strength.v1"
#define NMB_CAP_DANGER_ACTIVATION "game.attacker_danger_activation.v1"

enum { NMB_OBJECT_STATE_BLUEPRINT = 0x20 };

typedef struct NmbTargetEligibility {
    uint32_t size;
    uint32_t state_known;
    uint32_t state_flags;
    uint32_t original_allowed;
    uint16_t participant;
    uint16_t reserved;
} NmbTargetEligibility;

typedef struct NmbObjectStrength {
    uint32_t size;
    uint32_t state_known;
    uint32_t state_flags;
    uint32_t mode;
    float original_strength;
} NmbObjectStrength;

/* Both events permit only NONE or DENY, OR-reduced by the host. DENY maps
   eligibility to false, strength to +0.0f. Original always executes once first;
   NONE preserves its exact result. One module cannot undo another's DENY.
   State flag semantics are audited per executable profile. Strength modes are
   native flags (bits 1/2), not an asset GUID, property or participant ID. */

/* Pre-producer event. DENY reduces only requested_active to zero; the native
   producer still executes once with its participant/force unchanged. It owns
   removal, repeat idempotence and state-change re-registration. NONE preserves
   every input. This capability covers all attackers, not only military AI. */
typedef struct NmbDangerActivation {
    uint32_t size;
    uint32_t state_known;
    uint32_t state_flags;
    uint32_t requested_active;
    uint16_t participant;
    uint8_t force;
    uint8_t reserved;
} NmbDangerActivation;
