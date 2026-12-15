# Hotel attractiveness happiness and quest spawn contexts

This documentation-only audit follows reports 8 and 12 from the [bug register](vanilla-bug-research-register.md). It closes the hotel happiness producer, its stored inputs and its separate tooltip sources, and maps selected quest-spawn configuration into the native position generator. It does **not** establish a complete cause for the reported extreme hotel values or a universal water-Kontor repair.

## Inputs and evidence boundary

The installed Ubisoft executable was freshly hashed as `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version `21.35902.2.34203`. All addresses below are RVAs for that exact image. Binary Ninja Free6.0.10905 supplied Pseudo C and selected MLIL SSA. Capstone independently decoded 9,164 instructions across seventeen reviewed spans. Split unwind ranges were joined explicitly for the attractiveness writer; the Residence category jump table was read as data, not promoted as instructions. This pass supplies no new Steam mapping or behavior-equivalence claim.

The [compact receipt](../reference/vanilla-tourism-spawn-20261214.json) retains image/data hashes, byte witnesses, actual table contents, thirty-seven Binary Ninja export records and their pagination bounds. The two large dispatch/position bodies were paged to their reported ends. An export's decompiler signature remains inferred; instructions establish the storage widths and selected call arguments used below. Local raw files are under `ModDrafts/Vanilla-Backlog-Research-20261214/out/tourism-spawn/`; user-supplied paths resolve through [local configuration](../setup.md).

Current `assets.xml`, `templates.xml`, `properties-toolone.xml`, `properties.xml` and `datasets.xml` were freshly hashed. Complete selected assets have no BaseAssetGUID ancestor. This extraction is not independently paired to every storefront archive. No native body, game, save, build, hook or multiplayer scenario was executed, and no mod/host configuration was changed.

## The hotel value is a level difference, not raw island attractiveness

The main tourist-hotel tooltip expression `Selection Object Residence HappinessByAttractivity` and its separate neutral-threshold expression were identified in the [earlier register](vanilla-bug-research-register.md). The new native chain is:

    Island attractiveness total -> bounded attractiveness level
        -> region/population requirement -> area happiness float
        -> per-residence category6 float -> TextSource result -> tooltip

| Boundary | Parameter/storage contract | Confirmed role |
| --- | --- | --- |
| `783760` | Attractivity manager RCX, participant WORD in DX | Recompute level from manager total DWORD `+44` and twenty-two thresholds. |
| `AB3F50` | AreaHappiness receiver RCX | Compute the attractiveness contribution into float32 `+54`; retain required enum16 at `+58` and city-size index32 at `+A4`. |
| `AB2B40` | AreaHappiness receiver RCX, float return XMM0 | Leaf `movss xmm0,[rcx+54]; ret`; vtable `5101928+38` selects it. |
| `AB39D0` | AreaHappiness receiver RCX | Build per-population eight-float summaries, then update each registered residence. |
| `D9FA60` | Residence pointer RCX, summary pointer RDX | For category6, copy summary float `+1C` into the residence category entry. |
| `D9DD00` | Residence pointer RCX, category WORD in DX | Look up one stored category in the sorted eight-byte entry vector; return float32 or zero. |
| `1B71CD0`, alias CRC `78E2DCB3` | Selected Residence TextSource receiver; zero expression arguments | `HappinessByAttractivity` calls `D9DD00(receiver,6)` and formats the float result. |

The Lua getter wrapper `1B71410` reaches expression helper `1B7B540`. That helper evaluates the named TextSource and parses a numeric result; it is not the native simulation formula. Calling the wrapper alone did not reveal the producer. The dynamic dispatcher now joins the name to the real category reader. Category ordinal6 matches the native jump table and the inspected `HappinessCategory` dataset; that join is verified rather than assumed from a printed ID.

Hotel asset `601445`, template `ResidenceBuilding7_Hotel`, directly sets `Residence7/PopulationLevel7=601379`. Population asset `601379 Tourists` enables `Needs;War;Newspaper;Hotspots;Attractiveness`. The category writer checks the effective population-level category mask before assigning entries. Thus the examined formula reaches this hotel's attractiveness contribution; it is not merely an unrelated ordinary-residence formula.

## Formula and requirement state

`AB3F50` resolves `HappinessBalancing` asset `141576`, its HappinessFeature record, and the current session's region. A missing region asset falls back to native region1; an out-of-range resolved region exits. The inspected region rows have stride `0x28`: enabled byte at relative `+40`, CitySizes begin/end at `+48/+50`, and factor float at `+60` relative to the enclosing feature plus the selected region stride. These offsets are **feature-relative**, not fields on the AreaHappiness manager.

For an enabled row, successful context/component lookups produce:

    current = signed16(AttractivityManager[+1EC])
    required = selected CitySizes record's enum16
    happiness = float32(current - signed16(required)) * regionFactor
    AreaHappiness[+58] = required
    AreaHappiness[+54] = happiness

The code loads WORDs with MOVZX, then explicitly sign-extends each WORD at `AB412D/AB413C` before the integer subtraction and float conversion. The selected factor is multiplied at `AB4153` and stored at `AB415A`. There is no final clamp in this writer. A disabled feature row explicitly stores zero. Missing prerequisites on other exits can leave the prior stored contribution unchanged; a failed refresh is not an unconditional reset.

The `CitySizes` records are twelve bytes: population GUID32 `+0`, minimum amount32 `+4`, required level16 `+8`, padding. The loop queries population counts through the area population manager's virtual `+198` and compares count against the configured amount. A passing row updates the retained index and requirement. The scan starts at the retained index, clamped to at least zero, and walks forward; it does not restart before that index when population decreases. This is a retained progression input, not a pure formula of the island's current total population.

The actual Vanilla `Moderate` row in asset141576 enables the feature, has factor **3**, and twelve requirements from Ordinary through Beautiful, native ordinals **5..16**. Its population rows are: first Farmer row omits Amount, then Farmer150; Worker150/750; Artisan500/1500; Engineer500/3000; Investor1750/5000/10000/25000. The exact PopulationLevel GUIDs and full owning record are retained in the local XML evidence. Other region rows are not silently treated as Moderate. Modded effective balancing can change these inputs.

The constructor `AB1AE0` sets `citySizeIndex=-1`, required level to `FFFF`, and clears the float storage covering `+54`. In the writer, index `-1` initially selects the current island level as the requirement before scanning rows. If no row qualifies, the resulting contribution can be zero. A previous valid index selects its own requirement before higher rows are considered.

## Current island level and the ordinary numeric range

The Attractivity manager constructor `782130` initializes derived level WORD `+1EC` to zero. On the inspected successful recomputation route, `783760` reads signed island attractiveness total DWORD `+44` and walks the twenty-two threshold entries from `AttractivenessBalancing` asset `142879`. It chooses the highest reached index, bounded to **0..21**; missing balancing produces local level0. The record's own `CurCityStatus` DWORD `+1E8` is a separate field. Do not substitute it for the derived WORD merely because both are named as city state in diagnostic output.

The selected normal formula therefore gives **-48..+48** for the inspected unmodified Moderate configuration and valid requirement/level state. `3 * (21-5)=48`; `3 * (0-16)=-48`. A larger positive raw island attractiveness only reaches a higher bounded level. It does not by itself yield ninety thousand happiness. This arithmetic bounds the identified path; it is not an observed reproduction, a proof that every reader clamps output, or a claim that arbitrary modded factors remain in that range.

The extreme report now has concrete inputs to distinguish: the stored AreaHappiness float, the actual current/required WORDs, the retained index, effective region/factor/table, and the Residence category copy. A visual formatter alone cannot determine which of these first becomes invalid.

## Save/load: persisted source versus recomputed category

| Owner | Serializer | Stored fields relevant here |
| --- | --- | --- |
| AreaHappiness | `AB1CC0` | `attractiveness`: float32 at `+54`; `requiredAttractivenessLevel`: enum16 at `+58` through nested enum codec `AF1780`; `citySizeIndex`: signed32 at `+A4`, default `-1`. |
| Attractivity | `782A60` | `MaxCityStatus`: DWORD `+1E4`; `CurCityStatus`: DWORD `+1E8`; additional base-nature/banner state. The inspected routine does not directly archive derived WORD `+1EC`. |
| Residence | `D991B0` | Resident/saturation/need/debuff and related data. The inspected body does not directly archive category-vector header `+B8/+C0/+C8`. |

The common float codec path writes four bytes and reads into the same address. Nested enum serialization is not an int32 float field; decompiler-wide array members do not change its word contract. Missing `requiredAttractivenessLevel` container leaves initialization/prior state for later recalculation. The Attractivity reader also handles a legacy `CurCityStatus=-1` by replacing that DWORD with0 and marking dirty byte `+1EE`.

The Residence writer resets the total float at `+AC` and assigns enabled category entries; the inspected entry does not first clear the whole category vector. Category-reader success therefore must be distinguished from proof that the value was recomputed in that invocation. Cleanup of old entries after an effective category-mask change is not closed here.

`AB2690` schedules the area update under a simulation-time/area-ID modulo3 condition, then calls pre-update `AB2F20`, attractiveness writer `AB3F50` and residence update `AB39D0` in that order. On the successful writer route the new area float precedes its copy into residences. The Attractivity tick `782630` separately calls level recomputation `783760` when its dirty byte is set. Full cross-manager first-init/load scheduling and every failure/ownership path remain open. A serializer's presence does not prove that the loaded value is recomputed before every UI read.

### A specific unchecked index boundary, not a confirmed report cause

`AB407F` loads `CitySizes[citySizeIndex].requiredLevel` whenever the saved index differs from `-1`. This occurs **before** the lower clamp at `AB4093` and the upper count comparison at `AB40B6`. A negative index other than `-1`, or a nonnegative index beyond the effective table length, is consequently not made safe by that later loop guard. MLIL SSA and independent instructions agree on this order.

The constructor and the examined ordinary writer generate `-1` or loop-valid indices. This audit has **not** found a valid unchanged-Vanilla sequence that creates an invalid index. A modified/shrunk effective table, corrupt state or another unexamined writer would need separate evidence. Loading such an index could read an unrelated WORD and feed the unclamped level-difference formula, but this is a conditional native boundary, **not** proof that it explains report8 or that an ordinary vanilla save is corrupt. No affected save was supplied/decoded in this pass.

## The neutral-threshold line is a separate query

`FBAE60`, alias CRC `A022A2F0`, requires zero arguments and reads required WORD `AreaHappiness+58` through its TextSource-held manager. It accepts only unsigned WORD values at most21. Missing receiver/out-of-range returns integer0. With a valid enum, it looks up the corresponding signed32 threshold in asset142879; missing asset/property returns `INT32_MIN`. The Lua wrapper at `FBAE00` publishes a sign-extended integer, unlike the float hotel contribution.

This is the tooltip's `CurrentlyRequiredAttractivenessForNeutralAttractivenessHappiness` value. An extreme threshold fallback or integer formatting is not automatically an extreme stored happiness contribution. A later reproduction must identify which exact tooltip line is faulty.

## Water Kontor: explicit masks and context identity

Quest `114307 Quest Old Nate Starter Gas A`, template `A7_QuestPicturePuzzleObject`, contains one picture-puzzle object `101581` and an embedded `QuestSpawnArea` with `SpawnContext=PlayerKontor` and `DistanceToContext=3`. Template `QuestSpawnArea` owns property `SpawnArea`. The current `properties.xml` default for `SpawnAreaType` is **empty**, not a declared `ConstructionArea` or `Land` token. The user's older per-quest water workaround remains qualified as an author observation in the register.

The schema allows explicit flags from dataset `SpawnArea`: ConstructionArea, Water and authored water/underwater/land/mountain/campaign areas. It also exposes `SpreadObjects`, `MinObjectDistance`, `MaxObjectDistance`, border/island distance masks, matcher/context GUIDs and marker/label contexts. These are separate constraints, so adding a water bit cannot establish that the object is valid or reachable there.

Selected native joins now close the configuration path:

1. SpawnArea property lookup `1FF74E0` selects property ID `0xC`. Its parser `20DB580` reads `SpawnAreaType` into DWORD `property+34`; explicit tokens become bits using the native name table at `52C0730`. `ConstructionArea` is bit0 and `Water` bit1. The parser reads `DistanceToContext` as float at `property+3C`.
2. Quest-spawn request builder `A32070` resolves that property from its supplied embedded asset, copies the mask into request DWORD `+4`, distance into request float `+30` and context enum into request WORD `+50`. The call at `A3248D` passes this request to `CObjectSpawnerMap::GetPositions` (`AAA540`) through its actual context manager.
3. `GetPositions` first resolves the anchor object/position, then chooses providers and asks for positions. Its explicit-mask loop considers seventeen native bits; bit0 uses construction-area/island providers and bit1 creates the inspected water-provider object. An empty mask enters additional automatic provider selection, which inspects the spawned asset and its properties. Empty does not mean “skip every candidate” and does not establish one universal land-only rule.

The native context name table at `52C1C20` is ordered `Random, ClientKontor, ClientObject, PlayerKontor, Object, Area, ForceContextPosition`. **PlayerKontor is runtime ordinal3, although its printed dataset ID is2.** The parser stores the name-table ordinal. `GetPositions` handles ordinals1/3 through the Kontor anchor route; ordinal3 has a separate participant selection with a TLS fallback. Native ordinals must not be copied from printed IDs.

The complete positions function has explicit failure paths that return an empty result vector and log `Could not calculate spawn positions`, plus provider/spread/dummy alternatives. The nearby `QuestSpawnTiming` routine `A2B4F0` is an enum archive codec, and `286490` is a diagnostic display path; their strings do **not** make them the quest's actual spawn producer. They were inspected and excluded from causal claims.

Still open: the exact effective asset101581 automatic provider choice, complete geometric candidate acceptance around a moved Kontor, spread/distance fallback behavior for this quest, result consumption and the spawned object's land/water/reachability behavior. There is no proved universal “all quests hardcode land” contract or native fault on ordinary coastline placement in this evidence. A subsequent targeted fix task can now begin at the real parser → request → positions boundaries instead of only changing a tooltip or relying on a global Kontor rule.

## Reproduction questions for a later task

For report8, capture the same hotel and area before save, immediately after load and after the area's first eligible update. Compare AreaHappiness `+54/+58/+A4`, Attractivity total `+44`/level `+1EC`, actual region/factor/CitySizes and Residence category6 separately. Preserve the affected save's effective mod/data identities. The current audit neither ran nor requests permission for such a game test.

For report12, compare ordinary coastline and moved-water anchors using the same quest/object, effective mask, distance and participant/session. Record returned candidate count, the selected provider and later creation/quest acceptance. A water candidate result is a different observation from a successfully playable quest object.
