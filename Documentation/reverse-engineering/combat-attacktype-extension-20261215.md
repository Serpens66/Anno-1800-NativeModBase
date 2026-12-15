# AttackType: source identity, target selection and extension consumers

This documentation-only dossier supplies the AttackType consumer side of the [combat enum extension specification](combat-enum-extension-20261215.md). The concrete target is eleven AttackType entries: preserve the six existing ordinals, then append five distinct Mod entries at6..10. The corresponding ten AttackableType entries remain one DWORD of target bits. [Owner layouts](combat-enum-owner-layouts-20261215.md) owns the enlarged MilitaryFeature table and its lifecycle. The [machine receipt](../reference/combat-attacktype-extension-20261215.json) pins original instructions, selected Binary Ninja exports and the finite direct/getter frontiers.

Exact input: original Ubisoft Anno1800.exe21.35902.2.34203, SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred image base140000000. Addresses and structure offsets below are hexadecimal; stated counts and enum ordinals are decimal. New semantics are static and Ubisoft-only. No original native body, game, modified enum, save, multiplayer, host or consumer implementation was executed or changed. Local raw work is under `ModDrafts/Combat-Enums-20261215/out/attacktype/`.

## The configured source type is a WORD, not a component selector

ToolOne property13C is Attacker, returned by typed getter200A4E0. Its BasicAttackType occupies WORD+10; ShootingTracking is a separate WORD+12. The runtime Attacker component also has ID13C but is a different object: CF7030 follows runtime+8, then owner+18, calls200A4E0 and reads the asset WORD+10. It returns zero-extended AX when available, otherwise EAX=FFFFFFFF. A configured FFFF and an absent configuration therefore have different DWORD return representations but the same invalid low WORD.

Appending ordinals6..10 does not require enlarging this WORD or the Attacker owner. It does require extending the independent compiled vocabulary/parser and every logical consumer bound. Replacing a type by another existing ordinal is aliasing, not an extra enum entry. BasicAttackType is the schema field name; there is no separate BasicAttackType enum category in the supplied dataset.

| Attacker asset contract | Verified original path |
| --- | --- |
| Factory/allocation | Case1FEA957 allocatesB0, then2067490 constructs the property. |
| Vtable |52A5890; base table52A7880. |
| XML parser | Virtual+8 ->2067D60. |
| Reset/inherit | Virtual+18 ->2067550; parent resolution2069120 returns the nearest available typed Attacker from the inspected owner/base chain. |
| Clone | Virtual+40 ->20691A0 allocatesB0, initializes owned headers and deep-copies their contents. |
| Deleting destructor |20674E0 destroys owned headers90/50/30, then conditionally sized-freesB0. |
| Alternative property archive | Virtual+10 ->4EE00, bytesC20000, `ret imm16=0`; this does not set RAX=0 or serialize BasicAttackType. |
| Other selected virtual slots |+20 ->6B010 returns ALtrue; +28/+30/+38 ->783C0 return ALfalse. These are not hidden enum array codecs. |

2067490 initializes the three vector headers at30/50/90. It does not itself assign a usable BasicAttackType; the ordinary binder first dispatches reset. Reset's no-parent path clears scalar storage10..2F, including BasicAttackType0, while the parent path explicitly copies WORD10 and WORD12 plus the other fields. Thus default0 is Warship in this native representation. The supplied authoring/default data must be checked separately when choosing the effective input; this is not a claim that every constructor alone supplies the completed defaults.

The parser resets/inherits before reading. For BasicAttackType it preserves the resulting WORD as its fallback, obtains the text through77B40, then independently scans six names in52BB808. Its loop count/continuation are2067EE2/2067EE6 and the image-base-plus-RVA indexed table access is2067E43. Comparison is case-insensitive through51370 with exact length matching. Exact `[NONE]` yieldsFFFF. An unrecognized/absent/empty value does not create ordinal6: after the six-name search it restores the prior WORD. The six-character `[NONE]` comparison and SSO threshold10 are unrelated to the six-entry enum count and must not be changed as counts.

