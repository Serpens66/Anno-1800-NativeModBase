# ItemAllocation expansion: ItemBalancing owner and presentation readers

Status: verified static Ubisoft findings, 2026-12-15. This additive audit closes selected owner/lifetime/copy/reader gaps in [the ItemAllocation capacity dossier](enum-itemallocation-capacity-20261215.md); [the state-chain audit](enum-itemallocation-statechains-20261215.md) separately covers restored items. Exact executable SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base `0x140000000`. Addresses below are RVAs. No mod, dataset, native implementation, game or save was changed/executed.

**The 43-row AllocationText array belongs to a concrete 0x310-byte ItemBalancing object with multiple independent fixed-count lifetime operations.** It is not sufficient to extend its XML loop or to allocate a larger object alone. Existing rendering consumers also use its hardcoded offsets, and one independently repeats the allocation bound43.

## Evidence and layout

The [receipt](../reference/enum-itemallocation-expansion-20261215.json) records fresh original-PE and five source XML hashes, independent Capstone ranges/anchors, complete selected Binary Ninja exports, and the precise limits of discovery. Raw local-only evidence: `ModDrafts/Enum-Expansion-20261215/out/items/`. Binary Ninja Free6.0.10905 was used read-only. The large 170AA10 consumer is complete across 1000+1000+602 lines; a bounded factory case is instruction evidence, not a reconstruction of its whole dispatcher.

Constructor **2293600** writes vtable **52E4FC8** and stores its owner argument at `+8`. The verified layout is:

| Object-relative storage | Contents / independent evidence |
| --- | --- |
| `+10..+30` | RarityText, 8 DWORD rows |
| `+30..+170` | ExclusiveGroupText, 80 DWORD rows |
| `+170..+2C8` | AllocationText, **43 pairs**, each Text DWORD then ItemSearchText DWORD |
| `+2C8/+2D0/+2D8` | AllocationIcons vector begin/end/capacity, entries16 bytes |
| `+2E0`, `+2E4` | ItemGenCrateAsset DWORD and ItemGenCrateScale float |
| `+2E8..+2F8` | ItemTypeText, four DWORD rows |
| `+2F8` | BuffFluffIndexIncreaseTimer DWORD |
| `+300..+310` | NotSockableText, four DWORD rows; alignment gap precedes it |

Field names are grounded in the complete **2293EF0** binder; widths/counts/offsets are independently witnessed in constructor/reset/copy/disassembly. The first new allocation ordinal43 would address `+2C8/+2CC` for its text pair, overlapping the existing vector begin pointer. This collision exists before the separate64-bit-mask boundary.

## Allocation and lifetime are explicit

**2294C40(source,newOwner)** allocates **0x310 bytes** through43D2088, calls **2293600(newMemory,newOwner)** and then **2294C90(newObject,source)**. This is a concrete cloning path, not an inferred sizeof from the final field.

A second direct constructor caller belongs to the existing native property factory range **1FE8000**. Its exact case **1FEDFDE..1FEDFFF** requests0x310 bytes, passes the new memory and the existing owner argument to2293600, then joins the dispatcher's common tail. Only this bounded case was audited; a complete factory switch/property-ID map is not claimed.

The constructor invokes element-construction support **43D284C** with destination`+170`, element size8 and count43. It also initializes the vector's24-byte header at`+2C8` and constructs the other fixed arrays. **Construction alone is not claimed to populate every scalar default**; the explicit reset/default path below establishes that behavior.

Destructor **2293750** sets the same vtable, destroys the trailing arrays, calls **209AF70(object+2C8)** for the icon vector, then invokes **43D28BC(object+170,8,43)** for AllocationText and tears down the preceding arrays. Scalar-deleting destructor **2293710(object,flags)** calls2293750 and, when flags bit0 is set, frees **0x310 bytes**. An expansion must account for both lifetime counts and fixed allocation/deallocation sizes, even though the text pairs currently contain only scalar values.

## Defaults, inheritance, XML binding and cloning are separate owners

The vtable contains **2293810** at`+18`, binder**2293EF0** at`+8` and clone**2294C40** at`+40`. **2293810(object)** first resolves inherited balancing through **2294BC0**, a five-byte jump to **76E6120**. The latter follows the object's owner`+8` and candidate asset`+40` inheritance links, using **2024BE0** to obtain ItemBalancing data; absence can yield null. The complete property getter now resides behind another thunk at **72C3550**. Its protected key/variant machinery is retained as opaque; no invented numeric property ID is assigned here.

With **no inherited ItemBalancing**,2293810 initializes a process-static default pair at **6425A18/6425A1C** to zero and copies it into all43 AllocationText pairs. It resets the vector through **209AEF0(object+2C8)** and fills neighboring fields/arrays with their own defaults.

With an **inherited ItemBalancing**,2293810 copies exactly43 text pairs from parent`+170/+174`, then copies the vector through **22EE8E0** and neighboring fields at their fixed offsets. The reset routine therefore has its own count43 independently of the XML binder.

