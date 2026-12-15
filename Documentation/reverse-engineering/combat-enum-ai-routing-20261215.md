# Additional combat types: AI role groups and defense state

Read with the [functional routing contract](combat-enum-functional-routing-20261215.md) and the [earlier storage/vocabulary specification](combat-enum-extension-20261215.md). The [machine receipt](../reference/combat-enum-functional-routing-20261215.json) pins this maintained chapter and its exact original-code/source packet. This additive chapter preserves the earlier dated dossiers and does not implement a mod.

Static exact-Ubisoft findings, 2026-12-15. Anno1800.exe SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base140000000. RVAs, offsets and sizes are hexadecimal; stated counts and ordinary enum ordinals are decimal. This support packet deepens the AI side of combat enum extension for AttackType6..10. It does not implement a mod, native hook or new game mechanic. The root owns the final maintained chapter and integration.

## Four different classifications must remain independent

1. **Exact AttackType identity**: the configured BasicAttackType WORD10, or an explicitly resolved native override. Registered Mod identities must remain distinct.
2. **Collection role**: the seven-bit selector consumed by107E200 chooses different object collectors. Its Flak subset currently means the exact old source identity4; its ALL collection passes WORDFFFF. Those flags are not AttackType bits.
3. **Construction defense class**: a derived Building record has one DWORD family0/1 and a BYTE radius. These are indices into existing Ground/Air AI state, not the source enum ordinal.
4. **Airship data classification**: DDD710 resolves an asset GUID and requires Air path-planning plus a positive PerkAirship expedition attribute. It does not read BasicAttackType.

The new-type manifest must supply the intended existing role memberships separately. Assigning a new enum name and CanAttack row does not populate these roles automatically. Nor should a Mod identity be replaced everywhere by a vanilla alias: exact equality, source-mode identity and role membership are different operations.

## Exact filtering and the ALL sentinel

1078540 has RCX=MilitaryAI runtime property, RDX=output accumulator/set, R8=selection context, R9W=AttackType restriction. It resolves a participant-selection list through10783F0 and each participant's Profile2DB collection of18-byte weak-object records. Candidate objects require runtime Attacker13C and107BBE0 eligibility. That helper requires runtime Attackable13B, CEF230 against the evaluating participant and, when context BYTE+C is set, squared XY distance within context FLOAT8 squared. It does not perform an AttackType comparison itself.

After those common gates, original1078923 compares the retained restriction R15W to5, with unsignedJA1078928. Restrictions above5 immediately enter insertion;0..5 resolve the candidate's configured BasicAttackType and require equality. New normal restrictions6..10 would therefore act as ALL in unmodified Vanilla. The candidate itself is not bounded to0..5 in the ALL branch; a configured new Mod identity can enter the generic ALL collection once earlier parser/owner requirements are implemented.

Only two whole-EXEC direct calls target1078540 in the retained original frontier. Both are in107E200:

|107E200 selector|Restriction producer|Resulting native intention|
|---|---|---|
|numeric2, bit index1|107E2B2 loads R9D=FFFFFFFF before call107E2C1|WORDFFFF is the actual ALL request.|
|numeric4, bit index2|107E2E5 loads R9D=4 before call107E2F5|Specific existing Flak4 subset.|

Required functional extension: registered identities0..A hexadecimal, including the five new decimal identities6..10, must use exact matching; FFFF must retain ALL meaning. Existing other out-of-range values6..FFFE had ALL behavior, but the inspected callers only intentionally supplyFFFF or4. Preserve that distinction when choosing an invalid-input policy. A strict new public API may reject unregistered restrictions, but that is an explicit new API contract, not proof that Vanilla rejects them.

The Flak-role request needs additional work beyond changing the threshold from5 to10. An exact identity4 request still omits new Mod air-defense types. Keep an exact-identity operation and a separate role-membership operation. One implementation can route the107E200 numeric4 branch through a native collection using a registered Flak-role predicate; another can collect the existing eligible ALL set and filter by that role. The shared eligibility/spatial/participant contracts must remain in force. Do not silently turn every exact identity request4 into an unrelated general role unless its callers and exposed interface are deliberately restricted to that meaning.

