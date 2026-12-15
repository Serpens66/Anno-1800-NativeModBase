# AttackableType: assignment, consumers, danger projection and persistence

This is the target-category part of the [combat enum extension specification](combat-enum-extension-20261215.md). The concrete target is five new names, illustratively Mod1..Mod5 at native ordinals 5..9, making N_Target=10. Name/ID registration and the shared MilitaryFeature layout must also follow the [owner specification](combat-enum-owner-layouts-20261215.md). Adding target roles does not automatically give them the specialized behavior of an existing Ship, HarbourBuilding or Seamine role.

Evidence is static, original Ubisoft Anno1800.exe 21.35902.2.34203, SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred image base `0x140000000`. Addresses and field offsets below are hexadecimal RVAs; category counts and stated ordinals are decimal. The [machine receipt](../reference/combat-attackable-extension-20261215.json) pins complete selected Binary Ninja exports, independent original-byte ranges, direct-reference frontiers and exclusions. No enum implementation, original-body execution, game, save or multiplayer test was performed.

## The native field and the owner that actually stores it

The compiled target names at `52BB7E0` correspond to Ship=0, Airship=1, HarbourBuilding=2, IslandBuilding=3 and Seamine=4. Seamine's dataset ID is 5, so dataset ID is already demonstrably different from native ordinal/mask bit. New names must acquire distinct native values and stable authoring/serialization mappings; another XML spelling for an existing value is not this extension.

| Contract | Positive native evidence |
| --- | --- |
| Typed asset property | Selector `13B`, name Attackable; getter `200A3E0` resolves that typed property. |
| Allocation/constructor | Factory case `1FEA936` allocates `B8` bytes, calls `20650E0` and installs vtable `52A5930`. The constructor initializes base/parent reference and vector headers at `58` and `80`; it does **not** initialize Type at `10`. |
| Actual enum storage | AttackableType is a **WORD at asset property+10**. It is not the runtime Attackable object+10 field. |
| Reset/default/inherit | `2065190` asks `20666D0` for an inherited property. Without one it stores WORD `FFFF`; with one it copies the source WORD at `10`. The wrapper follows the retained asset/base references at `+8`, `+40` and a second `+40`, and returns an existing typed Attackable property. |
| XML input | `20658B0` first calls property virtual+18, here reset `2065190`, then reads AttackableType. Its independent name loop uses `52BB7E0` and count 5. Literal `[NONE]` writes `FFFF`; an unmatched token retains the value copied by reset. A new string is therefore not admission of native ordinal 5. |
| Clone | `2066750` allocates another `B8` bytes, copies Type at WORD width, copies scalar fields and deep-copies the two owned vectors. |
| Delete | `2065130` destroys vector headers `80` and `58`, restores the base vtable and conditionally sized-frees `B8`. |
| Alternative property slot | Vtable+10 is `4EE00`, whose body is `ret imm16=0`; it does not encode or copy Type. This is a local slot observation, not an assertion that all asset caches are absent. |

For ordinals 5..9, this WORD field, asset owner size, member offsets and vector lifetimes need no widening. Do update its name parser and every relevant registered-name/ID path. Do not initialize a larger field over MaximumHitPoints at `14`, and do not infer an effective gameplay default solely from the constructor: the actual sequence is construction, reset/inheritance, then authored input. Source/template defaults remain part of the shared data audit.

The inherited reset and clone are existing WORD copies, not five-entry arrays. No extra scalar Type slot or new mask destructor belongs in this owner simply because the vocabulary becomes larger. Its existing string/vector constructor-failure cleanup remains relevant, but those member addresses do not move in this target profile.

## Runtime resolution and general eligibility

`CEF330(runtimeAttackable*) -> uint32` follows runtime+8 to its object, object+18 to its asset and calls `200A3E0`. Success uses **MOVZX EAX,WORD[property+10]**. Missing asset/property returns EAX=`FFFFFFFF`. A stored WORD `FFFF` instead zero-extends to `0000FFFF`; the consumer must use its actual width and invalid-value checks rather than inventing one universal return encoding. The exact direct caller is the shared CanAttack predicate `13B14C0`; its target bound `<=4` must be changed with registration and masks. That predicate and its operation modes are specified by the shared combat chapters.

