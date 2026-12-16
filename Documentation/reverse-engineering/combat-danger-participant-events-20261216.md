# Both danger: participant changes, old cohorts and diplomacy delivery

Read with the [consolidated lifecycle contract](combat-danger-lifecycle-20261216.md), [machine evidence/state contract](../reference/combat-danger-lifecycle-20261216.json) and [validation](../reference/validation/combat-danger-lifecycle-20261216.json). The named raw subpacket receipt is retained under ignored task output and embedded with its digest in that portable receipt.

Static original-Ubisoft supplement,2026-12-16. Anno1800.exe21.35902.2.34203 SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base `0x140000000`. Addresses, offsets, masks and native sizes are hexadecimal; stated indices/counts are decimal. Read-only Binary Ninja Free6.0.10905 item20/view39, original PE/Capstone5.0.7/pefile2023.2.7 evidence. No native-body/game/save/MP execution, mod code, hook or implementation. The sibling participants-receipt.json seals complete supported exports, original all-CHAININFO spans, bounded leaf instructions, tables and source pins. Source-level names remain distinct from callback/context keys.

## The important removal distinction

`CFB3D0(runtimeAttacker,requestedActive,participantSelector,forceContext)` can update one explicit participant or enumerate the current eligible hostile set. The all-participants selector does **not** mean 'remove every bit currently registered'. When requestedActive is false and all three existing mask words are zero, it returns early. Otherwise it still resolves the **current** BasicAttackType, influenced layer, PathManager/grid owner, range and current participant set. It does not merge or iterate the retained mask bits as an old cohort.

The explicit participant branch calls CFBA30 for exactly selector0..168. That helper performs no diplomacy lookup: if the target layer/participant grid exists and requestedActive differs from the stored participant bit, it applies the signed grid delta and changes that bit. A participant who has just ceased to be hostile can therefore be removed through this explicit path. This is how the native diplomacy-change chain avoids depending on that participant still appearing in the current hostile list.

For Both, retaining independent old layer memberships and old participant cohorts is necessary. A global removal implemented by re-running the current enemy query can miss prior recipients after ownership/eligibility/relation changes. The single native mask and current type/layer/range cannot themselves reconstruct a lost second registration. Conversely, do not report an observed Vanilla stale-danger bug merely because the all-selector has this contract: the positive explicit notification route below handles admitted ordinary relation changes.

## Current eligible-participant enumeration

CFB3D0's selector>168 route gets source owner with `C19BB0(object,1)`, obtains its participant/meta record via `9B4670(...,owner,0)`, takes the diplomacy object at returned record+10 and calls `E2D010(diplomacy,outWordVector,context,0,169)`. It then invokes CFBA30 for each returned WORD, passing the SAME requestedActive and current geometry. SelectorFFFF is a sentinel for this branch, not an array index169 or mask bit.

E2D010 enters the supplied context through2A5330 and loops numeric participant IDs0..168. The selected prerequisites are:

1. Required registries/controller exist. `262240(controller,ID)` confirms its GUID/participant map membership. Its complete original outside-pdata body preserves the EDX participant input used by the following call; Pseudo C's one-argument E2D650 display is not the actual two-input predicate.
2. Its fourth flag can exclude controller tableBYTE1112 entries; the CFB3D0 caller supplies false, so that extra exclusion is disabled there.
3. E2D650(diplomacy,ID) accepts a non-self counterpart with active relation state0 and no active state4. E30AA0 finds that counterpart's relation.10CFE10 traverses0x18-byte state rows; an expiry of zero is active, otherwise it compares with the selected context's QWORD518 clock or fallback clock. State expiry is separate from changing/removing the row and publishing an event.
4. The counterpart can be resolved through the participant/meta maps, its recordBYTEAA is zero, its+98 asset exists, typed Profile2DB resolves through20243E0, and ProfileBYTE62 is nonzero. These are exact numeric gates; this packet does not invent a friendly field name for62 or classify every current participant profile.
5. Append its WORD and stop at the supplied maximum169.

The same enumeration is used for add and remove; requestedActive does not switch it into historical-membership enumeration. The current context/registries remain prerequisites even for an inactive call.

The supplied Dataset DiplomacyState lists War/Peace/TradeRights/Alliance/CeaseFire/NonAttack with printed IDs0/1/2/3/5/8. These printed IDs must not be substituted into native state comparisons. This packet preserves the selected native indices0/4 and the named relation event source; it does not infer a new enum-extension policy from authoring IDs.

## Actual typed event producer and payload

