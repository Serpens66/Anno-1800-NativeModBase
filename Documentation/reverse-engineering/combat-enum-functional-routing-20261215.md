# Additional combat types: functional routing and existing role families

This additive audit deepens the [AttackType/AttackableType extension specification](combat-enum-extension-20261215.md). That specification owns names, nine schema bindings, A11/T10 owner geometry, default/copy/lifetime and count bounds. This chapter supplies the additional behavioral classifications a working extension needs. An enum ordinal is an identity; automatic candidate membership, a strength group, a defense family and an impact source are separate native decisions.

The requested scope remains **documentation only**, with five additional distinct entries in each category as the concrete profile. Exact native evidence is original Ubisoft Anno1800.exe21.35902.2.34203, SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred image base140000000. Addresses/offsets below are hexadecimal; stated enum ordinals/counts are decimal. The [research receipt](../reference/combat-enum-functional-routing-20261215.json) pins original bytes, fresh read-only Binary Ninja exports, full source scans and the partner dossiers. No patched original body, new-enum gameplay, save or multiplayer acceptance is asserted.

## Connected dossiers

| Decision | Detailed contracts |
| --- | --- |
| Automatic candidates, shape, component predicates, Both family and remaining admission | [Candidate search](combat-enum-target-search-20261215.md) |
| Exact identity versus Flak role, strength buckets, building-defense cache and physical airship classification | [AI routing](combat-enum-ai-routing-20261215.md) |
| Explosion shooter identity, mode2 substitutions, direct versus area impact, mine placement and harbour roles | [Impact/source routing](combat-enum-impact-routing-20261215.md) |

These are additions to the immutable earlier chapters/receipts. Their historical bounded completeness remains unchanged. Read this chapter as the current behavioral handoff together with the prior storage specification; neither chapter is a released enum-registration API.

## Distinct dimensions that must remain distinct

| Dimension | Actual discriminator | What an extra enum does not supply automatically |
| --- | --- | --- |
| Source AttackType | Configured Attacker13C BasicAttackType WORD10, or mode-dependent source substitution | Candidate family, military points, physical flight or a mine component. |
| Target AttackableType | Attackable13B Type WORD10 | Physical Bombarder membership, collision/locomotion, harbour state or mine placement. |
| Automatic target family | Asset property13D membership through a descriptor; source types1/4 choose require, other old types choose exclude | Admission of both families from a damage mask alone. |
| Physical movement/AI airship category | Separate Walking/PathPlannerLayer and other asset classifiers in the AI dossier | Another enum name does not make an object fly or contribute air military strength. |
| Strength role | Seven independent mask bits and several collection routines; selected Flak collection passes exact type4 | A new source type is not automatically part of the existing Flak role. |
| Building defense family | Existing cached family0/1 and separate radius/weight projections | The AttackType ordinal must not be used as a family-array index. |
| Danger layer/key | Ground/Air mapping, existing layer key and ParticipantID | Extra attack categories do not require extra danger layers or participants. |
| Permission mode | Six existing CanAttack operations0..5 | Modes do not grow with either enum vocabulary. |
| Projectile/damage mechanism | Actual launch/impact/explosion data and source object | Changing projectile assets does not itself change BasicAttackType or mode2 identity. |

Property13D is positively named **Bombarder** by the original ToolOne selector map;164 is Seamine and34E is UpgradeList. Use those names precisely. A Bombarder-membership predicate is not a generic test that an object's AttackableType equals Airship1.

## Source data independently checks the Bombarder distinction

Complete supplied source scans retain96,102 unique GUIDs in assets.xml and85,668 in assetspc.xml. Bombarder occurs as a template property in AirShip and WarAirShip. A source-only asset/base/template membership union finds35 Bombarder-associated main-source assets:26 have an authoring-resolved AttackableType Airship and9 have `[NONE]`. The PC family has two Bombarder-associated AirShip assets with Airship type. These are source facts, not observed runtime component counts or a native composition emulator.

These authored cases do not establish that the two predicates are interchangeable. They also do not prove a change in final eligibility for the NONE cases: the separate CanAttack stage can already reject their invalid target type. More directly relevant to extension, a new target category can retain Bombarder while replacing Airship1 with its distinct Mod ordinal. A family test rewritten as `AttackableType==Airship` would then reject that new identity even when its component and updated mask are valid. Preserve the component predicate and the independent final permission mask.

Ordinary AirShip has Bombarder but no Attacker in the examined source template. WarAirShip has both and authors HunterAirship. Seamine similarly has Seamine/Attackable without an Attacker type carrier; the qualified source join finds seven main and six PC Seamine assets without a BasicAttackType assignment. An impact-source policy cannot assume every Bombarder or mine has runtime Attacker or a readable configured BasicAttackType. Adding an Attacker component only as a type carrier would introduce additional existing systems and needs a separate audit.