The reset/inherit/clone bodies copy BasicAttackType at its existing WORD width. Their owned vectors represent other Attacker data, not six AttackType rows. They and theB0 allocation can retain their geometry for this extension. Changing their offsets or shared allocator/EH literals merely because another owner gains rows would be incorrect. The receipt includes these normal lifecycle bodies and the exact factory case. This WORD-only change introduces no new destructor resource or new Attacker owner size.

## Source resolution has deliberate mode-specific substitutions

13B1770 has register contract RCX=output record, RDX=source object, R8D=attack mode. The output record contains a WORD at0 and a validity BYTE at2; the function returns the supplied output pointer. Do not treat the whole DWORD as an ordinary source ordinal.

| Branch | Output |
| --- | --- |
| mode2 and source has runtime component164 | source type5, validity1. |
| mode2, no164, and source has component13D | source type2, validity1. |
| Ordinary route and source has runtime Attacker13C with valid asset property | configured BasicAttackType WORD+10, validity1. |
| Runtime Attacker exists but its owner/asset/property cannot resolve | FFFF, validity1. |
| No runtime Attacker and no admitted special branch | validity0; an ordinal is not independently initialized on this branch. |

The component tests use the object's virtual+18. Mode2's explicit5/2 are existing Seamine/BombardierAirship choices; they are not count bounds. New AttackType6..10 do not automatically replace those substitutions. For example, assigning a custom BasicAttackType to a source with13D can still select existing type2 for mode2. Preserve that existing mechanic unless the implementation explicitly supports a different type policy after its own audit. Neither an item projectile override nor an explosion implies that mode2 uses the configured basic type.

## CanAttack combines type eligibility with later state and diplomacy checks

13B14C0 receives source object inRCX, target object inRDX and DWORD mode inR8D. It rejects deleted source/target, requires target Attackable13B, obtains the source optional record through13B1770, then reads the target configured type throughCEF330. Source runtime Attackable is independently required on this path. No new enum name can substitute for a missing component.

Original unsigned WORD source guards are13B153B/13B153F and13B15AB/13B15AF (`>5` rejects). Target guard13B15B5/13B15B9 rejects`>4`. The DWORD mode guard13B15BF/13B15C2 rejects`>5` in a separate domain. For Nattack=11/Ntarget=10, the type domains become0..10 and0..9; the six-mode domain remains0..5.

After the guards, original13B15D6 sign-extends the source WORD before computing row displacement12*type. Extending an unsigned bound into negative signed-WORD values would therefore create a negative table index. Keeping this addressing contract requires admitted ordinary source ordinals<=32767, a necessary local condition only. The five-entry extension stays far below it; no global maximum32768 entries is certified by this one check.

The row base is MilitaryFeature+12*sourceType. Its three original DWORD columns are at+10/+14/+18. Target indexing uses ordinal>>5, word*4 and bit ordinal&31, but the original allocated row contains only one word per column. For ten targets, one word and12-byte row stride remain sufficient. Above32 targets the three column widths, offsets, row stride, copy/defaults and consumers must be replanned together; the existing shift does not allocate extra words.

| Mode | Row mask |
| --- | --- |
|0,3,4|Targeted column+10. |
|1|Targeted-auto column+14. |
|2|Untargeted column+18. |
|5|Union of all three columns; any permitted target bit passes the table stage. |

Original jump table13B1754 contains six DWORD RVAs, recorded as data rather than instructions. Mode1/target type2 has a separate branch through target recordC1BE40+230; when its byte is true, the routine changes the mode to4 before mask selection. That byte's semantic name is not established by this dossier. Appending types must preserve the branch's specific old ordinal2 and must not generalize it into a count check.

A passed bit is not final permission: runtime target blocking, source/targetCEC460 states, owner participants, special Attacker state and diplomacy routinesE2D6C0/E2E580/E2D650 still decide the result. A false CanAttack result is not solely a type mismatch. The direct original transfer frontier has13 callers, all on decoded unwind boundaries. Examples retained in the receipt include FireTick CF5FE0, primary testCF69C0, queue continuationD298D0, retaliationD29F40 and the broader AI/command owners. Existing modes5/3/0 remain distinct even after type counts grow.

