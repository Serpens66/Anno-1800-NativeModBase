# ItemAllocation mask width: concrete owning layouts and lifetime

This additive audit closes concrete owning-layout and lifetime dependencies for the N>=65 stage of the [ItemAllocation specification](enum-itemallocation-specification-20261215.md). Read it with the [cross-category specification](enum-extension-specification-20261215.md) and the [earlier capacity](enum-itemallocation-capacity-20261215.md), [restore](enum-itemallocation-statechains-20261215.md) and [owner](enum-itemallocation-expansion-20261215.md) audits. Historical chapters and pins remain unchanged.

Exact original Ubisoft SHA256 was freshly rechecked: `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`; RVAs use image base `140000000`. The [receipt](../reference/enum-itemallocation-mask-width-20261215.json) pins136 current read-only Binary Ninja pages for128 functions, independent original PE/Capstone witnesses, factory cases, selected data and compiler EH actions. Raw work is local-only under `ModDrafts/Enum-Specification-20261215/out/participants/`, with prefix `itemwidth-`; user-supplied paths resolve through [setup](../setup.md). No game/save/network/native implementation was executed or changed.

## A coherent inline width contract

Let N be vocabulary count, W=ceil(N/64), delta=8*(W-1), with checked size arithmetic. The first second-word index is ordinal64, hence vocabulary count65. One concrete inline representation can preserve the mask start while moving the following fields:

Object offsets and unprefixed native size literals below are hexadecimal. Counts and explicitly stated24/32-byte row sizes are decimal; the formulas use byte counts.

| Owner | Current | Parametric inline layout |
| --- | --- | --- |
| ItemContainer data | size90, mask at18, one word | size90+delta, W words at18; every old field at offset>=20 moves by delta |
| ItemCategories row | size18/24, CategoryAsset DWORD0, mask QWORD8, ItemCategory DWORD10 | CategoryAsset DWORD0; W words at8; ItemCategory DWORD(8+8W); stride R=align8(8+8W+4)=16+8W |
| ItemFilter data | size30, vector header10/18/20, infotip DWORD28 | Remains30 with the same header and infotip addresses when the separately allocated row buffer uses strideR |

These are derived representation contracts, not an implemented patch or a claim that arbitrary N fits all signed-index/codec contracts. An out-of-line mask would require its own element ownership/copy/destructor specification; it cannot be substituted for an existing scalar without changing its users.

Every mask operation uses precisely W words. Keep unused tail bits N..64W-1 zero; category wildcard means OR of all W mask words is zero, excluding CategoryAsset, ItemCategory and padding. Native defaults and explicit flags clears must initialize high words before a full-word copy or wildcard test can read them.

For the first concrete width crossing, N=65 gives W=2: ItemContainer size0x98, mask words+0x18/+0x20, SocketScope+0x28, radius+0x2C, InitSocketItems header+0x48, InitSlotItems header+0x60, string pointers+0x78/+0x80 and final UnsocketSound+0x94. The category row becomes32 bytes: mask words+0x8/+0x10 and ItemCategory DWORD+0x18. ItemFilter itself remains0x30 bytes. These values make the layout change reviewable without selecting any new dataset IDs.

## ItemContainer's entire following layout

The named parser2295700, inherited/default reset22954A0 and clone22968B0 agree on the following typed fields. Original operand widths, rather than inferred pointer types in Pseudo C, establish the sizes:

| Old offset | Field and width |
| --- | --- |
|10|SocketCount DWORD, before the mask and unchanged by the inline policy|
|18|SocketAllocation QWORD, becomes W QWORDs|
|20|SocketScope WORD|
|24|SocketScopeRadius DWORD|
|28|SocketScopeRadiusOverlapCategory WORD|
|2A|UnlimitedSlotCount BYTE|
|2C|SlotCount DWORD|
|30|UnlimitedStack BYTE|
|34|StackLimit DWORD|
|38|CanStoreProducts BYTE|
|40/48/50|InitSocketItems vector begin/end/capacity; DWORD elements|
|58/60/68|InitSlotItems vector begin/end/capacity; eight-byte Item/StackSize pairs|
|70|EmptySocketIcon owned UTF16 pointer|
|78|EmptySocketItemNonModifiable owned UTF16 pointer|
|80/81|SpawnsFlotsam / FlotsamNoRadius BYTEs|
|84|FixedSlotContent DWORD|
|88/8C|SocketSound / UnsocketSound DWORDs|

