#pragma once
#include <stdint.h>

/* Vanilla starts the first modloader pass of a process once, in the update
   that sees "connected to mod.io" as a new state. The same update first handles
   finished mod.io requests. An account check answered by then replaces the
   state, and the pass never starts. The event is sent in exactly that update,
   before the requests are handled. DENY keeps them for the next update. No
   request is dropped and no pass is started by the host. */
#define NMB_CAP_FIRST_MOD_PASS "startup.first_mod_pass.v1"
typedef struct NmbFirstModPass {
    uint32_t size;
    uint32_t requests;     /* waiting mod.io requests */
    uint32_t answered;     /* 1 if the first one is done: Vanilla would lose the pass */
    uint32_t reserved;
} NmbFirstModPass;
