# ItemAllocation extension specification and dependency inventory

Status: feature-scoped static specification, 2026-12-15. It covers the six ItemAllocation schema uses in the supplied export and the connected native owners, parsers, defaults, eligibility, presentation, search and reward-generation paths. It is not game/save/network acceptance. Exact Ubisoft EXE SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base `0x140000000`; addresses below are RVAs.

Use this with the [cross-category specification](enum-extension-specification-20261215.md), [capacity audit](enum-itemallocation-capacity-20261215.md), [restore audit](enum-itemallocation-statechains-20261215.md) and [ItemBalancing owner audit](enum-itemallocation-expansion-20261215.md). This chapter adds two previously unresolved dependencies: the actual **ItemSearchText reader** and a second **43-entry array in DivingBellUpgrade and reward-generation contexts**. No enum/mod/native implementation, game or save was changed/executed.

The [receipt](../reference/enum-itemallocation-specification-20261215.json) pins complete selected BN exports, BN disassembly fallbacks, original-PE Capstone witnesses, source hashes and bounded discovery frontiers. Raw work and the group-by-group ledger are local-only under `ModDrafts/Enum-Specification-20261215/out/items/`. Failed/unsupported decompiler outputs are distinguished from evidence.

## 1. Domain and complete schema-use inventory

Let **N mean the number of native allocation entries**, not the highest ordinal. Vanilla N=43 means ordinals0..42. The compiled name table is43 QWORD pointers at **52CD630**, matching the exported dataset's name order. Existing Mod1..Mod20 already occupy native ordinals23..42; their XML IDs are37..56. XML dataset IDs and native ordinals are distinct namespaces and must remain separately recorded.

An extension must preserve every existing name, ordinal and XML ID, including case/spelling, preserve None=ordinal0 and the WORD `FFFF` sentinel where used, and append its new names/mappings consistently. Reordering the dataset or inserting entries among old names is not equivalent to appending. The receipt links the exact43-entry mapping; this research assigns no new IDs.

The complete `DataSet=ItemAllocation` inventory in current `properties-toolone.xml` contains exactly **six occurrences**:

| Schema path | Shape | Native binder / storage |
| --- | --- | --- |
| `Item/Allocation` | Choice | **2290F60**, WORD`+10` in Item data |
| `ItemConfig/AllocationText` | Array, Text + ItemSearchText | **2293EF0**,43 inline8-byte pairs at`+170` |
| `ItemConfig/AllocationIcons/Allocation` | Vector element Choice | **2292F00**, WORD`+0` in16-byte icon row |
| `ItemContainer/SocketAllocation` | Flags | **2295700**, one QWORD`+18` |
| `ItemFilter/ItemCategories/ItemTypes` | Flags in Vector | **2298A30**, one QWORD`+8` in24-byte category row; owner binder2299010 |
| `DivingBellUpgrade/AllocationWeightUpgrade` | Array, AdditionalWeight | **21E9080**,43 inline DWORDs at`+3C` |

The earlier native chapters use **ItemBalancing** for the ItemConfig-shaped owner. The schema name is ItemConfig; the field layout/constructor/getter connections, rather than a renamed schema, identify that owner.

All six uses require explicit treatment. A new allocation that equips correctly but lacks search keywords, category-filter admission or generation weights is an incomplete extension of the existing enum category.

## 2. Parsers, defaults and count ownership

The name domain is independently embedded in the two Choice readers, two Flags readers and two Array binders above. Choice/flag matching is not a general runtime registration mechanism. Preserve existing behavior for omitted fields, unknown names, `[NONE]`/`FFFF`, semicolon-separated flags, inheritance and indexed vector elements; do not make a new token depend on silent unknown-name fallback.

The original executable addresses the table both through RIP references and **image-base-plus-RVA32 SIB displacements**. The baseline RIP index alone finds only four references; it misses such instructions as2291023 and21E926A. The receipt's targeted table-range/disp32 inventory includes these forms and rejects an unrelated RIP-displacement coincidence. Empty BN data-to-data xrefs are not evidence of no code users.

