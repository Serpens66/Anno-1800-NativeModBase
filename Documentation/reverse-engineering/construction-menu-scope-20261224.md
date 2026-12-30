# Construction menu, placement and build admission: region, session and island scope

Static audit of where Vanilla decides which buildings a player is offered and may place. It answers whether a native module can give two sessions, or two islands, of the same region different buildings without touching unlock state. Design options for such a module are kept outside this repository's findings.

## Evidence and boundary

Binary Ninja Pseudo C of the installed Ubisoft image, SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, version `21.35902.2.34203`. Addresses are RVAs, base `140000000`. Key call sites and entries were checked with Capstone. The [receipt](../reference/construction-menu-scope-20261224.json) holds window hashes, entry bytes and Steam counterparts for 61 functions. Each Steam entry is the only match of a masked 14 to 300 byte prefix. Full Steam bodies were not compared.

The static audit was later checked on the Ubisoft build in single-player and with two computers, see [live results](#live-results). Steam in the game is untested. Related chapters: [island identity](island-identity-20261224.md) and [build paths beside ordinary placement](construction-build-paths-20261224.md).

Names in quotes come from strings embedded in the image. All other descriptions are inferred from behavior.

## Data: the menu is keyed by region only

Asset `25000035` (template ConstructionMenu) stores `RegionMenu[Region]/CategoryMode[Tier, BuildingCategory]/Categories`. Each category asset lists buildings under `ConstructionCategory/BuildingList`. `OrnamentsMode` is laid out the same way. No session or island key exists. `Building/AssociatedRegions` is a region flag set, native DWORD Building`+70`.

## Context helpers

| RVA | Result |
|---|---|
| `E9320` | CGameSessionManager of the current session, below called session |
| `890B20(session)` | Region GUID. The session asset GUID comes from the session's virtual `+1E8`, called inside this function |
| `890D30(session)` | Region ordinal, fallback 1 |
| `AFACB0(session+50, out)` | WORD ID of the area under the cursor, with fallback to the stored area at `+150` |
| `AFA820(session+50, out, x, z)` | WORD ID of the area at a position |

An area ID is valid within one game. [Island identity](island-identity-20261224.md) describes its layout and the portable map file path.

## Menu state

`23B9280` builds the state cache used by two menu scenes (`24A3DA0` and `24B8DC0`). `23B9B30` prepares category lists for eight regions. `23B9890(cache, mode)` selects the list for the current session's region.

**`23B9FE0(cache, ctx, guid32)` is the common producer of leaf state.** All six direct callers belong to the refresh or aggregate code. It returns a cache entry and recomputes these bytes on every call:

| Entry field | Meaning |
|---|---|
| `+18` | Unlocked |
| `+19` | Visible |
| `+1C` | Count |

An invalid GUID returns a shared default entry at cache`+88`. Writing there would affect unrelated lookups.

`23B9E30` recursively ORs both state bytes from buildings into production chains and categories. `24A6700` skips categories whose visible byte is zero. A leaf hidden in the result of `23B9FE0` therefore also hides chains and categories that have no other visible child.

`24A4890`, the update of the first scene, calls `23B96C0` and rebuilds tabs and pages while the ordinary menu is open. It recalculates without a change check. Just before, `24A62E0` resolves the area through `AFACB0` and disables the menu when the current participant does not own it. The menu context passed to `23B9FE0` holds no area. A changed island therefore takes effect with the next update. The update interval was not measured.

The second scene calls `23B96C0` from its own update `24BA160` and from the mode switch `24B9FD0`. Neither resolves an area first.

## Human placement

A menu click passes through `24A8C30` and `B24530` into the build mode. `B28CB0` evaluates each preview and has the only direct call to `B287F0(mode, outFlags, params)`, at `B290B6`. The GUID is mode`+8`. The participant is WORD params`+10`, the area under the cursor WORD params`+12`.

| Flag | Cause |
|---|---|
| `10` | Distance or influence check failed |
| `20` | `E54FB0` denied, used for unique limits |
| `80` | `B2F820` check failed |
| `100` | `D15040` denied: region not in AssociatedRegions |

`D15040(guid)` and `D150D0(region, guid, variant)` have no area parameter.

Any nonzero flag sends `B28CB0` to `B2ADD0`, never to the drag path `B29AC0`. There, the build submission `B2C9F0` at `B2B80E` requires a commit request and zero flags. Setting `100` therefore blocks the submission through an existing Vanilla path.

`B32940(mode, out, flags, u8, guid)` maps the highest set flag to an error text. The low DWORD of `out` is the text GUID, the byte at `+4` marks it valid. It has no case for bit 8. **Flag `100` alone produces no error text.** Vanilla text `163101` ("Baugelände blockiert" in German) belongs to the blocked case.

## Copied and multiple buildings

`B41A40` validates build lists. It checks `B2F820`, `B326E0` and `E54FB0` (at `B42958`) for each element, but does not call `D15040`. A region-style denial placed only in `B287F0` does not cover lists.

## Execution

**`8C04E0`, "rdgs::CObjectCommandManager::BuildGameObject"**, is reached from the build mode, from dispatched messages and from two AI paths (`146BDF0`, `1494180`). Unless forced flag 4 is set, it resolves the area at the target position and calls `E54FB0` at `8C0D63`. A denial returns null. AssociatedRegions is not checked here.

`E54FB0(guid32, areaWORD, excludedOID64)` is a unique-limit predicate, see its [registry contract](module-parent-unique-registry-20261215.md). It has eight direct callers:

| Call site | Use |
|---|---|
| `8C0D63` | BuildGameObject |
| `B42958` | List validation |
| `B289A6` | Placement preview, flag `20` |
| `24A7605` | Menu button enabled state |
| `C1450F` | Move check |
| `15CCA3D`, `15CCBC4` | Text source or script queries |
| `1765ECA` | Query of the construction area text source (`1764E10`) |

A general denial inside `E54FB0` would also block moves, change script results and show the unique-limit message. Restrict it by the active outer call.

## Consequences for native modules

- Menu visibility, preview and execution are separate decisions. Changing one does not enforce the others.
- An area is available in preview, list validation and execution. The menu can use the current area.
- The four entries `23B9FE0`, `B287F0`, `B41A40` and `8C04E0`, plus `E54FB0`, can be filtered without modifying unlock state, AssociatedRegions or saved data.
- Execution must give the same answer on every peer. Local menu state, cursor area or camera must never feed that answer.
- A denial that reaches AI building enters its [failure and refund handling](construction-failure-reconciliation-20261216.md).

## Production chain popup and quick access bar

`24A9060(guid, nodeList, cache)` builds the popup through `24A9350`, and `24A96A0(context, nodes)` refreshes it on every update. Both ask

    bool D15040(uint32_t guid)

whether the building belongs to the current region. A node that fails is drawn the way Vanilla draws a building of another region. A byte scan for direct calls found five sites: placement preview `B28830`, text condition `1279CBA`, menu button `24A75BC`, and the two chain functions at `24A93BA` and `24A9885`. No simulation function calls it.

The bar is drawn by

    24AA350(scene, buttonList, std::vector<Pin>* pins, void*)    // Pin: uint32 GUID, uint8 chain flag, 3 bytes padding

from the player's saved list for the region. GUID 0 is an empty slot. `791BFC0` calls it for both halves, after a pin is edited (`24AC150`) and when the local player enters a session. The second path is handler `23B91C0` of `rdgs::events::SessionEnterEvent`, which reaches `24AB6B0`. The per-frame update `24A62E0` does not redraw the bar, and no redraw on a change of island was found. A filter by island would therefore show stale slots. A filter by session does not have this problem. Editing the vector itself would change the saved list, a filter has to pass a copy.

A denied node is grey with a small region mark, an empty slot shows the magnifier of an unused one.

The text condition `1279CBA` belongs to the tooltip data reader `1279540` (Steam `127CEE0`). Tooltip `25000020` asks it for its group `WrongRegion` and then names a region, for example text `14255` ("only in the Old World"). A filter on `D15040` for a single island must leave this caller out, otherwise the tooltip names the region the player is already in.

## Live results

Observed on 25.12.2026 in single-player on the Ubisoft build, with a native test module that denies at these entries:

- Clearing the leaf result of `23B9FE0` removes single buildings from the region menu. The result follows the island after a camera change.
- **Nodes inside a production chain popup and the quick access bar stay visible.** They do not depend on that leaf result. See the section above.
- Flag `100` from `B287F0` turns the preview red and a click builds nothing. With text `163101` supplied through `B32940`, the text appears at the cursor.
- A denied residence upgrade neither starts nor costs material. The button in its window remains, because it uses [another state](construction-build-paths-20261224.md#upgrade-state-for-windows). In the retained screenshots no arrow is visible above the denied houses, which agrees with the [code](construction-build-paths-20261224.md#upgrade-arrows). There is no Vanilla image of the same scene for comparison.

Observed on 29.12.2026, same build and method:

- With `D15040` filtered by island, the lumberjack in the planks chain is grey on one island and available on another island of the same session.
- With a copied pin list, a building denied in the whole session leaves an empty slot. After changing the session the slot is filled again.
- A lumberjack selected on the allowed island cannot be placed on the denied one. Text `163101` appears at the cursor on the click, not while hovering.

Observed on 30.12.2026: moves, dragged streets and rails, the AI and a game with two computers. See [build paths](construction-build-paths-20261224.md#live-results).

## Not audited

- Update interval of both menu scenes
- Live behavior of an added denial outside the listed cases
- Complete Steam function bodies
