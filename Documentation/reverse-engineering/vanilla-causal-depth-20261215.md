# Further causal boundaries in the Vanilla bug backlog, 2026-12-15

This documentation-only pass continues the [previous state-chain audit](vanilla-state-closure-20261214.md). It deepens four open native subsystems with Binary Ninja and independent PE instruction/data checks. It adds concrete producers, conversion rules, callback execution and lifetime boundaries; it does not change NativeFixes, the host, configuration or game/save data. No live reproduction or implementation acceptance follows from these static findings.

## New connections and exclusions

| Reports | New owning chapter | What this changes in the causal investigation |
| --- | --- | --- |
| 2: Pirate comeback | [Presence producers and objective restore/completion](vanilla-pirate-lifecycle-20261215.md) | Found direct false-presence is emitted by the deadline/rearm writer, even with duration0 on its valid-config path. It must not be assumed an independent first load trigger. Mode7 reconstructs active and retired objective links; callback installation, actual execution and completion-byte writing are now separated. |
| 3: Attack/avoidance loop | [Strength formula and harbour aggregation](vanilla-combat-strength-20261215.md) | Configured ship/defense point fields, runtime Attackable ratio, own/opposing buckets and finite-value flee arithmetic are joined. Target assessment can add registered harbour-area objects and nearby ships; it is not a simulation of which guns can currently fire. |
| 6/7: Flicker and black/coloured output | [Terrain cache lifetime and mode](vanilla-terrain-lifetime-20261215.md) | Actual global cache allocation initializes enablement and the outstanding count; its owning shutdown frees the cache. A concrete session Terrain deletion chain reaches tile cleanup, which must be distinguished from global cache replacement/reset. |
| 8: Hotel happiness extremes | [Index lifetime and archive representations](vanilla-hotel-index-lifecycle-20261215.md) | Missing/wrong-size index resets to-1. Modern floats restore exact bits; legacy eight-byte values use signed64/4096. Successful recomputation never reads the previously saved required-level field. A bad requirement alone is therefore excluded as its extreme-value producer on that route. |

The earlier autosave, ceasefire, quest-placement and implemented NativeFixes audits retain their original scope. This pass does not claim new closure for their remaining causal questions. Read the [backlog map](vanilla-backlog-followup-20261214.md) and [implementation review map](nativefixes-vanilla-review-20261214.md) for all thirteen reports.

## Restrictions on earlier hypotheses

**A compatible event graph is not a first cause.** The previous `false presence -> quest abort -> OnEndQuest -> rearm` chain remains conditional. The newly identified direct producer places false presence after a rearm on those paths. Clearing tracked IDs, terminal-state rejection and list retirement constrain repetition. Neither a self-sustaining loop nor the original bad reload event follows from drawing a cycle.

**Binding a completion callback is not executing it.** Quest restoration installs callable storage via a swap helper. A separate condition emitter invokes its execution slot, leading to the concrete `objectiveContainer+8=1` writer. Which loaded prebuilt-group condition first becomes incorrect remains unproved. Native state3/completion and native state4/failure have different Pirate outcomes.

**AI military points are not live firing power.** The checked strength producer combines configured ship/defense values with a runtime signed-WORD ratio. Its base does not derive damage, range, reload or LOS. The harbour aggregation body does not apply a fresh per-object distance/LOS test; area membership and eligibility remain upstream prerequisites. The actual towers and contributions in the reported scenario still need identification. Conservative valuation is not by itself a defect.

**Session Terrain cleanup is not automatically a global counter reset.** Tile cancellation/retirement and global cache lifetime have distinct owners. The new initialization/free pair provides a genuine reset boundary, but a session deletion reaching the known tile cleanup does not demonstrate that it also replaces that global cache. Earlier conditional cancellation-balance findings remain conditional.

**Restored fields have different roles.** The hotel codec's modern/legacy float, signed index and enum compatibility routes cannot be treated as one generic load operation. Current valid constructor/loop state preserves index bounds for a fixed table. Restored required-level data is overwritten from current inputs on successful formula refresh; an extreme retained float, invalid index/table, effective formula inputs or later residence divergence remain separate potential paths. No unchanged-Vanilla invalid-index producer or extreme-value generator was established.

## Concrete remaining observation points

| Subsystem | Next value/order that would distinguish causes |
| --- | --- |
| Pirate | First deadline writer versus first condition completion after mode7; restored group membership, tracked runtime IDs, state/reason and false-presence delivery order. Generic Pirate virtual+28 dispatch remains open. |
| Combat | Own pair/mask, exact admitted opponent objects/buckets, selected threshold/factor, area vector and target-assessment result before the next task/command transition. Complete harbour collector registration and command-class removal policies remain open. |
| Terrain | Global cache generation/enablement/count across actual counted cancellation, owner shutdown/reinitialization versus session tile cleanup, and a real failed resource/frame. No portrait/newspaper join or common cause is established. |
| Hotel | First restored float/index bits and effective table identity, first successful formula inputs/output, refresh rejection, and the later residence-category value. A saved bad requirement is not enough. |

These are bounded research frontiers, not permission to insert arbitrary runtime hooks or expose pointers. Any later fix must complete its feature-specific source/lifetime/authority audit and relevant game/save/MP acceptance.

## Evidence and maintenance

New native semantics are Ubisoft-only, executable SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version21.35902.2.34203. Each chapter links its compact source-bound JSON receipt, with Binary Ninja Free6.0.10905 native MCP exports and independently checked original bytes. Guided/unresolved functions, bounded searches and split unwind fragments retain explicit limitations. No Steam transfer is inferred.

The [validation receipt](../reference/validation/vanilla-causal-depth-20261215.json) pins these additions and records format/link/JSON, raw-export hash and selected original-byte checks. Raw requests, exports and ad-hoc scripts stay local-only in `ModDrafts/Vanilla-Causal-Depth-20261215/out/`. Historical chapters/receipts were preserved; no curated inventory rebuild was needed. The task's own analysis item was closed without saving. No build, native-body execution, game/save/MP test, commit or publication was performed.