### Property defaults are not permanently zero

**76E5A30(defaultXML)**, now completely exported, is the ItemConfig element-default loader. Within `AllocationText` it initializes globals **6425A18/6425A1C** to0, then reads `Text` and `ItemSearchText` into them. It also prepares the default icon row through2292F00. The earlier owner audit's zero-pair initialization is therefore **not an immutable default-value guarantee**: later property-default XML can replace either value.

**21E8B40(defaultXML)** similarly reads `AllocationWeightUpgrade/AdditionalWeight` into the singleton supplied by **21E8AD0**, initially zero. New rows must use the same effective default/inheritance semantics as existing rows. It is insufficient to zero new backing memory while leaving inherited/default rows outside the loop.

### Independently counted owner operations

| Owner | Current size / array | Required native owner operations |
| --- | --- | --- |
| Item | allocation0x58 bytes; Choice WORD`+10` | ctor2290D90, reset/inherit2290E00, clone2291C10, deleting destructor2290DC0; primary parser2290F60 |
| ItemConfig / ItemBalancing | allocation0x310;43 pairs`+170`, vector at`+2C8` | ctor2293600, dtor2293750/2293710, reset2293810 **default and inherited loops**, binder2293EF0, copy2294C90, clone2294C40, factory case1FEDFDE..1FEDFFF |
| ItemContainer | allocation0x90; mask QWORD`+18` | ctor2295390, dtor2295430/22953F0, reset22954A0, clone22968B0, parser2295700; reset/clone copy exactly one QWORD |
| ItemFilter | allocation0x30; vector header`+10`, trailing infotip`+28`; rows24 bytes | reset2298FB0, binder2299010, clone22995F0 through22EE6B0, vector destruction0D6240, row default2298DE0 and row parser2298A30 |
| DivingBellUpgrade | allocation0xE8;43 DWORDs`[+3C,+E8)` | ctor21E8C30, dtor21E8D10/21E8CD0, reset21E8D70 **default and inherited loops**, binder21E9080, copy21E9420, clone21E93D0, property-factory call1FEEA84 |

ItemConfig's constructor, destructor, two reset branches, binder and copy are **six distinct fixed43 operations**. DivingBellUpgrade has the corresponding six independent array lifetime/reset/bind/copy operations. A changed parse loop does not change the other five.

The Item WORD representation itself does not need widening merely to represent ordinal43..63, but its parser/name domain and every consuming signed-index assumption still need review. The recorded owner sizes are current contracts, not endorsed replacement sizes. A replacement layout must specify actual alignment, constructors, default/copy/destruction, following-field addresses and all allocating sites consistently.

## 3. Eligibility and category filtering

The ordinary equip chain remains **2E9090/AddItem ->2E9CD0 ->4018A0**. Item data is resolved through20249E0, container data through2024CE0, then Item WORD`+10` is tested against container QWORD mask`+18`. **4018A0 rejects ordinal>=43 through22FDB0**, rather than returning false. Its complete indexed direct-caller frontier contains exactly2E9CD0 and1427320; both were examined in the capacity audit. Existing native allocation-specific gates for ordinals8/17 and19 remain separate policy and must retain their old meanings.

The previously missing ItemCategories runtime predicate is **245FBC0(context,itemData,filterData,rowIndex)**:

1. Reject a negative/out-of-vector row index; vector rows start at filter`+10` and have stride24.
2. Read Item **signed WORD Allocation+10** and compare it unsigned against43; out of range calls22FDB0.
3. Test the allocation bit in row QWORD`+8`. If the bit is absent, a **zero entire current QWORD mask is a wildcard**; a nonzero mask rejects.
4. Require row ItemCategory DWORD`+10` to be0 or equal Item field DWORD`+4C`. Return true only after both allocation-mask and category conditions pass.

Complete callers245B5B0 and2460220 resolve current Item/ItemFilter data and apply that predicate while preparing item-container UI entries. This closes the parser-to-real-filter connection. The zero-mask wildcard scan currently checks **one word**; a future multiword mask must preserve wildcard semantics across all its words, not just its low64 bits.

