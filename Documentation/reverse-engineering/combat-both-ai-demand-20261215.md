# Both defense AI: original demand/configuration contracts

Read with the [integrated Both AI contract](combat-both-ai-20261215.md). The [machine receipt](../reference/combat-both-ai-20261215.json) pins this maintained chapter and its original evidence packet. Raw local research filenames mentioned below identify ignored task artifacts; they are not required portable links.

Documentation-only support packet, 2026-12-15. All RVAs and offsets below are hexadecimal; explicit counts are decimal. Original Ubisoft EXE SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred base `140000000`. Fresh Binary Ninja read-only view29/item15 exports and independently checked original PE bytes are pinned by `demand-receipt.json`. There was no patch, original-body execution, game/save/MP test or modification of historical maintained chapters.

## The original code already dispatches both demand channels

`1A27650`'s initial collection loop calls `1465760` on each collection entry's `+30` object. Only this original, ordinary front is used: a later protected/warning-marked branch in that function is not promoted as a semantic proof.

`1465760` first snapshots its two FLOATs `+10/+14`, obtains current Region WORD `+C0` and ProgressLevel WORD `+C2`, requires unsigned Region<=7 and Progress<=5, and obtains the associated ConstructionAI asset through `20230E0`. The source's high-protection flag is byte `+90`, bit3. It writes:

    groundPotential = Ground.SecurityFactor[progress]
                      + (highProtection ? Ground.HighProtectIslandSecurityFactor : 1.0f)
                      - 1.0f
    airPotential = Air.SecurityFactor[progress]
                   + (highProtection ? Air.HighProtectIslandSecurityFactor : 1.0f)
                   - 1.0f

The ordered FLOAT instruction sequence is additive. The ToolOne description says “multiplied”; that wording must not replace the original `ADDSS`, `SUBSS` operations. Ground source offsets are `E08+Region*40+Progress*4` and `E20+Region*40`. Air source offsets are `1008+Region*38+Progress*4` and `1020+Region*38`. The air value is zero unless the inspected global feature-ID vector contains DWORD `6182`. This packet preserves that concrete predicate instead of treating extra enum/type registration as sufficient to enable air demand. Invalid Region/progress skips this recomputation and retains the existing values.

At `14658B0..146590D` the original loop invokes `1466220` twice, `R9D=0` then `R9D=1`. R8B is the per-slot inequality/NaN changed predicate relative to the snapshot. `1466220` always evaluates each retained area, uses this family argument for `1466DA0` and `1466810`, and calls `1BA1510(areaState,family)` only when the corresponding potential changed. This is an existing two-channel task producer. A Both implementation does not need a new sum-of-families strategic priority just to make both channels run.

## Exact configuration domains

`218B520` binds ConstructionAI `DefenseStructuresGround` to eight Region rows at `DF0`, stride40; `DefenseStructuresAir` to eight rows at `FF0`, stride38. The complete selected row parsers `2187770` and `2188360` bind:

| Relative row field | Ground XML | Air XML | Native domain |
| --- | --- | --- | --- |
| +00/+08/+10 | HarborDefenses | AirDefenses | vector begin/end/capacity; records are 12 bytes |
| vector record+00 | Building | Building | GUID DWORD |
| vector record+04 | Weight | Weight | FLOAT |
| vector record+08 | MaintenanceFactor | MaintenanceFactor | FLOAT |
| +18..+2C | SecurityFactor/Factor | SecurityFactor/Factor | six ProgressLevel FLOATs |
| +30 | HighProtectIslandSecurityFactor | HighProtectIslandSecurityFactor | FLOAT |
| +34 | RadiusProtectionFactor | RadiusProtectionFactor | FLOAT |
| +38 | MinimumHarborDefense | absent | signed DWORD; Ground only |

The 12-byte configuration record must not be confused with the 8-byte output of `1467400`/`14676F0`: that output is sorted `GUID DWORD, desired-count FLOAT`. `1467DC0`/`1467FE0` separately produce sorted `GUID DWORD, actual-count signed DWORD`. Matching positions do not make those two second DWORDs interchangeable.

For a Both GUID to be considered by each existing demand path, it must be admitted by both configured family candidate domains, retaining each path's ordinary eligibility gates and configured Weight. One GUID entry per family does not authorize creating a second physical object. Avoid duplicate GUID rows within one family: `1467FE0` overwrites the GUID count row but adds the count to its scalar total on every configuration occurrence, so duplicate rows can bias the normalization total.

The record's MaintenanceFactor is separate from candidate Weight and coverage credit. Cache producer `18C9110` consults the configured vectors while scaling its single cached maintenance/cost scalar at full cache-node `+134` (payload-relative `+11C`). Its Ground-first and Air fallback scan must be preserved or explicitly audited by a later implementation. Adding a Both GUID to two config domains is not a reason to run the physical cost/cache producer twice or multiply both maintenance factors.

## Demand weight producer and two independent deficits

The object base protection weight is full cache-node `+170`, payload-relative `+158`. The original `18C9A83..18C9AC0` producer is conditional: for its cached subtype1/2, absent Attacker and present asset Attackable gives `FLOAT(signedDWORD Attackable.MoralePower+48) / 50.0f`; cached main-class0 overrides it with `2.0f`. Getter `200A3E0` uses property key13B; parser `20658B0` independently binds MoralePower to `+48`. These cache predicates are recorded as their actual values, not renamed into unproved universal object categories. The other existing defaults/paths must remain intact.

Membership agent's verified event-add chain reads cache payload `+158`, copies this once into object record base weight `+4C`, then the native record copy yields full tracked-node `+64`. On recomputation, `1BA1510` multiplies this same base weight by the selected global family potential above:

    node.desired[0] = node.baseWeight * groundPotential
    node.desired[1] = node.baseWeight * airPotential

