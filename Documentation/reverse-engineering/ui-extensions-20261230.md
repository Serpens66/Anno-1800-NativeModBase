# Hook points for UI extensions

Static audit of both supported executables, 2026-12-30, for `Native/NativeUiExtensions`. It builds on [InfoTip layouts](infotip-layouts-20261230.md) and [Ship list views](ship-list-views-20261230.md). A single player test on Ubisoft followed on the same day, see [In-game test](#in-game-test).

| Function | Ubisoft | Steam | Contract |
| --- | --- | --- | --- |
| Condition | `AC7CB0` | `ACB650` | `bool(renderer, element, context, context)` |
| Text comparison | `AC7F30` | `ACB8D0` | `bool(renderer, element, value)`, only reached with result tag 4 |
| Object path | `16BBB80` | `16BF540` | Resolves the rest of a path on a GameObject. Argument 5 is the result tag |
| Expression argument | `127F9B0` | `1283350` | Stores an evaluated argument. Argument 2 is its wide text |
| ValueAssetMap lookup | `F8FB00` | `F934A0` | `out*(out, asset, float)`, writes the found asset to `out+8` |
| ValueAssetMap property | `200DFE0` | `2011990` | Returns the property of an asset |
| ValueAssetMap loader | `211EEC0` | `2122870` | `bool(property, reader)`, entries at `+10`/`+18` |
| Construction bar tab click | `24A59F0` | `24A9360` | `void(scene, button)` |
| Construction bar update | `24A4890` | `24A8200` | `void(scene)` |
| Ship query | `2419D20` | `241D6D0` | `void(task, out, firstOnly)` |
| Task tab builder | `24A6BB0` | `24AA520` | `void(scene)` |
| ShipListConfig property | `20192E0` | `201CC90` | Tab entries at `+10 + 8 * index`: text GUID, icon GUID |

## Findings

- **Several expressions in one condition:** the evaluator joins the results of all top-level brackets and the text between them. If one of them returns no value, its tag becomes the result. With tag 3 (object) `AC7CB0` answers true without calling `AC7F30`, so a hook on the comparison alone does not see this case. A condition can therefore contain two functions, but Vanilla compares the joined text only with the typed literal.
- **Operators:** `AC7F30` rejects every CompareOperator above 5. Vanilla infotips use 0 to 5 only.
- **Arguments:** `124D420` stores each argument as text through `127F9B0` before it converts it to float. The exact text exists at that point. The converter `FE89C0` begins with a jump into protected code on Ubisoft and has no matching body on Steam, so it is no hook point.
- **Loader XML:** the reader keeps its current node at `+20` and XML mode at `+91`. A node has its name at `+8`, value at `+10`, value kind at `+18` (-1 for a plain string), first child at `+20` and next sibling at `+28`. A changed list item copies the inherited entry named by `VectorElement/InheritedIndex`.
- **Tab click:** the handler reads the ship list flag at UI object `+1F79` and the category at button `+334`. It returns at once if the tab at scene `+AC` is already open. Otherwise it stores the category, clears the page at `+110`/`+114` and jumps to `24A8DC0`. That function only resets three UI lists and some indices. The query and the tab builder run later in the update `24A4890`, a separate virtual method without a check for changes. Click and drawing are therefore separate calls and may run on different threads. This closes the click handling question of the ship list page for the PC list.
- **Click thread:** the tab click handler does not always run on the window thread, see the test below. The executable imports `GetAsyncKeyState`, but not `GetKeyState` or `GetKeyboardState`. Read modifier keys in UI hooks with `GetAsyncKeyState`.
- **Ship records:** `+0` object ID, `+8` GameObject pointer, `+10` task, `+12` armed type. The PC vector does not own the ships, and the page count is computed after the query.

## New words behind AssetData

`NativeUiExtensions` hooks the resolver and adds the fields below as words. It skips the original only for these words and only if the property exists.

`[AssetData(guid) <word>]` puts the GUID at `+8` of an accessor and calls the first entry of its table. That entry jumps to the resolver.

| Function or data | Ubisoft | Steam |
| --- | --- | --- |
| Resolver, `void(accessor, _, path, index, result)` | `FD2E50` | `FD67F0` |
| Writes an integer as result text, `(text, int)` | `FE8090` | `FEBA30` |
| Appends wide text to the result, `(text, wide, length)` | `7EEEB0` | `7F2800` |
| Asset manager, virtual slot `+18` finds an asset by GUID | `62D5060` | `62DA330` |
| Property 13C (Attacker) of an asset | `200A4E0` | `200DE90` |
| Property 2E1 (Item) of an asset | `20249E0` | `2028390` |
| Property 2E4 (ItemContainer) of an asset | `2024CE0` | `2028690` |

- **Path:** the word count is at `+8` and the words at `+10`, `60` bytes each. The first pointer of a word leads to its CRC32 at `+8`. The number of arguments is at `+10`.
- **Result:** tag at `+0`, text at `+8`, position at `+18`. A value sets tag 4 and moves the position behind the last used word.
- **Known words:** the resolver accepts only `Guid`, `Text` and `Icon`. Every other word gives tag 0. A hook that handles only new words therefore leaves existing expressions unchanged.
- **Shared use:** eight functions call the resolver directly, the table of `AssetData` reaches it through a jump. In all eight the call is the last step after their own words, and they return tag 0 if the resolver does. Own words therefore keep priority, and the new words also work behind these accessors.
- **Property getter:** 765 getters share one body and differ only in the property ID. They return null for a missing property. A missing asset must be checked before the call, because the getter would return 8.

| Field | Property | Offset | Type |
| --- | --- | --- | --- |
| AttackRange | Attacker | `+20` | float |
| LineOfSightRange | Attacker | `+28` | float |
| StackLimit | ItemContainer | `+34` | int32 |
| SlotCount | ItemContainer | `+2C` | int32 |
| MaxStackSize | Item | `+14` | int32 |
| TransferBlocked | Item | `+38` | bool |

Offsets come from the XML readers `2067D60`, `2295700` and `2290F60`. Their Steam counterparts are `206B710`, `22990B0` and `2294910`.

- **Text of a value:** `F8F660` writes a Boolean as `true` or `false`. `7E1B60` writes a float with six decimals. The module writes floats without trailing zeros.

Open: these are asset values without buffs. `ExclusiveGroup` and `BuildingType` are stored as enum values, and their offsets were not confirmed. An icon or GUID for an exclusive group does not exist in the data, so a mod has to supply that mapping. `AffectedNeeds` is a list inside nested structures. No field that identifies harbour buildings was found.

### More fields

The module offers these 32 fields as well. The table at `5F05130` (Ubisoft) holds the property names, eight bytes each, in the order of their IDs. Each XML reader below was assigned to its property by comparing its field names with the XML elements in `assets.xml`.

| Property | ID | Getter Ubisoft / Steam | Fields |
| --- | --- | --- | --- |
| Standard | 3 | `1FF6C00` / `1FFA5B0` | InfoDescription `+30` text GUID |
| Culture | 11A | `20082E0` / `200BC90` | Attractiveness `+10` int32 |
| ModuleOwner | 123 | `2008BE0` / `200C590` | ModuleBuildRadius `+80` int32 |
| Upgradable | 12C | `20094E0` / `200CE90` | NextGUID `+10` GUID |
| Attackable | 13B | `200A3E0` / `200DD90` | MaximumHitPoints `+14` int32, MoralePower `+48` int32, SelfHealPerHealTick `+A0` float |
| Attacker | 13C | `200A4E0` / `200DE90` | BaseDamage `+14` int32, ReloadTime `+18` int32, AccuracyBase `+7C` float |
| Craftable | 142 | `200AAE0` / `200E490` | CraftingTime `+10` int64 |
| ShipMaintenance | 168 | `200D0E0` / `2010A90` | Maintenance `+10` int32 |
| Walking | 16F | `200D7E0` / `2011190` | ForwardSpeed `+60` float |
| Cost | 1FA | `20162E0` / `2019C90` | InfluenceCostPoints `+30` int32 |
| Item | 2E1 | `20249E0` / `2028390` | ItemSet `+20` GUID, TradePrice `+24` int32, ItemFilterCategory `+4C` GUID |
| ItemAction | 2E2 | `2024AE0` / `2028490` | ActionDistance `+1C` float, ActionCooldown `+30` int64, Charges `+3C` int32, ActionDuration `+40` int64, ActiveBuff `+48` GUID |
| ItemContainer | 2E4 | `2024CE0` / `2028690` | SocketCount `+10` int32 |
| Factory7 | 301 | `20269E0` / `202A390` | NeededFertility `+10` GUID |
| FactoryBase | 302 | `2026AE0` / `202A490` | CycleTime `+40` int32 |
| FreeAreaProductivity | 304 | `2026CE0` / `202A690` | InfluenceRadius `+10` float, MaxWorkerAmount `+28` int32 |
| Product | 316 | `2027EE0` / `202B890` | ProductCategory `+18` GUID, BasePrice `+20` int32, CivLevel `+24` int32 |
| Residence7 | 319 | `20281E0` / `202BB90` | PopulationLevel7 `+14` GUID, ResidentMax `+18` int32 |

The int64 fields are times. The value types come from the readers `90840` (int32), `90960` (float) and `90AB0` (int64). A word that returns a GUID can be the argument of another `AssetData`, for example to show the name of the next upgrade level. Lists such as the ingredients of Cost need more than one word and were not examined.

### Lua

Infotip expressions are not Lua, but `ts` uses the same resolvers. The object from `ts.GetAssetData(guid)` is of the type `CAssetTextSource*` and holds no GUID.

| Function or data | Ubisoft | Steam |
| --- | --- | --- |
| `GetAssetData`, clears the path and stores `AssetData` with its argument | `1256CF0` | not determined |
| Global path: vector of `38` byte entries, wide name `+0`, arguments `+20` | `[62B7218]` | not determined |
| `__index` of the object, `int(lua_State)` | `FD2AB0` | `FD6450` |
| Reader for `Guid`, `int()` | `FD3010` | `FD69B0` |

- `__index` compares the key with `Guid`, `Icon` and `Text`. Other keys go to the metatable and give nil if it has no such member.
- The reader appends its word to the global path, resolves the path from the root and converts the text. New words in the resolver are therefore not visible in Lua by themselves.
- The module hooks `__index`. For a new word it calls the game's reader for `Guid`, picks the asset up in the resolver hook and pushes the value itself. Lua gets a float, an integer or a Boolean. A missing asset or property gives nil.
- **Lua stack:** top at `state+10`, 16 bytes per value, type at `+8`: 1 Boolean, 3 float, `13` integer, low four bits 4 for a string with its text at `+18` of the string object.
- **Several stored objects:** the path is global, so every stored object answers for the last call of `GetAssetData`. In the game test the first of two objects returned the `Guid` of the second one. This is Vanilla behaviour, since the hook does not handle `Guid`. See [the common path of ts objects](lua-ts-path.md).
- `GetItemAssetData` and the other accessors have an `__index` of their own. The new words are nil there.

## Checks

| Check | Result |
| --- | --- |
| Executable hash and first 24 bytes of all 14 functions, both builds | equal |
| Real NativeModBase detour host on a mapped, never started image, both builds | 4 groups, 14 hooks installed |
| All 38 new words with the original resolver, property getters and text function on a synthetic asset, both builds | correct. Missing asset, missing property, unknown word and the end of the path stay with the original |
| Time of a hooked resolver call without a new word | about 0.1 microseconds |
| Original Boolean comparison behind the hook, both builds | unchanged results |
| Original tab click with a second click on the open tab, both builds | selects the tab again and clears the page. The redraw itself was replaced by a return |
| Lua `__index` and the `Guid` reader, both builds | same instructions apart from addresses. Not executed in the mapped image |
| XML readers of all fields, both builds | same field offsets |
| Module callbacks with synthetic objects | passed |

Numeric parsers, the loader, the lookup and the object path were not executed as original code in these checks, because the mapped images have no bound imports. Whether assets without an own ValueAssetMap entry always pass the loader is open. If not, they keep float precision.

## In-game test

Ubisoft build, single player, German, isolated profile with a copied save, NativeModBase and two test mods, 2026-12-30.

| Test | Observation |
| --- | --- |
| Two expressions compared with operator 5, neighbouring ValidFrom values 1500000001 and 1500000002 | correct order, the reversed condition stayed hidden |
| Operators 10 and 11 on `SessionGameObject(...) Walking` and `Shipyard` for a ship | correct in all four cases |
| Grid with Columns 3 and grid with Columns 2 in one infotip | three and two columns, the infotip became wider |
| Construction cost infotip | two columns as before |
| Ship list filter | correct on all six tabs, over two pages and after a session change |
| Ship list order | by type and by name |
| Second run with NativeModBase 0.17.0: the six new words in conditions with ` vs `, a plain ExpectedValueInt and operators 10 and 11 | all as expected |
| Text with `AttackRange`, `StackLimit`, `TransferBlocked` and `Guid` of fixed assets | `72 400 true 1010522` |
| Text with `SlotCount`, `StackLimit`, `AttackRange` and `Text` of `[RefGuid]` in the ship tooltip | `2 50 40` and the name for an armed ship. The whole text was empty for two ships without a value for `AttackRange` |
| Third run, Lua: 223 values of all 38 words compared with `assets.xml` | all equal, twice (after loading and on entering the session) |
| Lua types and missing values | `72.0` float, `15` and `150000` integer, nil for a missing asset, a missing property and an unknown word |
| Lua: 2000 reads of a new word | 4 to 5 ms, as with `Guid` |
| Third run, infotip: `NextGUID`, `ProductCategory` and `NeededFertility` as argument of a second `AssetData` | names of the assets |
| Third run, infotip: time, negative number, float and values of `[RefGuid]` for a clipper | equal to `assets.xml` |
| Object on one side of ` vs ` with operator 1 | hidden |
| Ship list filter in the second run | correct on the first tab |
| Six logged clicks on the open tab | five on the window thread, one on another thread. `GetKeyState` returned no Shift there |

The Shift state was set only for the game's window thread on a hidden desktop. The final `GetAsyncKeyState` version was not tested with a pressed Shift key.

**Binding in a UI file:** the first version of the Columns binding had `IsStatic` 1 and no `GameObjectTemplate`, as created by the anno-toolbox binding editor. It had no effect in game. With both fields copied from the neighbouring Vanilla binding (`IsStatic` 0) it worked. Which of the two fields matters was not tested separately.
