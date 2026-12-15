# ItemAllocation: real consumers, layouts and persistence boundary

Status: verified static Ubisoft findings, 2026-12-15. This additive audit extends [enum runtime registry](enum-runtime-registry-20261215.md) and [enum codecs](enum-codecs-20261215.md). It documents constraints on adding genuinely new enum entries; it does not implement an extension. Exact executable SHA-256: `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base `0x140000000`. All function addresses below are RVAs.

The compiled domain contains **43 names, ordinals 0..42**, matching the current `datasets.xml` ItemAllocation name order. Existing `Mod1..Mod20` are already compiled entries. Physical 64-bit masks do **not** make ordinals 43..63 automatically usable: the real socket mask reader rejects them, and a separate inline text table has exactly 43 rows. At ordinal 64, widening only the accepted count would additionally overwrite adjacent fields in two verified layouts.

## Evidence and scope

Binary Ninja Free 6.0.10905 supplied read-only complete Pseudo C exports (the 1,069-line ItemContainer binder is two pages). Independent Capstone disassembly came from the original PE, not from decompiler text. The [machine-readable receipt](../reference/enum-itemallocation-capacity-20261215.json) contains fresh executable/source hashes, exact names and XML IDs, byte-range hashes, instruction anchors, export completeness and hashes. Local-only raw evidence: `ModDrafts/Enum-Capacity-20261215/out/items/`. No modified dataset, game, save, multiplayer session, native hook or mod was executed.

The audit follows selected actual consumers and fixed layouts; it is not an exhaustive proof that every reader, allocator, copy, serializer or UI path has been found. In particular, dataset IDs are not native array indices: use the receipt's separate `nativeOrdinal` and `datasetID` fields.

## Primary Item choice and the socket eligibility chain

The primary `Item/Allocation` binder is **2290F60**. It reads `Allocation`, compares against the 43 names at **52CD630**, and writes a **WORD at Item property data +10**. `[NONE]` yields `FFFF`; unknown names retain the prior/default value. **2292F00**, recorded in the earlier registry audit, is a different reader: the leading Allocation WORD of an AllocationIcons row. Finding one enum reader does not establish that the main Item field has been extended.

The relevant native property getters are **20249E0**, property ID `2E1` (Item), and **2024CE0**, property ID `2E4` (ItemContainer). These IDs and data pointers are grounded in the actual following consumer chain:

1. **2E9090**, `CItemSocketContainer::AddItem`, calls **2E9CD0** before inserting an item. On success it fills a runtime socket row; rows have stride `38` hex / 56 bytes, including item GUID at `+8` and ItemReference storage at `+10`.
2. **2E9CD0** checks socket index and socket-state conditions, resolves the proposed item's GUID to Item property data, resolves the container's asset GUID to ItemContainer property data, then calls **4018A0(containerConfig+18, itemData.WORD+10)**. Missing properties or an unset permitted-allocation bit reject the proposed item.
3. **4018A0** first compares the index against **2B / 43**. For a valid index it loads the QWORD at `mask + 8*(index>>6)` and tests the requested bit. For an index **>=43** it calls **22FDB0**, the existing `invalid bitset position` exception/failure path. This is not a normal false return. A fabricated new Item choice can therefore reach a bound failure even if its bit would physically fit in the first QWORD.
4. Additional gates follow mask admission: native allocations 17 or 8 call **31C6B0**; allocation 19 calls **31C720**. The receipt gives exact compiled names. Further checks use other Item fields and existing sockets, including mutually exclusive/duplicate-item conditions. Enlarging the allocation domain does not reproduce those category-specific semantics for a new value.

**1427320** is an additional complete consumer that resolves Item and ItemContainer data, reads Item WORD `+10`, and calls the same bounded **4018A0** on ItemContainer `+18`, followed by exclusivity/duplicate checks. Its outer UI/gameplay role is not assigned here. **2E8AB0** searches for an eligible socket through **2E8B70** (thunk to **68E0F20**), which applies proposed-move/occupied-slot checks and then delegates to **2E9CD0**. Thus the bound is involved in real placement/selection decisions, rather than only XML parsing.

The disassembly receipt for 2E9CD0 covers its first unwind extent, which includes the property resolution and mask call. Its complete 269-line consumer export establishes the later branches; no claim is made that the first unwind extent contains the whole function.

## Independently fixed mask layouts

| Record / binder | Verified layout and bound | Consequence of accepting ordinal 64 without relayout |
| --- | --- | --- |
| ItemContainer / **2295700** | SocketCount DWORD `+10`; SocketAllocation QWORD `+18`; SocketScope WORD `+20`; SocketScopeRadius DWORD `+24`. Names and accepted mask indices are bounded by 43. | The second mask word starts at `+20`, overwriting SocketScope and following fields. Initial clearing currently covers only QWORD `+18`. |
| ItemCategories row / **2298A30** | CategoryAsset DWORD `+0`; ItemTypes QWORD `+8`; ItemCategory DWORD `+10`; row stride `18` hex / 24 bytes. Names and accepted mask indices are bounded by 43. | The second mask word starts at `+10`, overwriting ItemCategory and trailing row bytes. |

Both binders compute the mask word as `base + 8*(ordinal>>6)` and bit as `ordinal&63`, after domain validation. The generic-looking calculation is not evidence that a second word was allocated. Signed WORD `-1` is the skip sentinel, separate from the out-of-range path.

The **2299010** ItemCategories owner permits a dynamic number of category rows, but copies each row with its fixed 24-byte layout: CategoryAsset DWORD, one QWORD mask, ItemCategory DWORD. **2298DE0** supplies a zeroed 24-byte default singleton. Adding category rows is therefore a different operation from adding ItemAllocation values. A wider mask requires coordinated record stride, copy and default changes; changing only token lookup and bit writing leaves established copies incomplete. This audit does not identify the complete runtime application chain for this category-filter mask.

## A 43-row array fails before the 64-bit boundary

The **2293EF0** ItemBalancing binder contains `AllocationText`, indexed by the same compiled names with an explicit **i < 43** loop. Each row is an inline pair:

- Text DWORD at `record+170+8*i`.
- ItemSearchText DWORD at `record+174+8*i`.

The 43 rows occupy `[+170,+2C8)`. At **+2C8** the same object already stores the dynamic `AllocationIcons` vector (`begin/end/capacity` at `+2C8/+2D0/+2D8`). Merely increasing the loop to 44 would place the new text pair at the vector's begin pointer. The vector's individual icon rows are parsed by **2292F00** and have stride `10` hex / 16 bytes; that vector does not make the preceding inline array dynamic.

This establishes an independent layout barrier even for the first new ordinal 43, while the two QWORD masks could physically still represent that bit. Full object sizing, all constructors/copies and all presentation readers remain outside this bounded audit.

## What the actual socket save path stores

The ItemContainer property codec **104A840** handles a `SocketContainer` node and delegates to **10B64B0**. The latter serializes `SocketItems`, `IncidentBuff`, `ActivateEquippedItems`, `ExternalSocketBuffs`, `ShipMaintenance` and `Hitpoints`. `SocketItems` and `ExternalSocketBuffs` both use **40A2A0**.

**40A2A0** reads a variable element count, resizes through **401D50**, and walks elements at stride `38` hex. Its write branch delegates to **439310**, which walks the existing vector with the same stride. Both directions reach the entry wrapper **45C520** and complete entry codec **4A2950**:

| Saved field | Runtime row offset |
| --- | --- |
| GUID | `+8` |
| ActivationTime | `+20` |
| Locked | `+30` |
| DeleteAfterCooldown | `+31` |
| IsActivated | `+32` |
| EffectDuration | `+28` |
| ItemReference | `+10`, nested codec **40A190** |

There is **no direct Allocation ordinal field in this fully examined entry codec**. The normal AddItem eligibility path instead resolves the saved/proposed item's GUID into current asset data and reads the Item Allocation WORD there. This is useful evidence against assuming that enlarging this enum necessarily requires widening a direct Allocation field in every socket entry.

It is **not** proof of complete save compatibility: the nested ItemReference codec, all other save domains, enum-indexed caches and the complete postload revalidation/order were not exhausted. The shown vector load calls the entry codec, not the normal AddItem eligibility function. This audit therefore does not claim that every restored socket is revalidated through 2E9CD0, nor that changing an installed item's allocation preserves all prior state.

## Implications for a future extension audit

Reusing an existing `ModN` allocation exercises an already compiled name/ordinal; adding a genuinely new name crosses the native 43-entry contract. Before an implementation can be accepted, its feature audit must account for at least:

- Every relevant name-to-choice/flags reader, including primary Item, container mask, category mask, icons and balancing text; stable ordinal/sentinel handling and old-save interpretation.
- The actual **4018A0** bound and its callers, plus allocation-specific branches whose behavior should be preserved or explicitly chosen.
- The fixed **43 x 8-byte AllocationText array**, adjacent vector and owning-object constructors, allocation, inheritance/copy and readers.
- For a domain above 64: both verified mask record layouts, their defaults, copies, strides and all accesses, rather than an increased compare constant alone.
- Save/load, network and runtime validation paths not covered here. The selected socket codec is a concrete boundary, not a global serialization guarantee.

No blanket capacity statement for other enum categories follows from these findings. No patch offset, replacement layout or implementation proposal is approved by this documentation-only audit.