The presentation helper **2405EC0** independently iterates AllocationIcons, checks each leading Allocation WORD against43, tests container SocketAllocation and selects the **first matching row's Text**. This is a third separate hard43 reader, beside4018A0 and245FBC0. Its first-match order and exception/sentinel behavior are observable parts of the existing contract.

## 4. Search keyword construction: the missing reader is resolved

Direct indexed loads of`+174` did not find this reader because it computes a row pointer and then selects its second DWORD. The verified chain is:

**A5F580 ->captured closure vtable5100D30 ->AD9D80 ->virtual+10/AE9E30 ->ADAC20 ->ADC720 ->ADAFA0**.

**A5F580** acquires helper401680, assets0x7A957/0xC356F and ItemConfig asset6000017/0x5B8D91, and captures the resulting pointers in a closure. **AD9D80(closure,2E1)** uses2040BB0 to enumerate assets with Item property2E1 and invokes the closure for each record/key. The vtable's actual invoke slot is`+10`; original leaf **AE9E30** reads DWORD from the supplied key pointer, advances RCX past the vtable and jumps toADAC20.

**ADAC20(captures,assetRecord,key32)** resolves Item data20249E0 and text data1FF6C00. For the allocation keyword branch:

- **ADAD91:** sign-extend Item Allocation WORD`+10`.
- **ADAD96:** allocation0/None skips this branch.
- **ADADA2/ADADA9:** row pointer=`capturedBalancing+170+8*ordinal`.
- **ADADAD..ADADB8:** use row DWORD`+4` (**ItemSearchText**) if nonzero, otherwise row DWORD`+0` (**Text**).
- **ADADC3:** call **ADC720(helper,chosenKeywordTextID,itemTextID,key32)**.

No local43 bound is present in this branch. Existing valid upstream allocation data is required; a new ordinal with the old layout would read beyond the text array into neighboring storage. Signed WORD behavior also means values with the sign bit set cannot be declared supported without changing/revalidating these consumers. This is a reader-specific representation constraint, not a blanket claim of32768-entry capacity.

**ADC720** inserts/gets a map entry keyed by keyword text ID at helper`+8`, deduplicates itemTextID in that entry's DWORD vector, deduplicates it in helper vector`+48`, and optionally stores key32 in a second map at`+100`. **ADAFA0** subsequently rebuilds helper's localized keyword vector`+A8`, case-normalizes strings and merges equivalent localized keys. The exact upstream meaning of the helper's extra key32 is not needed to infer an allocation ordinal; it remains a separately passed key and must be preserved.

The current assets contain five explicit nonzero ItemSearchText overrides. Their existence, schema description and native nonzero fallback agree; this field is not classified unused. Tests must cover **nonzero search override**, **zero fallback to Text**, **None skipping** and **duplicate/localization handling** for an added Mod allocation.

BN Pseudo C and MLIL SSA forADAC20 report `function_text_unavailable`; the complete BN disassembly and independent253-instruction original-PE decode provide the evidence above. No placeholder pseudocode was accepted. The initial reference at76E5B0B belongs to the separate default loader76E5A30, not the runtime search reader.

## 5. DivingBell weights and the second runtime inline array

**21E9080** binds43 AllocationWeightUpgrade entries by compiled allocation name, writing **AdditionalWeight DWORD`+3C+4*i`**. Default/inheritance21E8D70 and copy21E9420 repeat that43-entry contract. The first added entry would start at`+E8`, outside the current0xE8-byte object. Both clone and the original property-factory path allocate the current size.

The actual consumer **F69510** collects DivingBellUpgrade properties through2029DE0, accumulates their43 allocation weights into a reward-generation context, and calls **F68B90**. This context has:

- rarity adjustments:8 DWORDs at`+44`;
- allocation adjustments:43 DWORDs at`+64`, ending at`+110`;
- in the examined stack instances, a24-byte vector is initialized at`+110`.

