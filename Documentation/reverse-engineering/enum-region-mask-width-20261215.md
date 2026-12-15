# Region: physical mask expansion, owning lifetimes and derived state

This additive specification extends the [Region specification](enum-region-specification-20261215.md), revision8, for the physical width stage N>=33. Its 55 schema bindings, eight-name registration, ordinal/ID distinction, fixed-array owners and independent Choice contracts still apply. The present chapter supplies mask-bearing owners, field boundaries, allocation/copy/default/cleanup contracts and actual mask propagation. These are coordinated static requirements, not an implementation or runtime acceptance certificate.

Exact input is original Ubisoft Anno1800.exe21.35902.2.34203, SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base140000000. Addresses, offsets and structure sizes are hexadecimal; N/W and stated counts are decimal. Read-only Binary Ninja exports and independently decoded original PE bytes support the [receipt](../reference/enum-region-mask-width-20261215.json). No game, native-body, save, multiplayer or patched implementation test was run.

## Current source precedence

Revision8 and its historical receipts remain byte-for-byte unchanged. Their `maskBindings` checkpoint descriptions retain provisional earlier frontiers; these strings are not the current investigation status. Revision8 `currentBindingDispositions` and the present width ledger supersede those checkpoint descriptions explicitly:

| Historical checkpoint | Current positive contract |
| --- | --- |
| RandomIsland generation filter still open | Property1C7 -> SourceInfo -> metadata+60 -> request+4 ->6D5A480 is connected; mode-dependent empty-mask fallback and eight-iteration intersection are documented below. |
| ResourceSetCondition only early117DBB0 test | Property1C8 mask+14 reaches6D5A480, plus the separately derived cache maps. The matcher has a real eight-Region loop and DWORD word addressing. |
| AI limits remain open |18C2BF0 filters source1C-byte rows and projects mask-free18-byte runtime records; source row geometry, default collision, vector copy/growth/free are connected. |
| Economy consumer remains open | Primary schema explicitly says the notification gameplay code was commented out. Retained authoring/parser/default/row lifetime is relevant; no reactivation is prescribed. |
| Product under review |15D2740->6DCAEC0 membership uses Property316 mask+30; tail fields and separate ProductionRegions Choice vector have their own layout/lifetime requirements. |

The representation specified here is a DWORD-word sequence with alignment4: W=ceil(N/32), B=4W, word index ordinal>>5 and bit ordinal&31. This is an explicit ABI choice preserving the observed native indexing family. It is not a claim that a host `std::bitset<N>` or QWORD representation has that ABI. Logical N admission, parser name count, WORD signedness, padding, and physical mask width are separate requirements. Eight-name limits must change even when N<=32 does not require more mask bytes. No zero-mask wildcard policy is introduced.

## Width model and alignment-sensitive layouts

Under the DWORD-word model, W=ceil(N/32) and B=4W. Existing word indexing is ordinal>>5 with a four-byte word stride. All numbers in the layout formulas below are hexadecimal except N and stated counts.

| Structure | Existing size, B4 | Inline layout formula | B8 / N33..64 |
| --- | --- | --- | --- |
| RandomIsland property |48| BaseName pointer P=align8(22+B); Label pointer L=align8(P+14); size L+8 | P30, L48, size50 |
| ResourceSetCondition property |38| Label pointer L=align8(28+B); size L+8 | L30, size38 |
| SourceInfo descriptor |60| First SSO S=align8(15+B); second S+20; size S+40 | S20, size60 |
| IslandMetaInfo |118| SourceInfo embedded at60; following block moves fromC0 by S-20; size118+(S-20) | BlockC0, size118 |
| Matching request |38| Mask at4; SSO S=align8(14+B); size S+20 | S20, size40 |
| AI limit row |1C| Mask at0; size B+18 | size20 |
| Economy notification row |18| Mask at8; size B+14 | size1C |
| Derived metadata map node |18| Key10, mask14; uniform node size align8(14+B) | size20 |

At B8, existing padding absorbs growth before ResourceSetCondition's pointer and SourceInfo's SSOs, although their intervening scalars move. At B=C, N65..96, ResourceSetCondition's Label moves30->38 and size38->40; SourceInfo SSOs move20/40->28/48 and size60->68; IslandMetaInfo then grows118->120. A blanket +4 adjustment of every later member is incorrect. RandomIsland grows already at B8. These formulas do not remove independent WORD/signedness or logical-count limits.

## RandomIsland: property lifetime and source descriptor

Property1C7, getter2012FE0, name slot5F05F68, factory1FEBB42 and vtable52ECC00 join ctor23547A0, delete2354800/destroy2354840, reset/inherit23548B0, XML2354A00 and clone2355930. Factory and clone allocate48; normal destruction uses unsized free.

Existing fields are FilePath owned UTF16 pointer10, IslandRegion DWORD18, Difficulty DWORD1C, Type DWORD20, ThirdPartyParticipant WORD24, BaseName owned character pointer28, SubRegion DWORD30, Rotation WORD34, AvoidIslandMoving BYTE36, GameType DWORD38 and owned Label pointer40. For B8, the mask occupies18..1F; followers become Difficulty20, Type24, ParticipantWORD28, BaseName30, SubRegion38, Rotation3C, Avoid3E, GameType40, Label48; allocation50. FilePath10 stays. Reset/inheritance/XML/clone must process the complete mask and preserve shifted non-Region domains. The existing eight-name parser and its separate eight-value bit bound both need expansion.

Clone EH action4C81EE0 frees48. Member cleanup4D8DFC0 addresses FilePath10,4CC8EA0 BaseName28 and4D60DA0 Label40. Frame-held member addresses must be generated from the new bases. Factory state455 selects4C8FFD0, a sized48 cleanup shared by28 factory states; changing that shared action globally for one property's growth is not a scoped implementation.

1175DE0 converts RandomIsland into SourceInfo: Region DWORD0, SubRegion4, Difficulty8, TypeC, GameType10, Participant WORD14, Rotation WORD16, Avoid BYTE18 and SSOs20/40. Independent ctor1175D60 initializes leading fields and both strings, including BaseName `pre_placed`. Its leading clear does not prove that Rotation/Avoid are universally zero; the asset-copy path writes them explicitly.

