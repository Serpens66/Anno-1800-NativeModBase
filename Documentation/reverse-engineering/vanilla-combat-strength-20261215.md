# Military strength inputs and harbour aggregation

This documentation-only continuation narrows report3's attack/avoidance loop beyond the [Squad task/command handoff](vanilla-squad-handoff-20261214.md). It identifies the actual scalar strength producer, its XML fields, the ordinary finite-value flee arithmetic and the harbour-strength consumer used when considering a target. These are decision inputs, not a reproduced first incorrect decision or a proposed change to AI policy.

## Exact evidence and exclusions

All new RVAs concern the Ubisoft executable, preferred base `140000000`, freshly hashed SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version21.35902.2.34203. The [receipt](../reference/vanilla-combat-strength-20261215.json) pins fifteen original-byte spans,4,147 linearly decoded instructions, sixteen complete Binary Ninja Pseudo C exports, exact float constants and five current XML inputs. No Steam equivalence, original-code execution, game/save/MP observation or reproduced oscillation is claimed.

Binary Ninja Free6.0.10905 native MCP and pefile/Capstone supplied read-only evidence. Raw artifacts are local-only under `ModDrafts/Vanilla-Causal-Depth-20261215/out/`. Explicit full bounds replace the tiny first unwind fragments of `1085D00`, `106F070`, `107BEE0` and `106DE70`. Whole text pagination does not certify control-flow reconstruction: Guided/unresolved `107C300` and `107A4A0` exports are excluded from complete decompiler semantic proof. The selected candidate arithmetic block of `107C300` is instead checked in original instructions; its entire query/container pipeline remains unclosed. Linear span counts are not all-executed-instruction counts. Two initial queries without a session-selected view failed and supply no game evidence.

## XML fields become a scalar strength, not a firing calculation

**`1085D00(maskBYTE in CL, object* in RDX) -> float32 in XMM0`** resolves the object's asset pointer at object `+18`, then typed getters `200A9E0` and `200A3E0`. Their property keys are `141` CommandQueue and `13B` Attackable respectively. Asset parser `208E480` and `20658B0` close the field names and byte offsets independently of Pseudo C's inferred pointer scaling:

| Record base | Field | Storage used by the strength routine |
| --- | --- | --- |
| Asset CommandQueue | MilitaryShipPoints | float `+20`, included when mask bit0 is set |
| Asset CommandQueue | MilitaryAirShipPoints | float `+24`, included when mask bit1 is set |
| Asset Attackable | MilitaryDefensePoints | float `+34`, included when mask bit0 is set |
| Asset Attackable | MilitaryAirDefensePoints | float `+38`, included when mask bit1 is set |
| Asset Attackable | DefenseByAIFactor | signed DWORD `+30`; used separately by a selected front-task flee branch, not added by this producer |

Missing asset/property rows contribute zero for the corresponding terms. For mask1 the base is ShipPoints+DefensePoints; for mask2 it is AirShipPoints+AirDefensePoints; mask3 includes both. These are configured military-point values. The routine does not derive this base from weapon damage, reload, range, ammunition or a line-of-sight ray.

It then resolves the **runtime** Attackable property `13B`. This has a different base from the typed asset record. With no runtime Attackable it returns the base unchanged. With one present, instructions read **signed WORD** `+3E` and **signed WORD** `+40`, convert both to floats and divide them. The selected normalization is:

    strength = base * (0.4f + 0.6f * (signed16(runtime+3E) / signed16(runtime+40)))

This records the actual Attackable ratio operands without reinterpreting their widths as asset MaximumHitPoints DWORD. The current/maximum hitpoint writer and normalization lifecycle need their own audit before an extension relies on their numeric ranges. There is no local zero-denominator guard or clamp in this routine. Their absence is a conditional arithmetic boundary, not evidence that Vanilla supplies zero or invalid runtime values. Constants1.0,0.6,0.4 are independently read from the PE; decimal notation here rounds float32 values.

## Own-squad pair and compatible/opposing pair

`106F070` takes an accumulated packed two-float pair in RCX and a member-record pointer in RDX. It resolves that member's full OID through the world lookup. A failed world/object lookup returns the incoming pair unchanged. Otherwise it calls `1085D00` twice, masks1 and2, and adds each returned float to the corresponding slot before returning the packed pair in RAX.

Coordinator `106DE70` initializes this pair to zero and folds over squad members. It then constructs a two-bit **capability mask** from which slots are strictly positive. This bitmask and the individual strength-mask argument are related but are not interchangeable with object IDs or weapon-targeting masks.

The coordinator calls nearby ship collector `107BEE0` and the separate object collector `107C300`, using the float from selected logic config `+28` converted to signed integer as the search radius. Each returns a two-float strength result; the coordinator adds like slots into one opposing pair. In `107BEE0`, admitted objects pass the inspected relationship/property/radius gates and, when a non-null reference object was supplied, `13B14C0(candidate,reference,0)` CanAttack. It then evaluates `DDD710(candidateGUID)`, forms predicateResult+1 and tests that against the own-squad capability mask. Matching entries enter slot0; others slot1. Each admitted ship contributes `1085D00(3,object)` to its selected slot. Its output position is an unweighted mean of admitted objects when count>1, not a point weighted by their military strength.

