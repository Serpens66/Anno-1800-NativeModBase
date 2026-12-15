# Additional Mod enum entries: extension specification

**Static extension specification, 2026-12-15.** This chapter consolidates the exact Ubisoft native contracts needed to add distinct values to the existing ItemAllocation, ParticipantID, Region and UniqueType categories. Read the base category dossiers together with their additive physical-width dossiers. Their binding/owner/consumer registers replace the earlier discovery worklists; historical receipts and their original limitations remain unchanged. A proposed future test is not used as a substitute for an unexamined change-sensitive native contract.

The requested feature is additional entries, not additional gameplay semantics. An extra UniqueType does not become an OilHarbor or AirshipPlatform; an extra ParticipantID does not become a human lobby slot; an extra Region does not allocate a SessionID. Existing specialized semantics remain specialized unless separately requested and audited.

## Evidence and category contracts

Exact input: original Ubisoft Anno1800.exe version21.35902.2.34203, SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred image base `140000000`. Addresses below and in the dossiers are RVAs. Game data are user supplied through [setup](../setup.md); local raw work is under `ModDrafts/Enum-Specification-20261215/out/`. Binary Ninja Free6.0.10905 plus independent original-PE/Capstone checks provide static evidence. No patched original body, new-enum game, save or multiplayer acceptance is asserted.

| Category | Vanilla count | First additional ordinal/name example | Exact schema bindings | Detailed specification |
| --- | --- | --- | --- | --- |
| ItemAllocation |43 |43 / Mod21 |6 | [Owners, weights, masks and actual readers](enum-itemallocation-specification-20261215.md), [multiword layouts and additional consumers](enum-itemallocation-mask-width-20261215.md) |
| ParticipantID |169 |169 / Mod21, only after moving the saved-scope sentinel |65 | [Participant state, capacities and scope contracts](enum-participant-specification-20261215.md), [mask owners, pools, frames and archives](enum-participant-mask-width-20261215.md) |
| Region |8 |8 / Mod4 |55 | [Region properties, flags and persistent runtime state](enum-region-specification-20261215.md), [multiword flags, derived caches and generation metadata](enum-region-mask-width-20261215.md) |
| UniqueType |38 |38 / Mod21 |2 | [Vocabulary, dynamic registries and specialized consumers](enum-uniquetype-specification-20261215.md) |

These illustrative names reserve no IDs. Dataset item ID, ordinal, persistent serialization ID, category ID, asset GUID, ParticipantID and SessionID are separate namespaces. The [earlier worklist](enum-mod-extension-worklist-20261215.md), [codec audit](enum-codecs-20261215.md), category receipts and the new category dossiers retain their respective exact evidence scopes.

Together the four categories account for **128 exact schema bindings**. The common [926-entry property-selector map](../reference/enum-toolone-property-selectors-20261215.json) identifies the native owner class before any offset is interpreted. Equal offsets or equal small constants do not establish equal types: the present audit corrects a false EconomyFeature7/ExpeditionFeature join and distinguishes plain CountRange rows from vector headers.

## Required identity model

The implementation must preserve every existing name, ordinal and serialization-ID mapping. Append distinct new ordinals; do not turn several names into aliases of an old Mod value. New IDs must be unique within the applicable category and stable across restarts, load order, saves and peers. The current research does not reserve a new range or authorize a particular registration API.

Vocabulary expansion must update each proved independent parser, name formatter, persistent-ID reader/writer, count/default/invalid branch and category-dependent flags operation. Reading a larger numeric WORD through a compatibility codec is not registration: later name conversion, indexing and masks can still reject it or corrupt another field. The `FFFF` invalid value and category-specific sentinels must remain outside the registered domain. A WORD's bit width alone does not establish a safe maximum count.

For ParticipantID, ordinary append at ordinal169 **requires relocating the A9 saved-scope control value**, including inline saves, restore helpers, exception cleanup and transported scope state. Do not retain A9 as both an ordinary new participant and a restore sentinel. Reserving an internal hole at169 is a different representation that needs explicit registered-domain validation everywhere; silently omitting that ordinal from one profile enumeration does not make the hole safe.