Both ordinary factory and clone allocation are concrete. The factory case starts1FEDFFF, loads90, allocates through43D2088 and calls2295390 at1FEE013. Clone22968B0 independently loads90 at22968C8. Constructor2295390 initializes the mask and the owned subviews; its zeroed range40..7F contains both vector headers and both string pointers. Growing only the allocation or only the mask clear leaves those initialization addresses wrong.

Reset22954A0 first resolves inherited data through2296830. The inherited arm copies each scalar, copies the single old mask QWORD and deep-copies vector40 via20A63A0, vector58 via20A8350 and strings70/78 via209B780. The no-parent arm clears the old scalar mask, resets each vector end to its begin while retaining capacity, releases the two owned strings, and initializes the trailing flags/values. Original22955F1 clears WORD80 (both flags),22955F8 clears QWORD84 (FixedSlotContent and SocketSound), and22955FF clears DWORD8C. A multiword reset must initialize/copy all W words and move all these addresses consistently, retaining the actual field defaults and container lifetimes.

Clone22968B0 repeats construction, typed scalar copies and deep copies independently. Destructor2295430 releases string78, string70, vector58 through82590, then vector40 through94E00. Deleting wrapper22953F0 then frees the owning allocation. These vector element representations do not themselves become wider because the ItemAllocation mask grows; their **subview addresses within ItemContainer** move.

### EH is a separate size/address dependency

The original FH4 maps contain concrete cleanup funclets. Constructor cleanup4D87480 adds40 before94E00;4D65FD0 adds58 before82590;4D8B940/4D9B6D0 add70/78 before343FA0. Destructor has corresponding4C37E10/4D2A8F0/4D8A9E0/4D9B6E0. Clone's4D8E340/4D9B720/4D9B730/4D9B740 use the same subviews of its partial owner. **Clone cleanup4D25CF0 loads size90 intoEDX and calls43D2080** on the partially allocated owner. All owner-relative subview additions need delta; the clone failure deallocation size needs90+delta. Changing only normal destructor code would leave these exceptional paths wrong.

The EH manifest retains every state/action/frame offset for17 selected owning routines, with14 FH4 maps and the decoded kind3 forwarders. It distinguishes compiler frame offsets from offsets within the owning object. An enlarged stack temporary may change the former; expanding the inline mask changes the latter. No global exception helper is an appropriate patch target.

## Category-row defaults, inheritance, copies and growth

2298DE0 supplies the default row at static6425AA0, guarded by6425A98. Its first construction initializes CategoryAsset, mask and ItemCategory to0 and registers4E9D2C0. Original4E9D2C0 is `ret 0`: it has no element resource teardown. Padding is not an extra meaningful field. A wider inline row remains POD, but its actual default storage and all field initializations must cover R bytes/meaningful fields without overwriting neighboring globals.

Owner2299010 clears the logical vector when ItemCategories is explicitly present. Each entry selects either the row default or a bounded InheritedIndex into its parent vector. It copies DWORD0/QWORD8/DWORD10 into the destination, advances end by18 and calls row binder2298A30 on end-18. The binder preserves the prepopulated mask when ItemTypes is absent; an explicit ItemTypes value clears the existing mask and parses its flags. Thus omission, explicit empty flags and inherited rows are distinct states to preserve. Multiword inheritance/default/explicit clear must cover every word, and all row indexing/end arithmetic must use R.

