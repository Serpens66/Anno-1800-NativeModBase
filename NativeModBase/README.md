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

Put NativeModDescribe modules in NativeModBase/modules/ beside Anno1800.exe. NativeModBase builds, tests and stages
without any consumer checkout. NativeFixes is one optional example consumer, built only by its own project or the
repository-level integration. No host configuration or policy depends on that consumer.
Read [module_api.h](module_api.h), the public blueprint/combat/notify payload headers and the maintained
[shared native contracts](../Documentation/reverse-engineering/native-fixes.md).

The [session store](docs/session-data.md) offers other native mods a versioned per-region record in the session archive. Its [SDK](session_data_api.h) supports callback-scoped reads, replacement and deletion. It does not send live packets.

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
