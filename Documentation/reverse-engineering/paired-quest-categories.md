# Quest categories on Ubisoft 34203 and Steam 34201

A quest carries one category. The tracker and the book each map that category to their own group. The two group numbers can differ for the same quest. An entry in a name table alone does not provide storage in either scene.

## Reproducing the observations

Use the original images identified in the [baseline](baseline/README.md). Their SHA-256 values are `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535` (Ubisoft) and `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7` (Steam). Pairs below are hexadecimal RVAs in that order. Member offsets are hexadecimal. Counts and asset GUIDs are decimal. The image base used for static analysis was `140000000`. No running process was needed.

Resolve the three datasets in the main export of `datasets.xml`, follow their nine uses in `properties-toolone.xml` and inspect the six arrays and three scalar choices. The [asset browser](../reference/anno-asset-browser.md) tag query for `QuestCategory` leads to the quest reader. Searching for the tracker and book dataset names as strings misses the group readers. Match the entire sequence of pointers to item names in dataset order and follow its references. Check the actual loop bounds separately. The local comparison used PE section bytes, unwind spans and Capstone instruction operands, normalizing relative references for comparison and checking their destinations separately. The counts below are scoped to these paths.

| Dataset | Number of names | First name pointer | Choice reader | Assigned value |
| --- | ---: | --- | --- | --- |
| QuestCategory | 16 | `52C1560 / 52C4870` | `2139780 / 213D130` | Quest property WORD at +178 |
| QuestTrackerCategory | 11 | `52C10C0 / 52C4940` | `2351F40 / 23558F0` | Tracker assignment WORD |
| QuestBookCategory | 11 | `52C13A0 / 52C4F30` | `2348430 / 234BDE0` | Book assignment WORD |

Each match yields the zero-based **position**. For example, Optional is position 9 in both scenes even though its XML ID is 1. The tracker spells SunkenTreasures in the plural. The book uses SunkenTreasure. At `2345EC6 / 2349876` the quest binder passes the previous WORD as the fallback to the first reader. The scene readers similarly preserve the previous WORD on a miss. The explicit six-character token `[NONE]` yields FFFF. Only the source category has an observed exclusion for this sentinel before the relevant indexed reads. An invalid destination is unsafe as a group assignment.

## Property lifetime and XML

| Owner | Factory allocation | Size (hex bytes) | Vtable | XML entry | Reset | Clone |
| --- | --- | --- | --- | --- | --- | --- |
| GUIConfig, 2001271 | `1FEC259 / 1FEFC09` | 280 | `52E61E8 / 52ED680` | `2262810 / 22661C0` | `2261EA0 / 2265850` | `2264500 / 2267EB0` |
| QuestTrackerScene, 500060 | `1FECDD2 / 1FF0782` | F8 | `52ECC50 / 52F0560` | `2352960 / 2356310` | `2352550 / 2355F00` | `2352F00 / 23568B0` |
| QuestBookScene, 500919 | `1FECDB1 / 1FF0761` | 68 | `52ED0B0 / 52F07E0` | `2348AA0 / 234C450` | `2348890 / 234C240` | `2348DE0 / 234C790` |

The vtable holds the deleting destructor, reader, reset and clone at +0, +8, +18 and +40 respectively. The clone allocates the same extent as the factory. The book reader jumps to `7856FC0 / 18569540`. Its body differs between images around the assignment default call. Compare the separate arms and actual calls. The XML functions receive the destination in RCX and stream in RDX. They invoke reset and resolve the baseline from the owner. The three baseline entry points are `2264480 / 2267E30`, `2352E80 / 2356830` and `2348D60 / 234C710`. For a present array the binder initializes a row from its base or the shared row default before checking its named child. Missing children retain that initial value. The shared assignment defaults are zero (Main). The [XML stream read flag](paired-combat-types.md) also governs the pop path here.

- GUIConfig has 16 QuestMinimaptoken records at +48, each three DWORDs. The next array begins at +108. The binder calls `225FE20 / 22637D0`. The binding alone does not establish a visible minimap effect.
- The tracker stores 16 assignments at +10, 11 Icon and CategoryHeadline pairs at +30 and 16 QuestTypes names at +88. A separate field starts at +C8. The headline readers use +34 with stride 8 at `26045BD / 2607E9D` and `260617A / 2609A5A`. These reads do not establish that the Icon or QuestTypes name is rendered.
- The book stores 11 text IDs at +10, a separate title at +3C, 16 assignments at +40 and further text IDs at +60 and +64. Group text accesses at `25F15D8 / 25F4EB8` and `25F327B / 25F6B5B` have stride 4. The title access at `25F216E / 25F5A4E` is separate.

## Runtime grouping

