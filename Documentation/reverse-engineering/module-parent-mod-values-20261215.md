# ModuleParentType: Mod values are excluded by automatic parent selection

## Finding

The inspected native automatic-parent finder explicitly handles only **Palace, Dockland, Hacienda and AirshipPlatform**. `Mod9` is a valid existing UniqueType member, but this finder returns an empty parent handle for it before searching the unique-building registry. This is a **consumer whitelist**, not failure to recognize the enum or a32-bit mask overflow.

This static chain explains the reported contrast: the build-limit checker separately searches uniqueness records by WORD type and scope, so a `Mod9` main building can count toward its island limit while automatic module construction still selects no parent. The user-reported scene was not reproduced in game; no mod, host, INI or game/save data was changed.

The [field/enum dossier](module-parent-enum-fields-20261215.md), [selection/caller dossier](module-parent-selection-20261215.md) and [registry/limit dossier](module-parent-unique-registry-20261215.md) give exact functions, bases, widths, parameters and receipts. Root independently rechecked the three central functions against fresh Binary Ninja output and original bytes; see the [independent gate receipt](../reference/module-parent-independent-gate-20261215.json). New semantics are Ubisoft-only, executable SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, version21.35902.2.34203. No Steam equivalence, native-body execution or game/save/MP acceptance is claimed.

## The two fields really agree

The main building declares a uniqueness record under **BuildingUnique/Uniques/Item**, with `UniqueType` and `UniqueScope`. The module's **Building/ModuleParentType** uses the same UniqueType vocabulary. These are separate fields and consumers, not one shared automatic relation.

| Value | Printed dataset Item Id | Native UniqueType ordinal |
| --- | --- | --- |
| Palace | 30 | 7 |
| Dockland | 36 | 10 |
| Hacienda | 39 | 13 |
| AirshipPlatform | 41 | 14 |
| Mod9 | 53 | 26 |

Both enum parsers recognize38 compiled names including Mod1..20. ModuleParentType is WORD at Building asset record `+150`; a BuildingUnique entry stores type WORD `+0` and scope WORD `+2` in a4-byte record. There is no flag shift,8-bit narrowing or parser exclusion of Mod9 on these inspected paths. Use the actual XML token **Mod9**, not its printed ID53 or a concatenated label such as UniqueTypeMod9.

The separate Building asset WORD `+10` belongs to **BuildingType**; its ordinal6 means BuildingModule. It must not be interpreted as UniqueType ordinal6. The automatic finder requires this module building type before examining ModuleParentType.

## Exact failure and caller consequences

Automatic finder **`E55F10(outHandle16*, assetGUID32, currentAreaWORD, missingBool*)`** resolves the Building record, tests BuildingType6, then sign-extends WORD `+150`. Original instructions at **`E55F73..E55F92`** select these branches:

| Parent type | Native lookup |
| --- | --- |
| 7 / Palace | `E54B90`: game-scope unique record, then verify the resolved object's area matches the requested area. |
| 10 / Dockland,13 / Hacienda,14 / AirshipPlatform | `E54C50`: unique record for the requested area and type. |
| Everything else, including26 / Mod9 | Empty output handle at `E55F94..E55FA1`, without searching either registry. |

The unsupported branch **does not write the missing-parent out-byte**. Relevant callers initialize it false, so this is not the same outcome as a supported parent type whose required main building was not found.

Build-entry function **`24A8C30(assetGUID32, modeBYTE)`** supplies current area through `AFACB0`, initializes missing=false and calls the finder. With a valid returned handle it resolves/selects the parent through the active tool's virtual `+1A0`. It then invokes `B243B0` or `B24470`, passing **a Boolean indicating parent selection**, not the parent pointer; both continue through `B24530` toward `86EAB0` on the BuildModeManager. The finder did not populate/select a parent for Mod9, so this branch starts with that Boolean false. A true missing flag instead takes `B49550`.

The missing-parent wrapper **`E56210`** also initializes false, calls the finder and returns that byte. Accordingly an excluded type can yield **no selected parent and no missing-parent indication**. UI/transport wrappers named IsUniqueModuleParentMissing must not be mistaken for an independent generic registry search. The selection dossier owns the exact caller chain and its remaining UI provenance limits.

## Why the main-building limit still works

Limit predicate **`E54FB0(assetGUID32, areaWORD, excludedOID64)`** reads the asset's BuildingUnique vector and processes each `{typeWORD,scopeWORD}`. Scope Area1 uses the area records, Session2 the session records, and Game3 the game records. Its type matching is direct WORD equality and its exclusion uses full object identity. It does not impose the four-type automatic-parent whitelist.

Area lookup **`E54C50(handler*, outHandle16*, typeWORD, areaWORD)`** is likewise generic within its inspected storage: find the area record, compare its node's type WORD and return the first matching full OID. Thus a registered Area-scoped Mod9 is locally searchable; the automatic finder simply never calls this lookup for that type. Registration, lifetime, removal and the limits of this result are detailed in the registry dossier.

This distinction remains valid without treating every arbitrary WORD as a supported enum. Mod9 already has a verified name/ordinal mapping. A working limit is evidence for one subsystem; it does not certify every module-owner, ownership, selection or construction condition.

## Vanilla content controls and reproduction inputs

Current direct content confirms Dockland main **601470** and Hacienda main **24768**, each with its respective UniqueType and UniqueScope Area. Dockland module **601460** references ModuleParentType Dockland; Hacienda module **24770** references Hacienda. Those four assets have explicit templates and no BaseAssetGUID ancestor. The [content receipt](../reference/module-parent-content-20261215.json) records current source hashes,19 direct ModuleParentType references and45 assets with direct uniqueness records. This is a direct-field inventory, not complete inherited-value resolution for every asset.

No concrete Mod9 mod asset pair was supplied or identified in the scoped workspace search. A future reproduction should retain the effective main/module definitions, main UniqueScope Area, module BuildingType BuildingModule, module-owner properties, participant/session/area and existing main OID. Compare an otherwise identical pair using Mod9 versus a supported vanilla type; inspect parsed enum fields and finder output before diagnosing later attachment behavior.

## Information a fix chat must preserve

The verified fault boundary is the category selection in E55F10, before the generic registry lookup. Expanding datasets.xml is unnecessary for Mod9 and does not change this branch. Merely changing the missing-parent UI message would not select a parent. Reusing the Hacienda or Dockland enum as a workaround also changes uniqueness identity and can mix otherwise independent building families.

A source-level correction must define which additional ModuleParentType members should receive automatic lookup, and which **scope** applies. For the reported Area-scoped Mod9 pair, E54C50 supplies a concrete existing lookup to investigate. This is not permission to route every type through Area: Palace has an existing Game-scope route plus same-area validation. Preserve None/invalid handling, manually selected parents, missing-main behavior, ownership/area checks and subsequent module-owner validation. Review all callers before admitting a generalized helper policy.

Useful observations are `BuildingType`, parsed parent ordinal, participant handler, current area, registry entry/full OID, `outHandle` and `missing` from E55F10, tool selection and the Boolean entering build-mode startup. Test main present/absent, another island, another participant, demolition/rebuild, blueprint state, manual module construction, multiple mod families, load/reload and relevant MP behavior. The native root cause is statically established; a complete safe interception design and these acceptance tests remain open. No patch bytes or ready-to-install fix are provided.

The [validation receipt](../reference/validation/module-parent-20261215.json) pins this pass's additions and records documentation/source/evidence checks. Raw work is local-only under `ModDrafts/ModuleParentType-20261215/out/`. Historical chapters remain exact; no commit or publication was performed.