The original `107C300` block at `107C760..107C851` separately checks runtime Attackable, `CEF230` participant eligibility, squared radius, optional CanAttack, the same classifier/mask partition and `1085D00`. This closes the selected consumer block despite the incomplete reconstructed query. It does not certify all objects returned by its registry/intersection machinery. The exact special-flight classifier's wider asset assumptions remain open; the documented predicate and partition should be preserved rather than replaced by an invented universal air/sea classification.

## The finite-value flee ratio

At `106E310`, RDX is the squad and R8 the selected logic configuration. The own pair is passed at entry-stack `+28`; the combined opposing pair at entry-stack `+38`. Write their values as `O0,O1` and `E0,E1`, with `E0` the compatible-mask bucket described above. For ordinary finite, positive admitted values, original instructions implement:

    T = E0 + E1
    require T > 0
    W = (E0 / T) * (O0 + O1)
    if W == 0: return false
    ratio = (W * 100.0f) / T

The own-pair loop is exactly two floats: it computes its end pointer once as start+8. The earlier reconstructed `i != &i[2]` loop must not be interpreted literally as an ever-moving end condition. The selected arithmetic therefore closes a previously unreliable Pseudo C fragment.

On the front-task cast `901DA0`, RTTI class `DFG`, the normal ratio is multiplied by the referenced target's asset **DefenseByAIFactor/100**. If that cast succeeds but its object/asset/property lookup fails, the local ratio remains its initialized zero; that branch does not fall back to the normal ratio. This chapter does not infer a public task name solely from the obfuscated RTTI class.

The final threshold is a signed DWORD from configuration `+0`, or `+4` when the current task's virtual type byte is7. It converts the selected threshold to float; **threshold≤ratio returns false**, while threshold>ratio enters the flee-handling path. Normal all-compatible enemies give the familiar mathematical ratio100×own/enemy; mixed buckets alter it. The displayed equations preserve important evaluation stages but are not a bit-exact real-arithmetic rewrite of float32 operations, nor a contract for NaN/invalid runtime inputs.

As established in the previous handoff audit, true flee handling can still occur without a queued Flee task when the movement-validity byte is false. Decision ratio, accepted handling, task insertion, unit command and successful travel must remain separate observations.

## Target assessment can include registered harbour objects

The nearby attack evaluator `106E890` calls **`107DA00`**, diagnosed CalculateTargetAndClosebyStrength. Its selected result has a Boolean byte at output `+0` indicating positive admitted harbour strength and a float at output `+4` combining harbour strength and the matching nearby-ship bucket. These are not a full damage/LOS simulation of the proposed engagement.

`107DA00` uses the session spatial/area mapping. For one target-property branch it maps the target coordinate directly; the alternate route obtains harbour candidates through unresolved `107A4A0`, sorts/selects a candidate and maps its position. The collector's complete geometry is not established by this chapter. Once an admitted area record is found, the method passes that record's object vector at `+18` to **`107D510`**, diagnosed CheckAndAddHarbourObjects.

`107D510(property*, strengthMaskBYTE, vector*, accumulatorFloat*)` visits16-byte weak-object records. For each resolved object it requires runtime Attackable and **`CEF230(attackable, evaluatingParticipantWORD)`**. Eligible objects add `1085D00(mask,object)` to the supplied accumulator. The body does not apply a fresh per-object distance-to-target or gun-line-of-sight test. `CEF230` checks configured AttackableType, runtime flags, another state predicate and participant/diplomacy paths; it is not given the shooter's position or a shooter object. Its state predicate `CEC460` can additionally consult an object-associated virtual/provider. The full semantics of that provider are not closed here.

The subsequent nearby-ship query is separate: this target assessment supplies **radius45** to `107BEE0`. Thus “target strength” may comprise the admitted registered harbour-area objects plus nearby ships, rather than only the target's own point value or weapons currently able to shoot the squad. This can be conservative intended AI valuation. It does not prove that Archibald's towers are in the failing scenario's selected area vector or that a third-party neutral tower passes all relationship gates.

The caller also keeps duplicate-target checks across queued Destroy-shaped tasks before adding another task. The preceding handoff audit owns the command stage; this new aggregate does not establish that the same target is reacquired forever.

## What remains needed to establish report3's cause

The useful inputs are now bounded: own strength pair/mask, admitted enemy objects and buckets, combined opposing pair, selected threshold and target DefenseByAIFactor, area ID/object vector, target-assessment harbour Boolean/float, followed by task/command transitions. A failing trace could distinguish a conservative harbour estimate, a wrong registered object, a bad runtime ratio, an unreachable destination and repeated reacquisition. No such trace was executed here.

Still open are complete harbour collector/grid registration and retirement, the first problematic object contribution, exact task-type names for every threshold branch, command-class removal policies and timestamp/cooldown readers. No global reduction of harbour strength, danger veto, hitpoint clamping or cancellation change is selected. All modifications in this pass are documentation; historical chapters/receipts retain their exact bytes.