The scene getters are `201BFE0 / 201F990` for the tracker and `201BEE0 / 201F890` for the book. Follow the running quest at +1E8 through +8 to its property. The signed WORD at +178 indexes the two assignment tables. The tracker reads at `26055A3 / 2608E83` and `2605E8C / 260976C`. The book reads at `25F025C / 25F3B3C` and `25F03B5 / 25F3C95`. The resulting signed WORD is itself used as a vector index. The checked paths have no general range check between these two operations.

The tracker object has size 0x288 and the book object 0x2A8. Their constructors at `26040B0 / 2607990` and `25EE830 / 25F2110` each construct eleven 24-byte vector headers at +A8. Some users compute this address as (index + 7) × 24. The external tracker scan uses both boundaries at `23B8664 / 23BC014` and `23B866A / 23BC01A`. Sized deletion uses the original extent at `2604292 / 2607B72` and `25EE9D4 / 25F22B4`. The end at +1B0 is already occupied by the tracker container or book flags. Destruction, exceptional cleanup, iteration and selection also rely on the extents. In the book the selected group WORD is at +1B8 with separate indices at +1BC and +1C0. Follow the visibility and selection jumps at `25F0890 / 25F4170` and `25F4410 / 25F7CF0` into their respective bodies at `79551D0 / 18617C80` and `79562C0 / 18618D00`. In the book collection branch at `25F0262 / 25F3B42`, statuses 3 through 6 pass only for group zero.

The tracker handles Main separately and addresses side groups by group index minus one. At `2604308 / 2607BE8` the literal ten supplies both the registration value written at the next instruction and the side list size used in the subtraction at `26044C9 / 2607DA9`. A global substitution would change callback registration.

## What survives a reload

- At `226988 / 229D78` the settings archive reads at most eleven QuestTrackerSettings entries and writes eleven. Each IsMinimized entry uses a byte at +400 through +40A. The separately named TrackedQuestID starts at +40C. The copy and initialization paths at `218403 / 21B7A3` and `225F29 / 229319` account for 8 + 2 + 1 bytes. There is no evidence for a twelfth persisted entry.
- At `2608B80 / 260C460` the side lookup searches at most sixteen elements. Above ordinal ten the settings index falls back to nine, which belongs to Optional. The restore loop at `2609D90 / 260D670` handles indices zero through ten. Changing only the loop count can therefore reuse another group's state.
- At `9BFE10 / 9C3760` the running collection and the history take separate paths. The observed history predicate at `9F3460 / 9F6DB0` keeps MainQuest or a positive signed DWORD SerializeReferences at +240. The load path at `9F6450 / 9F9DA0` resolves questGUID against the current definitions before loading instance fields. Active quest grouping is derived from that definition. A saved running quest does not demonstrate that a completed entry remains visible in history.
- The display selector at `2415AF0 / 24194A0` returns the fallback `5C937D15` above ordinal 14. RandomQuest also uses that result. Sharing this selector does not confer its other special behavior. The SideQuestAccept and SideQuestSuccess paths at `DF0620 / DF3FC0` and `DEB0C0 / DEEA60` test RandomQuest (1). ExplorationQuest (2) skips selected result logging paths, while AnarchistQuest (6) has additional presentation branches. The manager checks specific DLC conditions for ordinals 6 through 9 at `9C2D10 / 9C6660`. The tracker also tests group nine independently of persistence at `26061B3 / 2609A93`. Its precise visual effect remains open. The static evidence does not establish additional main chapters, new sound roles or multiplayer behavior.

## Side list and restore order

The Phoenix resource `1174aba6-24df-45ce-bde4-bbae46abed11` (SHA-256 `4b6380f15382237733cbf35e694f83cbaa003b6fd2be600ed25a061f1db52ef0`) binds QTSidequesListBase to DataSource (+5A0 and +5BD). VisibleItemCount is 99 at +3BF. Its getter `28E4EB0 / 28E8790` is shared. The list reads its model at +20 and its data source at model +298. The side array uses vtable `5354790 / 5358240`. In an extended Ubisoft scene a populated last row remained hidden with 99. Returning 126 for this binding exposed that row. This checks two simultaneous groups at opposite ends of the list.

The selector at `219040 / 21C3E0` maps the current profile to a settings row (0 through 15, fallback 0, stride 0x568). The tracker row getter uses `260A130 / 260DA10`. The open flag is read at +68 and updated through `292EE80 / 2932760`. In an instrumented Ubisoft single-player load the original settings restore ran after the host field read but before session queue consumption. The category refresh at `26060B0 / 2609990` ran again after confirmation, including category 11. The paired code establishes the dispatch on Steam. Only Ubisoft was run.