## Automatic candidate enumeration has another type classification

CF7B40 builds its property/spatial query before later ranking and CanAttack checks. Its fresh Binary Ninja Pseudo C is Guided Analysis and contains bogus out-of-module switch targets; `truncated:false` does not make it a complete semantic witness. This dossier excludes that Pseudo C as full-body proof and instead uses original decoded instructions, actual jump-table bytes and the separately closed callback chain.

Original CF7CEA callsCF7030; CF7CEF andCF7CF5 compare exactly4 and1. Both matches produceR8B=0 forCB19D0(property13D); every other type producesR8B=1. This is a specialized membership list, not the count6. The original spatial-tag tableCF8448 has five identical targetsCF7C94, and the explicit tag2 path reachesCF7CAF directly. No bogus Binary Ninja switch destination is promoted to a native target.

The type classification's exact predicate and result direction are positively joined:

1. CB19D0 constructs descriptor vtable5117BE0, stores the incoming flag atBYTE+8 and property selector atDWORD+20. It does not store an AttackType ordinal.
2. Its virtual+8 callbackCB34A0 calls1FE7F30 on the candidate's asset pointer+18 with that selector, then returns `flag != hasProperty`. Null candidate has its own true return; enclosingCAF250 still rejects null candidates.
3. CB2900 links these descriptors into the composite produced byCC23C0, vtable5117A60. The inspected construction uses mode0, an AND over the linked callbacks, implemented byCB3300.
4. CAF250 requires a nonzero result from the composite's virtual+8 before continuing. In the actual7B5320 recipient, a successfulCAF250 result is required before appending the candidate to the output vector. Other spatial/state checks remain independent.

Consequently this selected automatic-search path requires property13D for AttackType1/4 and excludes property13D for other source types. New ordinals6..10 take the latter branch unless the existing classification is extended deliberately. A new CanAttackTable row permitting an air target does not by itself make automatic enumeration return that candidate. An implementation wanting custom air-family AttackTypes must map those new types to the existing search family as well as supplying their masks. That is a required type-policy decision; blindly treating every new entry as Flak or HunterAirship would change unrelated behavior.

Property membership is independent of the target AttackableType enum. Changing an object's AttackableType does not remove its13D component. The descriptor and composite widths, query-kind mask with its separate bound7, linked-node sizes and other spatial dimensions do not grow merely because AttackType gains five values.

## Strength collection has an ALL sentinel separate from the vocabulary

1078540 takes a WORD filter inR9W and retains it inR15W. After its ordinary membership/eligibility checks, original1078923 comparesR15W with5 and unsignedJA1078928 treats a greater value as **ALL** for that selected collection path. Otherwise it resolves runtime13C and the configured WORD through200A4E0 at1078963, reads it at107896D and compares it withR15W at1078978 before appending.

Leaving this gate unchanged would interpret new normal ordinals6..10 as ALL rather than filtering to those types. Update the admitted type domain together with the caller contract, while retaining the existing deliberate ALL representation. This is a different failure from CanAttack returning false.

The two indexed direct callers are in107E200. Its separate strength-mask bit1 suppliesR9D=FFFFFFFF at107E2B2 before107E2C1, hence WORDFFFF=ALL. Bit2 suppliesR9D=4 at107E2E5 before107E2F5, selecting existing Flak only. The source bitmask's other bits route to different collection functions; they are not AttackType bits and are not an eleven-entry enum array. Retain the old explicit Flak classification unless a documented extension policy changes it. Adding an enum does not automatically add a new public strength-mask bit.

## Danger contribution and AI defense projection

CFB3D0 directly resolves BasicAttackType, sign-extends WORD+10 atCFB495 and rejects unsigned`>5` atCFB49A/CFB49E. It then reads a WORD from MilitaryFeature+58+2*type atCFB4A4 and accepts only danger-layer0/1 atCFB4A9. The layer is another enum/domain; it must not be widened to eleven when the source type count grows. The MilitaryFeature+58 base moves with its expanded CanAttack rows, independently of this type bound.