Both native flags setters already calculate a word index:22958D4 shifts the admitted ordinal right by6,22958D8 forms base+8*wordIndex, and22958E7 ORs the selected bit into ItemContainer+18. Row binder2298BE5/2298BE9/2298BF8 does the same at row+8. The existing per-index43 guards are22958CA and2298BDB; name-search count guards22958A3/2298BB6 are separate. Therefore the addressing mechanism can express a second word, but the current one-QWORD clears22957A7/2298AB4, physical layout, copies/defaults and43 admission do not supply that word. Updating only a shift would not solve this boundary.

ItemFilter ctor2298EE0 installs its typed table and zeroes the three header pointers at10/18/20. Reset2298FB0 assigns from the parent vector through22EE6B0 or clears logical end and infotip. Clone22995F0 allocates30, initializes that same header, copies rows and infotip28. Normal destructors2298F10/2298F70 and deleting wrapper22996A0 destroy the buffer throughD6240; the wrapper's object-size30 remains correct under the inline-row policy. Its actual factory constructor call is recorded separately in the receipt.

22EE6B0 jumps to **7780600**, whose three assignment branches independently embed the row geometry:

- source count <= destination size: copy the three fields with24-byte increments, then shorten end;
- size < source count <= capacity: overwrite existing elements, construct the remaining three-field rows and extend end;
- source count > capacity: check the count limit, choose max(requested,capacity+capacity/2), free/reset the old buffer, allocate capacity*24 and copy the rows.

Its original encoded reciprocal evaluates to2AAAAAAAAAAAAAAB, the selected divide-by24 form. Physical copy increments and capacity scaling independently confirm the row size. The protected source value is not proposed as a global patch. All three copy branches need full W-word mask copies and ItemCategory's new address; byte counts, reciprocal/count arithmetic and maximum representable capacity need R. The self-assignment checks at typed callers must remain coherent.

**22E87E0** is insert/grow. It checks oldSize against0AAAAAAAAAAAAAAA, chooses max(oldSize+1,oldCapacity+oldCapacity/2) with overflow handling, allocates capacity*24 via53EE0, constructs the inserted row first, copies prefix/suffix or all preceding rows, then frees the old allocation and publishes begin/end/capacity. Constructing the inserted row before moving/freeing old storage preserves a source row that aliases the old buffer. A replacement must retain that ordering and copy all W words.

Its concrete arguments are vector-header pointer, insertion-position pointer and source-row pointer; it returns the inserted row's address. The result/index arithmetic must use R as well.22EE6B0/7780600 instead receives destination header, source begin and source end for assignment. Header capacity/end count category rows, independently of the N allocation names represented by each row's mask.

**D6240** derives allocation bytes as capacity*24, not logical size*24, frees it and zeroes the three header pointers.53EE0 uses ordinary allocation below1000 bytes; larger allocations reserve an extra27 bytes, align to32 and store the true allocation at begin-8. Both growth and cleanup recover that pointer and validate its distance. R must flow into allocation-byte calculations, the1000-byte branch, the checked size limit and sized free. Do not globally change these generic helpers or the common allocator.

Growth22E87E0 has no element-destructor EH actions: the audited row fields are POD. ItemFilter clone EH4C0A450 frees30;4C18750 adds10 and invokesD6240 on the partial owner. Destructor22996A0 has a pointer-to-owner cleanup2298F70. Widening inline mask words does not create per-element heap ownership, but it does change row-buffer deallocation geometry.

## Another actual owner: runtime UI filter construction

**27143F0** is a necessary additional construction/copy surface. It resolves a source ItemFilter, copies the first two source rows using+18, and builds additional temporary rows with CategoryAsset, zero ItemTypes wildcard and ItemCategory. It uses three of the four direct22E87E0 call sites; the fourth is2299010. Its fast append paths independently copy DWORD0/QWORD8/DWORD10 and add18. Its temporary row layouts and source stepping need R and W-word zeroing.

It also allocates a30-byte runtime ItemFilter variant, installs52E4A28, copies its completed row vector through22EE6B0 and transfers infotip28. The variant's size remains30 with an external row buffer. EH4CA0300 frees that owner;4DBA510 invokesD6240 at owner+10; a pointer-to-owner action invokes2298F70. These runtime paths would remain broken after changing only XML binder/default/clone code.

