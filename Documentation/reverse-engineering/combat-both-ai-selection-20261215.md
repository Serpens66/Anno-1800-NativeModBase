# Both-family AI selection, physical construction and accounting support

Read with the [integrated Both AI contract](combat-both-ai-20261215.md). The [machine receipt](../reference/combat-both-ai-20261215.json) pins this maintained chapter and its original evidence packet. Raw local research filenames mentioned below identify ignored task artifacts; they are not required portable links.

Static original-PE research, 2026-12-15. All addresses below are RVAs for Ubisoft EXE SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base `140000000`. Binary Ninja Free 6.0.10905, read-only view29/item15. No original bodies, game, saves or multiplayer were executed. Pseudo C types are inferred; the original instruction exports and receipt fix widths and identity. This packet is research input for the maintained chapter, not a mod or patch.

## 1. Two selectors have opposite meanings

`1466DA0(owner, outGUID32, retainedAreaID32, family32)` chooses the largest strictly positive **currentCount - desiredFLOAT**. It is the excess/possible-replacement selector, not the new-building selector. Its absolute deviation flag requires at least one deviation >= float bits `3F7FFFEF`; without that flag it returns GUID0, even when a smaller positive difference exists. `1466810` uses the same output ABI and family input but maximizes strictly positive **desiredFLOAT - currentCount**. It supplies the new GUID. Both initialize output to zero and return the caller's output pointer.

Original `14672F4..1467343` proves signed count conversion, subtraction, absolute threshold and GUID DWORD store. `1466CE8..1466CFC` proves the opposite subtraction and strict winner store. Equal scores do not replace the first winner in candidate iteration order. `COMISS` followed by `JBE` rejects unordered/NaN winner comparisons; decompiler `!(x <= y)` must not be interpreted as NaN winning. Output pointers are caller-owned valid DWORDs; these routines do not establish a general nullable-output API. Empty/no-positive candidate is GUID0. The calling chains explicitly reject retained ID `FFFFFFFF`. Configured non-finite weights are not validated by these winner loops: future configuration admission should define a finite-weight contract instead of relying on incidental FP behavior.

`1466220` combines them as follows, for the current **single family**:

1. Optionally recompute `1BA1510(areaState, family)`.
2. Obtain excess GUID through `1466DA0`.
3. If family aggregate FLOAT `10C+50*family >= 2.0`, or DWORD `108+50*family > 3`, attempt `1466810` with status13.
4. Otherwise, only if excess GUID is nonzero, attempt `1466810` with status12.
5. If new GUID from `1466810` is zero, break this area's request scan. It is not replaced by the excess GUID.
6. For nonzero new GUID passing `14892D0`, enqueue one request through `147A840(queue, request, 1, 1)`.

Status12 is therefore the lower-uncovered-demand/excess-present route, while status13 is the demand-growth route. These are native route descriptions, not invented source enum names. `1466DA0` itself does not order demolition. Admission `1BA17C0` must preserve the exact native Boolean: Ground family0 compares set count with signed MinimumHarborDefense and returns count>=minimum; family1 and values>1 return true. It must not be relabeled as a maximum cap.

## 2. Family information is lost at the request boundary

Original `14663CA..14663F9` builds a `D0` byte request with DWORD kind+0=0, BYTE+4=4, BYTE+6=status12/13, DWORD+8=reason, DWORD+C=retainedAreaID, WORD+10=session ID and DWORD+14=new GUID. No family0/1 field is populated. BYTE+5 retains its initialized value9; BYTE+18=0. Both native family requests can consequently have the same GUID/area/session/status and become indistinguishable as to their requesting family.

`146EF80` copies the request's fields and dynamic subvector; `144FB90` equality checks kind, bytes+4/+5/+6, reason+8, area+C, WORDs+10/+12 and then kind-specific GUID/state. For kind0, it also compares DWORD+18 and GUID+14. It does not supply a hidden family distinction. Parent demand research establishes that `1465760` already emits family0 and family1 requests separately. No global sum/max score is needed to invent a replacement for that native strategy.

A full Both implementation needs a request-local family discriminator (or a fully joined deterministic sidecar identity), carried through request copies, sorting, pending planner selection, save/load if persisted, reset and retry. The discriminator must select the current family's radius, coverage and demand at placement time. Merely storing capability Both in the shared GUID cache cannot recover which family requested the job.

