# Additional Mod enum entries: concrete extension worklist

This documentation-only continuation targets a future mod that adds **more distinct entries to existing enum categories**, especially ItemAllocation, ParticipantID, Region and UniqueType. It adds concrete owner/copy/default/consumer contracts to the [earlier state chains](enum-statechains-followup-20261215.md) and consolidates what is known, what would be affected and what is still missing. No new entry, ID, layout, hook, API or mod implementation is created or approved here.

## Evidence map

New native findings use the original Ubisoft EXE SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, version21.35902.2.34203, image base `140000000`. Each dossier gives RVAs, fields, sources, complete selected Binary Ninja exports, independently checked original PE bytes and explicit exclusions:

| Category | New extension dossier | Earlier foundations |
| --- | --- | --- |
| ItemAllocation | [ItemBalancing lifetime and real presentation consumers](enum-itemallocation-expansion-20261215.md) | [43-value eligibility/masks](enum-itemallocation-capacity-20261215.md), [restore/reference chain](enum-itemallocation-statechains-20261215.md) |
| ParticipantID | [Fixed-flag readers and owning cache](enum-participant-expansion-20261215.md) | [names/IDs/lifecycle](enum-participant-capacity-20261215.md), [profile producer and TLS](enum-participant-statechains-20261215.md) |
| Region | [Additional inline owner, flags and55 schema bindings](enum-region-expansion-20261215.md) | [tourism slots](enum-region-capacity-20261215.md), [session/settings/save](enum-region-statechains-20261215.md) |
| UniqueType | [Profile component and object registration lifecycle](enum-uniquetype-expansion-20261215.md) | [save IDs/codecs](enum-uniquetype-capacity-20261215.md), [repair/retention/removal](enum-uniquetype-statechains-20261215.md) |

The [combined validation](../reference/validation/enum-expansion-20261215.json) pins the new chapters/receipts and rechecks original byte ranges, exports and document structure. Raw work stays local-only in `ModDrafts/Enum-Expansion-20261215/out/`; [setup](../setup.md) resolves user-supplied inputs. Historical chapters/receipts and the435-function curated inventory retain their original scope. These are static Ubisoft contracts, with no executable-body, new-enum game/save/MP or Steam acceptance.

## Define the extension without mixing identities

The following illustrative names describe the first additional value; they are **not registrations or reservations**:

| Category | Existing compiled Mod slots | First additional illustrative name | First new native ordinal | Existing conflict |
| --- | --- | --- | --- | --- |
| ItemAllocation | Mod1..20, ordinals23..42 | Mod21 |43 | Fixed43-value readers and43-pair inline presentation storage. |
| ParticipantID | Mod1..20, ordinals149..168 | Mod21 |169 | Four169-byte arrays, <=168 consumers and A9 restore-control sentinel. |
| Region | Mod1..3, ordinals5..7 | Mod4 |8 | Fixed eight-row owners, explicit eight-position flags gate and bounded converters. |
| UniqueType | Mod1..20, ordinals18..37 | Mod21 |38 | Count representation and fixed38-name/ID parsers/codecs; specialized consumers remain separate. |

Dataset Item ID, native ordinal, category ID, asset GUID and object/participant/session identity are different domains. A future implementation must assign persistent IDs explicitly and keep existing mappings stable; this document assigns none. A larger datasets.xml does not dynamically rebuild the inspected executable's vocabulary. A numeric compatibility reader can admit a WORD without growing the later owner or converter.

## ItemAllocation: extending the first value already affects object layout

The ItemBalancing owner is now instruction-checked as **0x310 bytes**. AllocationText occupies **43 x8 bytes at+170**, immediately followed by AllocationIcons vector`+2C8`. Adding ordinal43 would collide with that vector in unchanged layout. The newly closed dependency set is:

| Contract | Verified sites |
| --- | --- |
| Allocation/construction | Native factory case`1FEDFDE..1FEDFFF`, clone`2294C40`, constructor`2293600`. |
| Destruction/free | `2293750`, deleting destructor`2293710`; fixed43 elements and0x310-byte free size. |
| Defaults/inheritance | `2293810`, parent route`2294BC0 ->76E6120`, zero pair`6425A18`. |
| XML and copy | `2293EF0` has its own43-name loop; `2294C90` independently copies43 pairs and fixed following fields. |
| Actual text consumers | `ACDAE0`, `15D0430` and a branch of`170AA10` use signed Item Allocation WORD as a direct text-table index. |
| Icon/mask consumer | `2405EC0` joins icon rows, SocketAllocation and text; it independently rejects ordinal>=43. |

This is in addition to the earlier primary Item reader, socket eligibility`4018A0` and its callers. Spare QWORD bits43..63 cannot bypass the text-owner conflict or consumer gates. For a domain above64, the ItemContainer and ItemCategories single-QWORD mask layouts also need coordinated treatment; their next fields currently occupy the second word's would-be storage. Constructor size alone, one longer XML loop or changing only the shared mask test would leave other established operations inconsistent.

Still open include ItemSearchText runtime readers, every indirect/protected consumer and factory, and actual modified-layout/load/runtime/network validation. The restore audit's ID/GUID repair is not blanket Allocation revalidation, so successful load cannot substitute for normal insertion tests.

## ParticipantID: readers give the fixed arrays real gameplay meaning

The owning cache has an independently witnessed **0x1608-byte allocation**. Its dynamic default-profile map and four fixed169-byte arrays are one object, not interchangeable alternative representations. The new reader audit connects those arrays to different policies:

| Cache bytes | Established classification | Examples of actual readers |
| --- | --- | --- |
| `+FC0+p` | Some registered profile for participant p is SecondParty. | `73C5C0`, Session Pamsy`261150`, and [UniqueType object gate](enum-uniquetype-expansion-20261215.md#the-object-side-registration-gate-also-reads-participantid-classification). |
| `+1069+p` | Some profile is VirtualParticipant_NeverOwnsGameObjects. | `9D88D0`, `9D9460`, `E4FD30` can suppress selected initialization/callback work. |
| `+1112+p` | Some profile has the Pirate property. | `CF4AF0`'s selected event route joins squad/walking behavior; typed getter`20234E0` selects property2CC. |
| `+11BB+p` | Some profile is ThirdParty. | `2F4980`, with an additional profile-configuration check through`20236E0`. |

These are OR-aggregated profile-presence classifications, not hardcoded lists of participant names. Having a new participant label does not populate them automatically unless the native profile/cache path admits and classifies its profile.

Readers also have their own bounds and fallbacks: selected first-three-array consumers normalize values above168 to Neutral8, whereas the ThirdParty helper uses Human0. Some routes carry the original participant onward after using a normalized classification index. A blanket replacement of every A8/A9 literal would conflate these contracts with TLS state and other unrelated numbers.

A future extension must account for the owning allocation, array offsets/zeroing/indexing/readers, profile-map creation/cleanup, current-participant/UniqueType-handler gates, classification semantics, save IDs and all scope restore sites. The earlier **FFFF initial/reset TLS value** remains distinct from **A9 do-not-restore state**. A complete sentinel/consumer census, every UI/diplomacy/AI/mask and actual additional-participant lifecycle/MP remain open.

## Region: owner coverage must remain explicit

The new receipt inventories **55 direct Region schema bindings:37 Array,10 Flags and8 Choice**. It records selected native closure separately from the remaining **35 Array,9 Flags and6 Choice** bindings; that is a discovery map, not a claim that the remaining50 have identical layouts or all need the same intervention.

Two distinct fixed inline owners are now connected through lifetime and simulation:

- TourismFeature: eight24-byte vector headers at`+1F8`, followed by notification fields; the specialist selector has no local Region range guard.
- HappinessFeature: **0x180-byte object**, eight0x28-byte rows beginning at`+40`, ending at the allocation boundary. Allocation, construction, defaults, clone, deep copy/reset, XML and destruction all use this fixed shape; actual consumer`AB3F50` separately requires Region<=7.

Building.AssociatedRegions supplies an independently proved flags contract: physical DWORD`+70`, but token processing admits only positions0..7 and calls the nonreturning bit-position failure path for8+. Unknown Mod4 under the old converter becomesFFFF and is skipped after the present field resets its mask; widening the converter alone instead exposes the existing range failure. Its downstream gameplay mask readers are not yet closed.

The earlier SessionID1..63 allocation and numeric MapGeneratorSettings.region archive are independent dimensions. The numeric codec transports an additional WORD without validating Region8; that does not make the fixed owners safe. A complete extra-Region implementation still needs to address relevant unreviewed schema owners, flags/choices, lookup/UI/AI uses and real new-versus-loaded session behavior. This category is not globally extension-ready merely because two owners are now mapped.

## UniqueType: dynamic registries have now-connected lifecycle contracts

The profile initializer creates this handler at component index13 when profile property2DD exists. Its **0x78-byte object** owns three dynamic registry headers; the **17 profile component kinds** are not UniqueType slots. Component archive dispatch reaches the earlier fixed-name/ID save codecs and zero-Type repair. A real callback adapter connects component dispatch to`E53220`, but its outer periodic schedule is not established; the historical tick label must not be used as timing proof.

Actual object registration requires more than a type label: effective BuildingUnique entries, selected object flags, Human or SecondParty classification, the participant's available handler and its independent<=168 gate. Immediate and queued routes carry participant/OID/GUID/decision; the queued payload does not contain a UniqueType ordinal and resolves current asset data when executed. Selected GUID-change code brackets work with remove/add requests.

The add routine skips zero Type/Scope rows and continues, whereas explicit removal stops its configuration traversal at such a row. Area/Session keys include Type/GUID/fullOID; Game records are GUID-keyed and do not unconditionally overwrite Type/OID on duplicate insertion. Deactivation changes a component state byte; destruction actually frees the registries. These separate contracts matter for old saves, changed configuration and queued work.

No additional per-Type inline-array barrier was found in these selected owner/registration paths. The38-name/ID family, independent generated readers, count handling, specialized parent-selection consumers and unreviewed consumers still require coordinated expansion. This is a more concrete starting point for a focused UniqueType implementation audit, not an accepted Mod21 patch.

## What remains before calling an implementation complete

The documentation now gives exact affected sites for the newly closed owners and readers. A future chat can use the dossiers/receipts to avoid rediscovering those chains. It must still establish its requested category's complete relevant reader/consumer boundary and then verify the actual implementation:

1. Keep old names, ordinals, IDs and defaults stable; distinguish new names from existing Mod slots and aliases. Do not allocate an asset GUID as an enum ID.
2. Coordinate every proved table, bound, owner/default/copy/destructor and runtime reader for the chosen domain. Counts are semantic contracts, not safe global byte-search replacements.
3. Audit initialization timing before first use, frozen mapping/string lifetime, inter-mod ownership and deterministic peer/save interpretation. No such extension-registration API is established by this research.
4. Verify original and new values through Choice/Flags/Array users, unknown/default branches, old/new saves, creation/removal/reload and relevant UI/AI/session paths. Add executable-body and actual runtime/MP evidence where required; XML/model success alone is insufficient.
5. Keep physical hooks/native memory ownership with NativeModBase under its [host contracts](native-modbase-development.md). This task does not expose private addresses or trampolines to a consumer or select a layout-migration implementation.

There is **no universal, fully audited “append Mod21 everywhere” mechanism** in the current evidence. The concrete worklists and explicit uncovered owners are the baseline deliverable: they separate known required changes from unproved assumptions and identify exactly where a focused implementation chat must continue its audit.