## Concrete following-field consumers and newly found mask gates

A whole-EXEC direct transfer census finds94 calls to ItemContainer getter2024CE0 (typed property2E4),13 to ItemFilter getter20194E0 (JMP7299EB0, current encoded selector22C), four insert/grow calls and three copy-proxy calls. These and the three selected constructor/default/binder calls are117 original pdata-owned sites. The actual implementations7299EB0/7780600 have only the two expected direct JMP thunks in this front; both outside-pdata thunks were independently byte checked. Split starts were resolved before selected decompilation/pagination. The typed-reader ledger records the complete discovered direct-owner front and qualifies lexical pointer candidates separately from original field contracts.

| Consumer | Concrete relocation dependency |
| --- | --- |
|2E4C70,2E4FC0 and forwarded2E4C20|UnlimitedSlotCount2A, SlotCount2C, UnlimitedStack30|
|2E6BC0 /2E6CB0|StackLimit34 / CanStoreProducts38|
|1518820|InitSocketItems begin40/end48; forwards the data record to2E4CE0|
|2E4CE0|InitSlotItems begin58/end60, eight-byte pair stepping|
|1057880|SocketScope20 and radius24; scope/radius also forwarded by2EA910|
|B2F820|Scope20 and overlap category28|
|23FCCD0,284E8B0|UTF16 pointer fields70/78 used for empty-socket presentation|
|104D760|FlotsamNoRadius81|
|1057DB0,1057E70 and others in the ledger|FixedSlotContent84|
|68E2B00|SocketSound88 / UnsocketSound8C fallback to Item's own sounds|

Two additional allocation gates are genuine new findings beyond the earlier Item chapter's three named readers:

- **2F6680** resolves runtime container and ItemContainer data separately, rejects Item Allocation>=43 at2F67BA through22FDB0 and tests data mask18 with word-index/bit-index addressing at2F67CC. Its runtime predicate104D590 receives the runtime property, **not** the data record; they must not be conflated by a text-only variable search.
- **ADB510** resolves ItemFilter and filters two item lists. Both category loops have their own43 gates (ADB66F/ADB797), mask8 test, zero-mask wildcard handling, ItemCategory10 check and24-byte row advances (ADB6DE/ADB807). Both loops need N/R/W, including all-word wildcard semantics. Earlier245FBC0 and icon/equip readers remain independent surfaces.

ADB510 passes the row address to914AC0, but that does **not** introduce another full-row owner:914AC0 hashes exactly the four CategoryAsset bytes, compares a DWORD key and allocates a30-byte node with DWORD key10 and vector value18. This key/value node does not need to grow merely because the source row's mask grows.

Fixed legacy bit tests (e.g. low-word policy bits in73C4F0,104C8B0,18C8E30,284E8B0,CFCF40) retain their old meanings and low-mask address. New allocation names do not automatically inherit those explicit old behaviors. Generic mask reads, full-mask zero tests and copies must instead process W words.

## Exact source limits and integration requirements

This closes concrete owning layouts, normal/default/inherited/clone/grow/destruct paths, selected compiler EH and connected field consumers for the inline width stage. It does not certify arbitrary indirect aliases, derived constants, native caches or game/save/network acceptance. The separate2298E60->77015B0 entry yields protected arithmetic/opaque Pseudo C with unreliable incoming parameters; no new default-XML writer is asserted from that output. The positive default contract above comes from2298DE0 plus the named row binder and owner inheritance, without claiming that all possible external default mutation is absent.

The two new reader groups, runtime27143F0 owner and exact normal/EH size/address/row-stride sites belong in any implementation manifest. Required future checks include N64/65, bit63/64, inherited high words, explicit-empty versus absent flags, all-zero/all-word wildcard, cloning both owner variants, in-capacity/reallocation growth, aliasing insertion, large-allocation threshold behavior, exceptional partial-owner cleanup and every relocated following field. No tests in a game or implementation were performed.
