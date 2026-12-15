# Enum expansion: ToolOne initialization and property dispatch

This shared static audit connects the four [enum specifications](enum-extension-specification-20261215.md) to actual default/property/template/asset loading. It establishes ordering obligations and the two different property dispatches. It does not expose a new host API or certify a cache format from a virtual-slot number.

Exact input is the original Ubisoft EXE SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, version21.35902.2.34203, image base `140000000`. Addresses are RVAs. The [receipt](../reference/enum-toolone-initialization-20261215.json) pins complete selected Binary Ninja artifacts, independently checked original PE bytes, the small stage dispatcher, vtable pointers and the full default dispatcher. No game, original function body, modified layout, save or peer was executed. Raw artifacts are local-only under `ModDrafts/Enum-Specification-20261215/out/`, including the independent review under `items/toolone-review/`.

## The worker and published registry

The data-cache constructor`20365B0` allocates a0x180-byte worker, constructs it through`2042BF0`, and stores it at cache+15F8; cache BYTE+1602 selects the path mode. Start function`2037DB0(cache*)` calls`2043D90(worker,mode)`, increments worker+48, then submits a stage0 task through`1F74AE0` using worker path+B8.

`2043D90` creates a **0x5798-byte asset registry**, stores it at worker+40 and publishes it as global`62D5060`. This is a registry owner size, not the capacity of an individual enum. It initializes three path strings:

| Worker path | Selected export path when mode is nonzero | Other mode |
| --- | --- | --- |
| +B8 | data/config/export/main/asset/properties.xml | data/config/game/asset/properties.xml |
| +D8 | data/config/export/main/asset/templates.xml | data/config/game/asset/templates.xml |
| +F8 | data/config/export/main/asset/assets.xml | data/config/game/asset/assets.xml |

The worker's stage callback is vtable52A7300+28 ->**2044830**. Binary Ninja does not expose it as an analyzed function; an independently decoded reachable original CFG over exactly`2044830..2044899` establishes the complete small dispatcher. It selects DWORD[task+50], reads the incoming buffer pointer and DWORD byte count from task+38, then tailcalls:

| Stage | Target | Connected operation |
| --- | --- | --- |
| 0 |20448B0 | Properties/default preparation and subsequent template task. |
| 1 |2044B50 with flag0 | Templates and subsequent asset-task submission. |
| 2 |2044E40 | Asset input and selected scenario/additional-file work. |
| 3 |2044B50 with flag1 | Additional template path and selected completion work. |
| other |ret | No inferred enum-registration fallback. |

Completion`2037E40` processes/waits while worker+4C is below worker+48, calls`2044040` when needed, then reaches cache rebuilding`2040C60`. This proves a connected staged loader and completion fence, not a universal main-thread callback or an implemented pre-data extension hook. The opaque/protected entry operations in2033790 are not promoted from decompiler-uninitialized register artifacts into a clean callable contract.

## Properties create actual typed native owners

Stage0`20448B0` reaches`2031CC0(registry,buffer,size)`. This constructs the local input reader and invokes registry subview+8 through virtual+8. Original vtable52A7810+8 resolves that call to**2034A60**; it enters the named **Properties** node and calls**2034360**.

`2034360` distinguishes **DefaultContainerValues**, **DefaultValues**, and nested **Groups/Group**. Its ordinary-property branch reaches**1FF0A10**. The complete Binary Ninja disassembly and original instructions establish:

1. Initialize/look up the property-name index through1FF06E0/global62BE128.
2. Read the selected property-class identifier from the name-index node and call **1FE8000** to allocate/construct that property class.
3. Register the resulting property pointer in the owning collection.
4. At **1FF0D18**, call **property vtable+8** with the reader.

This is the actual dispatch to the category-specific XML binders documented in the four dossiers. The property factory's39E class/name entries are not ItemAllocation43, ParticipantID169, Region8 or UniqueType38. Adding members to an existing category does not add a property class, and does not justify widening39E or every small loop in the registry.

