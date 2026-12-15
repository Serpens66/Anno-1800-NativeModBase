# Both-family AI membership, identity and lifecycle audit (2026-12-15)

Read with the [integrated Both AI contract](combat-both-ai-20261215.md). The [machine receipt](../reference/combat-both-ai-20261215.json) pins this maintained chapter and its original evidence packet. Raw local research filenames mentioned below identify ignored task artifacts; they are not required portable links.

## Scope and evidence

This supplement concerns the existing two construction-defense families, Ground=0 and Air=1. It is an original-PE static audit of Ubisoft Anno1800.exe Version21.35902.2.34203, SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base `140000000`. RVAs below are hexadecimal. Fresh Binary Ninja Free6.0.10905 exports are paired with original bytes/Capstone5.0.7 decoding; no original native body, game, save or multiplayer test was run. The companion receipt records exact export pagination and original unwind-owner fragments. Decompiled types and inferred argument counts are not native ABI declarations.

## Correction: all three aggregate fields are reset

The earlier combat-enum-ai-routing dossier incorrectly treated FLOAT110 as retained by `1BA1510`. Original `1BA154E` is `4C89ACF10C010000`, a **QWORD** zero store at `owner+family*50+10C`; it clears both FLOAT10C and FLOAT110. `1BA1556` separately clears DWORD108. RSI was computed as family*10, used at scale8. Thus both families' uncovered-object count, deficit and desired-weight sum are rebuilt from zero. Do not retain the earlier inferred desired-weight drift or add a compensating reset for a supposed missing vanilla write. The original bytes, rather than Pseudo C's untyped store, resolve this.

## Concrete state graph and admission boundary

The positive notification route is:

`1492B00 / 6DB18B0 -> 1A283B0 -> 1A40BC0 -> 1A52990 -> component virtual+28 -> 1BA38D0 -> 1B9B0E0`.

`1A283B0` selects a runtime entry by EventWORD2 matching runtimeWORD38. EventBYTE0 means add; BYTE1 means remove; BYTE2 performs a different update in the upstream OID map. `1A40BC0` forwards to `1A52990`. That dispatcher loops six components at owner+A8 through owner+D0, filters the cache record through `1463730` and each component's virtual+20, then invokes virtual+28. It stops at the first successful handler. Cache172 participates in this classifier separately from cacheBYTE4; an AttackType extension cannot assume only the one enum check matters.

The constructor `1A50FA0` installs the sixth component at owner+D0 with vtable51D7AC8; its slot28 at51D7AF0 contains `1BA38D0`. That function:

- rejects a true incoming flag immediately;
- truncates EventFLOATC/10 to signed integer coordinates;
- walks its existing spatial states and chooses the first for which `1B9E420` accepts those coordinates;
- calls `1B9B0E0` once, then returns handled=true.

`1B9B0E0` only adds on EventBYTE0 and removes on BYTE1. Add also needs its retained controller/config pointers and a rotation sufficiently close to a cardinal orientation; another value exits before registration. Defense-set enrollment additionally requires cached radiusBYTE13A>0 and cacheBYTE4!=0. There is **no additional completed-building, hitpoint or blueprint test in this leaf**. Consequently the supported invariant is admission through this exact notification/configuration contract, not an invented "only completed guns" rule.

The incoming flag is passed through `1A283B0`/`1A40BC0`/`1A52990` and is a genuine gate at `1BA38D0`. Two notification sites in `1492B00` explicitly pass false; the shared native body `6DB18B0` forwards its caller flag. Its semantic equivalence to the player's blueprint/under-construction/completed states is **not established by this finite audit**. Neither GUID nor cacheBYTE4 is such a lifecycle flag. Any implementation claiming an exact live blueprint exclusion must join that external flag and the relevant live event producers to an actual state getter first. Do not remove the existing flag gate while adding a second defense family.

## One object transaction; two family memberships

The add transaction already calculates each new object's desired weight and initial coverage for **both** family0 and family1. Original sites `1B9C39F` and `1B9C49B` multiply the per-family global weight by cached FLOAT158 and call `1BA0C20(add=true,family)` for each family. These operations precede the main OID-map insertion at `1B9C508 -> 1BC2BD0`.

