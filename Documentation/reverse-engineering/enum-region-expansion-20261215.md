# Region expansion: a second fixed owner and eight-bit flag contracts

This audit follows the [Region capacity](enum-region-capacity-20261215.md) and [state-chain](enum-region-statechains-20261215.md) dossiers. It adds the full selected HappinessFeature regional owner lifecycle and the Building.AssociatedRegions flag reader. Neither spare bits in a DWORD nor variable-length rows inside a region allocate another native Region slot.

## Exact inputs and scope

All addresses are RVAs in the freshly hashed Ubisoft image `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version `21.35902.2.34203`. Binary Ninja Free 6.0.10905 supplied complete selected Pseudo C and MLIL SSA. Capstone independently decoded original PE spans and direct tailcall targets. The [compact receipt](../reference/enum-region-expansion-20261215.json) retains byte/export hashes, split-function joins, source XML hashes, all55 schema bindings and their explicit coverage status. Raw artifacts stay in `ModDrafts/Enum-Expansion-20261215/out/regions/`; local input paths use [setup](../setup.md).

Only documentation was changed. No game, native body, save, multiplayer scene, mod, implementation or host configuration was executed or changed. No Steam mapping or universal extension acceptance is supplied. “Additional Mod4” below means the requested additional entry beyond the existing native ordinals0..7; this audit assigns no new XML Id, GUID or release policy.

## Fresh bounded schema inventory

The supplied properties-toolone.xml contains **55 direct DataSet=Region bindings:37 Array,10 Flags,8 Choice**. Their paths were freshly traversed and compared with the [existing full enum inventory](../reference/enum-category-inventory-20261215.json); all55 paths match. This counts authoring-schema bindings, not55 proved native arrays or all runtime consumers. The receipt includes every path, type and native-audit status.

| Schema group | Current native coverage and remaining work |
| --- | --- |
| HappinessFeature/AttractivenessConfig/Region | This pass closes owner allocation, construction/defaults, copy/clone, XML region reader, destruction and actual guarded simulation consumer. |
| Building/AssociatedRegions | This pass closes physical DWORD storage, compiled name conversion, reset/preserve behavior, eight-position guard and failure path. Its actual gameplay mask readers remain open. |
| TourismFeature/RegionSpecialistPools | Earlier dossier closes eight inline vectors and live specialist-pool indexing. |
| Region/RegionID, MapTemplate/TemplateRegion | Earlier name/storage and session-source precedence evidence applies. No universal field-reader extension follows. |
| Remaining35 Array bindings | Unreviewed native owners: include map-generation counts, harbor props, workforce transfer, UI/colors/menu/filter arrays, replacements/reward pools, AI/economy/defense/ornament configuration, incidents/festivals and others listed in the receipt. Schema Array does not prove dynamic capacity. |
| Remaining9 Flags bindings | AnimalBase, RandomIsland, ResourceSetCondition, NewspaperBalancing, ObjectPool, ConstructionAI limits, ThirdParty, EconomyFeature7 exclusions and Product. Storage widths and consumers remain unreviewed. |
| Remaining6 Choice bindings | MapGeneratorInput, Kontor-scene filter, two ConstructionAI fields, PopulationGroup7 and Product/ProductionRegions. Actual storage, codecs and downstream validity remain separate audit fronts. |

## HappinessFeature has eight inline rows ending exactly at its object boundary

Property getter **20106E0** selects native property ID **19E**. The property's regional owner begins at **property+40**. It contains **eight rows of stride28**, occupying **[+40,+180)**; the whole selected object allocation is **0x180 bytes (384 decimal)**.

| Boundary | Confirmed original contract |
| --- | --- |
| Constructor `2266BF0` | Construct eight rows at `+40`, element size28, through `43D284C`; reset regional values through `2266610`. Five HappinessState scalar entries at `+10` are a different array. |
| Clone `22671F0` | Allocate0x180 bytes, call the constructor, copy the earlier scalar fields and exactly eight region rows with deep copies of each CitySizes vector. |
| Reset `2266610 -> 7663310` | Iterate eight rows, applying the single default row, vector copy and factor. The original unconditional jump is checked. |
| Regional copy `2266670 -> 7665670` | Iterate eight rows, stride28, copying the enabled byte, CitySizes vector and factor. |
| Inherited property copy `2266D40` | Its selected inherited-source path reaches that regional copy with destination/source property+40. The no-source branch must not be generalized into an unconditional full regional reset. |
| XML property reader `2266E10` | Copy inherited/default regional state, then delegate AttractivenessConfig to `2266470 -> 76614C0`. |
| Destructor `2266CE0` | Destroy eight regional rows at+40 with stride28; separately destroy five state scalars. |
| Deleting destructor `2266CA0` | Call the destructor and, when deletion flag bit0 is set, free exactly0x180 bytes. |

Thus an additional native ordinal8 would select row **property+180**, immediately beyond this allocation. This is a different physical failure boundary from TourismFeature's ordinal8 aliasing notification fields. Raising a loop count alone would leave allocation, clone, reset/copy, default state and destruction inconsistent.

The global default regional array returned by **22668C0** is also fixed at eight rows, base **6424DF0**, stride28. Its once-initialization constructs eight elements, copies the single default row from `22663A0` into all eight, and registers cleanup. `22663A0` returns the separate zero-initialized row at **6424DB8**. An expanded per-asset owner would still have this separate eight-row inherited/default source to audit.

## Nested vectors expand city-size data, not the Region dimension

Each40-byte region row has this verified layout:

| Row-relative field | Meaning |
| --- | --- |
| `+0` BYTE | FeatureEnabled. |
| `+8/+10/+18` | CitySizes vector begin/end/capacity pointers. |
| `+20` FLOAT32 | HappinessPerAttractivenessLevelDif. |

`76614C0` takes the region-array base, XML context and inherited/default array base. If Region exists, it loops ordinal0..7, resolves each name from table5199830, copies the row's inherited/default fields, and invokes **2265E50** for a present region child. Names beyond the eight compiled entries are not iterated by this reader. The reader's reconstructed unrelated global-XOR side effect is not assigned a gameplay meaning or promoted into whole-function safety.

`2265E50` reads FeatureEnabled and CitySizes, and finally the factor. A present CitySizes value resets the vector end to begin before reading; it then accepts Item/Item-space elements, chooses a checked inherited row or a default element, appends **12 bytes** and invokes **2265B90**. That element reader writes Population GUID32 at+0, Amount32 at+4 and RequiredAttractivenessLevel enum16 at+8 using the separate22-name attractiveness table52BD9E0. The generic deep-copy helper **22EF3C0** also copies/reallocates these12-byte records. The row destructor **1CFDCB0** tailcalls the vector destructor with row+8.

This establishes both dimensions: **8 fixed Region rows**, each with its own variable CitySizes list. Adding more city thresholds inside an existing region cannot produce another region row.

## The actual happiness consumer rejects an additional ordinal

Freshly rechecked **AB3F50** resolves HappinessBalancing asset141576, getter20106E0, and the Session's Region asset property. On a resolved Region property it loads WORD+18 and requires unsigned **<=7** before selecting the regional row. Missing Region property uses local region1. Enabled byte, vector and factor loads match the owner/reader offsets above.

The formula and area/residence persistence remain in the [hotel audit](vanilla-tourism-spawn-20261214.md). The relevant extension conclusion here is narrower: even a correctly expanded owner and reader would still encounter this actual consumer's own eight-region gate. A ninth ordinal does not automatically use the eighth row or default to Moderate on this resolved-property branch; it exits before the inspected formula writes. This is not a new reproduction of the reported hotel bug.

## Building.AssociatedRegions has a32-bit word and an eight-position contract

The complete Building XML reader **20775A0** was collected in two contiguous pages covering all1522 C lines. Original instructions independently establish its selected AssociatedRegions block **20785B1..2078723**, plus failure edge2078FB3.

The field is **DWORD at Building property+70**. Its native reader behaves as follows:

1. If AssociatedRegions is absent, skip this parsing/reset block and preserve the property's current/inherited field.
2. If present, read its token text and set the DWORD+70 to zero before iterating tokens.
3. Convert each token through compiled Region converter **213A950**, with fallbackFFFF. Sign-extend the returned WORD at **2078663**. FFFF becomes-1 and is skipped.
4. For other values, require unsigned64 position **<8** at `207866C/2078670`. An out-of-range value goes to `2078FB3`, which calls **22FDB0** and then traps. The helper is explicitly nonreturning and reports **invalid bitset position**.
5. For a valid position compute DWORD index `position>>5`, bit `position&1F`, and OR `1<<bit` into property+70. With the preceding limit only the first DWORD and bits0..7 are used.

This gives two distinct obstacles for an added name. With the original eight-name converter an unknown Mod4 token becomesFFFF and is ignored; because a present attribute already reset the mask, that can leave zero. If a widened converter returned ordinal8 while this reader were unchanged, the explicit eight-position failure path would be reached **before setting bit8**. The DWORD's physically unused bits8..31 do not remove that guard. No failing mod or native body was executed to demonstrate these conditional consequences.

A bounded discovery pass inspected indexed direct callers of the Building-property getter for nearby direct accesses to displacement70; it did not close a gameplay mask reader. That search is not a full alias/consumer census, and its absence of a match is not evidence that the field is unused. UI, placement, AI and persistence readers of this mask retain open status.

## Additional Mod4: concrete audit worklist

| Layer | Proved change-sensitive boundary | Remaining acceptance contract |
| --- | --- | --- |
| Vocabulary and identity | Eight-name table/converters, Region property and MapTemplate parsing already pinned. Native ordinal differs from authored XML Id. | A consistent new name/ordinal mapping and all relevant reader/codec users. No identifier is assigned here. |
| Happiness owner | Allocation/free0x180; array+40,8×0x28; constructor/default/copy/clone/reset/destructor and XML8-loop. | Every owner/default and caller must agree on capacity; inherited sources and cleanup cannot retain eight. |
| Happiness simulation | AB3F50 own resolved-Region<=7 gate. | Correct new row content, formula/persistence interaction and consumers after the gate. |
| Building flags | DWORD+70 but logical positions0..7, present-field reset and nonreturning>=8 check. | All readers, masks, defaults, copy and save contracts; extending physical bits alone is insufficient. |
| Tourism | Separate8×18 inline owner and unchecked consumer, documented earlier. | Its independent lifecycle/layout and live pool-selector invariants. |
| Session/settings/archive | Separate SessionID1..63, Region GUID identity and numeric/named representations documented earlier. | Full save migration and every loaded-state/version/MP edge remain open. |
| Remaining schema owners |55-path receipt explicitly distinguishes closed selected contracts from unreviewed owners. | Native layouts, fixed matrices, flags and consumers for each unreviewed UI/AI/content binding. |

These are concrete static dependencies for subsequent work, not an implementation plan that certifies a new enum value or requires changes to every unreviewed field. No additional fixed Region matrix, complete UI/AI consumer census or live extra-Region scenario was closed in this pass.
