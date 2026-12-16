# AI construction notifications: actual producer and late-failure ordering

This additive audit closes the ordinary Building notification producer left open in the [Both lifecycle continuation](combat-both-lifecycle-20261215.md) and its [failure dossier](combat-both-failure-20261215.md). The closed chain includes actual runtime Building callbacks, the correctly identified AIConstructionManager instance, the indirect virtual dispatch, collector admission, finalization and the normal created-then-destroyed cleanup. It does not assert that every failed factory call, dependent child or planning-budget effect is automatically rolled back.

Exact original Ubisoft Anno1800.exe21.35902.2.34203 SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred image base140000000. RVAs, offsets, sizes, flags and literal addresses are hexadecimal. Stated ordinary counts are decimal. Fresh read-only Binary Ninja Free6.0.10905 view35/item18, original PE/Capstone5.0.7/pefile2023.2.7 and original MSVC RTTI support the findings. The [machine receipt](../reference/ai-construction-notification-20261215.json) and [validation](../reference/validation/ai-construction-notification-20261215.json) retain exact evidence and scope. No mod/host/game code or original native body was executed or changed. Historical chapters/receipts remain exact; this chapter supersedes their specific unresolved-producer status.

Read the detailed [manager identity/lifetime](ai-construction-notification-holder-20261215.md), [Building producer/payload](ai-construction-notification-producer-20261215.md) and [factory/destruction/finalization ordering](ai-construction-notification-order-20261215.md) dossiers.

## The actual call was a loaded virtual method, not a direct slot call

D155F0 is the notification builder for runtime Building. AtD1566B it calls the actual manager getter8595A0. D15676 loads the manager's vtable+1A0 intoR15; it then constructs the notification and callsR15 atD157AA. The source and eventual indirect call are separated by many instructions. An index search restricted to instructions of the form CALL[vtable+1A0], or a short nearby MOV/CALL window, misses this producer.

The receiver's identity is now proved independently of a matching displacement:

- Factory2A1A90 table2A4B8C entry4 allocates108 bytes and constructs8592E0 with primary vtable50E9150.
- Virtual+120 is the exact leaf2ADC10 returning4. ConstructorQWORD+10=0x15 is the21-byte length of `AIConstructionManager`, not its enum/index.
- Original RTTI admits the CBJ context-container creator0E9240; the superficially similar CJN creator family is not this holder.
- The admitted creator writes parentContext+38+8*4, i.e.+58.8595A0 reads that same active TLS context+58 under its existing context/availability gates.
- Primary vtable+1A0 is859B30. Its callback object50E1828+10 is931BB0, which enters collector1453C70.

The source getter, owner, vtable, method pointer and argument provenance are therefore joined. A generic UI/selection call with the same virtual displacement, a raw preferred-VA occurrence or the separate vcall thunk1AF0F80 is not substituted for this proof.

## Runtime Building supplies add, remove and lifecycle-update opcodes

The exact runtime Building vtable51203C0 has+8=D13F50, +10=D13BA0, +18=D13F20 and+38=D13EB0. These are runtime component slots, not the ToolOne Building property's XML vtable.

| Actual callback/source | D155F0 inputs | Produced notification |
| --- | --- | --- |
|C0A520 component initialization ->Building+18 D13F20, admitted argument0|remove0, special0|ADD opcode0.|
|D13F50 component+8, admitted event6|remove0, special0|ADD opcode0 on that separate lifecycle input; ordinary initialization supplies0 and does not take this branch.|
|C0A860 ->C0B910 ->C0C070 ->C0BD60 ->Building+38 D13EB0, ordinary reason0|remove1, special0|REMOVE opcode1.|
|D13BA0 admitted lifecycle event3|remove0, special1|Opcode2 update; not another ordinary add.|
|D13EB0 event4|remove1, special1|Computed opcode3 is suppressed before dispatch.|

D155F0's selected ABI is RCX=runtime Building property, RDX lowBYTE=remove input, R8B=special-lifecycle input. These are observed internal inputs, not a nullable/public helper API. Its ordinary caller inputs0/1 are normalized as documented in the producer dossier. Notification opcode2, CanAttack mode2 and AttackType ordinal2 are independent domains.

For the actual AI0xC/0xD factory-flag path, original08C04E0 derives object initialization flags0x47. They include the two ownerBYTE58 bits0 and2 required by D155F0. The admitted7B5DB0 descriptor paths explicitly carry zero at descriptor+10; C09640 forwards that value toC0A520, so the actual ordinary initialization reaches D13F20's argument0 path. This is an actual caller/flag proof, not an assumption that all component callbacks use zero.

