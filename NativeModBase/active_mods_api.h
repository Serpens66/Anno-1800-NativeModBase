#pragma once
#include "module_api.h"

#define NMB_CAP_ACTIVE_MODS "mods.active.v1"
#define NMB_ACTIVE_MODS_VERSION 1u

/* Sent after every complete modloader pass, on the loader's thread, with the
   mods the loader has selected, in its order. Modules can read their own data
   files from these mods. The first pass runs after module init, and players can
   change mods in the menu, so replace earlier data on every event. ZIP mods and
   incomplete passes are left out. Without the mod loader there is no event.
   mod() works only during the callback and returns 0 if a buffer is too small.
   Two peers can have different folders. Compare what you read, see match_api.h. */
typedef struct NmbActiveMods {
    uint32_t size, mods;
    int (__cdecl *mod)(uint32_t index, char* id, uint32_t id_bytes, wchar_t* root, uint32_t root_chars);
} NmbActiveMods;