The [complete926-position original property-selector map](../reference/enum-toolone-property-selectors-20261215.json) joins name table5F05130 to factory case table1FEF868. Use it to validate a proposed schema/owner join before following a getter. For example **EconomyFeature7=2FF**, factory case1FEE37A ->0xA0 allocation/21EEC00/vtable52D74E0; **ExpeditionFeature=2A9** is a different property, whose21FF430 reader and0x368 owner must not be assigned to EconomyFeature7. Similarly, a registry enumeration of FertilitySet1C3 can yield an asset whose separate ResourceSetCondition getter selects1C8. Property selection, the asset's other properties and nested enum domains remain separate identities.

## Container defaults overwrite initial singleton values

The **DefaultContainerValues** branch calls**1FF13C0(reader)**. Its complete3080-line Binary Ninja export was checked in four contiguous pages; original`1FF13C0..1FF6562` contains5218 decoded instructions. Selected original name-table slots, node opens and loader calls prove these connections:

| Property | Name slot / class ID | Actual default loader |
| --- | --- | --- |
| ItemConfig |5F06848 /2E3 |1FF5310 ->2293340 (JMP) ->**76E5A30** |
| DivingBellUpgrade |5F06AD8 /335 |1FF5C40 ->**21E8B40** |
| BuildingUnique |5F059E0 /116 |**207A810 (JMP) ->7339D40** |

76E5A30 opens AllocationText, clears DWORD globals6425A18/6425A1C, then reads Text/ItemSearchText into them. It also prepares the default icon row through2292F00. 21E8B40 opens AllocationWeightUpgrade, clears the DWORD returned by21E8AD0, then reads AdditionalWeight.7339D40 opens Uniques, initializes/clears the four-byte tuple641D5C4 and applies row parser207A460, including both UniqueType and UniqueScope.

Therefore a static zero-initializer does **not** make a default immutable. New array rows must receive the effective current container default or inherited row through the same relevant lifecycle, not an assumed zero. Expanded UniqueType names must be available before default-row parsing too. The full Building container-default helper2076EB0 ->7332D80 handles other nested fields; it is not an additional fixed UniqueType array.

## Templates, assets and later derived caches

The stage1 helper`2031DD0` enters **Templates**, then reaches`2034CD0` on the registry's template subview+50. The stage2 helper`20324A0` handles the **AssetList** wrapper or selected direct input and reaches`2031130`; that traverses Groups/Assets through`2031AB0` and per-asset routine`20309A0`.

`20309A0` reads Template, BaseAssetGUID and related selected inheritance identities, creates the asset collection, enters **Values**, and invokes its virtual+8. This returns ordinary property input to the typed property allocation/reader contract above. New enum mappings must agree across defaults, template/inherited values and later assets; patching only a live item's setter would miss their earlier construction.

After the stage fence, `2040C60` derives caches from the loaded assets. The ParticipantID classification arrays, Region configuration caches and UniqueType/profile behavior in their dossiers are later consumers of those loaded values. A larger vocabulary does not make these caches dynamically sized.

Named `A64140`, **CGameToolOneDataHelper::ReloadToolOneData**, joins unload/reload events with cache clear2038250, start2037DB0 and completion2037E40. An enum mapping used by existing owners cannot be changed merely because this reload entry is available. The old and replacement owner generations, container defaults, derived caches and outstanding identity/GUID work all need one compatible capacity/mapping lifetime. No safe late-registration or hot-removal policy is implied.

## The alternative property route is a separate contract

**1FF0D70** is reachable through virtual+20 in the inspected collection tables52A7810/52A7840/52A78D0 (pointers at52A7830/52A7860/52A78F0). Its entry selects **BYTE[serializer+40]**. This byte must not be equated merely by displacement with BYTE+40 in another SaveArchive class.

| Entry-byte branch | Locally established direction |
| --- | --- |
| nonzero | Traverse existing child nodes via serializer+90 and name table+48, resolve WORD node/name identifiers through9C350 and the name index, create/register typed properties through1FE8000, call property virtual+10 at1FF112B. |
| zero | Enumerate existing properties, select their names through5F05130, create named output nodes through98F20, call property virtual+10 at1FF130F. |

