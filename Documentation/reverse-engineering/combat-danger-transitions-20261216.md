# Both danger transitions: movement, idle admission and upgrade ordering

Read with the [consolidated lifecycle contract](combat-danger-lifecycle-20261216.md), [machine evidence/state contract](../reference/combat-danger-lifecycle-20261216.json) and [validation](../reference/validation/combat-danger-lifecycle-20261216.json). The named raw subpacket receipt is retained under ignored task output and embedded with its digest in that portable receipt.

Static original Ubisoft Anno1800.exe21.35902.2.34203, SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base `0x140000000`, examined2026-12-16. Addresses, offsets, sizes, flags and unqualified native constants are hexadecimal; explicit counts/ordinals are decimal. Read-only Binary Ninja Free6.0.10905 shared view39/item20 and independent original PE/Capstone5.0.7/pefile2023.2.7 evidence. No game/original function execution, implementation, saved game or multiplayer test. Full successful exports, all original unwind fragments and selected original instructions are pinned by transitions-receipt.json. Pseudo C types/register artifacts and Guided switches are not complete ABI/CFG proofs.

## The Walking threshold is a persisted idle counter

Walking archive DD9740 explicitly passes `Walking+28` to099A40 under **IdleTickCount**, default0. Its **Moving** Boolean comes fromWalkingBYTE18 bit0; WasMoving is another bit. BYTE28 is not a wide enum or a wall-clock duration. The positive archive/load dispatcher is owned by the separate restore packet.

The actual re-add producer beyond the previously knownDDD530 guard is DD82A0. Its single indexed direct wrapper92EAE0 resolves the supplied component pointer and calls this update routine. The inspected update requires WalkingBYTE29 nonzero, its model pointer+30 and the typed asset Walking from200D7E0. It refreshes object position throughC0EFA0 before idle admission. Only a non-moving state reaches the idle-counter branch: Moving can clear during this update when modelDWORD38 isFFFFFFFF and DDA640 runs. DDA640 is positively named by the embedded diagnostic **rdgs::CPropertyWalking::OnFinishMoving** and clears Moving bit0; it does not itself callCFB3D0 in its selected complete body.

Original DD86A4..DD86ED closes the counter order:

1. ReadBYTE28; valuesFF and above do not enter the counter block. Since the field isBYTE, FF is the saturating endpoint.
2. At exactly32 (50 decimal), callDDD530(Walking,active1,participantFFFF,force0) atDD86C2 **before** trying to increment.
3. Resolve runtime CommandQueue141. If absent, incrementBYTE28. If present, callD2A750 and increment only if it returnsfalse.
4. Other idle values belowFF increment under the same queue predicate; they do not callDDD530 just because they are greater than50.

Consequently, a stationary ship reaching50 gets a normal add opportunity. A positive queue predicate can hold the counter at50, causing repeat add attempts; native membership makes repeated successful adds idempotent. If the add returns without registration and the counter then advances51, this particular equality gate does not retry every later update. Other actual events/forced rebuilds remain separate. This is branch behavior, not a reproduced missing-registration bug.

D2A750 is a **recent-combat aggregate**, not a generic nonempty-command check. It returnstrue when runtimeAttackable CEE170 reports its recent-time predicate, otherwise when runtimeAttacker CF6ED0 does. CF6ED0 requires nonzero packed primary identity and compares signed current-minus-max(QWORD20,QWORD28) against2710. CEE170 compares signed current-minus-runtimeAttackableQWORD20 against assetAttackableQWORD40, default3A98 when the asset/property is missing. Both choose existing context+518 or global+78+64 time according to context gates. These are native timestamp units, not an independently measured wall-time promise. Fifty admitted idle updates are therefore **not** guaranteed50 frames,50 seconds or a fixed delay after the last movement command.

## Movement removes before accepting the next coordinate record

DDA940(Walking,newRecord) first checksBYTE29, model+30 and its path/controller+70. Its admitted body sets Moving bit0 atDDAB45, resolves runtimeAttacker and callsCFB3D0(active0,FFFF,force0) atDDAB65. This is before final1C09000 consumes the new record atDDAC1F.

The idle-counter reset is **conditional**, not an unconditional property of every entry intoDDA940. The branch atDDAB98..DDABC7 requires the model still present, `(WalkingBYTE18 &3)!=0`, modelDWORD38!=FFFFFFFF and modelDWORD38 different from the controllerDWORD20. Only then doesDDABC0 writeBYTE28=0 and callDDA460(Walking,1), followed by related component152 updates. If those tests fail, the record can be passed directly to1C09000 without that reset; a missing later component152 can also return before the final call on the reset branch. Preserve these actual branches rather than moving the reset to a universal function entry/exit.

