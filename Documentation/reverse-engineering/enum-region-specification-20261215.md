# Region extension specification work register

**Status: Region binding requirements consolidated, revision8 (2026-12-15).** All55 schema bindings have a current native storage/owner/consumer disposition and explicit static capacity requirements. The combined extension specification owns the shared cache, identity and cross-category assembly. This is static documentation; no implementation or runtime acceptance is certified. Earlier dated Region receipts remain unchanged.

The exact Ubisoft input is SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version21.35902.2.34203, freshly checked. RVAs and structure offsets below are hexadecimal; explicit counts are decimal. Binary Ninja Pseudo C and independently decoded original PE/Capstone spans support the contracts. The [revisioned receipt](../reference/enum-region-specification-20261215.json) retains the initial44 original function/block records and adds371 selected original records,60,758 decoded instructions, checked vtable bytes, source/export hashes and the55-binding progress list. Local raw progress stays in `ModDrafts/Enum-Specification-20261215/out/regions/ledger.json`. No game, native body, save, multiplayer scene, mod, implementation or host configuration was executed or changed. No Steam transfer is certified.

## Verified UI owner group

| Owner / native property ID | Region fields (base,stride,count) | Allocation and lifecycle |
| --- | --- | --- |
| ColorConfig /1F9 | SlotGhostColor B4,4,8; QuestOutlineColor D4,4,8; BlueprintColorPerRegion2E4,C,8 | Size408; ctor208C580; deleting dtor208C770 ->208C7B0; default/inherited copy208C8C0; XML208CFF0; clone208DDD0 ->copy208DE20. |
| ConstructionMenu /229 | RegionMenu10,60,8; PinButtonRegions350,30,8 | Size4F8; ctor2191790; deleting dtor2191860 ->21918A0; default/inherited copy2191920; XML2191D20; clone2192870. |
| ItemFiltersScene /249 | RegionFilter20,4,8 | Size40; ctor22997F0; deleting dtor2299850; default/inherited copy22998C0; XML2299990; clone2299BE0 explicitly allocates40 and copies8. |
| ObjectmenuKontorScene /21C | Regions10,8,8, two GUID32 values per row | Size80; ctor2303460; deleting dtor23034D0; default/inherited copy2303540; XML2303690; clone2303E60. RegionGoodFilter at60 is a separate variable vector. |
| ObjectmenuCommuterHarbourScene /219 | WorkforceToRegion20,18,8 | Size110; ctor2300910; deleting dtor2300980; default/inherited copy23009F0 ->77B8D60; XML2300B50; clone2301310. BuildingSpecificData atE0 is a separate vector. |

Each named Region array's XML path loops the compiled eight Region names. Construction/copy/default/clone/destruction also retain the exact eight-element dimension. Following fields and total owner sizes therefore matter independently of widening the string converter. Shared non-Region arrays that happen to have count8 must not be widened simply because they share that number.

For ColorConfig, hypothetical ordinal8 aliases SlotGhostColor onto QuestOutlineColor[0], QuestOutlineColor onto ItemRarityColors[0], and BlueprintColorPerRegion onto UnderwaterOutlineColor at344. ItemRarityColors and the nested BuildColors arrays have their own enum dimensions. For ItemFiltersScene, ordinal8 begins exactly beyond its40-byte allocation. For Kontor Regions, ordinal8 aliases the following scalar infotips at50/54. For ConstructionMenu, ordinal8 would reach following fields at310 or4D0; the latter is EmptyPinInfotip. These are conditional address consequences, not executed failures or an instruction to patch only a bound.

## Actual selected consumers and derived traversals

ColorConfig getter20161E0 selects property1F9. Consumer1062B00 resolves current Session->Region property WORD+18 and selects BlueprintColor from2E4/2E8 with strideC, and QuestOutlineColor fromD4 with stride4. Consumer689A4A0 selects SlotGhostColor atB4 with stride4; it distinguishes invalidFFFF but does not independently require Region<8. No eight-bound safety follows from their successful asset/property lookups. Protected unrelated side effects and decoded global constants are not promoted into whole-function safety.

Kontor getter20184E0 selects property21C. Actual accessor24625B0 resolves Session->Region property and returns the ItemFilter DWORD at `property+14+8*ordinal` without its own8-bound check. A missing session manager returns1; missing Region asset/property uses the value at1C; absent feature returns0. Those distinct fallbacks are not a ninth-slot policy. Ordinal8 on the successful resolved-Region branch selects KontorUpgradeInfotip at54 instead of a regional ItemFilter.

Item filter consumer275E410 reads the RegionFilter array at `property+20+4*selectedRegion`. Its selectedRegion comes from2460030, which reads/clamps a separate dynamic RegionGoodFilter record selection and returns that record's Region value; it is not simply the current Session's Region. The same Choice also reaches the trade-route matrix reader258DB60 described below; neither successful lookup supplies its own Region bound.

ConstructionMenu has another count8 dependency outside XML: virtual slot38 ->2191C70 walks the two pointer vectors of all8 PinButtonRegions rows and ORs1FF6570(element) results. The callee's broader pipeline meaning is not assigned here. Runtime226B50 also builds eight cached regions, combining a per-region LockPosition plus9 ButtonConfig entries with PinButton vectors. The CorporationProfile/PeerData/PeerSettings allocation, lifetime, archive and selected RegionMenu consumers are positively joined below; this derived state is part of the static migration requirements.

## Actual property virtual slots and cache boundary

The checked five owner vtables have slots0 deleting destructor,8 XML reader,10 common4EE00 (`ret imm16=0`, stack adjustment0; no RAX result assigned),18 default/inherited copy,20/28/30 mostly783C0 (`xor al,al; ret`),38 either783C0 or the ConstructionMenu traversal above, and40 clone/allocation. At48 the next checked data is an RTTI locator preceding another vtable; functions after that boundary are not silently assigned to this property owner.

A no-op slot10 on these owners does not prove that the external asset/ToolOne cache pipeline is absent, dynamically sized or safe after layout changes. That shared pipeline remains an independent integration dependency. The raw factory dispatcher selects IDs through the checked39E-entry DWORD jump table at1FEF868; selected UI cases and independent generated getters agree on the IDs above. The Commuter getter20181E0 is a native JMP to7294FC0 with a protected constant expression; it is not absent merely because its original proxy has no indexed direct callers.

## Scope and cross-category assembly

