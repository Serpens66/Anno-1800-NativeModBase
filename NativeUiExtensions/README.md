# Native UI Extensions

Optional NativeModBase consumer with five additions for the PC interface of Anno 1800. It is an ordinary mod with a native module. All hooks go through [NativeModBase](../NativeModBase/README.md) 0.14.0 or newer, which needs an ASI loader.

**Status:** tested in single player on the Ubisoft build on 2026-12-30, in three runs: all condition types below, exact `ValidFrom` values, grids with two and three columns, the ship list on all tabs, with several pages and after a session change. Construction menu and build costs looked as before. A second run on the same day covered the asset values, an object in a ` vs ` condition and the ship list filter with the corrected module. A third run compared all asset values in Lua with `assets.xml` and showed some of them in an infotip. Sorting with the corrected module and large values without text were checked only offline. On Steam only the hooks were checked, on an image of the executable. Multiplayer is not tested.

Each part is a group of its own. If one is unavailable or switched off in `NativeUiExtensions.ini`, the others still work.

## Ship list

- Click the open tab again: all ships, trade ships, military ships.
- Shift+click the open tab: game order, by ship type, by name.
- The open tab shows the current choice, for example `Trade: name`. The choice also applies to the other tabs and lasts until the game is closed.

"By type" groups equal ships by the GUID of their asset. Trade and military follow the game's own armed state, as in the console ship menu.

Shift is read with `GetAsyncKeyState`, like the game does for its modifier keys. `GetKeyState` missed the key in the game test because clicks arrive on different threads. Order changes were tested before this last change; holding a real Shift key with the final version was not, because a hidden test desktop cannot simulate it.

## Conditions in infotips

Without this mod, all conditions in this section are false and the element stays hidden.

### Comparing two functions

Write ` vs ` between two expressions. Spaces on both sides are required. ResultType and CompareOperator work as usual, ExpectedValue is ignored.

```xml
<VisibilityElement>
  <ElementType><ElementType>1</ElementType></ElementType>
  <CompareOperator><CompareOperator>5</CompareOperator></CompareOperator>
  <ResultType><ResultType>1</ResultType></ResultType>
  <Condition>[first function] vs [second function]</Condition>
</VisibilityElement>
```

The element is visible if the first value is greater than the second. A side can also be a plain number. If one side has no value, ends at an object or is not a number, the condition is false for every operator from 0 to 5, including `!=`.

### Has property, does not have property

| CompareOperator | Visible if |
| --- | --- |
| 10 | the expression returns a value or an object |
| 11 | it returns nothing |

`[Selection Object Shipyard]` with 11 is true for every selected object without a shipyard. The values 0 and `false` count as existing. A misspelled word also returns nothing, so test the expression with 10 first.

The module also corrects paths through `MetaObjects SessionGameObject(...)` that end at an object or property. Vanilla reports them as missing even when they exist, so they work without operator 10 too.

### Numbers as Boolean

Vanilla inverts numbers when ResultType is Boolean: 0 is true. `NumericBoolean=1` makes every number except 0 true. This is off by default, because existing infotips may rely on the inversion.

## Asset values

`AssetData` knows only `Guid`, `Text` and `Icon` in Vanilla. The module adds 38 words. Each has the name and the value of the field in `assets.xml`.

| Property | Words |
| --- | --- |
| Standard | `InfoDescription`* |
| Attackable | `MaximumHitPoints`, `MoralePower`, `SelfHealPerHealTick` |
| Attacker | `AttackRange`, `LineOfSightRange`, `BaseDamage`, `ReloadTime`, `AccuracyBase` |
| Walking | `ForwardSpeed` |
| ShipMaintenance | `Maintenance` |
| ItemContainer | `SlotCount`, `StackLimit`, `SocketCount` |
| Item | `MaxStackSize`, `TransferBlocked` (`true` or `false`), `TradePrice`, `ItemSet`*, `ItemFilterCategory`* |
| ItemAction | `ActionDistance`, `ActionCooldown`, `ActionDuration`, `Charges`, `ActiveBuff`* |
| Product | `BasePrice`, `CivLevel`, `ProductCategory`* |
| FactoryBase, Factory7 | `CycleTime`, `NeededFertility`* |
| FreeAreaProductivity | `InfluenceRadius`, `MaxWorkerAmount` |
| ModuleOwner | `ModuleBuildRadius` |
| Residence7 | `ResidentMax`, `PopulationLevel7`* |
| Upgradable | `NextGUID`* |
| Culture | `Attractiveness` |
| Cost | `InfluenceCostPoints` |
| Craftable | `CraftingTime` |

\* This is a GUID. Use it as the argument of another `AssetData` to get a name or a value of that asset.

```xml
<Text>[AssetData([RefGuid]) AttackRange]</Text>
<Condition>[AssetData([RefGuid]) SlotCount] vs 3</Condition>
<Text>[AssetData([AssetData([RefGuid]) NextGUID]) Text]</Text>
```

- These are the values of the asset. Items, buffs and research that change an object are not included.
- If an asset lacks the property, the word returns nothing, like a misspelled word. Operator 11 finds such assets. An existing property returns its value even if the asset does not set it itself.
- If one expression in a text returns nothing, the whole text stays empty. Put values that may be missing into a line of their own.
- Without this module the words return nothing, so a condition with them is false.

### In Lua

The same words work on the object from `ts.GetAssetData`:

```lua
local range = ts.GetAssetData(1010522).AttackRange -- 72.0
local name = ts.GetAssetData(ts.GetAssetData(1010343).NextGUID).Text
```

- The result is a number or a Boolean, not a text. It is nil if the asset or its property does not exist, and always nil without this module.
- Read the value directly after `GetAssetData`. The game remembers only the last call, so an older stored object answers for the newer asset. `Guid` and `Text` behave the same way in Vanilla.
- Other accessors such as `ts.GetItemAssetData` do not know the words in Lua.

## Large ValidFrom values

`AssetForValue` compares whole numbers exactly up to 2147483647, for example GUIDs. Vanilla stores them as float and mixes up neighbours above 16777216. XML stays the same. Keep the entries sorted in ascending order.

Only maps that the game reads from XML with large whole numbers are changed. For large values that game code passes without text, the result of the game stays as it is. Whether every asset that only inherits a map passes the loader is open. One that does not keeps float precision.

## Columns

The PC grid (ElementType 10) reads `Columns`. Vanilla always shows two. A column is 105 pixels wide. The tooltip grew with a grid of three columns. More than three were not tested.

- Give every grid a `Columns` value. Without it the reader passes 0, and the effect of 0 was not tested. All Vanilla grids have the field.
- 21 Vanilla grids contain other values for the console. The mod sets them to 2, so they look as before on PC. This also affects the console interface.
- This part is only a UI file (`742d65c8-c423-416d-a4cb-1076f0bf5022`) and a patch. It works without the native module and has no INI switch.
- Another mod that replaces the same UI file is incompatible, because the mod loader replaces it as a whole.

## Multiplayer

NativeModBase compares the module and its version between players. `AssetForValue` and `AssetData` can also be used in gameplay conditions and scripts. With `ValueMaps=0` and `AssetValues=0` the module is display-only and may differ. Not tested in multiplayer.

## Building

    cmake -S . -B <build> -G "Visual Studio 17 2022" -A x64
    cmake --build <build> --config Release
    ctest --test-dir <build> -C Release
    cmake --install <build> --config Release --prefix <folder>

The last command creates the complete mod folder. `columns.py` rebuilds the UI file from the installed game. Addresses and contracts are in the [audit](../Documentation/reverse-engineering/ui-extensions-20261230.md).