For the contiguous append model described here, preserve the current relationship **scope sentinel S=N**, outside ordinary ordinals0..N-1. This matters at mixed-use sites such as99B300: original99B73B loads one A9 register used both by saved-scope comparisons99B744/99B754 and the enumeration comparison99B76B; earlier99B440 also derives N-1. Choosing S different from N would require splitting those data flows. The context-pointer sentinel1 and invalid ParticipantID FFFF remain separate states and are not changed to N.

The mapping and its backing strings/tables must be ready before their first parser/default/owner use. Freeze them for the lifetime of those owners. Late insertion would otherwise combine owners constructed at one capacity with readers using another. The [ToolOne initialization audit](enum-toolone-initialization-20261215.md) identifies concrete stages and virtual dispatches; it is not an implemented early-registration capability.

New backing tables cannot simply overwrite adjacent original data. References include RIP-relative loads, explicit table pointers and image-base-plus-RVA SIB operands; a plain RIP-xref list misses the last form. A chosen relocation must satisfy each actual instruction's addressing/relocation range or replace that access through a correctly audited instruction sequence. A heap pointer cannot automatically be substituted for an encoded32-bit displacement. Resolve RVAs against the loaded module base, retain backing strings and tables while readers can reach them, and include all owned data/code spans in the host's dependency/conflict manifest. Static preferred VAs are evidence coordinates, not runtime pointers.

## Storage and cross-category dependency rules

An extension must coordinate allocation, normal construction, property-default loading, inherited defaults, clone/deep copy, normal destruction, exceptional cleanup, subsequent fields and every indexed reader. Increasing a count in an XML loop or changing an allocation size alone is insufficient. A heap-backed dynamic vector and an inline array with the same element type have different obligations.

| Shared owner | First dependency | Second dependency | Consequence |
| --- | --- | --- | --- |
| Region property, vanilla owner0x12F0 | ParticipantID: PredefinedCityNames169 headers of24 bytes at+130 | Its other Region-property fields are separate | Growing ParticipantID moves IrrigationConfig at+1108 and following fields even though this is a Region property. |
| GeneralIncidentConfiguration, vanilla owner0xAC8 | ParticipantID:169 allow-incidents bytes at+1C0 | Region: PerRegionUnlocks8 rows of0xA0 at+270; IncidentCommunication8 rows of0x60 at+7A8 | Both extensions affect one owner. Its offsets must be planned together; padding/alignment is not interchangeable with extra elements. |
| Global data cache, vanilla owner0x1608 | ParticipantID: four169-byte classification arrays at+FC0/+1069/+1112/+11BB | Region: eight vector headers at+0; derived-mask maps at+2D8/+318. Common ToolOne worker pointer+15F8 and path-mode BYTE+1602 are later fields. | Region and ParticipantID growth must share one layout. Region's header growth alone moves all later inline fields by0x18*(Nregion-8), including the separate DWORD vector at+C0. Map-node mask width is another independent allocation change. |
| Building property, vanilla owner0x158 | Region: AssociatedRegions DWORD mask+70, followed by padding before BuildingBlockPool+78 | UniqueType: ModuleParentType WORD+150 | A second DWORD can fit the existing padding; larger masks require coordinated following-field layout. Even unchanged UniqueType semantics need moved-field accesses if this owner is enlarged. The separate derived Building record and its UI-cache owners also contain a copied Region mask. |
| Reward generationF68B90 | ItemAllocation, a separate domain:43 weight DWORDs in its context | Region selects a different reward-pool dimension | These counts need independent changes even though the same function consumes both; preserve the unrelated rarity dimension too. |

Each category dossier identifies more single-category owners and runtime scratch/context buffers. Do not blanket-replace literals43,169,8 or38: ResourceAmount, other enums, property-class counts, diagnostics and unrelated libraries reuse these numbers. The new receipts distinguish identified enum capacity sites from such exclusions.

## Capacity tiers and layout deliverable

