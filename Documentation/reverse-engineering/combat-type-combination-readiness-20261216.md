# Combining AttackType and AttackableType: implementation readiness

This is the consolidated handoff for a vessel that can attack ordinary ships and air units, plus optional additional distinct combat enum entries. It joins the [enum/storage specification](combat-enum-extension-20261215.md), [functional routing](combat-enum-functional-routing-20261215.md), [ordinary/item firing](combat-both-firing-20261215.md) and the new [dual danger-state contract](combat-dual-danger-20261216.md). The [machine readiness ledger](../reference/combat-type-combination-readiness-20261216.json), [evidence receipt](../reference/combat-construction-readiness-20261216.json) and [validation](../reference/validation/combat-construction-readiness-20261216.json) make the independent obligations discoverable without raw local research artifacts.

Static exact-Ubisoft evidence,2026-12-16: Anno1800.exe21.35902.2.34203, SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base `0x140000000`. Addresses/offsets/masks are hexadecimal; explicit enum/state/mode ordinals and counts are decimal. Fresh read-only Binary Ninja view37 and original instructions supplement unchanged dated evidence. No mod/host implementation, original-body execution, gameplay, save or multiplayer acceptance is claimed. Policies below are derived extension requirements, not existing manifest keys or an exposed native SDK.

## The ordinary Both ship has one source identity and one target identity

There is no need to give a surface vessel two XML BasicAttackTypes or to give it a composite AttackableType. Keep one registered source identity, a permission row admitting both target families, water movement and target identity **Ship0**. Its own ability to hit Airship1 does not make it an air unit. One ordinary weapon/reload/projectile can admit both; two independent batteries, per-target ammo and simultaneous cooldowns are a different unclosed weapon-state feature.

| Axis | Existing representation | Concrete implication |
| --- | --- | --- |
| BasicAttackType | Asset Attacker13C WORD+10; one Choice |`Ship;Airship` is not two source identities. Unknown text can retain inherited/default0 rather than register a new value. |
| AttackableType | Asset Attackable13B WORD+10; one Choice |Ordinal3 is IslandBuilding, not Ship0 OR Airship1. Keep Ship0 for an ordinary Both surface vessel. |
| Target permissions | Three DWORD bitmasks per source row |Only CanDamage fields are flags; include intended target bits per actual operation. |
| Automatic candidate family | Candidate **asset Bombarder13D** predicate |Independent of target identity, permission and physical height. |
| Effective item/explosion source |13B1770 operation-dependent result{WORD type,BYTE valid} |Mode2 may substitute2/5 before looking for ordinary Attacker. |
| Physical movement/air role | Walking layer, Expedition PerkAirship and other components |Do not grant Airship movement/AI role merely because source can damage air targets. |
| AI strength/defense/danger | Separate identity restrictions, role collectors, point columns, defense sets and danger grids |Each has its own classification/state, not one global alias to Flak4. |

The nine authored bindings and both current supplied data families were rechecked against all eight pinned source files in this continuation. Dataset printed IDs, native ordinals and component selectors remain independent domains: BombardierAirship has printedID5 but native ordinal2; Flak printedID3/native4; Seamine source printedID4/native5 and target printedID5/native4. Runtime inheritance/PC precedence is not inferred by merging source files.

## What Bombarder and Flak actually do

13B1770 is a fresh, complete original-code source resolver, RCX=output, RDX=source object, R8D=mode. Mode2 first tests runtime Seamine164 ->source5, then runtime Bombarder13D ->source2; each sets valid1. Otherwise it resolves runtime Attacker and configuredWORD10. Failed property lookup yieldsFFFF/valid1; no admitted carrier yields valid0 and no independently initialized ordinal. Test validity before using type. Seamine takes precedence if both components exist.