73A5B0 is the shared unique insertion used here. It hashes/searches the candidate key through23F300/2438A0, inserts a20-byte node only when absent, and returns an insertion flag; the repeated/rehash comparison reconstructs the full key from DWORD/WORD parts.107E200 shares this accumulator among all selected collectors, converts it to the final result via10B31C0 and frees the temporary nodes. Preserve that native uniqueness behavior if a role collector unions several identities: selecting ALL and Flak must not double-count the same object. This is a key-level contract, not deduplication by asset GUID or enum type.

## Existing collection selector is not an eleven-element type mask

107E200 dispatches these exact numeric flags:

|Numeric flag|Concrete function/contract|
|---|---|
|1|1078A60: participant Profile collection, candidates without runtime Attacker13C, then107BBE0 eligibility.|
|2|1078540 withFFFF, existing eligible attacker collection.|
|4|1078540 with4, existing exact Flak identity subset.|
|8|1078EC0: property predicates LoadingPier121 and Attacker13C plus existing owner/area filters.|
|10|1079910: property predicates Building114 and Attacker13C plus existing owner/area filters.|
|20/40|107AF80 with separate final Boolean0/1; its selected predicate construction uses Building114 and Attackable13B.|

The flag numbers in this table are hexadecimal; the seven selected bit positions are0..6. These collectors are component/collection roles, not seven values of AttackType or AttackableType. Complete selected exports and original spans are retained, but protected/Guided sections of1079910 and107AF80 are not promoted to complete semantic CFG proof. The positive component construction, selector dispatch and direct type-filter contracts above do not depend on interpreting their bogus indirect switch targets.

The three indexed callers of107E200 are106E890,1073FB0 and1082040. The first takes maskDWORD from caller-supplied selection rows;1073FB0 obtains MilitaryAI configuration20233E0 and iterates30-byte rows at property+A0/A8, passing rowDWORD0 as the selector;1082040 explicitly supplies20. Thus expanding the source vocabulary does not add another selection bit or change the30-byte strategy-row stride. The root can retain or extend existing collection-role flags independently of exact type registration.

## Defense-class producer: one family and a compact radius

18C9110 produces GUID-keyed records in a native map. The original map node payload begins at+18. It returns/reuses a node based on asset GUID; the supplied source/configuration paths and explicit recursive/module branches remain distinct. The relevant Attacker block has the asset getter200A4E0 at18C995D. Original18C996E reads the configured BasicAttackType as signed WORD10. Subtract3 and compare1 select family1 only for old Type4; Type3 and all other source values produce family0. It is not a maxType/count gate.

For each allowed Region, the producer tests the Building-associated Region mask at node184. The first admitted Region supplies a float factor: Ground configuration+E24+Region*40 for family0; Air+1024+Region*38 for family1. If no Region bit is selected, the retained fallback factor is approximately0.35f. It multiplies that factor by the asset Attacker AttackRange FLOAT20.

The exact output writes are important:

|Original site|Node field|Payload-relative field|Actual operation|
|---|---|---|---|
|18C99F6|DWORD154|DWORD13C|Store selected defense family0/1.|
|18C99FD|WORD130|WORD118|Store auxiliary value1; this field has other count/selection consumers and is not an AttackType.|
|18C9A05/18C9A09|BYTE152|BYTE13A|CVTTSS2SI to EAX, then store AL only. This is not a FLOAT field.|

1463580 initializes payload13A to0 and13C to2. The normal active Attacker branch replaces them with a compact nonzero radius and family0/1.1489510 explicitly copies BYTE13A and DWORD13C along with the other record fields. The same record is also copied into lazy AI/UI cache owners, as documented by the prior Building cache dossier; it is not an enum-bearing serialized type row.

New role policy must project a custom defense type to an existing class0/1 before this record is built. Assigning the actual AttackType ordinal6..10 to DWORD13C would corrupt a later family-indexed operation. Do not use2 as a new “Both” class: constructor default2 has radius0 and does not establish a supported active third defense family. Some downstream methods explicitly index using family after only unrelated guards.

A dual-target weapon can retain one declared primary construction-defense family while its firing/search policies admit both target families. Truly crediting it simultaneously to both construction-defense groups requires another derived-state/consumer design; removing an automatic-search predicate alone does not provide that. This is a representation boundary of the existing logic, not evidence that the actual weapon cannot fire at both categories.