The two export families remain separate inputs; no PC-suffix precedence or merged effective table is inferred. Source hashes, exact selected template/property definitions and complete finite membership/type lists are retained in the receipt.

## Automatic search: one family clause within a larger predicate

CF7B40 constructs a query and a composite predicate. The selected original type branch calls CF7030, requires Bombarder13D candidates for existing types1/4 and excludes them for other types. The descriptor callback returns `flag != hasAssetProperty(13D)`: require uses flag0, exclude flag1. New ordinary values6..10 take exclude until their existing-family policy is extended.

For a source intended to use **both** candidate families, the derived routing requirement is to make this one family clause neutral/absent. Requiring and excluding13D in the same AND-composite yields no candidates. Changing the whole composite to OR would bypass other required checks. Keep the concrete query, mandatory Attackable13B/CanAttack predicate, source-state restrictions and actual spatial recipient described by the candidate dossier.

The query's existing 2D radius and independent ObjectType mask do not acquire more dimensions from an attack enum. Family-neutral candidate enumeration is one stage: final masks, diplomacy/state checks, ranking/retention and the actual weapon still decide the result. Both does not mean unrestricted attack or new flight/projectile physics.

## Exact type filters and role groups are different operations

The old1078540 restriction gate treats values above5 as ALL. With A=11, configured identities6..10 must instead pass the existing equality comparison. FFFF remains the caller's deliberate ALL control value. Do not equate that change with broadening the existing Flak role.

107E200's separate strength-mask dispatch calls1078540(FFFF) for the broad ship group and1078540(4) for its Flak subset. New exact type6 must mean type6, while a new Flak-equivalent type6 may also belong to a group containing old4 plus other registered Flak roles. Those are two separate predicates. Reinterpreting every caller's exact filter4 as a role group would erase identity semantics. The AI dossier closes the actual caller and downstream strength/cache contracts and identifies the distinct intervention surface for group membership.

New anti-air target capability also does not imply a physical airship, and a new physical airship does not imply a Flak-ship strength role. Keep template/movement/expedition data, military points, automatic-target membership and group classification consistent deliberately.

Existing defense cache state is singular: one active family0/1 and one BYTE radius, with inactive default family2/radius0. Some readers use the family directly as an index with stride50. Both must not be encoded as family2 or bitmask3. Choosing an existing primary defense family is an explicit existing-AI policy; it does not provide parallel ground/air valuation. A genuinely dual AI role additionally needs both per-family projections and all affected insert/count/recompute/read paths, listed in the AI dossier. Its existing removal loop already visits the two families, whereas insertion currently selects only one. Neither the two family slots nor their counters are AttackType vocabulary slots.

## Impact-source type must survive the actual damage route

Mode2 source resolution13B1770 first checks runtime Seamine164 and emits existing source5; next it checks runtime Bombarder13D and emits2; otherwise it reads ordinary Attacker13C. This is separate from target type and from the effective projectile selected byCF7070.

Projectile OnImpactD8AB40 can resolve the actual shooter from a stored OID and pass it to the area-impact pathD8BD60. That path uses the passed shooter when nonnull and the projectile object otherwise. The type resolver consequently sees the real chosen source, not a presumed projectile definition or selected UI attacker. A configured new basic type on a Bombarder source can be replaced by old2 at this stage, after earlier targeting admitted the new type.

A complete extension must state its mode-specific source policy for new definitions, including sources without Attacker. It can deliberately retain the existing substitution or supply an explicit registered source category for the same existing mechanic. No vanilla field for such a new override is invented here. A stable definition/profile mapping is an implementation artifact, with the actual current source identity and native fallback preserved.

Direct impact and area impact have different admission paths; their positive producer/consumer contracts are in the impact dossier. Do not claim that every collision reruns CanAttack or that the untargeted mask owns all incidental/non-damage effects. Preserve source ownership, invalid-source handling and effect/application ordering along the actual route.

## Target harbour policy: an exact additional mode transition

An extra HarbourBuilding-equivalent AttackableType needs another existing specialization in addition to the CE80F0 harbour path. CanAttack13B14C0 queriesC1BE40(target) once before the mode/type branch. C1BE40 reads the target's WORD+2C, obtains the selected current-thread context throughE9320, adds50 to the returned pointer and usesAFA5B0 to find the corresponding WORD-keyed record. AFA5B0 hashes both key bytes, searches the existing bucket/list, returns node+18 on a match and null for key0/missing. Its complete bounded original leaf CFG is retained.

E9320 uses the existing TLS context at1580, its virtual role check andD22B0({true,13}) branch before returning context+208 or null. No session/main-thread meaning is invented from the numeric role. The extension must preserve the original lookup, once-only call and null behavior; it does not create or alter that record.