Let N be the number of registered native entries, including the category's existing None entry where present. It is not an XML Id or the highest assigned serialization ID. The following thresholds describe coordinated implementation work; none is permission to use an unmodified spare bit.

| Category | Additional entries within existing physical mask width | Beyond that width |
| --- | --- | --- |
| ItemAllocation |43<N<=64: resize both fixed property arrays and reward contexts, update all parsers/bounds/readers; retain one-QWORD masks. |N>=65: mask words=`ceil(N/64)`; relayout both SocketAllocation and ItemCategories, preserve wildcard semantics across every word. |
| ParticipantID |169<N<=192: the three-QWORD masks can retain their width, but all169-entry arrays, tail masks, loops, codecs and scope sentinel still change. |N>=193: masks and all enclosing state/codec copies need more words in addition to the count-dependent changes. |
| Region |8<N<=32: the existing DWORD flags can retain their physical width; every eight-region property/runtime/UI array and guard still changes. |N>=33: each DWORD-mask owner, temporary/metadata/request copy and flag consumer needs a wider representation; adjacent non-Region fields cannot be borrowed. |
| UniqueType |No category-wide bitmask is established in the inspected generic uniqueness path. The WORD values and dynamic rows do not remove fixed vocabulary/codec bounds. |Choose and validate an explicit N against every signed load, invalid/count branch and selected registry/codec. No maximum65535 claim follows. |

Before code review, produce one deterministic layout manifest per affected owner: original class/property ID, allocation sites, old/new total size and alignment, each moved member, element width/stride/count, default singleton, constructor/reset/inherit/copy/clone, normal destructor, exceptional cleanup, and the actual reader/writer sites. For a matrix, record **each** dimension and its stride. An outer ResourceAmount3, FilterType4, human8 or peer16 dimension remains unchanged when it is a different domain.

An implementation may keep an old ABI and use separately owned storage, or migrate an inline owner, but it must choose one coherent representation and route every affected access to it. A side table does not automatically intercept native unchecked readers; enlarging inline allocation does not automatically repair following offsets or unwind actions. The category receipts supply the native contracts against which that design is reviewed.

The immutable registration manifest must also contain the exact ordered old/new names, XML IDs, persistent IDs where present, supported EXE digest, effective data/configuration digest, requested N, schema coverage and deterministic peer/save compatibility policy. Reject duplicate names/IDs, sentinel collisions, unsupported capacity tiers and partial installation. This is a required implementation artifact, not an already existing public registration API.

The dependent Region layout calculations use **DWORD words,32 bits per word, alignment4**, matching its proved `ordinal>>5`/four-byte word indexing. ItemAllocation and ParticipantID use QWORD words,64 bits, alignment8. Fix that representation explicitly in the implementation manifest: a compiler-selected `std::bitset<N>` or a QWORD-based Region replacement is not automatically ABI-compatible with these formulas. Padding can absorb one new DWORD in some owners while other owners, caches or temporaries already collide; do not apply one uniform size delta to every structure.

There is a concrete signed-count boundary in ParticipantID validator216190: original216278 compares AX with CX=count and21627B uses signed JGE. Leaving that comparison WORD-wide requires positive signed count **N<=32767**, hence highest ordinary ordinal<=32766; atN32768 the count operand becomes negative. This is a necessary local algebraic limit, **not** a claim that every N below it is globally safe. Supporting larger counts requires changing this signed-count representation as well as all other applicable capacities. Persistent IDs and FFFF have their own separate limits.

## Lifecycle and persistence contract

Existing vanilla IDs and existing save meaning remain invariant. A new-name/new-ID round trip must use the same mapping in every participating archive and peer. Numeric payload acceptance is separate from semantic validation and capacity of the receiving owner. In-flight commands can carry identities/GUIDs and resolve current asset configuration when executed; they need not contain the enum ordinal observed when the command was queued.

UniqueType's zero-Type load repair is not a general remapping engine. A nonzero old Mod9 does not automatically migrate to a new Mod21. Its Game registry is GUID-keyed, while Area/Session keys include Type/GUID/OID. Participant context restore sentinels are control states, not ordinary participants. Region runtime settings and UI caches can have their own save dimensions beyond asset properties. Item reward generation has a capacity-sensitive context in addition to the authoring property.