The selected normal sequence is therefore: remove previously registered footprint; perform native movement/path updates; finish movement clearsMoving; admitted idle updates reach the50 equality; DDD530 can then add at the current position. Both should mirror the admitted danger transition for each channel without doubling movement commands, position updates or unrelated component152 work. A Both vessel is not proved to contribute continuous moving danger merely because its normal weapon can fire at both families.

## Add and removal guards differ

DDD530 first resolves runtimeAttacker. Its inactive request skips its own owner-active/idle/component16C admission logic and forwards an inactiveCFB3D0 request. Its active request requires ownerWORD2E bit4000 clear, ownerBYTE58 bit0 set, IdleTickCount>=50, and the existing component16C policy: absent component, DWORD10 zero, DWORD14 FFFFFFFF or DWORD10 in1/2 admits. Other states do not reach the helper. Force is forwarded but does not bypass this admission.

CFB3D0 still applies its **own** earlier guards to both active and inactive requests. It needs owner and current MilitaryFeature/asset/runtimeAttacker; ownerWORD2E4000 must be clear; current source type must be<=5 and current influenced layer<=1. Without force it additionally applies context suppression (context2 rejected,7 admitted); force bypasses that suppression, not the owner/type/layer/session/grid checks or membership idempotence. An inactive request with all three169-participant-mask QWORDs empty returns early.

Thus 'remove' is not a guaranteed unconditional teardown API. Clearing/remapping type, component, owner/context or layer before trying to remove can prevent entry or select the wrong destination. The source update resolves the **current influenced layer** before touching old membership; it recomputes **current effective radius** throughCF7230 atCFB773 beforeCFBA30. Only old packedXY is cached inAttackerWORD60/62 when any old mask bit exists. There is no old layer or old radius field in this selected native state.

For a Both extension, preserve the actual prior layer/grid incarnation, participant cohort, position and radius per channel until its old contribution is retired. A mode/profile change cannot safely substitute new geometry when subtracting an old contribution. This is a derived requirement; it does not establish that ordinary Vanilla range upgrades always take an incorrect order. Their actual publication sequence is more specific below.

## Ordinary UpgradeList add/remove has a real before/rebuild/after protocol

The exact native source is DD3A30(UpgradeList,GUID32) for add andDD3C70 for remove. With ownerBYTE54!=4 they enqueue the established typed command instead of directly mutating the list; the prior item dossier owns those receiver/state gates. On the immediate branch, the following normal outer order is positive:

| Step | Add | Remove | Relevant state |
| --- | --- | --- | --- |
| Desired bookkeeping |DD4380 atDD3BB0 |DD4180 atDD3DC5 |DesiredGUID32 vector beginsUpgradeList+28; this is different from the effective asset-pointer vector+10. Dependency helpers may already rebuild, as described below. |
| Changed predicate |DD3E80 atDD3BB8 |DD3E80 atDD3DCD |Compares desired/current upgrade membership with existing special multiplicity handling; false skips the outer publication block. |
| Before notification |C0BD60(owner,3) atDD3BCE |C0BD60(owner,3) atDD3DE3 |Original C0BE14 calls each runtime component virtual+38 withWORD3. OwnerBYTE54 changes5 then2 in that function. |
| Effective list reconciliation |DD47F0 atDD3BD6 |DD47F0 atDD3DEB |Prunes/appends actual8-byte asset references atUpgradeList+10/+18, the vector read byCF7230/CF7070. |
| After notification |C0BED0(owner,2,old/new snapshots,...,1) atDD3C5B |Same atDD3E70 |First calls componentvirtual+8 withWORD2 atC0BF74, then ordered visitorC0B380 withfunctor510A690. Final owner-ready flag argument1 permits state4. |

Functor510A690 virtual+10 is the outside-pdata **C2EFA0**. Its seven original instructions load the component fromthe visitor's pointer, the eventWORD fromclosure+8, pointers fromclosure+10/+18, and terminate with `JMP [component.vtable+10]`. This closes the actual after-callback ABI independently of a missing decompiler rendering. It is not a whole-program indirect-call assumption.

For Walking vtable5122650, pre+38=DD63E0 with3 removes; post+8=DD6300 with2 removes again, then post+10=DD96E0 with2 callsDD6500 andDDD530(active1,FFFF,force0). For Blocking vtable5120558, pre+38=CFEDD0 with3 selects its inactive path, and post+10=CFE560 with2 selects the branch joiningCFEA5D/CFB3D0 active recomputation. **5120580 is the address of Blocking's +28 entry**, not that vtable's base.

