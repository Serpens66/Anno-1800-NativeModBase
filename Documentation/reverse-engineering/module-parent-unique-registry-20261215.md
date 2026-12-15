# Module parents: the uniqueness registry is a separate lookup contract

The inspected per-area uniqueness limit uses **WORD UniqueType keys and full 64-bit object identities**. Its registry lookup has no small parent-type whitelist or 32-bit type mask. This explains why a recognized `Mod9` can participate in the ordinary limit while a separate automatic-parent dispatch rejects it before invoking the registry lookup. A working limit does not certify the parent-selection branch.

This documentation-only dossier establishes the registry side of that distinction. The broader enum contracts remain in the [enum overview](enum-extension-overview-20261215.md). No fix, hook, mod or game file is changed, and the lookup below is not offered as a safe public native API.

## Exact evidence and scope

The Ubisoft executable was freshly full-hashed as `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version `21.35902.2.34203`. RVAs and displacements are hexadecimal. [The receipt](../reference/module-parent-unique-registry-20261215.json) records original PE/Capstone spans, complete selected Binary Ninja Free 6.0.10905 Pseudo C and MLIL SSA, and current XML fingerprints.

Raw artifacts are local-only under `ModDrafts/ModuleParentType-20261215/out/registry/`. No native body, game, construction operation, save or mod was executed. Missing parent, registered main and applicable uniqueness scope have not been observed in a failing live scene. Static registration/lookup evidence is not save/MP or arbitrary-pointer certification.

## Configuration and runtime identities

The current schema calls the property **BuildingUnique**, with vector **Uniques** containing `UniqueType` and `UniqueScope`. The inspected native consumers retrieve its data through `2007EE0` and iterate four-byte records at property `+10..+18`: WORD type at record `+0`, WORD scope at `+2`.

The scope dataset is `None=0, Area=1, Session=2, Game=3`. The compiled recognized UniqueType positions include:

| Name | Runtime ordinal | Current XML item Id |
| --- | --- | --- |
| Palace | 7 | 30 |
| Dockland | 10 | 36 |
| Hacienda | 13 | 39 |
| AirshipPlatform | 14 | 41 |
| Mod9 | 26 | 53 |
| Mod15 | 32 | 59 |
| Mod20 | 37 | 64 |

This dossier uses the already established name-to-ordinal contract; a printed XML Id is not the native lookup argument. In particular Mod9 is below 32, so a generic "Mod9 overflows a 32-bit mask" explanation would already be numerically wrong for this build.

## The participant-owned handler and its containers

`E55E40(participantWORD)` resolves the participant's **MetaUniqueBuildingHandler** through the admitted profile/manager mappings and returns the handler stored at profile object `+70`, or zero on its unavailable paths. It is not a process-wide interchangeable island registry. The selected body also checks the participant against `A8`; that check concerns participant identity, not UniqueType cardinality.

| Handler-relative storage | Inspected role |
| --- | --- |
| `+18..+20` | Area-scope vector; entries have stride `48` hex and leading WORD area key. |
| `+38..+40` | Session-scope vector with the same entry shape; selected key is `areaWord & 3F`. |
| `+58..+60` | Game-scope records, stride `14` hex; this is also a source for the handler's rebuilding tick. |

An area/session vector entry owns a container at entry `+8`. Its linked nodes have the inspected payload:

| Node-relative field | Role |
| --- | --- |
| DWORD `+10` | Asset GUID. |
| WORD `+14` | UniqueType. |
| QWORD `+18` | Full object identity. |

Game records instead store GUID DWORD `+0`, type WORD `+4`, full identity QWORD `+8` and an area-related field at `+10`. These are different layouts. The native area word is extracted from bits 32..47 of the packed object identity during registration; masking that word by `3F` derives the selected session grouping key. It is not a truncation of the UniqueType.

## Registration and removal preserve the type WORD

`E540D0` is a five-byte jump to **`6C105E0(handler, objectIdentity64, assetGUID32)`**. That body resolves the asset's BuildingUnique data, traverses its `{type,scope}` records and skips entries with zero scope/type. For an admitted nonzero area word:

- Scope 1 obtains/creates the area container through `E62EF0(handler+18, &areaWord)` and inserts `{GUID32,typeWORD,identity64}` through `E66E10`.
- Scope 2 uses `E630C0(handler+38, &(areaWord&3F))` and the same tuple insertion.
- Scope 3 inserts/updates its game-scope record through the `+58` vector path.

The inspected type operand is copied directly as a WORD. There is no `1<<type`, 32-bit type-mask test or ModN-specific branch here. The selected Game branch contains unrelated reconstructed/global-write behavior outside the promoted Area insertion contract; no whole-function instrumentation-safety claim follows.

The corresponding removal body **`E542E0`** resolves the same configured types/scopes and locates records by **type, full identity and GUID** before erasing them. It does not merely clear one global type bit. Pending/game records and reclassification are also processed by tick `E53220`; its complete world/scheduling/bootstrap lifecycle is not closed here.

## The actual uniqueness-limit predicate

**`E54FB0(assetGUID32, areaWORD, excludedIdentity64)`** resolves BuildingUnique and obtains the current processing participant's handler through `E55E40`. Absent data/handler or no effective uniqueness entries takes its accepting path. For each admitted configured entry it asks whether another matching identity exists:

| Scope | Predicate | Match |
| --- | --- | --- |
| Area 1 | `E54670(handler, areaWORD, typeWORD, excludedIdentity64)` | Area vector key, then node type WORD. |
| Session 2 | `E54750(handler, areaWORD, typeWORD, excludedIdentity64)` | Key `areaWORD&3F`, then node type WORD. |
| Game 3 | `E548B0(handler, typeWORD, excludedIdentity64)` | Game-record type WORD. |

These helpers return true when a matching record exists and either no exclusion was supplied or the full stored identity differs from the excluded identity. `E54FB0` inverts that result and rejects on the first blocking match. Exclusion is a 64-bit object identity, not an asset GUID or a low-DWORD comparison.

The type comparison is WORD equality throughout these selected paths. Mod9=26, Mod15=32 and Mod20=37 are locally handled by the same comparison once registered. This closes the absence of a local 32-bit type boundary in these registry consumers; it does not certify every external enum consumer or invented ordinals.

## Existing-building lookup: Area and Game routes are different

The useful area lookup is **`E54C50`**:

    RCX = participant's MetaUniqueBuildingHandler
    RDX = output record (16 bytes)
    R8W = requested UniqueType
    R9W = area key

It calls **`E62E50(handler+18,&areaKey)`**, which performs an unsigned WORD lower-bound/equality search through the `48`-byte area records. For a found area, `E54C50` walks its linked nodes, compares **WORD node+14** to the requested type, and copies **QWORD node+18** to output `+0`, with output `+8` cleared. Missing area or type produces zero output. This function returns an output record pointer, not a resolved live game-object pointer.

There is **no type whitelist, shift, distance test or 32/38 type bound in this body**. Thus a registered Area-scoped Mod9 main can be found with the same local mechanism used by other Area-scoped types. This is a concrete conditional alternative for later implementation review, not proof that changing one caller's whitelist is sufficient.

**`E54B90(handler, output16, typeWORD)`** is different: it scans the **Game-scope `+58..+60` records**, compares WORD record `+4` and returns identity QWORD `+8`, again with the trailing output QWORD zero. It has **no area argument**. Palace's selected parent path using this helper must not be generalized into an Area lookup just because Dockland/Hacienda use `E54C50` elsewhere.

Both helpers return the first matching stored record in their traversal. They do not prove that the object is completed, reachable, in ownership range, suitable for the chosen module or still resolvable. Those checks and any later rejection belong to the actual automatic-parent consumer. A correct handler/area/scope and an actually registered identity are necessary inputs; equal textual names on assets do not establish them by themselves.

## Limits of the explanation

The registry provides a precise reason the observed combination is possible: the limit and the existing-building lookup understand generic stored WORD types, while automatic selection can impose a smaller separate dispatch set before reaching them. The identified Area lookup supplies a real native route for an admitted registered Mod9, rather than a guessed new search algorithm.

Before a future fix, retain the automatic-parent caller's ownership, object-state, pending/blueprint, distance, attachment, scope and identity-resolution rules. Determine whether its intended parent is Area-scoped or Game-scoped and what a missing/duplicate record means. No global whitelist extension or forced first-object attachment is selected by this documentation-only audit.
