# NativeFixes

NativeFixes is a native Anno 1800 module consuming NativeModBase. It contains fix decisions, not hooks, EXE addresses, native layouts, a proxy loader or a second MinHook copy. One DLL consumes the same versioned SDK on the exact Ubisoft and Steam profiles supported by the host. The current task establishes a working host/consumer structure. Its fix policies are developmental examples, not completed gameplay fixes; offline evidence is not live gameplay, save or multiplayer acceptance.

Public sources: [this consumer](https://github.com/Serpens66/Anno-1800-NativeModBase/tree/main/NativeFixes), [NativeModBase SDK](https://github.com/Serpens66/Anno-1800-NativeModBase/tree/main/NativeModBase), and [fix contracts and open problems](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/Documentation/reverse-engineering/native-fixes.md).

See the [decision register](docs/review.md) for accepted scopes, required revisions and separate test status for all options.

## Build and configuration

NativeModBase does not build or require this module. The optional repository-level integration can build both; NativeFixes can also be built separately with MSVC x64 and CMake 3.24+, using NATIVE_MOD_BASE_SDK to point to the matching SDK headers. All build output belongs under the configured ignored Documentation output directory.

Place NativeFixes.dll and NativeFixes.ini together in NativeModBase/modules/ beside Anno1800.exe after closing the game and only as part of an authorized installation. The existing ASI host is the sole hook owner. NativeFixes does not need an XML/Lua bootstrap or its own version.dll. Configuration is read once during module registration; changes take effect after restart. Removing the DLL disables this consumer on the next launch.

NativeFixes can also be shipped as an ordinary mod for the in-game mod browser. The install component `NativeFixesMod` creates that mod folder. It still requires NativeModBase and an ASI loader. A manually installed copy in `NativeModBase/modules` wins over the mod. See [native modules in ordinary mods](../NativeModBase/docs/mod-modules.md).

| INI switch | Default | Scope |
| --- | --- | --- |
| Blueprint | 1 | Exclude blueprint objects from native target eligibility/strength and reduce danger activation at its native producer. Native removal and re-registration remain owned by the base. |
| StatusChains | 1 | Retire the already-ended old grouped chain at the audited replacement transition. Matching current effects refresh the existing phase. Ungrouped chains retain native behavior. |
| LineOfSight | 0 | Allow one native fallback pass for aligned, ready weapons blocked by target-side visibility. Prefer visible candidates on fresh idle tower and water ship searches. Full support requires NativeModBase 0.13.0. |
| NotificationIdentity | 1 | Prevent changed jump coordinates of the same moving object/session from splitting attack-notification identity. Keep native configured duration and remaining matching. The stock ship warning has a 15-minute block. Buildings have no timed block by default. |
| FlakTargeting | 0 | Restrict ordinary Flak shots to targeted or automatic permissions. Requires NativeModBase 0.8.0 or a compatible host with combat.area_only_fire.v1. |
| FirstModPass | 1 | Start the first mod loading pass even if mod.io confirms the account very early. Without it, some starts reach the menu with no mods loaded until the mod browser is opened and left. Requires NativeModBase 0.15.0. |
| StepOrder | 1 | Close a simulation step only after every loaded map has finished it. Prevents a sync error in multiplayer and a possible crash. Every player needs it. Requires NativeModBase 0.19.0. |
| LoadingPause | 1 | Pause a multiplayer match while it loads and until the host sets sail, as in single player. The pause key P already works in multiplayer without this option. Every player needs it. Requires NativeModBase 0.19.0. |
| TakeoverDontTouch | 1 | Make the profile value `TakeoverBehaviour` = `DontTouch` work when a human player conquers the island: all buildings stay and change owner. Has no effect on its own, a mod has to set the value. An AI as conqueror and all other values stay as in Vanilla. Requires NativeModBase 0.16.0. |
| TakeoverModuleLinks | 1 | Keep fields and other modules with their main building when a human player conquers an island. For `TakeoverBehaviour` = `RuinState` Vanilla destroys all buildings and builds new ruins, and the new fields have no farm. The option turns the existing buildings into ruins instead. Buildings with an `OwnerChangeTarget` are still rebuilt and get their modules back. An AI as conqueror stays as in Vanilla. Requires NativeModBase 0.18.0. |
| DlcSlotOrePersistence | 0 | Preserve edits to allocated DLC deposits across reloads and later activation. Single-player and experimental multiplayer tests require the [host operation](../NativeModBase/docs/dlc-slot-ore.md). |

NativeFixes 0.12.0 requires ABI 4. It uses typed capability snapshots and fixed host operations only. The integrated build checks copied state flags, chain fields and notification values against `anno1800::catalog` at compile time. The same policies consume ABI snapshots on both builds. A snapshot has its own layout and must never be treated as a game object. SDK-only builds still need no Anno1800Types headers, direct pointer access or generic detours. The SDK-only mock loads the real DLL, checks mismatched API and host versions, rejects initialization outside the prepared phase and checks that the module requests no generic detours.

SDK 4 registers one independent group per enabled option. A missing capability rejects that group. Blueprint requires all three of its checks together. Module initialization failure still invalidates all groups. Disabled options do not request their hooks. Host logs identify the executable profile, supported capabilities, registration and activation failure; successful registration does not mean activation completed.

## Compatibility contract

NativeModBase owns each interception once. Independent modules receive read-only value snapshots and return bounded votes. DENY contributions combine monotonically: a later module cannot undo a prior denial. Native state changes such as retiring one chain are applied once by the base after votes combine. The original call and its side effects belong to the base, never to consumers.

This composes cooperating modules using these contracts. It cannot make arbitrary third-party memory patches compatible. Modified audited bytes or competing ownership must cause rejection, and exclusive replacement semantics need a new explicit conflict contract rather than load-order precedence. C++ exceptions/invalid votes are isolated, counted and logged. Native memory corruption or an unsafe external DLL cannot be sandboxed by a C ABI.

## Provisional and unresolved behavior

**Upgrading to 0.12.0** — Update host and module together. StepOrder and LoadingPause are on by default. A computer without StepOrder can still cause the sync error, so all multiplayer peers need the same settings. With an older host the module logs that they are unavailable, all other options keep working.

**Upgrading to 0.11.0** — Update host and module together. TakeoverModuleLinks is on by default. It changes the game world, so all multiplayer peers need the same setting. With an older host the module logs that it is unavailable, all other options keep working.

**Upgrading to 0.10.0** — Update host and module together. TakeoverDontTouch is on by default. It changes the game world, so all multiplayer peers need the same setting. The value belongs to the profile of the **old** owner:

    <ModOp Type="merge" GUID="47" Path="/Values/Profile">
      <TakeoverBehaviour>DontTouch</TakeoverBehaviour>
    </ModOp>

**Upgrading to 0.9.0** — Update host and module together. FirstModPass is on by default. With a host older than 0.15.0 the module logs that it is unavailable, all other options keep working. The option does not change the game after the menu and is not compared between multiplayer peers.

**Upgrading to 0.8.0** — Update host and module together. LineOfSight remains off by default. With NativeModBase 0.13.0, LineOfSight=1 requests combat.fire_reservation.v1 and combat.idle_winner.v1 independently. Without the new capability the module reports that the inland preference is unavailable and requests the older in-range preferences only.

For a fresh automatic search with no order or target, Vanilla ranks the complete list once. A visible winner in range stays selected. When a Water ship would select a distant fixed building, the host checks only that winner for a potential water firing cell within current ordinary weapon range. A possible cell, a pending map change, unsupported inputs or a range above the 128-unit work threshold preserves the winner. Other distant buildings and ships no longer disable the check. Item actions retain their own distance rules.

Idle ships and stationary weapons can select a visible in-range alternative to a blocked winner. The host considers the full candidate list, prioritizing armed objects, then distance, then original input order. Each search uses at most one water window and 16 extra sight queries. An in-range winner uses the first query. If the first visible alternative is beyond the budget or required data is uncertain, Vanilla keeps its choice. Existing sight caches can be expanded. [Performance and multiplayer checks](docs/reachability.md#bounded-initial-selection-in-080).

The target's visibility test can prevent an aligned, ready weapon from firing. At the native search opportunity, release that reservation for one alternate pass, including for broadside weapons. The first shot with no visibility cache stays native. An eligible alternative, actual launch and impact are not guaranteed. Manual orders and AI pursuits remain intact. This version does not persist an autonomous target switch or cancel an unreachable order. See [decision record](docs/review.md#lineofsight).

With FlakTargeting enabled, mixed fleets keep their orders. Flak units cannot use an area-damage permission alone to fire ordinary shots. Passive incendiary ammunition keeps the same target restrictions. Explicit item actions, projectile overrides from buffs, HunterAirship and explosion damage keep native behavior. Unknown override sources also stay native. A rejected shot does not clear a command or guarantee a new target. See the [scope and tests](docs/review.md#flaktargeting).

Upgrading from 0.2.0 removes the order veto for this option. Update the host and module together. An older host without the new capability leaves this feature unavailable. The default stays off pending in-game tests.

The old pirate target-danger veto is not carried over: positive danger at a target does not prove a squad cannot fire from outside it. Vanilla pirate profiles already enable a harbour exclusion. A reproducible failing case is needed to distinguish recognition, approach/path and retarget failures before a causal correction is selected.

Set `DlcSlotOrePersistence=1` under `[Fixes]` before launching with a matching host. Keep a separate backup. The host tracks changes to the same allocated object and supplies the edited asset to the normal reconstruction call. Vanilla retains its original allocation for quotas. A save made after disabling the operation can lose the additional field. Older saves cannot recover changes already lost. See the [tested scope and limits](../NativeModBase/docs/dlc-slot-ore.md).

**Automatic module parent selection** now belongs to [NativeEnumExtensions](../NativeEnumExtensions/README.md). It requests the build-menu correction automatically for Mod1–Mod20 and successfully registered custom UniqueType values. NativeModBase owns the hook. NativeFixes no longer reads `ModuleParentSelection`. An old INI key has no effect, and installing NativeFixes alone does not enable the correction.

Tests, exact build identities, native contracts, evidence and remaining gates are maintained in Documentation/reverse-engineering/native-fixes.md. Multiplayer and co-op tests require identical versions, assets and settings on every peer and a synchronized edit. A [historical two-PC Ubisoft co-op run with the former seven options](docs/review.md#combined-private-co-op-test-2026-12-24) covered a small battle and a blueprint save/reload. General multiplayer and Steam acceptance remain open. On a host with the [multiplayer comparison](../NativeModBase/docs/match.md), different versions and options appear in the join popup. This was tested offline only.


## Credits

- Vad1m for creating first drafts of possible fixes
