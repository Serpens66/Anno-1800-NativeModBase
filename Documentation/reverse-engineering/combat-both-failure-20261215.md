# Both construction: late factory results, acknowledgements and retry

Read with the [Both lifecycle and weapon continuation](combat-both-lifecycle-20261215.md). The [machine receipt](../reference/combat-both-lifecycle-20261215.json) pins this maintained chapter and its original evidence packet. Raw local research filenames mentioned below identify ignored task artifacts, not portable prerequisites.

Static Ubisoft-only continuation, 2026-12-15. Anno1800.exe SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base140000000. Addresses, offsets and sizes are hexadecimal; the timeout count21 is decimal. Binary Ninja Free6.0.10905 read-only view33/item17, original PE/Capstone5.0.7/pefile2023.2.7. No native body/game/save/MP execution, patches, annotations or reanalysis. This chapter extends the earlier Both selection dossier, preserving its dated receipt.

## The physical-result boundary is not the planner-result boundary

1492B00 publishes a virtual/accounting object before world creation: it assigns a virtual OID, calls1493820 and1A283B0 with scheduling flagfalse, then queues a30-byte command. The per-family membership state is downstream of that accounting publication, not evidence that the actual world factory succeeded.

1491630 resets ConstructionAI BYTE+D8 and processes opcode1 removals first. Its normal add/change continuation is gated by expected-command vector200/208 being empty.1492370 then **copies each dispatched command into that expected/processed vector before dispatching by opcode**. The retained30-byte command has opcodeBYTE0, retained area/session token WORD2 from input request+A, GUID DWORD4, variantDWORD8, position FLOATC/10, orientationFLOAT14, participant WORD18 from ConstructionAI+B8, virtualOID QWORD20 and parentVirtualOID QWORD28. This is separate from the D0-byte construction request whose token/GUID fields have different offsets.

For root adds (parent28 equals the native invalid-OID sentinel),1492370 calls1494180. Only a nonnull return inserts virtualOID20 -> returned object's worldOID28 into the temporary sorted16-byte pair vector supplied by1491630. Dependent adds resolve parent28 first through that temporary vector, then through the persistent world/virtual registry. A zero resolved parent suppresses the child factory call. A dependent add's return is not used to insert another temporary root mapping in the selected branch. None of these branches writes a failure Boolean into the retained command: a command being in200/208 means attempted/awaiting notification, not committed world success.

1494180 removes one matching queued kind0 GUID request before its call at14944AE to08C04E0, named CObjectCommandManager::BuildGameObject. The factory's RAX is tested at14944B6; null goes directly to the return. A nonnull object is checked through0AFA5B0 using its WORD2C. Failed postlookup calls0C12B40(object,0,37FF0) and returns null.0C12B40 is queued DestructNextGameTick, not synchronous free; its later destruction is covered by the replacement dossier. Successful postlookup optionally initializes runtime15B through10A2220 and returns the object.

The wrapper sets its D8 byte to1 and forms native build flags from its previous value plusC;1491630 sets it0 at flush entry. These flags and the original factory argument flow must remain intact. The factory's selected `(flags &4)!=0` branch bypasses a large ordinary validation/cost branch. A general failure path elsewhere in08C04E0 is not automatically a reachable cause for every AI call. Pseudo C's extra XMM arguments are not public ABI declarations.

## Three distinct failure outcomes

| Outcome | Positive native behavior | Consequence for Both |
| --- | --- | --- |
| Factory rejects before it has an object |08C04E0 can return null on missing manager or underlying887510 failure;1494180 returns null and1492370 makes no temporary root success mapping. | Do not grant a second completed-world result or assume a physical destruction event will retire the previously published virtual object. |
| Factory creates an object, then returns null | The object may already have reached the global ObjectBuiltEvent producer before a later8719B0 failure queues0C12B40 and returns null. | Null does not universally mean no object/no event. Immediate synthetic rollback can race an already emitted add and queued destruction. |
| Factory returns an object but wrapper postlookup fails |1494180 queues0C12B40 and returns null despite successful inner creation. | The wrapper still reports failure; late notifications/destruction can outlive the planner and must be correlated to this virtual OID. |

Within08C04E0, the ordinary non-blueprint branch visits the listener vector rooted at62BD730 and calls each row's callback+18 with an ObjectBuiltEvent record. The alternate flag branch emits BlueprintBuiltEvent. That global stream is **not equated to the AI collector stream** merely because its name sounds suitable. The selected factory body establishes emission-before-some-null outcomes; it does not prove that every such event acknowledges the AI expected-command vector. The exact AI collector bridge and acknowledgement below are positively joined independently.

