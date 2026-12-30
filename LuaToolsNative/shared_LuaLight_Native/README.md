# LuaTools Native

Three mods with helper functions for Lua modders who use the Lua Extension (Serp). They are the counterparts of `shared_LuaTools_Light_Serp`, `shared_LuaTools_Medium_Serp` and `shared_LuaTools_Ultra_Serp`. The original tools stay as they are and still work without the extension.

| Mod | ModID | Script | Global tables |
| --- | --- | --- | --- |
| Light | `shared_LuaTools_Light_Native_Serp` | `lighttools.lua` | `g_LTL_Native_Serp` |
| Medium | `shared_LuaTools_Medium_Native_Serp` | `mediumtools.lua` | `g_LTM_Native_Serp`, `g_ObjectFinder_Native_Serp`, `g_CoopCountRes_Native_Serp` |
| Ultra | `shared_LuaTools_Ultra_Native_Serp` | `ultratools.lua` | `g_LTU_Native_Serp`, `g_PeersInfo_Native_Serp`, `g_SaveLuaStuff_Native_Serp` |

Medium contains Light, Ultra contains both. All need the Lua Extension, which needs NativeModBase.

## Use in your mod

1. Add the ModID to `ModDependencies` and `LoadAfterIds`.
2. Start your script with a trigger on `SessionEnter`, as in the example mod of the Lua Extension.
3. Begin your script like this:

        if g_LTU_Native_Serp == nil then
            console.startScript("data/scripts_serp/native/ultratools.lua")
        end
        if not g_LTL_Native_Serp.Available then return end   -- g_LTL_Native_Serp.Reason tells why
        if g_MyMod_Serp then return end                      -- the trigger starts the script at every session change
        g_MyMod_Serp = {}
        g_LTM_Native_Serp.OnGameLoaded("MyMod_Serp", function(NewGame)
            -- setup, runs now and after every loaded savegame
        end)

Everything is ready at once. There are no loops that wait until the tools have finished.

Log: `logs/lualog_native.txt` in the game folder, emptied at every start.

Original and native tools can be active at the same time. They share no names, files, GUIDs or helper participants.

## Changing a mod from the original tools

In most cases it is enough to replace the names: `g_LTL_Serp` with `g_LTL_Native_Serp`, `g_LTM_Serp` with `g_LTM_Native_Serp`, `g_LTU_Serp` with `g_LTU_Native_Serp`, `g_ObjectFinderSerp` with `g_ObjectFinder_Native_Serp`, `g_CoopCountResSerp` with `g_CoopCountRes_Native_Serp`, `g_PeersInfo_Serp` with `g_PeersInfo_Native_Serp`, `g_SaveLuaStuff_Serp` with `g_SaveLuaStuff_Native_Serp`. Check these differences:

### Light

| Original | Native |
| --- | --- |
| OIDs as number or text, `to_bint` for large ones | always whole numbers. Preplaced objects have negative ones. `to_bint` is gone, `ToOID` converts texts |
| `t_FnViaTextEmbed` with trigger and unlock | write `LTL\|function\|arguments` into the company name of participant 123, see the comment in the script. Runs with the next tick |
| `DoForSessionGameObject` | no detour over a company name. A missing object gives `nil` |
| `GetFertilitiesOrLodesFromArea_CurrentSession` | `GetFertilitiesOrLodesFromArea(AreaID, "Fertilities")`, all sessions |
| `GetGameObjectPath` | `nil` if the object does not exist. Preplaced objects work as well, for plain values |
| `GetActiveQuestInstances(text, firstfound)` | two more arguments: quest GUID and participant |
| `HasProperty`, `HasWalking` ... | all properties, objects of all loaded sessions |
| `AffectedByStatusEffect` | `HasBuff(OID, GUID)`, finds every kind of buff and returns how often |
| `TableToHex`, `HexToTable` | gone, `g_LuaExt_Serp.save` and `g_LuaExt_Serp.mp.send` accept tables |
| `GetModloaderlog` | gone, `GetActiveMods` asks the game |
| `start_thread` | keeps `nil` arguments. `StopAllThreads` only stops threads started with these tools |
| - | new: `run_now`, starts a function in the same tick, it may wait afterwards |

### Medium

| Original | Native |
| --- | --- |
| event `savegame_loaded.lua` | `OnGameLoaded(ModID, function(NewGame))` |
| `GetAnyObjectsFromAnyone` | includes preplaced objects and unsettled islands. New filters `GUID` and `Owner`, use them instead of `ObjectFilter` where possible. `nouserdata = true` is faster. `waitforhelper` is not needed |
| `AreasCurrentSessionLooper` | `AreasLooper(function, SessionGUID)`, also with `"all"` |
| highest ObjectID helpers | gone, nothing is searched by trying numbers |
| `CoopCountRes` with `MakeNewCount` and `Finished` | always up to date, `Finished` is always `true` |
| `t_ChangeOwnerOIDToPID(OID, To_PID, ignoreowner, notifyonfail, forbidpiratenewowner, CallerModID)` | no `notifyonfail` argument. No trade rights, money or middleman needed. Ships only. Returns `true` or `false` and the reason. `EventOnObjectOwnerChanged` has the same change |
| ship to a trader | still sold with `BuyNet`, so that it leaves the map. The price is taken back |
| ship to a pirate | stays in the game, with the pirate version of the ship unless `forbidpiratenewowner` is set |
| `SimpleExecuteForEveryone` | the function must be allowed on all computers first: `AllowForEveryone("g_MyMod_Serp.MyFunction")`. Arguments keep their type, tables are possible |

### Ultra

| Original | Native |
| --- | --- |
| waits for `FullFinished`, 5 to 15 seconds | known at once, `CoopFinished` and `FullFinished` are always `true` |
| list of active peers from the start of the game | always the computers connected now |
| `t_ExecuteFnWithArgsForPeers(funcname, waittime, returnafterfinish, ForPeers, ...)` | `(funcname, waitforfinish, ForPeers, ...)`. Needs `AllowForEveryone` too. All start in the same tick |
| `t_ShareLuaInfo`, `GetSharedLuaInfo` | `g_LuaExt_Serp.mp.send` and `receiver` |
| `ExForEveryUnlocks`, `PIDsToShareData` | gone, no unlocks needed |
| `t_SyncSharedCacheToEveryone` | `SyncSharedCacheToEveryone(ModID)`, does not wait |
| Shared_Cache in the name of participant 130 | in the storage of the extension, under the ModID of the Ultra tools. **The cache saved by the original tools is not taken over** |

In single player `Username` is empty.

## Tested

2026-12-30, Ubisoft version, single player with one human: start after loading, object finder, owner change to a pirate, a trader, the Queen and back, calls from textembeds, delete dialog, Shared_Cache through saving, loading and a restart, `OnGameLoaded`, running next to the original tools.

Same day with two computers, in one team (coop) and in separate teams: peers and coop count, all `ForPeers` targets, `SimpleExecuteForEveryone` from both at once, Shared_Cache through saving and loading, owner changes to a human, a pirate, the Queen and an AI. Everything was equal on both, no desync. With three computers only simulated offline.

Not tested: selling to a trader in multiplayer, Steam, the delete dialog with both Light mods active.
