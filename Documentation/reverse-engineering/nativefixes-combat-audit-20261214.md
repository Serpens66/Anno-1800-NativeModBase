# NativeFixes combat audit: LOS, target retention and Flak

This read-only follow-up investigates reports 10 (a blocked target remains selected) and 11 (Flak attacks non-air targets). It compares the current NativeFixes consumer with the original code in both retained executable profiles. No fix, hook, configuration or game file was changed, and no gameplay was executed. The [machine-readable receipt](../reference/nativefixes-combat-audit-20261214.json) pins inputs and newly reviewed evidence. Earlier contracts remain in [the defense follow-up](vanilla-defense-bug-followup.md) and [the combat follow-up](vanilla-combat-bug-followup.md).

## Results and evidence limits

| Question | Confirmed result | Boundary still open |
| --- | --- | --- |
| Does LineOfSight restore the original firing check? | It adds a second, oppositely directed native query before the original primary-target checks. Vanilla already checks LOS on both primary and secondary firing paths. | Equivalence of the two directions, terrain/cache symmetry and the reported pirate-tower scenario have not been established. |
| Does a veto release an obstructed primary? | The guarded getter return becomes null for this invocation; stored primary and queue target remain intact. Native fallback selection is conditional. | Reacquisition, movement and the eventual command-state transition are not supplied by this capability. |
| Does the helper's third byte select a LOS mode? | The incoming R8B is homed but has no demonstrated semantic read in the reviewed body. The aliased stack slot is overwritten before its later read. | Other builds or another helper are outside this result. Preserve the observed ABI; do not invent named modes. |
| Which CanAttack modes use which masks? | 0, 3 and 4 use targeted; 1 uses targeted-auto; 2 uses untargeted; 5 accepts their union. Both jump tables were read as data. | A mode number alone does not identify player, fleet or item provenance. |
| Can ordinary launch select an override? | The ordinary launch path calls a selector that reads a base record, then takes the first nonzero override from a component's entry vector. | The loader field-to-XML mapping and the mortar buff's live installation/removal timing are not closed by this read. |

## Exact inputs and method

The local resolver supplied the installed Ubisoft image, SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version `21.35902.2.34203`, and retained Steam image, SHA-256 `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7`, raw version `21.35902.2.34201`. Both complete files were freshly hashed. All addresses below are RVAs, with Ubisoft first and Steam second. The image base used for Binary Ninja addresses was `140000000` hex.

Binary Ninja supplied complete Pseudo C for HasLOS, FireTick, the primary-check helper, CanAttack, OrderedTarget and the projectile selector, plus complete HasLOS MLIL SSA. The ordinary launch function was paged separately. Decompiler argument guesses are not ABI evidence. Fresh Capstone disassembly in both profiles established the register arguments, branches, table entries and call targets cited here. Function byte hashes and reviewed ranges are in the receipt. An identical address difference is not a build-selection rule.

Current source snapshots are `NativeFixes/fixes.h`, `NativeFixes/NativeFixes.ini`, `NativeModBase/combat_hooks.cpp`, `NativeModBase/combat_api.h` and `NativeModBase/profiles.h` in the local Native checkout. Their hashes qualify the comparison against concurrent source edits. Public alternatives are the [NativeFixes consumer](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/NativeFixes/fixes.h) and [host adapter](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/NativeModBase/combat_hooks.cpp); public branch contents need not equal these local snapshots. Game binaries/XML and task-specific raw extracts are user-supplied local evidence, without invented public URLs.

## Direction and timing of the LOS checks

The normal primary route is:

1. FireTick `CF5FE0/CF9980` calls GetPrimary `CF6E80/CFA820` at `CF6087/CF9A27`.
2. The primary-check helper `CF69C0/CFA360` obtains the **candidate target's** Attackable property (`13B`) and uses the shooter's position and object as the remaining LOS arguments. The LOS call is `CF6B38/CFA4D8`.
3. The secondary loop independently calls HasLOS at `CF68AD/CFA24D`, also with candidate Attackable, shooter position and shooter object. Successful native paths reach ordinary launch calls at `CF6701/CFA0A1` or `CF6911/CFA2B1`.

In contrast, current `PrimaryHook` obtains the **shooting object's** Attackable, copies target floats at object `+40/+48`, and calls `hasLos(shooterAttackable, targetPosition, 0, target)`. Its caller guard is the return immediately after the getter call, `CF608C/CF9A2C`. This happens before the original code has completed its primary cooldown, range and turret checks.