**F68B90** resolves each candidate Item and adds **context DWORD`+44+4*rarity` + context DWORD`+64+4*allocation`** to its candidate weight before selection. The allocation load has no local43 check. The first additional allocation with unchanged context storage would read the following vector bytes as a weight. Increasing the0xCC clear size alone would overwrite that vector.

The complete indexed direct-call frontier forF68B90 has **17 sites**. Fourteen prepare a context with **0xCC bytes** of contiguous rarity/allocation adjustments; three forward an existing context (bonus generation, recursive generation, and the callback whose real start is6CF8CE0). The constructor-site list is:

`2E80A0,7A8520,8A76F0,B10B20,DBB550,EA1050,F69510,1002B00,104AD20,1090DF0,1092940,1421800,1454CF0,1485C30`.

The forwarding sites are **F68130**, **F68B90 itself**, and the call at**6CF8E70** within**6CF8CE0**. The receipt records each call site, owner/fragment distinction and original clear instruction. This closes the indexed direct frontier; unknown indirect callers are not declared absent. 7A8520 has complete BN disassembly/original instructions despite unavailable Pseudo C.

Any plan to enlarge or externalize these context weights must treat all14 preparations, all forwarding paths, F69510 aggregation, F68B90 reading and the following vector's lifetime as one contract. It must not globally patch a shared memset implementation or assume that changing only the DivingBell asset object is sufficient.

## 6. Script, loader, cache and persistence boundaries

Original registration pairs identify **GetAllocation ->1708070** and **GetAllocationTextGUID ->17080E0**. The first wrapper accepts no additional Lua arguments and pushes one string result through170D5A0/15E1710 using the TextSource key`Allocation`. The second pushes one integer-valued tagged result through170DA50 using key`AllocationTextGUID`. They are **not a demonstrated direct API returning the native ordinal**. Preserve these output/fallback contracts; do not invent a setter or a public call syntax from the wrappers alone. Existing infotip JSON consumes `[ItemAssetData([RefGuid]) AllocationTextGUID]` through the TextSource expression system.

The five owner families were inventoried, including both ItemFilter-shaped tables52E4A28 and52E4AC8. The first uses deleting destructor22996A0, which switches to the second table, destroys the same vector at+10 and optionally frees0x30 bytes; both share binder2299010/reset2298FB0/clone22995F0. ItemConfig and DivingBellUpgrade have XML binder`+8`, reset`+18`, clone`+40`, and trivial remaining slots: **+10=4EE00 (`ret 0`)**, **+20/+28/+30/+38=783C0 (`xor al,al;ret`)**. ItemContainer's`+20` points to6B010 (`mov al,1;ret`). Here `ret 0` encodes a return with zero stack-pop adjustment; it does not set a zero return value. These individual slots are not hidden array binary-copy codecs; their bodies do not read/write the arrays. This does **not** establish absence of cache/serialization contracts elsewhere.

The shared staged loading/default path and the concrete alternative Participant/Peer Values routes are covered by the [ToolOne initialization audit](enum-toolone-initialization-20261215.md) and its [receipt](../reference/enum-toolone-initialization-20261215.json), within the [cross-category specification](enum-extension-specification-20261215.md). In particular, property virtual`+10` must be interpreted using its pinned owner slot and the caller's success/failure behavior. Do not extrapolate these ret slots into an XML-only guarantee for every data/cache source.

The complete selected socket save chain stores row GUID plus nested **ItemReference ID QWORD/GUID DWORD**, not a direct allocation ordinal. The restore audit explains identity repair and conditional overflow eligibility; it does not certify every inventory, UI setting, save archive or network payload. Existing saves resolve current GUID-backed Item properties after restoration, so retaining old ordinal/name mappings remains necessary even where no enum is directly saved.

Required acceptance must cover old-save/new-definition loading, newly equipped items, restored in-range and overflow sockets, UI category selection, loot contexts, script/TextSource output and deterministic peers with identical enum/mapping/data configuration. **No save/network compatibility is accepted by the static inventory alone.** Implementation acceptance must preserve the shared collection/node structure, typed factory allocations and the pinned owner-specific alternative-dispatch slots; the shared audit does not promise universal absence of other serialization representations.