The existing slots are full tracked-node FLOAT `+6C/+70`; coverage is BYTE `+74/+75`. The membership packet closes admission, uniqueness, increment/removal and notification lifetimes. Its original `1BA154E` QWORD-zero store at family stride50 clears **both FLOAT aggregate10C and110**, followed by DWORD108 reset; there is no missing desired-total reset. Recomputing both channels should use that existing reset/rebuild discipline, with independent family radii, and avoid re-adding a physical object twice within one family.

`1466220` uses the selected family's aggregate FLOAT `10C+family*50` and uncovered-count DWORD `108+family*50`: ordered deficit>=2.0f or uncovered-count>3 selects the status13 route; otherwise a nonzero result from `1466DA0` permits status12. Both routes use `1466810` to obtain the one requested GUID. This original distinction and downstream request arbitration remain meaningful for Both.

`1BA17C0` is an asymmetric minimum-defense predicate, not a generic maximum construction cap. For family0 it compares the native set-size **QWORD** at `owner+128` with the sign-extended Ground MinimumHarborDefense DWORD at `E28+Region*40`, returning count>=minimum. For family1 or unsigned family>1 it immediately returns true. This permissive return is not permission to index other family arrays with2/3 and must not be used to replace Ground policy with an invented joint cap.

## Exact actual-count and candidate normalization pipeline

`1467DC0(owner,outVector,retainedAreaID,family,outTotalCount)` resolves that area's defense state. It invokes `1467FE0` on the selected Ground/Air configuration vector. `1467FE0` calls `1B9C8E0(areaState,GUID)` for each 12-byte configured record, stores the returned DWORD in a sorted unique GUID/count vector, and adds each returned DWORD to `outTotalCount`.

`1B9C8E0` obtains the local GUID hash-node payload DWORD `+14`. It separately reads `146CF40(manager,GUID)`. If that global GUID count is positive and the parent collection has entries whose byte `+1B0` is nonzero, its result is:

    localGuidCount + signedIntegerDivision(globalGuidCount, flaggedAreaCount)

Otherwise it returns the local count. `146CF40` is a GUID-hash getter over manager `+98/+A8/+C0`, returning payload DWORD+14 or0. The getter and arithmetic alone do **not** establish whether that global count represents queued, in-construction or another reservation state; its writer/lifecycle must be correlated with the selection agent's actual task/queue owner before giving it a stronger name. A Both implementation must preserve this physical-GUID count/reservation domain across both family evaluations, not invent one physical count per family.

`14676F0` sums admitted configured Weight FLOATs, then writes each desired count as:

    configuredWeight / admittedWeightSum * FLOAT(totalCount)

The selected original branch preserves cached-category and asset-eligibility/build-availability conditions. `1467400` then uses `1481B90` and existing GUID/count lookup to cap available candidates whose desired count is at least their actual count, accumulating removed desired weight. For candidates failing that availability predicate it redistributes the removed desired amount proportional to their configured Weight divided by the recorded unavailable-weight sum. This is existing per-family normalization; candidate weights are neither damage scores nor coverage contributions. No new blend of Ground/Air floats is established by these routines.

## Placement yield remains family-specific

In the selected defense branch of `1A5AF90`, cache BYTE radius13A must be nonzero and family DWORD13C<=1. It reads the selected family's aggregate unmet demand FLOAT10C, sums `min(max(desired-familyWeight - familyCoverage,0),1)` over nodes inside the candidate radius, divides by aggregate unmet demand, and clamps to0..1. The original source includes the near-zero aggregate guard and ordered floating comparisons; the displayed mathematical form is explanatory, not a bit-exact replacement of its NaN handling.

The present code retrieves family13C from the candidate GUID instead of a separate request family. Consequently both demand producers being active does not make the **same Both GUID** receive the correct family-specific placement score. A full extension must preserve the demand family's context through selection/request retry or provide a deliberately scoped contextual projection to this single-family reader. It must not replace13C with bitmask3, reuse one radius for unequal Ground/Air RadiusProtectionFactors, or silently add two normalized scores. Existing request arbitration can choose among independent family requests; once the selected physical object is admitted, both appropriate coverage slots receive credit exactly once.

## Tail after both demand dispatches

The final tail call `14665E0` is a separate configured-GUID request path, not a merge/arbitration of Ground and Air scores. It reads region-cache record `+C` GUID through `18C3590`, checks source flags `+A0 bit0` or `+90 bit0`, and scans areas with state QWORD `+1A8>0` and `1B9C8E0(area,GUID)<1`. It constructs a subtype8 request through `147A840` for the first eligible retained area, then breaks. Both demand implementation must preserve this separate path instead of treating it as proof of family-task deduplication.

## Implementation requirements established by this packet

1. Retain the existing two original family demand dispatches, independent configured ratios/potentials, per-family placement yield and status12/13 distinction.
2. Admit Both into both configured candidate domains and both unique per-family coverage sets while sharing its physical GUID/OID, local/reserved count, actual build action and actual maintenance/cost.
3. Give each channel its own desired weight, coverage, aggregate deficit and protection radius; keep the original BYTE/radius and original family0/1 bounds explicit.
4. Preserve candidate output domains and the existing request arbitration. Carry the requesting family through family-blind GUID cache rereads and retries instead of changing the strategic formula or using a primary-family workaround.
5. Revalidate physical reservation/queue behavior, joint removal/replacement and same-frame repeated requests with the selection/membership packets. This static packet does not certify their game/save/MP behavior.