At B8, SubRegion/Difficulty/Type/GameType move to8/C/10/14, Participant/Rotation/Avoid to18/1A/1C. Both SSOs and descriptor size60 stay. Copy1175DE0 must transfer all mask words. SSO EH actions4C0E4D0/4C25F10 and4C3B010/4C77020 address20/40; these remain valid at B8 but move when S changes.

## ResourceSetCondition: mask and adjacent independent domains

Property1C8, getter20130E0, name slot5F05F70, factory1FEBB63 and vtable52EBC10 join ctor236DB70, delete/destroy236DBB0, reset236DC10, XML236DD10 and clone236EBB0. Existing size38 contains Priority DWORD10, AllowedRegion DWORD14, AllowedIslandType18, Difficulty1C, ResourceAmounts20, GameTypes24, Size28 and owned Label pointer30.

For B8, mask14..1B moves Type/Difficulty/ResourceAmounts/GameTypes/Size to1C/20/24/28/2C; Label30 and owner38 stay because old padding2C..2F is consumed. The scalar reset starting10 grows from1C to20 bytes; inheritance/clone transfers must cover the whole mask and shifted independent fields. At B=C, the pointer and owner also grow. Factory state456 selects4CCAA90, shared by46 factory states. Clone EH4C0C8B0 frees38; member cleanup4D886A0 addresses Label30. Their B8 geometry stays, rather than receiving an unjustified blanket size increase.

## Metadata, request construction and actual intersection

116CE00 constructs IslandMetaInfo118 and SourceInfo at+60.116C450 copies its fields individually: old Region60, SubRegion64, Difficulty68, Type6C, GameType70, ParticipantWORD74, RotationWORD76, AvoidBYTE78 and SSOs80/A0. At B8, mask60..67 is followed by68/6C/70/74, WORD78/7A and BYTE7C; SSOs80/A0, following blockC0 and allocation118 remain. The two synchronous/asynchronous118 allocations in1185350 therefore still fit, while their scalar/copy contracts change. At later B stages, destruction116CF30, following containers and EH bases move with S. No extra storage is invented by assuming that metadata must grow at N33.

1173210 builds the matching request from actor.MetadataPointer+40. Existing request fields are WORD0, Region DWORD4, SubRegion8, TypeC, Difficulty10, GameType14 and Label SSO18. At B8, followers becomeC/10/14/18 and SSO20, size40.117DBB0/117E9F0 stack storage, captured member addresses and string unwind cleanup must match; this is not one heap allocation per mask word.

When actor BYTE+F4 is zero,1173210 copies metadata directly. Otherwise a nonempty mask takes precedence; only an empty mask and RegionWORD!=FFFF produce a fallback bit, currently behind a >=8 failure. The original emptiness test, R14D carry and reload are DWORD-wide. The same frame+40 slot is reused later for other mask domains. A wider bound or second OR alone loses high words: preserve the entire mask across this reuse, test complete-mask emptiness and copy all words. Existing nonempty spare bits suppress fallback; do not silently introduce a wildcard or new normalization policy. Incoming RegionWORD is sign-extended; unchanged signedness rejects ordinals from32768 independently of mask capacity.

Actual matcher6D5A480 already computes index>>5 at6D5A519 and tests DWORD condition+14+word*4 at6D5A526 against DWORD request+4+word*4 at6D5A52D. Its Region loop still stops at8,6D5A537. Under B8, both mask bases stay, but its Type/Difficulty/GameType/Size/Label loads must follow the two different shifted layouts. Independent6/2/3-domain loops do not grow. Original protected-function ranges include opaque/unreachable bytes; selected decoded blocks are not a claim that every byte is ordinary executable helper logic.

117DBB0/117E9F0 also apply their own Region<8 gate, Condition14 test and ResourceAmounts20 access; the latter moves24 at B8.995BA0 reads ResourceAmounts20 and a specific Region bit2; retain that bit's meaning rather than treating it as an all-Region loop. Request SubRegion is carried but not compared in this particular matcher; this is not a whole-program unused-field claim.

## ConstructionAI: limit rows, effective default and mask-free projection

Property2C8 embeds EconomyRules at88. Its LimitBuildingsPerIsland vector headers150/158/160 are property+1D8/1E0/1E8. Widening these out-of-line rows alone leaves the headers and owner12B0 unchanged; the base specification's independent fixed Region arrays can relocate them in a combined change.

The original1C-byte row holds maskDWORD0, BuildingGUID4, CountTiny8, CountHugeC, HugeRelative FLOAT10, TinyRelative FLOAT14 and ForbidSettling BYTE18 plus padding. At B8, followers become8/C/10/14/18/1C, size20.217F4F0 handles the eight-name mask parser independently;217FB70 uses InheritedIndex, stride1C and seven-DWORD row copies before append2213800. Missing input preserves the copied default; present input clears and replaces the mask.

217F8D0 provides effective default6420338, guard6420330, initially clearing19 field bytes.2189C20->2181130 reapplies EconomyRules/ContainerValues/LimitBuildingsPerIsland through217F4F0. The next default guard is already6420354, from217F960, followed by record6420358. A20-byte row at6420338 would overwrite that guard: relocate the backing default and its references coherently.

Top reset218AF40 and clone218D2D0 use2181040->221BD50. Its byte-length/1C arithmetic, max_size0x924924924924924, 1.5x capacity policy, count*1C allocation, seven-DWORD transfer and stride1C all belong to the typed row. Growth2213800 has the same geometry. Dtor217FAC0 uses2AD6B0, whose old1C-based capacity reconstruction chooses the4096-byte aligned-allocation header path. At new stride20,128 rows occupy1000 hexadecimal bytes, exactly4096 decimal; old1C rounding can misclassify that boundary. Scope a replacement helper/arithmetic to this type; other old1C types may share the existing helper.

Runtime consumer18C2BF0 iterates source1C rows, rejects Region>=8, tests word[index>>5] bit(index&31), then reads the old GUID/count/float/Boolean offsets. It projects matching entries into child vector60/68/70 with18-byte rows: GUID, two counts converted to FLOAT, two relative FLOATs and Boolean. The Region mask is not copied. This destination row does not grow solely because the source mask grows; source stride/offsets and admission do. The independently eight-child runtime owner still needs N slots.

Rows are POD without owned heap members. Growth FH4 has two Kind0 actions; copy221BD50 has no registered function EH action. No word destructor is introduced. Existing property/EconomyRules vector-header cleanup remains at its base for a mask-row-only change and relocates when a combined fixed-array change moves that header.

