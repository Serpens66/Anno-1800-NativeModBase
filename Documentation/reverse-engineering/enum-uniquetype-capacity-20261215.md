# UniqueType capacity: registry records, save IDs and read-time repair

This documentation-only follow-up closes the persistence side of the [UniqueType field/ordinal audit](module-parent-enum-fields-20261215.md) and [scope-aware uniqueness registry](module-parent-unique-registry-20261215.md). A registry that stores arbitrary WORD keys does **not** make new UniqueType names automatically loadable or saveable. The inspected save codecs have independent, compiled 38-entry name/ID mappings. Existing Mod1..Mod20 already occupy ordinals18..37; ordinal38 is currently the converter's count value.

## Evidence boundary

All new native findings use the original Ubisoft EXE SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, version21.35902.2.34203, image base `140000000`. Addresses below are RVAs. Binary Ninja Free6.0.10905 supplied complete selected Pseudo C exports; pefile/Capstone independently checked original tables and instruction bytes. The [receipt](../reference/enum-uniquetype-capacity-20261215.json) pins those inputs, exports, ranges and limitations. Raw research is local-only under `ModDrafts/Enum-Capacity-20261215/out/`; resolve personal inputs through [local configuration](../setup.md).

No original function body was executed, no new enum installed and no actual savegame round-trip, gameplay, Steam or multiplayer acceptance was performed. The conclusions describe the inspected Ubisoft contracts. Earlier dated chapters/receipts are preserved, not silently updated to this analysis generation. Complete export pagination does not certify every decompiler-inferred type or control-flow edge; selected original instructions govern the widths and branch conclusions below.

## Three identities, checked against current datasets.xml

The 38 name pointers at `52BF130` and 38 serialization WORD IDs at **`512DB20`** were freshly read from the PE. Both arrays agree, entry for entry, with the supplied UniqueType dataset's ordered Names and printed Item IDs. They are separate arrays, not a single dynamically registered vocabulary.

| Member | Native ordinal | Dataset Item ID / inspected serialized ID |
| --- | --- | --- |
| None |0 |0 |
| Palace |7 |30 |
| Dockland |10 |36 |
| Hacienda |13 |39 |
| AirshipPlatform |14 |41 |
| Mod1 |18 |45 |
| Mod9 |26 |53 |
| Mod20 |37 |64 |

The receipt contains all 38 triples. Stable ID53 means Mod9 at this serialization boundary; a native lookup keyed by WORD26 still expects the ordinal. Appending a dataset element with printed ID65 would not, by itself, append either executable array or create native ordinal38 support. Existing ID/order relationships must remain stable when considering an extension.

The already audited string converter `213DFA0(string*, defaultWORD)` scans 38 names; unknown names retain the default, `[NONE]` yields `FFFF`. Its inverse `213E050` recognizes ordinals0..37, **38=count**, and **FFFF=invalid**. Ordinary None0 is distinct from both sentinels. Building/ModuleParentType and BuildingUnique/Uniques elements have separate readers; changing the converter alone does not enlarge every generated reader.

## Actual registry-to-archive chain

The handler archive routine **`E531A0(handler*, archive*)`** uses archive BYTE`+40` to choose reading (nonzero) or writing (zero). The original calls and owning fields are:

| Handler member | Read routine | Write routine | Inspected representation |
| --- | --- | --- | --- |
| `+18` | `E7EAC0` | `E7F3F0` | AreaUniques, vector of area-keyed 0x48-byte records; nested unique-entry container |
| `+38` | `E7FCE0` | `E80660` | SessionUniques, corresponding session-keyed 0x48-byte records |
| `+58` | `E80F40` | `E81450` | Game registry vector, 0x14-byte records |

After all three reads, the handler calls **`E55100(handler*)`**; the write path skips that repair. Exact selected instructions are `E531BD`, `E531C4`, `E531D6`, `E531DD`, `E531EF`, `E531F6` and `E53204`. These are internal roles inferred from the connected calls/field names, not an asserted public class ABI.

Nested node reader **`E89370`** and writer **`E897C0`** use tuple codec **`E19EC0`**. The inspected Area/Session outer routines select these according to archive direction. The Game routines also call `E19EC0`. These registry loops follow actual vector/node contents; they are not a preallocated 38-slot array indexed by UniqueType.

The tuple codec consumes the following payload:

| Relative tuple field | Codec/call | Meaning established here |
| --- | --- | --- |
| DWORD`+0` | `99720(archive, "GUID", field*, default0, ...)` | Asset GUID |
| WORD`+4` | `E831B0(..., archive, field*)`, inside named **Type** container | UniqueType ordinal through the enum codec family |
| QWORD`+8` | tailcall `25A180(archive, "ObjectID", field*)` | ObjectID field; full inner ObjectID encoding is not newly audited here |

This is the 16-byte payload copied from live Area/Session nodes at node`+10`, whose actual GUID/Type/OID offsets are `+10/+14/+18`. Do not mistake tuple`+4` for node`+4`, or node linkage for enum storage. Game records additionally have area WORD`+10` and stride0x14: `E80F40` inserts/finds the tuple by GUID, then invokes `25CD10` for the extra area field. The latter codec's full compatibility rules are outside this audit.

The read temporaries observed in node/Game readers initialize GUID, Type and OID to zero before `E19EC0`. If the outer **Type** container is absent, `E19EC0` leaves that initialized field alone. If Type exists and its enum payload cannot resolve, the nested default/fallback contracts below apply. Missing field, ordinary None0 and unresolved invalidFFFF must not be conflated.

## Compiled enum codecs: IDs, names and numeric compatibility

