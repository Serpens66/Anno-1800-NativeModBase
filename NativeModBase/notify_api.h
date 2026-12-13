#pragma once
#include <stdint.h>

#define NMB_CAP_MOVING_NOTIFICATION_TARGET "notification.moving_target_duplicate.v1"

/* Value snapshot; no game pointer crosses the ABI. A DENY vote denies using a
   moving object's old jump coordinates as a distinct notification identity.
   The host only normalizes a comparison-local view. Native object/session,
   metadata, notification matching, configured cooldown and expiry remain in
   control. This is not a global notification suppression/cooldown service. */
typedef struct NmbMovingNotificationTarget {
    uint32_t size, notification_guid;
    uint64_t object_id;
    uint32_t session_guid;
    uint16_t recipient_id, reserved;
} NmbMovingNotificationTarget;
