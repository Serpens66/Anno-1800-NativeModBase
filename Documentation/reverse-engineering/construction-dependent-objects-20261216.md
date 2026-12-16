# AI construction: missing world events and dependent-object retirement (2026-12-16)


Maintained evidence: [consolidated receipt](../reference/combat-construction-readiness-20261216.json), [validation](../reference/validation/combat-construction-readiness-20261216.json). The named raw subpacket receipt is retained locally under ignored task output and embedded with its digest in the portable consolidated receipt; no access to that local directory is required to read this contract. Read the [failure reconciliation contract](construction-failure-reconciliation-20261216.md).

Documentation-only support for the Both construction audit. Addresses below are original Ubisoft image RVAs, image base `0x140000000`, SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`. Fresh read-only Binary Ninja Free 6.0.10905 Pseudo C was checked against original PE instructions and complete unwind-owner fragments. No native-body/game/save/MP execution, implementation, patched image, or hook acceptance is claimed. `children-receipt.json` seals the evidence. The previous failure/lifecycle and 2026-12-15 construction-notification chapters supply the physical factory and collector contracts; this packet closes the downstream dependent-object behavior.

## Result

A failed physical construction is not automatically equivalent to cancelling its speculative AI construction. A particularly concrete gap is now closed: **world-originated removal deliberately calls the hierarchy updater with recursion disabled**, whereas planned removal enables it. A failed new parent can therefore leave unspawned dependent objects in the AI model after the parent has received normal ADD/REMOVE notifications. An early parent failure with no OnCreate notification leaves the parent as well. This follows positive flag, branch, pending-consumption, and expected-timeout instructions, rather than absence of a rollback call in one wrapper.

## Publication happens before physical construction

`1492B00` builds the common `0x30`-byte AI object record. Relevant fields are opcode BYTE `+0`, session WORD `+2`, GUID DWORD `+4`, variant DWORD `+8`, XY DWORDs `+C/+10`, orientation DWORD `+14`, participant WORD `+18`, virtual OID QWORD `+20`, parent virtual OID QWORD `+28`. Do not substitute physical OIDs for these virtual IDs. `data_1462BDD98` is the invalid parent/OID sentinel at this boundary; compare with that value, not an assumed integer zero.

When command `+180` bit0 is clear, the main row is published to `1493820(owner,row,1)` and `1A283B0(*(owner+50),row,0,GUID-cache)` before physical flush. An ADD allocates `owner+308` and increments it. Main row parent is the invalid sentinel. The contained vector begins at command `+38`, has inline capacity ten, DWORD count at vector `+140` (command `+178`), and `0x20`-byte elements. Element `+8` is GUID, `+C` variant, `+10/+14` XY and BYTE `+18` orientation; the element begins eight bytes before the loop's `r12` pointer. Each contained ADD allocates another virtual OID and publishes the same common row with parent `+28` equal to the returned main virtual OID. Original `1492F4B..1492F82` and `1493036..14930CD` fix these widths and offsets; the decompiler's `rax_39[0x28]` is a QWORD-pointer indexing artifact, not count at byte `+28`.

`1493820` owns two hierarchy indices directly on the construction owner:

| Offset | Key and payload | Mutation |
| --- | --- | --- |
| `+248` | Parent virtual OID -> vector of child virtual OIDs; node key `+10`, vector begin/end/capacity `+18/+20/+28` | ADD with non-sentinel parent inserts/finds via `14A1220`, appends child OID. |
| `+288` | Child virtual OID -> parent virtual OID; node key `+10`, value `+18` | Same ADD publishes reverse binding via `149F2D0`. |

These are virtual hierarchy indices, not the physical module system's parent binding. Merely producing the contained rows publishes them; successful child creation is not a prerequisite. `1A283B0` also dispatches opcode0 to retained-model creation `146C3D0`, opcode1 to retained-model removal `146C610`, and opcode2 through remove/re-add; it selects the retained session entry by record WORD `+2`. The fresh wrapper evidence fixes which state transition is called; the prior retained-state chapter owns the deeper GUID-count/grid internals.

## Physical flush and the dependent-parent miss

`1491630` first processes removal rows. Its ordinary add/change passes wait for expected-object begin `owner+200` to equal end `+208`. It then attempts roots before dependents using a temporary sorted `0x10`-byte pair vector. Root ADDs have sentinel parent; dependent ADDs have a non-sentinel parent. `1492370` performs these steps:

1. Copy the full `0x30`-byte row into expected-object vector `+200/+208` **before** testing opcode or resolving a parent (`1492385..14923CF`). This expected row therefore does not certify that the factory was called.
2. A root calls `1494180(..., parentWorldOID=0)`. Only a non-null return inserts virtual OID -> returned object's world OID (`object+28`) into the temporary mapping vector.
3. A dependent searches that temporary map for its parent virtual OID. If absent it scans persistent mapping `owner+2D0`: nodes hold world OID at `+10`, virtual OID at `+18`.
4. If both searches fail, resolved world parent is zero and execution skips `1494180` entirely. If nonzero, `1494180(owner,row,resolvedWorldParent)` is called. The dependent branch does not publish its own return into the root temporary map.
5. The caller consumes the pending row after `1492370` returns, regardless of factory success or whether there was a call at all. For dependents, original `1491922` calls the attempt; `1491927..149194F` copies the last pending row into the slot and decreases pending end `+1D8` by `0x30`, with no success test in between.

Consequently a new root that returns null creates no temporary success mapping. Its unspawned children still enter the expected vector, are removed from the pending vector, and receive no physical factory invocation and no possible physical OnCreate/OnRemove event of their own. This is a consumed attempt, **not an automatic pending retry**. A previously existing valid parent mapping is an explicit exception to the missing-parent premise; do not generalize every null root return into every dependent miss.

## Planned recursive removal versus actual world removal

`1493820` opcode1 first looks up its OID in parent->children `+248`. If it finds a parent node, it tests the third argument. With third argument zero it jumps directly to the epilogue (`149388B` tests saved `r8b`, `149388E` branches to `1493D32`). No child recursion occurs on that path.

With third argument one, it obtains the retained session entry through `1A289C0`, takes the state pointer at entry `+10`, copies the child-OID vector before mutation, then looks up each full virtual child OID in the retained state's object map at `+50`. Existing child records are turned into removal commands by `14550E0` and recursively passed to `1492B00`. The copied vector prevents the child iteration from being invalidated by leaf cleanup. Missing retained entries/child records are skip cases, not synthetic remove notifications.

A child/leaf removal whose OID is not itself a parent key follows separate cleanup. Only cached construction kinds `3` or `D` take that reverse-hierarchy cleanup branch: find and erase child->parent `+288`, swap-remove the child from the parent's `+248` vector, and destroy/erase the parent node if the vector becomes empty. Do not equate opcode1 with unconditional cleanup of both hierarchy maps; the kind and parent-found branches are different.

The actual arguments are now established end to end:

| Producer | Exact original witness | Consequence |
| --- | --- | --- |
| Planned root/contained processing in `1492B00` | `1492C6F: mov r8b,1` before call at `1492C79`; `14930AB: mov r8b,1` before `14930B5` | Planned removal can recursively schedule child retirement. |
| Actual world collector path `148CEF0 -> 148D4D0` | `148DA86: xor r9d,r9d`; `148DA89: xor r8d,r8d`; call `148CC00` at `148DA94` | Both wrapper flags are zero. |
| Original thunk `148CC00` | `E9 AB 4C 92 05` -> `6DB18B0` | Resolve this original stub before trusting the wrapper's decompiler. |
| Real wrapper `6DB18B0` | `6DB18D7` tests `r9b`; zero branches directly to `6DB1A07: call1493820`, with input `r8` untouched | Actual event calls `1493820(owner,row,0)`, then updates only that row through `1A283B0(...,scheduleFlag=0,...)`. |

Thus an admitted, unmatched world REMOVE routed through148D4D0 for a parent with a nonempty `+248` hierarchy **retires that parent's retained row but does not recursively retire unspawned children**. The map-lookup success and false recursion flag positively select this path. An actual spawned child can later receive its own physical removal and, for kinds3/D, clean its leaf link; an unspawned child cannot do so by world notification.

## Failure outcomes and progress after the wait

| Case | Physical events | AI consequence from the traced paths |
| --- | --- | --- |
| Early new-root factory failure before Building OnCreate | No root ADD/REMOVE notification; root return null; dependent factory skipped if no existing binding | Speculative root and children remain; attempted pending rows are consumed; expected rows remain until matching events or timeout. |
| Late initialized root failure returning null after normal OnCreate | Ordinary root ADD snapshot followed by ordinary root REMOVE; no temporary success pair from the null return | Root may reconcile through the actual collector, but parent REMOVE uses recursion0. Children that were not spawned retain their speculative rows and links. Normal ADD/REMOVE is not a substitute for planned recursive cancellation. |
| Dependent factory called and succeeds | Its own ordinary ADD can reconcile it | This is distinct from resolving the parent successfully; retain each child's actual result/event independently. |
| Explicit planned removal of known parent with recursion enabled | Recursive removal commands are generated for retained children | This is the native hierarchy retirement route; it must not be inferred to run merely because a factory returned null. |

Expected timeout is only a wait escape. In `14554D0`, when the inspected blocked/active handler branch increments its counter past `0x14` (21 admitted iterations), `1455E94..1455EAF` assign expected-object end `+208 = +200` and expected-street end `+220 = +218`, then clear the counter. This path does not emit opcode1, clear hierarchy `+248/+288`, recreate pending rows, or refund resources. It is not necessarily 21 frames or seconds; only admitted iterations of that branch count.

The scheduler can continue after that wait clears, but this does not repair virtual records. New ordinary ADD commands allocate a new monotonically incremented `+308` OID; they do not reuse the failed OID by GUID. The count consumer `1B9C8E0` reads its local per-GUID count, adds a positive global scheduled-GUID count divided by active area count when applicable, and does not consult the expected-vector completion status. `1467DC0` produces candidate GUID/count from the selected combat config and feeds the existing candidate-count route. Therefore retained speculative state can still affect later demand after expected rows are discarded. The exact numerical effect is conditional on the object's retained-count classification and the candidate route; no universal claim that every contained module consumes one defense quota is made.

## Reset and archive are separate contracts

A broad reset exists: `148ABB0` calls retained-manager reset `1A27370`, clears extensive planner/resource/base structures, and with its input flag false additionally resets `+308=1`, clears pending/expected endpoints, clears persistent mapping `+2C8`, parent->children `+248`, and child->parent `+288`. The original explicit flag branch `148AC90..148AD21` proves that hierarchy clearing is conditional. The direct wrapper `1455410` delegates its incoming reset flag after its worker wait; `D3AAF0` also forwards its incoming flag. These observations identify an explicit reset lifecycle, **not a per-build failure rollback**. No reset call is synthesized by expected timeout or the missing-parent branch.

The construction archive `148BAB0` independently serializes `FinalizeBuildings` (`+1D0`), `FinalizeBridges` (`+1E8`), `ExpectedStreetChanges` (`+218`), `ExpectedObjectChanges` (`+200`), `ExpectedBridgeChanges` (`+230`), and `NextObjectID` (`+308`). Original `148C683..148C6BB` passes exact pointers `owner+248` and `owner+288` to the two hierarchy read/write pairs:

- `14C8AF0` reads literal `BuildingsToModules`, inserts parent nodes through `14A1220`, and reads child vectors via `14D05A0`; opposite branch uses `14C9430`.
- `14C9D60` reads literal `ModulesToParent`, inserts reverse-map nodes through `14D2560`, and reads their QWORD parent value; opposite branch uses `14CA6A0`, whose fresh export writes the same literal and iterates node keys/values.

Both maps are actual archive fields, not transient scratch assumed to disappear after a wait. This packet establishes the archive fields and their read/write routing. It does **not** certify that every outer load/rebuild lifecycle preserves stale rows, or that reload is a supported repair. The full outer session load/migration sequence was not executed or exhaustively traced.

## Contract for future Both implementation work

A future dual Ground/Air decision must attach both decisions to the same physical transaction and the same virtual object identity. It must distinguish: speculative row publication, physical attempt, world event publication, and expected acknowledgement. A failed new parent requires explicit handling of already-published contained rows and hierarchy; removing only an expected row or trusting normal parent REMOVE is insufficient on the proven recursion0 path. Preserve successful independent children/old-parent mappings and the ordinary world event route; a global reset is not a transaction rollback. Resource amounts and native refund ownership belong to the separate refund audit and are not inferred from expected-vector clearing.

Useful verification scenarios for another implementation chat: early no-OnCreate parent failure; late null after ADD then REMOVE; missing-parent child with no factory call; one successful child and one skipped/failed child; parent recursion with kinds3/D leaves; delayed child notifications after timeout; explicit reset flag true/false; save/reload of a still-pending hierarchy. These are unexecuted acceptance scenarios, not tests reported as passed.