10D3550 is positively identified by original diagnostic strings as `CDiplomaticRelation::FireChangeEvent` and `DiplomaticRelationChangedEvent`. The relation object stores its two participant WORDs at48/4A. The original constructor of the temporary event writes this payload:

| Payload byte offset | Original value |
| --- | --- |
|0 WORD|Relation+48, first participant. |
|2 WORD|Relation+4A, second participant. |
|4 WORD|DX, added state, orFFFF for a removal-only event in the traced normal paths. |
|6 WORD|R8W, removed state, orFFFF for an add-only event. |
|8 BYTE|R9B, caller Boolean. |
|9 BYTE|First stack Boolean argument. |
|A BYTE|Second stack Boolean argument. |

Only the selected consumer's used fields receive meanings above; the three Booleans are not renamed to guessed public API flags. The later queued copy takes16 bytes, not a separately established16-byte initialized field ABI: bytesB..F are not assigned new semantics.

10CFA50 is the normal admitted add path: after the active-state check it appends a state row or grows the row vector, then calls FireChangeEvent with added state and removedFFFF.10CFAF0 removes matching rows and updates the vector end **before** its call with addedFFFF/removed state. This proves these event consumers see the post-mutation relation. Thirteen indexed direct FireChangeEvent sites are retained as original instruction windows; those windows are not branch-complete argument proofs for all callers.

Expiry10CFBB0 also changes the row vector and publishes a removal, then for selected removed index4 calls original stub10D1390 ->6D36370. That additional protected/far continuation is not promoted from its Pseudo C into a complete semantic explanation of every expiry/restart case. The proven ordinary add/remove and explicit participant update must not be generalized into a certificate that every temporary relation expiry automatically reenrolls every old source. No runtime defect is inferred from this remaining outer-policy boundary.

## Registration and real delivery may be deferred

The row creator is **vtable5145300+8=106B8D0**, not a constructor or property+28 load replay. Constructor106B6B0 writes that vtable and initializes the participant vector empty; the pool wrapperCCD380 allocates/zeros stride148 and calls it. Selected RTTI is obfuscated .?AVVHE, so no recovered public property name is inferred. This vtable's+20/+28 both point to trivial6B010; +38 is106BA30.106B8D0 accepts initialization arguments0/1. With an owner and existing PathManager/grid service, it creates/finds both existing tag2 and tag3 rows for its owner through1BEE760, using E9320+220's dimension argument. Existing rows are not necessarily cleared by this call; the root's grid-owner dossier owns that contract. Its row-creation prerequisites can fail while it still proceeds to subscribe; no unconditional ready certificate follows from subscription. It then subscribes10809D0 throughE063E0 and global event manager62D4FF0.106BA30 accepts0/1/2 and removes that subscription throughE065F0. The registration scope record is **BYTE1, DWORD+4=8**; the actual typed event key is **62BDCE0**. Do not call generic scope8 itself the unique diplomacy-event type.

The positive callback chain is:

`FireChangeEvent10D3550 ->D2F00(snapshot typed62BDCE0 handlers) ->captured binder1FCDC0 ->E111C0 ->E14F30 ->immediate or deferred delivery ->binder1FCDC0 ->10809D0`.

E12370 finds/creates the scope/type owner throughE15610. That owner registers E111C0 with the global typed key. E111C0 copies only subscriber records whose stored context pointer equals current TLS1580. E14F30 further checks scope validity and the owner-thread-affinity path. Its reconstructed call at5E4CAEC is an opaque import-shaped target in Pseudo C; original instructions actually call the slot at4EC6458. This packet retains the exact slot and comparison without pretending that an out-of-module decompiler target is executable game code.

On the immediate branch, E14F30 first suppresses callback entries matching the pending-unsubscribe set, then calls each remaining nonzero binder with the payload. On the deferred branch, E15730 allocates58 bytes and builds vtable51209C8. Base9782D0 deep-copies the0x20-byte callback records and copies two QWORDs of payload into command30/38, retains typed metadata at40, and E15730 adds captured participant/context at48/50. Queue submission selects EBD10/EBD70 under the established context gates. Virtual+8=51ED20 restores captured context throughECC90, then254930 calls the copied callback binders with command+30. Binder1FCDC0 is a three-instruction outside-pdata leaf: preserve RDX payload, load RCX from closure+10 and jump through closure+0.

Therefore FireChangeEvent's top-level typed-handler loop is synchronous, but the eventual danger callback is not unconditionally complete before it returns. Preserve the native context/thread/queue ownership and copied payload lifetime. No queue execution, scheduling guarantee or peer ordering was measured in this static audit.

