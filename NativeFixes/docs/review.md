# NativeFixes decision register

Initial review 2026-12-23 against local source 321062fda63f03c5c9aa7329ffd1638374d43200 (0.2.0). The Flak and LineOfSight entries reflect local changes in 0.3.0 through 0.8.0, FirstModPass those in 0.9.0, TakeoverDontTouch those in 0.10.0, TakeoverModuleLinks those in 0.11.0, StepOrder and LoadingPause those in 0.12.0. Start with the [current configuration](../NativeFixes.ini), [registration](../NativeFixes.cpp), [policy](../fixes.h) and host operations below. The [historical report map](../../Documentation/reverse-engineering/nativefixes-vanilla-review-20261214.md) predates the LOS default change and the menu extension.

| Option | Default | Technical decision | Remaining evidence |
| --- | --- | --- | --- |
| [FlakTargeting](#flaktargeting) | Off | Accept for ordinary fire | Live mixed fleets, buff timing, saves and peers |
| [LineOfSight](#lineofsight) | Off | Partial correction | Live fallback, bounded initial selection and unreachable orders. History-based replacement deferred by user |
| [Blueprint](#blueprint) | On | Accept for combat exclusion | Broad callers and live transitions |
| [StatusChains](#statuschains) | On | Accept for new replacements | Live effects and reload |
| [NotificationIdentity](#notificationidentity) | On | Accept for moving target identity | Repeated delivery and player feedback |
| [FirstModPass](#firstmodpass) | On | Accept, causal correction | Steam in game, multiplayer with the option |
| [StepOrder](#steporder) | On | Accept, causal correction | Long matches, Steam in game |
| [LoadingPause](#loadingpause) | On | Accept, requested behavior | More than two players, co-op in one team, host leaving while others wait, Steam in game |
| [TakeoverDontTouch](#takeoverdonttouch) | On | Accept for human conquerors | Human as old owner, Steam in game, co-op in one team |
| [TakeoverModuleLinks](#takeovermodulelinks) | On | Accept for human conquerors | Human as old owner, Steam in game, co-op in one team, OwnerChangeTarget in multiplayer |
| [DlcSlotOrePersistence](#dlcslotorepersistence) | Off | Accept for bound edits | Historical Ubisoft single-player evidence only in game |

Acceptance here concerns the mechanism within the stated scope. No feature has multiplayer sign-off. An unresolved report stays open even when one contributing defect is understood. No workaround exception has been granted.

## Maintaining the decisions

Audit the actual builds, data, callers and state owners again before changing behavior. Correct the faulty predicate, producer or transition. If the evidence is insufficient, mark the decision **unresolved**. Use **accepted exception** only when a comparison shows why a workaround is preferable, including where a causal repair would require disproportionate effort. Identify the alternative, concrete cost, affected cases, residual lifecycle, save and multiplayer risks, and the condition for reconsideration. Easier interception alone is insufficient. Ask the user when the intended behavior or choice between materially different approaches is unclear.

Update the affected row and section after each change. Keep source reasoning, offline tests, in-game results, save tests and peer tests distinct. Preserve older receipts. Follow the [decision rules](../../Documentation/reverse-engineering/AGENTS.md) and [host boundaries](../../AGENTS.md). Keep both combat switches off by default pending gameplay acceptance.

## StepOrder

**0.12.0** — Vanilla marks the maps of a simulation step as unfinished one by one while the first ones already run. A fast map can close the step too early. Events of the slower maps then wait for the next step on this computer only. See the [cause and reproduction](../../Documentation/reverse-engineering/residence-path-desync-20261230.md#cause). The host marks all maps before the first one starts.

| Alternative | Why not |
| --- | --- |
| Start the match together after "Set sail" | The gap exists in every step, also later in the match. |
| Delay the closing job until all maps are done | Needs an own check in every map job and a wait. The wrong marks would remain. |
| Compute the maps one after another | Slower, and changes how the game uses the processor. |

On by default because it only restores the order that the game relies on. It answers every step, not only those with old marks, because these counts depend on the timing of each computer.

Game evidence, Ubisoft 34203, two computers, 2026-12-30: no step closed early in about 2700 steps with artificial delays. The host alone with the option off had 11 in about 150 steps. See the [test](../../Documentation/reverse-engineering/residence-path-desync-20261230.md#repair).

## LoadingPause

**0.12.0** — The game asks for a pause while it loads and until "Set sail", but marks the request as single player only. A multiplayer match therefore already runs behind the loading screen. The host sends the same request in Vanilla's form for multiplayer. See [pause while loading](../../Documentation/reverse-engineering/simulation-clock.md#pause-while-loading).

This is a change requested by the user, not the repair of a fault. It does not replace StepOrder.

| Alternative | Why not |
| --- | --- |
| Wait until every player has set sail | Only the host sets sail in Vanilla, for everyone. An own agreement could hang if a player leaves. |
| Allow the pause of all menus | One player's open menu would pause everyone. |
| Lift the check where requests arrive | Affects all menus, and the origin of the request is no longer known there. |

Game evidence, Ubisoft 34203, two computers, 2026-12-30: a new match and a save loaded together stopped at the same step on both and continued after "Set sail". The host could also continue after the second computer had ended abruptly. No sync error.

## TakeoverDontTouch

**0.10.0** — Vanilla reads `DontTouch` from the old owner's profile but has no code for it and destroys the buildings. See the [conquest](../../Documentation/reverse-engineering/island-takeover-transformation-20261230.md).

**User decision** — Only for human conquerors. If an AI conquers the island, everything stays as in Vanilla, because the AI does not know the kept buildings and demolished working farms when they were reported to it.

Compared alternatives:

| Alternative | Why not |
| --- | --- |
| Rebuild the buildings with `OwnerChangeTarget` | New objects. Fields lose their farm. |
| Filter the collector's list | `DestroyAllBuildings` removes everything that still belongs to the old owner afterwards. |
| Change the owners before the conquest from Lua | Needs its own trigger in time for each conquest and is not tied to the profile value. |

The option is on by default because no Vanilla profile uses the value.

Game evidence, Ubisoft 34203, single player, 2026-12-30: two AI islands with 162 and 132 objects kept every building except the replaced kontor, including both farms with 72 fields each. Production, save and load worked. A conquest by an AI stayed as in Vanilla. See the [table](../../Documentation/reverse-engineering/island-takeover-transformation-20261230.md#donttouch-in-nativemodbase) for the limits. Not tested: a human as old owner, Steam in the game, co-op in one team.

Two computers, separate teams, conquest by an attack, same day: 182 of 182 buildings kept, all 75 modules linked, both computers identical, also after loading. See the [test](../../Documentation/reverse-engineering/island-takeover-transformation-20261230.md#test-with-two-computers).

Test tools and recordings are local, in ModDrafts/DontTouch.

## TakeoverModuleLinks

**0.11.0** — After a conquest Vanilla rebuilds buildings for `RuinState` and `OwnerChangeTarget` with a zero module owner. Fields, zoo and museum modules lose their main building for good, repairing the ruin does not bring it back. See the [cause](../../Documentation/reverse-engineering/island-takeover-transformation-20261230.md#why-fields-lose-their-farm).

**User decision** — Repair the links, no Copy mode. An AI as conqueror stays as in Vanilla.

For `RuinState` the host changes the owner before Vanilla collects the buildings, as for DontTouch, and turns them into ruins after the new kontor stands. It uses the function that Vanilla calls when a building loses its last hitpoints. The idea came from the user. A farm with a replaced part (`OwnerChangeTarget`) still goes through Vanilla's rebuild, and the host attaches the new modules afterwards.

| Alternative | Why not |
| --- | --- |
| Let Vanilla rebuild everything and attach the modules (first version) | Matches new objects by place, loses the skin and other state. Kept only for `OwnerChangeTarget`. |
| Pass the module owner to BuildGameObject | The record has no field for it, and the main building may be rebuilt after its module. |

The option is on by default because the lost link is an error in every case. Vanilla only uses `RuinState` in the profiles 51 and 214.

Game evidence, Ubisoft 34203, single player, 2026-12-30: of 168 objects 163 stayed the same objects, 48 became ruins and all 75 modules kept or got back their farm. After the repair the potato farm had 72 of 72 fields and produced. The same takeover without the option gave 0 of 72. Save and load worked, also after a restart. A conquest by an AI stayed as in Vanilla. See the [table](../../Documentation/reverse-engineering/island-takeover-transformation-20261230.md#module-links-in-nativemodbase) for the limits. Not tested: a human as old owner, Steam in the game, co-op in one team, zoo and museum modules.

Two computers, separate teams, conquest by an attack, same day: 161 buildings kept, 26 of them ruins, all 75 modules linked, both computers identical, also after loading. `OwnerChangeTarget` was not part of it. See the [test](../../Documentation/reverse-engineering/island-takeover-transformation-20261230.md#test-with-two-computers).

Test tools and recordings are local, in ModDrafts/RuinState.

## FirstModPass

**0.9.0** — Vanilla skips the first modloader pass if the mod.io account check answers before the manager has seen its state "connected". See the [cause and evidence](../../Documentation/reverse-engineering/modloader-startup.md#lost-first-pass). The host holds the mod.io requests for the one update that must start the pass.

Compared alternatives:

| Alternative | Why not |
| --- | --- |
| Call the pass from outside when it is missing | Compensates afterwards. Needs its own rules against a second pass and against a save that is already loading, and leaves out Vanilla's `ListMods`. |
| Start local mods without waiting for mod.io | Two passes with online mods, and a changed load order for everyone. |
| Make the menu wait for the pass | Waits forever, because the lost pass never starts. |
| Fix it in the host without an option | Not required. The host loads modules before the pass, also from mod folders. |

Questions checked:

- **Second pass.** The correction starts none. Vanilla's own flag still limits the first pass to one.
- **mod.io.** Same time and same data as in a good Vanilla start. `ListMods` runs as well.
- **Save already loading.** The pass starts before the menu, as in a good start.
- **Loader or mod.io switched off, offline, no mod.io login.** These courses never reach the held update or have no request that could answer early. Covered offline on both builds, not started in the game.
- **Multiplayer.** The loaded mods are those of a good start, so Vanilla's comparison sees the same data. Not tested with two PCs.

Game evidence, Ubisoft 34203, 2026-12-26, hidden test desktop, mod.io account logged in. The failure was provoked by delaying two threads, without changing code or data:

| Setup | Starts | First pass ran |
| --- | --- | --- |
| Unmodified game, provoked | 3 | 0 |
| FirstModPass=0, provoked | 1 | 0 |
| FirstModPass=1, provoked | 4 | 4 |
| FirstModPass=1, normal starts | 25 | 25 |

All four provoked starts logged `early mod.io answer held`. One of them ran on into the menu. The mod data checksum was the same as in a good Vanilla start. In the 25 normal starts the early answer did not occur, so they show that the hook does no harm, not that it repairs a natural failure. The one natural failure on record happened in the unmodified game. Steam is covered by the offline test of its original update routine only.

Test tools and recordings are local, in ModDrafts/ModloaderStartup.

## FlakTargeting

The previous queue veto was the first priority because it could reject useful commands after earlier queue changes and still miss ordinary shots. In 0.3.0 the module subscribes only to the new [fire check](../../NativeModBase/combat_hooks.cpp) for this option. Do not fall back to the old order veto on older hosts.

[The paired audit](../../Documentation/reverse-engineering/flak-fire-20261223.md) follows mixed orders through assignment. The defect in ordinary fire is that mode 5 also accepts area-only permissions. Correct both primary and secondary checks while preserving any targeted or automatic permission and every original refusal. Restrict only Flak. HunterAirship uses a distinct row. Preserve all orders and retention, area damage and explicit item actions.

**User decision** — Passive ammunition follows normal Flak targeting. A live buff supplying the first nonzero projectile override keeps native admission. Both can select 111134. Unknown or mixed override sources stay native. This is a distinction between the selected assets, not proof of item provenance or duration. A command can remain assigned even when the ordinary shot is refused. No promise of automatic retargeting.

**Live checks pending** — Order a mixed group against a ship, then an airship, observing launches per member. Repeat with passive 111126–111128, a self buff, a mortar action, stacked overrides, expiry, an AI fleet and independent HunterAirship. Verify effective ammunition at delayed launch, movement, actual impacts, save/reload and peers. Game tests must distinguish the explicit action from any separate buff. Compare with the option off.

## LineOfSight

**0.8.0** — [Bounded initial selection](reachability.md#bounded-initial-selection-in-080) replaces the 8/2 list limits in NativeFixes. The host checks only the actual distant winner for water and tests up to 16 sight positions in total. Original rank, caller and order ownership stay intact. The approved trade-off can miss a visible tail. Treat the old count-based findings below as version-specific.

**0.7.0** — [Initial water preference](reachability.md#initial-water-preference-in-070) corrects the candidate set passed to Vanilla before a target is assigned. Approved scope is current ordinary fire with a visible alternative. No order rejection, retained-target replacement or persistent history. Live map, fleet and peer qualification remains pending.

**0.6.0** — Extend first acquisition to unassigned idle Water ships using a separately requested capability at the same physical ranker. A stationary owner now also requires Walking on every candidate. A native assignment flag or uncertain input preserves the whole list. [Fleet checks and release gates](fleet-release.md) cover the 1,000-ship scenario and the experimental attribution model. The model is deliberately outside production. A missed reissue could cancel a human or AI assignment. No persistent target change or command veto is authorized by the current evidence.

**0.5.0** — [Idle stationary search](../../Documentation/reverse-engineering/los-command-and-fire-20261223.md#idle-stationary-search) addresses the initial ranking decision. Under LineOfSight, request combat.idle_search.v1 independently of fallback. Only an unassigned idle owner without Walking, commands or stored targets qualifies. Keep Vanilla ranking within the visible subset of two to eight candidates if all have existing visibility caches and are in current ordinary weapon range. No candidate is removed from the live collection. All blocked, uncertain inputs, out-of-range candidates, larger lists and direct retaliation bypasses keep the original behavior. The cap bounds extra visibility work. Queries can expand existing caches. Verify actual frequency, assignment and retention in game, including a cold start and an automatic stationary acquisition after loss of a previous target.

**0.4.0** — Retired the shooter-side getter workaround from this module. The [host](../../NativeModBase/combat_hooks.cpp) corrects the reservation before Vanilla computes the secondary budget. The [paired audit](../../Documentation/reverse-engineering/los-command-and-fire-20261223.md) distinguishes this transition from target retention. Only a scheduled, ready, aligned primary with an existing visibility cache and a negative target-side check qualifies. This can run an extra cache query before final admission. The native secondary loop owns all actual shots. The user limits broadside fallback to one pass because both passes would reuse the old readiness snapshots. No new shot is requested when the caller or inputs are uncertain.

**Still open** — The [position selector and navigation update audit](../../Documentation/reverse-engineering/water-updates-and-current-range-20261223.md#navigation-update-timing) found no reliable failure signal for all possible approaches. Do not hook order admission on that evidence. PassiveAttack can represent a squad order. The fallback changes no stored identity, so automatic B is not sticky yet. Do not treat this partial correction as completion of the full target policy.

**User decisions** — Preserve manual targets and AI pursuits. While A is obstructed allow temporary fire on eligible B, then resume A when possible. For autonomous acquisition switch to a valid reachable B and keep B while valid and reachable even if A reappears. Respect subsequent commands and native invalidation. Do not equate an absent human bit, an empty queue or PassiveAttack with autonomous selection. Squad assignments can enter either attack state directly. Check movement capability separately from weapon tracking. Even stationary towers can receive manual orders.

**Inland target report** — [Current firing window](reachability.md#current-ordinary-firing-window) tested offline. The original adjusted point can be outside range even with another cell inside. No runtime veto. [Water and absent Walking compare equal](../../Documentation/reverse-engineering/water-building-reachability-20261223.md). Do not globally disable equality or assume every HarbourBuilding is coastal. Distinguish a shot available now, a firing position reachable by movement, proven impossibility and unresolved searches. A single failed approach or blocked sight is insufficient to cancel a pursuit. Check connected water, effective weapon range and sight at the same position. Compare a coastal tower, an inland target within range, one beyond all accessible water, an isolated lake and a route around an obstacle. Check player, squad, ordinary acquisition, retaliation and retention separately. **User decision** — Reject or end even manual and AI assignments only for an immobile target with conclusive evidence that no firing position is possible. Uncertainty preserves the order, especially InvokedByHuman. Include extended range from items, special projectiles and actions. See the [fresh mask and range controls](reachability.md#fresh-checks-before-any-rejection-2026-12-23). A periodic cache cannot authorize a rejection. Use the current mode and loaded data, with separate mortar action distance and ordinary weapon range.

**No extra save data required for current behaviour** — [Reset trade-offs](fleet-release.md#operating-without-extra-save-data) apply to future history. A synchronized reset would lose automatic switching for restored targets until fresh acquisition.

**Host 0.11.1** — [Identity guard](fleet-release.md#target-identity-guard-in-nativemodbase-0111) preserves primary reservation when target identity is missing or bit 62 bypasses terrain evaluation. No policy change in NativeFixes 0.6.0. Other negative sight cases and live multiplayer remain open.

**Temporary history deferred by user** — Keep the experimental table out of gameplay and leave further work on it paused until explicitly resumed. The user accepts discarding automatic markers on load. No extra save record. [Locked orders](fleet-release.md#temporary-history-acceptance) and the [first combat decision after recovery](fleet-release.md#recovery-and-first-combat-decision) remain open. Local network readiness is insufficient to establish a common reset. [Command timing](fleet-release.md#command-timing-across-sessions) establishes local processing order for staged regional attacks. Recovery delivery relative to the separately submitted session remains unverified across peers.

**Retargeting based on history** — See the [restore and peer tests](fleet-release.md#assignment-history-decision-for-060). A missed same-target order can make a stale automatic marker appear valid. Protect existing orders on ships and towers. Keep history out of gameplay until assignment coverage and synchronized recovery are proven.

**Open implementation** — Distinguish proven autonomous acquisition from assignments after both reach the same state. Do not overwrite an unresolved pursuit. Verify in-game same-slot fallback after confirmed LOS failure, readiness, scheduling and no double fire on side weapons. Test an AI pursuit with and without a command node, an automatic switch with A returning, an ordered tower, formation attack and a move with incidental fire. Test save/load and peers.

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

**Removed from NativeFixes.** [NativeEnumExtensions](../../NativeEnumExtensions/README.md) requests automatic parent selection without an INI switch. NativeModBase owns the [menu adapter](../../NativeModBase/module_parent_hooks.cpp) and knows which custom UniqueType values are active. This keeps the permitted types in sync with registration. NativeFixes no longer requests the capability or interprets the old key. There is no compatibility setting.

The [build contract](../../Documentation/reverse-engineering/module-parent-build-contract.md) and seven-option runs below describe the earlier Mod1–Mod20 implementation. The [single-player run](#targeted-fixlab-single-player-run-2026-12-24) exercised Mod9. The [paired run](#paired-fixlab-run-2026-12-24) observed automatic parent selection on both PCs. These results do not establish support for new names or the handoff. Verify the new owner independently, including direct menu selection with a matching Area parent, missing or foreign parents, manual choice, placement and reload.

## Evidence for the initial review and 0.3.0

Rechecked the full local Ubisoft and Steam EXE hashes against the linked audits, respectively b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535 and c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7. Checked main asset, template, property, ToolOne and dataset inputs and reviewed the current host and consumer against the relevant original paths. Historical source hashes describe their own revisions. File checks cannot certify loaded instructions.

The initial standalone combat and notification checks passed 146 and 72 assertions. For the revised module, MSVC 19.41 x64 Release passed 59 integrated tests, 43 isolated host tests and 14 [SDK-only consumer tests](../tests/module.cpp) using the isolated package. Suites overlap. Both exact profiles passed [preflight](../../NativeModBase/tests/profile_preflight.cpp) with disabled hook creation and modified dependency controls. [Adapter checks](../../NativeModBase/tests/fire_adapters.cpp) cover original count, return-site isolation, permissions, first effective override, expiry and malformed input. The original-function fixture passed 34 checks on each build with substituted services. No in-game, save or peer test was run.

Local integrated SHA-256 values for this run

- NativeModBase.asi 38fe6c3a97961602c50683ae2e7a90051e69e1a6f296c03f7c2e01db54c63b9c
- NativeFixes.dll c58c1eaabdb7a381cc2bcb4b9667d4f216cc6033280a32f68bda9eeb690c8d63
- combat_hooks.cpp c24468fd85dbc7570507857acff92c0a3531420258ef7925d495d7085650b04d
- fixes.h 760b9fa5f3d8d4d2d6b14fcde9b2bac5013f506694c850ae0ead1f71ee4bf636

## 0.4.0 with NativeModBase 0.9.0

Release passed 59 integrated tests, 43 isolated host tests and 14 consumer tests against the isolated SDK. Suites overlap. The [adapter tests](../../NativeModBase/tests/fire_adapters.cpp) use synthetic callers. The [original code analysis](../../Documentation/reverse-engineering/los-command-and-fire-20261223.md#firetick-frame-and-reservation-outputs) covers the budget and loop on both pinned profiles. Local bounded branch model in ModDrafts/NativeFixesReview/out/los-rank/Reservation.py. Live launch, cache behavior, frame validation in a loaded process, saves and peer behavior remain unverified.

Local integrated SHA-256 values

- NativeModBase.asi 8640a33e4171f969c5952b80b45d4ba6c1915e2621126aa81e9d2b82a1b5208e
- NativeFixes.dll fedb5478ac527d8a2df2d2c6a247d5e8d229e3e8437ac987d9367a6539ebfce5
- combat_hooks.cpp 5fb513842fcae7db035bf73e8c1be52b82debe346ed113b4a25344ea38d92186
- fixes.h 7fd4ed4810b8dc7faa2108e0cf3589a5e77b3343b08578380d04f549e0817806

## 0.5.0 with NativeModBase 0.10.0

Release passed 59 integrated, 43 isolated host and 14 isolated SDK consumer tests. Suites overlap. Both pinned profiles also passed [42 ranker controls each](../../Documentation/reverse-engineering/los-command-and-fire-20261223.md#idle-stationary-search), including the original 28. Synthetic controls include an out-of-range alternative, a flagged identity, an oversized list, a missing cache, prior assignments and independent policy votes. Live targeting, saves and peer behavior remain open.

Local integrated SHA-256 values

- NativeModBase.asi a507fc08b40c062e613036b77329a567b16e545abe595cb7bb044d701c576f03
- NativeFixes.dll d40afe41587b2667c507a0f4f6f536e2edc90be874c765f9109fff04c67cdab8
- combat_hooks.cpp 58bd136c3b054627951a6e907af9a89f12f9c42a2c043b3055633a4eb29ac939
- fixes.h f6dbc6690940c612fb7c46a0618b62df717ebe6a410314dbca5886c95aca37c0

## 0.6.0 with NativeModBase 0.11.0

Release passed 59 integrated, 43 isolated host and 14 isolated SDK consumer tests. Suites overlap. Both pinned profiles passed 42 stationary ranking checks each plus [fleet controls](fleet-release.md) with substituted services. Changes to the Walking getter fail the water capability independently. Neither game installation nor live validation was performed.

Local integrated SHA-256 values

- NativeModBase.asi af62ab73f56db61139d07de1a1d3f3598853b0f39a1ebf8ab19b3bb9139ae472
- NativeFixes.dll 0bfedeae5af592bd54437eaa1ccd09d701afd2b77cc05fcd7acde3666711c366
- combat_hooks.cpp c603396214fbe0d54c82ab5507a6f27f4d56a500390c850932310ce1f6167b4c
- fixes.h 83f709bf8a23eb069dd099e8b2a3c5ad84b2a0e5f540e79a1902af5324197364

## LOS qualification update (2026-12-24)

[Offline original sight cost](reachability.md#native-sight-cost-2026-12-24) measured for 1000 synthetic callers. No policy change. The background scenario smoke test covered game control only. Real fleet timing with the mod and synchronized multiplayer remain open.

## LOS single-player fleet comparison (2026-12-24)

Ubisoft 34203, same local Fleet200LOSBase.a7s SHA-256 3d8a32fb9c751c8e190af6810bb46ed6455b20a70483311567da066a8c30a78b. The clean save loaded without the setup mod. 200 real ships with human commands on the same pirate Puckle gun against 3 Puckle guns, 6 cannon towers and 1 heavy gun. One normal-speed run without ASI and one with only LineOfSight on 0.8.0/0.13.0. Both capabilities active in the actual game PID. After 65 wall seconds both snapshots contained 197 ships and five dead defenses including the assigned target. Ship types lost and remaining HP differed. Local receipts in ModDrafts/Fleet200/out. This verifies a live battle under load. It does not isolate a blocked LOS branch, prove order lifetime until destruction, establish performance equivalence or qualify MP. Keep the existing scope and pending acceptance checks.

## Blocked LOS observations (2026-12-24)

Follow-up on the same Fleet200LOSBase and 65-second schedule. Local diagnostic copies only. Two runs agreed on all 271 direct sight outcomes and 213 releases. Direct sight time 0.142–0.148 ms total. Ten blocked idle winners had no other candidate inside the range circle. No idle substitution exercised. Instrumented original decisions versus enabled policy gave 177 versus 3237 secondary LOS calls and 126 versus 158 successful branches to launch. Stationary guns accounted for 2935 of the enabled calls and 21 successes, consuming 25.85 of 26.04 ms of secondary LOS time. These are aggregate timings over the battle, excluding candidate gathering. Not hits, attributable extra projectiles or a synchronized comparison. Filtered results matched the earlier enabled run. The original-policy control differed from the earlier uninstrumented vanilla snapshot in positions and a few damage/fire fields. Local evidence and limits in ModDrafts/Fleet200/README.md. Keep the 16-call idle budget separate from native secondary search. Test dense defense before scaling up and test positive idle replacements separately. MP remains unqualified.

## Follow-up with 1,000 orders and a range variant (2026-12-24)

Keep the current policy pending multiplayer validation. [Paired native analysis](../../Documentation/reverse-engineering/secondary-sight-20261224.md) explains why repeated gun checks are possible. Even in the original 200-ship Detail sample six initially blocked gun-target pairs later cleared. The 17 immediately repeated gun checks after release used only 0.0026 ms. A cross-tick rejection cache risks losing real shots. Do not truncate or reorder the secondary fire loop.

Local Fleet1000LOSBase contains 1,000 human orders on the same target. In the recorded approach the formation arrived in waves (93 ships within 100 units at Wave). One stock-range frigate returned a visible alternate tower. Through WaveC the 490 direct checks took 0.4015 ms total and 4,900 secondary checks took 29.2980 ms. No matched 1,000-ship vanilla control or simultaneous 1,000-shooter measurement. A separate 65-second Fleet200LOSBase trial with frigate range 95 exercised 583 alternative checks, up to six per blocked winner. One replacement was confirmed by two subsequent primary checks. No evidence yet for multiple simultaneously clear choices, remote replacement or the 16-call boundary in game. Local fixtures, timing scope and trace analysis in ModDrafts/Fleet200/README.md. No release code changes. Require tick-aligned peer comparison before MP qualification.

## Combined private co-op test (2026-12-24)

All seven options enabled together on two Ubisoft 34203 PCs with identical game assets, NativeFixes 0.8.0 and a private instrumented NativeModBase. Both active processes reported 10 matching active capabilities, 24 enabled hooks and zero shared startup faults. Both loaded the attack save, saved as host, rejoined a private lobby and reloaded the new save in the same processes. Neither game log reported a desync or fatal error before intentional disconnects. Other network log entries were present. The 14 standalone tests passed separately. This is limited co-op evidence, not release approval. No change to policy decisions or defaults.

| Option | Observed together | Still needed |
| --- | --- | --- |
| LineOfSight | All 70 ordered rows matched across both peers and the prior LOS-only replay. Of 37 primary checks, 33 blocked checks were followed by matching positive release votes. | Actual fallback shots, idle alternatives and inland selection, large fleets. Scheduling indices do not prove global tick identity. |
| Blueprint | Warehouse plan visible on both sides, persisted after rejoin and completed on both with timber falling from 40 to 30. | Combat exclusion, danger registration and cancellation under attack. |
| NotificationIdentity | Ship attack and loss notifications seen. | Repeated moving victim versus distinct victims and sessions. |
| DlcSlotOrePersistence | Both multiplayer loads reported zero changed rows on both PCs. | Nonempty synchronized ore edit, matching digests, reconstruction and later DLC activation. |
| StatusChains | Active on both PCs. | Controlled grouped replacement and expiry. |
| FlakTargeting | Active on both PCs. | Mixed targets, passive ammo and active item paths. |
| ModuleParentSelection | Active on both PCs. | A qualifying modded area parent and module. |

Local evidence only in the workspace under ModDrafts/AnnoLos/out/paired/all-seven (host and client logs, binary traces, diagnostics, screenshots and CTest output). Only LOS decisions were traced. No whole-simulation checksum, Steam, cross-store or long-session qualification.

## Targeted FixLab single-player run (2026-12-24)

Private Ubisoft sandbox with all seven options and an instrumented host. Local-only replay instructions and evidence in ModDrafts/FixLab/README.md and out/check.py. No change to release defaults or multiplayer qualification.

- StatusChains recorded 121 vetoes and 121 completed removals. ModuleParentSelection found one Mod9 parent followed by successful construction.
- LineOfSight recorded 290 visible and 1,943 blocked primary queries. All blocked records matched release votes by step and both object IDs. No idle winner replacement.
- FlakTargeting recorded 338 vetoes in the mixed fleet trial. NotificationIdentity recorded one veto after disengagement and renewed combat. Counts are decisions, not shots or audible notifications. Item delivery was unconfirmed.
- DlcSlotOrePersistence restored iron (1386) on a changed helium deposit after reload and restart. Save/read digest 17620925692508921063 agreed.
- Blueprint reload, construction and cancellation preserved inactive requests with the plan flag and an active request without it. No positive combat exclusion observed, even with extended pirate tower range. Keep the positive veto, moving enemy, item controls, idle winner and paired replay open.

## Local follow-up with archived attack and item controls (2026-12-24)

These results supersede the corresponding open SP cases above. Reproduction, local recordings and checks are in ModDrafts/FixLab/README.md, out/check.py and out/bug26/compare.py. No production code or default changed.

- Blueprint. Starting from the same six cannon plans in a copy of Vanilla AI attacks, only Blueprint differed between launches. After approximately 45 seconds on Normal, both warships retained the order on 36567351560766 with the fix, and both cleared it without the fix. Target HP went from 3212 to 1047 enabled versus 2880 disabled. Eligibility vetoes occurred, no strength or danger veto was observed. This is a scenario-specific result, not a tick-aligned proof of every retreat.
- LineOfSight. With all seven options, the independent Fleet200LOSBase range-95 case repeated the idle switch at step 7704. The replacement passed the following two primary visibility checks. Remote inland replacement remains separate.
- FlakTargeting. On 720, the passive 111126 was equipped and 192164 in cargo. The mixed attack order on 102449 produced fire vetoes. With only 192164 equipped, a deliberate water shot produced an impact. Damage attribution and a valid airborne target remain separate controls.
- No new MP session in this follow-up. The private XML fixtures and single-player saves are not multiplayer qualification.

## Paired FixLab run, 2026-12-24

Two Ubisoft peers on the same co-op team, all seven options enabled, private instrumented host and XML fixture. The SP profiles were absent from the MP filter, so the scenarios were rebuilt in one new game. Local evidence in ModDrafts/FixLab/out/coop. Run check.py beforeLoad from the workspace using its full relative path.

- Both recorded the same ordered 3688 events including step, owner, target and decision. 1703 blocked and 282 visible primary checks, 1703 release votes. No recorded idle winner or alternate. Separate aggregate counts per peer were 99 chain vetoes and erasures, 112 regular fire vetoes with passive ammo and one notification veto. Mortar impact visible on host. No shot count or timing equivalence inferred from aggregate counters.
- Each peer independently selected the automatic terminal parent once. Host built first, client rebuilt after removal. Four defense plans produced inactive requests on each peer. No positive blueprint veto in this engagement.
- Both recorded one changed ore with snapshot_digest 4994433364592694302 on saving LabKoopErz. No desync or fatal logged before leaving for reload. Each log included a connection failure. This does not qualify every save, load, DLC or mod combination.

### Same-process co-op reload

Both peers rejoined LabKoopErz and reported read_digest 4994433364592694302 and substitute 1386. Both displayed iron at the original helium site. Inactive plan requests progressed 4 / 12 / 13 / 14 before reload, after rejoining, after construction and after cancelling another plan. Both saw the built gun and the removed plan. Other inactive requests differed by six after rejoining. No additional combat events. No desync or fatal logged. Four new client OnBigDataFractionMessage errors, also observed on an earlier reload, remain unexplained. No general MP clearance or positive MP blueprint combat exclusion established.