Thus a HunterAirship1 with Bombarder can use normal row1 and mode2 row2, while a no-Attacker Bombarder still has a mode2 source. The item/special-action sourceOID and projectile+38 origin route are closed by the [item lifetime dossier](combat-both-items-20261215.md). ActiveBuff UseProjectile overrides normal projectile selection throughCF7070; it does not change BasicAttackType or add another normal weapon. A registered custom Bombarder needs deliberate effective-mode2 mapping if it should use its new row instead of old2. Preserve unchanged Vanilla fallbacks and no-carrier support.

Flak without those special components retains source4. In the main supplied balancing it has Targeted/Auto Airship but Untargeted Ship/HarbourBuilding/Seamine. Normal primary/secondary firing and retention use mode5, the union of columns, so a ground target installed through an order can pass. Plain direct-hitD8B3A0 has no second CanAttack call; Flak2037 lacks Exploder in that source. This closes the selected ordinary-fire leak, not a claim that every fleet order succeeds. The separate PC source omits Flak's Untargeted field; omission/inheritance must not be silently treated as an effective runtime clear.

Adding Bombarder only as a convenient source-mode tag on a surface vessel is unsafe as a general recipe: opponents' normal Warship search excludes candidates with that asset component, while Hunter/Flak search requires it and can still reject the vessel's real Ship target bit. Runtime component membership for mode2 and asset property membership for candidate discovery are distinct tests. Source mode policy should remain independent of target/physical classification unless all of those changed roles are intentional.

## Exact operation gates, not just larger masks

13B14C0 receives sourceObject,targetObject,modeDWORD; it requires admitted live components/categories and retains target blocking/state/participant/diplomacy gates after the mask stage. Source/target count guards, mode-count guard and signed source addressing are separate contracts.

| Mode | Permission | Verified selected consumers |
| --- | --- | --- |
|0|Targeted|Group eligibility2C32D0 (any member can qualify), selected AI candidates107BEE0/107CF10; CF7B40 when queueBYTE39==3. |
|1|TargetedAuto|CF7B40 otherwise. Existing Harbour target2/record230 true can reroute to mode4. |
|2|Untargeted, with effective source substitution|ExplosionD8BD60 and the proved SpecialAction/area paths. |
|3|Targeted|D29F40 recent-attacker shortcut, before ordinary automatic candidate enumeration. |
|4|Targeted|Preserve existing explicit reroute/state semantics. |
|5|Union of all three|D298D0 retention, CF69C0 primary, CF5FE0 secondary, selected ISquad gate18D97D0. Union does not encode item provenance. |

Explicit setterD28750 performs structural/state/session/blocking/Walking checks, then queue+40 and canonical primaryCF58B0; it does not itself callCanAttack or construct the Bombarder family child. Canonical primary is not the ephemeral candidate vector. Both normal and alternate operations need coherent permissions through ordering, retention, launch and impact; deleting Untargeted or imposing mode0 everywhere breaks the distinct item mechanism.

D8BD60 area eligibility uses resolved originating object and mode2, with actual optional-origin/lifetime behavior retained. Direct-hitD8B3A0 separately applies runtime Attackable/effectivity/damage throughCE8690 without another type check. Projectile+50 ApplyStatusEffectsWithoutDamageCheck can allow effects independently of the damage gate; IncidentType healing/causing bounds are an unrelated domain. Attack permission does not establish damage amount: DamageType/Armor, effects, origin, range, terrain and trajectory retain their own contracts.

## The exact automatic-search extension surface

CF7B40(runtimeAttacker,outAggregate,radiusFLOAT) is called byCF5FE0, D29F40 andCF8510 with separately established radius origins. It requires CommandQueue and builds a local dynamic AND query. CF7030 reads the one configured sourceWORD. AtCF7CEA..CF7D0F the original comparesAX4/1: Hunter1/Flak4 create require-Bombarder; other old source identities create exclude-Bombarder. The fresh aligned instruction window ends after the completeCB19D0 CALL, not in its encoding. Guided CF7B40 Pseudo C remains discovery; original dispatch/callback evidence in the [search contract](combat-enum-target-search-20261215.md) owns semantic closure.