The common object state is then copied once through `1B9FF00`, stored once in the main map, and destroyed through its normal temporary destructor. Only afterwards does the defense-specific block `1B9C52C..1B9C568` insert the OID into **one** family set using cached familyDWORD13C and recompute that family. Other side effects include geometry bookkeeping, the separate BYTE4==F set, GUID-count changes and total asset weight/count changes.

Therefore invoking this entire transaction twice for Both is incorrect. Dual support must extend the defense-membership/coverage operation within the one object transaction, while preserving the original single object record, object cost, GUID count and unrelated geometry/set side effects. Duplicate family credit is not a second building or a second payment. The add path's single-family insertion has no local family<=1 guard before address arithmetic, so Family2/3 are not spare active classes.

### Identity and deduplication

The main object map and defense sets hash **all eight bytes of OID64** using FNV-1a constants CBF29CE484222325/100000001B3, select a bucket by mask, and confirm full OID64 equality. Defense-set nodes are18 bytes hex, with OID64 at node10. A collision is not a match. Asset GUID32 is stored in the main node18 and used separately to look up configuration through `18C3330`; same GUID with different OIDs is valid and must remain multiple buildings.

`1BC0F40` returns the existing node with inserted=false if the OID is present; allocation/count increment only happens on a new key. Insertion is idempotent **for the family set itself**. Its caller `1B9C55E` ignores the inserted flag and recomputes unconditionally. `1BC2BD0` likewise keeps an existing main OID record and returns inserted=false; it does not replace the record's GUID/position/payload.

This does not make the **whole add transaction** idempotent: incremental aggregate work happens before main-map deduplication, and later GUID/total/geometry side effects remain. Do not retry an event0 or replay it per family under the assumption that set deduplication protects all state. A changed GUID/position for the same OID also needs a proper replacement transaction; duplicate insertion does not update the retained payload. The exact upstream ghost-to-real OID transition is not proved here and must not be collapsed to GUID equality.

## Retirement and recomputation

Event1 first finds the full OID in the main object map. An absent key exits; repeated removal is a no-op at this boundary. For a present key the route:

1. removes its geometry and decreases the per-GUID count;
2. calls `1BA0C20(add=false,family)` for **each** family0/1 using the retained record (`1B9B593..1B9B5AA`);
3. unlinks and destroys the main node (`1B9B665..1B9B67F`, destructor1BC3230, sized free78);
4. searches **both** defense sets by full OID64; for each found membership it unlinks the18-byte node, decrements owner128+family*50, frees it and calls `1BA1510` for that family (`1B9B694..1B9B826`).

The main record is gone before either family recomputation. Keep this order: a removed dual defender must not still cover itself or other records while aggregates are rebuilt. Each old membership is retired irrespective of the cached primary family. A new implementation which removes only the currently selected family leaves stale coverage in the other set.

`1BA1510(owner,family)` rejects unsigned family>1 and reconstructs:

- ownerDWORD108+50*f = count of positive-weight objects with zero coverage;
- ownerFLOAT10C+50*f = sum of max(desiredWeight-coverage,0);
- ownerFLOAT110+50*f = sum of desiredWeight;
- fullnodeFLOAT6C+4*f = globalFamilyWeight[f] * fullnodeFLOAT64;
- fullnodeBYTE74+f = coverage count for that family.

Fullnode64 originates from cached FLOAT158 in the add transaction. A family recompute first zeroes all aggregate fields, clears that family's coverage byte on all main nodes and regenerates desired weights. It then walks that family's OID set, resolves each OID in the main map, retrieves the defender's configuration using its retained GUID32, and compares squared XY distance to radiusBYTE13A squared. A missing main-map OID is skipped, **not purged from the set**; such a stale key can still affect set-count admission readers. Do not treat skipped coverage as completed retirement.

For every accepted pair `1BA16F5` executes `INC BYTE[node+family+74]`. The initial add path likewise increments an8-bit accumulator at `1B9C463`. Equality is covered; the original COMISS/JA branch also accepts unordered values. No line-of-sight, terrain or projectile test exists in this spatial coverage loop. Normal finite coordinates and valid radii are therefore an input precondition for sensible AI coverage, not something enforced here.

Coverage wraps modulo256. At256 overlapping distinct defenders it becomes0, which can mark a positive-weight object uncovered and increase the deficit again. Recomputing does not repair this width limit. Maintaining the vanilla BYTE model requires an explicit bounded-overlap acceptance constraint; removing that constraint requires a coherent widened or separate authoritative coverage carrier and all increment/copy/read/helper consumers, not a local saturating INC patch (saturation has distinct removal/rebuild semantics).

