# Runtime enum names and existing mod slots

Two concrete runtime consumers distinguish **using an existing reserved name** from appending a new `datasets.xml` entry. Region already has native `Mod1..3` names; ItemAllocation already has `Mod1..20`. Their inspected readers search fixed native arrays and produce compact ordinals. They do not obtain the search count or the returned ordinal from the edited XML category.

This finding is category/path-specific. It does not prove that `datasets.xml` is never opened, that every enum is immutable, or that all consumers safely handle every recognized reserved slot.

## Evidence boundary

The installed Ubisoft executable was freshly full-hashed as `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version `21.35902.2.34203`. All RVAs and object offsets below are hexadecimal. [The receipt](../reference/enum-runtime-registry-20261215.json) includes Capstone-checked bodies, original native tables/strings, complete Binary Ninja Free 6.0.10905 Pseudo C and selected MLIL SSA, and current XML fingerprints.

Raw work is local-only under `ModDrafts/Enum-Extension-20261215/out/registry/`. No game, native body, edited dataset or mod was executed. No runtime registry was extended and no game/mod source changed. Extracted XML is user-supplied; its complete archive identity has not been independently paired with each storefront. No Steam transfer or game/save/MP acceptance follows.

## Region: eight compiled names, including three reserved names

The native QWORD name-pointer array at **`5199830`** contains exactly these eight entries in the inspected converters:

| Runtime ordinal | Name | Current `datasets.xml` item Id |
| --- | --- | --- |
| 0 | Meta | 0 |
| 1 | Moderate | 1 |
| 2 | Colony01 | 2 |
| 3 | Arctic | 3 |
| 4 | Africa | 4 |
| 5 | Mod1 | 9 |
| 6 | Mod2 | 10 |
| 7 | Mod3 | 11 |

`213A950(string*, defaultWORD)` compares `[NONE]` separately, returning WORD `FFFF` for it. Otherwise it loops over **exactly eight** native names and returns the matching zero-based ordinal. An unknown name returns the caller's supplied default WORD. This path does not parse a decimal Region item Id or dynamically consult the dataset's Items collection.

The reverse helper **`213AA00(outputString*, valueWORD)`** uses an **unsigned WORD comparison** for values 0..7, then returns `invalid` for `FFFF`, `count` for 8 and formatted `unknown(%i)` otherwise. Its formatting of an unknown value is not a registration mechanism.

This table has a concrete asset reader: **`22A9CE0`** reads named XML field **`TemplateRegion`**, passes its string and the previous WORD at record `+42` to `213A950`, then writes the converted WORD back to `+42`. Other fields in this same record have their own converters. Thus a `TemplateRegion` value `Mod1` becomes runtime 5 here; copying XML Id 9 into the native WORD would not represent the same value.

Appending a hypothetical `Mod4` to the XML category alone does not enlarge this reader's eight-entry search. In contrast, the three existing Mod names are positively present in the executable and recognized by this path. Whether a new region's complete content, session setup, UI, fixed arrays and persistence work with one of those slots is a separate consumer audit.

## ItemAllocation: 43 compiled names and twenty reserved ordinals

The native array at **`52CD630`** contains 43 QWORD name pointers: `None` through `AarhantShip`, then `Mod1..20`. Its sequence matches the current dataset's item order, including differences from printed item IDs.

| Selected name | Runtime ordinal | Current XML item Id |
| --- | --- | --- |
| None | 0 | 0 |
| Headquarter | 5 | 17 |
| Culture | 6 | 5 |
| AarhantShip | 22 | 36 |
| Mod1 | 23 | 37 |
| Mod10 | 32 | 46 |
| Mod20 | 42 | 56 |

Two actual XML readers use this array and a literal **`0x2B` (43)** bound:

- **`2292F00`** reads `Allocation` for an entry with optional `AllocationIcon`. It searches the native names and stores the result in the entry's leading WORD. `[NONE]` stores `FFFF`; an unknown name retains the WORD present before conversion. The current schema explicitly binds this Allocation field to dataset `ItemAllocation`.
- **`2298A30`** reads `ItemTypes` within a record also containing `CategoryAsset` and `ItemCategory`. It tokenizes the string, searches the same 43 names and sets the corresponding bit in the record's mask at `+8`. If ItemTypes is present, this mask is cleared before token processing. Recognized ordinal 23 therefore sets bit 23 for `Mod1`, not bit 37.

The second reader's unknown/`[NONE]` sentinel deserves an instruction-level qualification: it forms WORD `FFFF`, **sign-extends that WORD to -1** at `2298BCF`, compares against -1 at `2298BD3` and skips the bit write. It does not treat the decompiler's apparent 65535 as a valid mask index. A separate unsigned bound at `2298BDB` rejects non-sentinel indices at or above 43 before the bit operation. For admitted values 0..42 the selected storage is one QWORD; that physical 64-bit width does not expose 21 additional recognized names.

Name comparison uses the same byte-normalization helper `51370` on the two characters. This audit preserves that concrete comparison rather than assuming every enum reader shares one case policy. Exact native names are the portable content spelling.

Appending a new allocation name to `datasets.xml` does not add it to either native search or change either literal bound. Existing `Mod1..20` are already accepted names and distinct mask bits in these readers. Complete item eligibility, socket compatibility, filter application, icons/UI and persistence still require their relevant consumers; name acceptance alone is not feature-wide certification.

## What was and was not found about a dataset-file loader

A bounded search of the exact PE's ASCII/UTF-16LE bytes and existing indexed direct string references did not find literal `datasets.xml`. The ASCII fragment `datasets` that was found belongs to native RTTI spelling `Peer@datasets`, not an observed filename-open call. Indexed `PlayerCounterDataSet`/`datasetCounts` references are gameplay counter leads, not proof of a universal dataset registry.

This is explicitly **not a no-loader proof**: a resource could use a constructed path, compiled asset format, hashes, indirect registration or another module. No universal file-loading conclusion is drawn from those absent references. The positive result is narrower and stronger: the specific Region and ItemAllocation readers above actually dereference original PE name arrays with fixed bounds and return their table positions.

The next boundary for an arbitrary category is consequently its actual name/ID converter, storage representation and downstream indexing. A data-driven GUID table or additional asset is a different namespace from adding an enum member. No general dynamic-enum counterexample or generic unlimited extension API was established in this continuation.
