# Build paths beside ordinary placement

How streets, rails, trees, upgrades, blueprints, scripts and AI create or change buildings, and which checks each path passes. It complements the [scope chapter](construction-menu-scope-20261224.md), which covers the menu, ordinary placement, build lists and BuildGameObject. Evidence and images are the same. Findings are static unless listed under [live results](#live-results). Steam entries are in the [receipt](../reference/construction-menu-scope-20261224.json).

## Overview

| Path | Preview check | Execution | Passes `E54FB0` |
|---|---|---|---|
| Ordinary building | `B287F0` | `8C04E0` | Yes |
| Build list, copy | `B41A40` | `8C04E0` | Yes |
| Street | `B3A650` per tile | `2916A0` | No |
| Rail | `B344C0` per tile, path search `B35390` | `7BEC30` | No |
| Tree | `295980` per tile | `295C70` | No |
| Building upgrade, residence tier | `D14580` | `C17830`, `C18020` | No |
| Blueprint to real building | `D14580` | `C17830`, `C18020` | No |
| Skyscraper floors | `C18C50` | `C17830`, `C18020` | No |
| Downgrade | `C18B80` | `14EB630` | No |
| Ruin | `D14580` | `C17830`, `C18020` | No |
| Script, quest or item spawn | None | `8C04E0` with forced flag 4 | No |
| AI building | AI planning | `8C04E0` | Yes |
| AI street | AI planning | `1491630`, `148C7C0`, `C5BA50` | No |
| AI upgrade | AI planning | `C18020` directly | No |
| Skin or variation | `D13BE0` | `D15C30` | No |

None of these execution functions checks AssociatedRegions.

## Build modes

The asset field `ConstructionMode` selects the mode class in `86F330`.

| Value | Mode | Constructor | Vtable |
|---|---|---|---|
| 0 | Default | `B24840` | `5103418` |
| 1 | Street | `B36750` | `51032E8` |
| 2 | Move and copy | Not resolved | Not resolved |
| 3 | Railway | `B33A60` | `51031D0` |
| 4 | Tree | `B3F010` | `5102FB0` |

In the unpacked assets, Railway occurs on Rails (`1010136`) and AF Rails (`119035`), Tree on 15 planters. Street comes from the Street template.

## Streets

The tile collector `B3A2C0` calls vtable slot `+F0` for each tile:

    bool B3A650(streetMode, int32_t pos[2], uint32_t streetGuid)
    bool B344C0(railMode,   int32_t pos[2], uint32_t streetGuid)

True means the tile can be built. Both use `B1C420`, where zero means no obstacle. The street variant uses the area at the tile, the rail variant the area under the cursor. A forced false from `B344C0` did not stop a dragged rail in the game, see [rails](#rails).

A confirmed action is a network message (`30432095` / `C093F3FD`). Receiver `13A70E0` calls

    void 2916A0(worldManager, std::vector<int32_t>* tiles, std::vector<Bridge>* bridges, bool)

named "rdgs::CWorldManager::BuildStreets". `tiles` holds pairs: `x | z << 16`, then the street GUID. **GUID 0 demolishes.** Each tile runs through `B1C420` and `C5BA50`. The region, the unique limit and unlock state are not checked here. An empty list skips the loop and still reaches the final commit. The receiver ignores a return value.

`B463F0` also calls `C5BA50`, for the preview of a build list.

## Rails

Rails do not pass `2916A0`. An earlier version of this chapter claimed that.

| Step | Ubisoft | Steam |
|---|---|---|
| Path search for the preview | `B35390` | `B38D30` |
| Receiver of the command | `14DA8C0` | `14DE280` |
| Execution, "executeBuildRailwayEvent" | `7BEC30` | `7C25A0` |

    void* B35390(railMode, Result* out, int32_t from[2], int32_t to[2], uint64_t scratch)
    uint64_t 7BEC30(areaRailwayManager, cost, edges, nodes)

`B35390` is called from `B34CE0`. The first byte of `out` tells whether a path was found. Without a path there is no preview and no command. **The function writes to the fifth stack argument slot although the caller passes only four values.** A detour must declare five arguments, see `NativeModBase/docs/shared-hooks.md`.

`7BEC30` checks the cost with `B1EAF0`, pays with `B1F0C0` and builds with `7BE490`. Skipping the call skips cost and rails together. `manager+30` leads to the area object with the area ID as a word at `+8`. The command carries no GUID. The sender `7BE9B0` and the execution take the rail type from the street table of the region: `119035` in Africa (region `114327`), otherwise `1010136`. Two more callers of `7BE490`, `A94D80` and `1A56DB0`, were not traced.

## Moving

A move uses the build list too. The build mode holds the moved objects in a vector at `+B8` and `+C0`, which is empty for new buildings and copies. The third argument of `B41A40` and `E54FB0` is the OID of the moved object, 0 for a new one. A filter that must not affect moves has to test these values.

## Trees

A confirmed action reaches `295C70`, "rdgs::CWorldManager::BuildTrees", through receiver `13A6DF0`:

    295C70(worldManager, uint16_t treeType, int32_t count, uint16_t area, int32_t rect[4])

`treeType` is an index, not a GUID. The planter GUID is in the region property (`20227E0(regionAsset)`) at `+1140 + 12 * treeType`. The tree mode setter `B3CF80` searches the same table by GUID, which proves 20 rows of 12 bytes with the GUID first. `890B20(session)` returns the region GUID. The third argument is the tree count used for costs. The only caller ignores the result, so skipping the call skips cost and planting together.

The preview runs in `B3D3B0(mode, bool confirm, int32_t x, int32_t z)`. The planter GUID is the DWORD at mode`+8`. Each tile asks

    bool 295980(worldManager, int32_t x, int32_t z, uint16_t area, void* list)

and `B3DCE0` draws a refused tile as blocked. The only other direct caller is `295C70`, where the GUID is not available from the mode. By then the cost is already paid.

### Tree command layout

    void* 13A6DF0(void* message)      // Steam 13AA790
    void* 8CF2C0()                    // Steam 8D2C10, tree manager at session+368

The first qword of the message points to a stream: data pointer at `+0`, int32 read position at `+8`. The bytes `+18`, `+19` and `+1A` tell whether participant (2 bytes), session (4) and area (2) are present. After these optional fields follow uint16 tree type, int32 count, uint16 area and int32 rect[4].

`295C70` calls `8CF2C0` at `295E37`, after the receiver selected participant and session and before any cost. A null result leads to its epilogue at `296433`, without cost or planting. This refuses a tree without a detour on `295C70` itself. `8CF2C0` has ten other callers, so a filter must be limited to the running command.

NativeModBase reserves `295C70` while NativeEnumExtensions adds FreeAreaType values, and `24AA350` (quick access bar) while it adds regions. A module detour on a reserved entry is refused together with its whole group.

## Upgrades, residence tiers and blueprints

Message `14EB310` calls `C17830`. It collects candidates, including "all of this type", and checks each with

    bool D14580(upgradable, CheckState* outOrNull, bool, bool)

`upgradable+8` is the GameObject. The eleven call sites include UI (`2786C0`, `279840`) and execution (`C17830`), so one result covers both.

| Object | Meaning of the check | Target GUID |
|---|---|---|
| State bit 5 at object`+58` set | Blueprint becomes a real building. The lock of its own GUID is checked | object`+8` |
| Otherwise | Upgrade | `NextGUID` |

`20094E0(asset)` returns the Upgradable asset property, or null. `NextGUID` is the DWORD at property`+10`. `D14580` calls it on the ordinary upgrade path.

`D14A10(upgradable)` answers whether an upgrade exists at all. It is a five-byte jump to `6B8EB10` (Steam `D183B0` to `F5DE670`). It calls `20094E0` for real buildings and returns true for blueprints. The upgrade tool `2786C0` and the text condition `185FE00` use it, and so does execution in `C17830` at `C178F0`. A filter there therefore belongs to the simulation rules, not to a display option.

Accepted objects go to `C18020`, which changes the GUID through `C16310` ("CGameObject::ChangeGUID") or, for upgrade mode 1, `C175C0`.

Residence tiers use the same property. Example: `1010343` has `NextGUID` `1010344`. Warehouses, harbour and city institution buildings use it too.

A ruin is a separate branch inside `D14580`: component `0x13B` with bit 2 set at `+3C`. The rebuild keeps the object.

### Upgrade arrows

The icons above houses are InfoLayerIcon assets, registered in `1046F20`. `1047EA0` shows the first icon whose predicate is true. The predicates for residences and buildings (`10B5730`), blueprints (`10471B0`) and ruins (`D74100`) call `D14580`. Skyscrapers use `10B5850`, which calls `C18C50`. A filter on these two checks therefore covers the arrows too.

### Construct button of a blueprint

    void 23C1030(object, button, bool gamepad)      // Steam 23C49E0
    bool 23C1390(object, bool includeModules)       // Steam 23C4D40

The blueprint window (update `2676CE0`) and the object window `265AA70` call the first function. It greys out the button when the second one returns false. The second one checks only whether the building is unlocked and affordable. It does not call `D14580`, so a filter on `D14580` blocks the click but leaves the button active. Its three callers (`23C1067`, `265B067`, `2676D85`) are all windows. A filter on the result is display only.

### Skyscraper floors

    bool C18C50(object, CheckState* outOrNull)

`object` is the GameObject itself, not the Upgradable component. The target is the DWORD at `+78` of the asset property `20085E0(asset)` (FloorStackOwner, `UpgradeTargetGUID`). Example: `1010346` leads to `601888`. `D14580` is not called. Interface (`2786C0`, `279840`, `10B5850`) and execution (`C17830`) share the check. `bool C18BF0(object)` (Steam `C1C590`) only answers whether an unlocked target exists. It reads the same property. The building window `2EB15C0` uses it for the upgrade button, and `9F5B20` and `1046F20` use it to register the arrow. A filter on `C18C50` alone therefore blocks the upgrade but leaves the button active.

### Upgrade state for windows

    UpgradeState* C18E20(object, CheckState* outOrNull, int32_t kind)    // Steam C1C7C0

`kind` is 0 for the next tier, 1 for the previous tier and 2 for skyscraper floors. The result is a work object reached through component `114`. `B4A050` recomputes it on every call.

| Offset | Content |
|---|---|
| `+14` | 1 when there is no unlocked target |
| `+128`, `+130` | Begin and end of the list of open requirements. Empty means the upgrade is possible |
| `+190` | Target GUID |

The windows `2EB15C0`, `2E9AB00` and `268C8D0` and the function `265AA70` read `+14` of kind 0. `D14580`, `C18B80`, `C18C50` and `C18020` only read the list. Setting `+14` after the call removes the button and the portrait icon and does not change a check.

### Downgrades

    bool C18B80(object, bool floors)

The interface (`2786C0`, `279840`, `10B55D0`, `10B5680`, `2EB15C0`) and the receiver `14EB630` share it. The receiver then changes the GUID through `C16310` or `C175C0`. `floors` must match whether FloorCount at FloorStackOwner`+10` is above zero. The target comes from

    uint32_t 203E9A0(registry, uint32_t guid)    // previous GUID, 0 = none

which `C18B80` reaches through `C18A30`. While the byte at settings`+93` is set, both functions skip the lookup and the receiver only clears a planned upgrade on the object. No GUID changes in that case.

Blueprint placement itself is ordinary placement and passes `B287F0` and `8C04E0`.

## Scripts, quests and items

`8B20F0` and `8B1E80` call `8C04E0` with a flag value that always contains 4. They skip the unique limit and every filter tied to `E54FB0`.

Other GUID changes that bypass `D14580`:

| Function | Cause |
|---|---|
| `D938C0` | Random replacement |
| `D94790` | Replacement on an event or unlock |
| `108DBC0` | Monument phases |
| `14EB050` | ChangeGUID message |
| `14EB630` | Downgrade message, checked by `C18B80` |
| `26CCF0` | Slots |
| `7B4230` | Not identified |

`86D5B0` (rebuild) and `B06160` / `B0D290` (takeover) also reach `8C04E0`.

## Command context on each peer

The receivers for streets (`13A70E0`, message `C093F3FD`) and trees (`13A6DF0`, message `0D83DC9D`) set participant, session and area from the message in thread-local state before they call `2916A0` and `295C70`, and restore them afterwards. The object receivers `14FA770`, `14FAAD0` and `14FAE40` pass the participant to `8C04E0` as an argument. A filter in the execution functions therefore sees the same participant, session and tile on every peer.

`B41A40` is reached only from the sender's side (`B25260`, `B44310`). It is no substitute for a check in the execution functions.

A run with two computers confirmed it for buildings and streets, see [live results](#live-results). A later run covered trees, rails, downgrades and upgrades.

## Participants

Participants 0 to 7 are Human0 to Human7 in the native name table at `506AB90`. The competitor AIs Second_ai_01 to Second_ai_10 are 25 to 34. AI and human ordinary building share `8C04E0`, so a filter there must check its participant argument.

`BuildWhitelist` names such as `BuildBuildingWhitelist` belong to diplomacy reactions. They do not limit construction.

## Signatures checked for hooks

Checked at the callers and against stack use in the body.

    void*    23B9FE0(cache, context, uint32_t guid)
    int32_t* B287F0(mode, int32_t* outFlags, params)
    void*    8C04E0(manager, uint32_t guid, pos, uint16_t participant, ptr, float,
                    uint64_t, uint32_t flags, uint16_t, uint64_t, uint64_t)
    B41A40(preview, ptr, ptr, ptr, checkState, int32_t mode)
    bool     E54FB0(uint32_t guid, uint16_t area, uint64_t excludedOid)
    int64_t* B32940(mode, int64_t* out, uint32_t flags, uint8_t, uint32_t guid)

The callers of `B41A40` seen in this audit ignore its return value.

## Live results

Observed on 29.12.2026 in single-player on the Ubisoft build with a native test module that denies at these entries, on copies of two saves:

| Entry | Result |
|---|---|
| `C18C50` | A denied skyscraper floor is not built. The arrow and the hover text "ready for upgrade" disappear. Houses on other floors keep them |
| `C18BF0` | The window shows the skyscraper like one without a next floor |
| `C18B80` | Skyscraper floor and residence tier: the button is grey, a click changes nothing |
| `C18E20` | With `+14` set, button and portrait icon for the next tier disappear. The button for the previous tier stays |
| `13A6DF0`, `8CF2C0` | Five clicks with a denied planter plant nothing. The same clicks with an allowed planter plant five trees. Menu and preview filters were switched off for this test |

Without a rule, upgrade and downgrade of the same skyscraper worked with cost and refund. A denied street tile shows a red preview (25.12.2026).

Observed on 30.12.2026, same build and method:

| Entry | Result |
|---|---|
| `B35390` | With the found byte cleared, a dragged rail shows no preview and no cost |
| `7BEC30` | With the preview allowed, a skipped call builds no rail and takes no material. Three allowed tiles took three timber and three steel |
| `2916A0` | A dragged denied dirt road is not built |
| Move | With the test for moved objects, denied buildings can be moved alone and as a group. Copying them stays blocked |
| `8C04E0`, AI | The AI Vicente Silva built farmhouses and dirt roads that were denied for humans |

Two computers, new multiplayer game with separate teams, menu and preview filters switched off, so that the commands were really sent: a denied farmhouse and lumberjack from each side and a denied dirt road from the host built nothing and cost nothing. An allowed warehouse was built from each side. The game ran for a few minutes without a desync message in either log and without a new desync folder. State hashes were not compared.

Later on 30.12.2026, same build:

| Entry | Result |
|---|---|
| `23C1390` | With a false result for a denied farmhouse, the button in its blueprint window is grey. The button of an allowed warehouse blueprint stays active |
| `B41A40`, `8C04E0` | A saved stamp with allowed and denied buildings: denied parts have a red preview, only the allowed building is placed. In a session without a denial the whole stamp is placed |
| Two players in one team | Same island, money and menu. A warehouse built by either player appears for both. No desync message in either log during a few minutes |

Two computers, separate teams, 30.12.2026, NativeModBase 0.18.0, menu and preview filters switched off, each refusal logged on each computer:

| Entry | Result |
|---|---|
| `8CF2C0`, trees | A denied tree from either side was refused on both computers. An allowed tree from either side was accepted on both |
| `7BEC30`, rails | A denied rail from either side was refused on both computers. Nothing was built, no material was used |
| `C18B80`, downgrade | A denied residence downgrade from either side was refused on both computers. An allowed one was carried out |
| `D14580`, upgrade | A denied residence upgrade was refused on the sender only, and the other computer logged no call for it. The script command therefore seems to check before it sends. An allowed harbour upgrade from either side was carried out |
| `C18C50`, skyscrapers | No result. The allowed upgrade was not carried out either |

All game objects (identity, GUID, owner, position) of both computers matched at the same game time, up to 6126 objects, also after a joint reload with changed rules. Streets and rails are not part of that list. Neither log had a desync message.

## Limits

- Message order and undo were not tested.
- The `D14580` call at `2C371C` sits in a callback object created in `26F7D0`. Its trigger was not traced.
- Upgrades by items and the full list of ChangeGUID message senders were not traced.
- Refusing an AI request enters its [failure and refund handling](construction-failure-reconciliation-20261216.md).
