# Construction failure: speculative state, dependent objects and refunds

This is the consolidated continuation of [construction notifications](ai-construction-notification-20261215.md) and [Both replacement/failure](combat-both-lifecycle-20261215.md). Read the exact [dependent-object contract](construction-dependent-objects-20261216.md) and [resource-accounting contract](construction-resource-refunds-20261216.md) before changing failure handling. The [machine receipt](../reference/combat-construction-readiness-20261216.json) and [validation](../reference/validation/combat-construction-readiness-20261216.json) pin the new original-code evidence and unchanged historical dependencies.

Status: static original Ubisoft Anno1800.exe21.35902.2.34203, SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base `0x140000000`, examined2026-12-16. Addresses, offsets, sizes and masks are hexadecimal; explicit counts/state ordinals are decimal. Read-only Binary Ninja Free6.0.10905 view37, independently checked original PE bytes, Capstone5.0.7 and pefile2023.2.7. No game, original function body, modified mod, save or multiplayer was executed. This chapter documents source contracts; proposed acceptance scenarios are unexecuted.

## The transaction has distinct observable stages

The pending planner is not the physical object factory, expected acknowledgements are not success records, and an actual world REMOVE is not the same operation as recursive planned cancellation. These distinctions close the apparent contradiction between normal late-failure cleanup and stale dependent state.

```mermaid
flowchart TD
  A[Request admission and reservations] --> B[147C0C0 creates pending job and debits AI resources]
  B --> C[1492B00 publishes virtual root and children]
  C --> D[1491630 flushes removals, then roots, then dependents]
  D --> E[1492370 appends expected row before attempt]
  E --> F{Parent binding available?}
  F -->|root or resolved dependent| G[1494180 physical factory]
  F -->|dependent missing parent| H[No factory and no world event]
  G --> I[Possible normal ADD and REMOVE snapshots]
  H --> J[Pending row consumed regardless of result]
  I --> J
  J --> K[Expected matching or wait timeout]
  K --> L[Planner state and resource credit remain separate]
```

The virtual `0x30` record carries opcodeBYTE0, sessionWORD2, GUIDDWORD4, variantDWORD8, XY+ C/+10, orientation+14, participantWORD18, virtualOIDQWORD20 and parentVirtualOIDQWORD28. Invalid parent is the native sentinel, not an assumed zero. Actual notification records are a different `0x38` layout and carry weak/world identity. See the [notification producer/order](ai-construction-notification-order-20261215.md) for exact matching and ownership gates.

## Outcome matrix: what is and is not retired

| Outcome | World publication and pending consumption | Retained AI/hierarchy consequence | Resource consequence in the inspected planner chain |
| --- | --- | --- | --- |
| Failure before normal Building OnCreate | No normal root ADD/REMOVE; expected row was already appended; attempted pending row consumed | Speculative root can remain. Children without any old/current parent binding are also consumed without factory calls. | Captured planner state2 has no common failure credit. A null result is not itself a refund trigger. |
| Null after normal initialization and cleanup | Normal root ADD then REMOVE snapshots can be emitted before physical identity clears | Ordinary collector may retire the root once. Actual REMOVE invokes hierarchy recursion0, so unspawned dependents are not recursively cancelled. | Notification reconciliation is not the4/5 resource-credit block. Do not infer repayment from root retirement. |
| Missing-parent dependent | Expected entry appended, lookup fails in both temporary and persistent mappings,1494180 skipped, pending row consumed | Already-published child row and hierarchy link remain without their own world notification | Any flag-gated child accounting remains independent of the parent's pending debit. No implicit retry/refund is synthesized here. |
| Dependent factory succeeds or itself fails late | Each child's own real events must be considered | Spawned child removal can clean its own link for retained kinds3/D. Do not classify all children as permanently stale. | Audit that child's actual command flags/GUID before crediting it. |
| Explicit planned parent REMOVE |1492B00 invokes1493820 with recursion1 | Copies child list, schedules known retained-child REMOVE commands; leaf-kind guards still apply | Flag-gated virtual cost credits are separate from new-job failure credits. |
| Expected wait escapes after21 admitted iterations | Expected object/street vector ends reset | No hierarchy cancellation, virtual REMOVE or pending requeue in that branch | No resource credit there. Twenty-one is not a proven frame/second count. |
| Captured planner state4/5 | Reset and failure retirement under existing guards | Does not by itself prove every dependent world/virtual state was cancelled | Valid retained job, kind!=B: credit current GUID cache+8/category+118; not original paid-cost snapshot. |

Actual world path `148CEF0 ->148D4D0 ->148CC00(E9 thunk) ->6DB18B0 ->1493820(...,0)` positively supplies false recursion. Original148DA86/89 clearR9D/R8D;6DB18D7 testsR9B and forwardsR8B0. In1493820, finding a parent in+248 then taking149388B/149388E skips recursion. Planned1492B00 explicitly suppliesR8B1 at1492C6F/14930AB. This is a real argument/branch distinction, not an absence-of-call inference.

