# Construction notification ordering: initialized builds, late cleanup and acknowledgement

Read with the [closed construction-notification chain](ai-construction-notification-20261215.md). The [machine receipt](../reference/ai-construction-notification-20261215.json) pins this maintained chapter and its original evidence packet. Raw local research filenames mentioned below identify ignored task artifacts, not portable prerequisites.

Static exact-Ubisoft analysis, 2026-12-15. Anno1800.exe21.35902.2.34203 SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base140000000. RVAs, offsets, flag literals and sizes are hexadecimal; ordinary counts are decimal. Fresh read-only Binary Ninja Free6.0.10905 view35/item18, Capstone5.0.7/pefile2023.2.7 original bytes. No native-body/game/save/MP execution, patches, annotations or reanalysis. The companion holder/events packets own the precise manager/producer identity; this packet joins actual creation/destruction and finalization order to that producer.

## The actual Building callback slots

The original runtime Building table51203C0 contains:

| Slot | Method | Relevant normal behavior |
| --- | --- | --- |
|08|D13F50|Only its event6/source-live branch enters D155F0(0,0).|
|10|D13BA0|Its event3 branch enters D155F0(0,1), which the producer projects to update opcode2; it is not the normal OnCreate slot.|
|18|D13F20|For initialization argument0, calls D15250 and D155F0(0,0), giving add opcode0.|
|38|D13EB0|For source-live event0, calls D155F0(1,0), giving remove opcode1. Event4 instead supplies(1,1), whose opcode3 is explicitly suppressed by the producer.|

The table and exact preferred-VA pointer front are pinned. The positive table creators include CC7060/CD8970; CD8970 directly installs51203C0, while D13B10's reference is destructor restoration. Matching a virtual displacement alone is not a runtime-type proof. The event packet supplies the Building selector/factory join and full producer payload/guards.

## Ordinary AI BuildGameObject reaches OnCreate with zero

The actual1494180 wrapper uses factory flags C/D on the ordinary flush path:1491630 resets its D8 byte, and1494180 subsequently sets it1. At8C09DA..8C09E1 the factory forms the alternative-object Boolean from flags bit5; for C/D it is0.8C11BC..8C11ED retains/normalizes it against bit6 and chooses object flags47 rather than alternate66. The47 value has both source bits0 and2 required by D155F0. Thus the usual new AI Building is not excluded by those two source-bit gates merely because it was still being initialized.

There is a separate initialization argument which must not be inferred from decompiler argument numbering. Original C09640 establishes RBP=entryRSP-3B8. C099CD reads the descriptor pointer atRBP+400, i.e. entryRSP+48/callerRSP+40; C099D4 reads **BYTE descriptor+10**, normalizes it throughR13B, and C09D0F passes that value inEDX to C0A520. The inferred `arg14[1]` is not a reliable byte offset.

Both admitted OID branches in7B5DB0 explicitly zero that descriptor byte. The high-bit branch copies the zero atRBP-49 into the descriptor atRBP-39 plus10; the ordinary branch zerosRBP-29 then copies it into the descriptor atRBP-19 plus10. Their original MOVSD copies and the callerRSP+40 pointer writes are pinned. Consequently the selected factory provider's call to C09640 invokes C0A520 with initialization argument0 in either branch.

C09640 writes objectBYTE54=1, creates asset/runtime state, writes2, then calls C0BED0, which writes3 and updates component dependencies. That initial component virtual+8 callback does not produce a duplicate add: the same zero descriptor byte makes C099E6 branch to C099F1, EDI=0, and C09A4C passes EDX0 to C0BED0. Its C0BEED/C0BF70 preserve this value for the +8 callback, so Building D13F50 sees event0, not its required event6, and returns without D155F0.