98F20 obtains/registers a WORD name key, grows the buffer behind serializer+58 if required, appends eight zero bytes at buffer offset+70 and advances that offset and node counters+74/+78.99350 is a name lookup that reaches9C350;9C350 manages the selected child cursor/stack. These are concrete node/property directions. The original code does not establish a source filename, cache generation, save section or network channel merely from these helpers.

For the specifically pinned Item, DivingBell, Building and BuildingUnique owners, slot+10 is **4EE00: C2 00 00, `ret imm16=0`**. That is zero stack-pop adjustment; it does not set RAX=0. Other checked slots include783C0 **32 C0 C3** (`xor al,al;ret`) and6B010 **B0 01 C3** (`mov al,1;ret`). Their exact local bodies do not serialize the enum-dependent arrays. This cannot prove that all asset caches elsewhere are absent or layout-independent.

### Actual outer archive consumers

The alternative route is now positively connected through two complete outer wrappers. Collection constructor**1FE6B00** installs vtable52A78D0, retains the template/baseline collection at+40, and initializes a property collection. Intersecting its665 indexed direct constructor calls with7020 explicit indirect+20 transfers yields these two witnessed owners; that is a bounded candidate-selection method, not proof against every hidden alias.

| Outer codec | Concrete collection/Values contract |
| --- | --- |
| **2070960** (pointer52A5620, vtable52A5610+10) | Under ParticipantType/Template, read the template name, resolve it through registry virtual+10 ->C1E4A0, replace collection at owner+10 with a0x48-byte1FE6B00 collection; under Values call its virtual+20 at**207111F**. Team, Coop, CompanyColor and PlayerPossessions use separate explicit codecs. |
| **2249B00** | Corresponding Peer/Template contract; replace collection at peer entry+0, then Values ->collection virtual+20 at**224A29C**. |
| **224C9F0** (pointer52E6798, vtable52E6788+10) | Peers/count wrapper with a separate16-entry bound; at224D047 dispatches peer entries to2249B00. Sixteen peers is not the ParticipantID vocabulary count. |

Here **ParticipantType is a node/structure name**, not evidence that an ItemAllocation, Region, UniqueType or ParticipantID ordinal is serialized under that label. On output, the collection's template reference+40 is cast from FWA to FVZ and its template string+48 is copied; on input09C2D0 supplies bytes/length,04F7E0 copies the string, andC1E4A0 finds the named template. The two wrappers introduce no additional43-entry allocation mask/index or regional/unique ordinal at that outer Template boundary. Their relevant extension contract is the collection/template identity, typed property factory and concrete property+10 operation.

These are real archive consumers, not inferred unused tooling. The outermost filename/dispatch and whether a particular save or scene exercises them are not established here; those facts do not by themselves create another enum-capacity field in these already inspected wrappers. Preserve and test their Values override behavior when an affected property belongs to such a template. A successful static route audit does not certify every save/network/cache source or compatibility with a different mapping.

The selected+20 calls in1FE6F30 are property-flag queries, while two selected+20 calls in2040C60 destroy local functors; they are excluded from this collection-serialization chain. Missing string references or trivial individual property slots are insufficient evidence to call the whole game XML-only.

## Derived installation contract

The proved requirement is **before first relevant default/property use**, with a stable capacity/mapping through owner destruction and relevant reload generations. This chapter does not prescribe a function-entry detour, invoke protected helpers, or claim that today's host initialization already provides that timing. A future host-owned capability needs its own exact ABI, thread, first-use, failure/partial-activation and physical-conflict audit. The [host development contracts](native-modbase-development.md) govern that implementation.

Required future acceptance must exercise effective defaults and inherited values, ordinary property/template/assets input, any supported alternative route, derived cache generation, reload and old/new saves with the chosen mapping/layout. Static stage reachability and a successful XML/model test are not runtime acceptance.
