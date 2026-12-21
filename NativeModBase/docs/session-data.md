# Session data for native modules

Request `session_data.v1` through `session_data_api.h` once per group that needs access during module initialization. The C table is optional and its pointer remains valid for the loaded module. Subscribe to the gameplay event in that same group. With no explicit groups, subscriptions belong to the implicit default group. Sibling groups must request access separately. Shared detour callbacks cannot use this store. Registration is provisional until host activation. This works independently of NativeFixes. The host needs seven shared sites for storage alone. Requesting the DLC operation adds the deposit hooks once.

Each module has one versioned byte string per game session (region), keyed by its registered module ID. All requesting groups in the module share that record. Coordinate the schema and writes within the module. A mod could remember a regional configuration or the version of a migration. The host derives the key from the executing policy, including nested dispatch. No module ID, region pointer or filename is supplied by the caller. Native modules remain trusted code.

```c
#include "session_data_api.h"
static const NmbSessionDataApiV1* store;

/* Inside init, within the same group as the gameplay policy */
static int request_store(const NmbApi* api) {
    store = NmbRequestSessionData(api);
    return store != 0;
}

/* Within that policy, initialize once and preserve unknown versions. */
static void ensure_setting(void) {
    uint32_t schema = 0, length = 0;
    unsigned char setting = 0;
    uint32_t result = store->get(&schema, &setting, 1, &length);
    if (result == NMB_SESSION_MISSING) {
        setting = 7;
        if (store->put(1, &setting, 1) != NMB_SESSION_OK) return;
    } else if (result != NMB_SESSION_OK || schema != 1 || length != 1) {
        return;
    }
    /* Use the setting here. */
}
```

- A read returns MISSING for an absent key. A zero-capacity query returns BUFFER_SMALL and the required length and version for nonempty values. OK copies the value. A positive version can have zero bytes. Delete with `put(0, NULL, 0)`.
- UNAVAILABLE includes no unique current component, pending activation, invalid data, unsupported context and rejected writes. Do not initialize on this result. A policy outside a selected session may always see this result. The host makes no callbacks on behalf of this store during serialization.
- A successful put updates memory immediately. A later policy error or deny vote does not roll it back. Each operation is locked individually. A read followed by a write is not atomic. A worker copies the records for that component at serialization. No global snapshot, disk commit, whole-world load event or pre-job callback is implied.
- The independent `NmbSessionDataV1` attribute in `GameSessionManager/CSlotManager` uses the sorted NMB1 envelope. Limits are 1 MiB (1,048,576 bytes) per module, 128 records and 16 MiB (16,777,216 bytes) per region including 8 bytes plus 12 bytes and the ID length per record. These are inclusive upper bounds. Older hosts can reject a larger envelope and discard it on resave. Update all peers before using the larger budget. Valid records of absent mods survive while this carrier is active. A save without an active carrier or with rejected data can drop the field. Keep backups. The private ore field uses its original format for early reconstruction and quota checks.
- Multiplayer is experimental. The bytes travel with serialized session data if the recipient receives the same save. No live messaging, peer negotiation or conflict resolution is provided. Use identical mods and versions. Only write deterministic bytes from events whose execution and order agree on all peers. Local UI actions, clock time, pointer values and unsynchronized callbacks are unsuitable. The host does not certify individual events for lockstep.
- Offline fixtures cover both executable profiles, two modules, replacement, deletion, missing and ambiguous context, and a session with no deposits. Real gameplay callback coverage, reconnect, late join and live multiplayer remain unverified.