The complete **2293EF0** binder calls virtual reset`+18`, reacquires inherited data and then handles optional groups. When `AllocationText` is present, it iterates43 compiled allocation names, seeds each row from inherited data or the zero pair, and reads its `Text`/`ItemSearchText` children. When the group is absent, the reset/inheritance result remains. The dynamic AllocationIcons group uses **2292F00** for each row and has its own inheritance/index logic; adding text rows does not convert it into storage for the inline array.

The dedicated **2294C90(destination,source)** copy routine copies exactly43 Text/ItemSearchText pairs, independently of2293810 and2293EF0. It deep-copies AllocationIcons through **22EE8E0** rather than copying vector pointers, and copies following fields at existing offsets. A larger constructor allocation with unchanged copy/reset loops would leave new text rows outside these established operations.

## Real presentation reads and a second bound43

**ACDAE0(context,outString,itemGUID)** and **15D0430(itemView,outString)** independently acquire balancing asset **6000017 /0x5B8D91**, call **2024BE0**, acquire the target item's Item property through **20249E0**, then:

1. Read the item's **signed WORD Allocation at+10** (`MOVSX`, not a DWORD or dataset XMLID).
2. Read the Text **DWORD at balancing+170+8*ordinal**.
3. Pass that text ID to the localization lookup **4024D00** and return/copy the resulting string, with existing missing-property/string fallbacks.

Neither complete reader checks the local ordinal against43 before indexing. A fabricated ordinal43 would read bytes from the AllocationIcons vector pointer rather than an allocation text ID. The normal upstream enum validation is therefore part of their effective safety contract. `FFFF` is sign-extended to-1 in these reads; this audit does not claim that every possible invalid upstream Item is admitted to these functions.

The complete large presentation dispatcher **170AA10** has another branch performing the same current Item Allocation WORD lookup and TextDWORD`+170+8*i` read before joining its text-ID output path. Its full exporter paging is retained to avoid treating a partial function as complete. Exact public UI/Lua names for these functions are not assigned from address proximity.

**2405EC0(context,output,containerConfig)** connects the dynamic icon table, the container's permitted allocations and allocation text:

- Resolve the same global balancing asset; when containerConfig is nonnull, iterate icon rows from`+2C8` to`+2D0` with stride16.
- Sign-extend each icon row's leading Allocation WORD and compare it **unsigned against43**. Any ordinal>=43, including the negative sentinel after sign extension, reaches **22FDB0**, rather than a normal no-match return.
- Test that ordinal in the container config's **SocketAllocation mask at+18** using QWORD-word/bit calculations.
- On the **first matching icon row**, read allocation TextDWORD`+170+8*ordinal` and continue into localization/output formatting. Vector order therefore affects which eligible allocation name is shown when several bits match.

This is a distinct bound43 outside **4018A0**. Extending the eligibility mask reader alone would leave this presentation path rejecting a newly extended icon-row allocation. Relocating the inline array while retaining old vector offsets would likewise break a real consumer, not merely a serializer.

The second pair member **ItemSearchText at+174** is verified in binding, defaults, inheritance and copy. A direct runtime search-text reader was **not located in this bounded consumer pass**. Nor was a complete global reader enumeration established: direct indexed callers are discovery leads, and protected thunks/indirect calls can add others. No negative claim that ItemSearchText is unused follows.

## Concrete future extension work, without prescribing a replacement layout

For new Mod allocation names beyond the existing compiled Mod1..20, the feature audit/implementation must coordinate these verified owners in addition to the earlier parser/socket-mask work:

| Concern | Verified native sites requiring coordinated treatment |
| --- | --- |
| Object memory/lifetime | Factory case1FEDFDE, clone2294C40, constructor2293600, destructor2293750, deleting destructor2293710;0x310 size and43x8 element contract |
| Reset/default/inheritance | 2293810, zero-pair initialization6425A18, parent resolver2294BC0/76E6120;43-pair loop and fixed following offsets |
| XML inheritance/overrides | 2293EF0 AllocationText loop and name domain; AllocationIcons parser2292F00 remains a separate enum reader |
| Copy/clone contents | 2294C90 and vector-copy22EE8E0 call locations; independent43-pair loop and following offsets |
| Direct text rendering | ACDAE0,15D0430 and170AA10 branch: signedWORD Item ordinal into TextDWORD`+170+8*i` |
| Icon/mask presentation | 2405EC0: vector offsets, stride16, leadingWORD domain43, SocketAllocation mask`+18`, first-match Text read |
| Still to close before acceptance | ItemSearchText runtime consumers, all indirect/protected readers and other factories/copies; modified layout/data/save/network/runtime validation |

This is an inventory of proven affected contracts, not a recommendation to insert bytes at a particular offset, a patch plan, or acceptance of any proposed enlarged layout. It does not claim all other ItemAllocation masks, codecs or gameplay branches have become extensible merely because this owner chain is now mapped.