## EconomyFeature7: retained inactive authoring row

The correct owner is property2FF, sizeA0, vtable52D74E0, ctor21EEC00, delete21EEC80, reset21EECF0, XML21EEDE0 and clone21EFAB0. Property2A9 is ExpeditionFeature and is excluded. AreaProductShortageNotifications uses dynamic headers68/70/78. Its18-byte row is ProductDWORD0, NotificationDWORD4, ExcludedRegionsDWORD8, ThresholdDWORDC, OnlyTriggerWhenTrendIsNegativeBYTE10 and RequiredBuildingDWORD14. At B8, mask8..F shifts Threshold10, Boolean14 and RequiredBuilding18, row size1C; ownerA0/header68 stay.

Default21EE760 initializes row6423310, guard6423308;21EE860 supplies the effective default and invokes21EE380. The original11-byte field clear plus RequiredBuilding14 is not a general row-size contract. Do not write a second word over old ThresholdC. XML21EEDE0 selects an inherited row with stride18 or this default, copies six DWORDs, then overrides it.

Clone/reset7626A40 uses byte-length/18, max_size0xAAAAAAAAAAAAAAA, 1.5x capacity, count*18 allocation and six-DWORD transfers. Append2216B70 has the same geometry and initializes DWORD8. DestructorD6240 reconstructs old18-byte capacities for the4096-byte allocation path. All typed row operations must use the new geometry and complete mask; no larger top header is required.21EE380 sign-extends WORD tokens, skips-1 and enforces a separate >=8 bound. The SelfRadius/Target/TargetRadius authoring placeholders are not Region aliases.

Primary properties-toolone explicitly says the notification gameplay code was commented out; both supplied EconomyFeature asset1010000 variants have zero explicit rows. This positively explains the inactive gameplay disposition. Retained parser/default/copy/growth/free still need a consistent authored row format. Reactivation introduces new logic and is outside this specification; no active notification consumer is invented from absent xrefs.

## Derived metadata maps: owner, insertion and cleanup

DF030 allocates1608 and calls20365B0, which publishes global62D5050 and constructs40-byte map headers2D8/318.2040C60 accumulates ResourceSetCondition DWORD14 through20A1D40 (DWORD key) and20A31A0 (WORD key). Nodes have links0/8, key10, mask14 and original allocation18. Under the uniform B8 node model, allocate/init20 bytes, including both mask words, and adjust sizeof-derived max_size arithmetic. Preserve the two key widths. Bucket-pair16 and map-header40 are separate dimensions.

Guards97810/97890 unsized-free their saved node pointer. F8B70 frees bucket-pointer storage through5A200, walks node links and unsized-frees nodes and sentinel; its complete checked body has no18-byte stride, sized free or mask payload copy.2037450 explicitly applies it to both maps. Inline POD words add no destructor. Constructor sentinel allocations are18; include them in a uniform enlarged node type, or explicitly justify a distinct links-only sentinel representation. Do not globally patch size-agnostic cleanup.

The following section positively joins the leading Region headers and following-field copy. The separate map query disposition is producer-only reachability in the enumerated fronts; exact unresolved leaves and indirect/encoded alias limits remain explicit. They are not fabricated active consumers or permission to delete the maps.

## Six further flags owners and Building/UI transport

The six flags admit eight Region names and occupy one DWORD. Preserve the native DWORD-word family: W=ceil(N/32), M=4*W bytes, test word[index>>5] bit(index&31). Native readers already emit that multiword expression, but their eight-position bounds, initializers, clones, local copies and allocations remain independent contracts. A single QWORD is not an arbitrary-N solution.

| Schema / property | Mask | Original allocation/factory | Lifecycle RVAs |
| --- | --- | --- | --- |
| Building/AssociatedRegions /0x114 | DWORD+0x70 |0x158 /1FEA42F | ctor20771C0; delete2077250->destroy2077290; reset2077300; XML20775A0; clone2079060 |
| AnimalBase/AutoSpawn_Regions /0x12F | DWORD+0x30 |0x58 /1FEA7AA | ctor2061B50; delete2061B90; reset2061BF0; XML2061CB0; clone2062990 |
| ThirdParty/AllowedRegions /0x2CD | DWORD+0x10 |0x40 /1FEDD08 | ctor20FC880; delete20FC8C0; reset20FC920; XML20FC9A0; clone20FD470 |
| NewspaperBalancing/ActiveInRegion /0x1DF | DWORD+0x178 |0x180 /1FEBE5A | ctor22E0E00; delete22E0EA0->destroy22E0EE0; reset22E0F50 JMP777B930; XML22E1280; clone22E2810 |
| ObjectPool/Objects/Region /0x202 | dynamic row DWORD+4 | owner0x28 /1FEC2DD; original row8bytes | ctor230F6E0; delete230F710; reset230F770; XML230F7C0/row230F260; clone230FD50 |
| Product/AssociatedRegion /0x316 | DWORD+0x30 |0x78 /1FEE671 | ctor2334940; delete2334980; reset23349E0; XML2334B10; clone2335AC0 |

These are ToolOne typed owners. Their vtables are 52A4E90/52A5750/52BDA98/52E2EF8/52EEA50/52ED6A0. XML+8, reset+0x18 and clone+0x40 resolve to the table above. All six alternative property+0x10 slots are4EE00 (ret0, zero stack-pop adjustment, no mask read/write). The shared enum-toolone-initialization dossier owns staged/default/alternative Values dispatch. These individual slots are not a universal XML-only/cache/save absence guarantee.

### Building: actual DWORD, four-byte gap, then seven owned rows

Original2077206 initializes DWORD+0x70;20773CE/D1 and2079137/3A copy DWORD, despite PseudoC pointer arithmetic sometimes visually resembling QWORD. The next declared owned member is BuildingBlockPool+0x78, seven0x18-byte vector rows ending+0x120. Thus +0x74..77 is a4-byte gap in the checked field/lifecycle map. At N33..64, M8 can occupy this interval while retaining BuildingBlockPool+0x78 and ModuleParentType+0x150, provided ctor/default/inherit/XML/clone actually initialize and copy both DWORDs. This local option does not widen derived caches or transport.

For larger M, reflow the seven-row blockpool and all following fields, including VariationIcons vector+0x130, ModuleParentType WORD+0x150 and CreativeMode BYTE+0x152. Seven is a separate enum dimension. Normal2077290 and original FH4 cleanup destroy those same vector/array members; inline mask words do not own a heap allocation. Preserve the separate UniqueType contract if fields move.