`CEF230(runtimeAttackable*, evaluatingParticipantWORD) -> AL bool` supplies general eligibility to military/strength collection. It requires an object, asset and typed property, rejects **only TypeWORD==FFFF**, then rejects runtime flag bit `4` and positive `CEC460` state. It has no target-type `<=4` admission bound. `CEC460` checks runtime flag bit `8` or an associated provider reached through runtime virtual+B0 and `B12B90`; it is not an AttackableType lookup.

After those state gates, `CEF230` resolves the object's owner through `C19BB0(object,1)`. A runtime Attacker+39 branch can use `E2D6C0(evaluatingParticipant,owner)`; otherwise it obtains the evaluating participant record through `E2E580` and tailcalls `E2D650(record,owner)`. These are existing participant/diplomacy decisions, not a new target-type table. Extending AttackableType does not require extending ParticipantID or changing these unrelated bounds.

Another real consumer, `92EF40`, aggregates runtime hitpoint values by participant and likewise requires only a non-FFFF asset Type. Its other WORD+10 accesses are participant map keys, not Type aliases. For the new ordinary target values, these two selected eligibility paths already preserve a valid non-FFFF category; the separate CanAttack and danger readers remain independent gates.

## RespectedDangerLayer is an independent target bound

`13B1E90(out4Bytes*, targetObject*) -> out4Bytes*` resolves asset 140999 (`226C7`), MilitaryFeature through `20110E0`, runtime Attackable `13B`, then the target's asset Type. Its original instructions are:

    13B1F09  movsx rax, word [assetAttackable+10]
    13B1F0E  cmp ax, 4
    13B1F12  ja failure
    13B1F14  movsx edi, word [militaryFeature+rax*2+64]

The second lookup is the old RespectedDangerLayer array. Its base `64` moves when the preceding CanAttackTable and InfluencedDangerLayer arrays grow. A successful new Type parser and CanAttack mask are insufficient if this independent reader still rejects Type 5 or uses the old base.

The selected layer WORD must be unsigned `<=1`, and the target's owner ParticipantID must be unsigned `<=168`. The output is a projection into an existing danger key: **BYTE+0=2 for layer 0, or 3 for layer 1; WORD+2=owner participant**. Failure copies a complete zero DWORD from original `516AA58`. The category ordinal itself is not copied into that key. Adding target categories does not by itself add new danger layers or a new key dimension: supply one valid existing RespectedDangerLayer choice for each new target category.

There is a separate signed-index boundary: the Type load sign-extends into RAX before scaled indexing. With that load unchanged, the highest admitted ordinal must stay `<=32767`, hence N_Target `<=32768` for a contiguous domain. Permitting an unsigned WORD above that boundary while retaining the signed RAX index can address before the array. This is a **necessary local condition only**, not a safe global category maximum. The five-value target profile and a coordinated single-DWORD domain up to 32 entries stay below it.

Nineteen direct caller sites are recorded with original instruction windows. Most copy the output DWORD into movement-input data before `D246B0`. A complete positive example is `18B53F0`: original `18B568D` calls the resolver and `18B5694` stores its returned DWORD at a request field `48` bytes after the passed input base. `D246B0` obtains the object's existing Walking property `16F`, builds request context and passes that input to `13B7E10`, which allocates an `A8`-byte request. Original `13B7EB2/13B7EB5` copy **DWORD source+48 to destination+90**, despite Pseudo C inferring an array of QWORDs. This is the projected danger key; adjacent fields remain separate data. These wrappers transport existing request/key data rather than another target-ordinal array.

`18E10F0` is another complete connected caller: it resolves a dynamic collection of weak objects, obtains each danger key and compares its BYTE tag and WORD participant before retaining a compatible key. Its inline capacity 6 is the collection's small-buffer threshold, not AttackableType count. Neither 6 nor the key tags 2/3 should be enlarged with N_Target.

## Existing role-specific behavior remains explicit