`1BA0C20` is a five-byte jump to6FAF950. The real body takes RCX owner, RDX record payload, R8B add/remove and R9D family; family is still0/1. With normalized bool0/1 its sign is2*bool-1. It reads payloadFLOAT54+4*f and BYTE5C+f; these are fullnode6C/70 and74/75 after the node18 header. `1B9FF00` copies both weights as QWORD54 and both coverage bytes as WORD5C, so a local calculation must not inadvertently truncate one family when passing through this copy. The helper also has configuration/notification side effects; replacing it with only the three arithmetic formulas is not an ABI-preserving substitute.

## Dual radius and inactive-state contract

Both families need independently resolvable radius values. Merely inserting one OID in two sets while leaving every coverage reader on the same legacy13A radius gives incorrect Ground/Air coverage when their regional factors differ. Both the initial add coverage loop and the full recompute loop need the radius for the **evaluated family**, and enrollment must depend on that family's active positive radius.

Zero cannot be treated as an inactive set membership while leaving the OID in the set: recomputation has no positive-radius check after resolution, so a zero radius still covers an object at coincident coordinates. Membership changes, inactive transitions, GUID changes and configuration rebuilds must remove obsolete memberships before rebuilding affected families. The existing helper guards and set address arithmetic remain strictly0/1; raw family2/3 is not a valid dual-state carrier.

The GUID configuration cache is a different lifetime from the spatial state: `18C3330` returns node+18, or the shared default641AC68 initialized by1463580. `18C42B0` destroys/reset the GUID map and calls18C9110 to populate fresh projections. A sidecar holding raw cache-record pointers must therefore survive neither rebuild nor retirement without its own ownership protocol. Changing a cache radius alone does not replay object notifications or rewrite already copied GUI records, and it does not reclassify existing defense-set memberships automatically.

The fresh record-copy route1BB3200 copies the cached record with1489510 and marks validityBYTE1C8;1BB2D90 destroys/invalidate that record on archive read rather than directly serializing the projected defense fields. The existing record ctor/copy/dtor and GUI ownership sizes are separate contracts. A second-radius carrier inside or outside the record needs explicit default initialization, copy, invalidation and rebuilding. Potential byte13B padding is **not** populated by the existing positive13A/family projection; root's separate full-width/overlap audit must determine whether it can be used without growing the record. This packet does not certify padding availability.

Native spatial-state construction is also explicit:1BA2C70 allocates one200-byte child per configured area and initializes it through1B98700/1B9AB60.1BA2E70 destroys both50-byte family states and the main OID map before freeing the child. These positive constructor/destructor edges establish ownership; they do not prove every live reload/archival path rehydrates all buildings through event0. A new carrier must be valid in fresh, rebuilt and copied/default states before any score/admission reader observes it.

## Implementation acceptance obligations derived from the audit

An implementation of dual membership should demonstrate these contracts in addition to the demand/selection requirements documented separately:

- One admitted object notification yields one main OID entry, one GUID/asset-cost transaction and membership in each active existing family, at most once per family.
- Initial add and full recomputation agree for each family's own radius/desired weight/coverage. A second recompute with unchanged inputs leaves the same state, including desired-weight sum110.
- Removing one Both object decreases both memberships and reconstructs remaining coverage; a repeated removal is harmless. Same-GUID different OIDs remain independent.
- A same-OID GUID/position change, replacement OID and pending/real transition retire the correct old record before publishing new memberships; ordinary insertion dedup is not an update operation.
- Ground-only, Air-only, Both, and inactive0-radius configurations preserve legacy unrelated sets/counts/geometry and caller admission flags. Out-of-range family IDs never reach50-stride address arithmetic.
- Cache/default/rebuild/copy/archive invalidation does not leave a stale or uninitialized second radius, membership, pointer or copied GUI value.
- Coverage remains within the documented8-bit limit, or the implementation deliberately migrates all coverage widths and consumers. Unordered/nonfinite spatial inputs do not become an accidental new supported behavior.

These are source-derived obligations, not executed acceptance results. The unresolved semantic mapping of the external admission flag and the exact live ghost/blueprint producer transitions remains explicitly outside the positive closure of this packet.