HasLOS owns mutable visibility-cache state through its Attackable `+60` and can allocate/rebuild that cache. The direction therefore determines the cache owner as well as which object's Walking component receives the early test. A geometric intuition that LOS is symmetric is insufficient to identify these program states.

The full HasLOS body `CF3550..CF3CB2 / CF6EF0..CF7652` checks the owner's deleted flag first. Its Walking (`16F`) branch can return true before reaching the terrain/cache path: after a non-null Walking query, a missing second query result or a true `DDA410/DDDDB0` result goes to the true return; a false result continues. The second helper is deliberately left unnamed here. A shooter-side shortcut on a ship is consequently different from a target-side test on a stationary tower. This does not establish a concrete in-game failure, but it prevents calling the added check an exact replacement for Vanilla's existing check.

**Third argument qualification.** At `CF3557/CF6EF7`, incoming R8B is stored at entry-RSP `+18`. With RBP established as entry-RSP `-1F8`, that home aliases RBP `+210` (current RSP `+310`). The reviewed body does not read the incoming value as a branch or mode. A diagnostic path writes byte 8 at `CF36C3/CF7063`; the later cache-coordinate path writes a DWORD at `CF3C46/CF75E6` before comparing it at `CF3C6A/CF760A`. MLIL SSA independently shows the overwritten local and no semantic use of the original byte. Native firing callers also do not explicitly set R8B immediately before the LOS call. The host's literal zero is an observed argument value, not evidence for a terrain-only mode. This refines the shorthand `uint8 flag0` in the earlier ABI summary.

## What a null primary return actually does

GetPrimary `CF6E80/CFA820` reads the stored packed object identity and resolves it; filtering the returned pointer does not call SetPrimary. The current consumer returns DENY for a false LOS snapshot and the host substitutes null only for this invocation.

The original FireTick stores the getter result at `CF608C/CF9A2C` and records its presence. The absent-target branch `CF6379..CF63BC / CF9D19..CF9D5C` produces false for the primary test and clears that invocation's primary-range result. It does not erase the native primary or the command queue's target.

Fallback candidate enumeration is gated independently. The selected path derives a local value from a WORD at weapon/config record `+12`; it must be nonzero. A global manager must exist, and the 32-bit expression below must have zero remainder:

    (13 * low32(owner OID) + return_value_of_720EA0(manager)) % 12 == 0

