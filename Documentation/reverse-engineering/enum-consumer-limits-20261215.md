# Enum extension: concrete combat table and consumer limits

This documentation-only audit asks whether adding **more members to an existing dataset category**, without adding a new mechanic, automatically gives the native game more usable categories. The combat example has a definite answer: `AttackType` and `AttackableType` are represented in compiled names, fixed arrays, fixed loops and validating consumers. Editing `datasets.xml` alone does not enlarge these contracts. This is a bounded example, **not** a rule that every Anno dataset is equally fixed.

## Evidence and identities

New native semantics are static and **Ubisoft-only**, executable SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version `21.35902.2.34203`. All addresses are RVAs, preferred base `140000000`. The [receipt](../reference/enum-consumer-limits-20261215.json) records freshly hashed original bytes, independent Capstone instruction windows, complete selected Binary Ninja Pseudo C/paged evidence, compiled name tables and current XML fingerprints. Raw work is local-only under `ModDrafts/Enum-Extension-20261215/out/consumers`. No game, modified dataset, save/MP test, original-code execution or mod/native change was performed.

The current XML schema says `MilitaryFeature/CanAttackTable` is an array over **AttackType**. Each row has three **Flags** over **AttackableType**: `CanDamageTargetedAttack`, `CanDamageTargetedAutoAttack`, `CanDamageUntargeted`. `DangerTable/InfluencedDangerLayer` is another AttackType array; `RespectedDangerLayer` is an AttackableType array. Current asset140999 supplies the balancing data. Its GUID is also hardcoded as `226C7` hex in accessor `22BFBA0`, which resolves the asset then its MilitaryFeature property through `20110E0`.

`BasicAttackType` is an Attacker field using dataset **AttackType**; there is no separate dataset category named BasicAttackType in the inspected source. The [earlier combat audit](nativefixes-combat-audit-20261214.md) owns the broader firing/mode behavior.

## Counts, runtime indices and public IDs

Current dataset2079 `AttackableType` has **5** members. Original pointer table **`52BB7E0`** contains exactly the five names used by the audited loops:

| Native ordinal / mask bit | Name | Dataset ID |
|---|---|---|
| 0 | Ship | 0 |
| 1 | Airship | 1 |
| 2 | HarbourBuilding | 2 |
| 3 | IslandBuilding | 3 |
| 4 | Seamine | 5 |

Current dataset2082 `AttackType` has **6** members. The compiled name table **`52BB808`** has:

| Native ordinal / row | Name | Dataset ID |
|---|---|---|
| 0 | Warship | 0 |
| 1 | HunterAirship | 1 |
| 2 | BombardierAirship | 5 |
| 3 | HarbourTower | 2 |
| 4 | Flak | 3 |
| 5 | Seamine | 4 |

These are not interchangeable index spaces. For example, `Seamine` is bit4 in the Attackable masks, not bit5; `Flak` is row4, not row3. The compiled name tables and the native parser/consumer indices independently establish that relationship. A free printed ID does not imply a free native row or an automatically recognized compiled name.

## Fixed row storage: increasing one loop is insufficient

Generated MilitaryFeature binder **`22BE4D0(property, reader)`** handles `CanAttackTable` using `i=0..5`, a fixed compiled name lookup and a **12-byte row stride**. Each row is stored inline at:

    property + 0x10 + 12 * attackTypeOrdinal

The three fields are DWORD masks at row offsets0,4,8. The next field, **DangerTable**, starts at property **`+58`**. Six rows occupy `+10..57`; a hypothetical seventh row at `+58` would overwrite that next field. This is a concrete layout dependency, not merely a parser-name limitation. Changing only a count literal is unsafe. The binder's inherited/default row source uses the same fixed stride and offsets.

Danger binder **`22BCFA0`** independently reads:

| Within DangerTable | Array | Count | Element size |
|---|---|---|---|
| `+00` | InfluencedDangerLayer, indexed by AttackType | 6 | WORD |
| `+0C` | RespectedDangerLayer, indexed by AttackableType | 5 | WORD |

Native copier **`22BD330`** also copies exactly6 and5 WORDs. Adding an AttackType entry to the first array without moving the second would put its new WORD at `+0C`, over the first Respected entry. Adding an Attackable entry requires its own count/name/copy changes even if local alignment padding happens to leave a spare physical WORD. Spare bytes do not make a category recognized or every consumer safe.

