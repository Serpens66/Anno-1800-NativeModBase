#pragma once
#include "match_api.h"
#include "enum_archive_api.h"

#define NMB_DIFFICULTY_VERSION 1u

/* Read a confirmed single-player world. Pass -1 for context only, or
   a DifficultyCategory ordinal (33..98 for Mod1..Mod66). The selection
   is the zero-based XML list position, independent of display order.
   Returns 0 for absent or unavailable data. No returned pointers. */
typedef struct NmbDifficultyResult {
    uint64_t generation;
    int32_t fresh, selection;
} NmbDifficultyResult;

typedef struct NmbDifficultyApiV1 {
    uint32_t size, version;
    int (__cdecl *read)(int32_t ordinal, NmbDifficultyResult* out);
} NmbDifficultyApiV1;

typedef struct NmbApiWithDifficulty {
    NmbApiWithMatch prefix;
    const NmbDifficultyApiV1* difficulty;
} NmbApiWithDifficulty;

static inline const NmbDifficultyApiV1* NmbGetDifficulty(const NmbApi* api) {
    const NmbDifficultyApiV1* table;
    if (!api || api->version != NMB_ABI_VERSION || api->size < sizeof(NmbApiWithDifficulty)) return 0;
    table = ((const NmbApiWithDifficulty*)api)->difficulty;
    if (!table || table->size < sizeof(*table) || table->version != NMB_DIFFICULTY_VERSION ||
        !table->read) return 0;
    return table;
}