A fresh original getter-alias front has10 positive mask sites in7 owners: A66C60,D150D0,EDDBC0,EE0A00(four sites),1002690,18C9110,2039C00. They are DWORD word-index accesses or the positive cache copy. A66C60 has two separate eight-iteration bounds while finding the first set Region for GoodValueBalancing. Exact sites remain in2007CE0-taint-discovery.json; bounded discovery is not whole-program alias absence.

### AnimalBase: tail reflow and nine actual mask readers

Ctor2061B50 clears a QWORD+0x2C, covering AmbientZones DWORD+0x2C and Regionmask DWORD+0x30. No-parent2061BF0 resets the pre-mask CFG vector and clears+0x2C..+0x50, then WORD+0x52; inherited reset/clone copy the mask as DWORD and preserve the resource-owning CFG vector through20A8510. A widened mask needs explicit M-byte initialization/copy, beyond that original composite clear.

Followers: UnitCountMin DWORD+0x34; UnitCountMax DWORD+0x38; RelativeProbability FLOAT+0x3C; AudioLoop DWORD+0x40; Scale FLOATs+0x44/+0x48/+0x4C; HappyDay BYTE+0x50; Restriction WORD+0x52. For a compact4-aligned scalar tail, D=M-4, data ends0x54+D and allocation covers align8(0x54+D). At M8 data can end0x58, still within original allocation0x58; followers nevertheless move. This is conditional manifest arithmetic, not implementation acceptance.

Nine positive readers with their own8 admission checks: EA48B0,EA5090,EA5D40,EA64B0,EA6D60,EA78D0,EA8AB0,EAD090,EAD7E0. Each reads DWORD[property+0x30+4*(Region>>5)] then bit(Region&31). Changing only EA48B0 misses eight users. The full getter front has19 calls/17 owners; non-mask users still matter when their scalar tail moves. Ambient-zone count2 is separate. Auxiliary EAAB70 sums pre-mask CFG-vector rows via+0x10/+0x18; F01130 inserts QWORD values, not whole mask/property records. Numeric/live-register escapes are qualified separately from typed alias proof.

### ThirdParty: WORD and aligned tail immediately follow

Mask+0x10 is followed by IslandPlacement WORD+0x14, Min/MaxReservedIslands DWORDs+0x18/+0x1C, ReservationPause64bits+0x20 and DecoBuildings vector+0x28..3F. Normal destructor and clone-failure cleanup act on that vector. A four-byte mask growth cannot blindly add4 to an8-aligned QWORD/vector layout.

For ordinary alignment, put IslandPlacement after0x10+M, align subsequent DWORDs to4, ReservationPause/vector to8, then size after the0x18-byte vector. At M8 this yields vector+0x30 and size0x48; all binder/reset/copy/destructor/EH offsets must agree. Inherited20FC920 resolves through20FD3F0 and copies the vector through20A63A0. Actual reader1187130 checks Region<8 then reads property+0x10+4*(Region>>5). A clear bit excludes the candidate; no zero-mask wildcard is inferred.

### Newspaper and Product: tail padding is not automatic capacity

Newspaper ctor22E0E00, reset777B930 and clone22E2810 initialize/copy DWORD+0x178. This is the last named field; four bytes remain to allocationend0x180. M8 can use that interval after widening all operations; larger M requires size>=align8(0x178+M), matching factory/clone/sizedfree. Preceding six-row objects/vectors are separate dimensions. Caller9AFE90 rejects Region>7 before passing property+0x178 to9D9900.

Product mask+0x30 precedes IsBusNeed BYTE+0x34; Max/MinBusDistance DWORDs+0x38/+0x3C; Penalty FLOAT+0x40; Attractiveness DWORD+0x44; Happiness WORD+0x48; ProductionRegions vector+0x50; BlockTransfer BYTE+0x68; Highscore FLOAT+0x6C; Hide BYTE+0x70. ProductionRegions rows are0x20 bytes with Region WORD+0 and an owned GUID vector+8 (23340D0), a separate Choice/ownership contract.

A conditional compact manifest: busBYTE=0x30+M; MaxDistance=align4(busBYTE+1); Happiness=MaxDistance+0x10; vector=align8(Happiness+2); BlockTransfer=vector+0x18; Highscore=align4(BlockTransfer+1); Hide=Highscore+4; total>=align8(Hide+1). At M8 vector+0x50/owner0x78 can remain while earlier scalars move; at M12 the vector moves. Update all actual loads, reset/clone copies and nested-vector cleanup accordingly. Positive membership15D2740->6DCAEC0 resolves2027EE0, rejects signextended Region>=8 and reads DWORD+0x30+(Region>>5)*4. Preserve its AL Boolean contract, not a fictitious mask-valued API. The152-owner getter front remains relevant to moved tail fields.

## Shared helper9D9900 must not become a global Region-N patch

9D9900 checks index>=8 and does DWORD-word lookup. Its four direct callers have different typed sources. 9AFE90 is Newspaper. 147B750 supplies cached Building payload+0x16C/runtime Region+C0. 106DC70 instead supplies MilitaryAI property0x2CB+0x3E0 and10782C0's object classification. 10782C0 returns fixed0/2/3/7, or1/6 after owner checks, otherwiseFFFFFFFF; it does not resolve Regionassets. 1AFD630 supplies a separate mask pointer and runtime Ship0x16F ->DDA410 ->WORD-table50FA638 mapping. Do not globally patch this shared8 into RegionN. Isolate/specialize the two Region uses or explicitly retain each separate typed domain. The other domains are not renamed speculatively.

## ObjectPool row/default/growth/copy and truncating local transport

Owner remains three vector-header QWORDs+0x10/+0x18/+0x20, size0x28. Its row is exactly8bytes: GUID DWORD+0, Regionmask DWORD+4, with no row-owned resource needing destruction. Reset230F770 and clone230FD50 both use2391900 (exactly two indexed direct sites); XML230F7C0 inserts through2388A70 (one site). They divide differences by8, allocate count*8, step/copy two DWORDs and enforce8-byte maxcount/scaling checks. Widen these as coherent typed row operations; owner0x28 is not row capacity.

