# NativeEnumExtensions • local modder trial

Test on Ubisoft 34203 single-player copies only. Steam 34201 has offline coverage. Multiplayer, other executable versions and migration from earlier dynamic builds are outside this trial. Keep a working pre-test backup. A disposable profile cannot isolate account achievements. Restoring a save cannot undo them. No content mod or ASI loader is included.

## Install on Windows x64

1. Close Anno. Back up profiles, mod selections and existing native files. Use the x64 Microsoft Visual C++ runtime and a working x64 ASI loader. For a fresh loader see [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases). Leave any existing version.dll in place until its owner is known.
2. Compare both archives to SHA256SUMS.txt using Get-FileHash before extracting each ZIP to its own empty staging directory. The host is an independent dependency. Keep the SDK and documentation outside the game.
3. Beside Anno1800.exe in Bin/Win64 put the matching host at scripts/NativeModBase.asi and the module at NativeModBase/modules/NativeEnumExtensions.dll. Keep one copy of each. If another mod already installed the identical host, reuse it. Resolve differing versions with that mod's author before testing.
4. Start Anno with the desired XML content and inspect the new NativeModBase/host.log. Check every required capability for state=active before loading a copy. See the [category table and XML examples](guide/modding.md). A loaded DLL alone does not establish activation. Close and restart after correcting failures.
5. The module supplies fixed names. Your content supplies rules and text. Coordinate ModN choices between mods. There is no collision resolver. For difficulty events see [difficulty.lua](guide/difficulty.lua). Include it in your mod as described in the guide. LuaExtension and NativeFixes are optional.

## Mod changes and removal

Preserve the same numbers, list positions and active content for ongoing games. Append new difficulty choices. Removing content may leave unresolved assets, change defaults or lose saved selections even when the names still exist. Removing the native module also removes the extra names. Never load a dependent game with missing support, especially while an extra festival is active. Keep the original save untouched.

To roll back, close Anno and remove only the trial files you added. Restore earlier versions and mod selections, retaining the shared host and loader if other mods need them. Resume from your pre-test backup. No live unload or automatic save conversion is provided.

Read [trial results](guide/trial-checks.md), [earlier test evidence](guide/live-checks.md) and [remaining limits](guide/acceptance.md). References marked source file point to the Native checkout. Paths in those documents are relative to NativeEnumExtensions there. Some links in the separate host documentation also require the source checkout. Copies of private test data are not distributed.
