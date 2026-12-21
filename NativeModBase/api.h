#pragma once
#include <stdint.h>

// Both observation capabilities use NmbApi::subscribe and accept no votes.
// Payload: uint32_t notification GUID, zero for the loader pass. Use the
// NmbEvent sequence to correlate observations of the same invocation.
#define NMB_CAP_LOADER_PASS "observer.loader.v1"
#define NMB_CAP_ATTACK_NOTIFICATION "observer.attack.v1"

enum {
    ANNO_HOOK_MOD_LOADER_PASS = 1,
    ANNO_HOOK_ATTACK_NOTIFICATION = 2,
};