For plain4-aligned inline rows S=4+M; M8 gives S12. Rebuild source/destination strides, growth bounds/scaling, byte-copy lengths and end/capacity bookkeeping. Do not globally change shared alloc/memmove primitives. Existing growth has trivial-element EH states, not a hidden per-row heap-mask destructor. Normal owner destruction frees its buffer. Out-of-line masks would introduce new deep-copy/cleanup ownership, not an already-supported ABI.

Scalar rowdefault is RVA0x64276F8, getter230F5E0, currently8byte storage. Actual effective dispatch:1FF13C0 originalcall1FF3840 ->230F660 originalJMP ->7809B90, which enters Objects, zeros the common row and invokes230F260. Per-row insertion chooses a valid Parent InheritedIndex or this effective default, copies the full original row, then invokes230F260. Widen/relocate the singleton safely too; effective default is not immutable zero.

Original230F3FD MOVSX RAX,R12W;230F401 CMPEAX,-1;230F404 JE skipsFFFF. Other admitted tokens pass the eight-position check and OR DWORD word[index>>5]. Field absence preserves the prepared row; presence clears before tokens. A larger table alone still encounters the old guard.

Runtime CB5310 recursively expands rows. It copies GUID/mask into separate DWORD stack locals, skips negative Region, rejects nonnegative Region>=8 and tests the local mask. It then recurses into another ObjectPool or appends only GUID to the output. A wider source row alone still truncates to32bits here. Specify a bounded M-byte value/reference transport, preserving recursion/negative behavior and GUID output. No row archive codec is inferred from recursion or XML VectorElement metadata.

## Building derived cache: independent allocation, copy, teardown

Writer18C9374 MOV EAX,DWORD[Building+0x70];18C9377 MOVDWORD[node+0x184],EAX. Allocator18EF2A0 allocates node0x1E0, key+0x10, payload+0x18 through1463580. Runtime ctor18C2020 separately allocates the same-size map sentinel. Payload is0x1C8; node mask+0x184 equals payload+0x16C. Next occupied node fields are WORD+0x188 and bytes+0x18A/+0x18B. There is no spare fullDWORD to widen this cached mask in place.

1463580's QWORD clear atpayload+0x168 covers adjacentDWORD+0x168 and the old mask+0x16C. Copy1489510 explicitly copies maskDWORD+0x16C and separately copies later fields/four small-vector groups+0x8/+0xB8/+0x148/+0x198. Destroy1489AB0 destroys those groups by their capacity rules. This is not a POD memcpy record. Widening requires a coherent payload layout, complete maskinit/copy, shifted later fields/vector, node/allocation/sentinel size and all copy/destructor/EH paths.

Map clear18EF920 destroys payload+0x18 via1489AB0 and frees rawnodes. EH18EFF10/18F07D0 handle constructed/raw nodes;18F8060 forwards payload destruction. The original EH manifest connects them to18EF2A0 and record constructors/copies. Do not invent a sizeddelete parameter for generic rawfree.

18C3330 returns an existing node's payload+0x18 or actual global fallback0x641AC68, independently calculated from18C3406 bytes488D0D5B78B504. Lazy1BB3200 also initializes a separate type-default singleton0x641B0B0, from1BB32B3 bytes488D0DF67D8604. This second singleton is not demonstrated as selected copy fallback there: copy source remains18C3330's return. Both1C8-sized static storage contracts matter if constructor/destructor access enlarged records. Atexit4E95F70/4E96090 forward their respective singleton pointers to1489AB0. These RVAs are within the image; no extra digit is concatenated.

Positive cached readers include18C9110,18CF230(Ornaments), and147B750(payload+0x16C/runtime Region+C0 through9D9900). Their local eight bounds and word accesses belong to the same contract. Source writer, clone/copy and admitted high-word read must agree; raising only guards loses new bits at the old DWORD copy.

## Twelve lazy UI owner types, second-record variant, actual archive

1BB3200 lazily constructs/copies a record and stores its validity BYTE atrecord+0x1C8. Concrete base UI vtable51BDFA0: deleting1A24370(observed sizeddelete0x208), archive+8=1BB2D90, reset+0x48=1BB2D00. Recordbaseowner+0x20, Valid BYTE+0x1E8, Blueprint+0x1F0. Prefix Result+0x10 and ConnectedToElectricity+0x18 precede the record.

Central factory/ctor1A50FA0, full623-line BN export, has19 selector cases. Twelve0..11 construct this cached prefix before choosing a derived vtable; seven other cases do not and are excluded. The structured class ledger pins all final vtables, allocations, deleting destructors and archive overrides:

| Case | Allocation | Final vtable | Delete | Archive |
| --- | --- | --- | --- | --- |
|0|0x238|51BD920|1A508C0|1BB3390|
|1|0x210|51BD628|1A50E60|1899C20|
|2|0x320|51BD538|1A50D70|1898AA0|
|3|0x280|51BDC50|1A50BC0|1BB87D0|
|4|0x280|51BD4C0|1A50D30|1898270|
|5|0x3C0|51BDA10|1A509C0|1BB5590|
|6|0x4B8|51BDBB0|1A50B40|1BB7100|
|7|0x278|51BDB38|1A50B00|1BB6850|
|8|0x398|51BDA88|1A50A30|1BB4310|
|9|0x248|51BDD40|1A50CE0|1897C90|
|10|0x228|51BDCC8|1A50C90|1897910(JMP1BB2D90)|
|11|0x218|51BD5B0|1A50DF0|1899830|

Case6 has TWO cached records: second atowner+0x248, validity+0x410. 1A50B40 destroys it before base cleanup;1BB7100 invalidates it on archive read. For record growth d, base Valid/Blueprint and derived fields move coherently. Case6's second recordbase moves after first growth; fields after both records and total owning size carry both growths. Uniform 'all allocations+d' misses this case. Some deleting paths use genericfree; do not invent a sizedfree literal in every class.

All12 archive overrides are exported and lead directly/through1897910 to1BB2D90. It archives Result, Blueprint, ConnectedToElectricity; on archive read BYTE+0x40 it destroys existing cacheowner+0x20 and clears Valid. It does NOT directly serialize Regionmask as another field. The checked cache is reconstructed from current configuration, while addresses of archived following fields must still migrate. This does not prove every world/network cache uses this route.

