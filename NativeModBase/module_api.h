#pragma once
#include <stdint.h>

/* Versioned C ABI: no STL, allocator ownership or trampolines cross it.
   api.h names the read-only events on this same registration path. */
enum { NMB_ABI_VERSION = 4, NMB_VOTE_NONE = 0, NMB_VOTE_DENY = 1, NMB_MAX_PAYLOAD = 512 };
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
enum { NMB_GROUP_UNKNOWN, NMB_GROUP_PENDING, NMB_GROUP_ACTIVE, NMB_GROUP_DISABLED, NMB_GROUP_REJECTED };
enum { NMB_I32_I32_I32 = 1, NMB_VOID_I32 = 2, NMB_GENERIC = 3 };
enum { NMB_EDIT_ARGS = 1, NMB_SKIP = 2, NMB_EDIT_RESULT = 4 };
typedef struct NmbCall {
    uint32_t size, signature, post, skipped;
    int32_t args[2], result;
    uint32_t has_result;
    uint64_t state; /* private to this participant and invocation */
} NmbCall;

/* An explicit replacement distinguishes an intentional zero from a missing result. */
static inline int NmbSkipWithResult(NmbCall* call,int32_t result) {
    if (!call || call->post || call->signature!=NMB_I32_I32_I32) return 0;
    call->result=result;
    call->has_result=call->skipped=1;
    return 1;
}
static inline int NmbSkip(NmbCall* call) {
    if (!call || call->post || call->signature!=NMB_VOID_I32) return 0;
    call->skipped=1;
    return 1;
}
typedef void (__cdecl *NmbCallback)(NmbCall*, void* user);
/* Win64 scalar signatures. Pointers default to nullness per callback.
   Scalars occupy their native low bytes with all unused bits zero. */
enum { NMB_VOID, NMB_BOOL, NMB_I8, NMB_U8, NMB_I16, NMB_U16, NMB_I32,
       NMB_U32, NMB_I64, NMB_U64, NMB_F32, NMB_F64, NMB_POINTER };
enum { NMB_MAX_ARGS=32, NMB_RESULT_SLOT=NMB_MAX_ARGS };
#define NMB_RESULT_BIT (UINT64_C(1) << NMB_RESULT_SLOT)
/* One bit per argument (0..31), bit 32 for the result. Any opt-in exposes
   the actual address. Read/write intent is cooperative, not a sandbox.
   replace controls the pointer value itself, independently of object writes. */
typedef struct NmbPointerAccess {
    uint64_t observe, read, write, replace;
} NmbPointerAccess;
typedef struct NmbSignature {
    uint32_t count, result, args[NMB_MAX_ARGS];
} NmbSignature;
typedef struct NmbFrame {
    uint32_t size, post, skipped, has_result;
    NmbSignature layout;
    uint64_t args[NMB_MAX_ARGS], result, state;
    NmbPointerAccess pointers;
    uint32_t permissions;
} NmbFrame;
typedef void (__cdecl *NmbValueCallback)(NmbFrame*, void* user);
typedef struct NmbDetour {
    uint32_t size, rva, signature, permissions;
    const char* sha256;
    const uint8_t* bytes;
    uint32_t length;
    const char* id;
    int32_t order;
    NmbCallback pre, post;
    void* user;
    /* NMB_GENERIC uses only before/after. Zero-initialize the whole descriptor. */
    NmbSignature layout;
    NmbValueCallback before, after;
    NmbPointerAccess pointers;
} NmbDetour;
typedef struct NmbHookStatus {
    uint32_t size, state, rva, signature;
    int32_t order;
    const char *owner, *group, *id, *reason;
    uint32_t installed, toggleable;
    uint64_t callback_faults;
    NmbPointerAccess pointers;
    uint64_t overlapping_writers;
} NmbHookStatus;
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
    /* During init, open a named group, register its requirements, then
       submit_group(1) or withdraw with submit_group(0). A nonzero token is
       process-local. Only use tokens returned to your own module. */
    uint64_t (__cdecl *begin_group)(const char* id);
    int (__cdecl *submit_group)(int accepted);
    uint32_t (__cdecl *group_status)(uint64_t token);
    int (__cdecl *set_enabled)(uint64_t token, int enabled);
    int (__cdecl *add_detour)(const NmbDetour*);
    /* Published after planning. Set out->size before calling hook_at.
       Host-owned strings remain valid until process exit. */
    uint32_t (__cdecl *hook_count)(void);
    int (__cdecl *hook_at)(uint32_t index, NmbHookStatus* out);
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
