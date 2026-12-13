#pragma once
#include <stdint.h>

/* Versioned C ABI: no STL, allocator ownership or native addresses cross it.
   api.h/AnnoHookModInit remains the unchanged legacy observer interface. */
enum { NMB_ABI_VERSION = 1, NMB_VOTE_NONE = 0, NMB_VOTE_DENY = 1, NMB_MAX_PAYLOAD = 512 };
enum { NMB_CAP_UNAVAILABLE = 0, NMB_CAP_PREPARED = 1, NMB_CAP_ACTIVE = 2 };
enum { NMB_EVIDENCE_STATIC = 1, NMB_EVIDENCE_OFFLINE = 2, NMB_EVIDENCE_LIVE = 4 };

typedef struct NmbHostInfo {
    uint32_t size, abi_version;
    const char* host_version;
    const char* profile_id;
    const char* executable_sha256;
    const char* executable_version;
    uint32_t multiplayer_supported, reserved;
} NmbHostInfo;

typedef struct NmbCapability {
    uint32_t size, state;
    const char* id;
    uint32_t payload_version, allowed_votes, evidence, reserved;
    const char* limitation;
} NmbCapability;

typedef struct NmbEvent {
    uint32_t size, payload_size;
    const char* capability;
    uint64_t sequence;
    /* Isolated value copy, at most NMB_MAX_PAYLOAD bytes, borrowed for this
       callback only. Mutating it discards this callback's vote and is logged. */
    const void* payload;
} NmbEvent;

/* Votes are OR-reduced: no subscriber can undo another's denial. Invalid votes
   and C++ exceptions contribute nothing and are counted. */
typedef uint32_t (__cdecl *NmbPolicy)(const NmbEvent*, void* user);
typedef struct NmbApi {
    uint32_t size, version;
    const NmbHostInfo* (__cdecl *host_info)(void);
    uint32_t (__cdecl *capability_count)(void);
    const NmbCapability* (__cdecl *capability_at)(uint32_t index);
    const NmbCapability* (__cdecl *find_capability)(const char* id);
    /* Only valid synchronously within this module's init transaction. */
    int (__cdecl *subscribe)(const char* capability, NmbPolicy policy, void* user);
    void (__cdecl *log)(const char* message);
    /* Global activation state; descriptor addresses are stable. Dependency
       availability is finalized after registration, before activation. */
    uint32_t (__cdecl *activation_state)(void);
} NmbApi;

/* Optional export NativeModBaseCheckHooksV1. Explicit in-process diagnostics
   outside the loader lock. Returns mismatches (including unreadable spans),
   or UINT32_MAX when no complete check is available. The host checks only its
   own published writes and reports disagreements without rewriting code. */
typedef uint32_t (__cdecl *NmbCheckHooksV1)(void);

typedef int (__cdecl *NmbInit)(const NmbApi*);
typedef struct NmbModule {
    uint32_t size, min_abi, max_abi, reserved;
    const char* id;
    const char* version;
    NmbInit init;
} NmbModule;

/* Export: const NmbModule* __cdecl NativeModDescribe(void). Registration must
   not start workers or mutate game state. Accepted modules stay loaded until
   process exit. Live unloading is unsupported. */
typedef const NmbModule* (__cdecl *NmbDescribe)(void);
