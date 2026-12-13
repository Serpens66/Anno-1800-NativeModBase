# NativeFixes

NativeFixes is a native Anno 1800 module consuming NativeModBase. It contains fix decisions, not hooks, EXE addresses, native layouts, a proxy loader or a second MinHook copy. One DLL consumes the same versioned SDK on the exact Ubisoft and Steam profiles supported by the host. The current task establishes a working host/consumer structure. Its fix policies are developmental examples, not completed gameplay fixes; offline evidence is not live gameplay, save or multiplayer acceptance.

Public sources: [this consumer](https://github.com/Serpens66/Anno-1800-NativeModBase/tree/main/NativeFixes), [NativeModBase SDK](https://github.com/Serpens66/Anno-1800-NativeModBase/tree/main/NativeModBase), and [fix contracts and open problems](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/Documentation/reverse-engineering/native-fixes.md).

## Build and configuration

NativeModBase does not build or require this module. The optional repository-level integration can build both; NativeFixes can also be built separately with MSVC x64 and CMake 3.24+, using NATIVE_MOD_BASE_SDK to point to the matching SDK headers. All build output belongs under the configured ignored Documentation output directory.

Place NativeFixes.dll and NativeFixes.ini together in NativeModBase/modules/ beside Anno1800.exe after closing the game and only as part of an authorized installation. The existing ASI host is the sole hook owner. NativeFixes does not need an XML/Lua bootstrap or its own version.dll. Configuration is read once during module registration; changes take effect after restart. Removing the DLL disables this consumer on the next launch.

| INI switch | Default | Scope |
| --- | --- | --- |
| Blueprint | 1 | Exclude blueprint objects from native target eligibility/strength and reduce danger activation at its native producer. Native removal and re-registration remain owned by the base. |
| StatusChains | 1 | Retire the already-ended old grouped chain at the audited replacement transition. Ungrouped chains retain native behavior. |
| LineOfSight | 1 | Respect the native LOS result when obtaining the primary fire target. No target deletion or forced retargeting. The native Walking shortcut remains intact. |
| NotificationIdentity | 1 | Prevent changed jump coordinates of the same moving object/session from splitting attack-notification identity. Keep native configured duration and remaining matching. No global cooldown cache. |
| FlakTargeting | 0 | Provisional restriction using native targeted CanAttack for Flak/HunterAirship. See the trade-off below. |
| DlcSlotOrePersistence | 0 | Reserved for the host-owned DLC slot persistence operation. The host currently reports it unavailable. Enabling it rejects the NativeFixes module transaction. |

The host rejects the entire module transaction if an enabled feature lacks the required payload version or capability. Disabled options do not request their hooks. Host logs identify the executable profile, supported capabilities, registration and activation failure; successful registration does not mean activation completed.

## Compatibility contract

NativeModBase owns each interception once. Independent modules receive read-only value snapshots and return bounded votes. DENY contributions combine monotonically: a later module cannot undo a prior denial. Native state changes such as retiring one chain are applied once by the base after votes combine. The original call and its side effects belong to the base, never to consumers.

This composes cooperating modules using these contracts. It cannot make arbitrary third-party memory patches compatible. Modified audited bytes or competing ownership must cause rejection, and exclusive replacement semantics need a new explicit conflict contract rather than load-order precedence. C++ exceptions/invalid votes are isolated, counted and logged. Native memory corruption or an unsafe external DLL cannot be sandboxed by a C ABI.

## Provisional and unresolved behavior

FlakTargeting remains opt-in: prohibiting direct non-air targeting also affects ships with mortar items that can damage ships. Native CanAttack additionally checks diplomacy, ruins and target state, so the policy is not merely a hardcoded air/ground whitelist. Better alternatives include validating the actual selected attack/item's capabilities at the appropriate command/attack producer, or fixing fleet-order distribution without forbidding every useful item attack. Neither alternative has a completed native contract; this provisional implementation is not declared the final fix.

The old pirate target-danger veto is not carried over: positive danger at a target does not prove a squad cannot fire from outside it. Vanilla pirate profiles already enable a harbour exclusion. A reproducible failing case is needed to distinguish recognition, approach/path and retarget failures before a causal correction is selected.

The old DLC slot walker is not carried over. The requested investigation is repeated replacement during save loading, and the intended fix belongs at the verified faulty load/activation decision. A traced activation route already rejects saved active DLC IDs; a separate post-load tail jump into replacement is now confirmed. The pass also materializes saved replacements. Its repeated call alone does not establish a reroll or justify skipping reconstruction; the ChangeMine/save/materialization contract remains open. No post-load object conversion or query fallback substitutes for that investigation.

Tests, exact build identities, native contracts, evidence and remaining gates are maintained in Documentation/reverse-engineering/native-fixes.md. NativeModBase remains experimental single-player software; this work has not established multiplayer/Coop or live Steam acceptance.


## Credits

- Vad1m for creating first drafts of possible fixes