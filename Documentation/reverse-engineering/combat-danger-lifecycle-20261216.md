# Both danger registration: transitions, removal and load reconstruction

This continues [the independent danger-channel audit](combat-dual-danger-20261216.md) and [Both capability readiness](combat-type-combination-readiness-20261216.md). It supplies the actual transition and reconstruction producers behind the earlier derived requirements. Read the four detailed contracts: [movement and upgrades](combat-danger-transitions-20261216.md), [participant events](combat-danger-participant-events-20261216.md), [post-load dispatch](combat-danger-load-rebuild-20261216.md), and [grid-owner lifetime](combat-danger-grid-owner-20261216.md). The [machine receipt and state contract](../reference/combat-danger-lifecycle-20261216.json) and [validation](../reference/validation/combat-danger-lifecycle-20261216.json) retain exact source identity, instructions, frontiers and qualifications.

Static original-Ubisoft analysis,2026-12-16: Anno1800.exe21.35902.2.34203, SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred image base `0x140000000`. RVAs, offsets, sizes and flag masks below are hexadecimal; explicit enum/state/event ordinals and arithmetic constants are decimal. Read-only Binary Ninja Free6.0.10905 view39/item20, original PE, Capstone5.0.7 and pefile2023.2.7. No native-body/game/save/MP execution, implementation or mod changes. New carrier/policy requirements are deductions from these source contracts, not an already exposed API.

## The important new closures

The original producerCFB3D0 still supports one influenced layer and one shared169-participant mask. Calling its helper twice with that SAME mask suppresses the second layer. This remains the reason Both needs independent Ground/Air membership. The continuation additionally establishes:

- WalkingBYTE28 is **IdleTickCount**, an archived saturating counter, not a generic state ordinal or a delay measured in seconds.
- Movement removal, idle re-add, ordinary object state and actual UpgradeList before/after dispatch are positively connected; dependent upgrades have an earlier rebuild exception.
- Diplomacy has explicit participant-targeted updates, with immediate and deferred delivery. All-participant removal recomputes current diplomacy; it does not automatically union old registered participants.
- The post-load property+28 dispatcher actually reaches BlockingCFFF70 and WalkingDDCD20. Attacker's earlier property+20 callback handles a separate military registry.
- Grid rows are owned by a nested CPathManager context. Missing rows start zero; requesting an existing key does not clear it. Whole owner destruction frees cells, which is a different terminal condition from subtracting one live source.

## Native registration state and operation parameters

| Producer/state | Exact representation | Consequence for Both |
| --- | --- | --- |
| CFB3D0 |RCX=runtimeAttacker, DL=active byte, R8W=participant selector, R9B=force byte |Keep Boolean, participant and force domains separate. No semantic return or extra SIMD input is established. |
| RuntimeAttacker+48/50/58 |ThreeQWORD registration bits, participant0..168 |One per-participant mask shared by Vanilla layers. Both needs independent(layer,participant) state. |
| RuntimeAttacker+60/62 |Packed16 XY retained while any bit remains |Native remembers old position; it does not store old radius, type, layer, grid generation or a separate cohort per layer. |
| Source layer/radius |Current BasicAttackType ->nested influenced-layer mapping; CF7230 effective range |Even inactive calls re-read CURRENT configuration. Old-position caching alone cannot remove an old footprint after arbitrary type/layer/range changes. |
| Selector0..168 |Direct CFBA30 for that participant |Can retire an explicitly retained participant without regenerating the current enemy list. |
| SelectorFFFF or other>A8 |C19BB0(owner,1) ->9B4670 participant record ->E2D010(...,0,169), then callbacks |This is current diplomacy selection, not an unconditional sweep over every set registration bit. |
| Force1 |Bypasses selected TLS-context suppression |It does not bypass missing owner/configuration/grid, ownerWORD2E bit4000, invalid type/layer, Walking idle admission, or mask idempotence. It is not clear-and-rebuild. |

