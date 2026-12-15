# Both defense replacement: immediate virtual retirement and deferred world destruction

Read with the [Both lifecycle and weapon continuation](combat-both-lifecycle-20261215.md). The [machine receipt](../reference/combat-both-lifecycle-20261215.json) pins this maintained chapter and its original evidence packet. Raw local research filenames mentioned below identify ignored task artifacts, not portable prerequisites.

Static exact-build continuation, 2026-12-15. Original Ubisoft Anno1800.exe21.35902.2.34203, SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base140000000. Addresses, offsets and sizes are hexadecimal; ordinary family indices are decimal. Fresh read-only Binary Ninja Free6.0.10905 view33 exports are paired with original PE/Capstone5.0.7/pefile2023.2.7 evidence. No mod, native body, game/save/MP state or maintained historical chapter was changed by this support packet. Inferred Pseudo C types/extra XMM arguments are not public ABI declarations.

## The destructive source transition occurs before placement succeeds

1B9E4E0 calls1BA00A0 before traversing placement candidates, and1B9EE40 likewise calls it before its footprint search.1BA3A90 can invoke these searches for multiple existing areas or a retained area; a successful new-building location has not been committed at that point. The searches do not carry a native transaction journal connecting an old full OID to a later successful replacement. Their old-GUID composite and new-GUID data are separate.

1BA00A0 resolves the **new** GUID's cache through18C3330, requires its radiusBYTE13A>0, and selects cached familyDWORD13C. For valid family0/1 it only proceeds when uncovered aggregateFLOAT10C+50*f<2 and uncovered countDWORD108+50*f<=3. Values>1 skip those gates and reach unsupported family-scaled set addressing; they are not supported Both indices.

It requires surplusGUID!=newGUID and surplusGUID!=0, traverses the selected family's full-OID set, looks up each full OID in the main map, and filters main-nodeGUID+18==surplusGUID. It chooses the greatest squared XY distance from the retained center. Original1BA02C1 COMISS followed by JBE rejects equal/unordered candidates; the first strict finite winner remains. There is no cross-family simulation, minimum-defense call, successful-new-placement check or replacement object reservation in this selected leaf.

At1BA0300 it resolves the chosen full virtual OID in the existing virtual-object map. On a valid entry it calls14550E0 at1BA033B and1492B00 at1BA0352. Missing selected OID/map entry exits without a physical removal. Those are source-side guard points, before the later world command. Guarding only0C12B40 would leave earlier virtual accounting already changed.

## Three payloads and identities must remain distinct

14550E0 constructs the larger native command object, retaining its original vtables, vector/default lifetime and these relevant fields:

| Field | Width | Removal source |
| --- | --- | --- |
| +8 | BYTE | opcode1 |
| +A | WORD | session supplied by the retained runtime |
| +10 | QWORD | selected virtual OID64 |
| +20 | DWORD | GUID from the virtual object's retained record+8 |
| +24 | DWORD | retained variant from record+18 |
| +28/+2C | FLOAT/FLOAT | retained XY from record+10/+14 |
| +30 | BYTE | retained orientation from record+C |
| +180 | BYTE bits0..1 | clears low two bits, then ORs2*inputFlag; the replacement caller suppliesFlag1, thus bit1=1 and bit0=0 |

1492B00 projects this into a30-byte pending/accounting row. The original base for the stack record isRBP-71: opcodeBYTE0; sessionWORD2; GUIDDWORD4; variantDWORD8; X/YFLOATC/10; angleFLOAT14; ownerWORD18; virtualOIDQWORD20; parent/dependencyQWORD28. It obtains angle from the existing orientation table. The owner word comes from construction runtime+B8. This packed row is not the0xD0 construction queue request and neither is the actual game object's world OID.

1492370 later resolves a removal's virtualOID through the retained virtual-to-world map at construction owner2D0, finding nodeQWORD18==virtualOID and taking nodeQWORD10 as worldOID. The world object is then resolved through8819F0/886C20. An absent mapping/world object yields false at1494540 and no world destruction request. A Both implementation must preserve full virtual/world identity correlation, not deduplicate by GUID alone.

## Virtual retirement and old-budget credit happen immediately

For this removal, bit0 is clear, so1492B00 performs all of these before a later flush:

