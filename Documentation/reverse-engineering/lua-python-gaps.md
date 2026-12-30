# Python functions missing in Lua and object-event payloads

Evidence status: **static**, with one Ubisoft single-player run where marked **live**, 2026-12-25. Addresses are RVAs in the Ubisoft `Anno1800.exe`, SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`. "Steam" means the private image with SHA-256 `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7`. The live run used the unpublished draft in `ModDrafts/LuaExtension`, which calls the game's Python from Lua and detours the seven object-event invokers through NativeModBase.

## Already registered in Lua

The [function surface](python-function-surface.md) left several exact-name misses open. Static registration code closes most of them. Registration does not prove that a call works in a given game state.

| Python | Lua |
| --- | --- |
| All GameObject methods | Usertype registered by `0x15FB1E0`, called from `0x35F624`. Receiver: `session.getObjectByID(oid)`. |
| Logger methods including mode, level and the white/black list filters | `logger`, registered by `0x33B920` |
| `showVariableOptions`, `changeOwnerOfSelected`, `registerTrigger` | `condition`, registered by `0x9888C0`, a function in the ConditionManager vtable cell `0x50F1840`. The caller is not identified. `condition` was absent from an earlier live capture but present in a new game in this **live** run, with `showVariableOptions`, `changeOwnerOfSelected` and `registerTrigger`. In Python the first two belong to `debug`, not `utils`. |
| TextSource methods | A Lua counterpart in Get/GetIs form for all but `GetDebugVariable` and `SetDebugVariable`. `GetUpdateInfo` belongs to `CModManagerTextSource` (`0x17AC970`). |

## Missing in Lua

- Events: Lua registers OnSessionLoad, OnSessionLoaded, OnSessionEnter, OnCameraSequenceEnd and OnLeaveUIState. The other `gameevents` attributes in the [event map](python-event-map.md) have no Lua registration.
- Leaving a game, live observation only (Ubisoft 18.4.1412158, 30 December 2026, OnLeaveUIState log, no static proof): loading another save, leaving a match and the title screen all reported state 63 and then 170. World map, session change, trade routes, options, pause menu and postcard view did not. In single player the title screen keeps the game: Continue returned to it without OnSessionLoad or OnSessionLoaded, reported state 60 and OnSessionEnter, and the game clock went on. So 63 and 170 do not prove that the save was unloaded. Not observed: scenarios and expeditions.
- Utils: `getReplayScriptName()`, `getReplayOutputFolder()`, `getErrorOutput()` return str. `getAbortReplay()` returns bool, `getPauseTime()` int. `addToReplayLog(str)`, `finishReplay(bool)`, `doSuccessChecks(int)`, `doTestEnvironmentCheck()` and `fakePressedKeys(object)` return None. The last one iterates its argument like a list or tuple (`0x1603D80`).
- Net: `getFirstPartyFriends()` jumps to the service accessor `0x1C6510` and returns nothing useful. `sendblob()` corresponds to Lua `net.sendBlob`.
- `game.soundEmitterPositionOffset` (float property), `session.daytime2(float)` (a function, not a property), `console.print`, the LogLevel enum (None, Error, Warning, Debug1, Debug2), and the module `rdmath` with Vector2, Vector3 and Point.

Function `0x15EE240` publishes `gameevents` and `net` in Python's `__main__`, next to the names listed in [runtime bridges](script-runtime-bridges.md).

## Live results

One new sandbox game with 13 user mods disabled, saved and reloaded once. No crash or error appeared.

- Embedded Python 3.5.2 runs in an ordinary game. `utils.getReplayOutputFolder()` returned `automated_tests\results`, the script name and error output were empty, `getAbortReplay()` was false. `getPauseTime()` stayed at 19200 during play and read 85700 after menu use and reloading, which suggests accumulated pause milliseconds.
- `session.daytime2(8.0)` changed the value that Lua reads as `session.daytime`.
- Static pybind11 properties of `game` and `session` raise TypeError on normal attribute access. Calling the descriptor's `fget` and `fset` works. `soundEmitterPositionOffset.fget` needs the `game` object, `session.daytime` takes no argument. Setting the sound offset was read back; its audible effect was not checked.
- `import TextSources` fails with "type TextSourceRoots is already registered", so `GetDebugVariable` and `SetDebugVariable` were unreachable. `net.getFirstPartyFriends()` rejects the instance call.
- `debug.changeOwnerOfSelected(25)` transferred the selected ship to participant 25. The new owner survived saving and loading.
- Lua calls to the GameObject methods `kill`, `changeGUID` and `select` took effect. `changeGUID` left the GUID unchanged when read in the same tick; the change event followed later.
- Object built, destroyed, selected, GUID changed, unlocked and selection events delivered plausible records, including those of other participants. A killed AI residence reported its owner 27, other owner `0xFFFF`, reason 0. Reloading did not replay built events for existing objects.
- OnSessionLeave delivered the session GUID, OnDataUnload and OnDataReload an empty string, OnAssetWatcherDone 0. OnQuestStarted delivered 5 for quest GUID 152484, so its number is not the GUID.
- Not observed: OnQuestObjectCollected, OnQuestResolved, OnSessionUnloaded, OnAssetCreated, OnAssetRemoved and the three timers. The timer lists had a handler during several minutes of play.
- Python's `scenes` corresponds to Lua `ui.Scenes`. The members of the more than 2000 UI classes were not compared.
- `finishReplay`, `doSuccessChecks` and `doTestEnvironmentCheck` were not called.

## Payloads of the seven object events

Each producer copies its handler table with `0xD2F00` and calls every handler with a pointer to a stack record (selection: the live container). Offsets come from the producers' writes.

| Event | Python invoker | Producer writes | Record |
| --- | --- | --- | --- |
| onObjectSelected | `0x1609400` | `0x8DAF24` | u64 OID `+0`, byte `+8` = bit 5 of object `+0x58` |
| onObjectBuilt | `0x1609200` | `0x8C12BA`, `0xDB3FC2`, `0x153C053` | u64 OID `+0`, u32 GUID `+8`, byte `+0xC` |
| onObjectDestroyed | `0x1609000` | `0xC118C8` | u32 GUID `+0`, u64 OID `+4`, pointer-sized component value `+0x10`, u16 reason `+0x18` (DX argument), u32 `+0x1C` (R8D argument), u16 owner `+0x20`, u16 other owner `+0x22`, three floats `+0x24` |
| onObjectGUIDChanged | `0x1608E00` | `0xC171A0` | u32 old GUID `+0`, u32 new GUID `+4`, u64 OID `+8` |
| onQuestObjectCollected | `0x1609600` | `0xD206C0` | see [quest and unlock events](python-quest-unlock-events.md). The DWORD at `+0xC` is the owning object's `+8` field, which the built and destroyed producers use as GUID. |
| onGUIDUnlocked | `0x1608C00` | see [quest and unlock events](python-quest-unlock-events.md) | u32 GUID `+0`, u16 selector `+4` |
| onChangeSelection | `0x1608550` | `0x8DE014`, manager `+0xD0` | Linked container: sentinel pointer `+8`, next pointer at node `+0`, u64 OID at node `+0x10` |

The destroyed owner comes from `0xC19BB0(object, 0)`. `+0x22` starts as `0xFFFF` and is filled from component `0x13B` only for reason 1. A listener at `0xB8B9F0` compares both fields with one participant and increments two different counters. "Destroyed by" is therefore likely but not proven. Position semantics follow from the object fields `+0x40..+0x48` or component `0x152`.

For the six events with a scalar record, the type is looked up at `0x209F70`. The only code reference found to the object-built RTTI is the invoker itself, so its Python type is probably unregistered. [Payload contracts](python-event-payloads.md) describe that failure. What the game does afterwards is unresolved. Appending a Python handler to these lists is unsafe until tested.

An invoker with an empty handler list calls the wrapper's `+0x10` virtual and unsubscribes. Reading the attribute subscribes again. Skipping the invoker thus keeps the subscription without any handler or conversion.

## Steam comparison

The seven invokers lie at `+0x39C0`, registry keys at `+0x52D0`. The invokers' first 44 bytes differ only in the relative import displacement. The payload-writing blocks for selected, built (three), destroyed, GUID change and selection match after address normalization. The Lua helpers for settop, index lookup and pushcclosure match with a shift of `0x38E0`, so `top` at `+0x10`, `ci` at `+0x20` and the 16-byte value layout also hold there. The Collected and Unlocked producers were not compared.

## Open

Producer threads, ordering, events during loading, multiplayer behavior, the exact meaning of the flags and unnamed fields, any native firing of the three timer lists, and the three uncalled Utils functions. Steam was not run.
