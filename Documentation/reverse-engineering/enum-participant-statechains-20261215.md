# ParticipantID state chains: profile rebuild, fixed flags and scope

This additive documentation-only audit closes selected writers/lifetimes left open by [Participant capacity](enum-participant-capacity-20261215.md). The default-profile map is dynamic, but its producer also writes **four adjacent169-byte classification arrays**. Current-participant resolution adds its own0..168 gate. TLS initialization and explicit clearing use`FFFF`; they must not be confused with the separate`A9` restore sentinel. No enum, game data, mod or host was changed.

## Exact input and bounded method

All RVAs refer to freshly hashed Ubisoft image `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, base`140000000`. Current datasets.xml was freshly hashed as `814e866f3bd38b271e0aa4fa91a1080e9e64121d54431d98c74d916739c30a48`. Binary Ninja Free6.0.10905 supplied complete selected Pseudo C; the cache builder was paged through1703 reported lines. Independent original-PE Capstone evidence joins split ranges for the wait/fence helper and current-participant resolver. The [receipt](../reference/enum-participant-statechains-20261215.json) pins inputs, exports/pages, byte/data witnesses and limitations.

Raw work is local under `ModDrafts/Enum-StateChains-20261215/out/participants/`; [configuration](../setup.md) resolves supplied paths. Targeted displacement/immediate searches were discovery only. Stack/unrelated-owner matches were excluded; indexed unwind coverage and literal searches are not a complete points-to or writer census. A small-function TLS candidate inventory was used to choose connected helpers, not to audit every candidate. No original code, live game, save, multiplayer or attempted extra participant was executed. Old pins remain unchanged.

## The owning cache is now joined to initialization and cleanup

Constructor **`20365B0(cache*)`** zeroes the default-profile vector header at **`+F60/+F68/+F70`** and later publishes the owning cache pointer through global`62D5050`. This ties the earlier reader`203F100` to the same concrete object rather than relying on an offset match on another class.

The complete relevant lifetime is:

| Routine | Verified effect on the profile map |
| --- | --- |
| `20365B0` constructor | Begin/end/capacity initially null. |
| `203EA90` producer | Enumerate profile assets, insert/find a participant-keyed record and append profile GUIDs. Also rebuild four fixed classification arrays. |
| `203F100` reader, earlier audit | Length-based participant-key lookup; return the first profile GUID when the selected list is nonempty, otherwise0. |
| `2038250` clear/rebuild preparation | Destroy each record's dynamic value through`20A5950`, then set end`+F68 = begin+F60`. Outer vector allocation/capacity is retained on this path. |
| `2037450` destructor | Destroy record values through`20A5950`, then free the outer allocation when begin is non-null. |

**`20A5950(begin,end)`** walks records at stride`0x20`. A value list whose count exceeds4 has a heap pointer at record`+8`; that allocation is freed, its pointer/capacity reset, and count at record`+18` set0. The loop advances by32 bytes. This is the actual value cleanup, not just clearing a root pointer.

## Concrete reload ordering supplies clear before refill

**`A64140`**, identified by its native diagnostic as `CGameToolOneDataHelper::ReloadToolOneData`, calls:

    2038250(cache)   -> clear profile map and other caches
    2037DB0(cache)   -> start/restart cache work
    2037E40(cache)   -> wait/fence selected work, then tail into 2040C60
    2040C60(cache)   -> selected downstream cache construction, including 203EA90

Original `2037EEB` is the tail jump to`2040C60`; split unwind entries must not hide that transition. The complete cache builder contains a call to`203EA90` on the inspected successful downstream route. Reload's later DataReloadEvent work follows these calls. Task completion, every error/exception path and all other callers are separate questions; this is a concrete selected reload join, not a universal world-start ordering guarantee.

The producer itself resets the classification bytes but **does not first erase the F60 profile map**. Calling it repeatedly without the owning clear can append again. The verified reload route supplies a clear beforehand; seeing an append-only producer alone is therefore not evidence of a normal reload duplicate-profile bug. Other direct/indirect lifecycle entry paths were not exhaustively audited.

## How profiles enter the map, and which one becomes the default

**`203EA90(cache*)`** obtains the asset enumeration for native property`2DB`, retrieves each asset's Standard GUID through`1FF6C00` and its profile record through`20243E0`, then reads **ParticipantID WORD`+2C`** and **ProfileType WORD`+20`**.

It admits a record when ParticipantID differs from`FFFF` and either participant ordinal is nonzero or ProfileType equals0. The supplied/native ProfileType table`52C1450` is:

    0 Human
    1 SecondParty
    2 ThirdParty
    3 VirtualParticipant_NeverOwnsGameObjects

Thus the special ordinal0 condition admits Human0 human profiles but does not indiscriminately register every nonhuman profile whose ParticipantID field stayed0. There is no separate `<169` check in this producer's admitted branch.

For an admitted participant, it lower-bounds the F60 map's32-byte records by participant WORD, inserts an empty value when absent and appends the profile's GUID. The list stores up to4 GUIDs inline; larger lists allocate/grow heap storage and preserve previous elements. Multiple profiles under one participant key are supported by this representation. The earlier reader selects the **first** GUID in that stored list; it does not select randomly or automatically substitute the newest profile.

This joins asset enumeration order to the stored default candidate. It does not establish a stable loader order for arbitrarily added assets, a universal duplicate suppression rule, or a supported script API to mutate the list.

## The producer's four169-byte arrays are a physical boundary

The same producer begins by zeroing four contiguous ranges of exactly169 bytes:

| Cache range | Producer assignment for admitted participant`p` |
| --- | --- |
| `+FC0 .. +1068` | byte`[+FC0+p] |= (ProfileType == SecondParty)` |
| `+1069 .. +1111` | byte`[+1069+p] |= (ProfileType == VirtualParticipant_NeverOwnsGameObjects)` |
| `+1112 .. +11BA` | byte`[+1112+p] |= nonnull result of typed helper20234E0(asset)`; exact property meaning remains unassigned. |
| `+11BB .. +1263` | byte`[+11BB+p] |= (ProfileType == ThirdParty)` |

The flags aggregate across all admitted profiles for that participant because the producer uses OR. This is not a single profile's state overwriting another's flag. The dynamic GUID map does not replace these inline arrays.

A hypothetical newly parsed ordinal169 would make`+FC0[169]` alias`+1069[0]`, `+1069[169]` alias`+1112[0]`, and `+1112[169]` alias`+11BB[0]`. The fourth array reaches`+1264`, beyond its checked owning range. Original `203EDB0..203EDF8` constructs cache-plus-participant and performs the four byte ORs without a local count guard. Current parser/vocabulary bounds normally constrain the input; no unchanged-Vanilla out-of-range producer or observed corruption is claimed.

This is a concrete extension conflict: increasing only parsers or the F60 map cannot make the adjacent arrays safely contain an additional ordinal. Their storage offsets, zeroing lengths, readers and later cache fields would need a consistent feature-specific contract. This dossier does not prescribe a relocation or patch.

## TLS starts invalid, not at the count sentinel

The original PE TLS directory gives a raw template at **RVA`5831EE0..5834278`**, length9112 bytes, zero-fill0. Template offset`+1574`—RVA`5833454`—contains **`FFFF`**. This is direct input-data evidence for the configured image's initial TLS bytes, not a live-thread observation or proof that no startup code later changes them.

**`21B0B0(outSavedWORD*)`** explicitly saves current TLS participant WORD`+1574` to its output and writes`FFFF` into TLS. Consequently the prior`A9` restore comparison must not be described as proof that threads initialize to169 or that invalid/no-current and count are the same state.

No ordinary runtime writer of literal169 into TLS was established in this bounded pass. `A9` producers/readers in saved scope/control state and actual TLS producers remain distinct search targets. The absence of such a writer from this selected set is not a global absence claim.

## Scope construction, restoration and an actual current-participant consumer

**`ECC90(scope*, savedContext*)`** copies current TLS WORD`+1574` into scope WORD`+0`, then installs the input context's participant WORD. It also copies/installs the separate context pointer and normalized context ID through TLS`+1580/+1568`; type7/null normalization is independent of participant identity. This closes the meaning of the saved WORD used by nearby scope cleanup helpers.

**`EC7F0(savedWORD*)`** and **`EC870(savedWORD*)`** restore the saved WORD into TLS`+1574` **only when it differs from`A9`**. Combined cleanup`EC770` also calls the separate context restore helper before applying this participant restore. The earlier Meta-creation callback loop uses the same conditional restore rule inline. Therefore an ordinary future participant169 would still collide with existing scope cleanup even if a dynamic registry could store its key.

Independent consumer **`21AF80()`** adds a second runtime gate. It reads current TLS participant WORD and checks **unsigned <=168** before touching the active participant-key map. For an admitted key it resolves the stored MetaOID through the Meta registry and rejects an object with nonzero status byte`+AA`. It returns null for an out-of-range current value, missing key/object/manager or rejected status. Original `21AFBD..21AFC0` establishes the unsigned bound; the complete joined body ends at`21B043`.

Thus an ordinal169 entry in the dynamic map would not automatically become the current participant through this accessor. This is independent of the restore-sentinel collision and of parser acceptance. FFFF also fails the unsigned gate. The inspected WORD widths and spare numerical space are not a promise of general current-context support.

## Another concrete scope user, and a cross-category frontier

**`26A800`** resolves an object's participant (fallback Neutral8 when the selected reference resolution does not supply one), saves TLS`+1574`, installs that participant, performs the selected object operation through`269EA0`, and restores the former value only when it differs from`A9`. This demonstrates the scope contract outside the previously audited Meta creation callback. It is not a complete audit of every object-operation or error path.

The [UniqueType state-chain audit](enum-uniquetype-statechains-20261215.md) independently records another ParticipantID consumer: the unique-building handler accessor's own0..168 admission boundary. That owning dossier supplies its exact evidence. An extension must include such category-crossing readers rather than confining its census to routines named Participant.

## Remaining closure

The default-profile map now has a concrete asset producer, first-value reader, constructor, value cleanup and selected reload clear/refill join. The associated four169-byte arrays and current-participant accessor provide additional connected bounds beyond the old name/save/TLS comparison. Initial TLS bytes, explicit invalidation and scope restore are separated rather than inferred from one sentinel name.

Still open are every flag reader, all other profile-rebuild entry paths, a complete A9 scope-state producer census, exceptions/teardown across every scope owner, every participant consumer/mask and actual behavior after a coordinated extension. No current bug, safe new ordinal, live repair, network acceptance or implementation is asserted by these static chains.