The compact radius has another existing limit. Floating multiplication is converted to signed integer with truncation, then narrowed to8 bits with no clamp in this block. A high custom range/factor can wrap or become0 even though the actual weapon range is nonzero. A coherent extension should either stay within the existing representable intended radius or separately audit a wider derived record plus all consumers. This is an existing numeric contract, not a new enum-count requirement.

## Positively joined defense consumers

18C3330(runtimeConstructionAI, assetGUID32) finds a GUID-keyed node in the map at owner+48 and returns node+18, or global default641AC68 initialized through1463580. Its164 direct sites across126 canonical owners were retained as a finite frontier. A conservative linear alias scan found the following positive role/radius readers; the scan is discovery only and does not prove that no branch-restored alias exists elsewhere.

|Reader|Actual dependency|
|---|---|
|1466220,147B9C0|Load payloadDWORD13C and pass it to1BA17C0; explicit class2 handling remains separate.|
|1A5AF90|Read BYTE13A as admission, then signed DWORD13C; for family0/1 reads existing AI state at10C+family*50 and compares a float.|
|1BA00A0|Requires BYTE13A>0, reads family13C, consults existing per-family storage using50-byte scaling and may choose a related replacement/retained object. Preserve its asymmetrical threshold/control flow.|
|1BB8E50|Requires positive BYTE13A, passes family13C to1466DA0 in its selected path and retains its GUID32/0 output.|
|1B9B0E0,1B9E4E0,1BA1510|Read or test the same BYTE13A as a radius/enable input for their spatial/building behavior.|
|145EB80,14641B0,147C0C0,1492B00,1496880,1A52C30|Read auxiliary WORD118; it is not a source enum ID and must remain consistent with the record.|

1BA17C0(owner,familyDWORD) is an especially useful policy boundary. Its original body returns true immediately for family1 and values above1. Only family0 reads the current Region's Ground row DWORD at ConstructionAI+E28+Region*40 and compares that threshold against an existing per-family count at owner+128+family*50. This is an asymmetric Ground-only maximum/count policy, not a new enum validity check. Its permissive return for2 or larger does not make those values safe indices in every caller.

## Explicit change surface for simultaneous dual AI credit

A future implementation that wants a source counted in both existing defense classes must carry class membership and a radius for each admitted class. This is a new derived representation; it must not overwrite the old single DWORD family with2 or3. Keeping an explicitly declared primary class is another supported policy, but it does not promise simultaneous defense coverage. The following concrete surface separates the work from a generic recommendation to “update AI”:

|Function/surface|Existing state/read/output that a dual representation must preserve or extend|
|---|---|
|18C9110 producer|Derive Ground and Air radii from their respective configuration factors and AttackRange, populate the chosen class set, retain old primary fields only under an explicit compatibility policy. The two factors can differ; one shared maximum radius is not automatically equivalent.|
|1463580,1489510,18C3330|Construct, deep-copy and default-return the expanded record or separately owned state. Existing inactive default2/radius0 must remain distinguishable from active dual membership.|
|1B9B0E0 add branch|For an admitted object with positive radius and the selected property-kind byte, it uses the one cached family to insert the full OID into the native set at owner+118+family*50 via1BC0F40, then calls1BA1510. Dual credit must insert into each selected existing family set without duplicating an OID within a family.|
|1B9B0E0 remove branch|Already loops both family indices0/1, searches each set for the object key, unlinks a found18-byte node, decrements its set count at owner+128+family*50 and calls1BA1510 for that family. Preserve this removal path; do not remove only a newly chosen primary class. This is a real retirement edge, not inferred from insertion.|
|1BA1510(owner,family)|Rejects family>1, resets the selected class's aggregate score/count, clears object BYTE74+family, initializes per-object FLOAT6C+4*family from existing weighting data, iterates that class's defense OID set, obtains each defense's cached radius and increments coverage bytes for spatially covered objects. It then invokes1BA0C20 for each retained object with the selected family. A dual record must supply that family's radius and be represented in both existing sets; the0/1 loop/domain itself does not become an11-type loop.|
|1A5AF90 scoring branch|Requires positive radius, validates family<=1, reads aggregate FLOAT10C+family*50, and over objects within radius compares desired weight FLOAT6C+4*family against coverage BYTE74+family. It accumulates/clamps a float deficit score and normalizes by that family's metric. Dual scoring needs a declared combination of the two existing deficits; storing bitmask3 as the index is invalid.|
|1B9B0E0 coverage branch|For another object's retained defense-set membership, obtains its cached radius, compares squared XY distance to radius squared and increments a local count. Use the radius for the evaluated class, not whichever primary class was most recently cached.|
|1BA00A0|Uses active radius and one family to select the corresponding set, examines same-GUID objects and their distance from a retained center, and can call1492B00 through an existing object-resolution path. Its family-specific thresholds and selection must be evaluated for the intended role; an arbitrary third family is not admitted by this contract.|
|1466220|Optionally calls1BA1510, obtains1466DA0's output for the retained owner/class context, then uses class-specific10C/108 state and operation-status values12/13. It also checks the candidate's cached family via1BA17C0 before admission. A multi-class implementation needs a deliberate per-class success/selection combination.|
|147B9C0|Returns reason code3C when the candidate's family is not2 and1BA17C0 rejects it, before other reason-code policy. Apply the relevant class policy deliberately; current Ground cap and Air permissive behavior are not symmetric.|
|1B9E4E0|Positive cached radius selects placement operation-kind9; otherwise separate property flags select7/8/D. Extend the active-defense test coherently while preserving those independent placement-kind values.|
|1BB8E50|Positive radius enables the selected1466DA0 query with the cached family and stores its returned GUID32/0 at this owner+230. A dual policy must combine/store results deliberately, not pass a family bitmask to that single-class parameter.|

The legacy WORD118 readers remain separate cost/count/selection surfaces; replacing the family field is not permission to change that WORD or its callers. These are all positively joined role/radius users in the retained direct getter frontier, plus1B9B0E0's passed-record writes/retirement and the directly connected recalculation layer. The linear frontier is not a global alias proof.

New dual metadata also needs coherent heap-node/default storage, constructor/destructor, complete record copy and the lazy AI/UI cached-record owners described by the earlier Building/Region-mask lifetime dossier. The base UI archive invalidates/rebuilds that cache on its inspected read route; it is not evidence that a new side table or extra raw bytes are automatically serialized or cleared. Follow actual parent-record incarnation, copy and invalidation, including the double-record UI variant, and keep any new state under explicit native ownership. No unknown global/GUI alias or automatic archive format is asserted here.

## Closed recalculation and selected-GUID output chain

The late continuation closes the selected defense-set recalculation rather than stopping at an opaque call. Original1BA0C20 consists of the admitted five-byte direct JMP `E9 2B ED 40 05` to6FAF950. The function query for1BA0C20 failed because the gateway did not expose a function at that thunk; its failed JSON is excluded. No adjacent junk bytes are treated as the thunk's body. The complete47-line current BN body at6FAF950 is paired with original bytes, including all chained unwind fragments.

The real ABI is RCX=defense-state owner, RDX=copied object record, R8B=add/remove input, R9D=family. The original unsigned guard admits only family0/1. It converts `2*zeroExtend(R8B)-1` to FLOAT, so callers must retain their Boolean0/1 add/remove contract. The original writes, not BN's inferred pointer widths, establish:

|Original site|Input/state|Exact accumulation|
|---|---|---|
|6FAF982..6FAF993|record FLOAT54+4*family|FLOAT owner110+50*family += sign * input weight.|
|6FAF99D..6FAF9C7|same weight and BYTE record5C+family|FLOAT owner10C+50*family += sign * max(weight-float(coverage),0).|
|6FAF9D1..6FAF9F0|strict ordered positive weight and zero coverage|DWORD owner108+50*family += sign; otherwise this count update is skipped.|

1BA1510 first copies each full node's payload at+18 to its temporary record through1B9FF00, then invokes this helper with addBool1. Original1B9FF00 copies the input QWORD54 into the output QWORD54 and input WORD5C into the output WORD5C. Thus both family weights and both coverage bytes survive this temporary-copy boundary: record54/58 correspond to full-node6C/70, and record5C/5D to full-node74/75. Its independent small-vector copies and destruction remain part of the existing temporary lifetime. A dual implementation can preserve the two existing weights/bytes rather than inventing an eleventh family index. The selected1BA1510 body explicitly clears selected108/10C state; do not infer an additional reset of110 from that body.