## 7. Capacity stages and implementation requirements

### 43 < N <=64

Both masks physically fit in one QWORD, but every compiled name/bound contract must use the same **N**, not an arbitrary64. At minimum:

1. Extend the compiled native name/mapping domain and all six schema binders coherently, preserving old XML IDs/ordinals and invalid-name/sentinel behavior.
2. Replace/resize the ItemConfig43-pair storage **and all six independent owner operations**, allocation/deallocation/factory sizes and following vector/field addresses; update direct Text readers, the indirect keyword reader and the icon/mask consumer.
3. Replace/resize DivingBellUpgrade43-DWORD storage and its six owner operations/factory sizes; update the reward context's43 weights, all14 preparations/adjacent-vector locations, aggregation and unchecked weight reader.
4. Update hard domain checks **4018A0,245FBC0,2405EC0**, plus parser-local bounds and name-index loops. Retain the single-word wildcard semantics at this stage.
5. Preserve primary Item WORD and icon WORD values, special allocation branches, defaults/inheritance, order-sensitive presentation and all tested legacy behavior. Exposing a new name does not implicitly give it the special policies of an existing allocation.

### N >=65

All requirements above still apply. The first new word starts at **ordinal64**, not ordinal65. A second QWORD at ItemContainer`+20` overwrites SocketScope and following fields; a second category mask word at row`+10` overwrites ItemCategory. A design must therefore additionally specify:

- a mask representation and storage size for `ceil(N/64)` words;
- revised ItemContainer layout, allocation/default/copy/inheritance and all following field references;
- revised category-row layout/stride, default singleton, vector allocation/growth/copy/destruction and category DWORD location;
- all mask reads/writes, complete clearing/defaulting, wildcard detection over **all** words, high-word inheritance and presentation tests;
- checks that support the desired signed-index/sentinel range, rather than relying on a WORD's nominal65536 bit patterns.

Shared low-level helpers may serve unrelated types. Change their owning sites or introduce a proven specialized representation; do not change a generic24-byte vector helper, memset, exception helper or shared scalar codec globally merely because one audited owner uses it.

## 8. Required acceptance matrix and closure ledger

An implementation is reviewable only with an explicit N/mapping/layout manifest and evidence for the following cases. These are required future checks, **not performed tests**:

| Area | Cases |
| --- | --- |
| Domain compatibility | Every old name/XMLID/ordinal unchanged; new last index; next invalid index; None andFFFF; unknown names; flags with one/multiple entries |
| Defaults/inheritance/copies | Absent group, property-default override, inherited existing/new row, explicit row override, clone/destruction and default/copy of high mask words |
| Capacity boundaries | OriginalN43; first additionN44; N64/ordinal63; N65/ordinal64; invalid indexN; chosen signed-limit policy |
| Equip/filter | Allowed/disallowed allocation, zero-mask wildcard, category-only filter, combined category+allocation, icon-row first match, missing properties and special old allocations |
| Presentation/search | Text and ItemSearchText independently nonzero/zero, localized fallback, duplicate keyword merging, None skip, new icon entry, TextSource GetAllocation/GetAllocationTextGUID compatibility |
| Generation | Added allocation with0/positive/negative weight, multiple upgrades, all14 context origins, recursion/bonus forwarding, adjacent vector integrity and unchanged original candidate weights |
| Persistence/modes | Old save/new data, new save/reload, restored in-range/overflow sockets, session changes, deterministic peer mapping and explicit rejection of incompatible configurations |

The raw ledger records completed schema/owner/consumer groups and the discovery limits. The shared loader/default/alternative Values static contracts are covered by the linked ToolOne audit. Implementation/runtime/save/network acceptance remains unexecuted; ItemSearchText, DivingBell and the selected shared input routes are no longer unresolved static groups. The finite schema inventory and indexed direct frontiers are closed for this source/build; they are not a mathematical whole-program proof against additional indirect, protected or future-build consumers.
