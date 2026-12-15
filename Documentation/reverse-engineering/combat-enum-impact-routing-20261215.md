# Additional combat types: impact source and specialized target roles

Read with the [functional routing contract](combat-enum-functional-routing-20261215.md) and the [earlier storage/vocabulary specification](combat-enum-extension-20261215.md). The [machine receipt](../reference/combat-enum-functional-routing-20261215.json) pins this maintained chapter and its exact original-code/source packet. This additive chapter preserves the earlier dated dossiers and does not implement a mod.

Static original-Ubisoft findings, 2026-12-15. Anno1800.exe21.35902.2.34203 SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred image base140000000. Addresses, offsets and sizes are hexadecimal; stated ordinals/counts are decimal. This support packet extends the combat enum specification without changing old maintained chapters, code, annotations or game state. Complete selected Binary Ninja output and independently checked original bytes support the positive joins below. Guided/opaque reconstructed portions are not promoted to complete semantic CFGs.

## The effective damage category depends on the operation mode

`13B1770(outRecord*, sourceObject*, modeDWORD) -> outRecord*` writes Type WORD at0 and validity BYTE at2. If mode is2 it first asks the **source runtime object** for component164, then13D, both through virtual+18 with R8D=0. Component164 is Seamine;13D is named Bombarder. These are native property identities, not new attack categories or a universal Airship label.

| Source-mode branch | Original output | Mod-type consequence |
| --- | --- | --- |
| Mode2, runtime Seamine164 exists | Type5, valid1;13B179C/13B17A5 | A custom Seamine's configured new type is bypassed before any Attacker lookup. |
| Mode2, no164, runtime Bombarder13D exists | Type2, valid1;13B17CC/13B17D5 | A custom Bombarder's BasicAttackType is bypassed on this operation. |
| Remaining route with runtime Attacker13C and resolved asset data | Asset Attacker WORD+10, valid1 | Generic new configured source types can pass through unchanged. |
| Runtime Attacker exists but owner/asset/property fails | WORDFFFF, valid1 | Invalid data remains invalid; do not silently substitute ordinary0. |
| No admitted special component and no runtime Attacker | valid0 | Type is not independently initialized on this branch; validity must be tested. |

The order164 before13D is real. An object carrying both takes the Seamine branch. This is not a request to add Attacker to every Seamine/Bombarder just to carry an enum: the original special routes deliberately work without it. Parent-owned complete source inventories establish which current templates/assets lack an Attacker carrier. A functional extension needs an explicit immutable per-source/profile mode2 mapping for such sources, or another separately audited carrier; it cannot assume that BasicAttackType exists universally.

Preserve the old fallbacks5/2 for unchanged sources. For a registered custom source intended to use row6, the effective mode2 resolver must return6, not forcibly2/5, and all registered-domain validation/masks must accept it. This is an extension requirement, not an already existing API or an implemented interception. Keep identity and role separate: remapping every new ordinal to an old ordinal globally would merely alias old permissions and defeat distinct Mod rows.

Mode5 is not mode2. The ordinary union eligibility checks can use a configured BasicAttackType and its three-column union while an eventual explosion uses the effective mode2 type. A registration manifest must therefore state both `ordinary configured type` and `untargeted effective type/fallback` and supply coherent permissions for both. They may deliberately differ, as old Bombarder behavior does; equality is not a universal Vanilla invariant.

## Two actual constant-mode2 producer families

### Projectile explosion impact

`D8BD60` is positively named by its original diagnostic string `CPropertyProjectile::ApplyExplosionImpact`. RCX is the projectile game object; RDX is an optional originating/shooting object; R8 is an independently supplied projectile-effectivity context; XMM3 is a floating damage factor. Do not copy the decompiler's extra register-XMM guesses as an exported ABI.

The original prologue preserves optional RDX inR15 and RCX inRSI. It resolves asset Exploder14A through200B2E0 and Projectile15D through200C5E0; optional ProjectileIncident15E is obtained through200C6E0. AtD8BE24..D8BE2E it selects **source=RDX if nonnull, otherwise RCX**, storing that pointer atRBP-48. For each admitted target it passes this selected source, targetRDI and mode2 to13B14C0 atD8C1A0. This positively joins a new shooter BasicAttackType to the mode2 override problem: a shooter carrying Bombarder13D is still projected to old row2 by unchanged13B1770.

