#pragma once
#include <stdint.h>

/* A player conquers an island. Vanilla then destroys every building of the
   old owner. The event is sent before that, once per conquest. DENY keeps the
   buildings: the host gives them to the new owner first, so they keep their
   identity, modules and state. The kontor is always rebuilt by Vanilla.
   No event is sent if an AI or nobody is the new owner. Vanilla's own handling
   then stays in place. All peers of a multiplayer game must vote the same. */
#define NMB_CAP_TAKEOVER_BUILDINGS "area.takeover_buildings.v1"
/* Values of TakeOverTransformation. Vanilla implements only the first two. */
enum {
    NMB_TAKEOVER_DESTROY = 0, NMB_TAKEOVER_RUIN = 1, NMB_TAKEOVER_COPY = 2, NMB_TAKEOVER_DONT_TOUCH = 3
};
typedef struct NmbTakeoverBuildings {
    uint32_t size;
    uint16_t area;
    uint16_t old_owner, new_owner;  /* ParticipantID */
    uint16_t behaviour;             /* TakeoverBehaviour in the old owner's profile */
} NmbTakeoverBuildings;

/* Vanilla destroys the buildings of a conquered island and builds them anew if
   the behaviour is RuinState or if a building has an OwnerChangeTarget. The new
   modules, such as fields, have no main building then. The event is sent before
   the destruction if a player is the new owner and the buildings event got no
   DENY. DENY keeps the modules with their main buildings: for RuinState the
   host gives the buildings to the new owner and turns the same objects into
   ruins. Modules that Vanilla has to replace are attached after the rebuild.
   All peers of a multiplayer game must vote the same. */
#define NMB_CAP_TAKEOVER_MODULES "area.takeover_modules.v1"
typedef struct NmbTakeoverModules {
    uint32_t size;
    uint16_t area;
    uint16_t old_owner, new_owner;  /* ParticipantID */
    uint16_t behaviour;             /* TakeoverBehaviour in the old owner's profile */
    uint32_t ruins;                 /* buildings that can stay and become ruins */
    uint32_t modules;               /* modules that Vanilla rebuilds with their main building */
} NmbTakeoverModules;