## 3. Native queue ordering and admission remain shared

`147A840` is positively named by its diagnostic string `rdgs::CAIConstructionQueue::AddRequest`. It calls `147AB00` first, appends the requested number of `D0` rows, fills resolved WORD+12 where needed, then sorts using `14BDDE0` and its `14CDDC0` insertion-sort continuation. This routine does not deduplicate GUIDs before appending.

The inspected comparator orders BYTE+6 first. On equality it compares effective DWORD+8 (for kind0/subtype0, adds `147DE80(queue+F8, GUID)`), then BYTE+4, WORD+10, WORD+12, then the kind-dependent GUID (kind0/2:+14, kind1:+1C). Equal final keys do not establish stable ordering of different area IDs or family tasks: larger partitions use introsort. `14754D0` iterates the sorted queue backwards and calls `1479D80`; do not assume ascending iteration or promise an unproved stable tie. A future family tie must be explicit and deterministic while preserving native priorities; a requesting-family sidecar cannot use a mutable vector address as durable identity.

`1479D80` classifies request results. For kind0 it enters `1479EF0`, which resolves an island, checks cached prerequisite GUID+174 via `146CFF0`, can produce a prerequisite request recursively, and checks existing construction-material/enable state. No resolved island returns classification6. For a classification0 result, unless bypass flag2 is enabled, `145E310` must admit the request's cost list; otherwise classification4 is returned. `14754D0` handles classifications0..6 rather than blindly executing every queued row.

`147C0C0` is positively named `CAIConstructionQueue::TrySetRequestAsPending`. It refuses when `1A28A40` reports an existing pending island. Crucially, `1A28A40` is **not a GUID deduplicator**: it iterates island pointers at manager+A8/countF8 and observes each island's layout planner+C0+8; the last non-null pending island wins. This serializes currently pending work across that manager but does not collapse two queued family requests for the same GUID or different locations. The word auxiliary cache+118 and the cost vector are charged once when the chosen request becomes pending.

## 4. Owner230 is HarbourDummies, not the build GUID

`1A52340`, positively named `CAILayoutPlanner::SetAsPendingRequest`, resolves request GUID+14, selects the existing planner by cached construction kind, checks virtual+20 and invokes virtual+30 initialization. For kind2/9 the selected planner is owner+10 or owner+18 depending on cache+174. It writes the resulting planner pointer into layout owner+8, even when failed initialization sets job state5. Other kinds keep their existing branches.

Constructor `1A50FA0` case3 allocates280 bytes and sets vtable `51BDC50`. This table's +30 is `1BB8E50` initialization, +38 is `1BB8FD0` execution, +10 is the original leaf `1BB9A80`, +40 is `1BB31C0`, and +48 is `1BB2D00`. The original `1BB9A80` leaf passes `&job+230`, `&job+1F0`, `&job+208` to `1BA3A90`.

`1BB3110` validates the incoming request and `1BB2B60` writes the **new GUID** to job+1F0, construction kind+1F4 and footprint/orientation metadata from cache+184. In contrast, `1BA4640` initializes a composite result whose first DWORD is zero, loads `harbourblock` dummy rows from asset metadata, copies 28-byte rows, records source retained ID at+48 and asset BYTE metadata at+4C. `1BB8E50` moves this composite into job+230 (dummy rows+238, count+270, retained ID+278, metadata+27C). If new GUID has active radius and retained ID is valid, `1466DA0` overwrites only the composite's first DWORD at230. Serialization `1BB87D0` explicitly names this composite **HarbourDummies**.

Thus job230 GUID is the excess/possible old GUID within a layout composite; job1F0 GUID is the actual new build. Do not duplicate/change the physical build identity when combining family choices.

## 5. Replacement removal occurs during planning

`1BA3A90(manager, HarbourDummies*, newBuildingData*, searchResult*)` handles retained-area selection and search. Its `1B9E4E0` and `1B9EE40` paths both call `1BA00A0(areaState, HarbourDummies*, newBuildingData*)` before their position searches. `1B9E4E0` selects placement kind9 for an active-radius defense; `1B9EE40` also chooses family-specific search kinds B/29 for the old Ground/Air classifications. All such cached-family decisions need the same request-local family as scoring.

