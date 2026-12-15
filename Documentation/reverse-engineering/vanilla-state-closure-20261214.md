# Vanilla bug state-chain continuation, 2026-12-14/15

This documentation-only pass continues the [additional bug-system audit](vanilla-backlog-followup-20261214.md). It follows open producers, serialization, callbacks, failure exits and cleanup using Binary Ninja and independent exact-image instruction/data checks. It adds four topic dossiers; it does not change NativeFixes, the host, configuration or game/save data. No gameplay policy or implementation acceptance follows from this static audit.

## What is now connected

| Reports | New evidence | Remaining causal boundary |
| --- | --- | --- |
| 2: Pirate comeback | [Quest restore, terminal retirement and presence removal](vanilla-pirate-load-closure-20261214.md). Runtime quest IDs and state survive their codecs; retired-list lookup remains available during OnEndQuest. A false-presence packet can autoabort giver-related quests and make Pirate handling rearm the comeback deadline. | The actual false-presence/load event and first erroneous writer in an affected save; loaded fleet/objective-group correctness and complete component initialization order. |
| 3: Attack/avoidance loop | [Squad task to unit command handoff](vanilla-squad-handoff-20261214.md). Front Flee blocks this nearby-attack decision; enqueue and later command issue are separate. TickFlee conditionally replaces the unit destination, then finishes when any admitted member is within10 units. | Exact tower danger/strength operands, command-class removal policies and repeated target reacquisition in the failing scenario. A saved Flee task plus old attack state can be a transient handoff. |
| 6/7: Flicker and black/coloured output | [Terrain completion/error/cancellation](vanilla-render-failure-20261214.md). Actual owner/vtable/thunk joins are closed. Unsuccessful normal completion balances outstanding count but leaves a pending existing tile; the same producer does not retry it. Cancel dispatch chooses an empty slot instead of normal decrement, while tile retirement clears pending. | Full counter reset/enable/owner lifetime, actual resource failure and visual fallback; no newspaper/portrait caller or common cause established. A permanent counter leak is not proved. |
| 8: Hotel happiness extremes | [Outer owner, restored calculator and refresh gates](vanilla-hotel-restore-20261214.md). Load and owner change are distinct; failed formula refresh does not suppress later residence copying. Dirty is cleared before recomputation prerequisites. | First source of the extreme saved/live value and whether the failing gate combination occurs in ordinary Vanilla. Valid unmodified formula inputs still do not explain ±90000. |
| 12: Water-Kontor quest spawn | [Concrete asset and automatic provider path](vanilla-hotel-restore-20261214.md#quest12-asset101581-selects-a-specific-automatic-area-path). Asset101581 explicitly uses OnTerrain; its Mesh property/parser/ordinal selects the area-oriented automatic branch for the inspected quest. | Which registered provider is actually returned, candidate geometry/reachability, empty-result consumption and retry. This is not a universal land default for omitted SpawnAreaType. |

Reports4/5 retain their earlier [ceasefire price](vanilla-pirate-systems-20261214.md) and [first-autosave](vanilla-first-autosave-20261214.md) contracts: recipient company Level versus human ProgressLevel, and request-before-event versus snapshot-after-synchronous-callbacks. This pass supplies no new complete Pirate-Level evolution, missing startup-state owner or matched failing-save reproduction. Reports1/9/10/11/13 remain linked from the [NativeFixes review map](nativefixes-vanilla-review-20261214.md); this continuation does not silently expand their coverage.

## Corrections that later chats must carry forward

- **QuestState is WORD at quest+1F0**, next to assignee WORD+1F2. Native enum ordinals and dataset IDs differ. Native4 is Failed; native5 is AbortedAutomatically. Pirate's state4-to-resettle branch is therefore not a generic quest-success branch. The new quest chapter supersedes any wider field or ambiguous ordinal description in the historically pinned audit.
- **Active-list removal is not object disappearance.** The manager appends ended quests to the retired list before emitting OnEndQuest, and its lookup searches both lists. A normal callback does not fail merely because its quest has ended.
- **The apparent serializer-to-tick Pseudo C tail is not a proved load edge.** Happiness serializer AB1CC0 normally tails to the scalar codec; AB2690 is a separately selected tick slot. Original instructions override the reconstructed noreturn fallthrough.
- **Flee handling, queued task and active unit command are separate observations.** A true flee-decision result can occur without insertion when its movement-validity byte is false. Finishing Destroy calls SetStance, while later TickFlee reaches selective ClearCommands/SetCommand.
- **Request done, success, cancelled and tile pending belong to separate state fields.** Normal error and cancellation select different callbacks. A balanced error counter does not imply a usable tile; a cancellation path without the normal decrement does not alone prove a persistent global leak.

Earlier dated chapters/receipts retain their exact historical bytes. These corrections are additive, not a repinning of older evidence.

## Starting points for a specific bug chat

The chapter tables give precise RVAs, bases, widths, parameters and branch gates. A subsequent permitted runtime investigation can now concentrate on a short causal sequence rather than rediscovering the subsystem:

1. Pirate: restored runtime QuestID/state/reason and tracked IDs → false-presence packet → terminal state writer → retired-list event → resettle/rearm decision.
2. Combat: selected danger/strength inputs → flee result and validity pair → front task/destination → per-unit current command/removal decision → distance test → next target selection.
3. Terrain: owner generation and counted request → success/done/cancel markers → actual callback slot → count/pending/grid entry → retry or retirement.
4. Hotel: saved calculator float/index/requirement → current attractiveness level/dirty → formula admission and write → residence category copy → UI observation.
5. Quest placement: exact effective asset and mask → anchor/session/area → automatic classification → selected provider → rejected/accepted candidates and quest outcome.

These are investigation boundaries, not instructions to insert arbitrary hooks. Feature-specific native audit, lifetime/authority checks and relevant game/save/MP acceptance remain necessary before a concrete fix is admitted.

## Inputs, receipts and checks

New native findings are Ubisoft-specific, SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version21.35902.2.34203. Each topic links its compact exact-input receipt. Binary Ninja Free6.0.10905 native MCP output was cross-checked against original PE bytes with pefile/Capstone. Guided/unresolved exports, partial unwind ranges and inferred ABI types are explicitly qualified or excluded. Newly checked source/data identities do not establish Steam parity.

The [validation receipt](../reference/validation/vanilla-state-closure-20261214.json) pins these new chapters and receipts and records read-only format/JSON/link and evidence checks. Raw work remains local-only under `ModDrafts/Vanilla-State-Chains-20261214/out/`. No extra executable/database copy was retained. The analysis item opened for this task was closed without saving; other sessions were left alone. There was no build, original-code execution, game, save/restore or multiplayer test.

Curated function inventory counts are unchanged. The new dossiers deepen existing topics; they are not callable SDK exports. No commit, publication or synchronization is part of this task.