| Original conditions | Mode used for the permission columns |
| --- | --- |
| Incoming mode is not1 | Existing mode retained. |
| Mode1, target type is not existing HarbourBuilding2 | Mode1 retained. |
| Mode1, target2, record absent | Mode1 retained. |
| Mode1, target2, record BYTE230==0 | Mode1 retained. |
| Mode1, target2, record BYTE230!=0 | Mode4, hence targeted column instead of targeted-auto. |

For additional harbour-equivalent target identities, the required family extension concerns the specific `targetType==2` membership test. It does not turn every new target into a harbour or make mode1 universally targeted. The same record flag and null/state conditions remain applicable. Its semantic name and producer are not established here; the table specifies its proved input/output role without guessing a flag label or proposing writer changes. The143-match BYTE230 displacement frontier includes unrelated objects/frame locals and is discovery, not type proof.

## Required per-definition routing manifest

The following are proposed implementation fields, **not an existing Vanilla or NativeModBase API**. They make required choices reviewable without encoding another gameplay mechanism or aliasing new names to old values.

| Entry contract | Required choice/invariant |
| --- | --- |
| Identity | Category, immutable ordinal/name/source-ID mapping; all old identities and FFFF conventions preserved. |
| Automatic family | Require asset Bombarder, exclude it, or neutral/Both. Keep remaining predicates and query domains. |
| Exact identity filter | A registered new ordinary type performs equality; FFFF remains ALL. Explicitly decide invalid/unregistered inputs without accidentally treating an ordinary value as ALL. |
| Strength-role membership | Separate membership in existing Flak and other applicable collection families; preserve each collector's own eligibility and physical movement rules. |
| Building-defense role | None or an existing ground/air family; its configured data projection and byte/count representation are independent of ordinal. |
| Per-mode impact source | Ordinary configured type versus existing/specified substitution, actual shooter/projectile fallback, and a deliberate carrier for Bombarder/Seamine sources without Attacker. |
| Target role | Generic, or deliberately an existing harbour/mine specialization; extend only the relevant old equality/membership surfaces. |
| Danger mapping | Valid existing influenced/respected layer or deliberate NONE; do not use the attack ordinal as a layer/participant key. |
| Physical/asset consistency | Suitable existing components, locomotion/expedition classifiers, military points, projectile/collision behavior and reciprocal permission bits. |

A new surface anti-air ship can require Bombarder targets while remaining a surface mover. A new physical airship can have a different exact attack identity and explosion category. A Both source can admit both component families while its three masks restrict actual targets. A harbour/mine target subgroup can keep a distinct target bit while preserving selected old mechanics. These are illustrative existing-family combinations, not registrations of specific Mod1..Mod5 roles or new GUIDs.

Do not silently infer all choices from ordinal order or an Air-like string. Where legacy definitions use fixed source substitutions or specialized predicates, preserve their original results exactly. A new generic value may deliberately use ordinary behavior, but the manifest must state that choice so another chat can distinguish intent from an omitted classification.

## Installation, state and acceptance

Install and freeze the selected identities, family predicates, source/role mappings and earlier A11/T10 layouts before their first affected default/property/asset/cache use. The AI dossier identifies derived cache fields and rebuild boundaries; changing a predicate after those records are built does not retroactively change cached data. A supported reload/GUID-change design must resolve current source definitions or invalidate every affected derived record. No safe late-activation or hot-reload mechanism is established by this documentation.

Keep physical changes and native pointers under NativeModBase ownership. A future host provider needs an exact-build ABI/physical-site/conflict/lifetime manifest; the proposed data contract is not permission for consumer memory writes. Reject conflicting mappings and define peer/save compatibility using the same immutable identities and routing data. The older layout/default/normal/EH obligations remain in force.

Acceptance must compare each new role with an otherwise identical old-role control, then test the intended differences: exact6..10 versus ALL, old4 plus custom Flak groups, require/exclude/Both candidates with all mandatory filters, explicit/auto/retained/primary-fire paths, old/new reciprocal target bits, ground/air/none danger, defense projection/cache rebuild, actual shooter and fallback impact source, direct/area/non-damage effects, harbour mode1/4 flag states, mine eligibility/placement, source changes and save/peer agreement. Candidate admission is not a firing or damage-success observation. Those modified-game tests remain implementation work; this audit supplies static contracts and does not claim that new types have already been enabled.

Existing [trajectory, LOS and target-retention contracts](projectile-terrain-overview-20261215.md) remain applicable. A horizontal candidate-radius test is not a projectile-clearance or damage-success test. Additional enum identities do not repair unrelated terrain, targeting or weapon bugs automatically.

The [validation receipt](../reference/validation/combat-enum-functional-routing-20261215.json) records exact artifact/source/original-byte checks, preserved historical chapter hashes, the documented source-membership counts, documentation structure findings and unchanged view cleanup. Passing these integrity checks validates evidence identities, not an implemented or tested new combat category.
