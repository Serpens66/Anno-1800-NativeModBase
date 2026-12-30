# Native UI Extensions

Optional NativeModBase consumer with four additions for the PC interface of Anno 1800. It is an ordinary mod with a native module. All hooks go through [NativeModBase](../NativeModBase/README.md) 0.14.0 or newer, which needs an ASI loader.

**Status:** tested in single player on the Ubisoft build on 2026-12-30: all condition types below, exact `ValidFrom` values, grids with two and three columns, the ship list on all tabs, with several pages and after a session change. Construction menu and build costs looked as before. On Steam only the hooks were checked, on an image of the executable. Multiplayer is not tested.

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

The element is visible if the first value is greater than the second. A side can also be a plain number. If one side has no value or is not a number, the condition is false for every operator, including `!=`.

### Has property, does not have property

| CompareOperator | Visible if |
| --- | --- |
| 10 | the expression returns a value or an object |
| 11 | it returns nothing |

`[Selection Object Shipyard]` with 11 is true for every selected object without a shipyard. The values 0 and `false` count as existing. A misspelled word also returns nothing, so test the expression with 10 first.

The module also corrects paths through `MetaObjects SessionGameObject(...)` that end at an object or property. Vanilla reports them as missing even when they exist, so they work without operator 10 too.

### Numbers as Boolean

Vanilla inverts numbers when ResultType is Boolean: 0 is true. `NumericBoolean=1` makes every number except 0 true. This is off by default, because existing infotips may rely on the inversion.

## Large ValidFrom values

`AssetForValue` compares whole numbers exactly up to 2147483647, for example GUIDs. Vanilla stores them as float and mixes up neighbours above 16777216. XML stays the same. Keep the entries sorted in ascending order.

Only maps that the game reads from XML with large whole numbers are changed. Values that game code passes without text keep float precision.

## Columns

The PC grid (ElementType 10) reads `Columns`. Vanilla always shows two. A column is 105 pixels wide. The tooltip grew with a grid of three columns. More than three were not tested.

- 21 Vanilla grids contain other values for the console. The mod sets them to 2, so they look as before on PC. This also affects the console interface.
- This part is only a UI file (`742d65c8-c423-416d-a4cb-1076f0bf5022`) and a patch. It works without the native module and has no INI switch.
- Another mod that replaces the same UI file is incompatible, because the mod loader replaces it as a whole.

## Multiplayer

NativeModBase compares the module and its version between players. With `ValueMaps=0` the module is display-only and may differ. Not tested in multiplayer.

## Building

    cmake -S . -B <build> -G "Visual Studio 17 2022" -A x64
    cmake --build <build> --config Release
    ctest --test-dir <build> -C Release
    cmake --install <build> --config Release --prefix <folder>

The last command creates the complete mod folder. `columns.py` rebuilds the UI file from the installed game. Addresses and contracts are in the [audit](../Documentation/reverse-engineering/ui-extensions-20261230.md).
