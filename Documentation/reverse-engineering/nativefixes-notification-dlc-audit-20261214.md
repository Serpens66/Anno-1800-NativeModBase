# NativeFixes notification and DLC review, 2026-12-14

This read-only follow-up reviews the current `NotificationIdentity` and opt-in `DlcSlotOrePersistence` consumers against their actual host adapters and selected Vanilla bodies. It adds static contracts, not game acceptance. Start with the [review map](nativefixes-vanilla-review-20261214.md); preserve the historical [notification correction](attack-notification-followup.md) and [DLC lifecycle audit](dlc-slot-vanilla-lifecycle-audit.md).

## Evidence and bounds

The [receipt](../reference/nativefixes-notification-dlc-audit-20261214.json) pins the reviewed current source bytes, full executable hashes, independent instruction spans, current five-file XML fingerprints and twelve complete Binary Ninja outputs. Ubisoft is SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version `21.35902.2.34203`; the retained Steam reference is `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7`, raw version `21.35902.2.34201`. Locations below are RVAs, not absolute addresses. Current sources were uncommitted local inputs; the receipt identifies those exact bytes without claiming they are published.

Binary Ninja Free6.0.10905 native MCP supplied full Ubisoft Pseudo C for notification tick, acceptance, fight tick/update/producer, CQC/jump comparison, DLC driver, ChangeGUID and a selected helper, plus MLIL SSA for both manager ticks. Capstone independently decoded 1,606 selected Ubisoft and 958 Steam instructions. The newly closed fight-record timing below is **Ubisoft-only**; this pass does not transfer it to Steam through a guessed relocation. A request to decompile `26D6AB` returned function-not-found: this is a split fragment, not evidence of a separate function. The successful full driver query was `26CCF0`.

Generated requests, exports and extracts are local-only under `ModDrafts/NativeFixes-Vanilla-Audit-20261214/out/`. User-supplied executable/data paths resolve through [local configuration](../setup.md). This pass executed no native game body, mod, save or multiplayer test. Earlier original-code fixtures and game observations retain their own dates and scope.

## Notifications: four distinct gates