1. 1493820 mutates native dependency bookkeeping; where a removed parent has registered virtual children, it copies the child list before recursively constructing/removing those children. Removing one selected parent can therefore retire more than one native object through existing containment semantics.
2. 1A283B0 receives EventBYTE1 with scheduledFlag0, updating virtual/global object accounting and the existing component dispatch. The already audited1BA38D0/1B9B0E0 route removes the main full-OID record and both family memberships. Both coverage is retired at this virtual stage, not delayed until world destruction.
3. The runtime's dirtyBYTE544 is set. Existing28-byte auxiliary records matching the virtual OID are swap-erased.
4. Because requestBYTE180 bit1 is set, the session/area-resolved resource path calls145EB80(resourceOwner,oldGUID,multiplierFFFFFFFF,flag1) for opcode1.145EB80 resolves cached auxiliaryWORD118 and an existing alternate cost list when cache174 permits, otherwise cache+8; it forwards to145E870. This is a **credit for the old virtual object's AI resource accounting**, distinct from a refund of the new pending job.
5. With the replacement caller's arg4=0 it reconciles/appends the pending30-byte command through14921D0.

Consequently cancellation after this point cannot be implemented by removing one world command alone: virtual membership/counts, parent/child bookkeeping, old budget credit and dependent caches may already have changed. Replaying a full add is not a generally idempotent inverse; the previous Both membership audit proves aggregate/GUID side effects precede insertion deduplication.

## Pending same-OID coalescing exists, with a precise original-width caveat

14921D0 has concrete reconciliation behavior for owner1D0/1D8/1E0 pending rows, stride30. An incoming opcode1 scans pending rows and removes every matchingOID20 by copying the last row into the matching slot and shortening the vector. After that copy, original149227E compares **the byte now at the overwritten slot** to0;1492281 can clear the append flag. It does not save/test the removed row's opcode before overwriting it.

The common single pending-add-then-remove case can therefore cancel an unflushed add. This is not a certified general inverse or atomic replace protocol: in a multirow vector the tested byte may belong to the swapped-in last row, and coalescing happens after virtual/accounting removal. Opcode2 also suppresses append when an existing same-OID pending row has a nonzero opcode. Preserve exact ordering and identity if extending this logic; do not cite it as proof that arbitrary late rollback already exists.

1491630 passes removal rows to1492370 first, swap-erasing each processed row, then performs its existing pass/rebuild work, dependency-free adds, dependent adds and opcode2 changes.1492370 appends each command to the processed200/208 vector before dispatching it. It does not defer a removal until the replacement's world creation succeeds. The existing map and processed acknowledgement lifetimes belong to the late-failure dossier.

## World removal is queued again, not immediate at0C12B40

1494540, on a resolved world object, first walks the0xD0 construction queue backwards and removes one matching kind2/GUID row through1496E70. It then sets ownerBYTE D9=1 and calls0C12B40(object,WORD0,context). The first selected call uses context37FF0; subsequent calls use37FD0. Their difference is bit5.1494540 returnsAL1 after queueing, not after proving final destruction.

0C12B40 is positively named by the original diagnostic as **CGameObject::DestructNextGameTick**. It selects a command buffer using2AF0D0()+7C0+(1-(BYTE888&1))*70 and callsB77150. That writer emits groupDWORD9FF09E6D, subcommandDWORD84CB8F43, the full worldOID64, WORD argument, DWORD context and trailingWORDFFFF, while preserving the existing participant/session context wrapper. Its field widths are original-instruction verified. This is another asynchronous phase; the debug name does not certify a wall-clock duration or a callback firing on every engine tick.

The exact known dispatch branch is2A76C0: original2A8B4B compares group9FF09E6D;2A8C1C compares subcommand84CB8F43;2A8C27 calls14E9D90. That consumer restores the encoded context, resolves the world OID with886C20 mask7F, consumes WORD/DWORD/WORD arguments, and callsC12750. C12750 is positively named **CGameObject::Destruct**. This joins the encoded command to its actual consumer rather than assuming that a function named DestructNext directly frees the object.