C09640 later calls C0A520: its actual component virtual+18 dispatch reaches Building D13F20 and the normal add producer. Only after C0A520 returns does C09640 set objectBYTE54=4. The parent factory08C04E0's global ObjectBuiltEvent and late8719B0 attachment result are later phases. The add notification is therefore not a side effect of the global ObjectBuiltEvent, and it can be emitted before that global event and before a later null factory result.

Keep the producer's remaining guards: source flags58 bits0/2, optional Slot.SnapsToSlot admission, valid cached weak reference/current context, non22/23 manager state, and valid collector profile. This is the ordinary admitted Building path; it is not a claim that every possible asset or load/init branch generates a notification.

## Normal late cleanup reaches remove event0, not suppressed event4

The selected late factory cleanup and wrapper postlookup cleanup schedule0C12B40, DestructNextGameTick. The already audited command consumer reaches C12750 and8877E0, then C21A70. In that actual registry teardown, C21A70 passes **EDX0** to C0A860 before CA15B0 and C21EA0 retire the object/registry entry.

The original zero reason continues through:

    C21A70 -> C0A860(object,0)
      -> C0B910(object,0)
      -> C0C070(object,0)
      -> C0BD60(object,0)
      -> component virtual38 = D13EB0(Building,event0)
      -> D155F0(remove1,special0)
      -> AIConstructionManager notification slot

C0C070 explicitly maps its zero reason to zero for C0BD60. C0BD60 writes objectBYTE54=5 while executing the component virtual38 callback, then restores state2; destruction later invalidates the object's identity/state. The source is still available to the producer when that remove is emitted. The cached-pointer weak predicate used there does not require objectBYTE54==4, as independently established by the event packet.

This concrete normal teardown does not take D13EB0's event4/special-removal suppression. Other reasons and transformation/update paths remain different contracts. Do not equate any arbitrary property destruction with this event0 path.

## The collector retains value snapshots, not only an eventually live object

1453C70 first rejects unsigned collector profileWORD0>A8. The participant/configuration branch after that guard controls immediate local1450840/1450D60 bookkeeping. Its mismatch branch jumps to the same append at1453DA9: **ownership mismatch does not itself suppress the38-byte notification append**. Earlier generic “participant/configuration gates append” shorthand needs that qualification. The append preserves opcode/GUID/XY/owner and the weak OID20/pointer28, plus the separate flagBYTE30.

For ordinary recordBYTE30==0,1458200 matches against expected30-byte commands using snapshot opcode, GUID and XY. Original comparison uses epsilon bits358637BD atRVA5509F44 (FLOAT approximately9.999999974752427e-7): `COMISS epsilon, abs(delta); JBE` rejects equality, larger deltas and unordered comparisons, so accepted X and Y are ordered strictly below epsilon. The selected matching loop does not compare the exact world OID, participant or session; later ownership/context checks remain independent. Preserve this finite scope rather than advertising a full identity comparison.

Crucially this matching step has no ADE000/live-pointer test. For a notification owned by the evaluated AI,148CEF0's matched add path uses the captured worldOID20 directly to install worldOID->the expected virtualOID; it does not require the object's cached pointer still to resolve and does not replay full AI enrollment. Its ordinary remove path likewise looks up and erases that worldOID map entry from the captured OID. Thus a pointer becoming stale after both notifications were emitted does not by itself discard these selected add/remove snapshot paths. Other branches (including update opcode2 and the separate flag30 path) do use live-object data and must not be generalized from this observation.

## Finalization order and once-only virtual removal

1458200 calls1491630 at145827C **before** it loads the actual collector90/98 and captures the iteration end at1458528. There is no pre-flush copy/swap of those object rows in the selected normal entry. Notifications emitted synchronously during this flush can therefore be included in the same1458200 invocation. This is a relative call order, not a wall-clock, OS-thread or universal command-pump scheduling claim.

Rows are processed in append order, with the captured end fixed for that loop. Each matching expected row is swap-erased and148CEF0 receives `unmatched=false`; a miss receives `unmatched=true`. After the loop the weak pairs are cleared and collector end98 is reset to begin90. This is distinct from merely clearing the expected200/208 timeout barrier.

