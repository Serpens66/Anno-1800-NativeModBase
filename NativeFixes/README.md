# NativeFixes

NativeFixes is a native Anno 1800 module consuming NativeModBase. It contains fix decisions, not hooks, EXE addresses, native layouts, a proxy loader or a second MinHook copy. One DLL consumes the same versioned SDK on the exact Ubisoft and Steam profiles supported by the host. The current task establishes a working host/consumer structure. Its fix policies are developmental examples, not completed gameplay fixes; offline evidence is not live gameplay, save or multiplayer acceptance.

Public sources: [this consumer](https://github.com/Serpens66/Anno-1800-NativeModBase/tree/main/NativeFixes), [NativeModBase SDK](https://github.com/Serpens66/Anno-1800-NativeModBase/tree/main/NativeModBase), and [fix contracts and open problems](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/Documentation/reverse-engineering/native-fixes.md).

See the [decision register](docs/review.md) for accepted scopes, required revisions and separate test status for all seven options.

## Build and configuration

NativeModBase does not build or require this module. The optional repository-level integration can build both; NativeFixes can also be built separately with MSVC x64 and CMake 3.24+, using NATIVE_MOD_BASE_SDK to point to the matching SDK headers. All build output belongs under the configured ignored Documentation output directory.

Place NativeFixes.dll and NativeFixes.ini together in NativeModBase/modules/ beside Anno1800.exe after closing the game and only as part of an authorized installation. The existing ASI host is the sole hook owner. NativeFixes does not need an XML/Lua bootstrap or its own version.dll. Configuration is read once during module registration; changes take effect after restart. Removing the DLL disables this consumer on the next launch.

| INI switch | Default | Scope |
| --- | --- | --- |
| Blueprint | 1 | Exclude blueprint objects from native target eligibility/strength and reduce danger activation at its native producer. Native removal and re-registration remain owned by the base. |
| StatusChains | 1 | Retire the already-ended old grouped chain at the audited replacement transition. Matching current effects refresh the existing phase. Ungrouped chains retain native behavior. |
| LineOfSight | 0 | Experimental extra visibility check from the shooter. A failure hides the primary target for one lookup. The order and stored target remain in place. |
| NotificationIdentity | 1 | Prevent changed jump coordinates of the same moving object/session from splitting attack-notification identity. Keep native configured duration and remaining matching. The stock ship warning has a 15-minute block. Buildings have no timed block by default. |
| FlakTargeting | 0 | Restrict ordinary Flak shots to targeted or automatic permissions. Requires NativeModBase 0.8.0 or a compatible host with combat.area_only_fire.v1. |
| DlcSlotOrePersistence | 0 | Preserve edits to allocated DLC deposits across reloads and later activation. Single-player and experimental multiplayer tests require the [host operation](../NativeModBase/docs/dlc-slot-ore.md). |
| ModuleParentSelection | 0 | Enable automatic build-menu selection for an Area-unique Mod1–Mod20 main building with the matching module in its construction options. [Build contract and verification](../Documentation/reverse-engineering/module-parent-build-contract.md). |

NativeFixes 0.3.0 requires ABI 4. It uses typed capability snapshots and fixed host operations only. The integrated build checks copied state flags, chain fields and notification values against `anno1800::catalog` at compile time. The same policies consume ABI snapshots on both builds. A snapshot has its own layout and must never be treated as a game object. SDK-only builds still need no Anno1800Types headers, direct pointer access or generic detours. The SDK-only mock loads the real DLL, checks mismatched API and host versions, rejects initialization outside the prepared phase and checks that the module requests no generic detours.

SDK 4 registers one independent group per enabled option. A missing capability rejects that group. Blueprint requires all three of its checks together. Module initialization failure still invalidates all groups. Disabled options do not request their hooks. Host logs identify the executable profile, supported capabilities, registration and activation failure; successful registration does not mean activation completed.

## Compatibility contract

NativeModBase owns each interception once. Independent modules receive read-only value snapshots and return bounded votes. DENY contributions combine monotonically: a later module cannot undo a prior denial. Native state changes such as retiring one chain are applied once by the base after votes combine. The original call and its side effects belong to the base, never to consumers.

This composes cooperating modules using these contracts. It cannot make arbitrary third-party memory patches compatible. Modified audited bytes or competing ownership must cause rejection, and exclusive replacement semantics need a new explicit conflict contract rather than load-order precedence. C++ exceptions/invalid votes are isolated, counted and logged. Native memory corruption or an unsafe external DLL cannot be sandboxed by a C ABI.

## Provisional and unresolved behavior

**Upgrading to 0.1.1** — The shipped configuration and the fallback for a missing LineOfSight key now use 0. Keeping an older INI with `LineOfSight=1` retains the additional check. Set it to 0 and restart to use Vanilla visibility alone with this module.

Vanilla checks visibility from the candidate towards the shooter on both firing paths. The optional check runs earlier in the opposite direction. Walking shortcuts and visibility caches belong to the queried object, so the two results can differ. This may delay fire. An alternative shot still depends on Vanilla scheduling and eligibility. The option does not release a blocked order or fix pirate navigation.

With FlakTargeting enabled, mixed fleets keep their orders. Flak units cannot use an area-damage permission alone to fire ordinary shots. Passive incendiary ammunition keeps the same target restrictions. Explicit item actions, projectile overrides from buffs, HunterAirship and explosion damage keep native behavior. Unknown override sources also stay native. A rejected shot does not clear a command or guarantee a new target. See the [scope and tests](docs/review.md#flaktargeting).

Upgrading from 0.2.0 removes the order veto for this option. Update the host and module together. An older host without the new capability leaves this feature unavailable. The default stays off pending in-game tests.

The old pirate target-danger veto is not carried over: positive danger at a target does not prove a squad cannot fire from outside it. Vanilla pirate profiles already enable a harbour exclusion. A reproducible failing case is needed to distinguish recognition, approach/path and retarget failures before a causal correction is selected.

Set `DlcSlotOrePersistence=1` under `[Fixes]` before launching with a matching host. Keep a separate backup. The host tracks changes to the same allocated object and supplies the edited asset to the normal reconstruction call. Vanilla retains its original allocation for quotas. A save made after disabling the operation can lose the additional field. Older saves cannot recover changes already lost. See the [tested scope and limits](../NativeModBase/docs/dlc-slot-ore.md).

`ModuleParentSelection=1` uses the module's `Building/ModuleParentType` and matches the main building's `BuildingUnique` entry of the same type with `UniqueScope=Area`. Add the module asset to the main building's `ModuleOwner/ConstructionOptions`. The search is limited to the active island and participant. With no valid match, the usual build-menu behavior applies. This option is provisional on both audited EXEs. In-game reproduction, blueprint placement, save/reload and multiplayer are pending.

Tests, exact build identities, native contracts, evidence and remaining gates are maintained in Documentation/reverse-engineering/native-fixes.md. Multiplayer and co-op tests require identical versions, assets and settings on every peer and a synchronized edit. Live multiplayer and Steam acceptance remain open.


## Credits

- Vad1m for creating first drafts of possible fixes