The receipt retains all55 schema bindings and gives each a current evidence and static requirement disposition. Earlier bounded dossiers keep their separate provenance. Per-field consumer/derived contracts and shared codec integration are distinguished; a collected candidate export is not itself semantic closure. The37 Array storage bindings are joined below because they can change inline owner sizes, offsets and default sources. Flags and Choice contracts require their own physical width, logical bound and archive/consumer work.

The Region property also contains the ParticipantID-dimension PredefinedCityNames array at130,169 vector headers, followed by IrrigationConfig at1108. Its Participant-owned evidence is maintained by that category's investigation. This is a cross-category layout dependency, not another eight-Region array. The final specification must integrate both layouts without conflating their dimensions.

The earlier [Region capacity](enum-region-capacity-20261215.md), [Session/archive chains](enum-region-statechains-20261215.md) and [Happiness/Building flag owner](enum-region-expansion-20261215.md) dossiers retain their exact scopes. No whole-program consumer census, universal extra-value support or live/save/MP acceptance is inferred from this finite static register.

## Array storage owners and lifetimes

The table below adds27 field layouts across20 property owners to the five UI owner groups above. Together with the earlier Happiness and Tourism fields, all37 Region Array schema bindings now have a concrete reader and physical storage model. The later sections join the actual consumers, effective defaults and derived owners. Original source checks and complete selected BN exports are retained in the revisioned receipt; candidate aliases are distinguished from actual field consumers.

| Property ID / XML reader | Vtable / clone size | Constructor; delete/destroy; default-copy; clone |
| --- | --- | --- |
| 0x2c8 /0x218b520 | 0x52d86b0 /0x12b0 | 0x218aab0; 0x218ad50; 0x218af40; 0x218d280 |
| 0x36f /0x225c1a0 | 0x52e6418 /0x1f8 | 0x225bac0; 0x225bb60; 0x225bc10; 0x225ca40 |
| 0x2e8 /0x229ebb0 | 0x52e4668 /0x48 | 0x229e9b0; 0x229ea20; 0x229eac0; 0x229f2c0 |
| 0x2f7 /0x22a81d0 | 0x52e43e8 /0x288 | 0x22a7e90; 0x22a7f40; 0x22a8000; 0x22a8680 |
| 0x320 /0x2272a80 | 0x52e5b58 /0x3d8 | 0x2272140; 0x2272260; 0x2272350; 0x2273f80 |
| 0x31f /0x22505b0 | 0x52e64b8 /0xac8 | 0x224fdb0; 0x224ff20; 0x2250060; 0x22516d0 |
| 0x1fc /0x2258140 | 0x52e6328 /0x1198 | 0x22572c0; 0x22574e0; 0x22576b0; 0x225aed0 |
| 0x325 /0x22791c0 | 0x52e5838 /0xce0 | 0x2278e90; 0x2278f40; 0x2279000; 0x22795b0 |
| 0x2ba /0x2364ef0 | 0x52ec160 /0x30 | 0x2364d70; 0x2364dd0; 0x2364e40; 0x23650f0 |
| 0x292 /0x22b0ab0 | 0x52e3998 /0x110 | 0x22b03c0; 0x22b04c0; 0x22b05c0; 0x22b1450 |
| 0x161 /0x2357350 | 0x52ecd90 /0x2b0 | 0x2356cc0; 0x2356d50; 0x2356df0; 0x23581d0 |
| 0x1be /0x212a3e0 | 0x52bc320 /0x48 | 0x212a230; 0x212a290; 0x212a300; 0x212a630 |
| 0x23a /0x2195a80 | 0x52d8660 /0x48 | 0x21958e0; 0x2195940; 0x21959b0; 0x2195ce0 |
| 0x1fd /0x225e600 | 0x52e6378 /0x120 | 0x225e460; 0x225e4c0; 0x225e530; 0x225e870 |
| 0x19f /0x2268200 | 0x52e6288 /0x190 | 0x2268040; 0x22680a0; 0x2268110; 0x2268430 |
| 0x1d0 /0x22905f0 | 0x52e4f28 /0x38 | 0x2290450; 0x22904b0; 0x2290520; 0x2290810 |
| 0x2ca /0x2297590 | 0x52e4bb8 /0xd0 | 0x2297410; 0x2297470; 0x22974e0; 0x22977b0 |
| 0x234 /0x2373f50 | 0x52eb990 /0xe8 | 0x2373d10; 0x2373d80; 0x2373df0; 0x2374250 |
| 0x1b7 /0x20ec1a0 | 0x52bde78 /0x150 | 0x20ebe30; 0x20ebf00; 0x20ebfa0; 0x20ec6c0 |
| 0x25d /0x20bfd20 | 0x52bebe0 /0x240 | 0x20bf2f0; 0x20bf570; 0x20bf660; 0x20c0ac0 |

All addresses are RVAs, all offsets and sizes hexadecimal. A forwarding XML/default-copy thunk is retained with its exact original target; it is not interpreted as an absent reader. These clone sizes are the existing build sizes, not proposed expanded sizes.

