# Hotel restore, refresh failures and a concrete quest-spawn choice

This documentation-only continuation narrows the open restore and stale-value boundaries in the [hotel/spawn audit](vanilla-tourism-spawn-20261214.md). It distinguishes the outer named `AreaHappinessManager` from its separately allocated calculation object, follows actual load and owner-change methods, and closes additional prerequisites for replacing a restored value. It also classifies the exact quest object101581 used by the earlier water-Kontor example. No mod, host, INI, game, save or native policy was changed.

## Inputs and proof boundary

All native addresses and new semantics here are **Ubisoft-only**, executable SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, freshly hashed in this pass. The [receipt](../reference/vanilla-hotel-restore-20261214.json) pins current five-file XML inputs, nineteen selected instruction spans, vtable/name-table bytes,24 complete fresh Binary Ninja Pseudo C exports and three previously exported exact-image bodies re-read for the quest path. Capstone independently decoded6,081 instructions across the selected spans. The Residence span's undecoded16-byte tail is recorded; jump-table bytes are not silently treated as proved execution.

Binary Ninja Free6.0.10905 native MCP and pefile/Capstone supplied the read-only evidence. Raw requests, exports and checks are local-only under `ModDrafts/Vanilla-State-Chains-20261214/out/hotel/`; earlier raw exports retain their original location and identity. Two failed function queries and three manually chosen mid-instruction slices are explicitly excluded. Entry-based decoding replaces those slices. No Binary Ninja annotations or database were saved, and no original game body, game/save, build or MP scenario was executed.

## Two Happiness bases, not one object

| Storage base | Native identity and state |
| --- | --- |
| Outer owner | Constructor `796570` stores name `AreaHappinessManager`, native manager index`14` hex and vtable`50D3D70`. Its QWORD `+40` owns a **pointer** to the inner calculation object; the constructor sets it null. Its deleting destructor `7965D0` destroys that inner object when present. |
| Inner calculation object | Constructor `AB1AE0` installs vtable`5101928`; allocated size`108` hex. It stores participant WORD `+8`, area WORD `+A`, attractiveness float `+54`, required-level WORD `+58` and retained city-size signed32 index `+A4`. These are the bases used in the earlier formula. |
| Attractivity owner | Separate named `AreaAttractivityManager`, constructor `782130`, native manager index`17` hex. Here `+40` is an enabled **byte**, `+44` is total DWORD, `+1EC` derived level WORD and `+1EE` dirty byte. It is not the outer owner's `+40` pointer. |

The static pointer at `50D3E18` selects outer archive method `796640`; `50D3EF0` selects outer owner-change method `796710`. The inner vtable `+10` selects serializer `AB1CC0`, while `+18` selects tick `AB2690`. These distinct slots matter when reasoning about loading versus ticking.

## Actual HappinessData restoration and owner replacement

Outer archive method **`796640(outer*, archive*, context*)`** first resolves current session/region configuration. Its normal codec branch is skipped when the checked region field `+18` equals3. With the archive read-direction byte `+40` set, it checks for the named **HappinessData** container. Only when that container exists does it allocate `0x108`, call `AB1AE0`, install the new inner pointer at outer `+40` and call `7D2030`.

`7D2030(archive*, context*, inner*)` returns for a null inner pointer. It opens or locates HappinessData according to archive direction, invokes **inner virtual `+10`**, then closes/restores the archive cursor. With vtable`5101928`, that target is `AB1CC0`. On write, the outer method only serializes an existing inner object. A missing read container does not take this allocation/codec path. A hypothetical reused outer object with existing state must be qualified separately; missing data is not an implicit reinitialization of every live field.

The inner constructor sets city-size index to`-1`, required level to`FFFF`, and clears the QWORD covering float `+54`. The serializer then reads the saved float, enum and index, using their independent field codecs. The index's normal tail call is to scalar codec `99720`, with default`-1`; this owner method does not validate it against the current CitySizes length.

