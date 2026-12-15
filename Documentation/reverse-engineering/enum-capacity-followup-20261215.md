# More enum entries: four category-specific capacity chains

This documentation-only continuation expands the [general enum investigation and complete XML inventory](enum-extension-overview-20261215.md). It focuses on **ItemAllocation, ParticipantID, Region and UniqueType**, following actual native consumers instead of treating a larger datasets.xml as sufficient. It records the concrete functions, fields, adjacent storage, persistence boundaries and remaining questions needed by a later implementation chat.

## Reading map and exact scope

| Category | New dossier | Newly connected chain |
| --- | --- | --- |
| ItemAllocation | [Eligibility, masks, inline text and socket persistence](enum-itemallocation-capacity-20261215.md) | Item asset choice -> socket admission -> mask bound; independent text/mask layouts -> socket entry save boundary. |
| ParticipantID | [Profiles, participants, callbacks and count sentinel](enum-participant-capacity-20261215.md) | Profile choice/save ID -> default profile lookup -> Meta/Session creation -> participant-key/OID records -> callback TLS scope -> cleanup. |
| Region | [Tourism consumer and inline region slots](enum-region-capacity-20261215.md) | Session region property -> Region ordinal -> inline specialist-pool vector -> attractiveness-dependent pool selection; owning construction/copy/destruction. |
| UniqueType | [Registry archive, stable IDs and post-read repair](enum-uniquetype-capacity-20261215.md) | Asset uniqueness fields -> scope-aware registry -> record save/load -> compiled name/ID codecs -> restricted load repair. |

All new native findings use the exact original Ubisoft image SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, version21.35902.2.34203, image base `140000000`. Addresses in the dossiers are RVAs. Binary Ninja Free6.0.10905 supplied selected complete Pseudo C; original PE tables/instructions were independently checked with pefile/Capstone. Each dossier links its machine-readable receipt. The [combined validation](../reference/validation/enum-capacity-20261215.json) records format/link checks and a fresh independent byte/artifact recheck.

This is **static evidence**, not executable-body, new-enum gameplay, save/restore, Steam or multiplayer acceptance. No enum, game file, host configuration, native implementation or mod was changed by this task. Raw analysis remains local-only in `ModDrafts/Enum-Capacity-20261215/out/`; [setup](../setup.md) resolves user-supplied sources. Earlier dated chapter/receipt bytes, category-inventory classifications and the curated function inventory retain their original scope. New evidence is additive.

## What blocks the first additional value?

Native ordinals below are table positions, not printed dataset Item IDs. Existing ModN entries are already included in the counts.

| Category | Compiled ordinary domain | Existing Mod entries | First genuinely additional ordinal | Concrete conflict beyond the vocabulary table |
| --- | --- | --- | --- | --- |
| ItemAllocation |0..42, count43 | Mod1..20 =23..42 |43 | Real `4018A0` mask access rejects >=43 through `invalid bitset position`; AllocationText is inline43 x8 bytes and the next row overlaps AllocationIcons' begin pointer. |
| ParticipantID |0..168, count169 | Mod1..20 =149..168 |169 | The old count A9 is also a participant TLS callback-scope sentinel that suppresses restoration of the prior context. |
| Region |0..7, count8 | Mod1..3 =5..7 |8 | Tourism has only eight inline region vectors; its live selector directly indexes them. A ninth vector would occupy following notification fields. |
| UniqueType |0..37, count38 | Mod1..20 =18..37 |38 | Registry keys are WORDs, but name/ID save writers and reverse readers still accept only the compiled38-entry mappings; count handling and specialized consumers remain independent. |

These are connected positive witnesses of extension work, **not an exhaustive list of every affected instruction**. Replacing all occurrences of43/169/8/38 would change unrelated numbers and would not reliably find generated readers, inlined code, object sizes or sentinels. An existing Mod slot can also have specialized consumer restrictions: the [ModuleParentType diagnosis](module-parent-mod-values-20261215.md) shows that a correctly parsed Mod9 still misses a four-type automatic-parent whitelist.

## Storage capacity and vocabulary capacity are different

**ItemAllocation:** a QWORD mask has64 physical bits, but the selected consumer validates only43 values. Even an extension restricted to ordinals43..63 must cover that gate and the separate43-row text array. Crossing ordinal64 additionally requires larger mask storage: a second QWORD would overwrite SocketScope in ItemContainer and ItemCategory in category-filter rows. Defaults, row copies and strides currently preserve only one mask word. Dynamic numbers of category rows or icon rows do not make those row layouts or the preceding text array dynamic.

