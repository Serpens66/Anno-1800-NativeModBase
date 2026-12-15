# Enum names, IDs, ordinals and fixed native codecs

This audit addresses adding entries to an existing datasets.xml category while reusing existing game logic. It separates XML definitions, asset parsing, runtime representation, save compatibility and consumers. It extends the [hotel enum reader](vanilla-hotel-index-lifecycle-20261215.md) and [Projectile type dispatch](projectile-trajectory-20261215.md), adding independent converter/parser sites and count-sentinel behavior. No game/mod code, enum table or dataset was modified.

## Exact inputs and limits

The Ubisoft executable was freshly hashed as `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`. datasets.xml was freshly hashed as `814e866f3bd38b271e0aa4fa91a1080e9e64121d54431d98c74d916739c30a48`. All RVAs below belong to that executable. Binary Ninja Free6.0.10905 supplied selected complete Pseudo C; original PE bytes were independently decoded with Capstone. The [receipt](../reference/enum-codecs-20261215.json) retains tables, source joins, exports/pages and instruction evidence.

Raw evidence is local under `ModDrafts/Enum-Extension-20261215/out/codecs/`; [configuration](../setup.md) resolves supplied inputs. No original-code execution, runtime dataset mutation, save roundtrip, Steam equivalence, game or multiplayer test was performed. These two examples do not classify every enum category in the game. Existing pinned chapters/receipts remain exact.

## Three different numbers, plus a sentinel

| Quantity | AttractivenessLevel example | ProjectileType example | Role |
| --- | --- | --- | --- |
| DataSet family Id |1873 |276 | Identifies the category in datasets.xml. It is not the selected field's stored level/movement type. |
| Item Id |0..21 |0..4 | Per-entry ID in this supplied dataset. |
| Native ordinal |0..21 |0..4 | Position selected by fixed native name converters; stored in a WORD in the inspected fields. |
| Native count sentinel |22, explicitly printed as **count** | Parser stops after5 | A bound/special value, not an additional existing behavior. |

For the supplied two examples, item IDs happen to equal native ordinals. That equality must not collapse their roles. Attractiveness serialization uses a separate **ordinal-to-ID WORD table** `5101990`, while string conversion uses pointer table `52BD9E0`. Both currently contain22 entries. Projectile asset parsing uses a different five-name table `52C13F8`. The receipt compares all names/IDs to current datasets.xml; this is a source-to-binary join, not a demonstration that runtime XML edits rebuild the tables.

The inspected asset parsers load names from compiled PE tables and compare against constants22 or5. They do not query datasets.xml or its family ID to determine the length in these bodies. This finding does not prove that no other subsystem ever reads datasets.xml; it establishes that adding a definition there alone does not extend these specific native conversion loops.

## XML enum parsing is field-specific, with repeated bounds

The enum field readers first read a string through the common XML reader `77B40`, then compare against their particular compiled name table. The usual selected result is a native ordinal, not the XML Item Id obtained through a dynamic category lookup.

Newly verified separate AttractivenessLevel field readers are:

| Parser RVA | Field(s) surrounding the enum | Destination and terminal count |
| --- | --- | --- |
| `2071290` | AttractivenessThreshold, then Notification | enum WORD`+0`; loop22. |
| `20FE680` | CityLevel, then Pool | enum WORD`+0`; loop22. |
| `2264C90` | Policy, AttractivenessThreshold, Description | enum WORD`+4`; loop22. |
| `2265B90` | Population, Amount, RequiredAttractivenessLevel | enum WORD`+8`; loop22. |
| `231AE80` | AttractivenessThreshold, then EffectContainer | enum WORD`+0`; loop22. |

All five use `52BD9E0`, but each contains its **own** stopping comparison against`16` hex. Extending one shared name table does not automatically extend all these loops. The fields also have distinct enclosing layouts; replacing all matching WORDs or assuming one global enum parser is not justified.

For these selected parsers, a recognized name replaces the enum with its matched ordinal. Exact special string **[NONE]** writes`FFFF`. An unknown name exhausts the existing names and leaves the previous/default field value in place. A string of digits does not receive a demonstrated numeric-to-enum fallback in these XML paths. A mod adding an unknown name can therefore retain an old/default value rather than receive a new ordinal or a conspicuous parser error.

Projectile parser **`233D040`** follows the same essential name-loop pattern with its own count5. It writes WORD`+10`, then reads ShotHeight/ShotAngle/ProjectileSpeed floats independently. A new label added only to datasets.xml has no match in its compiled five-name table; a numeric XML string is not a supported bypass established here. Asset parsing must be distinguished from save compatibility readers below.

## Generic string conversion and the count value