The arithmetic and branch are at `CF64A2..CF64EB / CF9E42..CF9E8B`; the Steam manager accessor is the independently decoded call at that site. Its full writer chain was not re-derived here. The earlier Ubisoft [clock audit](game-clock-integration.md#corporationtime-is-a-context-aware-next-boundary-query) independently identifies `720EA0` as selecting context DWORD `+520` or global clock `+80 + 1`, the next-index companion to the time query. This connects the fallback schedule to an index instead of milliseconds. It does not prove that every FireTick invocation advances that index or qualifies for enumeration; “every twelve ticks” would still omit the other gates and context propagation.

Only the successful gated case populates the candidate container through `CF7B40/CFB4E0`. If the container remains absent, `CF6647..CF6660 / CF9FE7..CFA000` reaches cleanup. A populated container can enter the secondary loop, whose original bounds, mode-5 eligibility and candidate-side LOS checks still apply. Thus a veto can defer firing or allow conditional fallback; it neither guarantees retargeting nor proves the user-visible “release an obstructed target” outcome. No new canonical-target writer was found on this substitution path.

## CanAttack modes: direct table evidence

CanAttack is `13B14C0/13B4E60`. Its six-entry jump table is at `13B1754/13B50F4`, immediately after RET; those 24 bytes are data, not instructions. Before selecting a mask the routine resolves source attack type, target type and the MilitaryFeature table. After a successful mask test it still applies target blocking, ruin and diplomacy checks.

| Input mode | Ubisoft / Steam table destination | Mask offset within selected row | Meaning supported by schema |
| --- | --- | --- | --- |
| 0 | `13B15F8/13B4F98` | `+10` | targeted / counter |
| 1 | `13B1617/13B4FB7` | `+14` | targeted automatic |
| 2 | `13B1636/13B4FD6` | `+18` | untargeted / area damage |
| 3 | `13B15F8/13B4F98` | `+10` | same targeted mask |
| 4 | `13B15F8/13B4F98` | `+10` | same targeted mask; no mask bypass |
| 5 | `13B1655/13B4FF5` | `+10`, then `+14`, then `+18` | union; any permitted bit passes this stage |

A mode-1 special branch at `13B157F..13B159F / 13B4F1F..13B4F3F` examines native target type 2 and a byte at the record returned by `C1BE40/C1F7E0`, offset `+230`. When set it changes the mode to 4, selecting targeted instead of targeted-auto. The byte's semantic name is not established here. Do not interpret that change as unrestricted attack eligibility.

This explains why the existing continuation call `D29A8F/D2D42F` and FireTick candidate call `CF67DE/CFA17E`, both mode 5, can preserve a Flak-versus-ship case allowed only by the untargeted table. The retaliation call `D2A007/D2D9A7`, mode 3, uses the targeted mask. Whether a reported AI fleet or mixed player order reaches a particular path still requires its producer/distribution trace.

Current `OrderHook` queries attack type in mode 0 and CanAttack in mode 0 before calling the original ordered setter. The default-off FlakTargeting consumer denies a failed query only for valid HunterAirship ordinal 1 or Flak ordinal 4. A mode-0 false can also mean deleted/blocked/ruin/diplomacy failure; it is not a non-air classifier. Empty or unresolved handles keep the native setter's clear path. The earlier caller inventory still matters: a caller that ignores the setter's bool can report command success even after an order veto.

## Current data and the ordinary projectile selector

The five current XML files were freshly hashed: `assets.xml`, `templates.xml`, `properties.xml`, `properties-toolone.xml` and `datasets.xml`. Selected full assets, their base chain and relevant template/default/schema definitions were read. The extraction has not been paired independently to each storefront's complete archive identity.

MilitaryFeature `140999` gives Flak Airship in both targeted masks and Ship/HarbourBuilding/Seamine in the untargeted mask. HunterAirship has Airship in the two targeted masks and no untargeted entry. Missing masks default empty. Runtime attack-type ordinal 4 is Flak despite printed dataset Id 3; native table indices must not be copied from printed IDs.

Monitor `720` is a WarShip with Flak basic attack type, `TurretFixed`, base damage 22, reload 3, attack range 40, LOS range 100 and projectile `2037`. Pirate `104017` inherits `720`; its inspected attacker override changes accuracy entries, not the type or projectile. `2037` is a plain Projectile, Cannon damage, Arc motion; it has no Exploder property. These are configuration values, not proof of final upgraded damage or successful firing.

Mortar item `192164` uses SpecialAction projectile `102494`, ActionTarget `2001747`, action distance 50, cooldown 45000, duration 2000 and active buff `193242`. That buff specifies `AttackerUpgrade/UseProjectile=111144`. The schema describes this field as replacing the normal auto-attack projectile and its default is zero. Both `102494` and `111144` have Exploder; their configured inner damage/minimum damage differ (600/200 and 1500/400 respectively), even though both have inner radius 1 and outer radius 8. The `FakeInfo` name on `111144` does not prove that the engine never launches it.

The ordinary launch helper `CF8510/CFBEB0` is called from both successful FireTick firing paths. At `CF89F1/CFC391` it calls the selector `CF7070/CFAA10` and passes the returned DWORD to resource lookup `233E3A0/2341D50`. A second selector call occurs at `CF8AB6/CFC456` in the same helper. The selector's complete body is `CF7070..CF7113 / CFAA10..CFAAB3`:

1. Resolve the owner's base record through `200A4E0/200DE90`, then read its DWORD `+48` as the initial result.
2. Query owner property `34E`. Its vector has begin/end pointers at component `+10/+18`, with 8-byte entries.
3. Resolve each entry through `20297E0/202D190`. Skip null records and a zero DWORD `+20`; replace the result with the first nonzero DWORD `+20` and stop scanning. Otherwise return the base DWORD.

The original code therefore selects an override for the ordinary firing resource; a base `Attacker/ProjectileAsset` alone is not sufficient to describe the launch. The exact mapping of these runtime record fields to XML `ProjectileAsset`/`UseProjectile`, ordering of installed entries, buff lifetime writers and the full special-action spawn-to-impact path remain separate audit boundaries. This result narrows the earlier uncertainty without claiming that every mortar action launches both projectiles or that an order veto necessarily breaks its independent special action.

## Boundaries for subsequent bug work

The remaining causal questions are concrete: compare shooter-owned and target-owned LOS/cache results in the reported tower geometry; trace the command state's response to repeated null getter returns; identify the source and units of the fallback scheduling value; trace fleet/player order distribution to each queue; and map the runtime projectile selector's fields and active-entry lifecycle before attributing item provenance. Effective projectile and attack mode must remain separate from the queue's target and base attack type.

These are static, exact-build findings. They do not certify a fix's gameplay effect, save compatibility, multiplayer behavior, patrol behavior or loaded in-flight actions. NativeFixes/NativeModBase source and configuration remain unchanged by this audit.
