# Both danger: post-deserialization callbacks and reconstruction order

Read with the [consolidated lifecycle contract](combat-danger-lifecycle-20261216.md), [machine evidence/state contract](../reference/combat-danger-lifecycle-20261216.json) and [validation](../reference/validation/combat-danger-lifecycle-20261216.json). The named raw subpacket receipt is retained under ignored task output and embedded with its digest in that portable receipt.

Static exact-Ubisoft supplement,2026-12-16. Anno1800.exe21.35902.2.34203 SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base `0x140000000`. RVAs/offsets are hexadecimal; explicit counts and mode/state ordinals are decimal. Read-only Binary Ninja Free6.0.10905 shared view39/item20; original PE instructions and all CHAININFO parts independently checked. No original-body/game/save/MP execution or mod implementation. restore-receipt.json seals complete selected exports and exact original evidence.

## The forced callbacks have actual dispatchers

The earlier packet established Blocking and Walking danger calls, but did not identify their indirect +28 dispatcher. That dispatcher is now positively traced. Runtime CGameObject vtable base510A730 has +20=C0C900 archive, +28=C0D860 first post-deserialization pass and +30=C0DA70 later pass. Property and object vtable offsets belong to different receiver families; do not invoke object+28 as though it were property+28.

| Stage | Concrete route and inputs | Ordering and result |
| --- | --- | --- |
| First object pass | C0D860(object,archiveContext) requires objectBYTE54==3; constructs callback vtable510A658 with captured context, then C0B380. Its +10 callback C2EF50 loads the property pointer from the supplied pointer slot, forwards captured context in RDX and tail-jumps property vtable+20. | Component InitAfterSerialize callbacks run before object54 becomes4. The wrapper's later state/accounting work is retained. |
| Later object pass | C0DA70 constructs callback vtable510A5B0 with captured member thunkC35E04, then C0B380. CallbackC2EF10 loads that captured function and the property pointer, tail-jumps it. | Complete outside-pdata C35E04 is MOV RAX,[RCX]; JMP[RAX+28]. This resolves the formerly indirect property+28 call. |
| Blocking later callback | Actual vtable base5120558, +28 slot at5120580 ->CFFF70. | Runs D03AD0 first, then eligible Attacker13C ->CFB3D0(current owner active bit,FFFF,force1), then returnsAL1. The slot address5120580 is not the vtable base. |
| Walking later callback | Actual vtable base5122650, +28 slot at5122678 ->DDCD20. | Optional existing movement work precedes DDD530(active1,FFFF,force1); further Walking work follows. Its final return isAL1. |

C0B380 visits the asset's ordered property identities obtained through1FE6A70, resolves actual runtime properties through object virtual+18, and calls the supplied callback. A false callback is held in a temporary list; further passes retry while some callback makes progress. Successful properties are removed from that retry list. It does not loop unconditionally until every subsystem succeeds. In particular, Blocking/Walking callbacks return true even if their inner danger gates do not add a contribution. A successful property pass is not proof of grid-cell writes or complete Both registration.

The regular AreaObjectManager constructor7B1760 sets vtable50D2BC0, names it AreaObjectManager, and constructs seven0xB8 object buckets. Its +B8=7B4000 first iterates/reindexes the bucket records then calls each primary object's virtual+28. Its +C0=7B4140 calls virtual+30 for both primary and secondary bucket lists across all seven kinds, then performs normal bucket cleanup. Preserve the existing iteration protection/deferred-container work; do not duplicate that loop once per danger channel.

## A complete local materialization order

7B6070 reconstructs/materializes objects from its supplied archive records using modeE context. Its output vector contains actual reconstructed object pointers, with separate failure/cleanup branches. After its optional supplied callback, original7B64C0..7B64E0 iterates the output and calls object virtual+28(context) immediately followed by virtual+30(). For the regular CGameObject vtable this positively joins C0D860 then C0DA70 and the property +20 then +28 phases. A non-null reconstruction vector and callback invocation remain distinct from all inner eligibility/grid writes succeeding. This selected modeE materialization path is not a declaration that all ordinary save loads use modeE or the same caller.

The source-side Attacker post-deserialization callback also has a corrected entry interpretation. Property vtable+20 CF5450 is an original5-byte E9 thunk to6B882D0. Complete actual body reads contextDWORD10 and admits modes7,8,9,E, obtains/rebuilds Attacker+10 throughCFBEA0 and updates military registry18E35B0. It does not callCFB3D0. The archive's missing danger fields and this successful military enrollment do not establish danger registration; the later Blocking/Walking callbacks supply that separate route.

