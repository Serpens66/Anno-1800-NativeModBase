# Fixed enum references in local mods

The [survey](tools/mod_usage.py) found 525 XML references to the 14 datasets in 45 of 261 mod folders. It parsed 611 XML files without errors. Of the 525 references, 58 used a numbered Mod slot. A separate count with Python's ElementTree reproduced all 58 by dataset and number. None of the matched references exceeded the Vanilla slot range. This sample measures the XML on disk. It cannot establish ownership, global availability or compatibility between whole mods.

## Observations

| Dataset | Folders | References | Vanilla Mod slots seen (occurrences) |
| --- | ---: | ---: | --- |
| UniqueType | 2 | 2 | Mod4 (1) |
| ItemAllocation | 21 | 130 | Mod1 (24), Mod2 (15), Mod9 (1) |
| SocketExclusiveGroup | 4 | 4 | — |
| SocketScopeRadiusOverlapCategory | 5 | 9 | Mod10 (1) |
| FreeAreaType | 1 | 3 | — |
| Region | 18 | 148 | Mod1 (5), Mod2 (6), Mod3 (5) |
| FestivalType | 0 | 0 | — |
| GenericPopup | 2 | 6 | — |
| DifficultyCategory | 1 | 1 | — |
| AttackType | 9 | 24 | — |
| AttackableType | 13 | 62 | — |
| QuestCategory | 7 | 136 | — |
| QuestTrackerCategory | 0 | 0 | — |
| QuestBookCategory | 0 | 0 | — |

- All 16 numbered Region references were `AssociatedRegions` entries. A building can permit every region without defining any of them. These entries do not prove any slot is occupied. A list that explicitly names the three original slots will need review if the author wants the building available in Mod4 or above.
- The UniqueType search includes `Building/ModuleParentType`. No source file supplied that field. The embedded test checks both merge and replace operations and rejects a matching name outside its property.
- Allocation references include items, sockets, filter text additions, icon entries and text rows. When moving a family, update references in cooperating mods together. The same number in another dataset has independent meaning. See the [modder guide](../../NativeEnumExtensions/modding.md).
- Quest source references alone tell us nothing about the groups visible in the tracker or book. A zero in this table means no matching explicit assignment in the scanned inputs.

## Two offline loader comparisons

The optional diff uses seven selected operations from two local mods. The tool pins both original XML files by SHA-256, extracts the operations into a disposable local input, and runs `annomod diff 1800` first with the original values and again with the high slots. It runs no supplied mod script. Source files and installed mods are untouched.

- **Limited Defense (Serp)** selects harbor attackers without a socket scope radius. All 23 affected towers retained radius 5 and changed their overlap category from Mod10 to Mod65529.
- **shared_combi_allocations_kurila** adds a text row and icon to 6000017 and appends the allocation to four category lists in 501516. All six changes were present for Mod1 and Mod41. Each list retained its original prefix.

Both input sets contained the same 25 assets. After normalizing only the tested numbers, the serialized output assets matched. This checks loader output for isolated operations. Inheritance at runtime, external text and icon availability, dependencies, other operations in those mods, interactions with other mods and native gameplay remain untested.

## Repeat locally

From the Native checkout with Python 3.10 or later and lxml, run one of these commands. The second includes the first and additionally requires the original samples and annomod.

```text
python -B ModDrafts/EnumLab/tools/mod_usage.py
python -B ModDrafts/EnumLab/tools/mod_usage.py --diff
```

The neighboring SharedMods documentation configuration in `Documentation/local.json` supplies `vanillaPath` and `tools.annomod`. Use your own extracted game data. The local collections are listed in `COLLECTIONS`. Missing collections are reported and reduce coverage. A missing sample fails the optional diff. The tool writes local evidence to `out/Usage14/survey.json` only after a successful run. Keep that file private. An unsuccessful run leaves the previous report intact.

The scanner reads 100 field definitions from `properties-toolone.xml` and checks names against `datasets.xml`. It matches property paths in XML payloads and simple ModOp path suffixes, counts each semicolon-separated flag separately and resolves array keys by their parent. It counts a physical field once even if two schema paths match it. Embedded controls cover nested assignments, comments and duplicate suffixes.

The input includes work in progress, submods and include files under each mod's asset directory. Folders are counted separately even if their ModIDs match. Junctions, symlinks, documentation, native test packs and localization files are excluded. Conditions, include reachability, selector-only references, inherited values, generated content and complex XPath expressions are outside the count. One operation can affect many assets. The table cannot substitute for an inspection of the merged assets.