| Reader | Actual Type dependency | Consequence for new roles |
| --- | --- | --- |
| `CE80F0` | After session/owner/state and effective hitpoint checks, independently retrieves asset Attackable and requires WORD Type==2, HarbourBuilding. It can supply a scalar through an optional out pointer. `CE7F20` is a connected caller with further state/cost-tier outputs. | A new name does not automatically receive this HarbourBuilding-only state/cost path. Its exact old predicate should stay intact unless separately requested. The three cost-tier entries are a different dimension. |
| `D8E660` | Resolves a produced asset GUID from a different source property and requires its typed Attackable Type==4, Seamine, before a distinct spatial/raster validation path. The alternate route creates/queues the object through `E0C690`/`E0C700`. | New generic target roles do not become seamine placement roles. This equality is deliberate legacy specialization, not a category-count comparison to change to 9. |
| `CEF230`, `92EF40` | Reject only `FFFF`; later state/owner checks are independent. | No new numeric maximum is implied by these two broad eligibility paths. |
| `13B1E90`, `13B14C0` | Independent five-value validation, indexed balancing data and/or masks. | Both require coordinated new-domain support. |

Several apparent WORD+10 hits were rejected after actual pointer provenance checks: `18C9110` reads Attacker through `200A4E0` at `18C995D`, and a separate branch uses `20270E0` at `18C9BFA`; `2040C60` also uses `20270E0`, `24018B0` uses `200B1E0`, and `CEBC90` reads a participant record key. Their equal offsets are not extra AttackableType fields. The actual AttackType-specific `18C9110` contract belongs to the source-category dossier.

## The runtime owner and inspected archive do not store another Type ordinal

The runtime Attackable class is positively identified by vtable `51207E0`, the original leaf `CE5610` returning property ID `13B`, constructor `CE53E0`, destructor `CE5520` and deleting destructor `CE54C0`, with body size `C8`. This is a different object from the asset property `B8`. Its +10 participates in LastAttackerID state; it is not the asset Type WORD.

Runtime archive virtual+98 is `CE57F0`. The complete selected body includes LastAttackerID, IslandWarFlagID, ExplosionCheckThreshold, IsDead, HitPoints/MaxHitpoints, damage times, white-flag state, modifiers, damage-owner fields, status effects and managed-attacker data. It does not emit a direct AttackableType field. On its selected read route it first invokes `CE8210` to recompute effective runtime values from existing data. The already inspected methods resolve the current asset Type through the typed getter when required.

Therefore this owner/archive does not need another target ordinal or a size increase merely for N_Target=10. This is a bounded concrete archive contract; it does not establish that all FileDB/command/asset-cache/network paths elsewhere lack enum serialization. Preserve the shared name/ID codecs, asset identity and mapping across peers/saves. Removing an extension or loading a save with another mapping is not certified by absence of a Type field in this one component.

## Coverage, capacity and implementation handoff

The exact whole-EXEC E8/E9 frontier covers 403,466,752 raw executable-section bytes for five explicit targets. It contains **81 original-boundary-confirmed transfers**: 51 to typed getter `200A3E0`, 19 to `13B1E90`, 8 to `CEF230`, one to `CEF330`, and two to inheritance wrapper `20666D0`. It adds no outside-pdata raw candidate for those exact target addresses. Every indexed typed-getter call agrees with this raw frontier. Complete selected Binary Ninja bodies and all pages cover the canonical typed-getter owners; a lexical WORD+10 search was manually separated from the positive Type uses above. These finite fronts are not a mathematical proof against every indirect or differently encoded alias.

For the requested **five additional values**, retain WORD Type storage and runtime/asset owner sizes, update compiled names/parsers and any actual ID/name codec, enlarge the shared RespectedDangerLayer and MilitaryFeature layouts, update both CanAttack and respected-danger admission, and populate all existing attack rows' three masks for the new target roles. Under a single-DWORD mask model, there is physical room for up to 32 target bits, hence at most 27 additional bits over the current five; they are not ready-to-use registered entries. Every corresponding owner, loop and consumer still needs the coordinated changes. Beyond 32 targets, physical mask representation, row/column geometry and bit consumers form another width stage; no arbitrary larger safe count is asserted here.

Implementation acceptance must cover old ordinals and invalid FFFF, each new role, missing/unknown/explicit-NONE input, inherited/default and clone paths, each of the three targeting masks and existing mode combinations, danger-layer 0/1 and participant-key projection, normal damage/strength collection, preserved HarbourBuilding/Seamine specialization, source-asset changes/reload and supported save/peer agreement. These are future implementation checks, not tests performed by this documentation task. Keep host-owned physical patching and early immutable registration under the existing NativeModBase contracts.
