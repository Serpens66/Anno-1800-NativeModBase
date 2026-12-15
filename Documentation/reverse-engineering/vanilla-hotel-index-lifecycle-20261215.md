# Hotel state: index lifetime and actual archive conversion

This additive report8 audit narrows the source of extreme attractiveness happiness. It extends [formula and tooltip ownership](vanilla-tourism-spawn-20261214.md) and [restore, dirty state and refresh](vanilla-hotel-restore-20261214.md). The additional evidence closes the actual scalar/enum readers and distinguishes a restored display requirement from an input to the next formula. It does not identify a failing Vanilla save or authorize a fix.

## Evidence and scope

All addresses are RVAs in Ubisoft image SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, freshly hashed on2026-12-15. Binary Ninja Free6.0.10905 supplied complete selected Pseudo C; Capstone independently decoded original PE bytes, including manually joined split ranges. The [receipt](../reference/vanilla-hotel-index-lifecycle-20261215.json) records witnesses, tables, exact byte hashes and retained exports. Current assets.xml was freshly hashed and matches the preceding content audit. No Steam equivalence, game/save execution, multiplayer acceptance or complete global writer census is claimed. Historical pins remain unchanged.

Local raw evidence is under `ModDrafts/Vanilla-Causal-Depth-20261215/out/hotel/`; source paths resolve through [local configuration](../setup.md). The bounded memory-write search covers indexed exception ranges starting in `AB1AE0..AB4176`. It is a discovery aid: matching displacements on stack frames or unrelated receivers are not automatically writes to the happiness object, and calls through escaped pointers remain separate.

## Field roles across one calculator lifetime

The receiver here is the **inner0x108-byte calculator** created by `AB1AE0`, not the outer AreaHappinessManager containing its pointer at `+40`.

| State | Initial value | Restore | Successful enabled-row recomputation |
| --- | --- | --- | --- |
| float32`+54` | zero from QWORD clear at `AB1B12` | Float codec`99C10 -> 99AE0` | Replaced at`AB415A` by level difference times factor. |
| enum16`+58` | `FFFF` at`AB1B16` | Nested enum codec`AF1780` | Replaced at`AB4140`; the previously stored value is not read as a formula input. |
| signed32`+A4` | `-1` at`AB1B2A` | Scalar codec`99720`, default`-1` | Updated at`AB40EC` only by a population-qualified index inside the current forward loop. |

Outer owner replacement destroys the old calculator and constructs a new one; its subsequent init does not restore the former index. Archive restoration instead constructs a calculator and reads the saved state. Their owning branches remain as recorded in the previous chapter; this pass does not equate every world load with an owner replacement.

The bounded write search found the constructor, formula stores and stack temporaries, plus receiver-address passing into the known codecs. `AB2C40` has superficially concerning QWORD writes at `[rbp+50]`, which would overlap `+54` on an object. Original prologue`AB2C56` establishes RBP as a stack-frame pointer, and the complete function treats these as local containers. These matches are **not** an additional attractiveness producer. No additional calculator `+A4` writer was established in this bounded region. This is not proof that arbitrary outside code, indirect copies or corruption cannot write it.

For fixed table identity/length and an initially valid index, the ordinary formula transition preserves validity: starting at`-1` or an existing valid index, only an in-loop candidate less than count is written. Population decline does not make the saved ordinal numerically out of bounds; the scan retains progression. The current unmodified Moderate table has twelve rows. An ordinary declining population therefore does not, by itself, explain the earlier unchecked read at`AB407F`.

A table identity/length change, another writer or bad saved bytes would require separate evidence. The conditional out-of-bounds read remains real, but no unchanged-Vanilla sequence producing its invalid index was found.

## citySizeIndex: absent data is actively reset to -1

`99720(archive*, name, int32* destination, int32 default)` checks archive read byte`+40`. On read it looks up the named record and accepts a payload only when the record exists and its leading DWORD equals4. It then copies exactly the DWORD at record`+8` into the destination (`99785..99788`). Missing name, null record, or any other payload size assigns the passed default at`9978C`.

The owner tail at`AB263E..AB2679` passes destination inner`+A4`, name **citySizeIndex**, and R9D=`FFFFFFFF`. Thus a missing index is not an uninitialized arbitrary integer and a legacy eight-byte index is not silently narrowed by this particular reader: both select`-1`. A present four-byte payload is accepted as its exact signed32 bits; this codec performs no check against CitySizes count and no signed-value clamp.

On write, values equal to the default are omitted; other values are written as four bytes through`98E50`. The normal constructor/loop supply valid values, while the codec itself does not establish semantic validity of every restored payload. Distinguish an archive field's presence/size from proof of the producer that previously wrote its contents.

## Attractiveness float: exact modern bytes, explicit legacy conversion

