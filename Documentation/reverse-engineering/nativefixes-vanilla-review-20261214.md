# NativeFixes Vanilla review, 2026-12-14

This is the entry point for the documentation-only audit requested against the **current local NativeFixes implementation**. Its purpose is to let another chat improve or correct the fixes with exact native contracts. No consumer/host code, INI, game installation or save was changed; no build, game or multiplayer test was run. Fresh executable analysis used Binary Ninja and independent Capstone decoding, with current XML/template/default/schema context and per-topic evidence receipts.

Read this alongside [host/consumer contracts](native-fixes.md), the [original bug/source register](vanilla-bug-research-register.md) and [native safety rules](native-safety.md). Historical chapters and receipts remain exact. The new audits are additive corrections and refinements, not silent replacement of earlier source identities.

## Actual implementation and the thirteen reports

At audit time `NativeFixes.ini` and consumer defaults enable Blueprint, StatusChains, LineOfSight and NotificationIdentity; FlakTargeting and DlcSlotOrePersistence are opt-in and disabled. Physical hooks belong to NativeModBase. Removing a physical hook, changing a typed consumer vote and changing Vanilla state are different operations.

| User report | Current NativeFixes coverage | Evidence entry and limit |
| --- | --- | --- |
| 1. AI flees from or attacks defensive blueprints | `Blueprint=1`: target eligibility, strength and danger activation are three separate interventions. | [Fresh blueprint audit](nativefixes-blueprint-audit-20261214.md). Registration accounting and state transition are closed more precisely; the causal contribution of each channel to a particular retreat is not established by static code. |
| 2. Pirate resettlement failures | No active fix in the current consumer. | [Pirate audit](vanilla-pirate-bug-followup.md). Prior harbour danger-veto experiments are not current implementation or a complete comeback state-machine correction. |
| 3. Pirate attack/avoidance loop near towers | No dedicated current fix; LineOfSight concerns firing, not the whole navigation/attack task conflict. | [Pirate audit](vanilla-pirate-bug-followup.md) and [combat audit](nativefixes-combat-audit-20261214.md). Do not equate rejecting a firing candidate with repairing avoidance/approach/reacquisition. |
| 4. Pirate ceasefire price lacks progression scaling | No active fix. | [Existing issue register](vanilla-bug-research-register.md). The earlier pirate audit distinguishes pricing inputs; this pass does not supply a new pricing implementation. |
| 5. First autosave is unsafe | No active fix. | [Issue register](vanilla-bug-research-register.md). A first-autosave-specific faulty initialization/publication boundary remains unproved. General save audits do not diagnose this report. |
| 6. Flickering, especially with more continental islands | No active fix. | [Issue register](vanilla-bug-research-register.md). No newly identified rendering owner/resource lifetime in this audit. Delaying onset is not proof of cause. |
| 7. World or portraits become black/another colour | No active fix. | [Issue register](vanilla-bug-research-register.md). The suggested shared cause with flicker is still a hypothesis, not a joined native chain. |
| 8. Hotel attractiveness happiness overflows | No active fix. | [Issue register](vanilla-bug-research-register.md). Formula, producer, serialized values and overflow/load boundary are not closed by the present implemented-feature audit. |
| 9. StatusEffectChains stack despite exclusivity | `StatusChains=1`: retire the matched old entry at two bounded replacement returns. | [Fresh status-chain audit](nativefixes-statuschains-audit-20261214.md). Native caller/ownership supports this bounded erasure; same-effect refresh and phase timing have separate semantics. |
| 10. Blocked primary stays targeted behind terrain | `LineOfSight=1`: filter one guarded primary getter result. | [Fresh combat audit](nativefixes-combat-audit-20261214.md). It neither clears the canonical target nor guarantees fallback, and uses the opposite LOS/cache direction from native firing. Full report resolution remains open. |
| 11. Flak attacks non-air in mixed selection/fleet | `FlakTargeting=0`: optional mode-0 order veto for valid Flak/HunterAirship. | [Fresh combat audit](nativefixes-combat-audit-20261214.md). Targeted versus area eligibility is separated; full order distribution and mortar spawn/impact/buff lifetime are still open. |
| 12. Water Kontor causes land-spawn quests to fail | No active fix. | [Issue register](vanilla-bug-research-register.md). A modded placement premise and quest-specific spawn contract must be audited together; no generic spawn repair is inferred. |
| 13. Non-war attacks flood under-attack notices | `NotificationIdentity=1`: normalize only moving same-victim coordinates inside guarded duplicate matching. | [Fresh notification audit](nativefixes-notification-dlc-audit-20261214.md). A real equality defect is established, but per-hit neutral fight recreation remains unproved and building notices have no positive default timed block. |
| Additional implemented topic: DLC mine/ore persistence | `DlcSlotOrePersistence=0`: opt-in host operation. | [Current adapter review](nativefixes-notification-dlc-audit-20261214.md#dlc-slots-original-allocation-versus-current-installed-ore), [lifecycle](dlc-slot-vanilla-lifecycle-audit.md), [roundtrip and qualified game evidence](dlc-slot-ore-roundtrip.md). Original allocation and installed ore must remain separate. |

The non-implemented reports remain in the register to prevent accidental claims that NativeFixes covers all thirteen. This pass deeply audits the implemented boundaries; it does not pretend to have exhaustively reverse-engineered rendering, autosave initialization or all quest spawners.

## Corrections and newly closed contracts

| Feature | New reusable finding | Implication for the next implementation review |
| --- | --- | --- |
| Blueprint danger | Attacker `+48/+50/+58` are three participant-registration bitset words, not record pointers. Registrar changes danger by ±10 only on a changed participant bit. | Repeated native inactive requests can be idempotent on a valid row; bypassing the original can skip removal/accounting. Do not confuse Attacker `+58` with owner object's state DWORD `+58`. |
| Blueprint state and radius | Blueprint bit `0x20` is independently confirmed by the live ChangeState event. The ordinal encoder also accepts stack destination records; its receiver is not proved a live object. Coordinates are cached, while radius is recomputed. | Retain the proven runtime bit predicate; avoid exporting an invented constructor ABI or relying on a cached radius. Range/layer mutation lifecycle remains open. |
| Status chain refresh | Matching current effect to incoming first effect refreshes timestamp only, retaining the current index, old tail and durations. | Refresh is not whole-chain replacement or restart. Existing duplicates and changed definitions need separate treatment. |
| Status chain phase timing | One surviving entry advances at most one phase per ticker call; the next phase starts at current time, with no elapsed catch-up. StartStep has no positive-duration guard. | Zero/ordinary negative materialized durations can still have an applied interval until a later tick. Invalid-index non-progress is a conditional CFG result with unproved Vanilla reachability, not a new confirmed cause. |
| LOS | Host checks shooter-owned Attackable → target, while native primary and secondary checks use candidate-owned Attackable → shooter. HasLOS owns mutable cache state. The homed third byte has no demonstrated semantic read. | Do not describe the current policy as restoring a missing native LOS test, assume direction equivalence, or call literal0 a verified strict mode. |
| Target retention | Nulling the guarded getter affects one invocation; no SetPrimary/queue clear occurs. Fallback requires configuration, manager and a modulo12 scheduling condition; the existing clock audit identifies the Ubisoft accessor's context/next-index choice. | A no-shot result is not proved target release or immediate retargeting, and repeated calls need not advance the scheduling index. |
| Flak masks | CanAttack modes0/3/4 use targeted, mode1 targeted-auto, mode2 untargeted, mode5 their union. | Mode4 is not unrestricted. A failed mode0 result can have non-mask causes and is not itself a non-air classifier. |
| Weapon resource | Ordinary launch uses a selector with a base resource and first nonzero active-entry override. | Close the runtime-field/XML binding and buff lifetime before attributing an item shot to a base weapon or claiming the exact mortar cause. |
| Notifications | Same-victim movement defeats native jump-target equality; current normalization preserves native metadata and destinations. Ship blocking is900000ms, building default0. | Do not add a process-global timer by interpreting this as absent native ship blocking. A building cooldown is a separate policy change. |
| Fight retirement | Ubisoft fight update marks a byte and records simulation time when no qualifying active participants remain; outer tick later erases the node after a3000 interval. A12500 participant interval also exists. | These are fight-state contracts, not notification cooldowns or proof of per-hit neutral recreation. Steam correspondence for these new lifetime details is not claimed. |
| DLC reconstruction | Initial allocation, existing-ledger reconstruction and post-store acknowledgement are distinct boundaries. A void setter call can fail before the GUID store. | Preserve original GUID quota accounting and prove actual store before acknowledging installed ore. First-variation preflight does not certify every selected variation. |

## How to continue from this baseline

For a concrete fix task, first match the two executable fingerprints and the topic receipt's current source hashes. A current working tree can differ from public `main`; the public [repository map](../reference/public-repositories.md) provides alternatives without implying publication of local changes. No guessed global Ubisoft/Steam delta or donor type annotation replaces these checks.

The highest-value remaining contracts inside the implemented features are now localized: shooter/candidate LOS and canonical target transitions; mixed fleet/player distribution plus item resource/buff lifetime; radius/layer changes around danger removal; native fight insertion/reuse and notification clock/reset writers; selected DLC variation compatibility and request/world ownership. These are bounded follow-up audits, not authorization to change policy in this research task.

Each topic contains function addresses, parameters, storage offsets, caller/producer/consumer relationships, failure paths and explicit unknowns. Keep source/static evidence, earlier original-code fixtures and dated game/save/MP observations separate. A later code chat can use the proposed acceptance cases in those chapters without treating them as tests already executed.

## Receipts and validation

- [Blueprint receipt](../reference/nativefixes-blueprint-audit-20261214.json)
- [StatusChains receipt](../reference/nativefixes-statuschains-audit-20261214.json)
- [Combat receipt](../reference/nativefixes-combat-audit-20261214.json)
- [Notification/DLC receipt](../reference/nativefixes-notification-dlc-audit-20261214.json)

Raw Binary Ninja output stays outside the maintained documentation. Compact receipts retain reviewed input hashes, selected byte witnesses, completeness qualifications and export hashes. The earlier bug-report links supplied by the user remain leads: mod.io exposed only a JavaScript shell and the linked historical GitHub/raw source could not be retrieved during this pass. No fresh remote description content is asserted; the user report, local sources and directly audited Vanilla are distinguished.

The [documentation validation receipt](../reference/validation/nativefixes-20261214.json) records formatting, JSON, link and source-pin checks. New audit pages have no structural findings. The whole-documentation validator still flags the two pre-existing optional personal-tool links in the owning AGENTS files; those instructions were preserved. No runtime tests were substituted for this documentation check.