**Do not read a serializer-to-tick edge from the old Pseudo C tail.** The reconstructed `AB1CC0` export falls through an invalid-parameter/noreturn diagnostic into the next named function in one inferred path. Original instructions show the ordinary tail transfer to `99720`; `AB2690` is the separately selected tick slot. The decompiler tail is not evidence that loading HappinessData immediately recomputes happiness.

Outer owner-change method **`796710(outer*, unused-context, participantWORD)`** is separately gated by resolved region configuration byte `+12A9`. On the admitted path it destroys the old inner calculator through deleting virtual slot0, clears outer `+40`, and allocates a fresh calculator only if the new participant differs from`FFFF`. It calls inner virtual `+8`, concretely **`AB1C90`**, with the new participant in DX and area ID from outer `+30`'s WORD `+8` in R8W.

`AB1C90` stores those two WORDs, calls `AB2800` with XMM1 zero, then tailcalls `AB2880` with integer100. Those two small addresses are thunks to actual bodies `69F5F80` and `69F73B0`. The first initializes the separate pollution float at inner `+50` using HappinessBalancing fields; the second computes a working-condition cap/value at `+A0`. Neither body writes attractiveness `+54`, required level`+58` or city-size index`+A4`. Fresh owner assignment therefore initializes other categories but is not itself the attractiveness writer.

The broader world-creation/restore pipeline selecting these virtual methods, and its exact order relative to first UI access, remain unclosed. The concrete owner paths prevent treating every owner transfer as retention of the old city's requirement, but do not establish that every load path runs an owner transfer.

## Why a restored contribution is not guaranteed to be replaced immediately

The modulo3 area tick calls `AB2F20`, then **`AB3F50`**, then **`AB39D0`**, without testing the formula writer's return between the latter two calls. The successful writer replaces required WORD `+58` and attractiveness float `+54`. A disabled balancing row explicitly stores zero. Other exits—including missing balancing/property, missing world, out-of-range resolved region, or absent context/Attractivity/population objects—can return without replacing `+54`.

`AB39D0` independently resolves its prerequisites, calls the inner attractiveness getter through vtable `+38`, constructs population summaries and updates registered residences. Consequently **a failed formula refresh does not suppress the later copy stage merely because its return indicated no work**. A previously restored or stale `+54` can remain the source if the copy stage's own gates succeed. This is a control/dataflow condition, not a demonstration that normal Vanilla load actually reaches a failing combination.

Residence writer `D9FA60` has another distinct gate: it resolves the population asset from Residence DWORD `+20`, then its typed record. On failure it does not enter the branch that resets total float `+AC` or assigns category entries. On success it resets that total, iterates categories0–6 and only updates categories enabled by the record's mask at `+188`. The selected path does **not** first erase the whole persistent category vector at Residence `+B8/+C0/+C8`. Thus an enabled assignment, a readable old category and a recomputed total are different observations. The live population/mask-change lifecycle and cleanup of a formerly enabled category remain unclosed; no ordinary same-mask hotel defect follows from this alone.

The only indexed direct caller of this category writer is the inspected area summary method. Missing direct callers do not prove absence of indirect entry or all lifecycle resets. The existing valid-data formula bound remains **-48..+48** for the unmodified Moderate balancing and valid current/required levels. None of the newly observed stale-value gates generates ±90000 from valid ordinary inputs. They explain where a bad prior value could survive, which is different from identifying its first producer.

## Attractivity initialization, dirty state and retry limits

Attractivity constructor `782130` sets both derived level `+1EC` and dirty byte `+1EE` to zero. Initializer **`782320`** has separate balancing/region/context checks; its region-disabled branches clear enabled byte`+40`. With an enabled owner and a nonzero computed base-nature contribution, it adds that contribution to total DWORD `+44` and category DWORD `+64`, then sets dirty`+1EE=1`. This positive path is an explicit producer for first recomputation; the constructor's zero dirty byte alone does not prove a stale level after every load.

Delta writer **`7830E0(Attractivity*, signed32 delta, categoryWORD)`** returns immediately when disabled or delta is zero. Otherwise it updates the selected category when in range, updates total`+44` and marks dirty`+1EE=1`, along with its other object/event effects. The serializer also marks dirty on its inspected banner/legacy-state branches, as recorded in the earlier audit.