## Actual loader completion and the remaining holder boundary

72D9B0 is independently named CSessionLoaderJob::FinishLoading and calls72DBB0 while its admitted job branch is active, before setting job stateBYTE4C=E.72DBB0 is independently named InitAfterLoadComplete. It selects/restores context and at original72DFDB..72DFEC calls E9320 then the returned object's virtual+C0.

Complete E9320 reads TLS1580 context, applies its existing optional role gate viaD22B0({true,13}) and returns context+208 or null. It is not a generic raw GameSession pointer. The matched regular manager family is constructed by88A8C0 with vtable50E7C60. Its+C0=88C500, which does its existing per-player work and invokes virtual+1B0 with callback5051150. Slot+1B0=88EEB0; callback+10=EB1B0 loads a manager pointer and tail-jumps its+C0.

88EEB0 first visits manager pointers in its global vector+28/+30. It then visits each non-null pair entry in+58/+60 with stride10, temporarily installs that entry in TLS15A8, and runs callback50E1010+10=9300D0. That callback forwards the pointer at current TLS15A8 context+50 into the original supplied manager callback. Prior TLS15A8 is restored afterwards. Thus this is a real load-completion manager-C0 visitation route, not a direct static caller of7B4140 orCFFF70.

The positively typed AreaObjectManager+C0 ->object+30 ->property+28 chain is established independently above. The exact intermediate composite/registry ownership joining every possible session+50 root to every contained AreaObjectManager is not certified by this selected packet. Do not equate equal +50/+E8 offsets on different owners or replace a missing typed join by a guessed vtable. The source callback and local materialization chain close the concrete rebuild behavior; complete outer same-save/world-retirement chronology remains a separate requirement. This packet does not prove that every reload allocates fresh danger grids or that calling the final loader event alone is a safe reset API.

## IdleTickCount is saved; danger membership is not

Walking archive is DD9740 (vtable+98), not DDB4D0. The latter is a debug display producing PropertyWalking:<br> and effective speed descriptions. Fresh complete DD9740 resolves the Walking asset and serializes its movement state, including archive reader/writer099A40 with literal IdleTickCount, pointer Walking+28 and defaultBYTE0. The exact original argument setup is retained. Nearby fields are Moving (Walking18 bit0), WasMoving (bit1), and CatchUpFactor FLOAT14. ModeE/read has additional position restoration throughDD9FC0; it is not the danger updater.

The idle counter's persisted BYTE is a different state domain from Attacker's derived three-QWORD participant mask and packed position. A saved idle count>=50 can therefore permit the later forced Walking callback to register immediately; a count<50 or missing/default field remains subject to DDD530's original readiness gate. Force1 does not mean ignore IdleTickCount, owner flags, source type/layer, participant, grid or cache availability. The source field is named IdleTickCount, but exact seconds/frames must follow the actual Walking tick scheduler, not this archive's name.

No saved registration bitset/XY has been found in the complete selected Attacker archive; the previous packet already proves constructor initialization. A Both extension should treat each layer's mask, grid incarnation and old footprint as derived state, while allowing Vanilla's real saved Walking state to restore normally. Preserve legitimate readiness gating instead of forcibly assigning50 to make every loaded source appear registered.

## Derived Both load/teardown contract

For a freshly constructed source in a freshly allocated/cleared grid owner, start independent Ground/Air membership empty, run the established native readiness/owner/participant policy, and register each admitted layer once. Keep the saved Walking state independent. A later successful property callback cannot substitute for observing whether each layer/participant contribution was actually established.

For reusing a source or grid incarnation, clear neither layer's registration history before the old contributions are retired or the old grid owner is positively destroyed. Re-entering forced callbacks with old nonempty masks is not a full grid rebuild: native state can suppress repeated adds. Conversely, preserving grid contents but clearing masks can double contributions. The root grid-owner packet owns allocation/reuse/free evidence; this source packet does not infer a reload-wide owner replacement from one destructor or callback.

Maintain the existing object/property visitor count and initialization side effects once per physical source. Split the danger registration itself into independent layer operations, not the entire object post-load callback or its unrelated movement/military bookkeeping. No raw grid/member pointer belongs in a persisted extension record. Test real load completion, saved idle count below/at threshold, deferred eligibility, reused source/session IDs, repeated forced callback, partial layer absence, session retirement and peers before calling an implementation accepted. These are future unexecuted acceptance obligations.
