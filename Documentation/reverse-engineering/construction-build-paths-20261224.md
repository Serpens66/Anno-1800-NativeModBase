# Build paths beside ordinary placement

How streets, rails, trees, upgrades, blueprints, scripts and AI create or change buildings, and which checks each path passes. It complements the [scope chapter](construction-menu-scope-20261224.md), which covers the menu, ordinary placement, build lists and BuildGameObject. Evidence and images are the same. All findings are static. Steam entries are in the [receipt](../reference/construction-menu-scope-20261224.json).

## Overview

| Path | Preview check | Execution | Passes `E54FB0` |
|---|---|---|---|
| Ordinary building | `B287F0` | `8C04E0` | Yes |
| Build list, copy | `B41A40` | `8C04E0` | Yes |
| Street | `B3A650` per tile | `2916A0` | No |
| Rail | `B344C0` per tile | `2916A0` | No |
| Tree | None identified | `295C70` | No |
| Building upgrade, residence tier | `D14580` | `C17830`, `C18020` | No |
| Blueprint to real building | `D14580` | `C17830`, `C18020` | No |
| Ruin | `C18C50` | `C17830`, `C18020` | No |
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

## Streets and rails

The tile collector `B3A2C0` calls vtable slot `+F0` for each tile:

    bool B3A650(streetMode, int32_t pos[2], uint32_t streetGuid)
    bool B344C0(railMode,   int32_t pos[2], uint32_t streetGuid)

True means the tile can be built. Both use `B1C420`, where zero means no obstacle. The street variant uses the area at the tile, the rail variant the area under the cursor.

A confirmed action is a network message (`30432095` / `C093F3FD`). Receiver `13A70E0` calls

    void 2916A0(worldManager, std::vector<int32_t>* tiles, std::vector<Bridge>* bridges, bool)

named "rdgs::CWorldManager::BuildStreets". `tiles` holds pairs: `x | z << 16`, then the street GUID. **GUID 0 demolishes.** Each tile runs through `B1C420` and `C5BA50`. The region, the unique limit and unlock state are not checked here. An empty list skips the loop and still reaches the final commit. The receiver ignores a return value.

`B463F0` also calls `C5BA50`, for the preview of a build list.

## Trees

A confirmed action reaches `295C70`, "rdgs::CWorldManager::BuildTrees", through receiver `13A6DF0`:

    295C70(worldManager, uint16_t treeType, int32_t count, uint16_t area, int32_t rect[4])

`treeType` is an index, not a GUID. The planter GUID is in the region property (`20227E0(regionAsset)`) at `+1140 + 12 * treeType`. The tree mode setter `B3CF80` searches the same table by GUID, which proves 20 rows of 12 bytes with the GUID first. `890B20(session)` returns the region GUID. The third argument is the tree count used for costs. The only caller ignores the result, so skipping the call skips cost and planting together.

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

Ruins use `C18C50` in place of `D14580` and rebuild an existing object.

Blueprint placement itself is ordinary placement and passes `B287F0` and `8C04E0`.

## Scripts, quests and items

`8B20F0` and `8B1E80` call `8C04E0` with a flag value that always contains 4. They skip the unique limit and every filter tied to `E54FB0`.

Other GUID changes that bypass `D14580`:

| Function | Cause |
|---|---|
| `D938C0` | Random replacement |
| `D94790` | Replacement on an event or unlock |
| `108DBC0` | Monument phases |
| `14EB050`, `14EB630` | ChangeGUID messages |
| `26CCF0` | Slots |
| `7B4230` | Not identified |

`86D5B0` (rebuild) and `B06160` / `B0D290` (takeover) also reach `8C04E0`.

## Command context on each peer

The receivers for streets (`13A70E0`, message `C093F3FD`) and trees (`13A6DF0`, message `0D83DC9D`) set participant, session and area from the message in thread-local state before they call `2916A0` and `295C70`, and restore them afterwards. The object receivers `14FA770`, `14FAAD0` and `14FAE40` pass the participant to `8C04E0` as an argument. A filter in the execution functions therefore sees the same participant, session and tile on every peer.

`B41A40` is reached only from the sender's side (`B25260`, `B44310`). It is no substitute for a check in the execution functions.

This is a static finding. A multiplayer run is open.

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

## Limits

- A denied street tile shows a red preview in the live game. Dragging streets, message order and undo were not tested.
- One `D14580` call at `2C371C` has no identified owner.
- Tree mode has no identified per-tile predicate.
- Upgrades by items and the full list of ChangeGUID message senders were not traced.
- Refusing an AI request enters its [failure and refund handling](construction-failure-reconciliation-20261216.md).
