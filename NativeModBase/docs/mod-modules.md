# Native modules in ordinary mods

The player installs an ASI loader and NativeModBase once by hand. After that, any ordinary Anno mod by any author can carry native modules. It can be subscribed, installed, activated and deactivated in the in-game mod browser like every other mod.

## For mod authors

    MyMod/
        modinfo.json
        data/
        NativeModBase/
            modules/
                MyMod.dll
                MyMod.ini

- Only DLLs with the `NativeModDescribe` export from [module_api.h](../module_api.h) are accepted, never arbitrary ASI files. Put helper DLLs in a subfolder.
- `modinfo.json` needs a unique `ModID` of letters, digits, `.`, `-` and `_`. ZIP mods are not supported.
- The module runs from a copy. Look for your files beside your own DLL and do not store anything there.
- After the first installation the XML part of the mod is active one start earlier than the module.

## What the player sees

1. The mod is installed or activated. The game's own "restart required" window appears in the active game language and lists the affected mods. Deactivating a mod with a running module shows it too.
2. At the next start, before the game window, a dialog asks whether new or changed modules may be loaded. "No" is preselected. It is German on a German Windows, otherwise English.
3. From then on there is no question until the files in the module folder change.

Modules of deactivated mods are not loaded. With the mod loader switched off, none are. A mod changed outside the game, for example by deleting an entry in the activation list, takes effect one start later. Deleted mod folders are skipped at once.

## How it works

The game selects its mods too late for native modules: assets have been loaded once by then, and the host freezes its hooks before that. So the host records the final selection of each mod loader pass and loads those modules at the next start. An incomplete pass keeps the previous list.

| Path in `Bin/Win64/NativeModBase` | Purpose |
|---|---|
| `mods.txt` | active mods with modules, tab-separated ID, folder and name |
| `approved.txt` | answers, tab-separated `yes` or `no`, SHA-256 of the module folder and ID. Delete a line to be asked again |
| `staged/` | the copies that are loaded, so that the game can update or delete the mod meanwhile |
| `config/<ModID>/` | the player's own settings files, laid over the copy. Code files are ignored |
| `starting` | counts starts without a completed selection. After three of them the host asks whether to skip these modules once |
| `modules/` | manually installed modules. They load first and win over the same module ID in a mod |

`NativeModBase.ini` with `[Mods]` and `ApproveAll=1` loads everything without asking. It is meant for isolated tests.

The consent protects against surprises, not against malicious modules. Native code can do whatever the player's account can do.

The host does nothing in the Chromium helper processes (`--type=`) that the mod browser starts from `Anno1800.exe`.

## Evidence

Tested on 2026-12-25 with Ubisoft 34203 and local mods: window on the title screen after a first installation, consent, both modules loaded, deactivation and reactivation in the mod browser, windows naming two mods and then one. A deactivated mod's module was not loaded at the next start. Both executables pass the offline checks.

Not tested in the game: Steam, a mod.io subscription with a module, a mod update while the game runs, a language other than German, the mod loader switched off, and joining a multiplayer game with modules from mods.

Implementation: [mod_modules.h](../mod_modules.h). Game contracts: [selection pass](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/Documentation/reverse-engineering/modloader-startup.md#mod-selection-pass-on-both-builds) and [popups and texts](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/Documentation/reverse-engineering/lookup-foundations.md#popups).