`1BA00A0` resolves the **new GUID** cache, requires positive radius, and uses its single family. For family<=1 it only proceeds when uncovered aggregate<2 and uncovered count<=3; it then requires old composite GUID!=new GUID and old GUID!=0. It traverses that family's full-OID defense set, looks up the main object record, filters stored GUID==old GUID and chooses the greatest squared distance from its retained center. Strict comparison retains first tie. The chosen full OID is resolved in the virtual object map; if valid, `14550E0(..., flag1)` constructs opcode1 and `1492B00` schedules its removal. `1494540` later resolves that object's world OID and calls `0C12B40` once.

This is not a two-GUID add result and not an atomic replace transaction. Demolition can be scheduled in the search phase before a new placement succeeds. A full Both policy must consider the removed object's contributions to **both** families before authorizing that one OID removal. It must not run this side effect once per family, nor delete a Both defense because only one family regards its GUID as excess while the other still needs it.

## 6. Placement score and physical request

Within `1A5AF90` the defense branch resolves area ID from evaluation context DWORD+18 and candidate GUID from+4. It requires valid area, nonzero radius and family<=1, then reads that family's denominator `10C+50*family`. Near-zero denominator produces0. For object nodes within radius squared, it adds `min(weightFLOAT(6C+4*family)-coverageBYTE(74+family),1)` only for positive deficits, divides by the family denominator and clamps to[0,1]. It is part of a larger existing weighted evaluation aggregate with admission thresholds; do not replace the whole evaluator with only this fraction or silently sum/max two unrelated score results. The active requesting family's score can retain native strategy; both coverage benefits are subsequently credited to one object's memberships.

`1BB8FD0` uses job+1F0 through `1BB2BF0` to produce the build GUID, footprint-centered position and orientation. The original constructor leaf `1897860` copies that GUID to request+20, variant+24, position+28/+2C, orientation BYTE+30, session WORD+A, opcode BYTE+8=0 and flags at+180. `1492B00` assigns one virtual OID from owner+308, publishes one object/accounting record through `1A283B0(..., arg3=0, cache)` and appends a 30-byte pending command. It also handles contained subobjects through the existing vector: do not infer one entire native layout is always one object. Both-family evaluation by itself does not authorize duplicating these native contained-object semantics.

`1491630` flushes opcode1 removal commands first, then dependency-free opcode0 additions, dependent opcode0 additions and opcode2 changes; it uses `1492370`, clears the pending vectors and maps. `1492370` dispatches opcode0 to `1494180`, opcode1 to `1494540`, opcode2 to `1494640`; a dependent add only proceeds when the parent maps to a nonzero world OID. `1494180` calls positively named `CObjectCommandManager::BuildGameObject` at `08C04E0` with the one new GUID. It removes one matching kind0 GUID queue entry before the world factory call. The factory can return null; a missing post-creation lookup `0AFA5B0` causes `0C12B40` cleanup and null return. Thus planner completion, virtual accounting and physical-world success are distinct phases. This static packet does not claim a successful game execution or prove all outer failure recovery.

## 7. Debit, failure refund and retry

`145E310` obtains the request's resource cost vector through `1463F80`, checks participant state, special auxiliary capacity via cache+11C/WORD118, and resource amounts. With the optional aggregate-reservation argument it subtracts earlier reserved amounts before comparison, records requirements via `1464C90`, and returnsfalse for any positive requirement that cannot be met. This must run once for the chosen physical job, not once for each credited family.

`147C0C0` calls `145E870(resourceOwner, costs, auxWORD, +1, ..., isKind1)` after accepting pending work. `145E870` traverses GUID32/signed amount32 cost rows and applies FLOAT delta **-signedMultiplier * amount**. Ordinary GUIDs update the resource tree's FLOAT+20. Special GUID `F6961` goes through `149ABB0` using the auxiliary WORD. There is existing optional cross-island borrowing and bypass/clamping behavior; retain it rather than inventing a second family-specific purse.

