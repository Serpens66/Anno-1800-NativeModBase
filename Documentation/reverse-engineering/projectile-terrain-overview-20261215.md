# Firing across islands: trajectory clearance and target selection

This documentation-only audit addresses two goals for ordinary ships and built guns: admit a shot when its actual planned projectile curve clears terrain, and alternatively stop an obstructed firing target from monopolizing selection. The two goals touch different native systems. The older [combat/Flak audit](nativefixes-combat-audit-20261214.md) and [reverse-LOS controls](nativefixes-los-controls.md) remain historical evidence, not an already implemented solution to either goal.

## Reading map

| Question | Owning evidence |
| --- | --- |
| What does the present obstruction check test? | [Terrain mask, LOS propagation and per-object cache](projectile-terrain-visibility-20261215.md) |
| How is an Arc round initialized and moved, with which parameters? | [Projectile creation, trajectory and impact](projectile-trajectory-20261215.md) |
| Where can an obstructed target remain selected or be acquired again? | [Target selection, retention and attack movement](projectile-target-selection-20261215.md) |
| Which concrete content was checked? | [Current content receipt](../reference/projectile-content-20261215.json) and examples below |

New native semantics are Ubisoft-only, image SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version21.35902.2.34203. Each chapter provides exact function/field/parameter witnesses and exclusions. No Steam transfer, failing scene, original-code execution, game/save/MP acceptance or implementation is claimed. Binary Ninja Free6.0.10905 native MCP and independent pefile/Capstone checks supplied static evidence. Raw work stays local-only under `ModDrafts/Projectile-Terrain-20261215/out/`.

## Two different geometric contracts

The checked HasLOS path uses a target-owned two-dimensional cache and session obstruction mask, with Walking-dependent early returns. It does not evaluate the selected projectile's Arc curve or compare that curve's height against every crossed terrain location. The session mask producer samples terrain heights but compresses them into cell classification. This differs from intersecting a three-dimensional trajectory. Read the visibility chapter for exact thresholds and alternatives. The reported inability to shoot across low island parts is consistent with this mechanism, without proving the outcome in one supplied scene.

Ordinary projectiles have a separate creation/initialization and movement path. Arc uses the selected projectile's angle and runtime start/target/time/speed state. The trajectory chapter identifies the formula and distinguishes Arc from other types. **ShotHeight is not a generic Arc apex control.** The selected Arc helper uses ShotAngle instead. Changing ShotHeight alone is not a demonstrated remedy for ordinary cannon fire across an island.

Increasing AttackRange or LineOfSightRange does not make the cache evaluate a ballistic arc. Bypassing HasLOS would remove a restriction without establishing that the resulting curve clears terrain. Absence of an explicit terrain test in a selected movement body does not certify every object/physics/impact subsystem as collision-free.

For regular fixed Arc inputs the inspected path interpolates between actual muzzle and fixed endpoint, adding `tan(angle)*distance3D*u*(1-u)` to world Y. Extra height above that endpoint line peaks at `distance3D*tan(angle)/4`. Angle0 adds no height; unequal endpoint heights still contribute through interpolation. HomingArc uses a changeable endpoint, so one launch-time fixed curve does not describe every projectile type's future path.

## Concrete ordinary content, beyond Flak

These are explicit unmodified asset values. All six ship/gun/projectile records below have no BaseAssetGUID ancestor; each declares the indicated template. Complete assets, relevant templates and property defaults/schema were extracted and hashed. The weapon's **effective runtime projectile** can still change through upgrades, as the earlier selector audit demonstrates.

| Attacker | Template | AttackRange / LineOfSightRange | Projectile |
| --- | --- | --- | --- |
| Gunboat100437 | WarShip | 40 /100 | 102277 |
| Frigate100439 | WarShip | 55 /100 | 102032 |
| Cannon Tower1010523 | HarborBuildingAttacker | 92 /92 | 101974 |

| Projectile | Template/type | ShotHeight | ShotAngle | ProjectileSpeed |
| --- | --- | --- | --- | --- |
| 102277 Small_Single_Shot_Gunboat | Projectile / Arc | 2 | 0 | 22.5 |
| 102032 Medium_Multi_Shot | Projectile / Arc | 2 | 10 | 22.5 |
| 101974 Medium_Single_Shot | Projectile / Arc | 2 | 15 | 30 |

For comparison, Flak2037 also explicitly selects Arc, ShotAngle0 and ProjectileSpeed30, with no explicit ShotHeight. The shared Projectile template sets ProjectileSpeed2, overridden by each listed asset. General property defaults include ShotAngle45 and DamageTypeNormal. These are configuration values; the trajectory chapter owns their actual runtime use and units. The schema's ProjectileSpeed description mentions Aim Rocket/Straight types but is narrower than the verified Arc implementation.

## What the two approaches require

| Approach | Established finding | Remaining contract before implementation |
| --- | --- | --- |
| Admit the actual curve over terrain | Present LOS and trajectory are separate; an existing Arc formula and actual start/target state can be located. | A clearance evaluator must match effective projectile, actual muzzle/target, delayed emission/volley timing, coordinates, terrain-height conventions, curve extent and obstruction policy. No complete reusable pre-shot clearance API or safely audited replacement is established here. |
| Preserve obstruction but improve targets | Firing checks and canonical retention have different gates; returning a null primary for one invocation does not erase the native target. | Use consistent admission/revalidation at real selection/retention transitions, preserve other eligibility/range/turret checks and prove reacquisition/fallback. An unreachable firing lock and a mobile attack order intended to approach are different states. |

The alternative is more than an extra LOS check in FireTick or a reverse-direction check on the primary getter. The historical opt-in reverse check is not symmetric in program state: changing direction changes cache ownership and Walking shortcuts. Its isolated null substitution does not guarantee immediate release or another reachable target.

Ships and stationary guns share firing components but have different movement/retaliation opportunities. A stationary gun can lose usable shots by keeping a blocked primary; a ship can maneuver before firing. The target chapter records the actual branches rather than applying one unproved cancellation rule to every attack intent. Changes to ordinary automatic targeting must also avoid silently redefining manual attack orders, item/special-action projectiles and Flak target-mask semantics.

## Remaining decisive evidence

A future permitted runtime comparison should hold the two objects and effective weapon constant and record: range/turret/type admission, target-owned LOS/cache/mask cells, projectile GUID, muzzle/target coordinates, launch delay, curve, terrain samples and command/primary changes. Compare a low island strip with a higher ridge and clear water, reverse shooter/target, and repeat with a built gun. These cases distinguish a conservative mask from an actually low trajectory and blocked firing from persistent selection.

This is a research boundary, not a gameplay test performed here. Full collider/terrain source identity, loaded-byte checks, safe shared hook ownership, deterministic replay and game/save/MP effects remain necessary for any later native extension. No mod, host, INI or game file was changed. Historical receipts remain exact. The [validation receipt](../reference/validation/projectile-terrain-20261215.json) records this pass's documentation and evidence checks.
