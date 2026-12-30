#pragma once
#include <stdint.h>

/* The game pauses itself while it loads and until "Set sail". Vanilla marks
   these requests as single player only, so a multiplayer match already runs
   behind the loading screen.
   The event is sent on the computer that asks for the pause, only in a
   multiplayer match. DENY keeps the pause: the host sends Vanilla's own request
   that is valid in multiplayer. It reaches every computer in the same step.
   "Set sail" ends the pause for everyone, as Vanilla's pause key does.
   Pauses of other menus are not reported and stay single player only. */
#define NMB_CAP_LOADING_PAUSE "simulation.loading_pause.v1"
enum {
    NMB_LOADING_PAUSE_LOADER=1,    /* the match starts to load */
    NMB_LOADING_PAUSE_SCREEN=2     /* loaded, the screen waits for "Set sail" */
};
typedef struct NmbLoadingPause {
    uint32_t size;
    uint32_t stage;
} NmbLoadingPause;