**`E19AE0(flag, archive*, enumWORD*, defaultWORD)`** is the persistent ID codec:

1. Translate the supplied default ordinal through WORD table`512DB20` only when its unsigned value is0..37; otherwise use default ID`FFFF`.
2. On write, only ordinals0..37 enter the ID writer: table lookup, then scalar WORD codec **`99860`** under field **id**. An out-of-range ordinal skips this write; it is not automatically assigned an ID.
3. On read, a located **id** payload is accepted as a WORD only when its stored size equals2. Scan all **38** compiled IDs; on match write that table position to the destination WORD. If no ID matches, write the caller's default ordinal.

Original instructions use unsigned `ja` after `cmp si,25` at `E19B24`, and the reverse loop's bound is `26` hex. Although Pseudo C can suggest signed short comparisons, the accepted ordinary enum domain here is unsigned0..37. Numeric ID38 would map by table lookup if it matches an existing serialization ID; it does not mean ordinal38. In fact current ID38 maps to ordinal12.

**`E191F0(flag, archive*, enumWORD*, defaultWORD)`** is the parallel named **UniqueType** codec. The writer only selects a name for unsigned ordinals0..37 from `52BF130`; the reader ultimately calls `213DFA0` with the supplied default. New names require updating this path as well as IDs. It is not a loader for new definitions from datasets.xml.

**`E19E20(flag, archive*, enumWORD*, defaultWORD)`** first calls the ID codec. On read, if the destination still equals the caller's default, it tries numeric compatibility **`2327E0(archive, enumWORD*, defaultWORD)`**, then the named codec. It stops after a result differs from the default. The three-iteration source pattern explicitly skips index2; a decompiler-displayed third-ID branch is not an additional reachable retry in this inspected loop. The original wrapper spans multiple unwind records; the receipt checks the combined `E19E20..E19EB8` body, not only its first short unwind span.

`2327E0` was independently audited in the [earlier enum-codec dossier](enum-codecs-20261215.md): it reads numeric compatibility **value** and stores the low WORD of a scalar DWORD. That permissive legacy representation is not XML name registration, does not extend the 38-ID writer and does not validate later consumers. Bypassing the string reader with a number is therefore not a complete extension mechanism.

**`E831B0`** wraps the enum payload in a named **value** container and includes fallback handling for nested/older representations. The selected original calls pass default `FFFF` into its ID/numeric/name routes. Reading a nested value can invoke `E19E20`; unresolved nested content may be retried through a wrapper and outer-container compatibility paths. The verified extension-critical point is that these routes converge on the same fixed ID/name family, with default `FFFF`; merely changing one spelling reader leaves other routes unchanged. This chapter does not prescribe handcrafted save XML or claim every malformed FileDB nesting is accepted.

## Post-load repair has a restricted trigger

The handler's read-only repair **`E55100`** does not infer a type for every unknown value. Its first Game-vector pass is instruction-checked:

- Iterate Game records with stride`14` hex.
- At **`E55130`**, compare **WORD `[record+4]` with0**. Pseudo C prints an apparent DWORD access; the original instruction is a WORD comparison.
- For a zero Type only, resolve DWORD asset GUID`+0`, obtain current BuildingUnique through **`2007EE0`**, scan four-byte `{UniqueTypeWORD, UniqueScopeWORD}` elements and select an entry whose Scope is **Game3**.
- At **`E5517A`**, copy the selected type WORD back to record`+4`.

Later repair portions also inspect Area/Session nodes and reconcile scope/state. Only the selected first pass and its zero gate are promoted here; this is not an exhaustive proof of all movement/reclassification branches in that large routine. In particular **TypeFFFF does not pass the selected zero-Type repair gate**. An unsupported ID/name that resolves to FFFF cannot be assumed to recover through this legacy zero-field case. Save repair is not a substitute for extending the codec family.

## Consequences for adding genuinely new UniqueType entries

The [registry dossier](module-parent-unique-registry-20261215.md) already shows WORD type keys and content-sized vectors/hash nodes. This follow-up establishes why those flexible stores are only one part of the task:

| Boundary | Required extension review |
| --- | --- |
| Vocabulary | Add stable names/ordinals and preserve the separate serialization IDs; update count/invalid interpretation. |
| Asset readers | Cover ModuleParentType, BuildingUnique element readers and all further discovered field-specific readers, defaults/copy paths. |
| Persistence | Extend both compiled tables, bounds, ID reverse searches, name codecs and relevant compatibility wrappers; preserve existing saves and ID meanings. |
| Registration/query | Preserve scope dispatch, WORD keys, OID/area lifetimes and record ownership; verify a new type is registered and removed in each intended scope. |
| Specialized consumers | The automatic parent finder **`E55F10`** has a separate Palace/Dockland/Hacienda/AirshipPlatform whitelist. Generic uniqueness does not automatically grant construction-menu parent selection. See the [separate cause dossier](module-parent-mod-values-20261215.md). |
| Acceptance | Test old/new values, absent Type, unknown names/IDs, nested/numeric compatibility, actual save/load, scope repair, demolition/rebuild and cross-module/MP consistency. |

No new ordinal/ID is reserved here. No claim is made that every WORD except FFFF is usable, that every enum consumer has been enumerated, or that Steam shares these addresses. Remaining work includes a bounded census of all independent UniqueType parsers/codecs and consumers, a concrete host-owned expansion design, executable-body tests and real save/game acceptance. The evidence now connects asset fields, live stores, serialization and load repair, allowing that work to start with explicit contracts rather than assuming that a larger XML dataset is sufficient.
