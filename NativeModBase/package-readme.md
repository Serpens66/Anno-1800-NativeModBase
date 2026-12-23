# NativeModBase development package

This package demonstrates the shared-host/consumer structure. Its policies are developmental; passing offline checks does not establish completed gameplay fixes, save compatibility or multiplayer support.

- scripts/NativeModBase.asi: sole native hook owner, exact Ubisoft/Steam build profiles.
- NativeModBase/modules/: optional consumers. A host-only package contains no consumer; repository integration may add NativeFixes.dll and its INI.
- sdk/NativeModBase/: versioned C headers and the optional C++17 signature helper typed_hook.h.
- licenses/MinHook.txt and licenses/libffi.txt contain the upstream notices. The host links libffi statically.

Rebuild modules for ABI 4. See [shared hooks and migration](docs/shared-hooks.md) for observers, policy DLLs and optional direct object access. The integrated package includes sdk/Anno1800Types/ and sdk/examples/read_game_object.cpp. Use sdk/ as your C++17 include root. The common catalog types accept both verified host hashes. The host-only package can be combined with the separate Anno1800Types headers.

Close the game before adding or removing native files. The ASI loader is separate. If no loader is installed and version.dll is absent, extract version.dll from the [official Ultimate ASI Loader Win64 ZIP](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/download/x64-latest/version-x64.zip) beside Anno1800.exe once. Keep any existing version.dll and check its source before proceeding. Preserve the scripts/NativeModBase.asi path when extracting this package. Staging does not install anything into the game.

If the optional NativeFixes consumer is included, its options can be disabled individually in its INI; changes require restart. FlakTargeting remains off by default pending play tests. NativeFixes 0.3.0 uses the new ordinary-fire decision in host 0.8.0. Update both together. Passive ammunition retains normal Flak targets and projectile overrides supplied by buffs retain native behavior. The pirate-loop fix remains under investigation. DLC deposit persistence is opt-in. Back up your profile and enable `DlcSlotOrePersistence=1` under `[Fixes]` before launching. Multiplayer and co-op testing requires identical installations on every peer and synchronized changes. Ubisoft gameplay tests covered the script setter, reload and later activation. Steam has offline coverage only. Saving with the option disabled can discard the extra field. Previously lost edits cannot be recovered.

Host logs are written beside Anno1800.exe under NativeModBase/host.log. Registration, capability availability and complete activation are distinct. After incomplete activation a clean process restart is required; live unload/retry is not supported. Accepted modules/trampolines remain resident to avoid freeing reachable code.

Source documentation: [host/consumer contracts](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/Documentation/reverse-engineering/native-fixes.md), [tests and open problems](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/Documentation/reverse-engineering/native-fixes-tests.md), and [host/SDK source](https://github.com/Serpens66/Anno-1800-NativeModBase/tree/main/NativeModBase). Unknown executable hashes are rejected. Static Steam support is not a claim of a live Steam game test.

See [session storage](docs/session-data.md) for per-module, per-region records. This experimental build supports save-based transfer only. Keep the same host, modules, settings and assets on every peer. Test with disposable saves. Check mode=mp in the host log and compare the ore on all peers before and after the host saves and everyone reloads.