| Schema field | Existing physical layout | Actual reader / constraints |
| --- | --- | --- |
| RandomMapObject/MapGeneratorSlotCountOverride/Region | +0x30, Region8×0x18 | 2356170 ->78655C0; ResourceAmount3 outer rows, eachC0=Region8×IslandSize3 Min/Max DWORD pairs. Preserve both3 dimensions; no vector headers. |
| HarborPropFeature/AutoSpawnProps | +0x10, Region8×0x30 | 7667790; Two vector headers per Region row. |
| StreetOverlayFeature/FactorySelection/CurrentTargetHighlight/RegionPathColors | +0xb8, Region8×0x4 | 20E9B90; FactorySelection+70, CurrentTargetHighlight+38, RegionPathColors+10. Next PathTexture pointer D8; alignment must be recalculated. |
| WorkforceTransferFeature/TransferShipForRegion | +0x10, Region8×0x4 | 746EAB0; DWORD GUID rows; successful consumers independently require ordinal<=7. |
| IslandSettledNewsTracker/RegionSettledArticles | +0x10, Region8×0x4 | 76DFF20; DWORD GUID rows. |
| GlobalConfig/GUIDRegionReplacements/GUIDGroup | +0x10c8, Region8×0x4 | 2255B90 ->76484C0; Dynamic outer vector header at10C8; each heap record is20 bytes=8 DWORDs. Region growth changes record stride/allocation/copy, not necessarily top owner1198. |
| GoodValueBalancing/WorkforceData | +0x20, Region8×0x20 | 765E220; Region row contains its own dynamic values and scalars. |
| RightClickMenu/RightClickMenuRegions | +0x18, Region8×0x18 | 78AC080; Vector header per Region; following MinBorder atD8. |
| CraftingPopup/ItemFilterPerRegion | +0x24, Region8×0x4 | 74D9FD0; DWORD GUID rows; actual protected property-getter forwarding targets and exact-address callers now recovered; selected consumers are being integrated. |
| SessionTradeRoutesScene/GoodFilter/FilterPerRegion | +0x3c, Region8×0x4 | 20BB0D0 ->73A8AC0; Other outer dimension4, each row20 bytes=8 Region DWORDs. Preserve outer4. |
| MetaSoundConfig/STRegionConfig | +0x74, Region8×0x4 | 22B0AB0; DWORD GUID rows. |
| RegionRewardPool/RewardPools | +0x10, Region8×0x4 | 2364EF0; DWORD GUID rows occupy owner tail through30. |
| ConstructionAI/EconomyRules/ConstructionMaterials/SupplementSessionAdditions/PerRegion | +0xb8, Region8×0x18 | 217D5E0 ->74C6710; EconomyRules+88, ConstructionMaterials+18, SupplementSessionAdditions+18. Vector headers. |
| ConstructionAI/LookAndFeel/Ornaments/PerRegion | +0x208, Region8×0x130 | 2183200; Eight composite rows throughB88, then further LookAndFeel fields before TradeRules atC10. |
| ConstructionAI/MultiSession/RegionPriorities | +0xd64, Region8×0x4 | 218B520; 8 DWORDs endD84 at ScholarConfiguration. |
| ConstructionAI/DefenseStructuresGround | +0xdf0, Region8×0x40 | 218B520; 8 composite rows endFF0 at DefenseStructuresAir. |
| ConstructionAI/DefenseStructuresAir | +0xff0, Region8×0x38 | 218B520; 8 composite rows end11B0 at ShipConstructionBonus. |
| ItemCrafter/CraftableItemsInRegion | +0x10, Region8×0x18 | 76FD370; Vector header per Region; tail endsD0. |
| ItemSocketSet/RegionSetBuff | +0x14, Region8×0x4 | 229EBB0; DWORD GUID rows;8A9700 defaults out-of-range ordinal to1. |
| MapGenerator/MineSlotCountPerResourceAmount/Region | +0x28, Region8×0x18 | 22A76E0 ->772F120; ResourceAmount3 outer rows, eachC0=Region8×IslandSize3 Min/Max DWORD pairs. Preserve both3 dimensions; these are not vector headers. |
| MapGenerator/MaxDecorationIslands | +0x268, Region8×0x4 | 22A81D0; 8 DWORDs at owner tail through288. |
| GeneralIncidentConfiguration/PerRegionUnlocks | +0x270, Region8×0xa0 | 224EE90 ->763DAC0; Region8 outer dimension; each row5 IncidentType cells of20 bytes. ParticipantIncidents BYTE[169] at1C0 precedes this array. |
| GeneralIncidentConfiguration/IncidentCommunication | +0x7a8, Region8×0x60 | 22505B0; 8 composite Region records. Top ownerAC8. |
| Incident/ResolverConfigurationPerRegion | +0x160, Region8×0x40 | 2272A80; 8 composite Region records end360. |
| Incident/IncidentMurmur | +0x3c4, Region8×0x2 | 2272A80; 8 WORD values; do not model as DWORD array. |
| IncidentFestival/FestivalsPerRegion | +0xcc0, Region8×0x4 | 22791C0; 8 DWORDs at owner tail throughCE0; separate FestivalType count25 is unchanged. |
| GlobalConstructionAIBalancing/RegionStreets | +0xd8, Region8×0x24 | 225B800; 8 composite Region records through1F8; separate PlacementScoreTypes count43 remains independent. |

## Actual consumer differences and state archive

RegionRewardPool consumer F68B90 resolves current Session->Region property20227E0 and reads DWORD `pool+10+4*RegionWORD` without its own8 check. In contrast recursive validation A61440 and expansion ADA4A0 explicitly enumerate8 RewardPools. Both selection and enumeration must be migrated; widening only the data reader would preserve different native limits.

WorkforceTransferFeature consumers1014230 and1014B50 call1013990 for their selected ordinal and require ordinal<=7. The latter reads `property+10+4*ordinal`. ItemSocketSet8A9700 instead starts from the common SetBuff+10 and, only when that is zero, reads `RegionSetBuff+4*ordinal`; an ordinal above7 is deliberately replaced with1. These are different failure/fallback policies. Neither is evidence that a hypothetical ninth Region is already supported. ItemCrafter1059A00 directly iterates the vector header at `property+10+18*receiverRegion`, whereas2529510 explicitly searches all8 regional vectors for an item.

The ConstructionMenu/RightClickMenu derived runtime state also has a positional named archive226200. `RightClickMenuSettings` serializes8 records of50 bytes starting at receiver+0. Row242F40 ->25A230 holds LockPosition at+0 and9 ButtonConfig entries of8 bytes at+8; serialized child count is clamped to9 on input. The global IsLocked field touched there is not silently assigned to each Region row. `ConstructionBarSettings` serializes8 records of30 bytes at receiver+280, each containing dynamic PinConfigLeft and PinConfigRight vectors at offsets0/18 via242FC0 ->25AC40. Both outer array readers clamp input counts to8. Separate QuestTrackerSettings count11 is unrelated to Region and must remain independent.

218700 serializes CompanyLevel and passes receiver+8 to226200;234EB0 is a named wrapper. A86FA0 invokes the existing asset-to-runtime updater226B50 for16 UI company records with stride568. This establishes another Region-indexed settings owner and archive dimension; revision6 below identifies the concrete CorporationProfile wrapper, body, lifetime and archive; this earlier bounded observation did not yet establish those joins. Changing the asset owners alone cannot migrate these derived tables or their archived positional counts.

The actual checked array owner vtables retain the same9-slot boundary through40. ConstructionAI, RandomMapObject and ItemCrafter have slot20 ->6B010, whose original bytes are `B0 01 C3` (`mov al,1;ret`); most checked peers return AL=0 through783C0. RightClickMenu additionally has slot38 ->2373EE0. No asset-cache meaning is inferred merely from these Boolean leaves. External cache integration is an independent shared audit.

## Distinct dimensions and discovery limits