**Region:** a dynamic specialist list exists *inside each region slot*. The outer region dimension is eight fixed vector headers. Enlarging a vector's contents is therefore different from adding another Region. XML binding, construction, copying, destruction and runtime indexing all have to agree on any changed outer layout; the dossier gives actual witnesses rather than inferring a safe replacement layout.

**ParticipantID:** the selected active participant registry and default-profile lookup are content-sized sorted containers, not demonstrated169-element arrays. This is a useful property, but a new key still needs profile data, creation/cleanup and correct callback scope. The169-name count, eight Human labels, a separate16-group manager allocation and16 message collectors belong to different owners. They must not be presented as one global simultaneous-player limit. MetaOID64, participant WORD and status BYTE are separate fields.

**UniqueType:** generic registry keys/vectors can carry WORD types, with Area/Session/Game scope handled separately. Save/load still translates through fixed names and stable IDs. The post-read repair's selected Game pass only repairs **Type0** from current BuildingUnique/Game asset data; it does not admit unresolved **FFFF** through that gate. Flexible live storage alone is not proof of persistence compatibility.

## Persistence: use the actual representation

| Category | What is established | What remains to establish before accepting an extension |
| --- | --- | --- |
| ItemAllocation | Fully examined socket entry codec stores GUID, activation/flags/duration and ItemReference, with no direct Allocation field. Normal insertion resolves the GUID into current Item data before the bounded mask test. | Complete ItemReference/other save domains and postload validation order; do not assume load reuses normal AddItem eligibility. |
| ParticipantID |169 names and169 persistent WORD IDs agree with the dataset; ID and name archive routes plus numeric compatibility are identified. Selected owner and participant lifetimes are connected. | All field-specific codecs, network/MP, profile-map writers and other UI/AI/diplomacy/storage consumers; all producers/readers of the colliding sentinel. |
| Region | Current asset readers and the actual tourism/session-region consumer are connected. | Full save/network/script representation, independent region consumers and complete session/region initialization for a new value. The tourism layout proof is not global closure. |
| UniqueType | Handler archive connects three scoped stores to tuple Type, compiled ID/name codecs and read-time repair.38 native name/ID pairs agree with the dataset. | Every independent codec/parser/consumer; actual old/new-save round-trips, scope repair, demolition/rebuild and network consistency. |

Permissive numeric compatibility readers that store a DWORD's low WORD do not register new XML names, enlarge name/ID writers, allocate more storage or make subsequent indexing valid. Conversely, where a codec saves a GUID rather than the enum itself, do not invent a direct enum-width requirement without following that actual field.

## Handoff for a focused implementation chat

For one chosen category, the next chat can start from the linked dossier and its receipt, then close these feature-specific gates:

1. Rehash its own executable and supplied datasets/schema; translate all names, native ordinals and persistent IDs explicitly. Establish which new values and fields the intended feature actually needs, while preserving old mappings and inter-mod ownership.
2. Expand the bounded audit to all relevant generated readers, converters, reverse conversion/count handling, serializers, storage owners and actual consumers. Treat the concrete conflicts in the table above as mandatory checks, not a complete patch-site list.
3. Decide the representation only after that audit: object layout, copies/defaults/teardown, mask width, sentinel handling and compatibility must agree. Keep physical native interception/memory ownership in the host, according to [host development contracts](native-modbase-development.md); no safe arbitrary-memory consumer API follows from these addresses.
4. Verify original values as well as added values, unknown input/default behavior and boundary neighbors. Then verify actual save/load and relevant runtime/MP paths. A parser model or successful XML load is insufficient acceptance for a changed native domain.

There is now enough detail to begin a **targeted category extension investigation with concrete contracts**. There is still no universal, already verified implementation that simply appends Mod21 to all categories. No new IDs, enum names or binary patch offsets are reserved/approved here.

## Other categories with declared Mod entries

The earlier complete inventory also records **SocketExclusiveGroup80**, **SocketScopeRadiusOverlapCategory26** and **FreeAreaType20**, each including their declared Mod slots. This continuation does not add native consumer/serialization closure for those three. Their metadata and schema users remain discovery inputs in the [original overview](enum-extension-overview-20261215.md) and [inventory](../reference/enum-category-inventory-20261215.json). The four dossiers above must not be used as evidence that those categories have the same limits, storage or expansion mechanism.