When no early dependency rebuild intervenes, this protocol supplies old effective upgrades/radius during the before removal and new ones during the later add. Walking's extra post+8 remove is ordinarily harmless after successful pre removal because the registration bits are already empty. Both must keep that idempotence independently per layer; do not invoke the whole object before/after dispatch twice just to register two danger channels. Those dispatches include unrelated components and world-state changes.

## Dependency bookkeeping can rebuild before the outer before-notification

The outer protocol alone is not a universal proof that every native upgrade mutation preserves old danger geometry. Two positively followed alternative producers can reconcile the actual list **inside the earlier bookkeeping step**:

- DD4380 callsDD44B0 after appending the requested desiredGUID. DD44B0 consults the global reverse dependency collection, tests candidate requirements throughDD46D0, records a newly admitted dependent GUID in its map and desired vector, and sets a changed Boolean. AtDD46AE/46B1 it tests that Boolean; DD46B6 callsDD47F0 before returning toDD4380 and thenDD3A30. This is a normal CALL, not an instruction-level tail call.
- DD4180 walks its dependent-GUID map. Candidates whose DD46D0 test fails are erased and recursively removed viaDD4180 atDD42A9. If any dependent was retired, DD42C8 callsDD47F0 before returning to the outerDD3C70 path. The earlier returned requested-GUID removal flag is separate from this dependency-changed Boolean.

DD46D0's original register contract retains candidateGUID inEDX when it calls the asset manager. It resolves property2029AE0, copies the desiredGUID vector+28, and consumes one occurrence for every requiredGUID in that property's vector+10/+18. All required occurrences found givestrue; missing asset/property or missing required occurrence givesfalse. Pseudo C's one-argument signature omits the liveGUID input and must not be used as the public ABI. The reverse dependency map's existence alone is not a new exposed scripting API.

The positive consequence is an ordering hazard for future analysis: the later outerDD3E80 comparison and C0BD60 before-callback may run **after** actual-vector reconciliation on these branches; the predicate can also skip the outer block according to its actual resulting membership/special-multiplicity comparison. Do not promise that outerDD3A30/3C70 automatically captures every old effective radius. This packet establishes the early code paths and ordering, not that every dependent upgrade changes attack range, the result for every special upgrade class, or a reproduced Vanilla danger-grid corruption. A concrete failing asset/save still needs that data and runtime check.

A future Both state owner should treat actual-vector mutation and footprint retirement as a coordinated transition, retain old per-layer geometry independently, and audit all admitted reconciliation producers. Watching only the final outer 'after' callback cannot recover an old radius already replaced before it. This is a derived design boundary, not a new hook/API or an implemented repair.

## Disabled/blinded state is not a universal danger switch

The selected CFB3D0 producer does not branch on archived Attacker IsDisabledBYTE38 or IsBlindedDWORD40; it uses the owner/component/type/context conditions above. Actual Attacker virtual+10=CF4AF0 rebuilds IsBlinded at inputs1/4 from the participant-derived asset; input2 examines upgrade-related data and writesBYTE39. Its complete selected body does not callCFB3D0. These facts distinguish weapon/search state from the danger field; they do not prove that no other component callback or global producer can update danger during the same event.

Preserve native owner-active, stationary, participant and force policy. Do not silently define 'Both threat active' as merely notDisabled/notBlinded, or derive both layers from a new numeric source identity. Source identity, per-operation permission, weapon state, current range and danger registration are independent dimensions.

## Handoff and bounded acceptance

The new positive chains close IdleTickCount provenance/update timing, movement removal/completion, queued-combat pause, exact current-configuration cleanup gates, and both normal/early dependency upgrade publication orders. The separate restore packet owns generic load/InitAfterSerialize/+28 traversal, archived counter restore and global session order; root owns grid/session generation and teardown. No generic unload/load timing, hidden callback, original runtime execution or released native side-state service is inferred here.

Future unexecuted acceptance scenarios: stationaryBoth reaches50; moving/removing before the threshold; repeated add while combat holds50; threshold advances after a missing grid; movement with and without the conditional counter reset; ordinary direct range upgrade add/removal; compound dependency range upgrade that reconciles early; before/remove vetoed after type/layer/owner invalidation; old/current range differing; repeated extra post+8 removal; restoring counters0/49/50/51/FF. For every admitted transition, track each layer's real old key/geometry/cohort independently and preserve all unrelated physical commands/notifications once.
