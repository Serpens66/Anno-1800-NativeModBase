# InfoTip layouts: reader, conditions and element types

Static audit of `data/infotips/export.bin` handling, 2026-12-30. Addresses are Ubisoft RVAs for SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`. The decoded Phoenix UI templates from the installed RDA archives were read as well. No game run was made.

## Reading the file

`1F69530` reads `InfoTipCount` layouts into the regular map and then `TemplateCount` layouts into the template map. Placement follows position, not `IsTemplate`. Vanilla stores 993 regular layouts followed by four templates. The [pinned loader writer](https://github.com/jakobharder/anno-mod-loader/blob/8326b7c5a7648787c52f1252cd6e8ae60e593d1c/libs/xml-operations/src/xml_filedb_reader.cc#L325) corrects both counts but does not reorder records. A regular layout appended after the templates would therefore be read as a template and displace the first template into the regular map. Insert new regular layouts next to an existing regular layout.

`1F648B0` reads child InfoElements in a loop limited by `ChildCount`. A missing count reads as zero, so no children load. The element factory `1F650E0` accepts types 0 through 19. Type 0 is an empty base element. The VisibilityElement factory `1F6BF70` accepts 1 (condition) and 2 (group).

## Conditions

The group evaluator `1F6C3A0` implements OperatorType 0 as AND and 1 as OR with short circuit. An empty AND group is true, an empty OR group is false. Without a VisibilityElement an element is visible.

`AC7CB0` replaces variables and indices, evaluates the expression and inspects the result tag:

| Result | Condition |
| --- | --- |
| Tag 4, text | Compared by `AC7F30` |
| Tag 3, object reference | True. Operator and expected value are not read |
| Tags 0, 1, 2 or anything else | False. Operator and expected value are not read |

This accounts for the reported behavior of bare property expressions such as `[Selection Object Shipyard]`.

### Object results through SessionGameObject

The path walker `124D420` sets the result tag to 3 before resolving the first word. Words are matched by CRC32. When the path ends at an object, resolvers leave the tag as it is; a missing property gives 2, an unknown word 0 and a value 4. The `Selection Object` resolver (`1593490`) passes an existing object on with tag 3.

`MetaObjects SessionGameObject(...)` (`1735330`, name hash `788AEEF4`) writes tag 2 even when it finds the object, then calls the object's resolver. A path that ends there or at a property (`Walking`, resolvers `16BBB80` and `1553140`) therefore keeps tag 2, and the condition is false for every object. A path that ends at a value, such as `Walking BaseSpeedWithUpgrades`, gets tag 4 and is compared normally. All 29 Vanilla infotip conditions that contain SessionGameObject end at a value. The Steam image contains the same hash test followed by writes of 2.

`AC7F30` reads ResultType at `+48`, CompareOperator at `+4C`, and expected Bool/Int/Float at `+50/+54/+58`. Empty text, failed parsing, or an unknown ResultType/operator gives false. Operators are 0 `==`, 1 `!=`, 2 `<`, 3 `<=`, 4 `>=`, 5 `>`, for all three result types. The condition reader `1F6AAC0` supplies defaults true, 0 and 0.0. Expected values are stored as typed literals and never pass through expression evaluation.

ResultType 0 uses the parser `54E20`: `true/True/false/False` or an integer. For an integer it returns `value == 0`, so numeric text is inverted. Vanilla data gives no sign of a deliberate numeric use: apart from the ambiguous list accessor `AT(...)`, no final expression word occurs both with ResultType 0 and with a numeric ResultType. ResultType 1 uses a base-10 prefix parser (`AE0790`), so `1.5` reads as 1. ResultType 2 uses the float parser `7E6F10`.

## Rendering

The renderer constructor is `253E430`; its vtable slot 1 is `AC7CB0`. The dispatcher `2471770` checks each element's visibility, then switches on its type. Properties were identified through the registered names in each UI class.

| Type | Reader fields beyond visibility/children | UI class or action |
| --- | --- | --- |
| 1 | Icon, Text, Value, BackgroundType | `CInfoTip_HeadlineBehaviourObject` |
| 2 | Icon, Text, SubText, BackgroundType | `CInfoTip_IconHeadlinesBehaviourObject` |
| 3 | Text, Value, WarningType, BackgroundType | `CInfoTip_BodyTextBehaviourObject` |
| 4 | Icon, Text, Value, WarningType, BackgroundType | `CInfoTip_IconTextBehaviourObject` |
| 5 | Text, BackgroundType | `CInfoTip_SublineBehaviourObject` |
| 6 | Text | `CInfoTip_Separator` |
| 7 | Source | Repeats its children Source times |
| 8 | ShowDelayed | Group |
| 9 | Text | `CInfoTip_ToolTipBehaviourObject` |
| 10 | Source, Columns | `CInfoTip_IconTextGridObject`; accepts type 11 children only |
| 11 | Icon, Text, WarningType | Grid cell; ignored outside type 10 |
| 12 | none | `CInfoTip_TabListObject` in the console UI, otherwise a group |
| 13 | IconGUID | Tab; content group |
| 14 | Text, BackgroundType | `CInfoTip_ShortcutBehaviourObject` |
| 15 | Text | `CInfoTip_SeparatorCenter` |
| 16 | Icon, CategoryIcon, Headline, Subline, ColorValue, ColorText | `CInfoTip_IconHeadlineslargeBehaviourObject`; an alternative branch uses `CInfoTip_Headlines_Statistics` |
| 17 | Text, BackgroundType | `CInfoTip_CategorieHeadlineBehaviourObject` |
| 18 | Text, BackgroundType | `CInfoTip_FluffTextBehaviourObject` |
| 19 | TemplateGUID, Variables | Renders a layout from the template map |

Children of display elements are appended after their visible parent. Children of types 11 and 19 are not visited.

- Type 7 (`2474520`) and type 10 (`2473B70`) parse Source as an integer, then add one index level per pass. The outer level is `#index0#`, a nested one `#index1#` (`35B4A0`). The container's own VisibilityElement runs before that level exists.
- Type 10 forwards Columns unchanged to the UI property `27FBBE19`. See the UI templates below for its use.
- Type 12 (`2473F80`) builds tabs when UI mode equals 1. The same comparison selects "Console tutorial components" in `246D620`. With fewer than two visible type 13 children it shows no tab bar.
- Type 8 with ShowDelayed compares the InfoTipManager counter `+40` with `InfoTipBalancing/GroupVisibilityDelay` * 1000 (asset 500671, two seconds in Vanilla). `35B380` adds 100 per tick; its caller was not located, so pause behavior is open. `2738300` and `35B450` reset the counter only when the infotip GUID changes. `2738300` calls the renderer again on each pass. Moving directly between two objects that use the same layout therefore keeps the elapsed time. The authoring schema (`properties-toolone.xml`, InfoTipBalancing) describes the option; no Vanilla layout sets it.
- Type 19 (`24747C0`) evaluates its Variables and searches only the template map.