Nine further Flags/Choice owners have concrete vtable/factory/clone identities in the receipt, with widths, parsing behavior and actual consumer dispositions below. The corrected bounded direct-getter census includes375 unique entry candidates across25 Array-property owners; it is not a universal alias census. Forwarding getters without unwind ranges require exact-address incoming edges on the query result itself as well as range-owned edges. Treating an empty ranges list as no incoming calls was a local adapter error and has been corrected. Selected complete reader/lifecycle exports, pagination and original spans are retained.

Region expansion and ParticipantID expansion share physical owners: GeneralIncidentConfiguration constructs ParticipantIncidents BYTE[169] at1C0 before Region PerRegionUnlocks at270; Region property contains PredefinedCityNames169×18 vector headers before IrrigationConfig. These dependencies require one combined offset/allocation plan. Counts3,4,5,9,11,16,25,43 and169 in this chapter belong to distinct dimensions or containers and are not changed just because Region grows.

## Masks, scalar choices and logical versus physical capacity

| Schema field | Reader RVA | Physical storage | Actual consumer / remaining scope |
| --- | --- | --- | --- |
| AnimalBase/AutoSpawn_Regions | 2061CB0 | property+30, DWORD | EA48B0 rejects Region>=8 before bit test |
| ThirdParty/AllowedRegions | 20FC9A0 | property+10, DWORD | 1187130 rejects Region>=8 before bit test |
| RandomIsland/IslandRegion | 2354A00 | property+18, DWORD | positive property->metadata->request->resource matcher chain closed in revision6 |
| ResourceSetCondition/AllowedRegion | 236DD10 | property+14, DWORD | 117DBB0 and117E9F0 reject Region>=8 before bit test;2040C60 also aggregates masks into derived maps |
| NewspaperBalancing/ActiveInRegion | 22E1280 | property+178, DWORD | 9AFE90 requires ordinal<=7 then9D9900 rejects>=8 and tests DWORD |
| ObjectPool/Objects/Region | 230F260 | dynamic8-byte row+4, DWORD | CB5310 recursively expands GUID+mask records; nonnegative Region>=8 is rejected |
| ConstructionAI/EconomyRules/LimitBuildingsPerIsland/Regions | 217F4F0 | dynamic limit row+0, DWORD | runtime-child limit initialization and mask bound joined in revision4; shared asset codecs remain separately audited |
| EconomyFeature7/AreaProductShortageNotifications/ExcludedRegions | 21EE380 | dynamic notification row+8, DWORD | retained authoring/parser/storage; schema explicitly says gameplay code commented out; correct owner2FF in revision6 |
| Product/AssociatedRegion | 2334B10 | property+30, DWORD | 15D2740->6DCAEC0 mask consumer rejects>=8; revision6 |

Original instructions verify DWORD writes/OR operations, including Newspaper22E25D8/22E2639 at178 and Product2334EEF/2335056 at30. A DWORD has physical space for a bit8, but these readers and native bitset consumers have an independent logical eight-position contract. Widening a mask does not automatically require resizing its owner; changing the converter alone does not remove a consumer bound. The original XML readers distinguish an absent flag element from a present parsed mask: the present path clears the existing DWORD before accumulating recognized tokens. Inheritance/default-copy and malformed-name handling are field-specific and must retain the recorded contracts; effective default ContainerValues chains are explicitly described for the complex nested owners below.

| Scalar Region schema field | Reader RVA | Existing storage |
| --- | --- | --- |
| MapGeneratorInput/SetRegion | 22A8900 | property+1A, WORD |
| ObjectmenuKontorScene/RegionGoodFilter/Region | 23030C0 | dynamic12-byte row+8, WORD |
| ConstructionAI/CrafterConfiguration/CrafterConstruction/Region | 217BA40 | dynamic crafter row+4, WORD |
| ConstructionAI/MonumentConfiguration/Region | 2186F70 | dynamic monument row+4, WORD |
| PopulationGroup7/Regional | 232C0C0 | property+28, WORD |
| Product/ProductionRegions/RegionType | 23340D0 | dynamic production row+0, WORD |

These six additional Choice readers search the compiled eight Region names and store16-bit ordinals. Their `[NONE]` handling writesFFFF, while an unmatched ordinary name preserves the current field value in the checked paths; an arbitrary XML-only added name is therefore not a new ordinal. The physical WORD field alone does not require owner growth for a ninth valid value. Its actual selected consumer or array/bitset used downstream can still reject the value. Kontor2460030 returns the dynamic RegionGoodFilter row's WORD+8 after GUI-index selection/clamping, linking that Choice to ItemFiltersScene275E410's unchecked array index. The earlier RegionID and TemplateRegion paths retain their separate historical evidence.

GeneralIncidentConfiguration accessor89CB30 resolves current Session->Region, falls back to ordinal1 if the Region asset/property is missing, then reads `property+270+(Region*5+IncidentType)*20` without its own8/5 bounds. Its IncidentCommunication accessor89B9A0 instead requires Region<=7 and communication index<=23, then reads DWORD `property+7A8+Region*60+index*4`. Incident ABA990 independently reads WORD `Incident+3C4+2*Region`, falling back to Region1 if the Region property is missing. These contracts require separate migration, preserving the unrelated incident and communication dimensions.

MapGenerator1180D60 reads MaxDecorationIslands at `property+268+4*Region` with the Region WORD from generator state+13B0 ->+C; the selected access has no local8 bound.117F560 reads the MineSlotCountPerResourceAmount table through the actual expression `property+28+8*((Region+8*ResourceAmount)*3+virtualIndex)`. This is the existing ResourceAmount3×Region8×IslandSize3 Min/Max-DWORD-pair layout; widening Region changes the resource outer stride even though ResourceAmount remains3. RandomMapObject uses the corresponding3×C0 embedded Min/Max-pair matrix; revision7 closes its override consumer.

The named UI archive chain is now bounded through23FB70 ->218700 ->226200.218700 calls the nested settings `PeerSettings`;234320 owns a PeerData collection and also reaches23FB70, while217840 invokes234320 and separately invokes234EB0 under Settings. A86FA0's native source log identifies CMetaGameLoader::LoadSaveGameFinalize and refreshes the16-record derived table, and revision6 below joins the CorporationProfile allocation and lifetime. The complete save-format compatibility plan remains separate from identifying this named archive.

**Inventory:**55 schema bindings have native reader/physical-storage disposition (37 Array,10 Flags,8 Choice); earlier historical evidence owns five. The currentBindingDispositions table separates required capacity changes, actual native consumers and bounded provenance. Shared cache/Session/Participant assembly belongs to the coordinating specification, linked below; runtime acceptance remains unperformed.

## ConstructionAI cached property and regional runtime owner