After that projection, existing participant masks, coordinates and danger registration transitions use the selected layer. They are not AttackType arrays. The [Participant mask-owner dossier](enum-participant-mask-width-20261215.md) owns the separate169-participant mask/pool/lifetime contracts; adding five AttackTypes does not require enlarging that mask. A missing/invalid layer suppresses registration on this selected path even if the CanAttack row permits damage.

AI cache producer18C9110 obtains the same typed Attacker property at18C995D. Original18C996E reads WORD+10; the following sub3/compare1 classifies existing HarbourTower3 and Flak4. Type4 selects the air-defense-family row while the default path selects the other family. It multiplies a selected regional defense value by AttackRange+20 and stores derived values/classification in the per-building record. These regional arrays are separate from AttackType cardinality. A new source ordinal is not automatically classified as existing Flak merely because its attack table permits air targets.

An apparent second WORD+10 read at18C9C0A is explicitly excluded: its typed producer is20270E0 at18C9BFA, not200A4E0. Equal field offsets are not equal property types. Likewise the other MilitaryFeature accessor22BFBA0 caller10810D0 reads a separate table at+138; it is not an InfluencedDangerLayer reader merely because it obtains the same parent property.

## Persistence, effective projectile and interpretation limits

Runtime archiveCF4DA0 names IsDisabled, AutoAttackID, FirePerSide, timing and projectile-launch information and traverses its specific runtime field paths. Its complete selected archive operations do not directly emit BasicAttackType; the source readers above obtain that type from the asset property. The ToolOne property alternative+10 operation is the separate trivial body noted above. This does not prove that no external cache/raw/network path anywhere can carry a type or owner; name/ID codecs and actual supported archive mappings remain coordinated obligations in the root specification.

The ordinary projectile selectorCF7070 resolves base ProjectileAsset DWORD+48, then checks the component34E entry vector and uses the first nonzero override+20 from20297E0. It does not replace BasicAttackType WORD+10. The actual launchCF8510 calls that selector; changing the projectile therefore does not automatically change source category or candidate-family classification. Mode2's explicit substitutions, the effective projectile, the selected target and the basic type must remain separate in a future implementation.

## Reproducible frontier and completion scope

The original raw E8/E9 search covers all executable-section bytes for six exact targets:200A4E0,13B1770,CF7030,22BFBA0,13B14C0 and1078540. It finds68/1/1/2/13/2 transfers respectively, all independently on decoded unwind instruction boundaries and no raw outside-unwind candidate for those exact targets. The receipt retains all candidates, canonical CHAININFO owners and the original instruction windows. This is not a mathematical proof of arbitrary indirect/encoded aliases.

The68-call Attacker-getter front includes many accesses to other fields: ShootingTracking+12, damage+14, reload+18, range+20/+24, projectile+48, vector headers and trailing marker+A8. Those are exclusions from BasicAttackType count changes, not68 independent type readers. Five positively joined reader families are CF7030,13B1770,1078540,CFB3D0 and18C9110; the receipt preserves the broader source front for review. Parent resolution2069120 forwards a property pointer into reset/inherit rather than introducing another cardinality-sensitive array.

For the concrete five-entry extension, the documented source-side obligations are therefore: extend the compiled parser/name domain; preserve WORD/default/inherited/invalid behavior; expand the shared MilitaryFeature owner under its own specification; revise both CanAttack source guards, strength-filter bounds and the danger-reader bound/base; preserve or deliberately extend automatic target-family and AI-defense classifications; keep mode2 substitutions and effective projectile selection explicit; and install the coupled changes before affected assets/runtime objects are consumed. New enums have no intrinsic behavior until their existing tables and classifications are supplied consistently.

Future acceptance must exercise each new source type through configured/inherited/default/`[NONE]`/unknown input, CanAttack modes0..5, automatic and explicit target paths, air-family versus other-family enumeration, danger-layer0/1/invalid, strength ALL/Flak/custom filtering, clone/reset/destruction, save/reload and deterministic peers. These are implementation acceptance requirements, not tests performed here. The finite schema/getter/direct fronts and original-byte evidence support this static specification; they do not certify a released extension, arbitrary capacities or complete live behavior.