The12 tables contain83 distinct game callbacks in the selected native scope, including18 protected implementation targets. Their bodies are exported or independently decoded.6FC6860 is a genuine outside-pdata arithmetic leaf of7 instructions endingRET6FC6883; it reads moved owner fields+0x260/+0x254/+0x1FC/+0x1F8/+0x250. Missing BN function is not missing reader. Shared generic true/false/throw entries are not globally rewritten.

Direct frontiers, normalized through original CHAININFO roots: copy1489510 16sites/13owners; destroy1489AB0 58/40; lazy1BB3200 88/46. regionmask-cache-frontiers.json pins exact argument/return windows and prologue witnesses. Stack owners must reserve the selected new size and preserve following locals/homespills/unwind states. Derived heap owners must coordinate allocations, construction, tails, archives, cleanup and callbacks in the finite class ledger. Increasing one memset into the next object is insufficient.

## Inline implementation obligations and evidence boundary

For each configuration choose a complete W/M layout respecting actual alignment and identity. Carry M through initialization, inherited/effective defaults, XML reset, clone/copy and membership; normalize spare final-word bits coherently. ObjectPool additionally carries S through singleton, vector growth/copy and local runtime mask. Building carries M through source ->node ->recordcopy ->optional UI records, including the double-record case, globals, stack owners and EH/frame metadata. Cache invalidation on a selected archive path is not a new wire format or peer acceptance.

Keep other dimensions intact: BuildingBlockPool7, Newspaper six-row structures, UI19 selector cases, pointer-vector QWORD width, ambient-zone2, Product nested row0x20 and non-Region8 domains sharing9D9900. RegionWORD/asset identities, schema names and guards must agree; no65536 capacity is certified by WORD alone.

Future acceptance:31/32/33 and63/64 boundaries; absent/explicit/empty flags; Parent/default/clone; new-word initialization; Building/UI reconstruction and case6's second record; ObjectPool recursion/negativeRegion/inherited indices; growth and allocation failure; normal/EH cleanup; UI archive invalidation; old/new source mapping; unchanged non-Region helper users; deterministic peers. None was executed.

Original receipt currently has237 selected ranges/33008 decoded instructions plus122 reachable short outside-pdata CFG bodies/350instructions, six factory cases and owner vtables. Grouped18C9110 has4 undecoded tail bytes and1A50FA0 has1; these are explicit tail limits, not complete-linear-decoding claims. Positive writer/allocation instructions are in decoded bodies, backed by full selected BN exports. FH4 links71 selected owners to182 cleanup targets; frame-relative metadata is not member offset. Getter/callback discovery is finite, not mathematical whole-program absence. No new API or fixed implementation layout is accepted. Historical portable pins remain unchanged; root integrates this packet.

## Positive new result: the eight leading cache vectors really are Region indexed

The global metadata cache at `62D5050`, original allocation size `1608`, starts with eight vector headers of `18` bytes. The domain is now positively joined, rather than inferred from the constructor's count eight:

1. `7C0EC0`, `A94D80`, `B35990`, `B40E50`, `B44310` and `C642C0` obtain the active session through `E9320`, resolve its Region asset GUID through `890B20`, then registry virtual `+18`, then typed getter `20227E0`.
2. The getter's original selector is `2BF`, independently named **Region** in the existing property-selector receipt. Those callers load the property's **WORD+18** as the Region ordinal. Their missing-asset/property branch uses region1; an out-of-range resolved ordinal is separately rejected.
3. The header address is **cache + 18 * region**, not a GUID-indexed array. The original code forms region*3, then an eight-byte scale. The vectors contain **10-byte (hexadecimal, 16 decimal) records**, with a returned GUID32 at record+0 and a nonowning payload pointer at record+8.
4. Exact dedicated helper `2039DC0(cache, region16, token64, flag4, flag5, flag6, flag7)` performs an **unsigned WORD <=7** gate (`2039DC9 CMP DX,7`; `2039DCD JA`) before sign-extending the accepted WORD and indexing. `C67D00` uses the same physical headers and has `C67D90 CMP BP,7`; `C67D94 JA`. Thus FFFF is rejected at these gates; the subsequent sign extension does not authorize negative indexing.

`2039DC0` scans begin..end in steps of `10`, loads the payload through record+8, and requires payload BYTE+5C equal to token bits32..39, BYTE+5D equal to flag4, BYTE+69 equal to flag5, BYTE+62 equal to flag6, and BYTE+63 equal to flag7. If the +5C/tag byte is zero, the QWORD token comparison is omitted; otherwise payload QWORD+50 must equal token64. The first matching record's DWORD+0 is returned. An invalid Region, empty vector, or no match returns zero. This packet establishes storage and comparison semantics; it does not invent names for these payload flag bytes.

The `C67D00` wrapper constructs a temporary packed token from an input DWORD and an adjacent condition byte, then applies additional bit-selected criteria. Binary Ninja's expression `uint32 >> 32` in that wrapper is not reliable source semantics: the original code loads a QWORD from the temporary stack slot containing both fields. The original bytes, not the narrow pseudovariable, own the width contract.

The connected reader ledger is finite: `2039DC0`, `7C0EC0`, `A94D80`, `B35990`, `B40E50`, `B44310`, `C642C0` (five separate inline searches), and `C67D00`. This is a positively admitted set, not a proof that no indirect reader exists. Original exact blocks for these callers are retained. The canonical parents of CHAININFO fragments `7C0EE9`, `B41117`, `C64304` are `7C0EC0`, `B40E50`, `C642C0`; the fragments are not separate function entries.

## Another concrete following-field copy consumer

`14D7E50(cache,outVector)` deep-copies the separate **DWORD vector at cache+C0/C8** into a caller-owned vector. This header immediately follows the eight Region headers; it is not a ninth Region slot. It computes element count as `(end-begin)>>2`, allocates count*4 with alignment `10`, publishes begin/end/capacity in the output, copies the input bytes, and then updates output end. Allocation failure takes the native error path. Real callers `146FD70`, `148DB50` and `14928F0` pass global `62D5050` as the first argument. Their temporary output buffers are freed after use.

Consequently, growing the leading Region-header array inline shifts these **C0/C8** loads as well as constructor/destructor offsets and all later cache fields. For N Region slots, delta=`18*(N-8)`; preserving the original field ordering gives cache size `1608+delta`, the two map bases `2D8+delta` and `318+delta`, and worker pointer `15F8+delta`. This is a shared-owner relocation contract; changing only the allocation or Region count is insufficient. The Region owner's packet owns the complete allocation, initialization, EH and destruction manifest.