`2474970` uses nonempty Text before TextGUID. Direct Text substitutes variables before evaluating the expression, so placeholders inside text returned by `[AssetData(...) Text]` are not substituted. TextGUID fetches the localized text first, then substitutes and evaluates it. Icons use IconText before IconGUID (`2474AC0`).

Enum names come from registrations at `425CED0` through `425D8D0`: WarningType 0 None, 1 Warning, 2 Error; text Style 0 Default, 1 Highlight, 2 Timer; icon Style and BackgroundType 0 Default, 1 Highlight. ColorValue is a signed ARGB integer whose low 24 bits supply RGB. Nonempty ColorText takes precedence.

`ValueAssetMap/ValidFrom` is a Float in the schema. Binary32 represents every integer only up to 16,777,216, which explains rounded larger values. The loader `211EEC0` stores `{float ValidFrom, uint32 Asset}` per entry. `AssetForValue(map, value)` in `124D420` parses its second argument with `FE89C0`, also to float32, and `F8FB00` walks the entries in file order until the next ValidFrom is larger. Exact larger integers therefore need a change to both the stored key and the parsed argument. `F8FB00` has further callers outside this expression.

## UI templates

UI class properties have fixed IDs registered next to their names. A property has an effect only if a Phoenix template binds its ID. All 8,446 generated UI files (highest archive version) were searched for these IDs. The PC container is `742d65c8-c423-416d-a4cb-1076f0bf5022`; the console containers are `7cd160d6-a889-43a5-aab0-cae390fb59ef` and `914c7f01-5486-4d33-bc92-3a3c398c9dd4`.

| Property | PC template | Console templates |
| --- | --- | --- |
| Type 10 Columns | Not bound. The grid instance stores Columns `331E7ED6` = 2 and cell size `39BFC470` = 105 x 28 | Bound to `-ColumnsData`; `7cd160d6` can switch to automatic columns |
| Type 1 Value | Not bound | Bound in `7cd160d6` only |
| Text Style | Not bound for any type | Type 4 Value: Timer. Type 1 Value: Highlight |
| Icon Style | Not bound | Type 4: Highlight |
| BackgroundType | Not bound for any type | Types 1 and 4: Highlight |
| Type 3, 4, 11 WarningType | Bound | Bound |

WarningType on PC, from the enum bindings of `0c3171b1` (type 4) and `556fc797` (type 3): Warning shows only `main/icons/icon_warning_2.png`. Error shows `fpp/icons/icon_warning.png` and the warning background. Grid cells (`d833ad0a`) contain the same two icons.

## Second build and limits

In the retained Steam image (`c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7`) masked instruction matches locate the comparison `ACB8D0`, boolean parser `54E20`, group evaluator `1F6FD50`, factory `1F68A90` and dispatcher `2475120`. Factory, comparison and dispatcher jump tables have identical relative targets.

The tick `35E670` also exists there. UI templates were read from the Ubisoft archives only. This audit contains no game test. The look of Warning, delayed groups and inverted numeric booleans are open. A [later test](ui-extensions-20261230.md#in-game-test) covers conditions, ValidFrom and Columns with a native module.
