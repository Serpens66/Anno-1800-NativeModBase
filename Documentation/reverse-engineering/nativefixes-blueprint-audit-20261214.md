# Blueprint Vanilla audit for NativeFixes (2026-12-14)

This audit refines the native contracts behind the existing blueprint policy. It supplies evidence for a later implementation review and changes no mod code. The policy currently removes target eligibility, combat strength and danger activation from every object with the blueprint state bit. Static evidence supports these three intervention boundaries, but does not establish which channel caused a particular reported AI retreat.

The main new results are the participant-bit accounting behind danger registration, the distinction between cached coordinates and recomputed radius, and a qualification of the previously described initial state setter. See the [compact evidence receipt](../reference/nativefixes-blueprint-audit-20261214.json), the earlier [defense follow-up](vanilla-defense-bug-followup.md#blueprint-eligibility-strength-and-danger), and the historical `out/native-fixes-audit-blueprint-pirate/report.md`. Historical findings and pins have not been overwritten.

## Audited inputs and verification boundary

The exact Ubisoft module SHA-256 is `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`; the Steam module is `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7`. Both whole files were independently rehashed. The complete danger producer, registrar, event 7 handler and ChangeState spans were re-read from both files with Capstone. Their hashes reproduce the prior lifecycle receipt. Binary Ninja decompilation of the Ubisoft functions was compared with instructions at the selected branch/call sites. Supplemental helper and caller interpretation below is Ubisoft evidence unless explicitly paired.

The current local `NativeFixes/fixes.h` policy and `NativeModBase/blueprint_hooks.cpp` adapter were read and fingerprinted in the receipt. Public source alternatives are [NativeFixes/fixes.h](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/NativeFixes/fixes.h) and [NativeModBase/blueprint_hooks.cpp](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/NativeModBase/blueprint_hooks.cpp); these moving branch links do not establish publication of the exact local source hashes. Executables, extracted XML, ignored analysis exports and local configuration are user-supplied evidence.

| Native boundary | Ubisoft RVA | Steam RVA | Verified role |
| --- | --- | --- | --- |
| Target eligibility | `CEF230` | `CF2BD0` | Boolean return; Attackable pointer and participant argument |
| Object strength | `1085D00` | `10896A0` | Scalar float return; mode bits and object pointer |
| Danger producer | `CFB3D0` | `CFED70` | Attacker, active byte, participant selector, force byte |
| Per-participant registrar | `CFBA30` | `CFF3D0` | Row lookup, bit transition, native danger delta |
| Attacker state event 7 | `CFEABA` | `D0245A` | Re-evaluate current owner active bit |
| Runtime ChangeState | `C10570` | `C13F10` | Store new state and dispatch state notifications |
| State encoding helper | `B1D4D0` | `B20E70` | Encode ordinal into a destination record; live-object setter ABI unproven |

No live save, installation, persistence or multiplayer check was performed. Matching instruction spans establish code identity at those boundaries, not complete behavioral equivalence of the two game distributions.

## Vanilla XML ownership and enum boundaries

The feature audit read `assets.xml`, `templates.xml`, `properties-toolone.xml`, **`properties.xml` defaults**, and `datasets.xml`. The Cannon Tower asset `1010523` directly owns template `HarborBuildingAttacker` and has no `BaseAssetGUID`. It carries `Constructable`, `Attackable` and `Attacker`. Its explicit parameters include maximum hitpoints 4800, DefenseByAIFactor 301, MilitaryDefensePoints 3.5, BasicAttackType `HarbourTower`, BaseDamage 150, AttackRange 92 and LineOfSightRange 92. Its empty Constructable property receives ConstructionMode `Default` from `properties.xml`. The template also supplies attackable/attacker defaults; the empty property does not remove either component.

MilitaryBalancing asset `140999` owns the danger configuration. The `properties.xml` DefaultContainerValues for `DangerTable/InfluencedDangerLayer` and `RespectedDangerLayer` supply Ground when a row omits a layer. The asset overrides HunterAirship and Flak to Air, BombardierAirship and Seamine to `[NONE]`. Therefore the absent explicit HarbourTower row does not establish absent tower danger. This is a defaults/inheritance fact; it does not prove that a particular live blueprint has registered.

Keep these namespaces distinct:

| Value source | Meaning | Invalid shortcut |
| --- | --- | --- |
| Runtime object DWORD `+58`, bit `20` | Blueprint state, independently identified by ChangeState notification branch | Do not substitute XML item ID1 |
| State encoder input ordinals 4/5 | Destination DWORD `+58` becomes`20`/`21` | Do not identify these with `GameObjectState` dataset item IDs |
| `GameObjectState`, dataset 1719 | GameLogic 0, Blueprint 1, Visible 2; used as Target.Matches flags in the inspected schema | This is not a six-entry runtime constructor-state enum |
| `DangerLayer`, dataset 2089 | Ground 0, Air 1 | Native registrar row keys are translated to 2/3 |

The root `export.xml` is an infotip export, not the missing constructor-state schema. The inspected Object and Constructable definitions do not identify the native configuration word used by the state encoder.

## Danger registration: exact state and parameters

The producer ABI remains `void(Attacker*, uint8 active, uint16 participantSelector, uint8 force)`. Decompiler appearances of extra XMM6/XMM7 inputs or a pointer return are artifacts; these registers are preserved working storage, and no semantic return is established. The host appropriately preserves participant/force and calls the original exactly once with only active reduced to 0 for denied blueprint objects.

The two `+58` locations have different bases:

| Storage | Proven use |
| --- | --- |
| `*(Attacker+8)+58` | Owner object's DWORD state; blueprint bit `20` |
| `Attacker+48`, `+50`, `+58` | Three qwords of **participant registration bits**, covering participant IDs 0..168; not three record pointers |
| `Attacker+60`, `+62` | Two packed 16-bit coordinates remembered while any registration bit remains |

The producer's inactive path returns early only when all three tracking words are zero. Otherwise it continues through native lookup and removal. Its owner/configuration/session guards still apply: for example owner flag`4000`, invalid attack-type/layer configuration and unavailable context can stop work before any grid mutation. Passing active 0 is a removal request through the native contract, not a promise that every invalid or unavailable context can be repaired.

For participant selectors at most`A8`, the producer calls the registrar directly (`CFB7CD`). Larger selectors use the object's owner query in mode1 and the participant manager (`E2D010`) to obtain a WORD participant list, then iterate at `CFB879`. A selector such as`FFFF` is therefore not a literal row index or a danger layer. The complete political interpretation of the generated list remains outside this audit.

Force bypasses the selected TLS-context gate at `CFB4B3`; it does not bypass all preceding owner/configuration checks. Preserve force instead of treating it as permission for arbitrary unconditional removal.

The registrar locates a row by translated layer key and participant. At`CFBE0B..CFBE2D` it reads registration bit `(participant >> 6, participant & 63)` and compares it with requested active. Only a difference invokes native grid modification at `CFBE5E`, with delta `+10` for activation or`-10` for removal. `D65010`, called at `CFBE6D`, then sets or clears that participant bit. The helper independently bounds participant IDs below 169. This closes the accounting reason that repeated active 0 does not subtract twice on a valid row; skipping the original would also skip cleanup and tracking updates.

The debug string `AddDanger: ...` appears before this bit-change condition and is not sufficient evidence that a cell was actually incremented. Grid mutation must be distinguished from attempted lookup/logging.

## Position and radius lifecycle qualification

When any participant bit is present, the producer decodes the saved coordinate words at `CFB6DA` and`CFB71C`, rather than simply using the object's latest position. With no existing bits, it packs and decodes the current position. This supports matching a removal to the old registration location. Once all bits are clear, the trailing code resets the packed pair to`E3D0E3D0`.

Radius is handled differently. At`CFB773..CFB790` the producer calls native getter `CF7230`, multiplies by 0.125, calls`49988FC`, converts the float to integer, then caps at 30. Instructions in the math helper establish ceiling for finite input; its positive fractional branch adds the float 1 constant. For normal nonnegative finite range the expression is therefore `min(30, ceil(nativeRange / 8))`. No lower clamp is present in this producer. The range getter obtains asset attacker configuration and optional property `34E`, then tailcalls`20677C0`; the complete modifier calculation and native property name were not re-derived here.

The producer **recomputes radius on every call**. This audit finds cached coordinates, not a cached-radius field. The historical phrase “cached position/radius” should only be relied on for position. Whether every radius/layer-changing path first removes using the old configuration and later re-adds using the new configuration remains open. This is a precise follow-up boundary, not evidence that the present mod has introduced a radius defect.

## Blueprint transition and state-encoding qualification

ChangeState stores the new runtime DWORD at owner `+58` and dispatches state event 7 before the later blueprint-change-only notification branch. The attacker event 7 handler derives active from the current low bit and calls the danger producer regardless of whether that low bit changed. Consequently `21 -> 1` can register the built object's danger after blueprint suppression, even though bit0 stays set; `20 -> 1` can register it too. Existing inactive teardown callers continue requesting removal. The fresh direct-call census finds 13 producer calls and two registrar calls; it does not enumerate every indirect caller or prove the meaning of every teardown event number.

The meaning of runtime bit `20` is separately secure: `C10570` tests old bit `20` set and new bit clear before the branch labeled `BlueprintStateChangedEvent`. The state encoding helper also produces`20` and`21` from ordinals 4 and 5. **Its receiver must not be documented as an established live CGameObject pointer**, however. At `B231F3/B231F7`, `B2320A/B2320E`, and `1B8EFD1/1B8EFD5`, callers pass addresses of stack records (`RBP+70`, `RBP-10`, `RBP-39`) to that helper. Offsets matching the live object's state field do not establish the entire destination layout or class.

In `B1D560`, getter `2007CE0` retrieves configuration selected by native property ID`114`, and word`configuration+34` is passed to the encoder at `B1D5BE`; an alternate configuration presence selects ordinal 2 at `B1D5E8`. The configuration's public XML property name, the final record-to-live-object handoff and a complete list of ordinal 5 creators remain unclosed. The bit predicate used by the existing fix does not require inventing those contracts.

## Consequences for a later fix review

The current danger predicate addresses a producer input: an active blueprint can otherwise reach native danger registration. Eligibility and strength reducers address two other outputs. These are distinct channels, so a valid producer correction does not itself prove the other two reducers redundant or necessary for a particular save.

The target boundary has eight indexed direct callers, including the separately identified damageable visitor at `2F02456`; strength has nine, including sites outside the immediate military-AI cluster. The policy is broader than an AI-only flee correction. A future review must assess intentional blueprint targeting, scripted damage/item paths and strength consumers under the stated “no blueprint combat” policy. An AI-only claim would need an additional verified caller restriction.

Useful acceptance cases for that later chat are ordinary blueprint `20`, active blueprint `21`, both transitions to built `1`, removal before construction, repeated inactive calls, ownership/participant changes, session teardown, and range/layer changes while registration exists. Compare target eligibility, strength, registration bits and actual grid mutation separately. These are unexecuted verification targets; this research neither changes the fix nor certifies those scenarios.

Analysis cautions are retained in the receipt: one Rizin request started mid-instruction at `B1D570` and is excluded; the correct entry`B1D560` was inspected separately. Binary Ninja's guided export for consumer `862030` contains unresolved control flow despite `truncated:false` and is not promoted to complete consumer proof. Pagination completeness and an accepted export filename are not a substitute for instruction and CFG validation.