CFBA30 selects existing keytag2/Ground or3/Air plus participant and compares the requested active Boolean against the supplied participant bit. A transition invokes1BEE590 with WORD cell delta+10/-10 decimal, thenD65010 changes the bit. No transition means no second contribution. A missing row does neither. The grid updater can return without writing if its current TLS cache/context is absent while the outer helper still changes its bit; preserve native readiness rather than treating a bit as an unconditional write acknowledgment.

For ordinary finite nonnegative range whose ceiling fits signed32, source radius is min(ceil(CF7230(range)/8),30decimal); conversion precedes capping. Grid cell coordinates use signed division and bounds checks. No new behavior for NaN, overflow, arbitrary negative configuration or WORD accumulation saturation is certified.

## Movement and state: remove before moving, re-add after admitted idle work

DDA940 removes the current danger contribution before1C09000 consumes the new coordinate/path input and marks movement. Its IdleTickCount reset is conditional on the actual cursor branch, not unconditional on every invocation. DDA640, positively named OnFinishMoving, clears the movement flag. DD82A0 reaches idle handling when not moving and attemptsDDD530(active1,FFFF,force0) at counter50 before its possible increment. FF saturates theBYTE counter.

D2A750 can hold that increment under recent-attack/recent-fire predicates, so a counter at50 can produce repeated add attempts. Native mask idempotence prevents repeated cell additions on the admitted same layer/participant. If an add fails and the counter advances to51, this equality gate does not retry on every later update; other notifications/rebuild paths are separate. Neither50 nor the number of handler calls establishes50frames, seconds or simulation ticks; preserve the real scheduling/branch contract.

DDD530 admits removal after its Attacker lookup independently of the active idle threshold, but its delegatedCFB3D0 owner/configuration/context gates still apply. An active request below50 returns; at/above50 the additional property16C/value checks remain. A Both implementation must apply the admitted physical active decision to its intended layers, not invent one activation timer per attack family.

The existing C10570 ChangeState producer writes objectDWORD58 then dispatches numeric state event7. Blocking's event handler recomputes active from the current low bit even when that bit did not change; the earlier [blueprint audit](nativefixes-blueprint-audit-20261214.md) owns the exact blueprint20/21->1 qualification. Preserve inactive teardown and those existing state gates. Repeated state notifications are not a reason to clear masks or add twice.

## Range upgrades: the ordinary bracket and its important exception

Actual UpgradeList addDD3A30/removeDD3C70 distinguish desired bookkeeping from the effective asset vector. The ordinary admitted object-state4 path uses a change predicate, dispatchesC0BD60(owner,3) through propertyvirtual+38, rebuilds the effective vector throughDD47F0, then dispatchesC0BED0(owner,2,...,1). Its post stage visits property+8 followed by+10. Walking/Blocking pre handlers remove old danger; post handlers can re-add using the new range and existing active/idle rules.

That ordinary bracket positively explains how old radius can remain available for removal despiteCFB3D0 recomputing it. It is **not universal**: desired-dependent helpersDD44B0 andDD4180 can callDD47F0 before the outer pre-dispatch. The subsequent DD3E80 change/membership predicate can skip that outer bracket, with its special multiplicity handling retained. The [transition supplement](combat-danger-transitions-20261216.md) records exact gates/sites. Do not promise that every native upgrade mutation is already safe for old-footprint subtraction, or that observing only the outer callback covers all effective-vector writes.

Derived requirement: retain the radius actually used for each registered channel, and invalidate/reconcile at every relevant effective-policy writer. Do not read an already changed upgrade/type/profile to reconstruct a supposed old radius. Direct hot mutation of a source type, layer or host registry has no certified removal/reselection contract here.

## Participant and ownership changes: current selection is not historical membership

CDiplomaticRelation::FireChangeEvent10D3550 emits the typed DiplomaticRelationChangedEvent after selected relation-vector mutations. Its payload contains source/target participants, added/removed state words and a flag; scope selector8 is not by itself the typed event identity. The participant supplement closes the receiver10809D0, direction tests, participant-vector mutation and source/target callback capture.