## Participant-specific danger update after the relation mutation

10809D0 first obtains its owning game object's participant viaC19BB0(object,0). It returns if neither payload participant matches. It updates a separate cached flag at+128 under admitted participant/meta/diplomacy gates. For the danger-recipient work it returns when it is the event's FIRST participant; the selected branch handles it as SECOND participant and treats the first as the candidate threat/source owner. Controller profile tablesFC0/1112 and203F220 provide additional admission; do not extend this into an unrestricted all-participant notification.

Its retained WORD vector+90/+98/+A0 is a threat/source-participant set:

| Retained vector membership | Added state at payload+4 | Positive action |
| --- | --- | --- |
|First participant absent|0|Append first participant; call107BC90 with active=true. |
|First participant absent|Nonzero/FFFF|No append/callback on that branch. |
|First participant present|0|No duplicate append/callback. |
|First participant present|Nonzero/FFFF|Re-evaluate the **reverse** participant's E2D650 against this owner; if it is still true, keep membership. Otherwise erase then call107BC90(active=false). Missing reverse participant/diplomacy also reaches this erase branch. |

Thus a retained opposite-direction hostile relation can suppress removal. The callback is driven by actual vector membership changes; receiving an event is not equivalent to every ship being updated. Retain the native orientation and eligibility rather than sending synthetic Both updates for every unrelated state event.

107BC90's actual scalar contract is RCX=this, DX=sourceOwnerFilter, R8W=recipientParticipant, R9B=active. It selects the source object's owning context, checks PathManager/grid presence, then enumerates components via887C90:

- First selector112 Blocking, closure vtable5144200; virtual+10 invokes10B5320. ClosureBYTE8=active, WORD A=recipient, WORD C=source owner filter. It comparesC19BB0(componentOwner,1) with that filter. For admitted objects it finds runtime Attacker13C and forwards desired active (false, or objectBYTE58 bit0), exact recipient and force0 toCFB3D0.
- Then selector16F Walking, closure vtable5144238; virtual+10 invokes10B52A0. The same owner filter precedesDDD530(walking,active,recipient,force0). A moving object's existing mask can therefore see both component passes; native per-participant idempotence prevents duplicate add/remove in the one native channel. Both must keep that property independently for each channel.

887C90 iterates relevant context entries, preserving/restoring TLS15A8 around its underlying component iterator. It is not simply a local vector of Attacker pointers. Closure lifetime remains the native synchronous enumeration lifetime; extension state should not retain these stack closure pointers.

## Ownership and cleanup gates remain real

C19BB0 mode0 returns the underlying object WORD+C (originalC19C94). Modes1..4 first prefer a valid runtime Rentable162 WORD10; modes5/6 additionally consider QuestObject136. Mode7 has its own area/state provider branch. This means the notification receiver's underlying participant and a ship's effective participant used in enumeration are not interchangeable. The complete getter contains no PirateFlag component check. This audit does not claim that every pirateflag activation changes this owner or invokes this diplomacy chain.

Both CFB3D0 and the Blocking closure retain ownerWORD2E bit4000 rejection before danger work. CFB3D0 retains asset/source/type/layer/context and PathManager/grid prerequisites even for removal. Force/context true bypasses the selected TLS-context2 rejection; it does not bypass all source validity gates, clear masks, iterate old recipients or reset grids. An implementation must not treat it as unconditional removal or cache reset.

Derived Both rule: retire every actually registered old (layer,recipient,grid incarnation) contribution using its old snapshot before changing source ownership/layer/range or discarding that owner. For an admitted ordinary diplomacy event, its explicit recipient can be reconciled in both independent channel states after post-mutation eligibility, respecting exact once removal. For whole-session grid destruction, do not subtract into a new incarnation simply because old mask bits survive; the separate grid/load lifetime dossier owns rebuild ordering. Current-enemy enumeration, native owner lookup, notification-vector membership and side-state retirement are four separate concepts.

## Required acceptance, not executed tests

Cross both channels with ordinary relation add/remove, reverse-direction war still active, missing participant registries, absent/profile-ineligible recipients, Rentable owner versus underlying owner, immediate/deferred delivery and pending unsubscribe. Verify each layer independently receives+10 once and-10 once, old recipients are retired after peace/owner change, repeated Blocking/Walking passes are idempotent and later events cannot resurrect an old session/grid incarnation. Test expiry/restart/pirateflag policy through its actual producers before claiming those broader cases fixed. Save/reload and MP require live evidence; no such evidence is supplied here.