Attractivity tick `782630` checks enablement, owner and participant/context prerequisites before reaching the dirty test and calling **`783760`**. That recomputation routine clears dirty at its **entry**, before balancing, owner, participant and threshold lookup gates. A rejected prerequisite can therefore consume this dirty indication while leaving a previous derived level. No automatic retry is proved solely by seeing dirty set earlier; later initialization/delta events may set it again. The successful level calculation remains bounded0..21 and feeds the same level-difference formula.

The cross-manager schedule is still important: the area tick can read a level before the Attractivity tick has replaced it, and each has its own admission gates. This audit does not establish a total order for the first load frame or UI read, nor a permanent failure in ordinary Vanilla. A bounded wrong level alone also cannot produce the reported extreme value while the required level and factor remain valid.

## Quest12: asset101581 selects a specific automatic area path

The earlier audit left the effective spawned asset's automatic choice open. The complete current asset **101581 ResidentGift01**, template **CollectablePicturePuzzle**, has no BaseAssetGUID ancestor and explicitly sets **Mesh/MeshPlacement=OnTerrain**. Its complete template and owning property set contain no Walking property. It is the configured object for quest114307's inspected picture-puzzle spawn. This is current content evidence, not proof about arbitrary modded quest objects.

The typed native asset getter **`200BAE0`** queries property ID`152` hex. Parser **`22AEBF0`** reads named MeshPlacement into the resulting record's **WORD `+12`**. The checked native name table `52CD420` is:

    0 Default, 1 OnTerrain, 2 OnTerrainPhysics, 3 OnTerrainSlope,
    4 OnWater, 5 OnWaterSlope, 6 IgnoreTerrain

GetPositions' automatic classification block at **`AAB642..AAB73A`** checks the supplied nonzero asset GUID and usable anchor position. It queries Walking through `200D7E0` (property`16F`) and, when there is no nonzero selected Walking field `+20`, checks MeshPlacement. Ordinals0/1/2/3 select the area-oriented classification0; the other branch retains classification1. This closes the data-to-branch join for the examined OnTerrain asset, rather than inventing a universal XML default.

For the empty provider mask and an available area ID, classification0 reaches **`69F43F0(spawner*, areaID)`** and adds the returned provider. This helper searches all seventeen registered provider groups in order and returns the first whose virtual `+8` matches that area ID, or null. The same lookup is used by the explicit ConstructionArea-bit branch when an area ID is already known. Do not equate every helper result with a proved provider class: all seventeen groups are searched, and actual registry population remains a separate contract.

Classification1 instead constructs the distinct provider with vtable`51179C0`; the earlier explicit Water-bit branch constructs that same provider shape. With no available area ID, classification0 also has an island/provider-enumeration alternative. This is **asset-aware automatic selection**, not a rule that empty SpawnAreaType always means Land, Water or no candidates.

The fresh instruction decode of request builder `A32070` confirms R9D receives the supplied spawn asset DWORD before call `A3248D → AAA540`. Asset identity participates in native provider choice in addition to the Kontor anchor and distance. The remaining water-Kontor question is now narrower: which registered area provider is selected, what geometry it accepts within the configured distance3, and how an empty position result is consumed or retried. No native candidate acceptance, successful object creation or universal offshore repair is inferred from this classification.

## Remaining causal evidence

For the hotel report, the first divergent value still needs identification: saved AreaHappiness float/index/requirement, live current-level WORD, the formula writer's admission result, summary copy and Residence category. The unchecked retained index remains a conditional native read, without a demonstrated unchanged-Vanilla producer for an invalid index. Load alone is neither proof of correct recomputation nor proof of a broken save codec.

For the quest report, keep the exact asset, effective property set, provider mask, participant/session/area and anchor fixed when comparing coastline and offshore placement. The new OnTerrain join addresses this concrete example; the later geometric/result/quest transition remains open. This research introduces no fix or new callable scripting contract.