`D8AB40`, original `CPropertyProjectile::OnImpact`, resolves the originating OID stored at runtime Projectile+38 through8819F0/886C20 and supplies that resulting object toD8BD60. It supplies the projectile object from runtime+8. The separately resolved target OID at+40 is not the attack category. If the origin can no longer resolve, D8BD60's fallback is the projectile object itself. No stored source-type snapshot was established in this path; do not promise a stable custom type after origin loss or source-asset changes by extending enum names alone.

Ordinary launchCF8510 first obtains the effective projectile GUID throughCF7070. That selector starts from asset Attacker.ProjectileAsset DWORD+48 and uses the first nonzero override+20 from UpgradeList34E entries resolved by20297E0. Choosing another projectile GUID does not rewrite the configured BasicAttackType WORD+10 or make the launched projectile the normal source-category carrier. The selected launch data and impact source identity remain different contracts.

### Mine candidates in a nearest-object query

`D23080` has observed register inputs RCX=context, RDX=output, R8W=kind and R9D=count, plus stack threshold lvalues captured by its closure; this is not a complete four-argument callable ABI. Its kind2 branch creates a stack function object with vtable511E2B0 and calls887EA0 on object manager8819F0 with property selector164. Its callback is **vtable+10=D73560**, not+8; the adjacent+0/+8 values both refer toD735C0. Preserve the full incoming stack/context contract if replacing this builder.

The callback captures an accumulator pointer at+8 and a pointer to a fixed target-object pointer at+10. It receives a pointer to a candidate runtime property, obtains its owner atcandidate+8, and calls13B14C0(candidateOwner, fixedTarget,2). Only an allowed candidate reachesD23420, which computes 2D distance and maintains the bounded nearest-object output/score arrays. With a fixed target it returns ALtrue after each candidate even when not admitted; the false return when the fixed target is null is a different enumeration control state. Return-true is not an allowed-target result.

Thus new Mine categories must remain discoverable as component164 and must receive their intended effective mode2 row. Merely admitting a new target bit does not repair source projection, and a type-policy change must preserve the enumeration callback's continuation and score/output contracts.

The general CanAttack descriptorCAFD40 forwards its stored modeDWORD+30, source weak/packed state+20/+28 and candidate, optionally inverting the Boolean throughBYTE+8. Parent Auto packet positively joins its constructorCB14D0 inCF7B40: that actual route supplies only modes0/1 from CommandQueue141 BYTE39, not a third constant-mode2 producer. Mode storage is not an AttackType field and must not grow with category count.

## Damage, direct hit and non-damage effects are separate

After the explosion's mode2 CanAttack call, originalD8C1A5 preserves AL inR13D. The real damage calculation/application branch later depends on that preserved result. Passing an effect path is not a substitute for passing the new type's damage permission.

An independent Projectile BYTE+50 can admit further processing even when CanAttack returnedfalse. Its name is **ApplyStatusEffectsWithoutDamageCheck**: original XML binder233D040 passes property+50 at233DBD8 to Boolean reader77D90 at233DBEA with that exact field name. D8BDEA/D8BDEF stored the Projectile15D pointer atRBP+40, andD8C1AD/D8C1B1 reloads it and testsBYTE+50. This is **not Exploder+50** and does not change the AttackType count or masks. The target must still differ from the originating RDX object on this selected branch.

Within that broader processing, ProjectileIncident removal/healingD8E560 is separate from caused-incidentD8E400. D8E400 accepts IncidentType WORD+10 exceptFFFF;D8E560 accepts HealedIncident WORD+20 only through4. Its schema is ProjectileIncident/CausedIncident and /HealedIncident over **IncidentType**, and its target components167/328 are different types. The `>4` incident guard must not be changed to9 merely because AttackableType also used an old maximum4.

Without an Exploder data property, OnImpactD8AB40 can invoke direct-hit helperD8B3A0. Its complete selected native body requires target RuntimeAttackable13B, obtains projectile effectivity and runtime damage factors, resolves origin OID+38, and calls damage helperCE8690. It has no13B14C0/13B1770 call. Launch/target admission, this direct-impact route and the area-damage mode2 route must remain separate in the extension acceptance matrix. This is a concrete selected body inventory, not a claim that every possible damage route was audited.

## Additional target roles cannot be implemented by global ordinal aliasing

### Harbour-only state and UI