The documentation specifies compatibility obligations; it does not claim that a vanilla client can read an extended save, that removing the extension is safe, or that different registration sets can communicate. A future implementation must define and enforce a deterministic compatibility policy, supported profile and failure behavior before activating the extension. These are implementation decisions, not newly discovered vanilla guarantees.

For ParticipantID's Sellable mask archive, a longer high-first bit string is particularly incompatible with the old reader: it consumes the **first169 characters**, so a new leading bit shifts old identities rather than merely being ignored. A supported migration must decode by the saved format/count and align existing ordinals deliberately. For Region, persisted UI profile rows are another representation in addition to Session generation state. An existing-save test of one representation cannot certify the other.

## Implementation sequence and acceptance boundary

This is a derived ordering requirement, not a prescribed unverified hook:

1. Verify the supported executable/data identity and the complete category-specific site set. Reject unsupported input before mutation.
2. Resolve and freeze the category mappings and capacities, including all shared owners and physical flags widths.
3. Install coordinated vocabulary, codecs, owner/lifetime and consumer changes before the first affected property/default/asset or runtime object is created. If that timing cannot be provided, do not activate a partially installed category.
4. Preserve old behavior and mappings. Exercise the first new value through every binding type and real consumer family, including defaults/inheritance, clone, teardown and constructor-failure cleanup.
5. Verify creation, queued work, reload/retention/removal and actual old/new-save round trips. Separately verify peer mapping agreement and the category's actual transported state. These tests have not been performed in this documentation-only task.

Physical patches and native memory remain owned by NativeModBase under its [host contracts](native-modbase-development.md). This specification does not grant consumers pointers, arbitrary writes or trampolines, and does not invent an enum-registration SDK.

## Completion register

| Group | Static specification delivered |
| --- | --- |
| ItemAllocation,6 bindings | Fixed text/icon/weight arrays and reward contexts; socket/filter layouts, defaults, inheritance, clone/growth, actual eligibility/search/UI consumers; all-word wildcard and following-field contracts when masks exceed64 bits. |
| ParticipantID,65 bindings | Compiled name/ID/format/bounds fronts; profile/cache arrays, dynamic keys and candidate buffers; normal/inline/exceptional saved-scope state; Season/Sellable/Attacker mask owners, defaults, pools, stack frames, consumers and specific archive representations. |
| Region,55 bindings | All schema owner models and lifetime/consumer dispositions; fixed arrays/matrices, runtime children and persistent UI state; ten flags chains, metadata/file/async handling, derived masks, Building/UI caches and shared data-cache layout. |
| UniqueType,2 bindings | Both property routes and effective defaults; independent vocabulary/codec loops, scope-keyed registries, commands, registration/removal/reconciliation and specialized consumers. No bitmask or fixed Type-row array is invented for its dynamic registry. |
| Common initialization | Exact926-selector property map, factory/type resolution, defaults/inherited input, ordinary XML and actual alternative Values archive consumers; first-use/immutability and coupled-installation requirements. |

The [final validation receipt](../reference/validation/enum-specification-20261215.json) pins this revision and the category/site ledgers, rechecks original byte/source/artifact identities and preserves historical pins. The category receipts remain authoritative for positive joins, bounded search fronts and explicit exclusions. In particular, a producer-only derived map is not described as an active gameplay query without a witnessed query, and a shared helper is not assigned exclusively to one enum by its small count.

This completes the **static native feature specification for the pinned Ubisoft build and supplied schema**, including the physical-width stages; it does not assert a mathematical proof of all indirect whole-program behavior. The remaining deliverables belong to implementing and accepting a chosen extension: select finite capacities/IDs/layouts, provide the early host capability and exact physical patch/conflict manifest, then exercise supported game/save/network behavior. No extension, registration SDK or successful live outcome has been produced by this documentation-only audit. An implementation chat should start here and in the category receipts, not reopen the superseded historical worklist as if no owner audit existed.