For a Both source, omit **only this13D-family descriptor**. Preserve required candidateAttackable13B, permission/diplomacy descriptorCAFD40 ->13B14C0 with mode selected by queue39, Walking/blindness/Attacker restrictions, session/exclusions and geometry. Do not add require13D and exclude13D to the same AND, change the composite toOR, or pass invented Boolean2. Retain normal descriptor allocation/linking/attachment and cleanup throughCB2900/CAF440/CAED60.

The selected shaped query executesCAEDE0 ->CAF530 ->7B5480 ->CAF250 ->CB3900. The complete leaf tests horizontal distance squared<=radius squared, not candidate height. No new spatial class/shape/object-kind is needed just to include both families; the seven object-kind domain and shape cases do not grow with AttackType. Independent source IsBlinded bits/Walking can still exclude stationary targets. D29F40 retaliation and manual/retained paths differ deliberately; family discovery policy is not universal attack permission.

## A concrete Both surface-vessel profile

This is an illustrative specification with no assigned GUID, printed datasetID, patch or new API. For a distinct appended source identity (for example ordinal6 in the earlier A11 profile):

| Dimension | Required declared behavior |
| --- | --- |
| Normal source |One registered configured BasicAttackType; preserve identity through exact filters. |
| Physical/target identity |Water Walking and AttackableTypeShip0; no Bombarder tag merely to select an alternate source row. |
| Targeted |Ship;HarbourBuilding;Airship if combining the existing Warship/Flak permissions. |
| TargetedAuto |Ship;Airship. Existing Warship auto is Ship only; adding auto-Harbour is a separate intentional policy. |
| Untargeted |Deliberately choose explosion targets; preserving main Warship/Flak ground item behavior means Ship;HarbourBuilding;Seamine. AddAirship only if wanted for those effects. |
| Automatic family |Both: omit exactly13D child, retain all other query gates. |
| Alternate source |Explicit configured/profile mode2 choice; preserve164/13D precedence and old fallbacks for unchanged assets. Projectile override alone changes no type. |
| Influence danger |Contribute independently to existing Ground and Air channels for affected participants. Retain per-channel membership/old geometry. |
| Respected danger |Ground for this Ship target. It does not need to read both victim layers. |
| AI roles/strength |Exact new-type filtering, explicit air-defense-role inclusion if intended, unique fullOID collection, deliberate point weights. |
| Optional building form |Only if also a constructed defender: dual0/1 demand/coverage/membership and one shared physical request/cost. Do not add Building to a ship solely for AI defense valuation. |

Keeping existing Warship0 instead of registering a new identity avoids enum-owner expansion but changes shared row0 behavior unless another audited source-specific policy distinguishes the new vessel. A new named identity provides distinct rows; it does not remove any behavioral obligations above.

## Dual AI danger is additional native state, not two helper calls

CFB3D0 maps one source identity to one influenced layer; CFBA30 selects keytag2/Ground or3/Air plus participant. Runtime Attacker+48..5F contains **one shared169-participant mask**, not one per layer. Once the first add sets a bit, an immediate second add for the other layer is suppressed. Removal similarly can leave the other grid footprint behind. Changing enum bounds/CanDamage masks alone, or calling the helper twice with its SAME registration mask, cannot close this gap.

The [new danger contract](combat-dual-danger-20261216.md) closes producer parameters, geometry, grid delta, shared state and lifecycle. Membership must be independent per(source/session incarnation,layer,participant), with old key/cohort/packedXY/radius retained until removal. For ordinary finite nonnegative range whose ceiling fits signed32, native geometry is min(ceil(effectiveRange/8),30decimal); grid contributions are WORD +10/-10 decimal. Preserve native cache/grid availability assumptions: the grid helper can return without writing while the caller still changes its membership bit.

WalkingDDA940 removes old contribution before new-coordinate consumption; Blocking/Walking event dispatch, participant-specific10B5320 and virtual+28CFFF70 forced rebuild are separate transitions. Constructor clears derived registration; CF4DA0 does not serialize mask/packedXY. Military callbacksCFA3E0/CFA450 update another registry and are not this danger lifecycle. Remove each old channel before policy/owner/context change; add eligible new channels once. Do not clear the other layer's state prematurely or serialize raw grid pointers.

