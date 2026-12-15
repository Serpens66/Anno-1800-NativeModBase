# ParticipantID extension specification: schema, state and capacity

Static engineering specification for an extension beyond the compiled169-entry vocabulary. This chapter consolidates verified constraints and reproducible finite inventories; its exact proof boundary is stated below. No enum, game data, mod, host, game process, save or network was changed or tested.

## Identity and method

Exact Ubisoft SHA256: `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, freshly checked for this task; RVAs use image base `140000000`. Binary Ninja Free6.0.10905 supplies selected paged decompilations; independent OriginalPE/Capstone witnesses establish instructions and field widths. The [receipt](../reference/enum-participant-specification-20261215.json) and [portable site ledger](../reference/enum-participant-specification-ledger-20261215.json) distinguish verified contracts, mechanical candidates and explicit source limits. Region2361620 lacks the current first decompilation page because of its recorded analysis-time skip; its complete original CFG remains available. Raw work belongs to `ModDrafts/Enum-Specification-20261215/out/participants/`.

Read this with [capacity](enum-participant-capacity-20261215.md), [profile/TLS lifetimes](enum-participant-statechains-20261215.md) and [classification consumers](enum-participant-expansion-20261215.md). Historical pins remain unchanged. The new specification adds whole-schema and instruction-front inventories; an unwind range is not automatically a source function.

## Vocabulary and independent counts

A coordinated extension must preserve every existing name, ordinal and persistent ID, extend both compiled tables `506AB90`/`5069B60`, and cover shared converters, archive codecs and inline field-specific parsers. ParticipantID is a WORD domain. Existing Human0..7, Neutral8, count/scope sentinelA9 and invalidFFFF are separate contracts. Do not equate adding NPC/profile identities with expanding human-player labels or the separate sixteen message slots.

The current native front contains253 indexed table-reference ranges plus54 distinct original-byte ranges using imagebase-plus-RVA displacement addressing:307 ranges in total. The latter80 accesses would be missed by relying only on the maintained RIP-relative reference index. All entries, byte witnesses and source-field candidates are retained in the receipt. Some uses format diagnostics or persistent IDs rather than parse XML; they must not be blindly rewritten as one codec.

The supplied ToolOne schema contains exactly65 `DataSet=ParticipantID` field definitions:60 Choice, four Array and one Flags. Choice fields may inline the169-name loop or call shared `2138410`. The six fields absent from the direct table front use that shared converter in five other binders:

| Binder | Fields and selected native destination |
| --- | --- |
| `20ADB40` Selection | ParticipantMessageArcheType, WORD `+40` |
| `2354A00` RandomIsland | ThirdPartyParticipant, WORD `+24` |
| `21F64B0` Expedition | Captain, WORD `+150` |
| `231CCA0` ParticipantMessages entry | RequiredReputationParticipant, WORD `+E` of the selected nested entry |
| `232E7D0` PopulationLevel7 | PopulationParticipant WORD `+198`, PopulationAtWorkParticipant WORD `+19A` |

These converter calls retain the existing/default field on unknown input and inherit the converter's NONE/FFFF handling. They do not add a numeric-string XML fallback. The full65-field inventory appears below and in machine-readable form.

Typed getter2020CE0 requests property selector2A4. Factory1FE8000 dispatch entry1FEF868[2A4] reaches case1FED7BF, allocates158 bytes and calls21F5F70; its vtable52D7440+8 selects the named Expedition binder21F64B0. That binder parses Captain intoWORD+150. This closes the earlier same-offset false positive: those+150 readers belong to Expedition/Captain, not Building.ModuleParentType or Object.DefaultParticipant. The latter is separately bound by22FAAB0 toWORD+62, with AssignDefaultParticipantBYTE+60. Typed owner identity must precede offset-based consumer grouping.

## Four additional fixed schema arrays and their lifetimes

| Owner/field | Native storage and immediate following boundary | Verified lifetime surfaces |
| --- | --- | --- |
| CharacterInteractionConfig / MapParticipantArchetypeToPopulationLevel |169 DWORDs at `+40`; next HotelHappinessPrios starts `+2E4 =40+A9*4` | ctor20841A0, dtor2084280, inheritance/default initializer2084300, XML2084530, clone20851C0; clone allocation358 bytes |
| GeneralIncidentConfiguration / ParticipantIncidents |169 BYTE allowIncidents at `+1C0` | ctor224FDB0, dtor224FF60, inheritance initializer2250060, XML22505B0, clone22516D0/copy2251720; clone allocationAC8 bytes |
| MusicSoundConfig / ThirdPartyStateMapping |169 DWORDs at nested subview `+0`; following ThirdParty_StateGroup `+2A4`, timeout `+2A8` | nested binder22D5B70, initializer22D5DE0, default singleton22D5F90, nested dtor22D5B40; owner ctor22D6950/dtor22D6B00/clone22D82B0 alloc3E0; owner nested base `+98` |
| Region / PredefinedCityNames |169 small-vector headers,24 bytes each, starting `+130`; following IrrigationConfig `+1108 =130+A9*18` | ctor23608A0, dtor2360AD0, inheritance initializer2360C30, XML2361620 (current view skips high-level analysis after its time limit; full original CFG retained), clone2364510/copy2364560; clone allocation12F0 bytes |

These are physical layout dependencies. Growing a parser loop alone would overwrite the next field in the checked layouts. Construction, destruction, inheritance/default initialization, copies, clone allocation, following offsets and runtime consumers must agree. The music mapping is a nested owner subview, not an array at the main asset-record offset0.

High addresses do not imply irrelevant libraries. Additional exception/unwind cleanup thunks `4D88540/4D885B0` destroy169 DWORDs at Character `+40`; `4D98050/4D981E0` destroy169 BYTEs at Incidents `+1C0`; `4DA2BF0/4DA2E60` destroy169 vector headers at Region `+130`. Music/default cleanup appears at `4D9DF60/4D9DFA0/4D9E160/4D9E280/4E9DE40`, including singleton `6426B30`. These count-dependent exception paths are additional extension surfaces.

Connected Region consumers `3072F0` and `850CE0`, plus protected-image implementation `6A963B0`, enumerate/copy169 per-participant name vectors at `+130`. Thus the array is consumed beyond its XML binder. Unrelated eight-region arrays in GeneralIncidentConfiguration have their own Region specification; they are not169 participant entries.

## Season flags have192 physical bits but169 semantic entries

Named binder `2384740` reads AffectedParticipants, clears24 bytes at effect-subrecord `+18`, looks names up in the compiled169-name table, then sets `qword[ordinal>>6]` bit `ordinal&63`. An invalid/out-of-domain token can reach the checked failure route rather than becoming an arbitrary supported bit. Physical spare bits do not remove parser limits.

Fresh runtime `8D5AF0` resolves Season through `200F5E0`, uses its effect subrecord at `+1D0`, loops over participants0..168, checks the same three-QWORD mask at subrecord `+18`, resolves Session participants and invokes selected effect add/remove routines `2F07F0/2F0930`. Its explicit `>=A9` failure calls22FDB0. Extending only the XML flags parser would therefore leave the new bit unconsumed by this loop. Above192 entries the checked24-byte physical mask also has to grow, together with every owning copy/serialization/consumer.

## Additional runtime masks and an independent save codec

Named `DABE50` is `CPropertySellable::SetAllowedBuyers`, established by its original PropertySellable.cpp diagnostic. Its owning property selector is166 on the connected purchase route `DAC980`. Sellable stores allowed-buyers mask at property `+28`,24 bytes; `DABD10(property*, buyerWORD)` requires buyer<=A8, that bit, and a selected owner/buyer diplomacy predicate. The later relation map being dynamic does not bypass this gate.

`DAAC30` serializes `onSale` and `allowedBuyers`; helper `DF3660`/`DF38B0` uses a169-character ASCII0/1 representation and24-byte native mask. Loading/saving this field is an independent count-dependent codec, not the general ParticipantID name/ID codec. The writer emits bit168 down to bit0, high first. The reader decodes at most the **first169 characters**, in reverse into increasing bit indices; a longer suffix is checked for0/1 characters but not decoded. Therefore merely making a new writer emit170 high-first bits would make the old reader map new bits169..1 onto old indices168..0, not simply drop one new high bit. This is a static format-compatibility conflict, not a live save corruption observation. Old169-character strings can retain their bit positions in a wider right-aligned decoder; backwards reading of a wider string needs its own version/migration policy and acceptance test.

When not on sale, DAAC30 resets all169 allowed bits: first two QWORDs all ones and the final QWORD masked by `1FFFFFFFFFF` (41 valid tail bits). The current remaining23 physical bits are cleared. Constructor/state paths DAAAE0/DAB560 and comparison path DAACA0 use this derived tail mask too. A new participant169 would remain outside this all-participants default unless this state contract changes consistently.

Generic `D65010(mask*, participantIndex, setBYTE)` separately rejects index>=A9 and sets/clears the corresponding QWORD bit. Its connected caller `CFBA30`, named PropertyAttacker::UpdateDangerGridRegistration, supplies participant registration tracking. See the earlier [blueprint audit](nativefixes-blueprint-audit-20261214.md) for the existing accounting join. A mask's generic setter must not be confused with a supported engine API for arbitrary user-provided buffers.

## A169-element UI candidate is conclusively a different dimension

Constructor `27E9E40` belongs to **CStrategicMapGameBehaviour**: registration `289F7F0` joins factory `28E2410` to descriptor `6480D90`; descriptor initializer `2DF6E30` writes that exact native class name. Its169-pointer vector at owner `+1F8` is **not a participant array**. The default200x200 raster uses16x16 tiles,13 tile columns and13 rows, giving169 tile pointers. Reader `27ED2C0` selects `(y>>4)*columns+(x>>4)` and a WORD within the16x16 tile. Rebuilder `27F3880` iterates raster coordinates, queries `8A3790`, and allocates tiles for non-FFFF values. This concrete geometry/reader/writer join excludes the169 constructor constant from ParticipantID extension changes. Other ParticipantID guards elsewhere in the strategic-map class are separate consumers. An earlier working hypothesis that this was a participant-sized UI vector is superseded by this join.

## Dynamic maps still have surrounding gates

`9B4670(manager*, participantWORD, includeRetiredBYTE)` checks unsigned<=A8 before looking in active/optionally retired participant maps and resolving MetaOID/status. It is an additional general accessor gate beyond TLS accessor21AF80. Diplomacy `E30AA0` itself performs a two-byte FNV-style hash lookup with node key WORD `+10`, value `+18`; this inspected map is dynamic. Its connected candidate builder `E2D010` nevertheless loops0..168 and applies independent Session/Meta/profile/Pirate predicates.

Temporary candidate lists `2604B0` and `9B2A30` use169 inline eight-byte records with count at `+548`; overflow switches to heap storage. `2B1880` cleanup tests count>169 before freeing the heap. This169 is a small-vector threshold, not an independently proven hard participant cap. Their producer loops still enumerate only169 source identities. Keeping those roles separate prevents changing a threshold or declaring a dynamic list unlimited without its producer.

## TLS inventory and resolved blind spots

An executable literal1574 scan followed by decoding from PE exception boundaries yields3771 candidate ranges and4289 actual offset-constant sites. A bounded register-neighbourhood classifier records4145 candidate reads and1568 candidate writes; these are not a complete alias/control-flow proof. A separate raw front has17 hits outside unwind metadata. Binary Ninja resolves12 analyzed functions; one is unrelated pure lookup31EA60. Five raw hits have no analyzed function at the queried address.

Actual newly joined leaf contracts include:

| Leaf | Selected contract |
| --- | --- |
| 99AE00 | TLS WORD, rejectFFFF; search dynamic16-byte records at owner+30/+38; no localA8 gate in this body |
| 9D8080 / 9D89A0 / 9D96B0 | Reject TLS participant>A8 before dynamic sorted record search; record strides50/198/28 respectively; return selected value subview+8 |
| 849180 / 9ACF30 / 9ACFD0 / 9AD9E0 /105A350 | TLS participant is a two-byte hash key into dynamic maps; no local169-count check in these bodies. The 8F8 stride in two accessors belongs to another selected index, not a proved participant count. |
| 688AE90 | Restore saved participant WORD to TLS1574 only if saved!=A9, an additional scope cleanup outside the unwind-front scan |
| 69426A0 | Another unsigned bound reader. Original DWORD read at RVA12311CF8 has lowWORDFFFA; XORFF52 yieldsA8. The selected WORD comparison is unsigned. The source is writable/executable; the new admission contract belongs at the reader, without assuming immutable data. |

Original PE TLS initialization isFFFF, notA9, as the preceding state-chain audit proves. Restoring a real new participant169 would conflict with existing scope-sentinel comparison. The many inline scopes, additional cleanup thunks and encoded bound show why changing one shared helper is not a completeness argument.

## Parameterized architecture contracts

LetN be the compiled vocabulary length, preserving all old names, ordinals and persistent IDs. Two coherent domain policies remain distinct; neither is selected here:

- **KeepA9 reserved:** the table domain contains a permanently non-instantiable ordinal169; usable new identities can start at170. The instantiable domain is therefore not simply0..N-1. Every producer that walks the table must either explicitly skip169 or have a verified missing-profile rejection on that path. Codecs, count formatting, defaults and object creation must preserve that distinction. Leaving old scope readers unchanged alone does not implement this policy.
- **Move the scope sentinel:** ordinal169 may become usable only after all owning scope producers, readers, save/restore and exceptional paths use a new coherent control state. A missing ordinaryA9 writer from one bounded scan is not a Vanilla defect or proof that no such writer exists.

Both policies still require independent countN and maximumN-1 conversion/bounds contracts, physical capacities and classification arrays, persistent IDs and masks. Numeric archive fallback remains a DWORD-to-low-WORD conversion rather than automatic validation. Existing signed-WORD key ordering and signed checks must be preserved or redesigned consistently for much larger domains: Original216264/216272 comparesAX with-1 and usesJLE;216278/21627B comparesAX withA9 and usesJGE. Another arm of216190 uses unsignedA8 admission. Its impossible-looking Pseudo C comparison `value>FFFF && value<A9` is a type artifact, not proof of an unreachable route. Values reaching the signed16 sign bit need additional contracts; spare WORD bits do not supply them.

The temporary list's inline capacityC=169 can remain independent ofN: existing growth spills to heap. In2604B0/9B2A30, changeable source enumeration and169-inline-capacity comparisons coexist in the same routine. A globalA9 replacement would conflate them. Likewise strategic-map169 tile count, native property selectorA9, operation tags, source-line numbers and fixed string lengths are separate domains.

The profile-cache allocation is concretely1608 bytes (DF030 ->20365B0). Four adjacent169-BYTE arrays startFC0/1069/1112/11BB. Inline growth would also shift later cache fields, including worker pointer15F8 and mode fields1600/1602 used by2037DB0/2037E40; changing allocation size alone is insufficient. A layout migration or a separately owned extension representation must explicitly cover every affected owner/reader/lifetime. This is a dependency contract, not authorization or a selected implementation.

## Saved scopes: normal producers, restore readers and exceptional lifetime

`ECC90(scope*, inputContext*)` saves the previous TLS1574 WORD into `scope+0` and installs the incoming WORD without local domain validation. `scope+8` is the incoming context pointer; `scope+10` is the previous TLS1580 context pointer. Null/type7 normalization updates TLS1580/1568 independently. `2A5410(scope+8)` restores the prior context stored at that subview's `+8`; pointer1 means skip context restoration. Pointer1 and participantWORD A9 are different control states.

`EC7F0`, `EC870`, `688AE90` and its JMP alias `21B050` conditionally restore a saved WORD only if it differs from A9. `EC770` restores context before the participant. `EC6F0` additionally restores TLS1570 from BYTE+18 when BYTE+19 is active. `21B0B0(outSavedWORD*)` saves the old participant and installs FFFF. The new input participant may come from an argument, object, archive or enclosing context; an explicit literalA9 TLS assignment is not required for A9 to propagate through a future extension.

The original executable contains489 direct ECC90 call sites. Including the cleanup aliases, a raw E8/E9 front has669 transfers,152 outside PE unwind ranges. These include compiler cleanup forwarders taking an inline frame object or a pointer stored in the frame. Their original bytes and selected instructions are retained; unavailable BN function text for a forwarder does not erase the concrete transfer.

The owning exception metadata uses FH4. The independent decoder walks the original UNWIND_INFO records and the compressed unwind maps for handler43D4340 and its GS wrapper43D2CB8. It decodes106914 maps and776169 actions without a format failure. The selected scope closure joins1333 pdata owners,377 distinct unwind maps and3323 cleanup actions:1351 ultimately to688AE90,498 toEC870,494 toEC7F0,491 toEC770 and489 toEC6F0. Kinds1/2 preserve the direct-object/pointer-to-object distinction and the actual frame offset; three kind3 actions retain their forwarder. These are compiler EH records, not3323 independent source scopes.

Format decoding follows Microsoft's [FH4 metadata description](https://raw.githubusercontent.com/light-tech/MSCpp/master/include/msvc/ehdata4_export.h): optional header fields, compressed counts, unwind entry kinds and frame-object offsets. Native data, handler exports and independently decoded action targets supply the game-specific evidence. The inventory includes normal and EH cleanup; it does not claim that every exception state is reachable in ordinary play or that every protected indirect call is recovered.

The inline sentinel manifest retains the actual A9 constant register, WORD comparison, branch and write. It handles direct TLS addressing, preserved nonvolatile registers, stack-spilled TLS addresses and independently decoded leaf-call clobbers. Selected remaining control-flow joins were inspected individually. Mechanical pattern matches remain labelled separately from a full CFG/alias proof. Moving the sentinel requires the normal producers, all inline comparisons, shared helpers, exceptional actions and argument-domain validation to agree. Reserving ordinal169 instead requires excluding it from creation/restore/routing and every instantiable-domain producer, including table walks; it does not require inventing a missing Vanilla literalA9 writer.

## Additional closure of physical owners and consumers

MusicSoundConfig clone22D82B0 calls owner copy22D8300. Original22D83FF..22D840D passes both owner subviews+98 into22D5ED0; that helper jumps to7773A90. The latter copies exactly169 DWORDs and then the fields+2A4..+2D8. This independently joins the array copy to the same MusicSoundConfig layout, including a helper outside ordinary pdata coverage.

Season UI reader263B470 obtains the same Season record through200F5E0. It reads current TLS participant, rejects index>=A9 through22FDB0 and tests the mask at record+1E8, exactly the already identified effect subrecord+1D0 plus mask+18. This is another consumer of the same owner, not evidence for a new independent mask. Increasing only the gameplay effect loop leaves this UI gate unchanged.

Classification callbacks now have concrete capture producers:217260 loads cache global62D5050 and installs closure vtable5069D38 for244150;71E290 captures the cache pointer by reference for73C5C0/vtable50C1948;27A7A10 captures the cache at closure+18 for27D6870/vtable5335760. Their selected classification lookups retain Neutral8 or Human0 fallbacks independently. Additional leaf7B0430 accepts Human0..7 or the FC0 predicate, normalizing an out-of-range flag index toNeutral8. The same-offset BYTE in2C26750 belongs to a named ResourceSelectionObject dump and is excluded from the profile-cache migration front.

The BYTE-field discovery front contains90 sites in73 unwind ranges and one additional analyzed leaf outside pdata. Direct global-cache references, producer owner parameters, split-function joins and the captured closures are recorded separately.853210/B82D30 still have no recovered installation from the indexed direct-edge/data-reference and non-executable pointer fronts; their selected reader guards and captured-field offsets remain concrete migration-review entries. Absence of installation evidence is not proof that they are unused.

## Encoded bound and signed-domain requirements

`69426A0(container*)` reads DWORD12311CF8, whose original bytes are FA FF FF4C. Only its low WORD, XORFF52, participates in the selected comparison: A8. Original69426C4 compares current participant R9W withAX;69426C8 uses unsignedJA to reject. The accepted path searches dynamic32-byte records and returns a Boolean through the low byte. It does not own another169-element array.

That source lies in the writable/executable .rsrc section, not in established immutable configuration. A whole-EXEC algebraic RIP-displacement front finds the one direct reader and no direct RIP-relative writer; indirect/protected initialization remains unproved. An extension must supply the new registered-domain admission at the reader and preserve its Boolean result and record lifetime. This specification does not recommend editing the writable source globally or treating a missing writer join as another hidden storage capacity.

WORD representation alone is insufficient to promise65535 identities. `216190` includes a signed comparison ofAX againstCX=countN. Leaving that exact signed16-bit count contract intact requires N<=32767, because N=32768 makesCX negative. This is a necessary arithmetic condition for that one contract, not a proven safe overall capacity. Larger domains require coordinated count/key ordering and width changes. Persistent WORD IDs, invalidFFFF, any moved scope sentinel and signed participant keys require separate non-colliding policies.

## Finite inventories and proof boundary

For169<N<=192, the currently proven Season/Sellable masks still physically fit threeQWORDs. Their admission loops, tail normalization and Sellable archive migration nevertheless need coordinated changes. Above192, a wider mask requires an additional owning-layout/lifetime/codec stage: this audit does not close every owning allocation, clone/copy, exceptional cleanup and transport consequence of growing those24-byte fields. This is an explicit static stage boundary, not a limit on the desired eventual extension or a safety certificate for smallerN.

The portable ledger includes the complete supplied65-field schema, all307 discovered table-reference ranges, original instructions for407 table operations and46 concrete count169 search-loop owners. All table operations are indexed name/ID loads or retained address reloads; their enclosing gameplay semantics are distinct.59 schema fields occur in that direct table front; the six shared-converter fields are joined separately. Field-label matches are qualified where they do not independently establish a typed property owner.

Additional outside-pdata formatters235DF0/9B7210 are independently closed by the root audit. Both use an unsignedWORD<=A8 guard and the names table.235DF0 falls back to `Undefined`;9B7210 distinguishes FFFF `[Invalid]` from other `[Garbage]`. Their complete CFGs have three original direct callers:10F2420 formats current TLS1574 context diagnostics;983D20 formats a record's WORD+4E;AFE5B0 emits the explicit island diagnostic `ReservationOwner: {} ({})`. They add name/conversion boundaries, not arrays.69CA110, reached through9E3A40, independently maps an admitted ordinal to the persistent WORD-ID table and otherwise returnsFFFFFFFF. These leaves supplement the307-range discovery front; that front must not be labelled a universal tablexref closure.

In99B300, one original register carries different contracts:99B73B loads EBX=A9;99B744/99B754 compare savedWORD R12W withBX before restore, while99B76B compares the enumeration indexSI with that sameBX. Earlier99B440 also derivesR8D=N-1. If sentinelS differs from countN, this shared constant/dataflow must be separated; simply changing its single immediate cannot satisfy both uses.

The immediateA9 census has1640 boundary-decoded sites. All111 sites in the88-range non-table/non-TLS frontier have roles, registers and extension priorities; exclusions include native property selectors, operation tags, string lengths, crypto/CEF and source-line constants. The outside-pdata raw front was completely metadata filtered:7022 raw matches,54 analyzed owners, exact disjoint-block decoding and only four actual immediate169 instructions. Those resolve to the saved-scope restorer, ordinal-to-ID converter, the joined music-copy helper and a separate large lookup result. Raw matches are not executable consumer counts.

The169-bit tail mask front has four verified ordinary sites and6703 outside-pdata raw matches. Metadata filtering resolves nine analyzed protected arithmetic wrappers; selected complete reported exports and original block witnesses do not establish a ParticipantID owner for those bit-mixing expressions. They are explicit exclusions from automatic patch lists, not a promise that a protected program contains no additional derived bound.

Maximum168 is inventoried independently from count169. The register-constant front records602 compare sites in523 unwind ranges, including202 ranges outside the earlier table/TLS/count fronts; selected source values, comparison registers, branches, byte hashes and native context remain attached. Direct-immediate comparisons are separated from stack sizes, property offsets, crypto loops and CEF structure versions. A comparison's operand pattern is not, by itself, a gameplay classification or permission to replace it.

The outside-pdata maximum168 front is also fully filtered:6500 raw matches resolve164 analyzed owners, whose complete disjoint basicblocks contain41 actual immediate168 instructions. Four sites are the already joined participant flag/TLS admission helpers; two are the additional name formatters above. Four DWORD gates are network status-code converters after the error-base offset1000000, demonstrated by their Socket/UPnP/NAT diagnostics. The other31 sites are offsets/strides/stack frames or a separate large lookup result. These are individually registered exclusions, not unreviewed participant patch candidates.

The specification separates two outcomes. It supplies concrete contracts and a finite change-review ledger for the discovered schema, owners, codecs, masks, scope/EH, guards and candidate loops. It does not certify complete recovery of arbitrary encoded constants, every indirect alias or protocol implementation. The actual change-sensitive limits still requiring later implementation proof are: coherent registered-domain handling at every included admission/fallback; relocation/out-of-line ownership of fixed arrays and every following cache field; scope policy across normal/EH paths; mask tail and archive-version migration; preservation of signed-key/order and Boolean lifetimes; and connected UI/transport acceptance. The opaque protected wrappers and unrecovered callback installation are named source limits, rather than a blanket unspecified 'more research' endpoint.

Later acceptance must cover old-input equivalence, every new name/persistent-ID roundtrip, NONE/invalid/count/unknown cases, profile rebuild/default selection, nested normal and exceptional scope restoration, array inheritance/copy/destruction, masks at63/64/127/128/168/new boundaries, both directions of Sellable archive migration, relation enumeration and connected UI/command context. No live/save/network execution or implementation acceptance was supplied by this static audit.


## Complete supplied schema field inventory

Exact source: properties-toolone.xml pinned in the receipt; line numbers refer to that supplied input. Repeated names in nested definitions are distinct schema users.

| Property | Field | Type | Source line |
| --- | --- | --- | --- |
| ObjectFilter | ObjectParticipantID | Choice | 544 |
| ObjectList | Owner | Choice | 665 |
| ObjectList | VisualOwner | Choice | 676 |
| ObjectTargetFilter | TargetParticipantID | Choice | 731 |
| ParticipantRelation | SourceParticipant | Choice | 807 |
| ParticipantRelation | TargetParticipant | Choice | 818 |
| ConditionObjectPrebuiltObject | PrebuiltObjectOwner | Choice | 1178 |
| ConditionObjectSpawnedObject | ObjectOwner | Choice | 1241 |
| ConditionObjectSpawnedObject | VisualObjectOwner | Choice | 1258 |
| ConditionDiplomaticState | SourceParticipant2 | Choice | 1725 |
| ConditionDiplomaticState | TargetParticipant2 | Choice | 1735 |
| ConditionHappinessMood | Participant_chl | Choice | 1992 |
| ConditionIsParticipantInGame | InGameParticipant | Choice | 2220 |
| ConditionObjHPCheck | HPTargetOwner | Choice | 2459 |
| ConditionPlayerCounter | CheckedParticipant | Choice | 2646 |
| ConditionShipsInRange | TargetOwnerParticipant | Choice | 2863 |
| ConditionShipsInRange | ShipOwnerParticipant | Choice | 2878 |
| ConditionShipsOwnedInSession | ShipOwner | Choice | 2926 |
| ConditionShipyardState | ShipyardOwner | Choice | 2939 |
| ConditionQuestSellObjectToParticipant | BuyerParticipant | Choice | 5141 |
| ActionAddReputation | ParticipantTarget | Choice | 6213 |
| ActionBuff | AffectedParticipant | Choice | 6304 |
| ActionChangeParticipant | NewParticipantID | Choice | 6358 |
| ActionDiscoverParticipant | DiscoverSourceParticipant | Choice | 6463 |
| ActionDiscoverParticipant | DiscoverTargetParticipant | Choice | 6469 |
| ActionExecuteDiplomaticAction | DiplomaticSourceParticipant | Choice | 6571 |
| ActionExecuteDiplomaticAction | DiplomaticTargetParticipant | Choice | 6582 |
| ActionForceDiplomaticRelation | ForceRelationSourceParticipant | Choice | 6629 |
| ActionForceDiplomaticRelation | ForceRelationTargetParticipant | Choice | 6634 |
| ActionHostileTakeover | NewIslandOwner | Choice | 6688 |
| ActionSetIslandReservation | NewOwner | Choice | 7036 |
| ActionSetQuestPoolEnablement | SpecifyParticipant | Choice | 7136 |
| ActionSpawnObjects | Owner | Choice | 7198 |
| ActionSpawnObjects | VisualSpawnOwner | Choice | 7209 |
| MatcherCriterionDiplomacyState | ParticipantSource | Choice | 8300 |
| MatcherCriterionOwner | OwnerMatched | Choice | 8396 |
| Object | DefaultParticipant | Choice | 12073 |
| Selection | ParticipantMessageArcheType | Choice | 12626 |
| FirstPersonFeature | Owner | Choice | 17546 |
| ResearchFeature | PaMSyArchetype | Choice | 19462 |
| TradeContractFeature | TraderParticipant | Choice | 20645 |
| ScenarioItemTradeFeature | ItemTraderParticipant | Choice | 21338 |
| ScenarioItemTradeFeature | ItemGiver | Choice | 21343 |
| Season | AffectedParticipants | Flags | 22710 |
| MapTemplate | ParticipantID | Choice | 22916 |
| RandomIsland | ThirdPartyParticipant | Choice | 23004 |
| CharacterInteractionConfig | MapParticipantArchetypeToPopulationLevel | Array | 23167 |
| Computer | AIParticipantID | Choice | 25348 |
| DifficultySetup | Participant | Choice | 25491 |
| ObjectmenuCommuterHarbourScene | PortraitParticipant | Choice | 31273 |
| ObjectmenuVisitorHarborScene | VisitorParticipant | Choice | 32253 |
| NewspaperScene | EditorProfile | Choice | 36220 |
| MusicSoundConfig | ThirdPartyStateMapping | Array | 42620 |
| Expedition | Captain | Choice | 45118 |
| Quest | ReputationParticipant | Choice | 47085 |
| Quest | ReputationParticipant | Choice | 47109 |
| Reward | ReputationParticipant | Choice | 47560 |
| Region | PredefinedCityNames | Array | 48629 |
| Diplomacy | Participant | Choice | 53542 |
| ParticipantMessages | RequiredReputationParticipant | Choice | 54061 |
| Profile | ParticipantID | Choice | 54204 |
| Profile | IsChildOf | Choice | 54317 |
| PopulationLevel7 | PopulationParticipant | Choice | 58178 |
| PopulationLevel7 | PopulationAtWorkParticipant | Choice | 58183 |
| GeneralIncidentConfiguration | ParticipantIncidents | Array | 59116 |
