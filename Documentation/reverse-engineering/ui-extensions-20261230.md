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
| Construction bar redraw | `24A4890` | `24A8200` | `void(scene)` |
| Ship query | `2419D20` | `241D6D0` | `void(task, out, firstOnly)` |
| Task tab builder | `24A6BB0` | `24AA520` | `void(scene)` |
| ShipListConfig property | `20192E0` | `201CC90` | Tab entries at `+10 + 8 * index`: text GUID, icon GUID |

## Findings

- **Several expressions in one condition:** the evaluator joins the results of all top-level brackets and the text between them. If one of them returns no value, its tag becomes the result. A condition can therefore contain two functions, but Vanilla compares the joined text only with the typed literal.
- **Operators:** `AC7F30` rejects every CompareOperator above 5. Vanilla infotips use 0 to 5 only.
- **Arguments:** `124D420` stores each argument as text through `127F9B0` before it converts it to float. The exact text exists at that point. The converter `FE89C0` begins with a jump into protected code on Ubisoft and has no matching body on Steam, so it is no hook point.
- **Loader XML:** the reader keeps its current node at `+20` and XML mode at `+91`. A node has its name at `+8`, value at `+10`, value kind at `+18` (-1 for a plain string), first child at `+20` and next sibling at `+28`. A changed list item copies the inherited entry named by `VectorElement/InheritedIndex`.
- **Tab click:** the handler reads the ship list flag at UI object `+1F79` and the category at button `+334`. It returns at once if the tab at scene `+AC` is already open. Otherwise it stores the category, clears the page at `+110`/`+114` and jumps to the redraw. This closes the click handling question of the ship list page for the PC list.
- **Click thread:** the tab click handler does not always run on the window thread, see the test below. The executable imports `GetAsyncKeyState`, but not `GetKeyState` or `GetKeyboardState`. Read modifier keys in UI hooks with `GetAsyncKeyState`.
- **Ship records:** `+0` object ID, `+8` GameObject pointer, `+10` task, `+12` armed type. The PC vector does not own the ships, and the page count is computed after the query.

## Checks

| Check | Result |
| --- | --- |
| Executable hash and first 24 bytes of all 12 functions, both builds | equal |
| Real NativeModBase detour host on a mapped, never started image, both builds | 3 groups, 12 hooks installed |
| Original Boolean comparison behind the hook, both builds | unchanged results |
| Original tab click with a second click on the open tab, both builds | selects the tab again and clears the page. The redraw itself was replaced by a return |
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
| Six logged clicks on the open tab | five on the window thread, one on another thread. `GetKeyState` returned no Shift there |

The Shift state was set only for the game's window thread on a hidden desktop. The final `GetAsyncKeyState` version was not tested with a pressed Shift key.

**Binding in a UI file:** the first version of the Columns binding had `IsStatic` 1 and no `GameObjectTemplate`, as created by the anno-toolbox binding editor. It had no effect in game. With both fields copied from the neighbouring Vanilla binding (`IsStatic` 0) it worked. Which of the two fields matters was not tested separately.
