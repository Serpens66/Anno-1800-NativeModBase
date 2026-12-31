# NativeModBase

Windows x64 shared native hook host for the exact Ubisoft and Steam Anno 1800 profiles in profiles.h. It owns
native interception, original calls, shared field layouts, build-specific code addresses and audited helper operations. Consumers receive a
versioned C API with value snapshots and composable decisions. SDK 4 supports optional per-slot object access and new Win64 scalar signatures through [typed_hook.h](typed_hook.h), alongside read-only observation and policy registration. See [shared hooks and migration](docs/shared-hooks.md).
The repository build uses the common Anno1800Types catalog. The standalone host compiles the same field offsets from its own layout records. Modules using object access can include `<Anno1800Types/catalog.h>` from the combined SDK or add the separate types package. Use `anno1800::catalog::GameObject` and pass the actual `NmbHostInfo::executable_sha256` to `layout.inspect`. The [object example](../examples/read_game_object.cpp) works with both supported profiles.
An exact executable SHA-256 selects the profile; loaded target/helper/caller bytes are checked before and after
external module initialization. Unsupported images and conflicting bytes leave the relevant capabilities unavailable.
This is a development build with offline evidence; live gameplay, save and multiplayer acceptance remain separate.

Public sources: [host and SDK](https://github.com/Serpens66/Anno-1800-NativeModBase/tree/main/NativeModBase), [research and contracts](https://github.com/Serpens66/Anno-1800-NativeModBase/tree/main/Documentation), and [repository reference map](../Documentation/reference/public-repositories.md).

The separate [DLC mine diagnostic](../Documentation/reverse-engineering/dlc-slot-ingame-diagnostic.md) requires the explicit NativeModBaseOreTrace target. It loads no observer or consumer modules and stays outside the normal package. Its offline tests deliberately preserve the original game behavior.

## Build and installation

Build with Visual Studio 2022 C++ Build Tools, the Windows SDK, Python 3 and CMake 3.24 or newer. From this directory:

    cmake -S . -B ../Documentation/out/native-mod-base/host-build -G "Visual Studio 17 2022" -A x64
    cmake --build ../Documentation/out/native-mod-base/host-build --config Release

CMake obtains a pinned MinHook v1.3.4 source archive and checks its SHA-256. A hash-pinned script generates a build-local hook.c with checked thread/protection failure paths; the verified upstream source is not edited. A verified local source tree can be
supplied through FETCHCONTENT_SOURCE_DIR_MINHOOK. The host also links SHA-256-pinned libffi 3.4.8 statically. Use FETCHCONTENT_SOURCE_DIR_LIBFFI for its extracted upstream source. The build uses MSVC and MASM. The result is Release/NativeModBase.asi in the build directory.

See the [ASI installation guide](../ASILoader/README.md) ([Deutsch](../ASILoader/README_DE.md)) for existing loader checks and the [official Win64 download](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/download/x64-latest/version-x64.zip).
Close the game before adding or removing the host. With the documented setup, place NativeModBase.asi in scripts/ beside Anno1800.exe.
The integrated Anno mod loader still loads normal data mods. The [prototype startup test](../Documentation/reverse-engineering/README.md#live-prototype-test-on-184)
used [Ultimate ASI Loader v10.1.2](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/tag/v10.1.2). This records the tested version, not a required version.

## Native consumers

Put NativeModDescribe modules in NativeModBase/modules/ beside Anno1800.exe, or ship them inside an [ordinary mod](docs/mod-modules.md). The [guide](docs/native-mod-guide.md) explains how. NativeModBase builds, tests and stages
without any consumer checkout. NativeFixes is one optional example consumer, built only by its own project or the
repository-level integration. No host configuration or policy depends on that consumer.
Read [module_api.h](module_api.h), the public blueprint/combat/notify payload headers and the maintained
[shared native contracts](../Documentation/reverse-engineering/native-fixes.md).

The [session store](docs/session-data.md) offers other native mods a versioned per-region record in the session archive. Its [SDK](session_data_api.h) supports callback-scoped reads, replacement and deletion. It does not send live packets.

The [place queries](docs/place.md) tell a callback which session, area and island it concerns. Their [SDK](place_api.h) adds no hook and changes nothing.

The [multiplayer comparison](docs/match.md) shows different native modules and settings in Vanilla's join popup and refuses "ready". Every accepted module takes part. Its [SDK](match_api.h) adds settings. It was tested offline on both executables and live with two Ubisoft clients.

The [active mods event](docs/active-mods.md) gives a module the folders of all active mods, so that ordinary mods can ship data files for it. Its [SDK](active_mods_api.h) is new in 0.17.0.

The optional global [save-data SDK](save_data_api.h) defines namespaced, versioned data owned by a consumer and carried with a save. It also reserves a value-only `save.before_session_jobs.v1` event for a concrete snapshot. The current host reports both capabilities unavailable. The [save-data audit](../Documentation/reverse-engineering/native-save-data.md) records the FileDB carrier. The [transaction provider](../Documentation/reverse-engineering/save-provider.md) is tested offline. Consumer publication and callback delivery remain unavailable.

The separate [DLC ore operation](docs/dlc-slot-ore.md) is opt-in with experimental multiplayer and co-op admission. It carries a private per-session field, requires no consumer callbacks and grants no direct archive access.

The [module-parent SDK](module_parent_api.h) lets cooperating consumers request the same Area-parent correction. The host installs one finder hook and resolves at most one candidate per build-menu call. The fixed operation requests no gameplay callbacks. [Profile and scope evidence](../Documentation/reverse-engineering/module-parent-build-contract.md).

Modules declare ABI range, unique ID and version. Registration is transactional. Capability descriptor addresses
remain stable, but availability can finalize after external module initialization; registration success is provisional
until requested dependencies are revalidated. A group with an unavailable dependency loses its callbacks;
unrelated consumers remain registered. Descriptors freeze before activation. activation_state() reports whether the
remaining requested set actually activated. Independent DENY votes combine monotonically in module-ID order and are applied once by the base.
Unsupported payloads or capabilities reject the affected group. Exceptions/invalid votes are isolated,
counted and logged. Each callback receives its own value copy (at most NMB_MAX_PAYLOAD bytes); a mutated snapshot
discards only that callback's vote. A bounded per-capability guard suppresses same-capability recursion without
blanket-dropping a different capability. This is not permission to re-enter gameplay: registration/callbacks must not
start workers, mutate game state or retain borrowed event storage. Accepted modules stay loaded for the process.

A partial activation failure disables delivery, retains potentially reachable code and requires restart. It does not
claim verified rollback. MinHook's snapshot cannot guarantee absence of later thread creation; live concurrency and
unwind stress remain separate gates. Cooperating consumers compose through this API; arbitrary foreign memory patches
are not promised compatibility.

The startup log reports capability states and reasons, plus the guarded and actually written intervals for installed
hooks. An explicit, read-only integrity check is available through the optional `NativeModBaseCheckHooksV1` export.
See the [diagnostic contract](../Documentation/reverse-engineering/native-modbase-development.md#diagnose-the-installed-host).

## Enum extensions and socket support

Use the matching [NativeEnumExtensions module](../NativeEnumExtensions/README.md#fixed-slots) and the [fixed table API](unique_types_api.h). The module selects the features. The host owns the startup edits, loader, XML, cache, world and gameplay hooks. NativeFixes is optional.

Each group requests the prerequisites in order. The parent hook can run alone. Fixed UniqueType requires that hook. Socket groups and radius categories require both. FreeAreaType and ItemAllocation each require the socket group. Fixed Region requires both and exactly one group subscribed to `enum.region.fixed.menus.v1`. Its callback edits a player's menu record for a fixed slot. During single-player load, [NmbMenuRestore](enum_archive_api.h) uses the same capability with a distinct payload size. [The host](region_menu_restore.h) offers the existing record once after the loader returns and before world publication. The provider queries defaults only for saved regions and freezes a complete replacement. Callbacks expire on return. A refused exchange retains the previous bytes. A changed world invalidates the candidate. This uses the existing finalize hook. No extra profile hook is installed. There are no dynamic enum registrations. Tree replay still checks the active world, session and manager. The ordinary UniqueType archive reader uses the extended table directly.

DifficultyCategory uses `enum.difficulty.fixed.v1` for Mod1 through Mod66. The [optional SDK table](difficulty_api.h) reads the confirmed single-player setup. Its callback group needs the fixed tree and item groups' prerequisites. The native module stores zero-based list positions in the same [archive record](enum_archive_api.h) as its Region menus. A missing selection does not imply index zero. See the [XML and Lua guide](../NativeEnumExtensions/modding.md#difficulty-options) and the paired tests in tests/difficulty.cpp.

AttackType and AttackableType share `enum.battle.fixed.v1`. Request the pair with `NmbRequestFixedBattle` before property construction. [Weapon and target rules](../NativeEnumExtensions/modding.md#attack-rules) use Mod1 through Mod122 and Mod1 through Mod27 respectively. The host keeps the original MilitaryFeature prefix, extends its tables together and preserves the AI all-types sentinel. The paired tests in tests/battle.cpp exercise the startup checks, the permission matrix and danger lookups.

Request the three [quest categories](../NativeEnumExtensions/modding.md#quest-groups) together with `NmbRequestFixedQuests` before property construction. The capability `enum.quests.fixed.v1` expands the two scenes and GUIConfig alongside the three name tables. The [paired audit](../Documentation/reverse-engineering/paired-quest-categories.md) distinguishes source ordinals, scene assignments and tracker settings. Tests in tests/quests.cpp exercise both images offline. When fixed Region menus are active, [the tracker adapter](quest_archive.h) uses the confirmed world snapshot and the current player slot. The synchronous NmbTrackerState request shares the existing module owner and rejects stale or incomplete replies. Vanilla retains its original eleven settings. The module owns the optional tracker record format. The scene can request settings before the world is confirmed. A pending restore retries during category refresh without retaining a widget pointer. The [side list check](quest_visibility.h) changes the visible count only for the bound tracker side array with the original limit of 99.

GenericPopup has its own `enum.generic_popup.fixed.v1` subscription. It enables Mod1 through Mod60 only before property construction. Both builds keep the first 67 names and IDs. Check the [fixed slot API](unique_types_api.h) and the popup tests in tests/popup.cpp.

FestivalType uses a separate `enum.festival.fixed.v1` subscription with the regional tables. The host checks both selection passes, active rows, XML and archive access before exposing the new slots. If a festival-specific byte or reservation check fails, it retries Region without the festival additions. Do not load a save containing an active additional festival when the capability is unavailable. The original game uses the saved ordinal directly for several row accesses.

Check the activation report for each capability. A clean socket preflight failure retains UniqueType. A rejected tree or item preflight can leave the other category active. After a later hook verification or publication failure restart before using any affected save.

If the combined Region preflight fails, the host discards the staged hooks before creation and checks the independent groups again. A modified shared Region reader can also disable tree support. With no Region request, the original tree reader and item resolver remain independent of regional data. The fixed groups have Ubisoft 34203 single-player checks described in the module README. Steam 34201 has offline coverage only.

### Regional defense counts in the local trial

The Region provider applies the existing defense lists to actual counts before computing demand. This changes neither the module interface nor the SDK. It adds one registered entry (enum.construction.actual) and checks the shared counting loop as a dependency. See the [paired caller and state review](../Documentation/reverse-engineering/enum-profile-comparison.md#constructionai-actual-defense-counts) for Ubisoft 34203 and Steam 34201.

The stock eight rows go directly to the original. Extra rows require a live matching owner, configuration, session and cached region. A declined count returns a fresh empty result and leaves the total alone. Both audited callers initialize it to zero. A scoped view serves one specific owner lookup. The original still selects the area and writes the result. No view is stored in the game. Existing startup guards, conflict checks, hook backend and process lifetime apply. The adapter assumes stable game objects during the call. Concurrent teardown and live unloading remain unsupported.

The paired region_defense_counts fixture exercises the original calculation with controlled area data and allocations, including repeated entries, both families, empty rows, misses, totals and invalid bindings. The fixture does not install the production wrapper. Security factors and MinimumHarborDefense are separate readers outside this change. Treat extended AI settlements as experimental.

## Offline verification and staging

Pass NMB_UBISOFT_EXE and NMB_STEAM_EXE as local CMake cache paths to the exact audited inputs to enable both-build
original-code tests. Use Python3_EXECUTABLE for an existing portable interpreter if needed. No native binary belongs
in Git. Build output and the staging directory stay under the ignored Documentation output directory.

    cmake --build ../Documentation/out/native-mod-base/host-build --config Release
    ctest --test-dir ../Documentation/out/native-mod-base/host-build -C Release --output-on-failure
    cmake --build ../Documentation/out/native-mod-base/host-build --config Release --target native_release

native_release requires the host tests and both reference inputs, but no consumer; it reruns the configured suite before staging
under the build directory's package/. It does not install into the game. A direct developer cmake --install is not a
passed release gate. The staged scripts/NativeModBase.asi still needs the separately obtained existing ASI bootstrap;
this project does not ship a new competing version.dll. Any game installation is a separate authorized action.

## Check modules for conflicts

[collide.cmd](collide.cmd) checks offline whether any set of modules fits together with all hooks of the host. It can also tell whether an address is still free. See [conflict check](docs/collisions.md).

Since 0.19.1 the hook for the restart notice is reserved as well. Before, a module at the same place would have stopped the whole host instead of losing only its own group. No known module uses it.

## Observation modules in ABI 4

Rebuild observers as NativeModDescribe modules in NativeModBase/modules/ and use subscribe.
The [migration example](docs/shared-hooks.md) shows the event payload, registration and group lifecycle.
Each callback gets an isolated value snapshot. Return NMB_VOTE_NONE. Re-entry is bounded per event.

| Event | When it is sent |
| --- | --- |
| NMB_CAP_LOADER_PASS | Before the integrated loader enters the audited patch pass. The event precedes the loader's completion message. |
| NMB_CAP_ATTACK_NOTIFICATION | Before the audited damage path dispatches the ship or building warning, identified by GUID. This measures dispatch attempts. |

Legacy observation stubs preserve register arguments and tail-jump to the original MinHook trampolines. The new
semantic adapters support only their documented, typed reductions and once-only operations; they expose no generic
native address/write/trampoline API. NativeModBase/host.log includes process/profile/capability information, module
registration, bounded policy faults and activation outcome. Changes take effect after restart. The host remains
experimental. The deposit and session storage paths admit multiplayer tests. Live unload and host-wide multiplayer compatibility remain unverified.

[Anno startup audit](../Documentation/reverse-engineering/modloader-startup.md) ·
[Attack notification audit](../Documentation/reverse-engineering/attack-notification-audit.md)

## Development and review requirements

Read the [development guide](../Documentation/reverse-engineering/native-modbase-development.md), [AGENTS.md](AGENTS.md) and the maintained [native safety and release gates](../Documentation/reverse-engineering/native-safety.md) before extending this host or adding native modules. They cover build identity, ABI/layout, hook failure handling, initialization, lifecycle and evidence requirements. The checklist identifies pending checks; it is not a claim that the current host has passed them.

## Area-only fire admission in 0.8.0

ABI 4 adds the optional [combat.area_only_fire.v1](combat_api.h) value event. The existing ordered-target contract remains available independently. The [adapter](combat_hooks.cpp) owns the CanAttack entry and calls its original once. Only successful mode-5 results at the two ordinary firing returns are eligible. It rechecks the current source and target ordinals and MilitaryFeature row, dispatching only when neither targeted column permits the target and the area column does. A DENY clears firing permission for this check only. Multiple votes reduce once. Assignment, retention, other callers and failed original checks remain native.

The synchronous snapshot describes the first nonzero projectile override and its Item and Buff properties. Neither flag is an item activation history. There is no cache or retained pointer. Invalid list bounds or unresolved categories leave the result unchanged. Helpers run after the original on its calling thread and before subscriber delivery. Callbacks must not re-enter gameplay. The [paired audit](../Documentation/reverse-engineering/flak-fire-20261223.md) explains the original paths.

The physical entry starts with a five-byte stack spill on both builds. The disabled relocation fixture checks backend creation without writes to the original entry. Both profiles guard the full decision body and jump table, the two argument/call/result spans and the six helper bodies. Conflict or missing evidence disables the affected capability. No claim of live hook activation, peer consistency or save compatibility follows from these checks.

## Ordinary fire reservations in 0.9.0

The optional combat.fire_reservation.v1 provider owns the tracking entry once. Only the exact primary caller with both original stack outputs, matching source and target, successful alignment, admitted queue and ready slot qualifies. On Vanilla's scheduled fallback index the host asks the target's Attackable for sight to the shooter. A missing cache stays native. This is an extra synchronous query on the game thread. It can update an existing cache and precedes the later permission and target bounds checks. No global cache or target history is introduced.

On negative sight the host sends NmbFireReservation (size, slot 0/1/2, zero visibility and zero reserved). DENY votes release one local reservation once. Front and turret receive no slot. Side receives the non-side exclusion value 2 and keeps the reservation byte set. Returning unaligned prevents primary launch and admits one secondary pass in each case. Secondary checks, launches and other callers remain original. Do not re-enter gameplay in callbacks. No borrowed address or trampoline leaves the provider. Legacy combat.fire_target.v1 remains independent and can still hide a target upstream if another module uses it.

Exact image selection, loaded body hashes for the FireTick decision, tracking, sight and index helper, ownership reservations and the two [frame contracts](../Documentation/reverse-engineering/los-command-and-fire-20261223.md#firetick-frame-and-reservation-outputs) bound the operation. Readiness and queue snapshots are read only during this call. Only the tracking output slot and returned alignment change. No queue, launch clock, persistent target, navigation or save edits. No removal or recovery during play. Live acceptance, peer synchronization and interactions with other modules remain pending.

## Idle stationary selection in 0.10.0

The optional combat.idle_search.v1 provider owns the native candidate ranker. Only the [audited search call](../Documentation/reverse-engineering/los-command-and-fire-20261223.md#idle-stationary-search) can submit NmbIdleSearch. It carries size, total and visible counts and a zero reserved field. A DENY vote excludes the obstructed subset once. The original ranks the remaining candidates in native order using a call-local view. No candidate addresses leave the provider. Unanimous visibility, no visible alternative or uncertain input preserves the original list.

The provider requires an idle stationary owner with an empty command list and no stored target, two to eight candidates all in current ordinary range and existing target caches. The additional native sight queries may update these caches. The host checks both profiles, loaded search, collector, ranking, range, configuration, arithmetic and sight bodies. No gameplay re-entry from callbacks. This service is independent of fire reservation. Neither service cancels orders. Live cache behavior, player experience, saves and peer synchronization are pending.

## First mod pass in 0.15.0

Vanilla can skip the first modloader pass of a start when mod.io confirms the account very early. The menu then appears without any mods. See the [cause](../Documentation/reverse-engineering/modloader-startup.md#lost-first-pass).

[startup.first_mod_pass.v1](mod_pass_api.h) sends one NmbFirstModPass event in the update that should start this pass, before the waiting mod.io requests are handled. DENY keeps the requests for the next update. Vanilla then starts the pass itself. Nothing is dropped, repeated or started by the host. No event is sent once the pass has run, with the mod loader switched off, or without waiting requests.

The [provider](mod_pass.h) owns the entry of the request queue. NativeModBase/host.log contains a `first mod pass:` line for every update that was held. `early mod.io answer` in it marks a start that would have lost its mods.

The host needs this capability to be requested by a module. NativeFixes from a mod folder is loaded before the pass, because the host uses the list of the previous start. Only the very first start after subscribing runs without it.

## Kept buildings after a conquest in 0.16.0

Vanilla loads the TakeoverBehaviour value `DontTouch` but destroys the buildings anyway. See the [conquest](../Documentation/reverse-engineering/island-takeover-transformation-20261230.md).

[area.takeover_buildings.v1](takeover_api.h) sends one NmbTakeoverBuildings event for each island a human player conquers. It carries the area, both participants and the behaviour from the old owner's profile. DENY keeps the buildings: the host gives them to the new owner before Vanilla collects what it destroys. They keep their object ID, so fields stay with their farm. The kontor is still replaced by Vanilla. No event is sent if an AI conquers the island.

The [provider](takeover.h) owns the entry of the function that removes the old owner's blueprints, the first step of the collection. NativeModBase/host.log contains a `takeover:` line for every island whose buildings were kept.

## Order of the jobs of a step in 0.19.0

A simulation step computes every map in its own job. Vanilla can close the step while one of them still computes. In multiplayer the computers then handle events in different steps, which ends in a sync error. See the [cause](../Documentation/reverse-engineering/residence-path-desync-20261230.md#cause).

[simulation.step_order.v1](step_order_api.h) sends one NmbStepOrder event per step, before any map starts. It carries the number of maps and how many are still marked as finished by the previous step. DENY marks all of them as unfinished at that point. The decision must not depend on the counts, because they differ between computers. A consumer should answer every event the same way.

The [provider](step_order.h) owns the entry of the function that updates the list of maps.

## Pause while loading in 0.19.0

In single player the game pauses while it loads and until "Set sail". In multiplayer Vanilla drops these requests, so the match already runs behind the loading screen. See [pause while loading](../Documentation/reverse-engineering/simulation-clock.md#pause-while-loading).

[simulation.loading_pause.v1](loading_pause_api.h) sends one NmbLoadingPause event for each of these two requests in a multiplayer match. DENY keeps the pause. "Set sail" ends it for everyone. Other menus are not reported and never pause a multiplayer match.

The [provider](loading_pause.h) owns the entry of the function that sends the pause of all menus. It sends Vanilla's own request that is valid in multiplayer, so all computers pause in the same step.

## Module links after a conquest in 0.18.0

For the TakeoverBehaviour value `RuinState` Vanilla destroys the buildings of a conquered island and builds new ruins. For `OwnerChangeTarget` it builds the replacement. Both create every module without its main building. See the [cause](../Documentation/reverse-engineering/island-takeover-transformation-20261230.md#why-fields-lose-their-farm).

[area.takeover_modules.v1](takeover_api.h) sends one NmbTakeoverModules event for each island a human player conquers, before the destruction, unless a module already keeps the buildings through `area.takeover_buildings.v1`. It carries the area, both participants, the behaviour and two counts. After a DENY:

- `ruins` buildings change their owner, stay the same objects and become ruins after Vanilla has built the new kontor. Only for `RuinState`.
- `modules` belong to a building that Vanilla has to replace, or are replaced themselves. The host attaches the new ones after the rebuild. It matches them by their exact place and skips a place with more than one candidate. If the asset has changed, the main building must accept the module by Vanilla's own check.

No event is sent if an AI conquers the island or if both counts are zero.

The [provider](takeover.h) also owns the entry of the rebuild function. A failed check of these functions does not disable `area.takeover_buildings.v1`. NativeModBase/host.log contains a `takeover:` line with the numbers.

## Bounded idle winner selection in 0.13.0

combat.idle_winner.v1 shares the existing ranker. It uses NmbIdleWinner to report the number of visibility queries and whether the original winner was a distant building. DENY accepts the first visible alternative in the bounded native priority order. The original executes once. A vote cannot edit the input array, order or saved target. One current water window and 16 additional sight queries are the per-search maxima. No history or scratch storage survives the call. Qualification is pending in game.

Legacy count-based consumers retain their own contracts. With both generations subscribed, a legacy pass that reaches a map or sight check consumes the opportunity. The winner path handles lists outside legacy bounds and takes precedence over a multi-window legacy search. A winner-only subscription has no 8/2 list restrictions. The water, visibility and building dependencies are checked before exposing the capability. Unavailable map support leaves the independent legacy in-range services available.

## Initial inland search in 0.12.0

combat.idle_inland_search.v1 uses NmbIdleSearch and shares the original idle ranker. It is an independent opt-in for mixed batches only. Water and stationary subscriptions retain their existing semantics. See [native water layouts](../Documentation/reverse-engineering/water-building-reachability-20261223.md#synchronous-water-layer-reads-during-initial-selection). The provider checks both simulation-context getters, Building and Walking getters, ordinary search dependencies and all three cell-reader bodies against the selected image. No additional physical hook, retained game pointers, gameplay history or change to the command queue. Existing code checks, subscriptions and inputs must match on every peer. Production multiplayer qualification is pending.

## Fire reservation in 0.11.1

Scheduled fire and idle selection now share a target identity check. A zero identity or [bit 62 rejection](../Documentation/reverse-engineering/los-command-and-fire-20261223.md#identity-rejection-before-visibility) preserves the native decision. No extra hook, changed ABI or stored target history. The guard runs after the existing fire schedule. Other negative sight results still need in-game qualification.

## Water selection in 0.11.0

combat.idle_water_search.v1 shares the single idle ranker and NmbIdleSearch count snapshot with combat.idle_search.v1. Both use the same monotone exclusion rule on disjoint owner types. The host freezes demand after group rejection and before enabling delivery. It checks the extra Walking configuration body only for the water capability. A missing or mismatched water getter leaves stationary support independent. A mobile owner needs a matching Walking component and Water config index 2. A stationary owner requires mobile candidates because the [native assignment](../Documentation/reverse-engineering/los-command-and-fire-20261223.md#observable-writers) can fail for two stationary endpoints. Either search preserves native input on assignment flag 04. A pending command, active target or non-idle state skips all extra range and visibility work for selection. The separate fire reservation can still run for assigned targets. There is no order-time scan, persistent ownership record or new physical hook.