The original148D422..148D4AC branch closes once-only behavior:

- A matched expected removal (`unmatched=false`) erases the persistent world/virtual binding but skips the generic148D4D0 publication/removal continuation. On the normal replacement-command path1492B00 already removed its virtual/main-OID contribution; the actual acknowledgement must not remove it again.
- An unmatched actual removal (`unmatched=true`) can reach148D4D0. For the ordinary defense path record30==0 and cacheBYTE4!=0, the relevant branch selects the retained area/session through1A289C0 and, if present, calls148D4D0 ->148CC00 ->1A283B0 Event1. The existing main-OID remove then retires both memberships once. The cache4==0/owner-kind alternative instead uses the native invalidation path; do not describe all objects as taking generic defense retirement.

For a late-created-then-cleaned-up ordinary AI defender, assuming the producer/collector gates remain admitted and the matching area/context is present, normal ordering can therefore be:

1. Virtual add already enrolled the one new OID.
2. Building OnCreate appends actual ADD0 before outer factory success is known.
3. World cleanup later appends REMOVE1 for the same captured world OID.
4. If ADD0 is processed first, it matches the expected add and binds the existing virtual OID without another enrollment.
5. Cleanup REMOVE1 has no expected ConstructionAI remove row of its own; its normal unmatched path removes that binding and sends one virtual Event1.

The two records may be processed together after cleanup or in separate admitted finalization calls. In either case these positive paths provide normal coverage/OID reconciliation; a blanket synthetic Event1 for every null result can race or duplicate it. This is not a promise that every null outcome satisfies the gates, or that queued destruction always occurs before the current finalization call.

## Resource and dependent-child limits

The inspected148D4D0 regular object continuation and the selected immediate1450840/1450D60 bookkeeping do not directly call145EB80/145E870. The former publishes the typed AI object event through148CC00, whereas1450D60 removes its own OID/weak-list records. Therefore successful coverage cleanup is not evidence that the earlier pending planner debit was refunded. Keep the separately verified states4/5 planner refund, old replacement budget credit, world destruction resource policy and scheduled-GUID accounting distinct. This is a selected positive-call inventory, not a mathematical whole-program resource-absence claim.

There is also a concrete child caveat.1492370 writes an attempted command to the expected vector before dispatch. A null root result does not enter the current1491630 temporary root virtual->world pair vector. Dependent commands are handled in that same flush before1458200 drains actual notifications; when no previous persistent parent binding exists, their parent cannot resolve and their factory call is skipped. Their earlier virtual publication/expected rows are not automatically undone by the root's later ADD0/REMOVE1 reconciliation. A Both failure journal must correlate dependent/contained objects rather than treating a clean root OID as proof of clean children.

Early provider rejection before object initialization has no new Building OnCreate producer on that call. The original21-admitted-iteration timeout only drops acknowledgement barriers. Conversely initialized-then-null outcomes can now be traced into actual add and normal remove notification producers, with the conditional normal reconciliation above. Those are different source-derived outcomes, not a universal “factory null means phantom” or “factory null means rollback” rule.

## Evidence boundary

The receipt pairs all promoted current complete BN exports with original chained unwind fragments, the runtime table, exact init-argument/flags/callback/matching spans and strict byte checks. A failed guessed859BB0 query is excluded; actual next method859BE0 was separately inspected. Several feature-counter, XML/update and UI/frame candidates were inspected as discovery but are not used to invent the construction notification producer. The actual producer/manager type proof is joined with the companion event/holder packets.

No gameplay, live callback ordering, save/reload, multiplayer, generic public rollback API, reconstruction of a destroyed old building or hot reload is certified. The relative native call order, captured-value matching, normal once-only cleanup and explicit input/state gates are the supported static contracts.