This group closes a positive alias chain beyond the property-getter call census.7EC2E0, E21AF0 and148AA00 allocate370 bytes and invoke18C2020. The constructor places8 regional child pointers in `[owner+8,owner+48)`, using each loop ordinal to query the existing metadata Region map. For a present metadata record it allocates9B0 bytes and invokes18CA3B0; otherwise it stores null. The child stores owner backpointer QWORD+9A0, Region WORD+9A8 and a derived GUID DWORD+9AC.18CA900 is a reset called by that constructor, not the deleting destructor. These dimensions are separate from the child's other constant-sized internal containers.

Deletion is also bound to8: the first virtual target18C23A0 is an original E9 forwarding thunk to6EAAF50, which calls18C2490 and optionally frees the top owner when the deleting flag bit0 is set.18C2490 calls18C2700 and frees each non-null child, nulls all8 slots, then destroys the owner's other containers. Consequently a ninth metadata Region cannot appear in this existing runtime owner merely by extending the XML name table. The8-pointer storage, creation and destruction loops plus following field offsets and370-byte allocations are concrete migration requirements. The table after the first runtime virtual entry is not assumed to be the nine-slot asset-property interface described earlier.

18C2BF0 selects a configuration asset through203F100, resolves native property2C8 through20230E0, and stores the resulting configuration pointer at runtime+360. This is a persistent alias used by methods that never call20230E0 themselves.1450130 returns the runtime owner from its input object+D0, or a separately initialized static default runtime owner when that pointer is absent. Its existence does not guarantee a non-null configuration pointer for every possible caller state.

Defense consumer1467400 obtains this runtime owner via1450130 and reads its+360 configuration. It uses a Region WORD from the source object+C0: mode arg4==0 selects `config+DF0+Region*40`, mode1 selects `config+FF0+Region*38`; it invokes14676F0 with that selected row and later iterates the row's lists. The selected index access has no local Region<8 guard.18C9110 independently enumerates8 Regions, checks each bit of a derived Region mask, and searches the Ground and Air row lists at those same bases/strides. Both indexed and enumerating accesses must be migrated with the configuration layout.

RegionPriorities has another distinct native contract. The sorting/heap helper family18FFA30,18FFD10,18FFF50,190AE80,19102E0 and1910450 selects DWORD `config+D64+4*Region`; each checked comparison replaces an ordinal>7 with1 before indexing.1910450 shows the policy on each operand of its three-way ordering step.18C13B0 instead rejects Region>=8 before testing a Region mask and combining that RegionPriorities entry into its candidate score. Replacing only the8-element asset array would preserve both fallback/rejection policies. These routines are selected concrete consumers, not a claim that no other escaped aliases exist.

The LimitBuildingsPerIsland flag chain is joined through the same initializer18C2BF0. For each of8 regional runtime children it reads config vector headers+1D8/+1E0, iterates1C-byte limit records, reads that child's Region WORD+9A8, rejects ordinal>=8 through22FDB0, and tests the record's DWORD mask+0. Passing records contribute to the child's dynamic limit vector+60/+68 with18-byte rows; record Building GUID+4 participates in ordered insertion. The native bitset bound and derived initialization loop are required changes independently of the flag parser's eight names. Other record quantities preserve their existing field-specific meanings.

The current independent original source receipt covers371 selected functions/thunks and492 unwind/explicit parts with60,758 decoded instructions. One chained range18C97FF..18C9DD0 has a four-byte tail not accepted by the independent linear Capstone decoder. The complete original byte span is hashed; the tail is explicitly uncertified as instructions. The used defense loads18C98C7/18C98F1 lie inside the decoded prefix, and the complete840-line BN function export is retained. No inferred semantics or implementation approval is derived from the opaque tail.

ConstructionAI's Ornaments and Supplement regional defaults and actual consumers are integrated in revision6 below; the Crafter/Monument Choice group is joined below as well. Existing XML, schema, native property and runtime owner dimensions are kept distinct throughout this register.

## Revision5 correction: rejected EconomyFeature7 parent join

The earlier working candidate joining nested ExcludedRegions reader21EE380 to parent21FF430/property2A9 was incorrect.21FF430 is an ExpeditionFeature binder with EventLimits, AttributeImpactOnStartMorale, FeedOption and ExpeditionRegion fields. Its368-byte allocation, constructor21FE910, default-copy21FECC0, getter20211E0 and clone2201940 must **not** be used as EconomyFeature7 evidence. The actual ExcludedRegions reader21EE380 and DWORD row+8 remain positively verified; the correct property2FF parent is joined in revision6 below. The revisioned receipt explicitly records this rejected candidate and the separately verified correct owner. Source exports for the rejected candidate remain provenance, not support for that Region binding.

The exact-address caller census for forwarding property getters has also been corrected: those addresses can have incoming edges even when the query's ranges list is empty. The query supplied those edges; the local extraction adapter originally omitted its top-level incoming_edges. Recovered actual consumer groups now include HarborProp, IslandSettledNewsTracker, CraftingPopup, CommuterHarbourScene and MapGeneratorInput. No absence-of-use conclusion is supported by the omitted adapter rows.


## Revision6: positive defaults, derived owners and archive joins

The current revision integrates separately hashed original-source support packets for RandomIsland/resource masks, EconomyFeature7, StreetOverlay, ConstructionAI Ornaments, SupplementSessionAdditions, MetaSound, GoodFilter and Incident/Festival. The receipt embeds their evidence manifests and hashes their complete notes. These are positive field joins, not an absence-of-xrefs argument. Static requirements and proof limits stay explicit; revision history records the earlier limits without treating them as current blockers.

### GlobalConfig GUID replacement heap rows

20164E0's property is cached by2043370 at62D5058. GUIDGroup uses headers+10C8/+10D0 and dynamic rows of20 bytes: eight DWORD GUIDs. Effective default2256960 opens GUIDRegionReplacements/ContainerValues/GUIDGroup, reads AssetGUID into scalar6424AA4 through2255B20 and refreshes the eight-slot default row6424AB0 through2255D00/2255E30. Initial zero is not an immutable fallback. Main XML2258140 selects an inherited/default row, grows through22E7020, copies through2255DA0 and parses overrides through2255B90->76484C0.