## The two DerivedRegion-mask maps: producer-only reachability evidence

The Region owner's independent original-code packet establishes the owning maps and node lifetime. This pass confirms the producer's actual scalar stores in all **438 exact BN blocks** of `2040C60`, rather than treating a short first pdata range as the complete function:

| Map base | Key | Insert | Selected value write |
| --- | --- | --- | --- |
| cache+2D8 | GUID32/DWORD | `20A1D40` | `2041131 OR DWORD [node+14],EAX` |
| cache+318 | WORD | `20A31A0` | `2041200 OR DWORD [node+14],EAX` |

Both scalar masks are physically DWORD at node+14 in the original `18`-byte nodes. The current packet found **no positively admitted runtime query, whole-map copy, archive or transport consumer for these exact two map identities**. Its status is **producer-only reachability evidence plus the other agent's concrete ownership/lifetime**, not “unused” and not a universal no-reader claim.

The new evidence frontier goes beyond the earlier bounded 2030000..2048000/header-offset search:

- Whole original EXEC raw bytes are searched algebraically for RIP-relative memory references to `62D5050`, with 0/1/2/4/8 trailing instruction bytes. Exact single-instruction candidates are independently decoded. There are 901 instruction-start candidates, including stripped-prefix aliases; seven natural global-load leaves are outside pdata. The remaining seven outside-pdata candidates are the same loads decoded after stripping their REX prefix and are not independent instructions.
- The natural outside-pdata candidates are `7B044E` (known Participant flag helper), `8419B0`, `8419E0`, `841E10` (worker/status), `AD0550`, `AD0E90`, and `24F8310`. `AD0550->20405D0` reads a different map at cache+1328; `AD0E90->2040B00` reads cache+15B8; `24F8310` reads cache+13D0. These are explicit exclusions, not matches for 2D8/318.
- A whole EXEC exact disp32/immediate discovery covers **all sixteen header QWORD offsets** from 2D8..350, including the four omitted by the earlier twelve-offset front. It yields 111,938 raw exact-instruction candidates, most in protected/junk-containing EXEC areas and including prefix aliases. There are 61 pdata-owner cooccurrences with a global-load candidate. These are discovery records, not 111,938 semantically admitted instructions or map readers.
- No literal DWORD `62D5050` appears in EXEC in that exact encoded-RVA representation. This excludes only that representation; arithmetic/indirect encoding is not thereby exhausted.
- Original alias discovery covers global-reference owner ranges, the forty-two previous direct cache-method targets (and their two E9 implementations), and finally all CHAININFO-canonical pdata methods in 2036000..2048000. The final union has 522 candidate owners. All linked pdata ranges are included. The tool carries aliases linearly across branches/range boundaries, so its outputs require manual CFG confirmation and do not justify false-negative whole-program statements. It does positively expose the newly verified dynamic Region-header accesses above.
- Exact map-base-displacement leaves outside pdata were checked: `266DA90` returns arg1+2D8; no exact E8/E9 caller, preferred-VA QWORD pointer or encoded-RVA DWORD reference was found in the separately enumerated fronts. The leaf is **unresolved owner identity**, not a proved cache accessor and not dead-code proof. `2B19D50` returns a DWORD from arg1+2D8 with the same limited no-reference result.
- `23F8980` returns arg1+318 and has nineteen whole-EXEC direct-call candidates. Fresh canonical caller exports `2866020`/`286E460` show a separate owner/component callback-registration chain, including `2678510(arg)->arg+350`; no DataCache-global identity joins this +318. It must not be relabeled as the target map query merely because the displacement matches. The nineteen direct-transfer candidates are preserved, not silently reported as no xrefs because a pdata-only query returned ranges[].
- External exact-offset-zero RCX escape leads are checked: `B01450` and `2AE470` consume no incoming cache argument; `14D7E50` is the positively admitted following-field copy above. Runtime helpers/constructors/free and local unconditional branches are not additional map queries.

## Multiword expansion consequence without inventing a consumer

For Region count N>32, the stored per-entry region set needs at least W32=`ceil(N/32)` DWORD words, or a separately designed representation carrying all N bits. In a conservative layout preserving node key offsets and first-mask offset14, node bytes become `align8(0x14+4*W32)`. For 33..64 Regions this is a **20-byte hexadecimal /32-byte decimal node**, compared with original18/24. The owner packet must be applied to allocation sizes, node constructors/zero defaults, insertion/move/reinsert, clone/copy if implemented, reset/destructor/sizedfree and EH. Original map header size40 does not itself need to grow for an out-of-line mask design; the leading Region-header array still relocates the owning cache.

The producer must replace the scalar node+14 OR by an N-bit-preserving operation; absent/default mask words are zero and high unused tail bits stay zero. Existing DWORD key versus WORD key semantics must remain distinct. A later actual-query discovery must read/merge/test all required words rather than truncating to the first DWORD. In the present finite static scope no such query is admitted, so this packet cannot assign it a fabricated patch address. Preserve both computed maps and all known lifecycle paths; a missing query is not permission to delete or reuse them.

## Evidence and limits

`regionmap-original-evidence.json` contains the fresh executable hash, every selected exact block's original bytes/hash/instructions, 35 complete decompilation exports, 1,591 independently decoded exact blocks and 20,059 original instructions. `regionmap-receipt.json` pins the support text, source exports, discovery algorithms and inventories. The region owner's packet remains the authority for node/header allocation, default and cleanup/EH contracts; this packet supplies query reachability, new dynamic readers and following-field transport evidence.

This is static original-build evidence. There was no code patch, runtime/game/save/network test, Binary Ninja annotation, save, reanalysis or view closure. The finite unresolved boundary is arbitrary indirect/encoded alias propagation outside the admitted methods and the unresolved owner of the two literal-displacement leaves. It is not a global “unused maps” guarantee.

## Metadata input does not serialize the source Region descriptor

116D740 selects the .a7minfo/mapinfo.info metadata input, builds the FileDB archive and calls116CFE0. The complete116CFE0 field operation inventory is MapSize(metadata+20), DefaultSessionGUID(+28), ActiveMapGrid(+30), ActiveMapRect(+50), ObjectMetaInfo(+C0), Version(+100). ObjectMetaInfo delegates read/write to1194610/1194A90, including SlotObjects; Version delegates118E840/118E9C0, including VersionList (dynamic28-byte records). The latter two pointers are explicit original-code bases, not inferred from a PseudoC omitted argument: original116D32D addsC0 for the ObjectMetaInfo base and116D6A0 adds100 for the Version base.