## World notifications and persistent identity

D38900 constructs the runtime AI property. It allocates a1E0-byte notification collector through1453090 and stores it at property+50. The job handler's+40 points back to that property. Collector90/98 is a vector of38-byte actual object-notification rows; it is not the ConstructionAI200/208 expected-command vector.

859B30 admits a live weak object and its own state-byte78 restriction, then uses887C90 with runtime property selector2C8 and a stack callback with vtable50E1828. The callback slot+10 is931BB0, which calls1453C70 on the selected runtime property's+50 collector and returns ALtrue to continue enumeration.1453C70 has participant/configuration gates and appends the38-byte notification, including the world OID/weak object, to collector90/98. This is a concrete native collector dispatch, not a declaration that ToolOne property IDs or every global ObjectBuilt listener have the same dispatch identity.

1458200, positively named CAIJobHandler::TickFinalizationsAndNotifications, is the indexed caller of1491630. After finalization it processes collector90/98:

1. For the ordinary object-row branch it searches ConstructionAI200/208 for the same opcode and GUID and XY coordinates within the retained FLOAT epsilon. It does not match by exact world OID: the virtual command existed before that OID was known.
2. A match supplies expected QWORD20 as the virtual OID, swap-removes one expected30-byte row, and passes unmatched=false to148CEF0. No match passes the invalid-OID sentinel and unmatched=true. Streets have a separate40-byte confirmation vector230/238 and exact coordinate path.
3. 148CEF0 for an actual add inserts **worldOID -> virtualOID** into persistent hash registry2C8 (sentinel2D0, bucket storage2E0, mask2F8). For an unmatched add it first allocates a new virtual OID. For a matched expected add it preserves the previously allocated one.
4. A matched expected add does not replay the full virtual object enrollment. The generic publication/update continuation148D4D0 is invoked under its unmatched branches. This avoids charging/counting/enrolling the expected object again merely because world creation was acknowledged.
5. On an actual remove,148CEF0 looks up the world OID, obtains its retained virtual OID, erases that world/virtual registry node and enters its existing conditional removal continuation. Ordinary object handling reaches148D4D0 ->148CC00 (five-byte jump to6DB18B0) ->1A283B0 event1 with scheduling flagfalse. The latter is the normal AI object/removal dispatcher; the Both membership extension must let that one event retire both memberships.

Actual world add/remove and expected-command matching therefore provide a native reconciliation route. The selected code does not establish a universal global ObjectBuiltEvent ->859B30 producer join, guaranteed event ordering for every factory-null outcome or a universal successful cleanup acknowledgement. Do not write a second removal merely because null was returned without first checking which world/virtual events have already reconciled that intent.

## Missing acknowledgements have a timeout, not a proved automatic rollback

1491F50 is a bounded original leaf outside pdata. Its complete original CFG returns ALtrue when any of six vector begin/end pairs is nonempty:1D0/1D8,1B8/1C0,1E8/1F0,200/208,218/220 or230/238. It does not check physical object validity or recompute missing coverage.1458880 first checks actual notification buffers, then forwards1491F50's pending state.

14554D0, positively named CAIJobHandler::GameSyncTick, calls1458200 while the relevant idle/completed-job and pending-notification gates admit it. A remaining notification condition can postpone ordinary next-job scheduling. **It is not a permanent wait by default.** Original1455E8B increments handlerDWORD+8;1455E8E compares it with14 and1455E92 uses signed JLE. When it exceeds20,1455E94..1455EAF assigns ConstructionAI208=200 and220=218, then clears the counter. This is21 admitted ordinary iterations from a zero counter, not21 milliseconds or a guaranteed wall-clock duration. Other gates/debug branches can change when those iterations occur.

The timeout block discards outstanding object/street confirmation rows. It does **not** call1A283B0(event1), retire a virtual OID from local GUID/object/coverage state, restore an old demolished building or call145E870 to refund resources. Thus an early failure with no matching later notification can leave speculative virtual state after the acknowledgement barrier expires. That state can still influence1B9C8E0's local GUID counts and both-family coverage. This is a closed selected causal risk, not a claim that every null produces a reproducible permanent in-game bug or that no other external rebuild can ever reconcile it.