`CE80F0(runtimeAttackable*, optionalFloatOut*) -> AL bool` resolves current area/session state and requires a nonzero record+230, a resolved asset Attackable property, positive effective hitpoint/max-value result2065410 through UpgradeList34E, and a live threshold comparison between runtime WORDs3E/40. It then independently requires asset TypeWORD+10==2, HarbourBuilding. With no out pointer it returns true; with one it writes either the existing B0A660-derived float or zero according to runtime flags3C/participantWORD2A. A new Harbour-like AttackableType5 does not receive this branch merely because masks permit it.

`CE7F20` first callsCE80F0, then supplies a separate TakeOverTier result against MilitaryFeature DWORD table90, an owner WORD and the existing scalar/text outputs. Its fixed threshold/maximum3 is an unrelated tier domain. UI callers2F01680/2F02350 and6B87C50 also directly callCE80F0. A functional harbour-role extension must apply the role predicate consistently to this state/UI family and the separate CanAttack mode1/target-type2-to-mode4 rule (parent-owned exact record230 join), while preserving state/health/participant gates. Do not globally turn the new target's type into2: its distinct CanAttack mask bit must remain its registered identity.

### Spawned mine placement

`D8E660(runtimeProjectile*)` resolves Projectile15D and its nonzero **SpawnImpactObject GUID atDWORD+88**. The binder233D040 passes+88 to90840 at233E0FF/233E111 with exactly that field name. It resolves the produced asset and obtains its typed Attackable property. Existing TypeWORD+10==4, Seamine, selects the extra spatial/raster path. A missing property, different type or missing supporting session/provider takes the generic dispatch route instead.

The mine branch evaluates the current map/raster result and can adjust the spawn's height to the session surface before rejoining the common creation path. The path eventually constructs GUID/coordinates/owner/session information and dispatches throughE0C690 orE0C700. New mine-like target roles need the same placement classification as well as a target mask bit and the source-mode2 policy for spawned runtime164 objects. They do not gain that special positioning merely by receiving a new Type name. No new attack ordinal is a replacement for the SpawnImpactObject asset GUID.

## Concrete implementation handoff

The following are derived policy requirements for a future host-owned extension, not existing configuration keys or a released ABI:

| Independent concept | Required explicit choice |
| --- | --- |
| Ordinary source identity | Registered BasicAttackType when that carrier exists; preserve its distinct ordinal and old fallback behavior. |
| Untargeted source projection | For each new Seamine/Bombarder profile, explicitly select a registered effective type; preserve old5/2 for unchanged sources and164-before13D precedence unless the extension intentionally specifies otherwise. |
| Missing ordinary carrier | Use an audited immutable source/profile mapping or other justified carrier; do not require a new Attacker runtime component just to carry a number. |
| Origin identity at impact | Retain optional origin lookup/fallback and lifetime behavior; projectile GUID substitution alone is not a type override. |
| Target mechanics | Independently declare harbour-state/UI role and mine-placement role while retaining the new target ordinal for generic masks. |
| Damage versus effects | Preserve the separate CanAttack AL damage gate, ApplyStatusEffectsWithoutDamageCheck policy, direct-hit route and IncidentType domain. |

A new Basic type6 with effective mode2 type7 requires deliberately supplied rows6 and7; a source intended to stay6 must not still be projected to2 by Bombarder membership. A new target type5 with harbour role keeps bit5 while joining appropriate harbour-only predicates. A new mine target type6 keeps bit6, receives mine placement behavior, and its spawned source gets the intended mode2 source row. These examples assign no GUIDs, printed dataset IDs or native API.

Required future acceptance covers configured versus no-carrier sources, mine/Bombarder/both component combinations and precedence, optional origin present/missing, changed source asset during flight, direct versus area impact, every relevant old/new target bit, non-damage effects allowed/denied with damage denied, incident healing versus causing, harbour-state/UI outputs and mine placement/spawn. Existing ordinary source masks, diplomacy, health, force/position/participant and cache conditions remain in force. There was no implementation or game/save/MP execution.

## Evidence scope

The original whole-EXEC direct-transfer census covers seven targets13B1770/13B14C0/D8BD60/D8E660/CE80F0/D23080/CAFD40:24 raw transfers, all independently on decoded unwind instruction boundaries, with no outside-pdata candidate for those exact addresses. CallbackD73560 is positively joined by its vtable and captured function object, not by a missing direct call. Original CHAININFO parts and selected complete BN output are pinned in source-mode-receipt.json. Full output text does not override original register/width evidence or remove Guided Analysis limitations. The packet does not prove absence of all indirect/encoded callers, dynamic source reassignment, other item producers, or a global persisted type snapshot. Root owns final maintained integration and shared-view cleanup.