The source descriptor at metadata+60..BF, containing authored Regionmask and its SSO strings, is a different block. None of the complete direct116CFE0 operations passes that block to these file codecs. Input files therefore do not introduce a new fixed32-bit Region-mask field at this wrapper. Its shifted ObjectMetaInfo/Version pointers must nevertheless follow any descriptor-driven layout change. Keep the existing named file fields and actual inner non-Region data formats; do not widen a VersionList element because a preceding Region descriptor grew.

1185350 synchronous path allocates118, constructs116CE00, reads116D740 and then applies source descriptor116C450 before1185640 publication. On file/read failure it calls116CF30 and unsizedfree. The asynchronous path allocates/constructs the same118 metadata and applies116C450 BEFORE submission. Later116CFE0 fills the file fields around that source descriptor. The two orderings are now positively connected, rather than assuming that a file codec must contain the Regionmask.

## The actual resource request is a pointer-bearing task

1F74AE0 receives path, client pointer, user integer, opaque user pointer and flags. In this call: client=1185350's receiver, integer=arg5 XOR1, opaque pointer=new metadata, flags70. The routine ORs8 and stores flags atTask+8; Task+48=client, +50=user integer, +58=opaque metadata pointer. This is a pointer handoff, not a byte copy of118 bytes and not a proved task-kind enum. Its bit1/2/4/10/40 branches establish independent flag roles; do not blanket replace70 when changing Regioncapacity.

1F74720 obtains the concrete request through1F75DB0 and reset1FBB820. Request vtable52A17C8 has execute slot+10=1FBB8A0.1F74AE0 builds callback closures via1F75970: vtable529DB00+10=1F76020 ->1F74F60(error path); vtable529DB38+10=1F76090 ->1F75180(result path). The earlier504B120/504B158 objects are allocator/buffer adapters, NOT the client completion invoke entries; original6BEF0/6BF20 dispatch to memory-free helpers.

1F75180 passes the loaded data to1FBBA40 and posts the request viaCA070 on one of the two dynamically registered IDs behind62D5028. Client+60 chooses the channel; no main/render/simulation-thread label is inferred from this number. For this client that slot returns ALtrue. Request execution1FBB8A0 tests client+18 (ALtrue here), then calls client+28 and subsequently client+70 (ALtrue). The concrete client vtable is514EEB8, established by ctor1184430/dtor1184830; **slot+28 is11862E0**, **slot+68 is11864C0** (error), and+70 is6B010, not11864C0.

11862E0 reads Task+50 and MetaPTR from+58; for integer0/1 it reads file-buffer pointer/size fromTask+38's buffer, copies those file bytes into an archive, validates size>=4 and099120, then calls116CFE0(metadata,archive). Success publishes the SAME metadata pointer through1185640 with flag!integer. Invalid/short file data explicitly destroys116CF30/frees that metadata pointer. It then decrements client+104 and calls1186280. User integers2/3 follow a separate1185D60 route; they are not silently treated as metadata0/1 jobs.

1186280 observes pending-count+104 and loading-state+118, can schedule the next1184F40 stage when count reaches0 and state1, then advances state.1185130 waits for state0/3 and destroys published metadata held in its map via116CF30/unsizedfree before container cleanup;1184830 invokes that reset before destroying client containers. These control-state constants are not Region ordinals.

## Error, task recycling and width implications

Resource error adapter1F74F60 calls client+68; for514EEB8 this is original leaf11864C0: LOCK DEC DWORD[client+104];JMP1186280. That leaf does NOT inspect or free Task+58. Generic request cleanup1FBB9E0 releases only the resource data buffer atTask+38;1F74A10 then clears client+48/user integer+50/user pointer+58 and returns the request to its pool. These checked bodies must not be cited as an automatic sized metadata cleanup. The inspected IO-error route therefore supplies no metadata-free guarantee; a possible retained allocation on that route is a separate vanilla behavior finding, not a proven reproduced leak or a reason to reinterpret opaque user data as owned by the generic handler.

For Region widening, the positive obligations are: construct/retain the complete new metadata layout through submission and source application; keep Task+58 as an opaque pointer; migrate the file wrapper's following-field basesC0/100 if the descriptor actually moves them; use the matching116CF30/owned-field cleanup at invalid-file/reset/publication paths; preserve client counter/stage and ResourceHandler flags/channel semantics. The task record itself need not grow solely because the pointed-to metadata is larger. Neither changes in file-buffer byte size nor a scheduling flag establish a new serialized Regionmask.

The packet intentionally does not declare every unrelated resource type, event-loop ordering, IO-error owner or raw networking path audited. It supplies complete selected owner/codec/callback functions, exact original pointer/field instructions, concrete success and failure branches and finite dispatch joins relevant to this metadata object's Region layout.

## Coordinated implementation obligations and acceptance boundary

Choose N and one explicit mask ABI before implementation. Apply registration/name readers and logical bounds together with all physical owners and their transported values. Preserve distinct non-Region dimensions, key widths, Boolean return contracts, fallback/sentinel behavior and authored defaults. Inline mask words have no resource-owning destructor; existing owned strings/vectors and sized allocation cleanup still require their correct shifted bases and sizes. Shared same-size allocation/EH helpers cannot be patched globally for a single type.

Required future acceptance includes the highest old ordinal, first new ordinal, ordinal31/32 and subsequent word boundaries, missing versus explicit-empty authored flags, parent/default/InheritedIndex copies, clone and failure cleanup, vector growth and the4096-byte allocation threshold, synchronous/asynchronous metadata load, derived cache rebuild, and the actual gameplay/UI consumers. Exercise existing save/profile/ToolOne routes at the codecs documented by the base specification; a concrete route that carries GUIDs or pointers does not become a raw mask codec merely because its referenced asset has one. These are requirements for a later implementation, not tests performed here.

Source scope remains bounded: complete selected function exports and independent original ranges do not prove absence of all indirect/encoded aliases or all external caches. Runtime correctness, binary patch safety, save compatibility and multiplayer protocol compatibility are not certified by this static dossier. Retained inactive Economy authoring data is not permission to introduce new gameplay behavior.