`99C10(archive*, name, float* destination, default in XMM3)` tail-transfers reads to`99AE0`. In this owner, the name is **attractiveness**, destination inner`+54`, and the default is zero. The actual reader has more than one representation:

| Record condition | Effect on destination |
| --- | --- |
| Missing name or null record | Assign the supplied default, here0. |
| Payload size4 | Copy the exact four bytes at record`+8`; no integer-to-float conversion and no clamp. |
| Payload size8 | Convert signed64 at record`+8` to float32, then multiply by`1/4096`. |
| Another payload size | Leave the destination unchanged in this reader. A freshly constructed calculator starts at0. |

Original`99B61` is `cvtsi2ss xmm6,qword [rax+8]`, followed by multiplication by the exact float`0.000244140625`. It is not a double reinterpretation and not the four-byte branch. The special degree/radian normalization applies only when the passed name equals **Direction** or **LastDirLogic**; **attractiveness** bypasses it. Therefore a generic decompiler view containing angular arithmetic is not evidence that happiness is accidentally converted to an angle.

The modern write path compares the float against its default using a small relative tolerance and writes four bytes when not omitted. There is no discovered happiness-specific multiply by1000 or conversion that turns a valid ordinary contribution into±90000. A four-byte extreme can be restored exactly and a sufficiently large legacy fixed-point payload can decode to an extreme, but their earlier production remains unproved. Save representation alone is not evidence of serialization corruption.

## requiredAttractivenessLevel is an enum compatibility tree

The owner opens or locates the named **requiredAttractivenessLevel** container before calling`AF1780`. If that container is absent on read, this call is skipped; on the fresh calculator `+58` consequently stays`FFFF`. Inside the admitted container, the codec tries nested **value**, enum ID and legacy representations with default`FFFF`.

| Reader | Representation and bounds |
| --- | --- |
| `AB1700` | Looks for **id**, accepts a two-byte payload, then compares it against all22 WORDs in table`5101990`. A match writes its ordinal0..21; no match writes the default. |
| `AB0DD0 -> 212F0D0` | Reads the named enum/string representation **AttractivenessLevel** and compares against22 names at`52BD9E0`; `[NONE]` returns`FFFF`, unknown names return the default. |
| `2327E0 -> 99720` | Numeric **value** compatibility route: reads a four-byte integer with the scalar codec, then stores its low WORD. No0..21 enum check occurs in this route. |
| `AB1A40` | Tries ID first, then numeric and name fallbacks while the value still equals the default. |

`AF1780` itself also supports fallback from a missing/unresolved nested value to the current container. Its loops attempt the numeric route before the name route after the initial ID attempt; they stop when the result differs from`FFFF`. Original calls at`AF1B30`, `AF1B82`, `AF1B72` and comparisons/branches at`AF1B3B..AF1B94` establish this selected read path. The current ID table is exactly0..21, not a separate set of large identifiers. The full22-name list is in the receipt.

This explains how a deliberately supplied/outdated numeric enum record can produce an out-of-range required WORD. It does not show that current Vanilla writes such a record: its inspected enum write path maps valid ordinals through the ID table. It also does not make that required WORD the producer of extreme hotel happiness.

## A restored bad requirement is not the next formula's input

Successful `AB3F50` reads the current derived level from Attractivity WORD`+1EC` and index from calculator DWORD`+A4`. With index`-1`, its local required value initially equals the current level. Otherwise it reads the required WORD from **CitySizes[index]+8**, before the later loop bound. Passing higher population rows can replace that local requirement. It then writes the final requirement to calculator`+58` and the computed float to`+54`.

There is **no load of the prior calculator WORD`+58` as an input** in the complete joined writer. Consequently an isolated incorrectly restored required enum cannot cause±90000 in a subsequent successful refresh through this route. Its separate neutral-threshold tooltip query rejects unsigned enum values above21. Conversely a bad restored index can select an unrelated table WORD, and a bad restored float can remain available when refresh is skipped, as previously documented. These are different causal paths.

This narrows the first-divergence investigation to: (1) exact restored `+54` bits/representation and the preceding writer, (2) a genuinely invalid saved/live `+A4` or changed table identity/length before `AB407F`, (3) effective factor or current-level inputs outside the verified contract, or (4) later residence/category storage divergence. The newly closed enum compatibility route alone does not close any of these causes.

## Remaining limits

The complete cross-manager first-frame order, a failing save's actual values, indirect/out-of-region writers, and a Vanilla-reachable table replacement remain open. No new caller was found that proves the index becomes invalid in unchanged Vanilla. The three codecs distinguish missing, incorrectly sized and semantically invalid payloads; treating all of these as generic bad-load state loses the useful distinction. A future focused bug chat can compare the first restored values against the first successful formula and Residence copy without guessing which saved field is causal.