107BC90 filters existing source owners and visits Blocking112 via10B5320 and Walking16F via10B52A0. The captured participant is forwarded explicitly. In the admitted removal branch this can reach the old opponent after the relation changed, without depending on the new all-enemies list. CFBA30 itself has no diplomacy predicate. Do not replace these directional conditions with a guessed symmetric 'at war' Boolean.

Delivery is not universally complete whenFireChangeEvent returns. A typed synchronous handler can forward throughE111C0/E14F30 into a captured-context deferred commandE15730, whose51ED20 executor restores context and later invokes copied callbacks. Direct and deferred paths retain different timing. An extension must retain source/session incarnation and old registration state until its applicable transition is processed; an enqueue observation does not prove a cell was updated.

C19BB0's ownership modes matter:0 bypasses the selected Rentable override, modes1..4 may use runtimeRentable162 WORD10; fallback is objectWORD+C. PirateFlag is not established by that getter and its separate trigger must not be invented. The current E2D010 selection and explicit event route do not prove all owner-transfer or special-hostility transitions globally covered.

The selected CFB3D0 producer does not branch on Attacker IsDisabledBYTE38 or IsBlindedDWORD40. The actual Attacker event handler can update search/weapon fields without itself registering danger. These fields must not be used as an invented universal danger switch; preserve the separately proved owner/idle/context policy.

## What actually runs after loading

The [load supplement](combat-danger-load-rebuild-20261216.md) follows the actual loader/world/manager/object passes and original member thunks. At the closed object boundary:

| Pass | Positive dispatch | Danger consequence |
| --- | --- | --- |
| Object InitAfterSerialize |AreaObjectManager7B4000 ->objectvirtual+28=C0D860 ->ordered-property visitor ->property+20 |AttackerCF5450 resolves its original stub6B882D0 and joins the separate military registry. This is not the final danger replay. Walking restores/initializes its own path state. |
| Later object pass |AreaObjectManager7B4140 ->objectvirtual+30=C0DA70 ->C0B380 ->functorC2EF10 ->capturedthunkC35E04 ->property+28 |BlockingCFFF70 andWalkingDDCD20 can reach danger with force1. The original property-vtable jump closes the indirect edge. |

C0B380 retains false callbacks for another pass only while some callback makes progress. BlockingCFFF70 andWalkingDDCD20 returnAL1 even when an inner danger gate produces no contribution; success of that visitor is not a cell-write acknowledgment. The selected local materializer7B6070, modeE, calls object+28(context) immediately followed by+30 for each reconstructed output object. This closes a concrete local phase order without declaring all save loads to be modeE.

New runtimeAttacker construction clears its mask and packedXY. Its selected archiveCF4DA0 does not save those fields. WalkingDD9740 **does** save IdleTickCount through the originalBYTE archive path. Therefore reconstruction combines fresh derived membership with restored owner/Walking state; it is not equivalent to setting every source active unconditionally. Walking's forced callback still runs its idle/configuration checks. Force does not reset or bypass the lower registration mask.

The known global route is SessionLoader72DBB0 ->E9320/current world ->worldvirtual+C0=88C500 ->manager enumeration88EEB0 withEB1B0's JMP[manager+C0], including a session-scoped forwarding path. The supplement distinguishes directly proved typed joins from any residual outer session/teardown ordering boundary. A positively reached callback is not evidence that every source passed its gates, that rows were ready, or that a live reload succeeded.

## Grid generation: rebuild a new map, reconcile a retained map

8C7EE0 returns CPathManager, not the bare world pointer returned byE9320. The danger chain is CPathManager+220 ->owned218-byte path context ->+78 grid manager ->sorted28-byte rows.1BEE760 allocates/zeroes cells only for a missing key; existing rows return unchanged. Row insertion can move vector elements, so a raw row/embedded-grid address is not a stable key even while the manager lives.

