#pragma once

#include "module_api.h"

#define NMB_CAP_SAVE_DATA "save_data"
#define NMB_SAVE_DATA_VERSION 1u
#define NMB_CAP_BEFORE_SAVE_JOBS "save.before_session_jobs.v1"
#define NMB_BEFORE_SAVE_JOBS_VERSION 1u

/* NmbEvent payload for a new snapshot on a supported route.
   Delivered once before any session save job for that snapshot is queued.
   Both IDs are process-local. Return NMB_VOTE_NONE. Observers may capture
   their own data synchronously. The event grants no gameplay access. */
typedef struct NmbBeforeSaveJobs {
    uint32_t size, reserved;
    uint64_t world_generation, snapshot_id;
} NmbBeforeSaveJobs;

enum {
    NMB_SAVE_DATA_MAX_MODULE_BYTES = 1024 * 1024,
    NMB_SAVE_DATA_MAX_ENVELOPE_BYTES = 16 * 1024 * 1024,
    NMB_SAVE_DATA_MISSING = 0,
    NMB_SAVE_DATA_PRESENT = 1,
    NMB_SAVE_DATA_UNREADABLE = 2,
    NMB_SAVE_DATA_KEEP = 0,
    NMB_SAVE_DATA_REPLACE = 1,
    NMB_SAVE_DATA_DELETE = 2
};

/* A world generation is local to this process. It is never a save key.
   A record contains the module's own payload version. Input bytes are
   borrowed for the synchronous callback and are read-only. */
typedef struct NmbSaveDataRecord {
    uint32_t size, status;
    uint64_t world_generation;
    uint32_t payload_version, payload_size;
    const void* payload;
    /* Capture uses the matching before-save snapshot ID. Load reports zero. */
    uint64_t snapshot_id;
} NmbSaveDataRecord;

/* Called at a host-coordinated load boundary with this module's record.
   The host also reports missing and rejected records, including for a new world. */
typedef void (__cdecl *NmbSaveDataLoad)(const NmbSaveDataRecord*, void* user);

/* Capture supplies a host-owned buffer and the previously loaded record.
   Write outputs only for REPLACE. The host checks both output values and
   copies the bytes before leaving the capture boundary. KEEP retains the
   previous record. DELETE explicitly removes it. */
typedef uint32_t (__cdecl *NmbSaveDataCapture)(const NmbSaveDataRecord*, void* destination,
    uint32_t capacity, uint32_t* payload_size, uint32_t* payload_version, void* user);

typedef struct NmbSaveDataApiV1 {
    uint32_t size, version;
    /* Once, synchronously within this module's init. The host derives the
       namespace from the registering module's identity. */
    int (__cdecl *register_callbacks)(NmbSaveDataLoad, NmbSaveDataCapture, void* user);
} NmbSaveDataApiV1;

/* Optional API-v1 tail. NmbApi itself and its size check stay compatible
   with existing hosts and consumers. */
typedef struct NmbApiWithSaveData {
    NmbApi base;
    const NmbSaveDataApiV1* save_data;
} NmbApiWithSaveData;

static inline const NmbSaveDataApiV1* NmbGetSaveDataApi(const NmbApi* api) {
    if (!api || api->version != NMB_ABI_VERSION || api->size < sizeof(NmbApiWithSaveData)) return 0;
    const NmbSaveDataApiV1* extension = ((const NmbApiWithSaveData*)api)->save_data;
    if (!extension || extension->size < sizeof(NmbSaveDataApiV1) ||
        extension->version != NMB_SAVE_DATA_VERSION || !extension->register_callbacks) return 0;
    return extension;
}
