#pragma once
#include "save_data_api.h"

#define NMB_CAP_SESSION_DATA "session_data.v1"
#define NMB_SESSION_DATA_VERSION 1u

enum NmbSessionResult {
    NMB_SESSION_UNAVAILABLE = 0, NMB_SESSION_MISSING = 1,
    NMB_SESSION_OK = 2, NMB_SESSION_BUFFER_SMALL = 3
};

/* Only during this module's policy callback in a unique active session.
   No borrowed output, implicit load notification or live replication.
   put(0, NULL, 0) deletes. Use synchronized events for simulation data. */
typedef struct NmbSessionDataApiV1 {
    uint32_t size, version;
    uint32_t (__cdecl *get)(uint32_t* version, void* bytes, uint32_t capacity, uint32_t* length);
    uint32_t (__cdecl *put)(uint32_t version, const void* bytes, uint32_t length);
} NmbSessionDataApiV1;

typedef struct NmbApiWithSessionData {
    NmbApiWithSaveData prefix;
    const NmbSessionDataApiV1* session_data;
} NmbApiWithSessionData;

static inline uint32_t __cdecl NmbSessionNoVote(const NmbEvent* event, void* user) {
    (void)event;
    (void)user;
    return NMB_VOTE_NONE;
}

/* Once during init, alongside an ordinary gameplay policy subscription. */
static inline const NmbSessionDataApiV1* NmbRequestSessionData(const NmbApi* api) {
    const NmbSessionDataApiV1* table;
    if (!api || api->version != NMB_ABI_VERSION || api->size < sizeof(NmbApiWithSessionData)
        || !api->subscribe) return 0;
    table = ((const NmbApiWithSessionData*)api)->session_data;
    if (!table || table->size < sizeof(*table) || table->version != NMB_SESSION_DATA_VERSION ||
        !table->get || !table->put || !api->subscribe(NMB_CAP_SESSION_DATA,NmbSessionNoVote,0)) return 0;
    return table;
}