Clone225AED0 allocates1198 and uses225AF20; its vector copy22EFC00 divides byte counts by20, allocates row-count×20 and invokes22F3F80->77971F0 to copy eight DWORDs per row. Growth22E7020 and move22F2AF0 also embed20. Clear22E35D0 and destruction22E3660 traverse20-byte rows; destructor2257520 reaches the latter. Expanding the heap row does not by itself enlarge the18-byte header or the1198-byte top owner. It does require coherent defaults, strides, byte-count arithmetic, allocation, copy, teardown and consumers.

B24640 searches all eight cells of each row for its input GUID, then returns that row's current Region cell; the selected access has no local Region<8 bound.762E60 independently enumerates eight Regions and searches eight cells while building derived mappings.1165670->6D47C70, reached from8D95A0, treats row[1] as a canonical key and adds nonzero values from all eight cells to a derived map. These are separate logical dimensions and must not be reduced to a single XML count replacement.

### Concrete CorporationProfile and PeerSettings storage

The outer named archive entry9E4720 is CorporationProfile. On the checked load path it allocates5768 bytes: a0x10-byte reference wrapper and5758-byte profile body, constructed by217620. The original wrapper first virtual BC5A0 adjusts RCX by10 and forwards to body virtual217770 with deleting flag0.217770 destroys its PeerData collection through23F0B0. This identifies a concrete native profile owner, without claiming the entire save container or a complete migration policy.

The profile embeds a PeerData small vector at+B0 with inline capacity16. Each568-byte record contains CompanyLevel at0 and PeerSettings at+8. The inline region ends at profile+5730, followed by its count and other fields.231030 constructs16 records;244950 grows/copies using568-byte strides;23F0B0 destroys each record's settings and frees heap storage when applicable.219040 selects a current peer, falling back to the first record for PeerID>15. Those16 peers are not Regions.

PeerSettings size560 contains RightClickMenuSettings eight×50-byte rows at0, then ConstructionBarSettings eight×30-byte PinPairs at280. Each RightClick row holds LockPosition and nine ButtonConfig entries.225EB0 constructs it;250170 and218330 copy the initial280-byte block as five80-byte chunks rather than a literal eight-iteration loop. PinPair226120 zero-initializes30 bytes,250550 deep-copies both vectors through250A10 and218650 destroys them.218260 destroys the settings including eight PinPairs. Changing the regional dimensions also moves the following settings fields and affects record strides, allocation, temporary stack objects and all inline/heap copy/destruction paths.

217840 serializes PeerData through234320 for checked context tags5/B;23FB70->218700 serializes CompanyLevel and PeerSettings through226200. Context tag7 reads legacy Settings via234EB0->226200, moves it into the selected peer, then applies2272B0 to each of16 records. No unproved version meaning is assigned to those tags.226200 clamps both regional archive counts to8, while each RightClick row separately clamps its ButtonConfig count to9. QuestTracker count11 stays independent. A86FA0's CMetaGameLoader::LoadSaveGameFinalize refreshes all16 records through226B50. Under a design preserving the current inline representation, a ninth50-byte and30-byte Region row adds80 to each settings/record, then800 to the16-record inline region; those are conditional layout arithmetic, not an approved implementation.

ConstructionMenu also has real asset consumers beyond this archive:2040C60,2038AD0 and23B9B30 enumerate eight RegionMenu rows;24A62E0 selects Region*60 and an independent menu-mode*18 subrow. CraftingPopup2462650/245B5B0/245BD50/2EF5160 select DWORD+24+4*Region without their own eight bound in the checked paths. HarborPropB0D650 instead requires current Region<=7 before selecting its30-byte row. Commuter2691EB0/2692960 select regional vector headers+20+18*Region without a local bound. Island newsB89440 reads+10+4*Region; its separate early ParticipantID check is not a Region guard.722190 copies MapGeneratorInput's WORD+1A into descriptor+C.

### ConstructionAI effective defaults and actual use

Ornaments has three nested effective default levels, not a universal zero record:2184520 (Ornaments) ->2182F90 (PerRegionEntry) ->21826D0/2182920 (PerUsage). The global usage default6420540 is copied into four usage rows of6420590; the resulting region default64206D0 is copied into eight130-byte rows of6420810.2184480 deep-copies those regional records.18C42B0 enumerates eight Regions×four Usage rows. Actual selection18CF230 reads Region as WORD runtime+9A8, rejects unsigned>7, selects config+208+130*Region, uses probabilities+120/+124/+128 and four Usage groups. Its four cache-mask checks independently reject>=8. The original mask writer18C9374/377 copies Building property DWORD+70 to cached GUID node+184; it joins the defense/ornaments readers to Building.AssociatedRegions.

SupplementSessionAdditions has eight18-byte vector headers at+B8, ctor217D540, deep-copy217DF10 and dtor217FAC0. Effective defaults217DF80->217D300 refresh global6420100 from64200E0 before overrides.146FD70 reads unsigned Region WORD+C0 and replaces values>7 with1 for the configuration-table index; its CivLevel WORD+C2 is independently capped5. Callback146FF20 passes the original Region to18C3590, which independently accepts<=7 into the runtime owner's eight child pointers and otherwise returns a separate static child. Removing only the first fallback would not change the second policy. GlobalConstructionAIBalancing18C2BF0 reads D8+Region24 and copies nine DWORD street fields into each regional child's+3C..5C.

### Additional flags, scalar and rendering/audio joins

RandomIsland's DWORD+18 reaches temporary+0 through1175DE0, IslandMetaInfo+60 through116C450, then request+4 through1173210. The zero-mask fallback applies only when actor BYTE+F4 is nonzero and the requested Region is notFFFF; it independently rejects>=8. Resource matcher6D5A480 iterates eight Region positions and requires overlap with ResourceSetCondition DWORD+14. The initial registry enumeration1C3 selects FertilitySet assets; the actual ResourceSetCondition getter20130E0 selects property1C8. These are distinct namespaces.

Product mask consumer15D2740->6DCAEC0 rejects sign-extended ordinal>=8, then tests DWORD+30. Its return is AL via SETB, or XOR AL on failure; upper EAX/RAX bits are not certified normalized.15D27B0 independently requires Region<=7 and iterates32-byte ProductionRegions rows, WORD RegionType+0 and RequiredDLC vector+8/+10. Empty DLC vectors or a matching available DLC permit the Region comparison. PopulationGroup72D6790 reads WORD+28 into a dynamic Region->group map+608 and a population-level->Region map+548; a dynamic map does not prove unrelated fixed downstream arrays support a ninth value.