A bounded original displacement-write discovery over1450000..14AFFFF found the positive timeout writer, constructor1489B80, generic reset148ABB0 and1458200's matching erase. Stack/unrelated-owner hits are explicitly not aliases.148ABB0(arg2=false), reached by explicit1455410 reset, clears all pending/confirmation vectors and persistent world/virtual maps while resetting broad AI state. That broad reset is not an implicit per-factory-null undo and must not be used as if it were a transaction rollback API. Indirect/protected reset consumers remain outside the absence claim.

## Resource and reservation domains must not be merged

- The new physical planning request has one AI-budget debit through147C0C0 ->145E870(multiplier1).1A52C30's planner states4/5 take its existing AI-budget refund multiplierFFFFFFFF; state2 is successful virtual emission and has no such failure refund.1458900 joins completed scheduler state back to the planner synchronization call. Late factory failure occurs after this planner phase.
- The old replacement command can carry request180 bit1. Its immediate1492B00 removal path credits the **old** building's AI ledger through145EB80/145E870 before world destruction. This is separate from refunding the new planner request.
- The world builder/destruction code has its own resource/return behavior and flags. Neither the two AI-budget operations nor a global ObjectBuiltEvent proves a player's world-stock balance or a second refund. The factory's own cost bypass/eligibility flags require their original context.
- The scheduled-GUID ledger at manager90 is another domain. Normal virtual publication through146C3D0 with scheduling flagfalse can consume one positive scheduled count; scheduling-flagtrue increments/decrements use different branches. A late-failure repair must reconcile only a reservation actually owned by that intent. Decrementing every possible family interest would corrupt shared physical-GUID counts.

## Concrete Both extension obligations from this closure

The preferable source boundary for a precise extension is the existing physical-result/notification correlation, not periodic “repair” by clearing the whole AI. Preserve one stable intent identity, one virtual OID and separate planner/world terminal states until physical outcome and notifications agree. A host-owned record needs at least interested/trigger families, virtual OID, optional world OID, publication state, actual reservation ownership, new-request debit/refund state, old-removal intent and acknowledgement/timeout state. Raw vector addresses and GUID alone do not identify a transaction.

For early rejection without a created object, a deliberate failure transition can retire the one speculative virtual record and both family memberships and reconcile the one owned debit/reservation. For created-then-destroyed outcomes, let the already issued normal removal transition reconcile the corresponding virtual OID, or coordinate an idempotent explicit compensation so the later event cannot remove/refund it twice. Keep failed dependent children and contained-object publications correlated too. Distinguish an expired acknowledgement from a committed object, and do not silently count either as a second completed Both defense.

This is an implementation contract derived from verified transition/result consumers. It does not expose a certified public compensation helper, choose all gameplay refund rules, establish a safe hot activation path or claim game/save/MP acceptance. The unresolved generic-event-to-AI-notification producer mapping is retained explicitly; the original instruction, identity, selected normal reconciliation and timeout chains are closed within their stated positive scopes.

## Both late failure: concrete notification receiver and factory boundary

This additive supplement preserves the sealed failure-support packet. Exact Ubisoft EXE SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base140000000, static analysis on2026-12-15. All addresses/offsets are hexadecimal. Binary Ninja Free6.0.10905 read-only view33/item17 and original PE/Capstone5.0.7/pefile2023.2.7. No patch, annotation, reanalysis, original native body/game/save/MP execution.

### The actual receiver is an AIConstructionManager virtual method

8592E0 explicitly installs the name AIConstructionManager and final primary vtable50E9150. The entry at50E92F0 is859B30, **slot1A0 relative to the real base**. The previously examined50E9270..92F0 span is only a suffix of that vtable, not a second base whose slot80 can be used interchangeably. The receiver checks the supplied notification's weak object and its own state restriction before forwarding through887C90(runtime property2C8, callback). Callback vtable50E1828+10 is931BB0, which appends through1453C70 into each selected runtime AI property's+50 notification collector. The earlier packet owns the verified collector ->1458200 ->148CEF0 ->world/virtual reconciliation chain.

This primary-vtable proof improves future searches: a virtual call at offset1A0 is a **candidate**, not automatically this receiver. Several nearby world/UI objects have unrelated methods at the same displacement. No ToolOne property identity is inferred solely from the runtime enumeration selector2C8.

### Positive actual factory chain and early no-initialization failures

