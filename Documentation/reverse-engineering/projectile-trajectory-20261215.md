# Projectile trajectory, launch state and impact timing

This documentation-only audit traces actual Projectile movement for the proposed terrain-aware firing/target-selection work. It extends the [combat audit](nativefixes-combat-audit-20261214.md); content examples and the surrounding decision boundaries are in the [projectile overview](projectile-terrain-overview-20261215.md). No mod, hook, game configuration or save was changed. A drawn firing arc is not automatically a native collision test.

## Exact input and evidence

All RVAs refer to freshly hashed Ubisoft image `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, base`140000000`. Binary Ninja Free6.0.10905 supplied selected complete Pseudo C, including the Projectile parser paged to its reported1061-line end. Capstone independently decoded original PE bytes. Export/page metadata, byte witnesses, data tables, hashes and limits are in the [receipt](../reference/projectile-trajectory-20261215.json). New semantics are Ubisoft-only. No original code, live shot, save or multiplayer scenario was executed.

Raw evidence is local under `ModDrafts/Projectile-Terrain-20261215/out/trajectory/`; [configuration](../setup.md) resolves supplied source paths. Exploratory exports outside the actual Projectile path are not promoted as parser or collision evidence. Existing historical receipts and chapters remain unchanged.

## Native data fields and dispatch

Typed getter **`200C5E0`** resolves native property ID`15D` hex. Parser **`233D040`** assigns these fields on its returned Projectile asset record:

| XML field | Native record field | Selected use |
| --- | --- | --- |
| ProjectileType | WORD`+10` | Movement dispatch in`D89B10`. |
| ShotHeight | float32`+14` | Parsed independently; the inspected Arc evaluator does not read it. |
| ShotAngle | float32`+18` | Arc launch angle, converted from degrees to radians in`D8D0D0`. |
| ProjectileSpeed | float32`+1C` | Copied into live Projectile`+C8` by initialization, then used by Arc duration as well as other types. |

Original parser instructions at`233D1D6/233D1E9/233D1FC` establish the float offsets; inferred wide pointer arithmetic in Pseudo C does not override them. The type-name pointer table at`52C13F8` contains exactly these five inspected entries:

| Ordinal | Native name | Update route and target source |
| --- | --- | --- |
| 0 | HomingStraight | Inlined stepping in`D89B10`; refreshed target`+D8`. |
| 1 | HomingArc | `D8D0D0`; refreshed target`+D8`. |
| 2 | HomingMissle | `D8D460`; refreshed target`+D8`. The spelling is from the native table. |
| 3 | Arc | `D8D0D0`; original plan target`+2C`. |
| 4 | ArcStaticRotation | `D8D0D0`; original plan target`+2C`, with retained orientation afterward. |

This mapping is narrower and more useful than calling every projectile an arc. In particular **Arc and HomingArc have different endpoint lifetimes**. ShotHeight is not a generic maximum-height control for the selected Arc routine. Conversely ProjectileSpeed really participates in this Arc implementation despite the schema's narrower description mentioning Aim Rocket/Straight. The schema describes author intent; actual readers establish this build's behavior.

## From a launch plan to the running Projectile

The earlier audit establishes ordinary firing's selector/resource boundary at`CF8510 -> CF7070 -> 233E3A0`; overrides and deferred launch must remain part of the surrounding audit. Actual dispatch **`13B1860`** obtains the shooter's current Mesh/world position, rotates the plan's local muzzle offset using its direction, and obtains a resulting world-space muzzle vector. It creates the projectile object through`887510`, queries property`15D`, then invokes **`D8A650(projectile*, plan*, muzzleVec3*, orientation*)`**.

The initialization copies plan and runtime state separately:

| Live Projectile field | Assigned meaning on this path |
| --- | --- |
| `+A0/+A4/+A8` | Initial world-space start vector from the computed muzzle. |
| `+AC..+B8` | Initial orientation supplied by dispatch. |
| `+2C/+30/+34` | Original plan target position. |
| `+40..+47` | Packed target identity copied from the plan. |
| `+20/+24/+28` | Target-relative offset copied from the plan. |
| DWORD`+BC` | Set to1, the running movement state. |
| float`+C8` | ProjectileSpeed from asset record`+1C`; missing owner/record fallback5. |
| `+CC/+D0/+D4` | Initial movement/orientation vector, later replaced from update output. |
| `+D8/+DC/+E0` | Initially the plan target; can be refreshed from the live target. |
| DWORD`+F0` | Selected simulation-time start value. |

Thus an earlier eligibility test using a generic object center is not necessarily a test of the actual muzzle-start trajectory. A queued shot can also begin later than selection. This is a contract to preserve in future work, not an implementation recommendation that a specific earlier hook can safely call launch internals.

Initializer`D8A650` contains a separate conditional ground query through`116A400`, under the typed getter`200B2E0`, and writes effect classification WORD`+98` as4/5. It does **not** sample the flight curve or return trajectory clearance. Finding a ground-height call somewhere in projectile initialization must not be presented as a terrain collision check along the shot.

## The actual Arc curve

**`D8D0D0(projectile*, previousPosition*, targetPosition*, outPosition*, outDirection*)`** evaluates the common type1/3/4 curve. RCX/RDX/R8/R9 and the fifth stack argument are established by the original dispatch; the Pseudo C integer/vector return guesses are not ABI contracts. The selected math uses start vector`S` from`+A0`, endpoint`T`, live speed`v` from`+C8`, and ShotAngle`a` from asset`+18` converted by `a / 360 * 2pi`. Missing angle/record falls back to`pi/2`.

For finite ordinary nondegenerate inputs, the native sequence is equivalent to:

    D = length3D(T - S)
    flightTime = D / (cos(a) * v)
    elapsed = signed32(selectedTime - startTime) * 0.001
    u = clamp(elapsed / flightTime, 0, 1)
    P = (1-u)*S + u*T
    P.y += tan(a) * D * u * (1-u)

The Y component is the middle float; X/Z are horizontal. **D is the full three-dimensional endpoint distance**, not just the X/Z distance. Original`D8D153..D8D1D9` supplies the three squared differences, square root, cosine helper`4996410`, speed multiplication and time denominator. `D8D254..D8D2DD` supplies the interpolation and the extra middle-component term, using tangent helper`4B97B70`. These helpers accept/return scalar float values here; their internally inferred double/vector Pseudo C signatures do not change the actual MOVSS/MULSS/DIVSS call-site contract.

For a fixed endpoint, the extra elevation relative to the endpoint line peaks at `D*tan(a)/4` when`u=0.5`. This is a derived mathematical consequence of the inspected sequence, not a measured game-height guarantee. **At angle0 the extra term is zero**, even when XML ShotHeight is2. Increasing raw ShotHeight therefore cannot be assumed to raise ordinary Arc projectiles. Unequal start/target heights already contribute through linear interpolation.

The helper normalizes `P - previousPosition` for the orientation output; a zero step retains the previous vector. `ArcStaticRotation` subsequently replaces this direction output with the retained vector. That affects appearance/orientation and does not select a different curve here.

No ordinary-input validity promise is made for D0, invalid speed, NaN or near90-degree angle. The selected code has no general finite-input guard that may simply be assumed by a proposed clearance test. The formula above describes the regular path, with original float ordering/precision retained separately in the evidence.

## Fixed versus moving targets

Before dispatch, **`D89B10`** attempts to resolve the saved target identity in its area context. When found, it obtains target Mesh/world position, rotates the stored local target offset by current target direction, and writes the updated vector to`+D8`. When resolution fails, that update is skipped and existing target storage remains available.

The explicit type selection then uses `+2C` for types3/4 and `+D8` for types0/1/2. For **Arc**, the launch endpoint remains fixed even though the update has attempted a fresh object lookup. For **HomingArc**, the endpoint, its distance from the original start, and thus the duration denominator can change during flight. Its progress uses elapsed time from the original start; it is not simply a fixed polynomial chosen once at launch. A single initial static curve cannot be advertised as the complete future HomingArc path.

The original Arc endpoint also differs from the target identity later used by impact processing. Object movement, a fixed impact point and resolving the original target are separate facts.

## Movement completion is not a proven terrain hit

`D89560` dispatches by Projectile DWORD`+BC`:1 calls `D89B10`,2 calls **`D8AB40` OnImpact**, and3 handles the subsequent effect/retirement phase. In the common Arc helper the completion Boolean is produced when **elapsed > flightTime +0.1 seconds**. The update writes its computed position through `C0EFA0`, updates direction/speed state, and sets`+BC=2` when that Boolean is true. OnImpact is selected by a later state dispatch; the diagnostic text **hit!** does not establish a geometric surface intersection.

The complete selected Arc helper contains no height-field sample, terrain intersection query or comparison of curve Y against ground. The selected Arc dispatch in`D89B10` does not add one. Straight type0 has a separate `28F730` query, whose body checks a bounds/bit-grid record; it is not a sampled curve-height test and must not be transferred to Arc by analogy.

`C0EFA0` is the common object position/direction transition. Its selected helper **`C155A0`** copies supplied position X/Y together and Z separately to object`+40/+48` (`C15A14/C15A1C`) and invokes ordinary object/property notifications. These are position writes, not evidence that the Arc evaluator has tested terrain clearance. The complete wider mesh/physics/event subscriber graph is outside this audit, so the finding is **absence of a terrain test in these reviewed curve/dispatch bodies**, not a universal proof that every engine subsystem ignores collision.

`D8AB40` changes state to3, resolves the stored target identity and can dispatch to direct impact helper`D8B3A0` when the resolved object has Attackable. Its separate explosion branch and subsequent effects retain their own eligibility/lifetime rules. The reviewed state transition therefore does not by itself prove a successful damage event, nor that an obstacle was hit or missed. No live through-mountain hit was tested.

## Consequences for the intended terrain-aware behavior

A faithful ordinary-Arc clearance investigation now has concrete inputs: **the selected projectile including overrides, actual muzzle S, planned endpoint T, ShotAngle, ProjectileSpeed, launch time and movement type**. A straight line between unit centers or a fixed XML ShotHeight arc is not the inspected native curve. The future terrain comparison must use the same height coordinate/scale as these world vectors and establish its own geometry coverage; this chapter does not invent a sampling step or conservative collision radius.

For a fixed Arc, checking the curve above terrain and releasing an unreachable target are distinct decisions. The first requires the planned path and terrain surface; the second requires the stored target/command lifecycle documented in the combat audit. A null primary getter or suppressed shot alone does not erase the stored target. This audit supplies trajectory and timing evidence for that subsequent work, with no change to the mod and no live firing permission claim.
