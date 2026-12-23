# NativeFixes decision register

Initial review 2026-12-23 against local source 321062fda63f03c5c9aa7329ffd1638374d43200 (0.2.0). The Flak entry reflects the subsequent local 0.3.0 change. Start with the [current configuration](../NativeFixes.ini), [registration](../NativeFixes.cpp), [policy](../fixes.h) and host operations below. The [historical report map](../../Documentation/reverse-engineering/nativefixes-vanilla-review-20261214.md) predates the LOS default change and the menu extension.

| Option | Default | Technical decision | Remaining evidence |
| --- | --- | --- | --- |
| [FlakTargeting](#flaktargeting) | Off | Accept for ordinary fire | Live mixed fleets, buff timing, saves and peers |
| [LineOfSight](#lineofsight) | Off | Rework next | Obstruction, command retention and fallback |
| [Blueprint](#blueprint) | On | Accept for combat exclusion | Broad callers and live transitions |
| [StatusChains](#statuschains) | On | Accept for new replacements | Live effects and reload |
| [NotificationIdentity](#notificationidentity) | On | Accept for moving target identity | Repeated delivery and player feedback |
| [DlcSlotOrePersistence](#dlcslotorepersistence) | Off | Accept for bound edits | Historical Ubisoft single-player evidence only in game |
| [ModuleParentSelection](#moduleparentselection) | Off | Accept as a menu extension | Real mod pair and placement |

Acceptance here concerns the mechanism within the stated scope. No feature has multiplayer sign-off. An unresolved report stays open even when one contributing defect is understood. No workaround exception has been granted.

## Maintaining the decisions

Audit the actual builds, data, callers and state owners again before changing behavior. Correct the faulty predicate, producer or transition. If the evidence is insufficient, mark the decision **unresolved**. Use **accepted exception** only when a comparison shows why a workaround is preferable, including where a causal repair would require disproportionate effort. Identify the alternative, concrete cost, affected cases, residual lifecycle, save and multiplayer risks, and the condition for reconsideration. Easier interception alone is insufficient. Ask the user when the intended behavior or choice between materially different approaches is unclear.

Update the affected row and section after each change. Keep source reasoning, offline tests, in-game results, save tests and peer tests distinct. Preserve older receipts. Follow the [decision rules](../../Documentation/reverse-engineering/AGENTS.md) and [host boundaries](../../AGENTS.md). Keep both combat switches off by default pending gameplay acceptance.

## FlakTargeting

The previous queue veto was the first priority because it could reject useful commands after earlier queue changes and still miss ordinary shots. In 0.3.0 the module subscribes only to the new [fire check](../../NativeModBase/combat_hooks.cpp) for this option. Do not fall back to the old order veto on older hosts.

[The paired audit](../../Documentation/reverse-engineering/flak-fire-20261223.md) follows mixed orders through assignment. The defect in ordinary fire is that mode 5 also accepts area-only permissions. Correct both primary and secondary checks while preserving any targeted or automatic permission and every original refusal. Restrict only Flak. HunterAirship uses a distinct row. Preserve all orders and retention, area damage and explicit item actions.

**User decision** — Passive ammunition follows normal Flak targeting. A live buff supplying the first nonzero projectile override keeps native admission. Both can select 111134. Unknown or mixed override sources stay native. This is a distinction between the selected assets, not proof of item provenance or duration. A command can remain assigned even when the ordinary shot is refused. No promise of automatic retargeting.

**Live checks pending** — Order a mixed group against a ship, then an airship, observing launches per member. Repeat with passive 111126–111128, a self buff, a mortar action, stacked overrides, expiry, an AI fleet and independent HunterAirship. Verify effective ammunition at delayed launch, movement, actual impacts, save/reload and peers. Game tests must distinguish the explicit action from any separate buff. Compare with the option off.

## LineOfSight

The [getter hook](../../NativeModBase/combat_hooks.cpp) hides a resolved primary for one FireTick lookup. Its extra query uses the shooter's Walking shortcut and mutable visibility cache before normal firing checks. Vanilla checks from the candidate on both firing paths. A null result leaves the stored target and order intact and cannot guarantee another shot.

The [paired order and firing audit](../../Documentation/reverse-engineering/los-command-and-fire-20261223.md) identifies two separate problems. In-range retention can skip a search and ranking can prefer either stored identity. FireTick reserves the weapon before checking sight. A confirmed sight failure (flags 2F from 03) leaves the slot unavailable for other targets. The current getter workaround remains unaccepted.

**User decisions** — Preserve manual targets and AI pursuits. While A is obstructed allow temporary fire on eligible B, then resume A when possible. For autonomous acquisition switch to a valid reachable B and keep B while valid and reachable even if A reappears. Respect subsequent commands and native invalidation. Do not equate an absent human bit, an empty queue or PassiveAttack with autonomous selection. Squad assignments can enter either attack state directly. Check movement capability separately from weapon tracking. Even stationary towers can receive manual orders.

**Inland target report** — [Water and absent Walking compare equal](../../Documentation/reverse-engineering/water-building-reachability-20261223.md). Do not globally disable equality or assume every HarbourBuilding is coastal. Distinguish a shot available now, a firing position reachable by movement, proven impossibility and unresolved searches. A single failed approach or blocked sight is insufficient to cancel a pursuit. Check connected water, effective weapon range and sight at the same position. Compare a coastal tower, an inland target within range, one beyond all accessible water, an isolated lake and a route around an obstacle. Check player, squad, ordinary acquisition, retaliation and retention separately. **User decision** — Reject or end even manual and AI assignments only for an immobile target with conclusive evidence that no firing position is possible. Uncertainty preserves the order, especially InvokedByHuman. Include extended range from items, special projectiles and actions. See the [fresh mask and range controls](reachability.md#fresh-checks-before-any-rejection-2026-12-23). A periodic cache cannot authorize a rejection. Use the current mode and loaded data, with separate mortar action distance and ordinary weapon range.

**Open implementation** — Distinguish proven autonomous acquisition from assignments after both reach the same state. Do not overwrite an unresolved pursuit. Verify same-slot fallback after confirmed LOS failure, readiness, scheduling and no double fire on side weapons. Test an AI pursuit with and without a command node, an automatic switch with A returning, an ordered tower, formation attack and a move with incidental fire. Test save/load and peers.

 Compare a tower with and without an island obstacle, a moving target, a temporary obstruction and a second eligible target. Record order, stored primary and actual launch independently. Changing projectile trajectory or pirate navigation would expand scope. See the [combat audit](../../Documentation/reverse-engineering/nativefixes-combat-audit-20261214.md), [early return controls](../../Documentation/reverse-engineering/nativefixes-los-controls.md) and [target selection](../../Documentation/reverse-engineering/projectile-target-selection-20261215.md).

## Blueprint

The [three adapters](../../NativeModBase/blueprint_hooks.cpp) exclude known flag 0x20 from eligibility and strength and reduce requested danger activation at its producer. Original calls, native removal, participant and force stay intact. The policy covers combined 0x21 and affects callers beyond AI, including damage processing. It does not establish the cause of every retreat. Check placement, cancellation, completion to state 1, registration radius and layer, damage callers and reload in game. See the [Blueprint audit](../../Documentation/reverse-engineering/nativefixes-blueprint-audit-20261214.md) and [danger lifecycle](../../Documentation/reverse-engineering/combat-danger-lifecycle-20261216.md).

## StatusChains

On both replacement paths Vanilla ends the old effect but leaves its entry eligible for later ticks. The [host](../../NativeModBase/combat_hooks.cpp) calls EndStep once, checks the two return sites and revalidates ownership after voting. [Compaction](../../NativeModBase/combat_hooks.h) follows native expiry before the caller reloads the list end. This closes the missing transition. Equal current effects refresh in place, group zero stacks and ordinary expiry stays native. Test both impact legs, delayed ticks, independent groups, refresh with different tails and save/reload. Pre-existing duplicate records need separate investigation before any repair. See the [phase and ownership audit](../../Documentation/reverse-engineering/nativefixes-statuschains-audit-20261214.md).

## NotificationIdentity

The [comparison hook](../../NativeModBase/notify_hooks.cpp) corrects the identity predicate at one call during synchronous consumption. For 500694 and 501653 the [guard](../../NativeModBase/notify_hooks.h) requires matching valid victim OIDs and sessions and a finite position change. Only XYZ in a temporary comparison view changes. The original comparator retains the remaining fields. Stored targets and native timers remain intact. Ship blocking is 900000 ms and building blocking defaults to zero. Check distinct victims, sessions, repeated movement, UI and audio. General peacetime notification spam remains unresolved. See the [notification audit](../../Documentation/reverse-engineering/nativefixes-notification-dlc-audit-20261214.md).

## DlcSlotOrePersistence

[Native replay](../../Documentation/reverse-engineering/dlc-slot-vanilla-lifecycle-audit.md) reconstructs the slot from the original allocation, which quotas still need. Skipping reconstruction would conflate allocation with current asset identity. The host [captures](../../NativeModBase/slot_ore_capture.h) bound changes, [stores](../../NativeModBase/slot_ore_archive.h) matching differences and supplies the current GUID to the regular existing-allocation setter. First assignments and quotas stay native. This corrects the missing persistent value without a second post-load swap.

Check the [alternatives](../../Documentation/reverse-engineering/dlc-slot-ore-roundtrip.md) and [historical tests and limitations](../../NativeModBase/docs/dlc-slot-ore.md). Manual reload, restart and later activation have limited Ubisoft single-player evidence. Earlier lost choices, pre-binding edits, rejected snapshots and changed asset sets remain outside that result. Saving without the provider can lose the extra field. Verify Steam, transition saves and actual peers separately.

## ModuleParentSelection

The [menu adapter](../../NativeModBase/module_parent_hooks.cpp) supplements an empty native finder result only at the direct menu caller. It reuses the Area lookup for Mod1–Mod20 and checks participant, island, identity, uniqueness, construction options and live property. A native match wins and the manual route stays intact. The [build contract](../../Documentation/reverse-engineering/module-parent-build-contract.md) includes offline controls. Check a real mod pair, wrong island or participant, absent and blueprint parents, manual choice, placement and reload.

## Evidence for this review

Rechecked the full local Ubisoft and Steam EXE hashes against the linked audits, respectively b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535 and c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7. Checked main asset, template, property, ToolOne and dataset inputs and reviewed the current host and consumer against the relevant original paths. Historical source hashes describe their own revisions. File checks cannot certify loaded instructions.

The initial standalone combat and notification checks passed 146 and 72 assertions. For the revised module, MSVC 19.41 x64 Release passed 59 integrated tests, 43 isolated host tests and 14 [SDK-only consumer tests](../tests/module.cpp) using the isolated package. Suites overlap. Both exact profiles passed [preflight](../../NativeModBase/tests/profile_preflight.cpp) with disabled hook creation and modified dependency controls. [Adapter checks](../../NativeModBase/tests/fire_adapters.cpp) cover original count, return-site isolation, permissions, first effective override, expiry and malformed input. The original-function fixture passed 34 checks on each build with substituted services. No in-game, save or peer test was run.

Local integrated SHA-256 values for this run

- NativeModBase.asi 38fe6c3a97961602c50683ae2e7a90051e69e1a6f296c03f7c2e01db54c63b9c
- NativeFixes.dll c58c1eaabdb7a381cc2bcb4b9667d4f216cc6033280a32f68bda9eeb690c8d63
- combat_hooks.cpp c24468fd85dbc7570507857acff92c0a3531420258ef7925d495d7085650b04d
- fixes.h 760b9fa5f3d8d4d2d6b14fcde9b2bac5013f506694c850ae0ead1f71ee4bf636
