# Extending existing enum categories

This documentation-only investigation asks what would be required to add **more distinct entries to existing categories**, while retaining existing gameplay algorithms. Adding a new projectile implementation or quest-state transition is outside that goal. The distinction does not eliminate native work: existing algorithms can still embed category counts, array layouts, masks and serialization mappings.

## Evidence and reading map

The [category inventory](../reference/enum-category-inventory-20261215.json) covers the entire supplied datasets.xml and its direct properties-toolone.xml bindings. Native examples use the freshly hashed Ubisoft image `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, version21.35902.2.34203. Read the three exact-input dossiers:

- [Enum parsing, codecs and fixed conversion tables](enum-codecs-20261215.md).
- [Runtime vocabulary and existing mod slots](enum-runtime-registry-20261215.md).
- [Consumer bounds, bitmasks and inline array layouts](enum-consumer-limits-20261215.md).

These are static Binary Ninja/pefile/Capstone findings, not new-enum gameplay/save/MP acceptance. Each dossier links its receipt and exclusions. No mod, host, INI or game data changed; no new entry or ID was allocated. Historical pins remain unchanged. Raw work stays local-only in `ModDrafts/Enum-Extension-20261215/out/`.

## What datasets.xml defines, and what it does not establish

The extraction contains **472 categories and5,037 entries**, grouped under43 group paths. Direct schema bindings total1,218:645 Choice,420 Array,145 Flags and8 Matrix. All referenced dataset names resolve in this inventory.31 categories have no direct DataSet/InnerDataSet schema binding in that file; this does not prove they are unused.

Each category has a Name and category Id, then ordered Items with a Name and normally an entry Id. Keep **category ID, entry ID, XML position and native runtime ordinal** separate.186 categories do not have every entry ID equal to its zero-based position. Native ordinal mappings in the dossiers are independently checked in executable tables; XML position is not a universal substitute for that evidence.

Examples of noninterchangeable identities:

| Category/member | XML entry ID | Verified native ordinal |
| --- | --- | --- |
| AttackableType/Seamine | 5 | 4 |
| AttackType/Flak | 3 | 4 |
| AttackType/BombardierAirship | 5 | 2 |
| ItemAllocation/Mod1 | 37 | 23 |

Two items omit an Id entirely: LoadingUiHintInputDevice/AllInputDevices and TrackingGameMode/SandboxMode. Their omitted values are retained as unknown in the inventory, not automatically assigned an inferred new ID. VersionType and GamepadAction also have duplicate printed IDs. A global assumption of unique, dense IDs would already misdescribe current data.

Authoring metadata exists too:31 categories have descriptions, SpawnArea declares SerializeMode0, and ValueOperation declares Export0. These fields are recorded without claiming a universal native meaning from their names. ParticipantID explicitly instructs that order must not change. Item descriptions, colours and images do not themselves create runtime storage or behavior.

Schema **Choice**, **Flags**, **Array** and **Matrix** are different consumers of the vocabulary. A Choice parses one member; Flags can parse multiple names into bits; an enum-keyed Array/Matrix has named axes, which need not be dynamically sized. A Vector of arbitrary Item records or a map keyed by asset GUIDs is a different representation. Adding an asset or vector record is not proof of adding an enum member.

The native examples demonstrate **compiled name and ID tables plus literal bounds**. An XML file describing a new name does not automatically enlarge those tables or the consumers. No universal runtime registry that grows every category from datasets.xml is established by this investigation. Conversely, an unsuccessful string-reference search is not proof that no part of the application ever opens that file; the runtime dossier preserves that limit.

## Existing slots versus genuinely new values

Several categories already declare mod-oriented names. Reusing an existing unused slot is a different operation from increasing the native enum's cardinality:

| Category | Declared entries | Mod-oriented names in supplied XML |
| --- | --- | --- |
| Region | 8 | Mod1..Mod3 |
| ParticipantID | 169 | Mod1..Mod20 |
| ItemAllocation | 43 | Mod1..Mod20 |
| SocketExclusiveGroup | 80 | Mod1..Mod20 |
| SocketScopeRadiusOverlapCategory | 26 | Mod1..Mod20 |
| UniqueType | 38 | Mod1..Mod20 |
| FreeAreaType | 20 | Mod1..Mod10 |

These are vocabulary facts. The runtime dossier independently verifies selected compiled slots; this table does not certify every category's complete use. Unused/Empty names in other categories are only discovery leads, not promised mod slots. A slot can already be claimed by another mod, and downstream content, UI or participant lifecycle still needs its own audit. Renaming a slot or adding a spelling alias for an existing ordinal would not create another distinct runtime value.

## Why even a data-only category may require coordinated native changes

The combat example makes the distinction concrete. MilitaryFeature has six AttackType rows stored inline, three DWORD flags per row. The next field begins immediately after them. A seventh row would overlap that next field in the current layout. The reader also has a six-name bound, and CanAttack separately rejects AttackType above5. AttackableType has five declared native names and independent five-name flag parsing/validation, despite the flags having32 physical bits.

Therefore spare bit capacity or WORD storage is **not** spare enum capacity. The current limit can be imposed by parsing, valid-range checks, inline storage, copying, separate tables and iteration, not by the integer's maximum. The consumer dossier gives exact fields/functions. It does not claim that changing just those observed sites closes every other consumer.

AttractivenessLevel supplies another case: its22 names have multiple separately generated field readers, conversion/serialization tables and count/sentinel handling. A wider enum can retain the same arithmetic, but every relevant table/bound and semantic reader still needs review. A numeric compatibility reader that accepts or truncates an integer is not an extension mechanism: later names, array indexing and enum validation can still reject or misinterpret it.

ProjectileType illustrates a **dispatch category**. Its values select different existing movement branches. A newly parsed ordinal beyond the handled types has no automatic motion implementation. If no new behavior is wanted, reusing an existing type with different asset parameters is materially different from introducing another distinct type. Mapping a new ordinal to an old implementation would itself require an explicit native dispatch contract, not just another dataset Item.

## Required work for a real extension of one chosen category

| Layer | What must be established or adapted |
| --- | --- |
| Identity | Stable new name, authoring/serialization ID and native ordinal; preserve old mappings, sentinels, count values and inter-mod ownership. |
| Parsing | Every relevant field's Choice/Flags/Array/Matrix reader, name table, literal bound, unknown/default branch and enum-key lookup. Do not assume one shared parser. |
| Storage | Actual underlying widths, signedness and bit budget; resize/relocate fixed arrays and every owner/copy/reset/destructor that depends on their size. |
| Existing consumers | All indexing/iteration/range gates and special cases; verify that the new entry can use existing generic algorithms instead of requiring a new behavior branch. |
| Persistence/interfaces | Name/ID/numeric save codecs, flags and network encoding, Lua/Python/UI conversions, invalid/count handling and older-save/default behavior. |
| Initialization/composition | Install any necessary native mapping before its first asset load, consistently across participating modules/peers, without invalidating old object layouts or stale cached pointers. No safe interception contract is supplied merely by this worksheet. |
| Acceptance | Round-trip the new value through actual fields and serialization, old values, unknown inputs, load/reload, UI and relevant game/MP paths. XML or model success alone is insufficient. |

These are category-specific audit requirements, not a plan to patch every occurrence of a number. For a category used only as an independent grouping key, coordinated data/table/storage expansion could retain existing gameplay logic. A category selecting hardcoded states or implementations may fall outside the requested no-new-logic scope. The dossiers provide positive examples of blockers; the remaining categories are explicitly **unreviewed for native extensibility** in the inventory.

## Practical conclusion and limits

The most direct existing route is to examine already compiled ModN slots in the desired category before attempting a new ordinal. When those are exhausted, the required change is a category-wide native extension of vocabulary and consumers, not a universal datasets.xml append. No globally safe arbitrary-enum growth API or complete new-entry patch is established here.

The inventory lets another chat locate each category's entry count, ID/order discrepancies, metadata, reserved-name candidates and schema field/type users. Those XML users are a starting list, not a complete native/save/script caller census. The [validation receipt](../reference/validation/enum-extension-20261215.json) records format/link/JSON, source hashes and selected original-byte/export checks. No executable modification, original-body execution, game, save/restore test, commit or publication was performed.
