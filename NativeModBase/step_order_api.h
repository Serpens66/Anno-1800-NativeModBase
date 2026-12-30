#pragma once
#include <stdint.h>

/* A simulation step computes every loaded session (map) in its own job. The
   last one to finish starts the job that closes the step. Vanilla marks the
   sessions as unfinished one by one while the first ones already run, and the
   displayed session last. A fast session can therefore still see the mark of
   the previous step and close the step too early. In multiplayer the computers
   then handle events in different steps.
   The event is sent once per step, before any session starts. DENY marks all
   sessions as unfinished at that point. Nothing else changes. */
#define NMB_CAP_STEP_ORDER "simulation.step_order.v1"
typedef struct NmbStepOrder {
    uint32_t size;
    uint32_t sessions;     /* sessions of this step */
    uint32_t finished;     /* still marked as finished by the previous step */
    uint32_t reserved;
} NmbStepOrder;