13B1E90 still projects one target identity to one respected layer/key. Ordinary Both **source** needs no composite target or new danger layer. A genuinely composite **target** respecting both channels is a separate design: summation double-counts Both contributors while maximum can undercount disjoint contributors. Neither formula is certified byVanilla and neither is needed for the requested Ship target.

## AI collection, points and construction are independent classifications

1078540 currently treats restrictions>5 asALL. Extend exact registered identity checks and keepFFFF as intentionalALL; do not make a new ordinary6 behave as an unrestricted filter. Separately107E200's air-defense collector passes oldFlak4. Include intended new roles explicitly while preserving unique insertion73A5B0 so combined requests cannot count one fullOID twice.

1085D00 selects ShipPoints+Defense for mask1 and AirPoints+AirDefense for mask2, with the retained health factor0.4+0.6*ratio. Numeric point policy remains deliberate; duplicating full points in both columns can change valuation. Physical airshipDDD710 requires WalkingAir3 and positive ExpeditionPerkAirship24; a Both surface gun does not require that physical identity.

Constructed Both defenses additionally need the [two-family AI chain](combat-both-ai-20261215.md): per-family cached classification/radius, bothOID memberships, count/radius/coverage/recompute, candidate/demand choice and request-scoped family context with coalescing. Replacement/failure is one physical transaction. The new [failure/refund continuation](construction-failure-reconciliation-20261216.md) identifies missing-parent consumed children, actualREMOVE recursion0 and independent resource-credit paths. Two family evaluations must not double-destroy, double-reserve, debit or refund.

## Enum/layout and specialized target completion

For additional names, the [owner-layout contract](combat-enum-owner-layouts-20261215.md) remains mandatory: all nine schema bindings, independent native vocabulary/codecs, default input, parser, reset/inherit, clone, allocator/EH/deletion and every affected reader. The illustrative11-source/10-target profile keeps WORD identities, DWORD masks and12-byte row stride, but grows MilitaryFeature168->1C8. Nested influenced/respected bases become94/AA and the separate top-level influenced array164; following vector begins180. A uniform offset increment is wrong; growing the old global default in place collides with its next guard. Install/freeze coherently before property/default/runtime consumption; no safe hot-reload API is established.

Counts and role predicates differ: source/target bounds change; six operation modes, two DangerLayers, object-kind/shape/incident/tier/ammo domains do not. New Attackable5..9 need their actual source-row bits and extended target/respected bounds. Harbour state/UI CE80F0 and mode1->4 record230, and Seamine placementD8E660 are specialized roles requiring deliberate predicates if assigned to a new target. Global aliasing to2/4 loses distinct identity and is not a correct extension.

The earlier complete selected archives derive these types from assets rather than directly emitting them. That does not certify every external cache/network path or migration of a changed registration. Preserve old ordinals/IDs/sentinels and establish save/peer compatibility in an implementation.

## Closure and acceptance boundary

For the scoped ordinary Both source, the previously vague 'permissions plus extended native search' now means the concrete table/mode/filter, source projection, ordering/retention, launch/impact, AI identity/role/points and two-channel danger contracts above. The portable ledger enumerates each owner and supporting dossier. Selected direct/getter frontiers and original-byte evidence support this static handoff; arbitrary indirect/protected consumers are not mathematically excluded.

Future acceptance must cross normal/manual/automatic/retained/retaliation fire with Ship/Airship controls, source/candidate Bombarder membership varied independently, ground/air/none danger, repeated movement/ownership/type/range changes, lifecycle/reload and peers; also item override expiry, origin loss, direct versus Exploder impact, status-only effects and physical terrain. The [trajectory/terrain audit](projectile-terrain-overview-20261215.md) remains the geometric contract: category permission is not proof a projectile can clear an island or a target can be hit. Implementation, two independent weapons and a multi-respected-layer composite target remain outside this documented scoped feature.