The chain is damage/fight state → dispatch attempt → notification-manager acceptance → UI/audio. A fix to one comparison does not imply all four stages have been tested. The [earlier combat audit](vanilla-combat-bug-followup.md#attack-notification-production-matching-and-blocking) supplies the broader producer/consumer trace.

| Stage | Native contract | Consequence for the current fix |
| --- | --- | --- |
| Fight warning | `8B5B80` uses object/fight mapping and per-fight notification state before dispatching. | A fight's lifetime is a different mechanism from notification duplicate matching. Non-war per-hit recreation remains unproved. |
| Delivery | Direct and queued requests converge at `96B5C0/96EF10`; incoming packed GUID32 at `+0`, full OID64 at `+4`, recipient WORD at `+C`. | The host's nested TLS scope surrounds this synchronous consumer only. The WORD is not an island ID. |
| Acceptance | `3D09A0/3D3C90` checks blocking records and a separate conditional queue-duplicate path. Positive signed duration at notification `+70` creates an expiry. | The identity correction helps an existing native match; it adds no timer or unconditional queue rejection. |
| Match | CQC `B9FEC0/BA3860` checks base state, calls jump comparison at `B9FF22/BA38C2`, then checks more metadata. | A successful jump comparison alone is insufficient to declare notifications duplicates. |

The physical jump thunks `B9A570/B9DF10` lead to bodies `6A53370/F516540`. Outside the native bypass, comparison includes object OID64 at jump target `+C`, ordered XYZ floats at `+14/+18/+1C`, string, session DWORD `+40`, flags and type. Identical victim/session with changed coordinates can therefore fail equality. This was previously reproduced in isolated original-code execution in both builds; this pass rechecks the bodies statically rather than claiming another execution.

Current `notify_hooks.cpp/.h` limits normalization to the guarded CQC return address, attack assets `500694/501653`, a valid incoming OID other than zero/all-ones, both target OIDs equal to that incoming OID, equal sessions and finite changed coordinates. A consumer DENY creates a stack-local `0x48`-byte copy of the right jump target with only XYZ replaced by the left XYZ. It invokes the original read-only comparator once. It does not mutate stored targets, their jump destinations, original expiry records or later CQC metadata. Nested request state restores the previous scope. This is narrower than a process-global recipient cooldown and does not establish a universal repair for report 13.

## Native blocking clock and shipped values

`3D09A0/3D3C90` registers only a duration **greater than zero**. Acceptance adds that duration to a signed millisecond sample; insertion stores the resulting absolute expiry at blocking-list node `+20`. A blocking match exits before insertion, so that match does not renew the expiry. The manager tick `3CC510/3CF800` walks `manager+98`, with sentinel `+A0`, and expires a node only when `now > expiry`; equality retains it until a later sweep.

Both paths use the same clock object: choose a fresh sample through `1F76D30` when clock byte `+18` is clear, otherwise use held double `+10`; subtract the origin at `+8`, multiply by `1000.0`, then truncate to signed64. This closes the unit and common sample choice, not the clock's hold writers, pause/speed policy or world-reset lifetime. The full Ubisoft tick additionally checks manager byte `+3A8`: if set, it clears the byte and returns before expiration/queue work (`3CC54A..3CC553`). Its writers and intended policy remain open. The separately inspected `3D08D0` helper casts to CQC/QB and passes their selected records to `B99030`; its body does not close that gate's writer. Do not equate delayed cleanup with a demonstrated cooldown bug.

The configured complete assets and owning templates were re-read, including their absent `BaseAssetGUID` chains:

| Outer asset | Embedded template | Effective `BaseNotification/NotificationBlockingTime` |
| --- | --- | --- |
| `500694 ShipUnderAttack_Owner` | SideNotification | Explicit `900000` ms, or 15 minutes. |
| `501653 BuildingUnderAttack_Owner` | SideNotification | Omitted; SideNotification template supplies `0`. |

The outer Notification template's CharacterNotification default is replaced by each asset's explicit embedded SideNotification. It is not the duration source. `properties-toolone.xml` declares the field as Time. The zero building duration skips timed blocking; `NotificationIdentity` does not invent a building cooldown. Separate queue uniqueness remains relevant. The schema's `IsUnique` description is not sufficient proof of the exact native flag's offset or all queue outcomes.

## Additional fight-state closure

The full Ubisoft fight tick `8B37F0` passes **node+18** to update `8B7310`. The update's `FightRecord+1F0` is a **byte**, despite the decompiler rendering an inferred wide array element. It immediately returns if that byte is already set. Its time selection uses the context's signed64 `+518`, or the fallback game-clock field `+78+100` under the inspected type policy; see the independent [clock contract](game-clock-integration.md). These are simulation-clock intervals, not the notification manager's separate millisecond blocking clock.

Selected `0x30`-byte participant/action records can age out at a comparison against `0x30D4` (**12,500** in the established simulation millisecond unit). Diplomacy/relation tests participate in deciding the remaining active count. If that count is nonzero, update returns without retiring the fight. When it reaches zero, update writes byte `FightRecord+1F0=1` at `8B7757`, stores selected time in QWORD `FightRecord+1E8` at `8B7760`, then invokes cleanup and removes remaining object-map associations.

Back in tick, these same fields are **node+208** and **node+200**. It adds `0xBB8` (**3,000**) to the saved retirement time at `8B389E` and erases the enclosing node only after the selected clock is strictly later. Equality retains it. There is no proof here of a fixed 15.5-second lifetime: participant selection, relation conditions, update cadence and the retirement transition intervene. Neither interval is a replacement notification cooldown. Recreating fights can create fresh fight-local warning state, but the neutral/Pirate Flag path that would prove the user's per-hit cause still needs insertion/reuse and diplomacy closure.

## DLC slots: original allocation versus current installed ore

`DlcSlotOrePersistence=0` is an additional implemented opt-in feature outside the user's thirteen reports. The current consumer requests a host-owned operation; it does not own private native detours. The current adapter has materially stronger evidence than older chapters saying the provider was unavailable. Preserve the later [component/game follow-up](dlc-slot-ore-roundtrip.md#component-lifetime-and-game-test): its Ubisoft single-player observations are historical evidence, not tests repeated here or Steam/MP certification.

Fresh full driver `26CCF0` and ChangeGUID `C16310` Pseudo C, plus both-profile instruction witnesses, reinforce these separate contracts:

1. The driver `26CCF0/26FFE0` serves explicit DLC activation **and** post-load reconstruction. The [lifecycle audit](dlc-slot-vanilla-lifecycle-audit.md) traces the latter through `2684B0 → 68936E0 → 68938A7` and Steam `26B7A0 → 68B4BE0 → 68B4DB7`. Repetition of the driver is not proof of repeated random allocation.
2. The saved original-OID/GUID ledger at manager `+60` and processed-entitlement set at `+A0` have different meanings. The original GUID can feed later quota/accounting even when the current ore differs. Replacing the ledger with the live GUID would change that contract.
3. Initial allocation calls ChangeGUID at `26D480/270770`, then records its selected original assignment even though the setter returns **void**. An attempted call is not a successful write. Existing-entry reconstruction calls it at `26D6BC/2709AC`; the original ledger operand remains available for subsequent accounting.
4. The checked setter ABI is `void(object*, GUID32, variation32, flag8)` in RCX/EDX/R8D/R9B. Zero/equal cases, typed asset resolution, available variations, property `0x123` compatibility, integer geometry extents and session/area availability can prevent completion. An event or a void return is not complete-world-success proof.
5. At `C16BD7/C1A577` the setter stores selected R12D into object GUID DWORD `+8`. The next fifteen bytes contain only argument preparation followed by the call at `C16BE6/C1A586` to variant helper `AAEF30/AB28D0`. Its return address `C16BEB/C1A58B` is therefore a guarded post-store boundary. The host can consume the pending selection there without a late object-pointer replay or an assumption that merely entering ChangeGUID succeeded.

Current `slot_ore_capture.h` classifies the two driver return sites separately from other setters. Only an **existing-ledger** reconstruction can substitute a different target GUID; a first allocation can be observed but keeps the selected GUID. Nested unrelated setters mask an outer TLS selection; depth beyond32 stops resolution. At the guarded post-store variant call, the adapter consumes the current frame before recording `installed(...)`, then always invokes the original helper. No captured raw object pointer survives as the saved ore identity.

Current asset preflight in `slot_ore_assets.h` checks concrete slot classification, property `0x123` presence/value and first variation names or integer geometry extents. It uses the **first** variation for this compatibility preflight, while the actual setter accepts a variation parameter. Full equivalence for arbitrary effective modded variation lists remains unproved; this is a review boundary, not a demonstrated counterexample. Property `0x123` must not be confused with slot property `0x161`. Registry/world ownership, request admission, mode transitions and archive publication retain the qualifications in the [lifecycle](dlc-slot-vanilla-lifecycle-audit.md), [mode](dlc-slot-mode-audit.md) and [publication](save-publication-audit.md) audits.

## Work the implementation chat can now target

- Notifications: distinguish dispatch attempts, accepted entries and displayed/audio events; close fight insertion/reuse for neutral attackers and the `+3A8`/clock writers before interpreting all report13 symptoms as the moving-target mismatch. A building cooldown would be a separate explicit policy choice.
- DLC: preserve original allocation accounting and the post-store success boundary. Close actual selected-variation compatibility and request/world ownership for any broader asset or mode support. The narrower successful Ubisoft game observations do not certify every research permit, modded asset, Steam or peer replay.

No consumer or host implementation was changed by this audit.
