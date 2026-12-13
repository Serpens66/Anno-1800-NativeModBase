# Python quest and unlock events: scalars, copied records and Lua boundaries

This continues [the earlier payload inventory](python-event-payloads.md) on executable SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`. RVAs are for that Ubisoft image only. [The new receipt](baseline/evidence/python-quest-unlock-events-20261213.json) pins current native instructions/data and actual Binary Ninja Pseudo C/MLIL SSA exports. The [common list lifecycle](event-update-foundations.md) remains in force. No game operation, interpreter or event callback was executed.

## The important distinction: not every callback receives a payload object

`onQuestStarted` and `onQuestResolved` each deliver **one Python integer**, after sign-extending the native EDX DWORD. Their selected invokers call the original import cell `0x4EC7388`, independently identified as `PyLong_FromSsize_t`. They do not use the RTTI object converter that is still unresolved for several other events. The generic one-argument tuple/handler helper then passes that integer to each Python callable. A quest context object with guessed `.questGUID` or `.participantID` members is therefore the wrong shape for these two inspected paths.

| Attribute | Key | Wrapper vtable | Subscribe / unsubscribe | Python invoker | Callback argument |
| --- | ---: | --- | --- | --- | --- |
| `Anno6.GameEvents.onQuestStarted` |19| `0x517D0F0` | `0x1605CD0` / `0x1605C60` | `0x1609D10` | One Python int, signed native32 value. |
| `Anno6.GameEvents.onQuestResolved` |20| `0x517D0D0` | `0x1605AB0` / `0x1605A40` | `0x1609B60` | One Python int, signed native32 value. |
| `Anno6.GameEvents.onQuestObjectCollected` |23| `0x517D070` | `0x1605450` / `0x16053E0` | `0x1609600` | One typed conversion attempted; selected mode3 copier snapshots28 bytes. Public fields/type registration remain unresolved. |
| `Anno6.GameEvents.onGUIDUnlocked` |30| `0x517CFD0` | `0x16049B0` / `0x1604940` | `0x1608C00` | One typed conversion attempted; selected mode3 copier snapshots8 bytes. Public fields/type registration remain unresolved. |

The map constructor `0x15F80A0` joins each key to that vtable. Each vtable's `+8`/`+0x10` slots select subscription/removal. Subscribers install the corresponding invoker and the existing captured-receiver thunk `0x1FCDC0` into32-byte callback descriptors. Registry keys are respectively `0x62BD688`, `0x62BD6A0`, `0x62BD6E8` and `0x62BD790`. Immediate append and deferred registration branches remain separate; merely reading a getter does not establish that deferred work is already processed.

All four selected invokers acquire the GIL, check/re-arm the subscription, read the initial handler count, detach an empty list and use the same one-argument invocation helper `0x161F5C0`. Normal cleanup decrefs temporaries and releases the GIL. Initial-count iteration, error containment, reentrancy, thread, teardown and multiplayer constraints are not newly certified. Receiving an integer removes one payload-RTTI prerequisite; it does not certify overall live delivery.

## Quest start and resolution: where the integer comes from

The diagnostic-identified `CQuestManager::OnStartQuest` path at `0x9C3B00` and `CQuestManager::OnEndQuest` at `0x9C44C0` read the runtime quest object's DWORD `+0x238`, copy the matching registry callback descriptors through `0xD2F00` and pass that DWORD in EDX to each descriptor thunk. The registered Python invoker sign-extends exactly that value before constructing the Python int.

The input is therefore a **runtime quest value at+0x238**, not a whole quest object and not a participant argument. The same producer independently reads the authored/configuration identity through runtime `+0x1E8`; those sources must not be conflated. The initializer/serializer that assigns `+0x238` and its full ID namespace remain open. Do not silently label it an Asset GUID, full64 OID, root-condition UniqueID or dense index. `onQuestResolved` does not add a success/failure result parameter: the inspected callback receives only this one integer, while the enclosing OnEndQuest has other work and guards.

The start producer requires its current-context lookup and nonnull runtime/configuration before the selected branch; end rejects a null runtime or missing configuration. Both perform additional manager/container/effect work outside the event emission. This chapter audits the emission boundary and its source/read/dispatch, not all quest-state transitions or a safe callable ABI for either manager routine. The event belongs to the active native processing context; its integer alone does not carry a proven participant/session scope.

A proposed diagnostic callback can accept a scalar without inventing fields:

    import Anno6
    quest_values = []

    def remember_started(quest_value):
        quest_values.append(quest_value)

    Anno6.GameEvents.onQuestStarted.append(remember_started)

This is supported by static callback shape and the existing `.append` registration mechanism, not a performed runtime test. Reacquire the event property when registering; remove only the owned callable. Do not call quest mutations from a callback until their context, scheduling and recursion contracts are audited.

## Quest-object collection: an exact28-byte native snapshot

Invoker `0x1609600` supplies RTTI `0x5F65970` to lookup `0x209F70` and mode3 with copy callback `0x16386C0` to `0x209B80`. The copier allocates `0x1C` bytes and copies16 bytes, then8, then4. The actual instructions establish28 bytes; Binary Ninja's inferred `int128_t*` pseudo-indexing must not be interpreted as a32-byte write.

Diagnostic-identified `CPropertyCollectable::FireCollectEvent` at `0xD206C0` is a selected producer. It requires owner component selector `0x136`, iterates its DWORD list and emits once per entry through registry key `0x62BD6E8`. The record starts at stack `rsp+0x48`:

| Native payload offset | Width / source | Established meaning and limit |
| --- | --- | --- |
| `+0` | DWORD from component list `+0x18..+0x20` | One configured-list value; exact GUID/quest/index namespace remains open. |
| `+4` | QWORD from owning object's `+0x28` | Full live OID, joined to the [existing object-identity audit](object-component-foundations.md); not an Asset GUID. |
| `+0xC` | DWORD from owning object's `+8` | Exact owner field origin; its full definition/namespace contract is not newly assigned here. |
| `+0x10` | BYTE written1 | A fixed flag in the constructed record; public semantic name remains unknown. |
| `+0x14` | QWORD forwarded from incoming RDX | Full second argument preserved; its identity domain/lifetime is unclosed. |

Some writes include adjacent padding. No semantic field is inferred from uninitialized/padding bytes. Byte-copy ownership does not prove that every qword is a safe long-lived scalar handle. In particular, do not rename the last argument collector/object/participant merely from this event's name.

The current direct-RIP reference inventory has only the invoker reference for this RTTI. No public Python class/member registration is established by that bounded search. Missing-type lookup reports the already audited `Unregistered type : ` error. Thus the raw native record is useful for a future typed host adapter, but `.objectID`, `.questGUID`, `.collectorID` and similar Python attributes are not supported conclusions. Copying is conditional on successful registered conversion, not proof it succeeds in a live game.

## GUID unlock: relate the event to the actual lock transition

The selected emitter is already-audited low-level `0xFFE400` ([lock-map contract](unlock-state.md)). Missing entries and already-unlocked states can return without a transition/emission. On its changed-state path it either writes state2 or removes the ordinary locked entry; subsequent guarded telemetry/notification work is distinct from this event. It then builds a record, snapshots the `0x62BD790` callbacks and invokes each with the record address:

| Native payload offset | Source | Limit |
| --- | --- | --- |
| `+0` | Input GUID DWORD EDX, preserved in EDI | Definition identity for the inspected unlock operation. |
| `+4` | Forwarded input R8W selector |16-bit scoped/context selector; not the LockScope enum, Python registry key or full OID. Its complete public naming/sentinel policy remains qualified by the unlock audit. |

Invoker `0x1608C00` uses RTTI `0x5F659A8`, mode3 and the existing8-byte copier `0x13A5790`. The copier's historical camera-oriented analyst name is descriptive, not a camera-only ABI: the exact same byte-copy routine is supplied here for a different type. Native record storage has padding beyond the established DWORD/WORD; do not infer two32-bit fields or public `.GUID`/`.participantID` properties. The RTTI direct-RIP search again finds only the selected invoker, leaving indirect registration possible and public converter/member availability unresolved.

This is the immediate typed native GUID-unlock notification, not the later `CUnlockData_Unlock` tracking-event batch. The [telemetry audit](unlock-lifecycle.md) has its own queue, batching and downstream limitations. Receiving an event also does not acknowledge every public unlock command: higher routers can reject, select other scopes, or skip duplicate mutations before reaching this low-level emitter.

## Lua connection and extension reuse

The same native descriptor mechanism could carry language-specific subscribers, but the inspected Python registration is not itself a Lua callback. Existing Lua OnSessionLoad/OnSessionLoaded/OnSessionEnter/OnCameraSequenceEnd/OnLeaveUIState adapters remain separately audited in [event foundations](event-update-foundations.md#native-to-lua-adapters-have-event-specific-arguments). Their argument shapes must not be copied by name into these quest/unlock events.

No matching quest/unlock `event.On...` adapter was established in this selected audit or the passive Lua capture. That capture includes a dynamic event metatable and is not an exhaustive evaluated event inventory; absence does not prove that Lua cannot expose the same native operation or an XML/TextSource route. For future extension, the concrete reuse point is the proved typed registry and producer boundary, with a separate Lua adapter: push the two quest scalar values using the correct signed32 interpretation; for collection/unlock expose explicitly copied validated values only after the remaining ID and lifetime contracts close. Do not add a Lua table name and assume it subscribes the native event.

Remaining work: identify the runtime quest+0x238 writer/serializer; prove indirect RTTI registration or missing converters for collection/unlock; close the collection list and incoming-qword domains; public member binding; context/thread/authority, callback errors and teardown; live/save/MP acceptance. Original historical sources remain exact; this chapter is an additive refinement.