Attractiveness **`212F0D0(string*, defaultWORD)`** recognizes exact special `[NONE]` as`FFFF`, otherwise compares against22 names and returns the matching ordinal. With no recognized name it returns the supplied default. It does not derive its count from the XML category.

The inverse **`212F180(outString*, enumWORD)`** performs four distinct cases, confirmed against original instructions:

1. Unsigned WORD0..21 selects its name from`52BD9E0`.
2. `FFFF` produces **invalid**.
3. WORD22 produces **count**.
4. Other values produce **unknown(%i)** with the numeric value.

Thus simply appending an entry with ordinal22 collides with an already meaningful sentinel in the existing converter. The counter, valid upper bound and sentinel must remain consistent. An appended item name and a valid printable/runtime enum value are separate requirements. Preserving old ordinal identities is especially important when data is already stored or indexed by them.

## Save enum codecs are not the XML enum parser

The hotel required-level owner uses **`AF1780`**, whose selected compatibility tree is documented in the earlier hotel audit. The relevant representations are:

| Path | Native operation | Extension implication |
| --- | --- | --- |
| `AB1700`, ID path | Read two-byte **id**; search all22 WORD IDs at`5101990`; write the matching ordinal or default. Write maps a valid ordinal through that same table. | A new name alone supplies neither a new saved ID mapping nor an extended search bound. |
| `AB0DD0 -> 212F0D0`, name path | Read the enum string representation **AttractivenessLevel**, then use the fixed22-name converter. | Old/new string converters must agree on valid names and fallback behavior. |
| `2327E0 -> 99720`, numeric compatibility path | Read four-byte **value**, then store its low WORD; no0..21 range check in this particular route. | Acceptance of a number is not proof that consumers or other save representations support it. |

`AF1780` tries nested/current-container alternatives and defaults`FFFF`. Its numeric compatibility route is not permission to insert arbitrary numeric strings into the asset XML field reader. Conversely the presence of that fallback prevents claiming that every restored enum necessarily passed through the22-ID validation.

The current ID table is0..21. The reviewed write route rejects ordinals outside its known bound instead of synthesizing IDs from a modified dataset. Expanding IDs/search bounds, preserving existing stored IDs, adding new ordinals and validating consumers are different pieces of a possible native extension. No such extension was implemented or save-tested here.

## Consumers can impose independent limits

Attractivity recomputation **`783760`** uses fixed threshold indexing at balancing record`+10 +4*ordinal` and a separate loop limit22. It computes a highest-reached level and feeds the known WORD state. This is ordinal-indexed parameter logic; adding additional thresholds could reuse its general algorithm in principle, but the inspected bound and storage contract must first support the added entry. Name parsing and save codecs alone do not accomplish that. The exact allocation/relocation of an expanded balancing record and every UI/consumer bound remain separate required audits.

Projectile update **`D89B10`** has explicit movement branches for0/1/2/3/4. The verified table names are HomingStraight, HomingArc, HomingMissle, Arc and ArcStaticRotation. Its default surrounding state initializes the candidate output to the present position and the completion indication to false; an unrecognized type does not fall back automatically to Arc. Even if a parser were changed to store ordinal5, there is no existing ordinal5 movement branch in this body.

An additional projectile **asset** using an existing type and different parameters can already reuse that type's movement algorithm. An additional enum **ordinal** requires an explicit relationship to a supported branch (or new behavior). Mapping a new label to an existing ordinal would be an alias, not a distinct newly supported ordinal; its save and inverse-name semantics would need a defined canonical choice. No alias mechanism has been found for these categories in editable datasets.xml alone.

## What “more entries without new logic” actually requires

For a parameter-driven enum category, the algorithm may be reusable while the infrastructure is still fixed. A feature-specific extension must establish: name-to-value and value-to-name mapping; count/sentinel handling; per-ordinal table storage and default initialization; each consumer's bounds/indexing; persistence IDs and fallback behavior; and compatibility when a save meets an installation with fewer entries. This audit establishes concrete examples of several independent limits, not a safe global patch list.

For a behavior selector such as ProjectileType, appending an ordinal cannot create another implementation by itself. Reusing an existing branch can avoid a new movement algorithm, but still needs an explicit supported mapping and consistent conversion/persistence. Changing a label or adding assets that reference existing values is a different, smaller operation than adding distinct category entries.

The practical baseline distinction is therefore **data variation inside existing enum values**, **new parameter slots supported through all fixed infrastructure**, and **new values requiring behavior dispatch**. A WORD has spare numeric capacity, but that capacity alone does not make the game dynamically extensible. No blanket “all enums are hardcoded” or “datasets.xml defines everything at runtime” conclusion follows from this bounded audit.