That same descriptor value also makes C09640 pass0 throughC0BED0 to the earlier component+8 callback. D13F50 therefore sees0, not6, and does not emit a second ordinary ADD during this initialization. Preserve the separation between update/lifecycle callbacks and the actual OnCreate publication; invoking both as extra registration operations would be incorrect.

Remaining admission predicates are explicit: optional asset Slot129 must have SnapsToSlot BYTE10 true when present; the manager suppresses fanout in its numeric states0x22/0x23; the weak identity must validate; and the receiving collector's participant must be in0..168. Do not equate any of these values with a blueprint/completion flag without its separate proof.

## Payload, weak identity and collector admission

The defined notification fields are:

| Payload offset | Width | Captured source |
| --- | --- | --- |
|0|BYTE|Notification opcode0/1/2.|
|2|WORD|Copied objectWORD2C, physically within packed OIDQWORD28; preserve the captured identity/routing word rather than inventing a separately unmasked SessionID.|
|4/8|DWORD/DWORD|Object GUID and variant.|
|C/10|FLOAT/FLOAT|World XY.|
|14|FLOAT|Orientation.|
|18|WORD|Participant/owner.|
|20/28|QWORD/QWORD|Weak identity's full OID and cached object pointer.|
|30|BYTE|Presence of the asset Bridge113 property.|

The collector copies38-byte rows; undefined padding and native pointers are not a public typed value ABI. NativeModBase must copy only admitted value fields into its own initialized, isolated snapshots if exposing a future observation capability.

859B30 callsADE000 on the weak identity before fanout. The actual producer supplies the live cached object pointer. The selected cached-pointer branch validates context and OID equality; it does not require objectstate54==4 or a newly completed world-registry lookup. Consequently the notification can pass while ordinary creation is still in state3. On destruction the callback runs before the captured GUID/OID are cleared. Later ordinary finalization uses the snapshot fields without revalidating this weak pointer.

The fanout is859B30 ->887C90(runtime selector2C8) ->931BB0 ->1453C70. A valid collector participant0..168 reaches the38-byte append. Equality between source owner and collector participant, together with the existing ConstructionAI.BF4 gate, selects immediate preprocessing1450840/1450D60; it is **not** a global append/drop condition. Foreign-object notifications can also enter the collector. Keep that distinction when interpreting hooks or matching a construction intent.

## Source order relative to late factory failure

The ordinary object path is now closed as follows:

    1492370 appends the expected command
      ->1494180 ->08C04E0 ->887510 ->7B5CF0 ->7B5DB0
      ->C09640: component initialization
      ->C0A520 ->D13F20 ->D155F0 ADD0
      ->8595A0 ->loaded vtable method859B30
      ->887C90 ->931BB0 ->1453C70 append
      ->creation reaches state4 / later outer-factory checks
      ->possible late failure or wrapper postlookup failure
      ->0C12B40 queues DestructNextGameTick

Thus a late null return does not imply absence of an AI ADD notification. The actual AI notification is emitted before the later outer-factory/global ObjectBuiltEvent and8719B0/postlookup failure boundaries. No invented subscription from generic ObjectBuiltEvent is needed for this proof.

The ordinary queued cleanup reaches C12750 ->registryC21A70 ->C0A860(object,0). Before the world object's identity is cleared, its component teardown reachesD13EB0 ->D155F0(1,0) and emits REMOVE1 through the same actual manager/collector path. The lifecycle event4 suppression is not the reason used on this verified ordinary cleanup chain.

1458200 invokes1491630 **before** it captures the current collector end pointer. An ADD emitted by that call's world factory can therefore be included in the same captured notification batch. Actual destruction remains a separate buffered command phase; the debug name DestructNextGameTick is not a wall-clock guarantee. Both ordinary orderings are valid for reasoning:

- ADD is consumed first and REMOVE arrives in a later batch: the mapping is bound, then retired on removal.
- ADD and subsequent REMOVE are already in one captured batch: snapshot order binds then erases the mapping; expiry of the cached pointer does not itself block these ordinary paths.

This proves source order and the actual drain/reconciliation operations. It does not claim arbitrary cross-thread delivery, reentrant gameplay mutations or exact scheduling in every save/load/profile transition.

## Matching and once-only virtual bookkeeping

