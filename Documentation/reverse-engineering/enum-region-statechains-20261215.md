# Region state chains: session identity, generation settings and archive boundaries

This additive audit closes selected Session initialization and persistence joins left open by the [Region capacity dossier](enum-region-capacity-20261215.md). Session IDs, Session asset GUIDs, Region asset GUIDs and Region enum ordinals are four different values. Their native storage and restore paths have independent limits.

## Exact scope and evidence

All addresses below are RVAs in the freshly hashed Ubisoft executable `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version `21.35902.2.34203`. Binary Ninja Free 6.0.10905 supplied complete selected Pseudo C and MLIL SSA exports. Original PE instructions independently establish widths, virtual targets, branch order and field bases. The [compact receipt](../reference/enum-region-statechains-20261215.json) records exact spans, split-range joins, export pagination/hashes and excluded discovery results. Raw artifacts: `ModDrafts/Enum-StateChains-20261215/out/regions/`; local input paths resolve through [setup](../setup.md).

No game/native body/save/mod/hook/build or multiplayer scenario was run or changed. These are static contracts for this Ubisoft image, with no Steam transfer or accepted enum-extension implementation.

## Four identifiers and their owners

| Value | Storage and contract |
| --- | --- |
| Session asset GUID | DWORD SessionDesc `+8`; copied to SessionContext DWORD `+8`. Used as an asset-registry key and GUID-to-context lookup key. |
| Runtime Session ID | WORD SessionDesc `+40`; copied to SessionContext WORD `+C`. Selected allocator uses positive IDs1..63 and an indexed MetaGameManager pointer table. |
| Region asset GUID | DWORD Session property `+10`; resolved afresh by GetRegionGUID. It is not the native Region array index. |
| Native Region ordinal | WORD Region property `+18`; separately copied into MapGeneratorSettings WORD `+C` on selected fresh-settings branches. Tourism/happiness consumers use the Region property itself. |

`20228E0` now has a complete checked export: it selects Session property ID **2C0**. Its companion `20227E0` selects Region property ID2BF as established earlier. The convenience functions `20B4420(SessionGUID32)` and `2364C50(RegionGUID32)` resolve the asset through the registry and tailcall those property getters; a missing asset returns null.

## Context creation is indexed by Session ID, not Region ordinal

The actual loader entry `722190`, identified by the `CGameSessionLoader::LoadGameSessionInternal` diagnostic, takes the requested Session GUID in EDX. It first calls `363850(MetaGameManager, GUID32)`. That lookup hashes the GUID, reads the registered WORD ID at hash-node `+14`, loads `MetaGameManager+48+8*ID`, and checks that the context's own virtual GUID getter still matches. Missing hash entry/context or a mismatching GUID returns null.

`362ED0`, identified as `CMetaGameManager::CreateSessionContext`, calls `363200` with the supplied SessionDesc. After that call it accepts manager-kind WORD **3A** or **94**; those are manager selectors, not Region values. It attaches the selected manager to the context and initializes it under the selected TLS session scope. Do not treat the later manager-kind rejection as proof that no context had already been created: the call to `363200` comes first.

`363200(MetaGameManager, SessionDesc)` implements the selected allocation/registration contract:

1. Read Session GUID32 from descriptor `+8` and runtime ID16 from descriptor `+40`.
2. If the ID is signed-nonpositive, search from the retained MetaGameManager WORD `+3EA`. Walk occupied pointer-table entries and IDs reserved by queued descriptors in the list rooted at `+298`; increment and wrap after63 to1. Returning to the starting candidate without a free ID returns null.
3. Reject an effective unsigned WORD ID above63. This is a separate **63-positive-ID boundary**, not an eight-Region gate. The initialization/value of the retained search cursor's owning constructor was not audited here.
4. Allocate a `528`-byte SessionContext. Set its GUID DWORD `+8`, runtime ID WORD `+C`, zero state DWORD `+20`, clear `9A` manager pointers beginning at `+38`, and copy descriptor timing/progression values into context `+518/+520`.
5. Store the context at `MetaGameManager+48+8*ID`, register GUID->ID through `42BFF0` with node WORD `+14`, write the chosen ID back to descriptor `+40`, and set descriptor pointer `+0` to the context. The selected new-context state becomes1.

The raw instructions distinguish the two bounds: the initial test on supplied ID uses a signed condition; the final compare against3F is unsigned. This path does not use Region to choose a pointer-table entry. It also does not certify that every caller can safely supply an already occupied explicit positive ID; the selected positive-ID path does not perform the allocator's free-slot scan.

## Reused, queued and fresh settings are separate paths

`722190` has these materially different branches:

| Condition | Observed behavior |
| --- | --- |
| Existing noninvalid context has state4 or5 | Return success immediately. No settings rebuild occurs in this branch. Semantic names of those state numbers remain unassigned here. |
| Requested GUID exists in loader's descriptor hash | Reuse its SessionDesc, update timing/progression `+48/+50`, recover retained SessionData and clear its previous holder. If descriptor context pointer `+0` is absent, create context with selector3A; otherwise skip creation and do not enter the fresh-settings builder. |
| Requested GUID is absent from descriptor hash | Allocate a descriptor, initialize SessionID toFFFF, assign requested GUID, create a context with selector3A, then allocate/build MapGeneratorSettings. |
| Special GUID **2BF47** | Allocate a separate descriptor and use selector94. This is an explicit special GUID branch, not an available Region slot. |

The fresh branch stores the settings object through **SessionDesc pointer+30**. Within that settings object, WORD `+C` is `region`; WORD `+E` is the separately serialized subregion. The source precedence for `region` is:

1. If the requested Session asset has the explicit settings property returned by `2012CE0`, copy its WORD `+1A` into settings `+C` together with the other settings fields. This property route precedes the fallback below.
2. Otherwise build defaults, obtain Session property through `20B4420`, resolve Region property from Session property's RegionGUID DWORD `+10`, and resolve MapTemplate from its GUID DWORD `+14` through `22AAC20`.
3. Under the inspected special-mode predicate, a nonzero Session-property DWORD `+E0` selects an alternative MapTemplate.
4. A resolved MapTemplate takes precedence: copy **TemplateRegion WORD+42** into settings `+C` and its separate WORD `+48` into settings `+E`.
5. Without that template, copy Region-property WORD `+18` if available, otherwise retain local default region1; set the separate subregion to0. If Session property itself is absent, the initialized settings region remains1.

The selected fresh source loads/stores are at `72289A..722930`; template selection at `722902/722907` precedes the fallback load at `72291F`. The [earlier runtime audit](enum-runtime-registry-20261215.md) documents the MapTemplate field's compiled name parser. This pass closes its actual transfer into the settings used by the loader.

Consequently **MapGeneratorSettings.region and the region returned by Session->Region property resolution are not one shared stored field**. Different precedence and restore paths exist. This is a useful diagnostic distinction for new content or a changed configuration; no ordinary Vanilla mismatch or reported bug is reproduced here.

## Persistence retains both descriptor identity and numeric generation region

`723A80` serializes a loader entry. When it has a SessionDesc it opens/reads **SessionDesc** and calls `728860`. Its final ordinary route handles a separate **SessionData** member through `7363B0`; one special write-time archive mode can use a deferred callback instead. The full SessionData contents and that callback body were not audited.

`728860(SessionDesc, archive)` records:

| Field | Codec and default |
| --- | --- |
| SessionGUID DWORD `+8` | `99720`, payload size4, default0. |
| SessionID WORD `+40` | `99860`, payload size2, defaultFFFF. |
| SessionMap string at `+10` | `9DA60`; not the Region enum. |
| MapGeneratorSettings pointer at `+30` | Write if present; on reading a present container allocate through `73B1C0` if needed, then call `1186EF0`. Missing container does not execute this nested settings reader. |

The scalar codecs read only the expected payload size and replace a missing/wrong-sized value with their caller's default. Their writes omit values equal to the default. This is actual native archive behavior, not an XML Id conversion.

`1186EF0(MapGeneratorSettings, archive)` calls **7D0FC0(archive, "region", settings+0C, default1)**. The original function spans four contiguous unwind ranges, joined in the receipt. The same reader also handles map size/type, seed, subregion and other generation settings; `IsFirstSessionInRegion` is a separate byte at settings `+44`, not another Region enum.

`7D0FC0` has a concrete width conversion:

    save: signed16(settings.region) -> signed32 numeric payload of size4
    load: numeric size4 via99720 -> low16 bits stored to settings.region
    missing outer region container: settings.region = caller default1

On save it creates a named nested container and writes the signed-extended DWORD only when it differs from the signed WORD default. On read it attempts that container, reads the DWORD with the same default and narrows to WORD. There is **no Region<8 validation in this numeric codec**. A value8 fits this transport, while its later use can still fail an eight-slot storage or consumer gate. This is a static width/call contract, not a loaded-save acceptance test or a guarantee that arbitrary values remain valid after downstream initialization.

## Session start and region lookup remain connected through the context

The GameSessionManager constructor `88A8C0` installs vtable `50E7C60`. Its `+1E8` slot points to the tiny adapter **890B10**: load context pointer from manager `+40`, set DL=1, and tailjump to context virtual `+8`. The SessionContext vtable installed by `363200`, `5070C00`, has that slot pointing to **2A4F20**. The manager context-initialization slot `+160` selects inherited leaf `E9380`, which stores its RDX context pointer to manager `+40`. Original leaf instructions return context GUID DWORD `+8`, except when flag DL is true and context state DWORD `+20` equals7, in which case return0.

Thus the previously verified `890B20` Session-manager GetRegionGUID call resolves exactly this context's Session asset. The separate `2A4F50` SessionContext::GetRegionGUID uses the same context GUID directly, excludes state7, resolves Session property and returns RegionGUID DWORD `+10`; missing/invalid asset paths log and return0. It does not retrieve the saved settings `region` WORD.

The SessionLoaderJob entry `72E0C0` temporarily establishes the selected context in TLS `+1580/+1568`, calls `E9320` and then manager start `88F7D0`, and restores the previous scope afterward. `88F7D0` reads the manager's virtual SessionGUID, its context runtime ID and a manager byte to form the SessionLoadedEvent payload before enumerating its listener snapshot. This closes a real startup-to-context identity edge; listener implementation, failure policy and whole load ordering are not inferred from that event name.

## The named Region archive converter is an independent eight-name boundary

`BDA300` uses archive field **Region** and the compiled table `5199830`. On write it emits the native name only for unsigned WORD ordinals0..7. On read it obtains the field's string or the default string, then calls `213A950(string, defaultWORD)` and stores WORD. That converter accepts the eight compiled names, maps [NONE] toFFFF and uses the caller fallback for unknown names. `213AA00` supplies the default string representation; count8 and invalidFFFF have separate representations.

Compatibility readers `BD50E0` and `BDAF30` can reach this named converter after other representations leave the value equal to their sentinel/default; they also try generic numeric **value** handling. Their underlying numeric/name/other-enum fallback sequence is not a universal Region extension policy. This pass does not assign every caller of those compatibility readers to a specific gameplay owner. In particular, the proved MapGeneratorSettings.region route above uses its numeric codec directly, so it must not be described as necessarily going through BDA300.

## Boundaries for future extension work

A complete Region extension must distinguish session identity allocation, fresh source precedence, retained descriptor/settings restoration, numeric versus named archive representations, and actual downstream Region consumers. This audit adds a real Session-ID capacity boundary and actual persistence widths; it does not replace the earlier proved eight-vector TourismFeature lifecycle or the independent Happiness gate.

Still open: outer save-to-loader registry population, full SessionData serialization, every loaded-state transition and state7 producer, queued descriptor cleanup, all eight-slot owners/Region flags/UI/AI consumers, MP/save-version migrations and a live extra-Region scenario. The selected Meta session pointer table is indexed by SessionID and must not be counted as an eight-Region owner. No missing search result is treated as proof that another owner or codec is absent.
