# Multiplayer mod comparison

How the lobby compares active mods, what its popup shows, and which check really prevents a start. Static audit of the Ubisoft and Steam profiles. The listed functions were also run offline from both executables on synthetic objects. The join popup was later observed in a [live lobby](#live-result).

All addresses are RVAs, Ubisoft / Steam.

## Two independent checks

| Check | Data | Effect of a difference |
|---|---|---|
| Mod list | mod.io IDs and names of active local mods in the shared setup | Popup on joining, with an offer to switch mods |
| Data checksum | one 64-bit value per peer | The host ignores "ready" of that peer. The start button names text 21624 |

The mod list explains a difference, the checksum enforces it. The checksum text already mentions differing mod settings, but Vanilla never says which mod or setting differs.

## Shared mod list

`GameSetupManager` holds the setup of the running game at `+0x30` and the next one at `+0x50`. The lobby shares the next setup. In both, `+0x108` is a vector of mod.io IDs and `+0x120` a vector of owned `char*` names, serialized as `ActiveMods` and `ActiveLocalMods`.

| Function | RVA | Role |
|---|---|---|
| Publish active mods | 0x340810 / 0x343B00 | Writes the own mods into the next setup. Runs on setup reset, on a loaded savegame setup and when the host enters the lobby |
| Copy setup | 0x352440 / 0x355730 | Serializes one setup into another. A null source means the current setup |
| Commit | 0x353440 / 0x356730 | Copies the next setup to `+0x30` when the game starts |
| Own local mods | 0x3BBEC0 / 0x3BF1B0 | Returns `vector<string>`. 17 callers, among them savegame checks and telemetry |
| Lobby differs | 0x3C18D0 / 0x3C4BC0 | Compares own and shared sets. Stores extra own entries at `ModManager+0xE0`, common ones at `+0xF8`, missing ones at `+0x110`. Only used for joining |
| Lobby list | 0x3BDD50 / 0x3C1040 | Combined list for the interface at `+0x98` |
| Apply wanted mods | 0x3BA430 / 0x3BD720 | Switches to a wanted list. Equal sets call the success function at once, otherwise mods are reloaded |

Savegames take the setup from `+0x30`.

## Joining

1. A client that enters the lobby calls "Lobby differs". The host is never asked.
2. A difference opens the JoinLobby popup, asset 18356. Categories: 18304 common, 18309 not active at the host, 18295 missing but available, 18296 missing.
3. A name without a known display name is shown as raw UTF-8 text.
4. A missing local entry that is not among the installed mods disables "Continue".
5. "Continue" passes the lobby's lists to "Apply wanted mods".
6. After success the client sends its checksum and appears in the lobby.

## Checksum gate

`0x3E5600 / 0x3E88F0` sends participant and checksum. Each peer keeps the values at `+0xA0` of its peer entries, stride 0xB0. The handler of "ready", `0x1501480 / 0x1504E40`, runs on the host. It sets the ready byte `+0xA9` only if the value of that peer equals the host's own one. Withdrawing "ready" needs no equality.

Two earlier writers use the plain data checksum: the own peer entry at creation (`0x3E6790`) and a first message on connecting (`0x3E91C0`). The lobby screen sends the value again through `0x3E5600`, on the host as well as on the client after a passed popup.

## Consequences for native modules

- An added name in `+0x120` appears in the popup of every joining peer, even without any native module there.
- Such names must be removed before "Apply wanted mods", because Vanilla would look for an installable mod and report a failure.
- They must also be removed from `+0x30` after the commit. Otherwise a savegame would demand them as mods.
- Local mod names are folder names. A colon is not possible there, so a prefix with a colon cannot collide.
- Changing the value sent by `0x3E5600` on both sides turns any further difference into a refused "ready".

NativeModBase uses exactly these points for its capability `match.v1`, described in `NativeModBase/docs/match.md`.

## Live result

30.12.2026, private lobby, Ubisoft build on two computers, invitation through Ubisoft Connect, with NativeModBase entries for one module:

- Different rule hashes: the joining player sees the JoinLobby popup. The host's entry is listed under "missing", the own one under "not active at the host", the equal entries and the ordinary mod under "synchronized with the host". The host still sees an empty lobby.
- Escape closes the popup and returns to the main menu.
- Equal rules: no popup, the player appears in the lobby, "ready" works and the game starts on both sides.

"Continue" with a remaining difference was not tried, so the refusal of "ready" is still only supported by the code.

## Limits

- The popup layout with many entries is unknown. Long names are cut off with dots.
- Steam functions were matched by masked code and hashes, and run offline only.
- Quick match has its own popup type, NewQuickMatch. Its pairing and joining were not traced.
- Joining a running game and reconnecting were not traced. Whether they pass the same checks is open.
- Ordinary mods of peers can differ in content while their names are equal. Then only the checksum reports it.