The actual tag2/tag3 row initializer106B8D0 is runtime componentvirtual+8 (vtable5145300), admitted arguments0/1. Its constructor only initializes state; its+20/+28 callbacks are trivial. Row creation has prerequisites and subscription can still proceed when creation is skipped. This does not establish universal first-ready order relative to every loaded source's+28 danger replay; do not infer grid readiness from constructor/subscription alone.

Whole owner retirement8C9B20 ->1BDD1F0 ->1BDD330 clears its TLS path pointer and frees all+78 row buffers and the manager. This is a bulk terminal state. It does not need subtraction into freed cells. The selected constructors/destructors alone do not prove that every outer load replaces that owner; use the actual generation/teardown identity rather than a remembered sourceOID or allocator address.

| Transition | Required extension-owned state action |
| --- | --- |
| New grid generation, new source |Start both channel masks empty; add only after native owner/row/state readiness and the admitted rebuild callback. |
| Repeated rebuild callback in same generation |Keep per-layer/participant idempotence; do not zero already-live masks and add again. |
| Remove one source while grid generation remains live |Subtract each actually registered old key/XY/radius/cohort once, then release its registration state. |
| Whole old grid generation retired |Invalidate that generation without dereferencing/subtracting into freed storage. New grid replay begins empty. |
| Grid row newly inserted or vector moved |Re-resolve key against the live owner; do not reuse a vector-element address. |
| Range/type/layer/participant changes while registered |Retire old stored footprints before publishing the applicable new registration; keep other channels/participants intact. |
| No current owner/configuration/row/cache |Do not claim success or silently forget an old live contribution; distinguish pending reconciliation from an actually retired generation. |

## A concrete carrier and sequencing contract for future implementation

The existing runtimeAttacker owner/pool geometry is unchanged by this documentation. A future host-owned carrier would need, conceptually: full source identity plus incarnation, grid-owner/session generation, independent channel membership masks, the old grid key/participant cohort, packed/expandedXY and actual radius for each committed footprint, and explicit empty/registered/pending/retired status. These are required facts, not an allocated C++ layout or public SDK fields. A current invalid type cannot replace the old registration key.

Do not clear a shared Ground/Air grid to repair one source: its cells aggregate contributions from other sources too. The safe unit of live reconciliation is that source's stored footprint; bulk invalidation belongs to actual whole-owner retirement.

On a live-grid transition: identify old committed records; retire their old footprints in the proper owning context; publish changed policy/owner state; add newly admitted records; preserve unaffected records and duplicate-call idempotence. On generation destruction: end the old generation first and discard its carrier records without touching freed maps; after construction/row readiness replay from the current source state. If native delivery is deferred, distinguish captured notification identity from the later world's current context and reject stale-incarnation work under an audited policy.

Do not call all original Blocking/Walking work once per layer. Preserve one physical object's path/military/state bookkeeping; expand only the intended danger effect and its state. Keep ordinary Both surface sources as Ship targets with their existing respectedGround key. A multi-respected-layer target, extra danger layer and two independent weapon batteries are unrelated features.

## Static closure and remaining acceptance

The new source chains substantially close the previous anonymous idle state, diplomacy receiver, indirect load callback and grid-owner lifetime gaps. Selected native paths and their exceptions are documented with exact original widths. The global first-ready ordering, every owner-transfer/special-hostility producer and every live load/error/peer execution are not asserted as universally proved. The detailed supplements identify the finite boundary of each positive chain.

Future acceptance needs stationary/moving sources, counter49/50/FF and combat-held increments; repeated state/rebuild calls; simple/dependent upgrade changes; diplomacy in both directions and deferred delivery; source removal with a live grid versus whole grid destruction; same/different save with reusedOID/pointers; missing/delayed rows/cache; and deterministic peer behavior. Verify both actual grid-cell deltas and carrier bits, not only callback/log counts. There was no gameplay, save/MP certificate or change to NativeModBase/NativeFixes.
