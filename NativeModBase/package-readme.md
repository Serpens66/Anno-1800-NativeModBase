# NativeModBase development package

This package demonstrates the shared-host/consumer structure. Its policies are developmental; passing offline checks does not establish completed gameplay fixes, save compatibility or multiplayer support.

- scripts/NativeModBase.asi: sole native hook owner, exact Ubisoft/Steam build profiles.
- NativeModBase/modules/: optional consumers. A host-only package contains no consumer; repository integration may add NativeFixes.dll and its INI.
- sdk/NativeModBase/: versioned C headers for other consumers.
- licenses/MinHook.txt: upstream hook-library notice.

The ASI bootstrap is obtained/configured separately. Do not install a second competing version.dll. Close the game before adding/removing native files. This staging command does not install anything into the game.

If the optional NativeFixes consumer is included, its options can be disabled individually in its INI; changes require restart. FlakTargeting is provisional and off by default because it also affects mortar-item attacks. Pirate-loop and DLC-mine fixes remain research-only and are not implemented here.

Host logs are written beside Anno1800.exe under NativeModBase/host.log. Registration, capability availability and complete activation are distinct. After incomplete activation a clean process restart is required; live unload/retry is not supported. Accepted modules/trampolines remain resident to avoid freeing reachable code.

Source documentation: [host/consumer contracts](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/Documentation/reverse-engineering/native-fixes.md), [tests and open problems](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/Documentation/reverse-engineering/native-fixes-tests.md), and [host/SDK source](https://github.com/Serpens66/Anno-1800-NativeModBase/tree/main/NativeModBase). Unknown executable hashes are rejected. Static Steam support is not a claim of a live Steam game test.