When the count-changing branch executes,6FAF950 follows the existing runtime owner path through1450130 and18C3590, enumerates DWORD records at returned-owner388 (inline capacity15, otherwise heap pointer) and calls1482930 with RCX=retained owner90, EDX=WORD[retained runtime+38], R8D=record value. The original body also contains a WORD-AND against original address6FAF42B. Its intent is not named here, and the decompiler's extra register argument is not promoted into a clean public API. Preserve the existing callable/helper semantics rather than treating the three arithmetic writes as a certified complete replacement body. These are native original-code observations, not live event semantics.

1466DA0 is the concrete single-result continuation used by1466220 and1BB8E50. RDX is a caller-provided DWORD output, R9D the existing family selector; R8D is a caller-supplied retained ID and is not labeled as an AttackType. The inspected1466220 call passes its rowDWORD and1BB8E50 passes owner278, each rejectingFFFFFFFF first. The selected body obtains an existing sorted GUID/count vector through1467DC0 and the chosen-family candidate vector through1467400. The latter's previously joined configuration path uses the source owner's Region WORD+C0 with Ground `DF0+Region*40` for family0 or Air `FF0+Region*38` for family1. Neither vector's row index becomes a new AttackType ordinal.

Each candidate has an8-byte GUID32/FLOAT row. It looks up or inserts the GUID into the count vector, converts that row's signed DWORD at+4 to FLOAT, and subtracts the candidate FLOAT. It keeps the GUID with the largest strictly positive difference. A separate flag is set if any absolute difference is at least the retained FLOAT threshold represented by3F7FFFEF (approximately0.999999). Empty candidates or an unset flag yield output0; otherwise it writes the retained selected GUID (which can still be0 if no positive difference won). The original14672F4..1467343 instructions independently establish the conversion, subtraction, threshold, strictly-positive maximum and DWORD store. The return is the output pointer, not a Boolean or defense-class mask.

1BB8E50 stores that output DWORD at owner230. A dual implementation must therefore decide how to combine two class-specific candidate choices, costs and resulting action state. Passing3 as a family bitmask does not return both GUIDs and does not provide both-class success semantics. The corresponding1466220 status12/13 decisions, per-class aggregate tests and later candidate-family admission need the same explicit combination policy. This is a closed transport/state/output boundary and a concrete design obligation, rather than an unresolved function placeholder.

## Cache creation, rebuilding and extension timing

18C2BF0 resolves the active ConstructionAI asset/configuration through203F100 and20230E0, writes runtime+360, updates other configuration-derived state and calls18C42B0. The latter clears the GUID-record map through18EF920, resets its sentinel/size and rebuilds the eligible configured/buildable asset records. Its direct call to18C9110 is18C4784; recursive18C9110 branches can create additional records. Existing runtime8-Region children and their initialization continue separately.

18C2BF0 has five retained indexed direct callers, including the runtime creation paths. This establishes concrete reinitialization entry/call relationships, not a periodic tick or guaranteed live asset-reload event. The derived defense class/radius are read later from the GUID cache; changing a type-role map after construction without rebuilding leaves old projected state. Install immutable role policies before the first18C42B0/18C9110 build. Hot activation or live policy reload requires explicit rebuild plus dependent cache invalidation; no already-safe live refresh API is asserted here.

No additional record capacity is required merely for five new identities if each new asset uses a supported existing role and the map remains GUID-keyed. Reuse/copy/default semantics still matter, and a type-policy change can alter many cached records whose GUIDs did not change. The earlier finite cache/clone/normal/EH geometry contracts remain authoritative rather than being replaced by another fixed Type array.

## Airship classification and military-point inputs

DDD710 takes an asset GUID32 in ECX and returns BooleanAL. Its fully decoded original body first resolves the asset, then Walking through200D7E0 (selector16F), requires WORD30==3, requires Standard through1FF6C00, and obtains ExpeditionAttribute through2020DE0 (selector2A5). It walks8-byte records at property18/20 and succeeds only when WORD0==18 hexadecimal (24 decimal) and AmountFLOAT4 is ordered strictly greater than0.