C12750 invokesC10CB0 for nonzero destruction context. Context37FF0/37FD0 includes bit4, whose selected call toC11490 emits the existing ObjectDestroyedEvent for a runtime object satisfyingBYTE58 bit0; the blueprint-specific branch uses a different native event. Context bit6 has a separate Building-related call toD14AD0, resolving Cost1FA and DifficultySettings1FB. The selected call passes percentFLOAT0, a material-relatedBoolean0 and another Boolean derived from RuntimeAttackable flags; do not equate it with a universal full construction-cost refund. This destruction policy/resource-builder is separate from145E870's new-job failure refund and old virtual-budget credit. Other context bits govern independent properties/notifications and remain unchanged.

UnlessC10CB0's existing by-reference continuation suppresses final removal, C12750 optionally clears an object-manager membership through888290 when objectBYTE55 bit2 is set, then calls8877E0. The latter resolves the session object registry and callsC21A70. That registry operation finds the full OID, callsC0A860 on the matching actual object, removes it from the active container throughCA15B0 and retires the registry entry throughC21EA0. C0A860 is positively named **CGameObject::Destroy**; it invokes its cleanup and clears actual GUIDDWORD8, OIDQWORD28 and asset/state pointers. An old world pointer is not a restorable object snapshot after this transition.

The selected ObjectDestroyed producer uses global62BD760; its finite original RIP-reference front and several registration bodies were retained as discovery. They are not promoted to a complete AI event-subscriber proof. The actual-world acknowledgement/reconciliation chain is separately traced by the late-failure packet, and must be joined rather than inferred from the generic script event alone.

## Correction: MinimumHarborDefense sets a request reason, not a local demolition veto

1BA17C0 returns an unsigned comparison of the family0 QWORD set size with sign-extended Ground.MinimumHarborDefense; family1/unsignedvalues>1 returntrue. The native caller contract is now closed more precisely:

- 1466220 writes requestDWORD8=3C when the predicate isfalse, but still calls14892D0/147A840 for an otherwise valid new GUID. This is not an immediate denial.
- 147B9C0 returns3C under the corresponding status13 branch. Its single admitted structural direct caller147A1B0 stores that result into the reconstructed request's reasonDWORD8 and sorts the queue through14BDDE0.
- 1BA00A0's destructive selection does not call1BA17C0 at all. The remaining indexed caller is not used by this packet; no additional gameplay minimum protection is inferred from it.

Thus earlier generic references to a minimum "admission guard" need this qualification: the positive normal producer/refresh chain uses the result as a reason/priority input. A new cross-family replacement protection must implement its own explicitly scoped source predicate; simply preserving this existing return value does not prevent destructive replacement below a Both family's required coverage.

## Source-level Both extension contract derived from these joins

A future native owner can intercept the verified selection-to-command transition before14550E0/1492B00 side effects. Carry selectedoldOID, oldGUID, triggerFamily, allactivefamily memberships/radii and the new physical intent. Evaluate both families' retained demands and any intended minimum using the **post-removal** state; a set-count check alone does not capture lost coverage at different radii. Do not execute the destructive native search twice merely to obtain two family opinions.

If the selected policy rejects the removal, leave the original object/accounting record unchanged and let ordinary addition/admission or later reevaluation decide the request. This source guard avoids downstream compensation. If a replacement is intended to be transactional, the owner must explicitly correlate old/new intents and choose when virtual retirement, old budget credit, child removals, world destruction command and new world commit occur. Native removal-first flushing and DestructNext buffering do not provide that transaction. Delaying only the final world destructor changes neither already-retired AI coverage nor already-credited old budget.

Once the world Destroy transition ran, recovery requires an explicitly audited reconstruction/recreation contract; keeping a raw pointer or refunding resources does not restore OID, upgrades, modules, items or subscribed state. A later new-build failure must therefore not be advertised as harmlessly reversible replacement on the strength of the planner's one refund. Any rollback/retry journal must distinguish at least oldVirtualRetired, oldBudgetCredited, oldWorldDestructionQueued, oldWorldDestroyed, newPendingCharged, newVirtualPublished, newWorldCommitted and newRefunded, with one terminal effect per physical object.

These are derived implementation obligations, not an installed API or runtime acceptance result. The preferred source guard and the alternative transactional redesign have different behavioral effects; this research does not silently implement either policy. Game/save/peer acceptance still needs the actual code. The receipt pins the full positive original-byte spans, selected complete renderings and explicit discovery exclusions.