`1A52C30` is positively named `CAILayoutPlanner::GameSyncAfterAIThreadRun`. It captures the current job BYTE+10 before applying result-side bookkeeping. State2 calls virtual reset+48 and clears pending pointer; state3 clears it only under existing flagB; states4/5 call reset, clear pending and mark the failure/refund path. If job remained valid and its virtual kind!=B, that failure path invokes `145E870` once with multiplierFFFFFFFF (-1), yielding the positive refund. It may add existing failure state through `1482AD0 ->6DB0A40` and refreshes queue area resolutions through `14750D0`. `1A6CE90` removes a matching queued kind0 GUID for failed state4/5 only in its selected cachekind6..A path; this is not universal queue-wide cancellation.

`1BB2D00(resetFlag0)` clears new GUID1F0, sets construction kind1F4=5, footprint1F8=-1, position200/204=-1, destroys a retained cache copy and clears job10/18. These resets and charge/refund are physical-job lifetime operations. Preserve a new requesting-family carrier through asynchronous planning and clear it at these same boundaries; never refund once per membership. Native state2 means planning/virtual emission completed; physical factory failure occurs later and does not by itself prove a second refund. Any future rollback must reverse the one virtual/full-OID object record and both family memberships as one transaction.

## 8. Separate global scheduled-GUID reservation ledger

The count consumed by `146CF40` is not simply the length of the construction request vector. Its hash owner+90 has sentinel98, bucketsA8, maskC0 and node GUID+10/countDWORD+14. `146C3D0(...arg7=true)` inserts and increments once; `146C610(...arg4=true)` decrements and erases at<=0. `1492860` constructs a small GUID command with opcode=arg4, invokes `6DB18B0` with scheduling flagtrue, and reaches `1A283B0(...arg3=true)` followed by those counter writers.

Original call arguments prove registration opcode0 at `18ABAFE` (owner18AB9F0) and `18BE434` (owner18BDFA0), cancellation opcode1 at `1899A69` (owner18999A0), `18BD665` and `146C5EF`. Normal `1492B00` object publication uses arg3=false; `146C3D0` writes the actual virtual object record and, if its GUID has a positive scheduled count, consumes one reservation with `1492860(...1)`. It is therefore a scheduled-GUID reservation count with an explicit consume/cancel path. The observation does not label all registrars as construction-in-progress buildings; demand's count equation must keep that provenance boundary.

## 9. Required Both integration contract derived from the joins

- Keep native two family demand passes and native common queue priority. Each family selects its new GUID using its own desired/count distribution; each possible replacement choice remains distinct from the new GUID.
- Preserve requesting family through the D0 request and planner/evaluation lifetime. Do not write3 into array indices or infer the family later from a Both-capability GUID.
- A same-GUID queued request does not prove a redundant physical building: retained area and coverage deficits can differ. After the first physical/virtual job, recompute both families and revalidate the other request before charging or placing it. AlreadyPending serializes, but does not provide that reconciliation.
- One admitted physical request owns one build GUID, OID, limit/accounting admission, debit, success/failure/refund and reset. That single object can contribute to two coverage sets with two radii; family credits must not multiply costs, GUID counts or slots.
- One replacement OID removal must satisfy the chosen explicit policy for the **remaining demand of both families**. The native farthest-old-GUID choice and early-removal timing are observable and cannot be treated as an atomic family-local swap.
- Preserve deterministic candidate ties and define new family/request ties explicitly. Do not trust introsort stability, hash traversal order as a cross-save stable identity, or floating NaN comparisons.
- Invalid GUID0, retained IDFFFFFFFF, absent area, radius0 and family outside0/1 must have explicit no-action paths. Existing asset-required constructors can dereference metadata without a defensive null check; do not advertise unknown GUIDs as safe inputs merely because cache getter returns a default.

## Evidence and bounds

See `selection-receipt.json` for original unwind-owner fragments, complete BN pagination, excluded failed lookups, raw artifact SHA256 values and the helper/packet hashes. `orig-*.asm` fixes the original instruction widths and branch polarity at selected joins; bounded CFG receipts prove the two outside-function leaf continuations. Raw nearby-offset scans are discovery scopes, not whole-program absence proofs. The packet closes the native transport and accounting decisions necessary to specify dual-family work; it does not fabricate runtime validation, semantic names for every diagnostic status, or physical-factory rollback not observed in the inspected callers.
