# Multiplayer comparison

`match.v1` compares native modules and their settings between all peers of a multiplayer lobby. It uses Vanilla's own mod comparison, so a joining player sees differences in the familiar popup.

**Status:** tested offline with the original comparison code of both executables. On 30.12.2026 also in a private lobby with two Ubisoft clients: different rules opened the popup with the right entries, closing it returned to the main menu, and equal rules joined without a popup. A live value that differed only through a data file of another mod also opened the popup. "Ready" after "Continue" was not tried. Steam was not run live. See the [audit](../../Documentation/reverse-engineering/multiplayer-mod-match-20261225.md).

## What players see

Entries appear next to ordinary mods and always start with `DLL: `.

    DLL: nativemodbase 0.14.0 (9c1f03ab)
    DLL: serp.sessionbuildmenu 0.4.0 (fe24c721)
    DLL: serp.sessionbuildmenu | Rules = f9d1e77f00c2a418
    DLL: serp.nativefixes | FlakTargeting = 0

| Situation | Result for the joining player |
|---|---|
| Everything equal | No popup |
| Another version, file or setting | Popup lists the host's entry as missing and the own one as not active at the host |
| Host has a module the player lacks | Listed as missing. This also works for a player without NativeModBase |
| Player has an additional module | Listed as not active at the host |

Vanilla cannot install or switch a DLL. Files and settings must be made equal by hand, followed by a restart. If the player continues anyway, the host ignores "ready", because the data checksum sent to the lobby also covers all entries. The start button then reports different game data or mod settings.

## For module authors

Every accepted module is compared without any code: ID, version, the first 8 digits of the file's SHA-256, and each group that is not active. Add settings during module init:

```c
#include "match_api.h"

const NmbMatchApiV1* match = NmbGetMatch(api);
if (match) {
    match->setting("Damage", "150");
    match->setting_data("Rules", rules, rules_size);
}
```

- **`setting`** shows label and value. Use it for a few readable options.
- **`setting_data`** shows a hash. Use it for rule files. Normalize line ends, order and comments first, otherwise equal rules can differ.
- **`NmbMatchLive`** shows a value that can change after init, for example a hash of [data from active mods](active-mods.md). A callback writes the current value each time peers are compared. It returns 0 on older hosts.
- **`local_only`** removes the module from the comparison. Only for modules that never influence the simulation. A module that hides a menu entry but also blocks a command does influence it.
- Text is limited to printable ASCII. The exact limits are in [match_api.h](../match_api.h).
- `NmbGetMatch` returns 0 on older hosts. The module can still run, but nobody compares its settings.

Do not register values that differ between equal installations, for example paths, window sizes or user names.

## Boundaries

- `setting` and `setting_data` are fixed at startup. A module that changes them later is not compared again. Live values and group switches count when the lobby is entered, not while waiting in it.
- ASI mods that do not use NativeModBase are invisible to the host.
- Ordinary mods remain Vanilla's task. A difference in their content or options changes the data checksum and blocks the start, but Vanilla does not name the mod.
- The comparison prevents accidents. It does not protect against manipulated clients.
- If the capability is unavailable, `host.log` says so and nothing is compared.

## How it works

The host requests the capability itself as soon as one accepted module takes part. Seven hooks serve only this purpose:

1. When Vanilla writes the active mods into the next game setup, the host appends its entries. The lobby shares them.
2. While Vanilla compares or lists lobby mods, the own mod list also contains the own entries. All other users of that list see ordinary mods only.
3. Before Vanilla switches mods, the entries are removed, because it would search for them as installable mods.
4. The checksum sent to the lobby is combined with a hash of all entries. Without entries it is unchanged.
5. When the game starts, the entries are removed from its setup. Savegames therefore never require a DLL.

Accepted entries are written to `host.log` at startup as `match: ...`.
