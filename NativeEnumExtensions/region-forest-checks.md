# Region and FreeAreaType save checks

**Keep the matching host and extension active when loading and saving.** In an Old World and New World game saved again without the loader, extension or content mods, none of 683 extended tree type assignments survived. Preserve the original save if support is missing. Removing a content mod with the extension still active gave different results.

These are checks of existing Ubisoft 34203 single-player saves. The [module guide](README.md#fixed-region-on-ubisoft-34203) describes setup. Local evidence lives under `ModDrafts/EnumLab/out`. Run `python -B check.py` in `accept-b25` against the original copies and local readers. The script prints tree and regional save hashes and compares file contents. The run numbers below refer to `fixed-b2-live/README.md`. This review involved no new game runs. It makes no claim about Steam gameplay or multiplayer.

## Tree cells across saves

The counts follow coordinates that initially held Mod11 (byte 20, Old World) or Mod246 (byte 255, New World) in `CreatedTreeMapSparse`. They include AI areas and exclude newly occupied coordinates. An empty cell has byte 0. Byte 1 is the stock Lumberjack type.

| Local copies | Region | Same byte | Empty | Became 1 |
| --- | --- | ---: | ---: | ---: |
| `grown` → `cleared`, second kiln | Old | 204 | 16 | 0 |
| `cleared` → `absent`, tree mod removed | Old | 216 | 4 | 14 |
| `absent` → `colony`, tree mod restored | Old | 211 | 5 | 0 |
| `colony` → `returned`, second kiln and session switch | Old | 590 | 170 | 0 |
| Same comparison | New | 52 | 16 | 0 |
| `returned` → either `reg6-ctrl-backup` or `aba-b`, tree mod active | Old | 591 | 9 | 1 |
| Same two branches | New | 66 | 3 | 0 |
| `reg6-ctrl-backup` → `vw6`, no loader or mods | Old | 0 | 7 | 596 |
| Same comparison | New | 0 | 7 | 73 |

The first five rows use the regular extension at `4446984` in `fixed-live`. For the 14 changes after removal, 11 growth records appeared and three had different starts. All 14 new `growingStart` values (513219–697540) are **below** the earlier save's `SessionTotalTime` (722500, then 740200). They cannot date a planting operation between those saves. After reactivation, nine of those coordinates held 20 again in `colony` and eleven in `returned`. The remaining three at (1265, 838), (1266, 838) and (1266, 839) still held 1.

Runs 21 and 24 at `73424f8` both changed the same cell (1265, 853) from 20 to 1 with a new growth record (1738965). Its center was within both the lumberjack and kiln radii. These saves cannot identify the planter, establish an intermediate clearing or isolate the effect on production. A follow-up should compare a paused reload with later growth in separate and overlapping plots. Run 26 removed all support together, so its result cannot isolate a single component.

## Regional menus and workforce

- Runs 24 and 25 each lost all 128 explicit `IsLocked` fields from the source header by the first A autosave, before loading B. The other 3,200 stock wheel and bar entries matched the source in both A outputs. This happened both without an extra session (`van6`, regular build) and with Mod4 (`reg6`, diagnostic build). An omitted field alone does not establish a false value. Run 26 reproduced the visible wheel jump while retaining every lock field. The cause remains open.
- In the diagnostic A → B → A run, the Mod4 host payload for player 0 and region ID 12 remained byte-identical to `reg6`. B had no host field. In the separate Mod27 run 27, `backup16`, `hi6auto` and `hi6` also shared one unchanged 170-byte payload, for player 0 and ID 35. The additional session used GUID 1500009863 in separate fixture variants with map positions 8 and 31 respectively.
- Both older save lines retained 28 empty workforce `AssociatedRegion` values in that session. The fresh Mod27 pair `assoc27` → `again27` retained 28 explicit IDs of 35. All eight inspected regional saves retained 34 IDs of 1 in the Old World. Loading those older copies did not fill in missing IDs. Actual worker transfer, active-region lists and construction AI behavior still require suitable in-game cases.