1458200's ordinary match compares opcode, GUID and **strict ordered per-axis absolute XY difference <epsilon**, with epsilon bytesBD378635 at5509F44 (FLOAT approximately0.000001). Equal-to-epsilon and unordered/NaN comparisons reject. This loop does not compare the expected virtual OID with the new world OID; it also does not compare owner/session at this matching site. Later ownership/context gates remain separate. Matching is not a universally unique transaction identifier.

| Actual row versus expected command | Ordinary148CEF0 consequence |
| --- | --- |
|ADD0 matches expected ADD|Bind captured worldOID ->the existing expected virtualOID; skip full virtual enrollment.|
|REMOVE1 matches expected REMOVE|Erase world/virtual mapping; skip a second148D4D0/Event1 publication because virtual retirement already occurred when that removal was planned.|
|REMOVE1 has no expected REMOVE after a previously acknowledged failed new build|Erase the mapping; for the admitted own, non-Bridge, cacheBYTE4!=0 ordinary object path, publish148D4D0 ->148CC00 ->1A283B0 Event1.|

The last row supplies the normal cleanup which was unproved in the earlier dossier. For an admitted defense, Event1 removes the main virtual OID and both family memberships through the already audited1B9B0E0 route. Neither matching an ADD nor processing an expected REMOVE should run the full enrollment/removal transaction again. Snapshot fields permit the ordinary ADD/REMOVE pair to reconcile even when the real object was already destroyed by the time the collector is drained.

There is an earlier asset exclusion:148CEF0 resolves the row's GUID, calls200EBE0 and skips the ordinary opcode branches when that effective property is present. Fresh original200EBE0 writes property key183; the compiled property catalogue and original name string identify it as **WorkAreaPath**. Preserve that existing exclusion rather than applying the ordinary result to path assets. A failed asset lookup follows its existing fallback; it is not a new unconditional invalid-GUID rejection contract.

Bridge, opcode2, WorkAreaPath, different cache-kind/owner branches and invalid contexts retain their own paths; the ordinary result is not generalized to all object categories. The selected reconciliation bodies do not directly call the planner refund helpers145E870/145EB80; this is not a whole-program resource-absence proof. Coverage cleanup, a new planner-budget refund, old replacement-budget credit and actual world resources remain different effects.

## Failure classes and the revised Both handoff

The earlier derived instruction to compensate every failed world commit needs a narrower source contract:

1. **Early rejection before admitted BuildingOnCreate.** No new-object ADD is emitted on that call. The expected command can remain unacknowledged, and the known21-admitted-iteration timeout only drops the acknowledgement barrier. It is not virtual membership/resource rollback. Source gates which suppress notifications must be considered separately.
2. **Initialized object followed by ordinary queued destruction.** The actual ADD then REMOVE chain can reconcile the new virtual object through the existing machinery. A blanket synthetic remove/refund immediately on a null return could duplicate existing cleanup. Correlate actual notification/virtual/world state before compensating.
3. **Expected replacement removal.** Virtual retirement and the old budget credit happened before the physical removal. Its matched actual REMOVE must only finish mapping reconciliation, not repeat the Event1 side effects.
4. **Dependent/contained children.** A null root return does not populate1491630's temporary root virtual-to-world success mapping. Dependent adds run in that same flush before1458200 drains the root ADD; absent another valid parent mapping, their factory calls can be skipped. Normal root cleanup is therefore not a certificate that every already-published virtual child or expected row was reconciled. Preserve intent/parent/child correlation.

For a Both extension, preserve the normal source callbacks and the one physical OID transaction, let an admitted ordinary cleanup retire both defense sets once, and distinguish genuinely missing publication/acknowledgement from already queued late cleanup. Native host ownership, typed isolated values and an explicit transaction/state policy remain required for any later fix. No new public rollback function, generic pointer API or automatic refund rule is established here.

## Separate street/raster notifications and evidence limits

C5C970 shares the manager-state check and887C90 fanout, but its callback vtable50E1860+10=931C00 handles a **different three-DWORD raster/street payload**. That callback appends12-byte rows to collectorA8/B0/B8 under the same participant-domain bound. It is not the weak-object producerD155F0 or the38-byte object collector. Similar fanout code and virtual offsets must not be used to merge these streams.

The packets retain exact original functions/leaves, the complete originalD155F0 instruction CFG where BN had no function rendering, actual method-pointer provenance, RTTI/holder tables, flags, payload widths and the matched/unmatched branches. Failed/unadmitted UI, sort/vcall-thunk and generic-holder candidates stay discovery only. Static original-source closure is not live game/save/MP acceptance or proof of arbitrary indirect whole-program absence. No executable, native module, save, game installation, analysis annotation or curated function catalogue was changed.
