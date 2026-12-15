# Region capacity: fixed property lifetime and live specialist-pool indexing

This additive audit goes beyond the eight-name converters in the [runtime registry audit](enum-runtime-registry-20261215.md). A real ninth native Region ordinal would cross an inline TourismFeature storage boundary. Existing Mod1..3 occupy already compiled slots; adding a datasets.xml name does not allocate another slot.

## Identity and evidence

All addresses are RVAs in the freshly hashed Ubisoft image `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version `21.35902.2.34203`. Binary Ninja Free 6.0.10905 supplied Pseudo C and MLIL SSA; original PE bytes were independently decoded with Capstone. The [compact receipt](../reference/enum-region-capacity-20261215.json) records exact spans, table/string bytes, export hashes and pagination. User-supplied paths resolve through [setup](../setup.md). Raw exports remain in `ModDrafts/Enum-Capacity-20261215/out/regions/`.

This is static code/data evidence. No game, native body, save, multiplayer scene, mod or hook was executed or changed. No universal enum-extension compatibility is certified.

## Native ordinals and authored IDs remain distinct

The native Region name table at `5199830` has eight entries. Its original pointers and strings were reread and matched against the supplied datasets.xml in this pass.

| Native ordinal | Name | datasets.xml Id |
| --- | --- | --- |
| 0 | Meta | 0 |
| 1 | Moderate | 1 |
| 2 | Colony01 | 2 |
| 3 | Arctic | 3 |
| 4 | Africa | 4 |
| 5 | Mod1 | 9 |
| 6 | Mod2 | 10 |
| 7 | Mod3 | 11 |

Mod1 is therefore ordinal5 here, not array index9. The converters and MapTemplate field described in the earlier audit do not themselves establish the capacity of every consumer.

## The TourismFeature array has a physical eight-slot lifecycle

The property record returned by `20120E0` contains RegionSpecialistPools starting at **property+1F8**. Each region owns a 24-byte vector header. Eight headers occupy **[+1F8,+2B8)**. The next fields are notification GUID32 values, not additional vector headers.

| Boundary | Original contract |
| --- | --- |
| Constructor `20FFC70` | Construct eight elements at `+1F8`, stride `18`, through `43D284C`. |
| XML reader `2100650`, selected block `21019A0..2101B1E` | Iterate the eight native names, clone the default/inherited vector and read each selected region into `property+1F8+ordinal*18`. |
| Row-vector reader `20FE910` | Read `SpecialistPools` list as eight-byte rows through `20FE680`. |
| Copy `2102690` | Copy eight vector headers/contents through `20A7710`, stride `18`; copy the following scalar notification fields separately. |
| Destructor `20FFDF0` | Destroy eight elements at `+1F8`, stride `18`, through `43D28BC`. |
| Following fields | `SpecialistNotification` DWORD `+2B8`, `SpecialistNotificationNoButtons` DWORD `+2BC`, `SpecialistSideNotification` DWORD `+2C0`, `FirstIslandShipArrivalNotification` DWORD `+2C4`. |

The selected loader block begins at an instruction boundary inside the enclosing XML reader. The entire reader's C export was collected in two contiguous pages, 0..999 and 1000..1773; the receipt distinguishes those pages from the selected original-byte span. Constructor/copy/destructor bounds independently establish that this is fixed inline owner storage, not merely an eight-iteration parser preference.

`20FE680` reads XML **CityLevel** into row WORD `+0` using the 22-name attractiveness-level table at `52BD9E0`, and **Pool** into row DWORD `+4`. The vector advances eight bytes per row. CityLevel is a level enum, not raw island attractiveness. The empty default vector returned by `20FEE10` is a separate zeroed 24-byte header.

## Actual session to Region asset to live pool consumer

The successful consumer chain is:

    current area -> current session manager -> Session asset
        -> Region asset GUID32 -> Region property WORD+18
        -> TourismFeature regional vector -> CityLevel row -> Pool GUID32

`890B20`, identified by the native `CGameSessionManager::GetRegionGUID` diagnostic, obtains the Session asset GUID through manager virtual `+1E8`, resolves that asset through the registry and reads DWORD `+10` from the Session property returned by `202228E0`. The returned number is a **Region asset GUID**, not the Region enum ordinal. Missing/invalid Session asset paths report the failure and return zero. The internal Session-property getter body was not successfully decompiled; the caller's actual load and registry joins are verified.

`1005420` loads TourismFeature from asset literal **0x1E8915 = 2001173**. It scopes the area from WORD `visitorState+8` through `25CA40`, reads the area's attractiveness-manager level WORD `+1EC`, obtains the current session through `E9320`, calls `890B20`, resolves that Region asset and obtains its Region property through `20227E0` (property selector `2BF`). At **10054D7** it sign-extends **Region property WORD+18**; at `10054DC/10054E0` it forms `(region+0x15)*3`; the header loads at `10054E6/10054EA` use that value times8. Thus the effective header address is exactly:

    TourismFeature + 0x1F8 + signed16(region) * 0x18

The complete original body and MLIL SSA show **no independent 0..7 range guard before these header loads**. The function subtracts vector end minus begin, divides by8, scans rows for exact CityLevel equality and returns the matching Pool DWORD `+4`. Missing feature, area/component, Region asset/property, an empty vector or no matching level returns zero. This does not make an invalid header safe: header loads precede those empty-vector/row checks.

For existing Mod1..3, native ordinals5..7 land in allocated, constructed/copied/destroyed slots. For a hypothetical ordinal8, the header starts at **+2B8**, aliasing the real notification fields. An unchecked negative value such as FFFF sign-extends to -1 and addresses before the array. These are conditional address consequences, not evidence that ordinary Vanilla creates such a Region value.

`1000340`'s visitor-details path first queries override helper `10057A0`, then calls `1005420` if the override is zero, and labels the result **Active SpecialistPool**. The override examines the active visitor-harbor property; it is a separate route and does not expand the base regional array. This pass closes selection of the pool GUID, not the complete downstream specialist-generation algorithm.

## Another Region consumer applies its own guard

Freshly rechecked `AB3F50` resolves the same session-to-Region asset chain for HappinessBalancing asset141576. Its resolved Region WORD is guarded as unsigned **<=7** before selecting a `28`-byte region row. A missing Region asset/property uses local region1. Details of the hotel formula and its persistence remain in the [tourism audit](vanilla-tourism-spawn-20261214.md).

The difference matters for extension research: the pool selector relies on upstream validity, while this happiness consumer independently rejects a ninth ordinal. Widening a name converter or fixing only one array would not alter both contracts.

## Scope and next boundaries

The proved expansion obstacles are the TourismFeature owner layout, eight-element construction/copy/destruction, its named XML loop, the live unchecked index and an independent happiness range gate. Existing Mod1..3 reuse physical reserved capacity on this chain; their presence does not certify every Region-using system or nondefault configuration.

The Session lookup is an identity join, not a proof of dynamically sized session storage or a save-format migration. Outer Session initialization, region-indexed UI/AI/content arrays, Region serialization and every other datasets.xml schema consumer remain separate audit fronts. No actual Session save codec or universal persistence contract was closed here. No missing string/xref is used as evidence that a file is not loaded. A discovered three-entry `RegionIDMapping`/`LanguagePerRegion` reader at `2324210` uses a different name table and is explicitly excluded from the Region-eight argument.
