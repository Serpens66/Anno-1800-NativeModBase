# ModuleParentType and BuildingUnique: exact enum fields

This documentation-only audit addresses the report that automatic parent selection from the construction menu works with Hacienda/Dockland but fails for a matching Mod9 parent/module, while the parent remains unique per island. It closes the enum/schema/parser/copy boundaries; construction-menu selection and the live uniqueness registry are separate consumers. No fix, data change, game run or working Mod9 configuration is claimed here.

## Evidence scope

All RVAs refer to freshly hashed Ubisoft image `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, base`140000000`. Binary Ninja Free6.0.10905 supplied complete selected Pseudo C; the Building parser was paged to its reported1522-line end. Capstone independently decoded original PE bytes. Current datasets.xml, properties-toolone.xml and properties.xml were freshly hashed. The [receipt](../reference/module-parent-enum-fields-20261215.json) records sources, native table contents, field witnesses, exports and limits.

Raw evidence is local under `ModDrafts/ModuleParentType-20261215/out/fields/`; [configuration](../setup.md) resolves supplied paths. This extends [enum-codec contracts](enum-codecs-20261215.md). Historical chapters/receipts remain exact. No original native function execution, Steam transfer, save/restore, multiplayer or gameplay reproduction was performed.

## The two properties share an enum, not a field

Current schema declares:

| XML field | Owning structure | Schema |
| --- | --- | --- |
| Building/ModuleParentType | Building property on the module asset | Choice, DataSet **UniqueType**. Description says construction-menu building should automatically select the area-unique parent. |
| BuildingUnique/Uniques/Item/UniqueType | One entry in BuildingUnique's vector on the qualifying building | Choice, DataSet **UniqueType**. |
| BuildingUnique/Uniques/Item/UniqueScope | Same vector entry | Choice, DataSet **UniqueScope**. |

ModuleParentType is not a BuildingModule field and is not itself the list that enforces uniqueness. Equal enum labels can feed different native readers at different times. The inspected schema does not declare either field as Flags. Current property defaults use **None** for ModuleParentType and for both fields of the default uniqueness element.

The literal enum entry is **Mod9**. “UniqueType Mod9” can describe its category and name, but a literal XML string **UniqueTypeMod9** is not present in the compiled table. Unknown strings follow the fallback contracts below; this spelling distinction is conditional guidance, not the reported bug's established cause.

## Name, XML Item Id and native ordinal

Dataset **UniqueType** has family Id427 and38 supplied items. Native pointer table **`52BF130`** contains the same38 names in this order; both selected asset parsers use its positions as ordinals:

| Name | datasets.xml Item Id | Native ordinal stored by the inspected parsers |
| --- | --- | --- |
| None |0 |0 |
| Dockland |36 |10 |
| Hacienda |39 |13 |
| Mod1 |45 |18 |
| **Mod9** |**53** |**26** |
| Mod20 |64 |37 |

The full comparison is in the receipt. Mod9 is already a compiled supported name, not a newly invented39th item. It is not stored as53 at these boundaries. The noncontiguous XML IDs therefore must not be used directly as observed array indices or bit positions without another consumer-specific mapping.

UniqueScope family Id1866 has four names and native ordinals: **None0, Area1, Session2, Game3**. Their supplied XML item IDs also happen to be0..3. The area-specific uniqueness contract is selected by the separate scope field; it is not encoded by a special Mod9 flag.

## ModuleParentType parses into a complete WORD

Building parser **`20775A0(record*, reader*)`** reads named **ModuleParentType** through `77B40`, then calls **`213DFA0(string*, defaultWORD)`**. Original instructions at`2078D86..2078D98` are:

    load default from WORD [BuildingRecord+150]
    call 213DFA0
    store AX into WORD [BuildingRecord+150]

Typed asset getter **`2007CE0`** resolves property ID`114` hex; it is the inspected Building record getter. Offset`+150` belongs to that asset record, not a live GameObject, a BuildingUnique vector element or its registry entry. IsCreativeModeOrnament is the next separate field at`+152`.

`213DFA0` tests special string **[NONE]**, then scans all38 names at`52BF130`. A recognized Mod9 returns ordinal26. An unknown string returns the supplied prior/default WORD; `[NONE]` returns`FFFF`. Ordinary name **None** is ordinal0 and is distinct from the invalid`FFFF` sentinel. No numeric-string conversion or bitmask combination is established in this parser.

The inverse converter **`213E050`** accepts unsigned ordinals0..37 and returns the corresponding name, recognizes`FFFF` as **invalid**, and38 as **count**. Mod9 is inside its normal range. No eight-bit narrowing, shift or flags construction occurs on the examined ModuleParentType parse/store path.

## Separate BuildingType gate: ordinal6 means BuildingModule

The same Building asset record has **BuildingType WORD`+10`**, parsed earlier in`20775A0` and assigned at`2077728`. Its separate eight-name table`52BB910` is Other0, Residence1, Factory2, Mine3, Logistic4, Public5, **BuildingModule6**, Warehouse7. Thus a construction consumer testing this record's WORD`+10 == 6` is checking **BuildingType::BuildingModule**. It is not checking UniqueType6, ModuleType6 or the ModuleParentType field. UniqueType ordinal6 instead names WorkforceConnector. The two tables and fields must retain their owning enum domains even though both are WORDs.

## BuildingUnique uses two WORDs per vector element

Element parser **`207A460(element*, reader*)`** independently reads **UniqueType**, compares against the same38-name table and stores the matched ordinal into **WORD`+0`** (`207A5BB`). It then reads **UniqueScope**, compares against four names at`52BF100`, and stores **WORD`+2`** (`207A6E6`). Both unknown-name paths retain their corresponding previous/default value; `[NONE]` selects`FFFF`.

Consequently a successfully parsed main-building entry `{Mod9, Area}` is the four-byte value `{WORD26, WORD1}`. The module's successfully parsed ModuleParentType is the separate WORD26 at Building record`+150`. These values can be compared without translating XML Id53 at the parser boundary. This does not prove which live registry or construction state the later comparison uses.

Container parser **`207A960`** has vector begin/end/capacity pointers at BuildingUnique record`+10/+18/+20`. Each element is four bytes. Its selected **InheritedIndex** path checks the requested inherited index against `(inheritedEnd-inheritedBegin)/4` and uses `inheritedBegin +4*index` only when admitted. Otherwise it obtains the default element from **`207A7A0`**.

Before applying each element's XML fields, the available-capacity path copies **both full WORDs** from this source, advances end by4, then calls`207A460` on the new element. Original`207AD7E..207AD8E` establishes the two loads/stores and four-byte stride. The growth path calls`20A0A40`; its complete allocator/copy implementation is not expanded in this dossier. Default helper`207A7A0` initializes its four-byte record at`641D5C4` to zero, corresponding to `{None,None}`. The selected inherited/default copying therefore does not convert Mod9 into a byte, mask bit, XML ID or another enum family.

## What these boundaries exclude, and what they do not

For the exact supplied category and the recognized name **Mod9**, neither inspected parser excludes its ordinal26. Both preserve it in16 bits, and the reviewed vector-copy path preserves both16-bit fields. A generic assertion that “Mod9 is beyond the enum parser” or that ModuleParentType is a32-bit flags field is contradicted by these inputs and instructions.

This does not certify every downstream container, key, mask, registry or UI decision. A later consumer can still impose its own scope, state, lookup or category restrictions. The reported successful per-island limit establishes a useful user observation, but it does not prove that the construction-menu automatic-parent reader uses the same lookup path or active state. No complete clone/copy/lifetime census of Building records or every registry entry is claimed.

A focused bug analysis can now compare: effective module Building record WORD`+150`; effective parent BuildingUnique elements including scope; recognized ordinal26 versus any later XML-ID conversion; and the actual construction-menu/area-registry result. Parser equality and uniqueness enforcement are prerequisite observations, not proof that automatic parent selection must succeed. This dossier introduces no repair or consumer policy.