MetaSound's positive native readerC4AC69 obtains property292, thenC4ACCC reads STRegionConfig DWORD+74+4*Region, with group+94. Session20228E0+10 selects a Region asset;20227E0 WORD+18 supplies the ordinal. FFFF takes768470 reset, otherwise this local access has no eight guard. The state resolves WwiseStandard2A2 DWORD+10 to AK::SoundEngine::SetState. Controller+54 caches the Region even when StateGUID0 prevents a call. Effective default is scalar6425DDC; constructor/default/copy/allocation110 and following+94 fields must migrate coherently.

StreetOverlay's nested CurrentTargetHighlight starts top+A8; its regional colors are top+B8 and its owned PathTexture pointer follows at+D8. Effective641ECF0 is read through1FF13C0->20EBAA0->20EAD20 default containers; ctor20EA590, global20E9FD0, copy20E9EA0 and teardown20EBF40->20EA670 embed the eight-cell contract. C74340 captures CurrentTarget in a closure; original leafC8D0C0 adjusts RCX+8 then jumpsC74900. That reader loads Region as WORD from node+10, requires unsigned<=7, then reads DWORD currentTarget+10+4*Region. BN's apparent QWORD node field is rejected by original instructions. Colors are converted by /255 before711720 draws the path.

The corrected EconomyFeature7 owner is property2FF/getter20267E0, constructor21EEC00, XML21EEDE0, clone21EFAB0 allocationA0 and deep-copy/reset7626A40. Notifications use header+68,24-byte rows and ExcludedRegions DWORD row+8; the next ProductThreshold+C would be overwritten by a second mask word. Primary properties-toolone explicitly says the gameplay code for this list is currently commented out; both EconomyFeature asset1010000 variants have zero explicit rows. This is retained authoring/parser/storage, not a request to reactivate gameplay. That positive source disposition closes the missing active-consumer question without inferring unused code from a failed search.


## Revision7: finite binding requirements and remaining assembly

The machine-readable currentBindingDispositions table now gives one current evidence/requirement disposition for every55 schema binding. It supersedes earlier provisional status text and does not equate collected getter exports with semantic closure. Each Array requires coherent owner layout, reader/default/copy/lifetime and actual consumer changes; Flags remain DWORD for a ninth total position, while their logical eight-position checks must grow; Choice remains WORD but its name lookup and downstream indexes must agree. Distinct resource/usage/type/peer dimensions stay fixed. The final Crafter/Monument Choice consumer results are integrated below; the coordinating audit separately owns the shared cache and cross-category assembly.

### Corrected map-generation row type

Both MapGenerator/MineSlotCountPerResourceAmount/Region and RandomMapObject/MapGeneratorSlotCountOverride/Region have ResourceAmount3 × Region8 × IslandSize3 dimensions. Each Region row is18 bytes containing three8-byte Min/Max DWORD pairs. They are **not dynamic vector headers**.2355E40 opens IslandSize, enumerates three names and reads Min/Max DWORDs;22A7380->772D1B0 is the corresponding MapGenerator leaf. The repeated six-DWORD copies in78655C0/772F120 and22A7910 independently confirm the plain value layout.22A76B0 invokes element teardown for eight18-byte rows; it does not establish a heap vector inside each row.

RandomMapObject default2356AB0->23563A0 reaches ContainerValues/Region/ContainerValues/IslandSize, resets and reads common Min/Max at6428CA0/CA4, fills the three-pair default6428CB0 via2355FD0, then refreshes eight regional rows6428CD0 via2356320 and applies regional overrides.2356DF0 copies three ResourceAmount records with strideC0 through22A7910; clone23581D0 allocates2B0 and repeats this matrix copy.2356CC0 constructs threeC0 records. The following UseMapGeneratorSlotCountOverride BYTE+270 and remaining owner fields move when the matrix grows.

Actual117F560 checks RandomMapObject's UseOverride BYTE+270, then selects Min/Max through `property+30+18*(Region+8*ResourceAmount)+8*IslandSize`. Original118006F/1180074 load the two DWORD bounds+34/+30 before117CB00 randomization. The MapGenerator base matrix is+28. For nine Regions, each ResourceAmount row grows fromC0 toD8, and both selected formulas must use the new outer Region stride; ResourceAmount3 and IslandSize3 remain independent. This corrects the working table's earlier vector-header label without changing historical pinned dossiers.

### GoodValueBalancing WorkforceData

Property1FD/getter20165E0 owns120 bytes, constructor225E460, deleting destructor225E4C0, reset225E530->7651380, XML225E600->765E220 and clone225E870. Its eight20-byte rows at+20 contain a Tiers vector (eight-byte entries: FLOAT WorkforceValue and DWORD WorkforceGUID) and FLOAT GeneralModifier at row+18. The element constructor is C89B0; vector deep copies use2133930. Constructor, reset, clone and teardown have independent eight-row contracts; later owner allocation must cover the ninth row.

Effective225E2F0->764FEF0 reaches WorkforceData/ContainerValues/Tiers, resets/reads the per-tier default through225DC80, then empties the common row's Tiers end, resets GeneralModifier and parses225DD20 into commonrow6424BC0. XML765E220 copies inherited/common rows before overrides. Initial empty/zero therefore is not an immutable authored default.

A66C60 is the positive live consumer: it resolves Building property2007CE0 and GoodValueBalancing asset22E81, finds the **first set bit among Region0..7** of Building.AssociatedRegions DWORD+70, and uses that Region to select GeneralModifier at+38+20*Region and the Tiers vector at+20/+28+20*Region. OriginalA66E43 andA66E65 contain separate bound/iteration8;A66E59 loads the source mask andA66E92 loads the selected float. No alternative empty-mask fallback is invented from the provisional pseudo-variable initializedFFFF. Expansion must migrate both selection bounds and the indexed owner layout; retaining eight iterations would never select a newly added bit8.

### Incident and Festival selectors

**Incident type lookup follow-up (2026-12-17).** The installed Ubisoft executable matched the SHA-256 above. The existing `22505B0` decompilation shows a five-iteration `IncidentTypesConfig` parser with GUID DWORDs at property `+0x10 + 4*i`. Reading the original PE name pointers at RVA `50CF3C0` confirms dense ordinals 0–4 for Fire, Riot, Illness, Explosion and ArcticIllness, in that order. The original resolver evidence follows `ABE220` from the type to its mapped Incident asset. The five-row regional unlock consumer is documented above. This establishes the existing XML lookup capacity. The follow-up did not trace gameplay event payloads, incident scheduling or save behavior.