The schema's `Array` label therefore does not imply a runtime growable vector. Here the array is generated into fixed inline storage. The full allocation/constructor/clone/serialization and all downstream field readers would also need an audit before changing the layout; this chapter has not enumerated all such users.

## Fixed flags lookup and the effective category limit

**`22BC010(row, reader)`** parses the three `CanDamage*` flag fields. Each field is a single **32-bit mask**, but its token lookup scans the **five** compiled names in `52BB7E0`. The three separate loops compare against5 at `22BC188`, `22BC458`, `22BC728`; the selected bit-position paths also guard position `<5` before OR-ing a bit.

Original instructions refine the decompiler's sentinel: an unrecognized token produces WORD `FFFF`, sign-extended at `22BC19D`; comparison with signed-1 at `22BC1A1` skips the bit write. The ordinary new/unrecognized name therefore does not automatically acquire bit5 and is **not proved to crash** merely because it was added to XML. The separate guarded out-of-range path reaches **`22FDB0`**, whose diagnostic is `invalid bitset position`; that is a different branch.

There are 32 physical bits per current mask word, but the verified semantic domain is only0..4. It would be wrong to advertise “27 ready-to-use additional types.” New names must first be recognized and validated, other fixed arrays must be extended, and every user of those indices must agree. Going beyond a single DWORD would additionally change the number of mask words, row size, column offsets and consumers. The existing expression `index>>5` is not proof of allocated multiword masks.

## A consumer that rejects additional categories before reading the data

**`13B14C0(sourceObject,targetObject,mode)`**, the `CanAttack` predicate, obtains the source AttackType through `13B1770` and the target AttackableType through `CEF330`. The latter reads the configured WORD at Attackable data `+10`; the normal source route reads Attacker data WORD `+10` through `200A4E0` (also exposed by getter `CF7030`).

The predicate explicitly rejects source ordinals **above5**, target ordinals **above4**, and modes above5. Key unsigned comparisons are at `13B153B`, `13B15AB`, `13B15B5`, `13B15BF`. Consequently even an independently injected sixth Attackable value or seventh AttackType value would fail this selected consumer before obtaining a useful new balancing row.

After those bounds, it reads `MilitaryFeature + 12*sourceOrdinal`, then accesses DWORD masks at `+10/+14/+18`. Its **six-entry mode switch** chooses targeted, targeted-auto, untargeted or their union. Those mode values are a separate operation domain, not the AttackType count: changing the AttackType count does not mean extending the mode switch, and confusing both occurrences of5 would alter behavior.

The same code has explicit category-specific branches: mode1 with target ordinal2 can route to mode4 based on a property byte. Source resolver **`13B1770`**, for mode2, maps specific components directly to native source types5 (Seamine) or2 (BombardierAirship), otherwise taking the configured Attacker type. These are examples of consumers assigning special treatment to particular existing members. A new data category does not gain a new component/mechanic by receiving a name; if it is intended to reuse ordinary behavior, its actual consumer routes still need to be identified and preserved.

## Concrete expansion work implied by this example

| Desired content change | What the audited native contracts additionally require |
|---|---|
| Another AttackType using the existing three targeting masks | Recognized compiled enum name/index; additional balancing row; revised inline layout/default/inheritance construction; CanAttack bound and row readers; enlarged InfluencedDangerLayer and its copier/name loop; audit remaining users and compatibility. |
| Another AttackableType while still fitting one DWORD | Recognized name-to-bit conversion; revised five-member validation; RespectedDangerLayer count/name/copy contract; assignment/readers of the configured type; audit every hardcoded special case and other masks. |
| More than one DWORD of Attackable flags | All of the above plus larger mask representation, row stride/column offsets, copy/default/load code and every bitset consumer. |
| More content assets retaining existing AttackType/AttackableType | This does not itself increase these enum domains; it reuses existing categories and balancing semantics. Other ordinary asset contracts still apply. |

This is an effort map, not an authorized patch design or an exhaustive hook list. No universal conclusion is made for ResourceType, PopulationLevel or unrelated dataset categories. Their own table storage, compiled name/index conversion, range checks, iteration, persistence and consumer branches must be traced individually. The important distinction is between **adding data to an already supported domain** and **enlarging the native representation and accepted index domain**; the latter can require substantial coordinated native work even when no new gameplay logic is desired.