The names and field joins are independently closed. Walking XML parser2123390 reads PathPlannerLayer and stores its Choice at+30 using compiled table52C1960; ordinal3 is Air. ExpeditionAttribute vtable52D73F0+8 dispatches21F90F0, whose ExpeditionAttributes vector uses8-byte elements and row parser21F8CE0. That row parser resolves Attribute through the25-name compiled table52CF2D0, writes WORD0 and reads Amount at4. Native ordinal24 is PerkAirship. These current native name arrays agree with the supplied datasets, independently of printed ID assumptions.

DDD710 therefore does not ask whether BasicAttackType is HunterAirship/BombardierAirship/Flak or a Mod type. The current ship-threat/flee bucket code described in the existing strength dossier evaluates this predicate, forms result+1 and compares it with its own separate two-bit capability mask. A custom actual airship should retain coherent Walking/PerkAirship data if it is intended to keep that classification; a ground Flak ship should not be turned into an air-moving asset merely because it attacks air targets.

1085D00(maskBYTE,object) independently resolves asset CommandQueue141 and Attackable13B. Mask1 uses MilitaryShipPoints FLOAT20 plus MilitaryDefensePoints FLOAT34; mask2 uses MilitaryAirShipPoints FLOAT24 plus MilitaryAirDefensePoints FLOAT38. With runtime Attackable it multiplies by0.4+0.6*(signedWORD3E/signedWORD40); without one it returns the base. New Type identities do not automatically add points or alter that normalization. Preserve ordinary asset data and choose deliberate Ground/Air point contributions rather than inferring them from CanAttack masks.

## Concrete functional implementation obligations

- Preserve distinct registered type identities and the shared enum/parser/owner/CanAttack requirements from the prior specification.
- Revise the exact restriction domain so new normal identities remain equality filters, and retainFFFF ALL.
- Give custom Flak/air-defense roles deliberate membership in the existing numeric4 collection; do not rely on the expanded equality domain to include them in old4.
- Project every active defense asset into a supported existing cache class0/1, preserve the BYTE radius and auxiliary WORD, and rebuild before readers observe the new policy.
- Keep the candidate-search family, danger-layer mapping, construction-defense class, physical movement/PerkAirship classifier and military-point data independently consistent. A both-targeting source needs a declared primary AI defense policy or an additional dual-derived-state design.
- Retain other property, participant, Region, collector-mask and strategy-row domains. A change to AttackType does not grow the two defense families, the seven collector flags, a30-byte strategy row or a169-participant mask.

Required later implementation acceptance: each old/new exact filter,FFFF ALL, invalid restrictions under the selected policy, Flak-role subset versus exact identity, overlapping selector deduplication, eligible/ineligible/distant candidates, Ground/Air/Both-primary cache policies, cache rebuild/copy/default paths, radius boundary/truncation, physical airship versus ground anti-air asset data, military points, AI selection and save/reload/peer consistency. No such modified-game test was performed here.

## Evidence and limits

The receipt pairs all complete selected read-only Binary Ninja pages with fresh original-byte ranges, exact instruction witnesses, source hashes and compiled-name tables. The late lazy-IL pagination changes in1073FB0 and1A5AF90 were resolved by exporting both pages together; the checker requires a single total and exact coverage. Original instructions override inferred widths, particularly the BYTE radius write and returned BooleanAL.

The independent1BA3980 GUID lookup is outside the original unwind directory. Its selected31-line current BN body is paired with an original44-instruction reachable leaf CFG, entry1BA3980 through the final RET at1BA3A13, with no unresolved branch or decode issue. That leaf returns nodeQWORD18 or0 after a GUID32 FNV lookup; it is not used to invent a defense-family or event interpretation.

The164-call cache frontier/linear alias model and selected direct-call index are finite evidence, not a mathematical whole-program alias proof. Protected/Guided parts of collector wrappers are explicitly not used as full CFG proof. Existing published chapters/receipts were not edited. There was no reanalysis, annotation, DB save, game/native-body execution, mod/host change, installation or live acceptance. View25 and the late continuation view27 are owned and closed by the root; no calls are made after the child's final BN-done notice.