Incident property320 allocates3D8, XML2272A80, reset2272350, clone2273F80->2273FD0. ResolverConfigurationPerRegion is eight40-byte rows at160, ending at FeedbackDangerReaction+360. Each row has a ResolverConfigs vector, six scalar fields18..2C and owned Resourcefilename slots30/38. Vector rows are10 bytes: UTF16 filename pointer0, FLOAT weight8 and SpawnPlace WORD+C, with three independent names DOORS/FEEDBACK_SPACE/DEMAGOGUE. Effective default1FF13C0->2271CB0->2271AD0/2271930 uses commonrow6425270. Ctor, dtor, two reset branches, copy and XML embed eight independently; factory and clone embed3D8.

Actual1872380 is reached through the second accessor front ABE220 and forms `property+160+40*signExtendedRegionWORD` without a local eight bound. It passes the selected regional configuration to spawning helpers1873670/1873D60 and reads row scalar values. The maximum spawn count is max(MinimumSpawnNumber,trunc(candidateCount*MaxSpawnPerChunk)); spacing multiplies MinUnitDistance by ChunkSize. A distinct actual reader of the two NextToCar filename slots is not assigned by this audit; their owning layout/XML/deep-copy/lifetime and required displacement changes are already concrete and are not omitted from the migration plan.

IncidentFestival property325 allocatesCE0 and stores **AllowedFestivals masks**, not GUIDs, as eightDWORDs atCC0.2278960 parses flags over the independent FestivalType25 name table50D40A0.794880 obtains Region through890D30, forms `property+4*(Region+330)` and passes the selected mask to794690; it filters25 festival types before unlock/weight checks and weighted selection. The Region source is original WORD+18 with missing-property fallback1; these selected accesses have no local Region<8 guard. Preserve the25 festival-type dimension while extending the eight regional mask slots, six owner count sites and both allocations.

### Trade-route filter matrix shares Kontor's Choice

GoodFilter is outer FilterType4 × Region8 DWORDs at SessionTradeRoutesScene+3C. Defaults20BEAC0 read scalar641E064,20BB240 refreshes global eight-slot row641E070. XML20BFD20, reset20BF660 and copy20C0B10 use unrolled eight-DWORD row copies and four outer records. Constructor/destructor outer stride20 count4 and inner cleanup20BB0A0 count8 must change coherently with following Headlines+BC and owned vectors+F8.

258DB60 resolves the configuration through20C1020, obtains the selected Region from2460030 and reads `config+3C+4*(ModeWORD*8+RegionWORD)`. Original258DD47/4C/51/55/59 establish both WORD sources and the fixed8 multiplier.2460030 selects ObjectmenuKontorScene/RegionGoodFilter's dynamicC-byte row WORD+8, clamping the GUI row index to actualRows-1; empty rows returnFFFF. This same Choice already indexes ItemFiltersScene in275E410. Both derived accesses need a deliberate invalid/sentinel contract; widening the fixed matrix alone does not make an unchecked FFFF source safe.


## Coordinated specification and acceptance boundary

This Region register supplies the per-binding native requirements to the [combined extension specification](enum-extension-specification-20261215.md). The [ToolOne initialization audit](enum-toolone-initialization-20261215.md) owns the shared factory/default dispatch and binary-cache boundary. The [ParticipantID specification](enum-participant-specification-20261215.md) owns the169-slot fields that move shared owner layouts. These are coordinated contracts, not reasons to rerun already closed Region field chains.

Before an implementation is accepted, the static plan must assign one coherent ordinal/name/cardinality definition, recompute affected layouts and allocations including effective global defaults, migrate all named copy/teardown paths and derived UI/AI/audio/map owners, and define compatible positional archive behavior. Future tests must exercise the added Region in inheritance/defaults, selected versus enumerating readers, invalidFFFF/fallback paths, profile serialization and loading, while checking the original eight Regions and independent dimensions. No tests requiring execution were run here; static evidence does not itself certify runtime/save/MP compatibility.


## Revision8: Crafter and Monument scalar choices

ConstructionAI's CrafterConfiguration headers+58/+60/+68 and MonumentConfiguration+D90/+D98/+DA0 contain dynamic rows of **12 decimal bytes (0xC)**. Both rows hold building GUID DWORD0, Region WORD4 and SessionType WORD6. Crafter adds RequiredUnlock DWORD8; Monument has BlockScore WORD8 and padding. Adding a Region name does not enlarge these headers or rows. Their two Region parsers217BA40/2186F70 enumerate eight names5199830; independent SessionType3 and BlockScore43 domains remain unchanged. FFFF is the none sentinel, and unmatched names preserve the effective existing value.

2189C20's actual DefaultContainerValues route overwrites the effective scalar row defaults6420020 (Crafter) and6421E78 (Monument). Crafter's vector default6420030 is cleared and rebuilt through217BE30; inherited rows use a valid Parent-InheritedIndex or the effective row default before overrides. Monument reset with no parent empties its vector; inherited/reset/clone copies use221C630 (Crafter) and221BAF0 (Monument), with counts/capacities derived from byte lengths divided byC. Neither helper has an eight-Region inline row limit. The common12B0 property and its other fixed Region arrays still require their separate relayout.

Actual14847A0 reads cached property+58/+60, loads Runtime Region as WORD context+C0 at1484890 and compares it with rowWORD+4 at1484898; each iteration advancesC. No local eight bound or RegionFFFF wildcard occurs in that selection. SessionType0 requires context+A0 bit01,1 requires bit20,2 requires both clear; other values use the common Session-accept branch. RequiredUnlock0 passes, otherwise14892D0 must pass. Matching Crafter rows add GUID->desired-count entries; duplicate matching GUIDs increase the count. The later shared18C3590 eight-child/fallback policy is an independent migration requirement.

147EAD0 likewise reads cached+D90/+D98, loads Runtime Region WORD+C0 at147EB24 and compares rowWORD+4 at147EB2B, with the same SessionType branches andC-byte stride. It retains an already accepted Monument GUID rather than replacing it with every later matching row. Building-count/context/follow-up checks remain part of the existing behavior; this Region selector does not itself read BlockScore. The appropriate capacity change is the two compiled eight-name parsers plus coherent shared Region/runtime-owner support, not an invented local8-bound patch or a new planning rule.

The final support packet preserves16 independently fully decoded original ranges with5,500 instructions, full selected BN exports, effective defaults, parent/deep-copy and actual WORD widths. Together with the other integrated packets it closes the concrete55-binding requirement register. Implementation must retain the documented distinctions and pass the combined specification's future acceptance gates; this does not assert an exhaustive mathematical non-use proof for unassigned indirect aliases.