The new direct chain is:

    08C04E0 BuildGameObject
      ->887510
      ->TLS selected context +E8, then7B5CF0
      ->asset lookup and getter200C1E0
      ->7B5DB0
      ->CA1570 object provider and retained/generated nonzero OID
      ->C09640 object initialization
      ->C0A520 component initialization/registration

887510 enters the retained area/session context through25CA40. It returns0 when there is no selected TLS context or its+E8 provider; otherwise it forwards GUID, variant/owner, position and retained flags to7B5CF0.7B5CF0 returns0 for a zero GUID, unresolved asset or absent200C1E0 property.7B5DB0 resolves the property's WORD10 category, requires a nonnull object fromCA1570, and a nonzero supplied/generated OID. Its ordinary/generated-OID alternatives and the special high-bit branch remain separate. Only its admitted branches callC09640; those branches return the supplied object pointer after initialization.

Consequently these selected early rejection branches cannot run the new object's component initialization through this factory call. This does not claim that the outer08C04E0 performed no other side effect: it can inspect/remove overlapping existing objects before reaching this provider. Nor is CA1570 promoted to a universal allocator API; it is the observed object provider.

C09640 resolves/installs asset state, constructs runtime property state and reachesC0A520. The latter iterates the actual property's configured component list and invokes present runtime component virtual+18 callbacks, preserving its caller's initialization argument. It then uses TLS/session context to register throughC08F40 or the existing deferred registration branch, and callsE549D0. C08F40 joins Building114 and related object-manager registries; E549D0 has its own asset/participant/flags path. Neither selected body is silently renamed into the AIConstructionManager virtual notification producer.

This places a meaningful causal boundary around failure: **early provider rejection** differs from **initialized object followed by later outer failure**. The global ObjectBuiltEvent emission in08C04E0 occurs after this inner initialization and before some late-null cleanup paths. The selected evidence does not equate that global callback stream with a call to859B30.

### Finite producer frontier and excluded false joins

The task retained a bounded world-prefix indirect-call displacement1A0 discovery and then the finite generated-index displacement1A0 frontier to look for generic manager fanout. Original vtable/positive dataflow determines admission, not a matching displacement alone:

- 86EFE0 is a BuildMode/UI lifetime path, with no established AIConstructionManager owner; its same-displacement call is excluded.
- 8DD2C0/8EA770 concern object-selection/selection-item paths;8EC4B0 resets selected object collections. Their1A0 methods are not admitted as859B30 callers.
- 284790,33CFF0 and33D0B0 refer to other retained managers/UI/error paths; no owner join to50E9150 was established.
- 1548220 initially looked promising because it forwards a pointer to a retained object's virtual1A0. Its callback table51764F0 has a positive RIP creator153A450, explicitly named CActionSetSelection::OnExecute. That is another selection-system method, not proof of an AI-construction acknowledgement producer.
- 894470, directly reached near the beginning ofC10CB0 destruction, removes weak/reference-registry entries. Its selected body does not call the AI receiver and is not promoted as a world-removal acknowledgement route.

The full indexed front is finite structural evidence, not an exhaustive whole-program resolution of indirect or member-function dispatch. The unadmitted candidates are retained as discovery with hashes, not mixed with the positive factory/receiver contracts.

### What remains unproved and how to use the established boundary

No positive producer ->859B30 edge from the selected real factory or destruction branches was established. Therefore:

- An ObjectBuiltEvent or ObjectDestroyedEvent name alone cannot certify that ConstructionAI200/208 will be acknowledged.
- For an early provider rejection beforeC09640 there is no new-object initialization on that call; there may be no corresponding object notification to consume the speculative virtual record. The previously closed21-admitted-iteration timeout only drops the acknowledgement barrier, not the AI object/coverage/resource state.
- For initialized/created-then-null outcomes, component initialization and outer global events may already have occurred before queued destruction. A repair cannot assume zero events, immediate free or one universal completion order.
- The already verified actual collector/1458200 matching path still establishes how a real notification would reconcile the virtual OID and avoid duplicate enrollment. The remaining producer/ordering gap does not invalidate that receiver contract, and it must not be hidden by fabricating a global-event bridge.

The precise remaining native audit is a producer/dispatch join into AIConstructionManager slot1A0 (or a proved direct equivalent), under the real creation/destruction and initialization-context conditions, followed by its asynchronous notification timing. This appendix adds positive boundaries and excludes attractive false joins; it does not claim that this last indirect producer question is closed or certify a released rollback capability.
