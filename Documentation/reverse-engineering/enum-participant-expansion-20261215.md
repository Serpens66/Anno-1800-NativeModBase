# ParticipantID expansion: classification readers and owner layout

This additive static audit closes representative readers of all four fixed participant-classification arrays. They are aggregated profile predicates, not an interchangeable participant enum. The new Pirate-property join explains the previously unnamed `+1112` flag. Concrete consumers also use different out-of-range fallbacks. Adding compiled ParticipantID names alone would leave these state contracts unchanged.

## Input and evidence limits

All addresses below are RVAs in the freshly hashed Ubisoft image `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base `140000000`. Complete selected Binary Ninja Free 6.0.10905 exports were checked against independent original-PE Capstone spans. The [machine receipt](../reference/enum-participant-expansion-20261215.json) pins those exports and bytes. Original code, a game, saves, multiplayer and extra participants were not executed. No mod, enum, installation or host configuration was changed.

Raw work is local under `ModDrafts/Enum-Expansion-20261215/out/participants/`; supplied paths resolve through [setup](../setup.md). Targeted displacement searching produced 303 raw candidates, including misaligned decodes, stack offsets and unrelated owners. This is discovery material, not 303 verified consumers or a complete census. Unnamed property types and indirect callers remain unnamed.

## Producer, owner and physical capacity

The [preceding state-chain audit](enum-participant-statechains-20261215.md) establishes owner global `62D5050`, constructor `20365B0`, producer `203EA90`, clear-before-rebuild ordering, profile-map cleanup and profile admission. Each admitted profile supplies ProfileType WORD `+20` and ParticipantID WORD `+2C`. Multiple profiles can share one participant; predicates are ORed across them and can overlap.

| Owner offset and extent | Predicate set by the producer | Newly joined representative consumers |
| --- | --- | --- |
| `FC0..1068`, 169 bytes | At least one ProfileType 1, SecondParty | `73C5C0`, `261150`; also the independent UniqueType audit below |
| `1069..1111`, 169 bytes | At least one ProfileType 3, VirtualParticipant_NeverOwnsGameObjects | `9D88D0`, `9D9460`, `E4FD30` |
| `1112..11BA`, 169 bytes | At least one profile with a Pirate property | `CF4AF0`, `B82D30` |
| `11BB..1263`, 169 bytes | At least one ProfileType 2, ThirdParty | `2F4980` |

New allocation evidence: **`DF030` allocates `0x1608` bytes at `DF052`, then calls `20365B0` at `DF063`**. The previously audited constructor initializes the following container at `+1268`, later worker/control pointer `+15F8`, WORD `+1600` and BYTE `+1602`. The arrays therefore belong to an actual fixed owner layout and allocation contract. Extending an inline array requires considering following fields and the allocation, not only its zeroing loop. This does not select a replacement layout or establish that every offset consumer has been found.

### Why `1112` means Pirate-property presence

Fresh getter **`20234E0`** requests native property ID **`2CC`** and returns that property's typed record when present. Its current complete decompilation is available; a previous view's unavailable function text is not a permanent tool limitation. The already maintained [Pirate comeback audit](vanilla-pirate-comeback-20261214.md) connects this getter to the named Pirate property: binder **`2322600`** maps `ComebackAfterKontorDestruction` to QWORD `+70` together with other Pirate fields, and **`10A6CC0`** obtains the property through `20234E0` and consumes `+70` on the comeback route. Those two routines were freshly exported and byte-checked here.

Combined with producer `203EA90`, this closes `1112` as “one admitted registered profile has the Pirate property.” It is not a hardcoded test for a list of Pirate participant IDs, nor proof that every profile classified Pirate must also be SecondParty or ThirdParty.

## Reader contracts and original-ID propagation

Original WORD comparisons/conditional moves establish the **unsigned** `<= A8` guards below. Decompiler-inferred signed types are not the authority for values such as `FFFF`. Normalization selects a classification byte; it does not necessarily rewrite the participant ID passed to later calls.

| Routine and selected parameters | Classification and fallback | Verified selected effect |
| --- | --- | --- |
| `73C5C0(callbackFrame*, metaObject*)` | Read participant WORD at object `+A8`; values above168 use Neutral8 for `FC0` | If SecondParty is set, append the object's profile GUID DWORD `+90` to the output vector. The indexed direct-caller query did not recover its indirect installation. |
| `261150(manager*, participantWORD)` | Human predicate `203F220` or `FC0`; out-of-range flag index is Neutral8 | Named `SessionParticipantManager::SendNewSessionPamsyTriggers_IfNecessary` route checks session/context prerequisites, iterates other participants, and sends selected cross Human/SecondParty triggers `83` or `84`. The Human branch separately contains its existing0..7 classification. |
| `9D88D0(container*, participantWORD)` | `1069`, out-of-range index Neutral8 | Only when Virtual is clear, call optional predicate at container `+60`, virtual slot `+10`, with the **original** participant; if accepted, call `9DB330` with that original ID. |
| `9D9460(container*, participantWORD)` | Same Virtual gate and fallback | Corresponding accepted route calls `9DB9B0`, again with the original ID. No indexed direct callers were recovered; that does not prove either routine unused. |
| `E4FD30(property*)` | Owner at property `+8`, participant WORD at owner `+A8`; `1069`, fallback Neutral8 | When Virtual is clear, call `E505A0(property, originalID, cache)` and `E51AD0(property,i)` for `i=0..3`. Recovered vtable pointer `512D120` places the method at slot `+40` of table `512D0E0`; its public property name is not established here. |
| `CF4AF0(attackerProperty*, eventWORD)`, event4 | Walking property `16F` must exist; owner ID via `C19BB0`; `1112`, fallback Neutral8 | Refresh property `+40` through default profile `203F100` and getter `20233E0`, record `+B8`. On the Pirate/Walking branch, resolve squad/context via `85A7F0` and `8640E0`; when non-null call `18D6FF0` with the **original** owner participant. This audit does not assign a lifecycle name to event4. |
| `B82D30(callbackFrame*, metaObject*)` | Selected acceptance is `FC0` or Human `203F220` or `1112`; flag indices normalize to Neutral8 | After earlier own-participant and relation/state tests, subsequent time/config tests use fields `+74/+78` and append selected action-record addresses. The owning user-facing subsystem is not assigned from this branch alone. |
| `2F4980(object*, areaRecord*, allowForeignBYTE)` | Foreign branch reads target WORD at areaRecord `+4E`; `11BB`, **out-of-range index Human0** | After Walking, spatial and relation prerequisites, a clear ThirdParty flag accepts this selected branch. A set ThirdParty flag additionally requires default profile resolution, typed getter `20236E0`, and nonzero BYTE at its record `+10`. Null profile/record or zero byte rejects it. The typed property's public meaning is not closed. |

`2F4980` rejects null arguments and has earlier independent rejection paths; the ThirdParty test is not its whole policy. Same-owner acceptance occurs after the selected Walking/spatial prerequisites. Small wrapper **`2F4910(context*, areaWORD, allowForeignBYTE)`** resolves the area record through `AFA5B0` using the active context and tail-calls this predicate. Its original call at `2F496D` independently joins the two routines. This is a concrete ownership/area eligibility chain, without claiming an unverified gameplay name such as a universal docking policy.

The ThirdParty reader deliberately differs from the Neutral8 fallback used by the other selected readers. No single global “unknown participant becomes Neutral” rule can replace these concrete contracts. The `2F4980` default-profile call retains the target participant in the original machine code; an omitted parameter in inferred Pseudo C is not proof that the lookup lost its key.

The independent [UniqueType expansion audit](enum-uniquetype-expansion-20261215.md) adds another concrete `FC0` consumer: object dispatch `E549D0` admits Human or SecondParty before the later handler's own participant guard. Its details and byte receipt belong to that audit; this chapter does not claim an independent re-audit of its dispatch.

## What an actual ParticipantID extension still has to cover

A complete additional ordinal needs more than a name/parser entry. The connected evidence now requires accounting for:

- The compiled169-name/domain contracts and codecs, `A9` restore sentinel, `FFFF` invalid state, current-participant `<= A8` gate and separate Human0..7 semantics described in [capacity](enum-participant-capacity-20261215.md) and [state chains](enum-participant-statechains-20261215.md).
- The profile producer's admission, default-profile list/order and four aggregated classification bytes. Registration must express the intended profile/property predicates; copying one participant number does not create them.
- Physical capacity for all four arrays, their clear/write operations, all following owner offsets and the concrete `0x1608` allocation. Existing native169 would alias a following array's slot0 in this layout.
- Each reader's independent guard and fallback, including Neutral8 versus Human0 and downstream use of the original ID. Merely making the writer larger would leave these readers classifying new ordinals through old fallback slots.
- Additional policy after classification: Human/SecondParty pairing, optional callbacks, Walking/squad setup, ThirdParty profile configuration and UniqueType's own access gate.

This is a bounded engineering dependency list, not an implementation plan with proven completeness. It does not show that current Vanilla legitimately reaches an invalid index, that adding participants is save-compatible, or that network/slot/UI/diplomacy/storage limits outside these connected consumers have been closed. The selected readers provide concrete work items and prevent treating the enum registry as the sole capacity boundary.
