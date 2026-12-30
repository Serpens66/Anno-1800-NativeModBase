# Ship a native module inside an Anno 1800 mod

Your mod can contain a native module that NativeModBase loads. Players subscribe, install, activate and deactivate it in the mod browser as usual. NativeModBase 0.14.0 or newer and an ASI loader are installed by hand once.

**Use a native module only when XML and Lua cannot do it.** It works only on the game versions NativeModBase supports, and it can crash the game.

## Start from the example

[examples/native_mod](https://github.com/Serpens66/Anno-1800-NativeModBase/tree/main/examples/native_mod) is a complete mod that writes one line to the log. You need the Visual Studio 2022 C++ Build Tools and CMake 3.24. From the repository root:

    cmake -S examples/native_mod -B build/hello -A x64
    cmake --build build/hello --config Release
    cmake --install build/hello --config Release --component HelloNativeMod --prefix build/mods

Copy `build/mods/HelloNative` into `Documents/Anno 1800/mods`. Start the game, restart it when asked and allow the module. `Bin/Win64/NativeModBase/host.log` then contains `Hello from an ordinary mod`.

For your own mod change three names: the `ModID` in `modinfo.json.in`, the module ID in `hello.cpp` and the file names.

## Folder

    MyMod/
        modinfo.json
        data/                    optional XML, Lua and assets
        NativeModBase/
            modules/
                MyMod.asi
                MyMod.ini        optional

- `ModID`: unique, only letters, digits, `.`, `-` and `_`.
- Every `.asi` and `.dll` file directly in `modules` is loaded as a module. Both are the same format. Helper DLLs belong in a subfolder and are loaded by you.
- mod.io refuses ZIP archives that contain a `.dll` file, also in subfolders. Use `.asi` there. On 2026-12-25 mod.io accepted a real `.asi` module, and installing and updating it through the game worked. mod.io or the game publisher can restrict this at any time.
- Tell players to activate the mod under "My Collection" in the mod browser after subscribing. In our test a new subscription was installed but inactive, and an inactive mod loads no module and shows no restart notice.
- The game must install the mod as a folder. A ZIP file placed in the mods folder is not supported. Uploading to mod.io as a ZIP archive is normal.
- Do not include NativeModBase or the ASI loader.

## Rules for the module

- 64-bit DLL, named `.asi` or `.dll`, with the single export `NativeModDescribe`. Any other DLL is rejected, including ordinary ASI plugins.
- Module ID: lowercase letters, digits, `.`, `-` and `_`, at most 64 characters. Start with your name, for example `author.mymod`.
- Leave `DllMain` alone. In `initialize` only register: no threads, no changes to the game.
- Request at least one function. A module without any is rejected.
- Never patch the game yourself. Hooks requested through NativeModBase can be shared by several mods. See [shared hooks](shared-hooks.md).
- Use one group per feature. If a function is missing on this game version, only its group fails.
- Write messages with `log` of the API. They go to `host.log`, the one log of all native mods. Do not create a log or report file of your own.
- Never hold up or stop the game start because of a problem. Log it and leave your feature out. The only exception is a start that would cause severe damage.
- Look for files beside your running module, as the example does. It is a copy, so do not save anything there.
- Settings that must match in multiplayer belong in the [multiplayer comparison](match.md).
- Other mods can bring data files for your module. See [data files from other mods](active-mods.md).

## Tell your players

> Requires an ASI loader and NativeModBase 0.14.0 or newer, both installed by hand once: https://github.com/Serpens66/Anno-1800-NativeModBase
> This mod contains native code. Restart the game when it asks for it. At that start NativeModBase asks whether it may load the module.

Say clearly that your mod contains native code and link its source if you can.

Consent is bound to the exact files. Every update of anything in `modules` asks again, so do not change that folder without need. Settings of the player go to `Bin/Win64/NativeModBase/config/<ModID>/` and survive updates.

## If the module does not load

Read `Bin/Win64/NativeModBase/host.log`. It names every accepted and rejected module with a reason.

| Observation | Cause |
|---|---|
| No restart window | NativeModBase missing or older than 0.14.0, mod not active, no `.asi` or `.dll` directly in `NativeModBase/modules`, unsuitable `ModID`, or the player already declined this version |
| `native module rejected` | wrong SDK version, missing export, duplicate module ID, or no function available |
| Works for you only | your module needs the Visual C++ runtime. The example links it statically |

What happens in the background: [native modules in ordinary mods](mod-modules.md).
