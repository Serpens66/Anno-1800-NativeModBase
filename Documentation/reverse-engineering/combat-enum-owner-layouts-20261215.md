# Combat enum extension: shared native owner and defaults

Read with the [extension specification](combat-enum-extension-20261215.md), [AttackType](combat-attacktype-extension-20261215.md) and [AttackableType](combat-attackable-extension-20261215.md) dossiers. The concrete profile is A=11 AttackTypes and T=10 AttackableTypes. Exact original Ubisoft EXE SHA256 is `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base140000000. RVAs, offsets and sizes are hexadecimal; counts/ordinals are decimal. The [receipt](../reference/combat-enum-extension-20261215.json) pins complete selected BN exports, original owner ranges, metadata and source packets. No native body or modified game was executed.

## Native owners and vocabulary surfaces

| ToolOne selector | Owner | Original size | Enum-bearing fields |
| --- | --- | --- | --- |
|13B|Attackable|B8|AttackableType WORD10; the separate dossier owns its vector/clone/reset/lifetime details.|
|13C|Attacker|B0|BasicAttackType WORD10; other Attacker fields retain separate semantics.|
|1A8|MilitaryFeature|168|Inline CanAttack rows10, nested danger mappings58/64, separate top-level influenced mapping114.|

Five extra entries leave the first two Choice fields WORD-wide and do not by themselves grow those two owners. MilitaryFeature does grow under an inline design. Runtime Attacker13C and Runtime Attackable13B have other sizes/layouts; do not treat their+10 as the ToolOne Choice field. Getter200A4E0/200A3E0 resolves an asset data property. MilitaryFeature getter20110E0 resolves selector1A8.

The compiled AttackableType name table52BB7E0 contains five QWORD pointers; AttackType52BB808 contains six. A whole original EXEC encoded-displacement search across all eleven slots plus the hash-matched indexed RIP front yields ten admitted encoded table accesses and six RIP references. Their five concrete owner groups are20658B0,2067D60,22BC010,22BCFA0 and22BE4D0. These generated operations independently contain token/name counts and validation. Ordinary name/string-pointer equality is insufficient to identify a codec: the separate Warship pointer at52CD6A0 belongs to a different ordered vocabulary context, not this six-name table.

The expanded slot-literal search also finds raw52BB7F0 at18894C85 outside pdata. Original bytes from18894C75 show arithmetic `MOV R14D,52BB7F0; ADD R14D,R11D; ...`, then restoreR14; there is no direct name-table memory operand in this prefix. It is retained as an arithmetic/raw discovery candidate, not another admitted table reader or a global encoded-alias exclusion. The exact raw pointer search finds no preferred-VA pointer to either table base; that is not an indirect-reference absence proof.

## MilitaryFeature allocation, dispatch and inherited source

Factorycase1FEB743 allocates168 and constructs22BDCF0. The installed vtable52E3718 has delete22BDE00, XML+8=22BE4D0, alternative archive+10=4EE00, reset+18=22BDF30, four false leaf slots783C0 and clone+40=22BF7F0. Clone allocates168, constructs22BDCF0 and deep-copies through22BF840. Deleting22BDE00 invokes22BDE40 and sized-frees168 when its low delete flag is set.

4EE00 is `C2 00 00`, a return with zero stack-pop adjustment; it does not set RAX=0. Its complete local body does not serialize these arrays. The common [alternative Values archive route](enum-toolone-initialization-20261215.md) still owns outer collection/template semantics; a trivial individual slot is not proof that the entire game has no relevant archive/cache behavior.

The current/baseline-property resolver22BF770 jumps to77478B0. That body resolves MilitaryFeature through the current asset's+40 baseline and, if necessary, the following baseline; it can return null. Reset and XML use the resolved property as inherited source. A raw pointer match to this helper in another section does not establish a new callback or archive route.

Constructor22BDCF0 creates six0xC CanAttack elements at10, nested danger arrays at58, four DWORD TakeOverTier elements at90, six WORD top-level layer elements at114, vector header120/128/130 and three DWORD ammo elements138. Its scalar/member initialization is partial; XML invokes virtual reset before overrides. Do not equate allocation, construction, reset and effective source defaults.

## Original layout and a coherent A11/T10 inline layout

The following is a derived candidate ABI retaining original field order and alignment, not an installed C++ struct or host API. Let C=0xC (three DWORD masks, because T<=32), D=0x10+C*A, S=align8(D+2*A+2*T), L=S+0xA4, V=align8(L+2*A). Preserve the original scalar block70..113 at S, the top-level layer array at L and the original tail120..167 at V. New total size is V+0x48. The alignment rule is explicit and must match every emitted native access.

| Field/group | Vanilla | A11/T10 candidate |
| --- | --- | --- |
| CanAttack row0 / row stride |10 / C|10 / C|
| CanAttack row count / bytes |6 /48|11 /84|
| DangerTable base / influenced WORDs |58 /6|94 /11|
| Respected WORD array base / count |64 /5|AA /10|
| End of nested danger payload |6E|BE|
| Scalar block begins / ends before top layer |70..113|C0..163|
| Separate top-level influenced WORD array |114..11F,6|164..179,11|
| BombardementTargetModes begin/end/capacity |120/128/130|180/188/190|
| AmmoGUIDs, independent three-DWORD domain |138/13C/140|198/19C/1A0|
| UI few/many projectile thresholds |144/148|1A4/1A8|
| CombatMarkers Water/Terrain packed colors |14C/150|1AC/1B0|
| BombardementFlyoutCooldown QWORD |158|1B8|
| BombardementPreviewTimeOffset QWORD |160|1C0|
| Total owner allocation |168|1C8|

Thus the scalar block moves by50, while the vector and later fields move by60; a uniform displacement increment is wrong. The nested WORD arrays have independent A/T counts. The top-level array adds another A dependency and pointer alignment before the vector. Other coherent representations are possible, but a side table does not automatically redirect unchecked readers, copies or stored member addresses.

Do not grow independent dimensions: TakeOverTier remains four DWORDs at original90, AIBombardementTypes remains three DWORDs at original138, TargetModes remains a dynamic GUID32 vector, CanAttack modes remain six operations, and mapped DangerLayer remains Ground/Air. Masks describe AttackableType bits, not AttackType bits.

## CanAttack rows, defaults and flag parser

22BE4D0 selects CanAttackTable and iterates six named rows. It copies inherited/default DWORDs into10+row*C, validates each row name against six and invokes22BC010 for a present row. Each mask field has its own token loop over five names, its own valid-bit bound and DWORD clear/write. Original22BC19D sign-extends the WORD candidate; FFFF skips the bit. The separate invalid-position branch reaches22FDB0. Unknown tokens do not become new ordinals merely by occurring in XML.

22BC010 tests field presence before clearing. A missing CanDamage field preserves the row's copied mask; a present empty value clears that field to zero. `[NONE]`/unknown tokens contribute no bit. Preserve all three independent branches and mask-column offsets0/4/8. For T10, only logical vocabulary/validation changes; no new mask words are needed.

Row-default getter22BC9A0 lazily initializes the12-byte record6426570, guard6426568. Default-input reader22BD8C0 clears QWORD0 and DWORD8 and calls22BC010. This original width matters: inferred pointer-type Pseudo C can resemble two QWORD writes, but original22BD8ED/22BD8F0 writes8+4 bytes, not16. The following guard642657C is not part of this row. The T10 row keeps the same12-byte storage; do not invent a required row-default relocation for this profile.

Reset22BDF30 fills six rows from that effective default when no inherited source exists. With a parent it copies all eighteen old DWORDs, using an unrolled six-row block. Clone22BF840 has another independent unrolled copy. Updating only XML's loop leaves both operations incomplete for A11.

## Nested danger arrays and global default collision

22BCEE0 constructs six influenced WORD elements at relative0 and five respected elements at relativeC, then22BD210 resets them from scalar effective defaults6426580 (initialFFFF) and6426588 (initial0). The common source-default reader subsequently sets/overrides these scalars from ContainerValues; the supplied XML authors Ground for both. Initial built-in values are not a substitute for that input stage.

22BCFA0 independently enumerates the six AttackType names and five AttackableType names. Their element binders22BCA30/22BCC90 parse **DangerLayer** through the separate names at50BF5D8. These names/counts do not grow with A/T. Absent named rows retain copied defaults or inherited elements.

22BD330 is a real outside-pdata copy leaf, not a missing C++ owner: bounded original CFG22BD330..22BD3DC returns after independently copying six and five WORDs. Its unrolled transfer counts, respected-array baseC and both strides require the new geometry. The same copier is used by XML and inherited/clone operations.

Danger-default getter22BD3E0 owns record6426590: six WORDs at6590, five at659C, initialized through22BD210. Atexit4E9D8F0 destroys5 and6 elements at those bases. **The next guard is64265A8**, established by next-default getter22BD4B0, followed by scalar64265AC. Growing the old0x16-byte payload to0x2A in place would overwrite that next default. Relocate/reserve a coherent new record and redirect its getter, initialization, both array bases, default input, copies and teardown; preserve unrelated guards/scalars.

22BD8C0 processes DangerTable/ContainerValues and overrides InfluencedLayer/RespectedLayer defaults, resets the whole default record and parses explicit nested rows. Default-row copying therefore precedes sparse overrides. Registration must be ready before this default stage, not only before later asset construction.

## Separate top-level mapping and remaining owner fields

MilitaryFeature/InfluencedDangerLayer is a second A-WORD array at114, whose element reader22BD520 reads the field Layer. Its scalar default getter22BD700 returns64265B4, guard64265B0;22BD8C0 initially zeros/overrides that scalar. Constructor, no-parent reset, inherited reset, clone and XML have separate six-element operations. A11 extends each count/copy; the scalar default itself remains one WORD. Do not accidentally replace these values with the nested influenced mapping.

No runtime reader for this separate114 array is positively admitted by the finite complete typed MilitaryFeature getter/common-accessor frontier. It remains a real generated authoring/default/copy contract and must be preserved/expanded. This is not an unused guarantee or permission to reuse its storage. The actual nested danger consumersCFB3D0/13B1E90 are independently established in the category dossiers.

The following-field packet disposes all31 canonical typed-getter owners (36 direct sites), with CFB3D0/13B1E90 delegated to those dossiers, plus the two common22BFBA0 callers. Important actual accesses are:

| Consumer group | Original fields that move; preserve actual width/domain |
| --- | --- |
| Takeover/gameplay/notifications |B05AA0 notificationB4; B0A4B0 QWORD80; B0A7C0 FLOATCC; B11990 QWORD88; B11A40 notificationB8/BC/C0 and QWORD80; B11CB0 notificationB0; B12B50/B147B0 QWORDD0; B12C60 threshold110/chances74/78/notificationsA8/AC; B14440 DWORD70.|
| Morale/flyouts |CE7F20 DWORD90+4*TakeOverTier; CE8690/CE97B0 flagsF8 (DWORD field, selected BYTE read); CF2F50 QWORD158.|
| Target modes/projectiles |27DD10 vector120/128 with GUID32 elements;10810D0 AmmoDWORD138+4*AIBombardementType via22BFBA0;2465BF0 signed DWORD144/148 to FLOAT.|
| Combat preview/colors |D0BFE0/D0C400 QWORD160 through recovered stack aliases;13B2330 packed DWORD14C/150.|
| UI/text/healthbar |1764E10 DWORD74;23B8050 QWORD108;23F5D90 QWORD80;2F01610 FLOATC4/C8;2F01680 FLOATD8/DC/E0/E4/E8/EC and DWORDF0/F4;2F02630 FLOATD8/DC/E0/E4;6A1C5F0 FLOATA0/A4.|

AFE5B0 uses the getter as a property-presence test.22BFBA0 and77478B0 forward/return pointers. D0BFE0's separate LEA+138 is based on another object, not this Ammo array; stack-local offsets160 are not automatically this field. Widths/bases were independently checked, including accesses a linear alias scan misses across branches or stack spills. Do not patch every equal displacement.

## Normal and exceptional lifetime

22BDE40 destroys the three ammo elements, vector120 through94E00, top-level WORD array114, TakeOverTier array90, nested respected/influenced arrays64/58 and CanAttack rows10. New native member bases/counts must agree even for POD arrays passed through compiler iterator helpers. The vector owns heap data; additional enum words do not introduce new resource-owning element destructors.

Original FH4 metadata for nine selected ctor/delete/dtor/clone/copy/reset/parser/default owners identifies29 action targets. Complete selected BN functions and independently decoded action prefixes preserve their actual saved-owner frames. Factorycase1FEB743 enters state424 while allocation is outstanding; its action4D840B0 sized-frees168 from saved frame+C0. That action is unique to this state in the decoded factory map. Clone's4D9D2F0 similarly sized-frees168 from frame+40. Update both with the selected owner size; unrelated shared frees must remain unchanged.

Other cleanup actions address constructed arrays or the owned vector from a saved owner; their member bases/counts must follow the new layout. Frame-relative FH4 object offsets are not object-member offsets. If replacement code changes stack frames or saved members, migrate unwind/frame metadata too. Selected action-entry prefixes end at a tail jump/return and are labelled as such; they do not prove every branch of an unrelated handler. No exception path was executed.

## Installation and verification implications

The whole-EXEC direct-transfer census covers47 exact transfers to getter20110E0, constructor22BDCF0, copier22BF840, leaf22BD330, row parser22BC010, nested parser22BCFA0 and default reader22BD8C0. All47 are independently on original unwind instruction boundaries. This supports the concrete caller set and excludes new raw outside-pdata transfers for those exact targets; it is not an indirect whole-program proof.

Coordinate A/T vocabularies, logical bounds, default stages, allocation sizes, both danger arrays, the top-level array, following-field readers, copy/clone/dtor/EH and actual permission/danger/AI consumers before first use. Freeze the selected representation throughout property destruction and supported reloads. New IDs and a host-owned early registration mechanism remain implementation artifacts, not APIs created by this documentation.

The A11/T10 candidate is fully explicit about native storage obligations. It is not game/save/MP acceptance. Required later tests include sparse versus empty/default input, both inherited/default paths, every new row/target bit, normal and failed construction/clone, UI/takeover/projectile tail behavior, reload and deterministic peer mappings. Supporting T>=33 requires another physical-width audit; this chapter intentionally does not advertise an arbitrary mask capacity.
