# Native modules in ordinary mods

The player installs an ASI loader and NativeModBase 0.14.0 or newer once by hand. After that, any ordinary Anno mod by any author can carry native modules. It can be subscribed, installed, activated and deactivated in the in-game mod browser like every other mod.

Mod authors: see the [guide with a complete example](native-mod-guide.md).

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
| `modules/` | manually installed modules, `.dll` or `.asi`. They load first and win over the same module ID in a mod |

`NativeModBase.ini` with `[Mods]` and `ApproveAll=1` loads everything without asking. It is meant for isolated tests.

The consent protects against surprises, not against malicious modules. Native code can do whatever the player's account can do.

The host does nothing in the Chromium helper processes (`--type=`) that the mod browser starts from `Anno1800.exe`.

## Evidence

Tested on 2026-12-25 with Ubisoft 34203 and local mods, using the host code of 0.14.0 while it still reported 0.13.0: window on the title screen after a first installation, consent, both modules loaded, deactivation and reactivation in the mod browser, windows naming two mods and then one. A deactivated mod's module was not loaded at the next start. Both executables pass the offline checks.

Also tested that day with the example mod and NativeFixes, both without a `data` folder: NativeFixes with its hooks active, player settings from `config/<ModID>`, and an update of a mod folder while its module was running. The next loader pass showed the window, the next start asked for the changed mod only and loaded the new version.

The mod loader switched off was only simulated by holding its state at 0 in the test process. The window appeared and the list was emptied. The game reads this state from Ubisoft's online switch; no player option for it is known.

A real mod.io subscription was tested in the game on Ubisoft 34203 on 2026-12-25, with host 0.14.0 and an `.asi` module. The mod browser installed the mod, but it stayed inactive until the player activated it there. The notice appeared after activation, and the module ran after a restart and consent. mod.io then replaced version 1.0 with 1.1 while the 1.0 module was running. The notice appeared again, and 1.1 ran after a restart and a new consent. After deactivation and a restart no module was loaded and no question was asked.

Not tested in the game: Steam, a language other than German, and joining a multiplayer game with modules from mods.

Implementation: [mod_modules.h](../mod_modules.h). Game contracts: [selection pass](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/Documentation/reverse-engineering/modloader-startup.md#mod-selection-pass-on-both-builds) and [popups and texts](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/Documentation/reverse-engineering/lookup-foundations.md#popups).