The previous normal root notification closure remains valid: expected matching avoids duplicate virtual insertion/removal; unmatched admitted actual cleanup can retire the root and both defense memberships. Do not replace it with a universal synthetic delete on every null return. Conversely, do not claim that normal parent REMOVE also cancels never-created children.

## Retained state after the wait and during persistence

ConstructionAI+248 is parentVirtualOID -> children (`BuildingsToModules`), and+288 is childVirtualOID -> parent (`ModulesToParent`). Publication establishes both before successful world creation is known. Root success creates a temporary virtual->world pair; dependent resolution first uses this pair vector, then persistent world->virtual nodes at+2D0. A missing pair is distinct from an invalidated weak world object.

1491630 consumes attempted rows without a success branch. The wait timeout only shortens expected vectors; new ADDs allocate the next+308 virtualOID rather than retrying the oldGUID/OID.1B9C8E0 can still consume local GUID counts and positive global scheduled counts without testing expected completion. The numerical demand effect depends on retained object kind/configuration; no claim that every contained object contributes exactly one defense quota is made.

148BAB0 archives pending/expected vectors, nextOID and both named hierarchy maps.148ABB0's broad reset clears much more state, and its false input flag additionally clears hierarchy/mappings/endpoints and resetsOID. Neither broad reset nor archive presence is a per-build rollback contract. Outer load/rebuild behavior has not been exhaustively traced or executed; reload is not a documented repair.

## Resources: three balances, separate transactions

| Layer | Proven owner/data | Effect of a construction debit or credit |
| --- | --- | --- |
| Simulated island materials | CAIBalanceIsland, GUID tree+10, FLOAT node+20 |145E870 adds signed FLOAT deltas; optional borrowing changes donor and recipient island balances. |
| Pending Coins delta | CAIBalanceSession+548/+550/+558,8-byte WORD-category/signedDWORD rows |Money GUID1010017 takes integer CVTTSS2SI/ADD, not a FLOAT or Influence write. |
| Participant AI category budget | Participant state+98, budget+30,1C-byte rows, signedDWORD account+C |148AD50 ->14D4DF0 transfers deltas, clamps signed result to[-1FFFFFFF,+1FFFFFFF], then recomputes allocations. |

Admission145E310 and aggregate reservations are separate from actual pending debit147C0C0. Normal successful ADD producer1BB8FD0 passes the1897860 flag argument0: it does not debit the same building again via1492B00. Request+180 bit1 deliberately enables other virtual cost changes; that branch excludes retained kindsD/3 and must be audited for each independent child/producer. Old replacement credit, new pending debit, child flag-gated debit and failed-job credit are four different possible entries.

Planner4/5 refund re-resolves **current** cached cost vector+8/category+118 after reset. It is not a stored inverse of the initial1463F80 vector, alternate-map debit, or actual world payment. Borrowing can transfer materials from other islands; a later local credit does not restore donors. Floating conversion/rounding and DWORD integer arithmetic are part of the native contract. Cost/profile immutability matters even when every state transition is handled correctly.

Material sync145ECD0 imports pending signed deltas additively, clears that import list, then writes storage-node+20=`max(0,min(signed stock+1C,truncated AI balance))`. It does **not** overwrite the AI FLOAT with world stock or write underlying stock+1C. A missing credit can continue to restrict projected available goods. This is not proof that the same amount was removed from physical stock, and adding a player-stock refund on that premise could create goods.

Coins sync copies/sends the accumulator then clears its rows. Deferred command14D6870 reaches the same consumer14D4DF0 as direct dispatch. Sender clearing is handoff, not proof every rejected participant context applied the update. The pending vector is archived; ordinary economy ticking does not reload these accounts from the real player bank. Production, incoming deltas and broad resets can change later balances, but they do not recognize a particular failed build as repaid.

## Handoff for a future Both implementation

The static chains now distinguish the relevant native owners, exact failure branches, child publication/consumption, world acknowledgement and credit mechanisms. A future host-owned transaction must correlate one physical request with both defense decisions and all actually published child commands. Reconcile already-processed world events before cancellation; retire missing/unspawned virtual children deliberately; settle each actual debit once under its original policy and identity. These are derived requirements, not an exposed rollback API or authorization to mutate gameplay.

Required future acceptance covers early no-OnCreate failure, late ADD/REMOVE, one successful child plus one skipped child, delayed notifications beyond timeout, explicit recursive removal, borrowed materials, Coins direct/deferred transfer, cost changes, both reset flags, save/reload and deterministic peers. Full physical build-cost debit/refund APIs and every producer of world material deltas are not certified by this AI-accounting packet. The evidence supports a complete scoped static handoff, not an implemented or tested generic refund service.
