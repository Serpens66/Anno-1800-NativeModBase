# AttackType and AttackableType: additional Mod entries

This specification concerns additional entries in the two existing combat categories, using their existing table-driven behavior. Its concrete implementation target is **five additional values per category**: AttackType count A=11 and AttackableType count T=10. It does not introduce new weapon mechanics, movement layers or targeting modes. New types need native vocabulary, layout, validation and consumer changes together; editing datasets.xml alone does not provide them.

Exact evidence is original Ubisoft Anno1800.exe21.35902.2.34203, SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred image base140000000. Addresses are RVAs, offsets and structure sizes hexadecimal; category counts and ordinals are decimal unless prefixed0x. Sources are user-supplied exports through [local setup](../setup.md). The [machine receipt](../reference/combat-enum-extension-20261215.json) pins sources, original bytes and selected read-only Binary Ninja evidence. This is static native research; no enum, mod, host, game file, save or multiplayer state was changed.

## Reading order and exact coverage

1. This chapter defines identity, all authoring bindings, the +5 profile and coordinated installation requirements.
2. [MilitaryFeature owner layouts](combat-enum-owner-layouts-20261215.md) covers the shared arrays, masks, defaults, inheritance, clone, teardown, EH and following-field dependencies.
3. [AttackType consumers](combat-attacktype-extension-20261215.md) covers source-type production, target permissions, AI restriction sentinels, danger registration and specialized branches.
4. [AttackableType consumers](combat-attackable-extension-20261215.md) covers target-type production, filtering, danger lookup, eligibility, owner lifecycle and inspected archive routes.

The earlier [combat-limit audit](enum-consumer-limits-20261215.md) remains exact historical evidence. This follow-up expands its incomplete owner/consumer front, including a separate top-level MilitaryFeature array and a new AI ALL-domain conflict. Other enum categories have their own [specification](enum-extension-specification-20261215.md); its ParticipantID masks and sentinels are different domains.

## Existing identities and append model

| Category | Dataset ID | Native ordinal: name / printed XML ID |
| --- | --- | --- |
| AttackType |2082|0: Warship/0; 1: HunterAirship/1; 2: BombardierAirship/5; 3: HarbourTower/2; 4: Flak/3; 5: Seamine/4|
| AttackableType |2079|0: Ship/0; 1: Airship/1; 2: HarbourBuilding/2; 3: IslandBuilding/3; 4: Seamine/5|

Compiled name tables52BB808 (six pointers) and52BB7E0 (five pointers) independently confirm these native orders. The tables are adjacent: appending to52BB7E0 in place would overwrite AttackType names. Preserve all old names, ordinals and IDs; relocate/replace the coordinated tables rather than borrowing adjacent data. Their consumers include image-base-plus-RVA indexed operands, which are missed by a RIP-only xref query. A replacement must satisfy each actual addressing form and keep strings/table storage alive through their last native use.

Neither category currently contains Mod names. Illustrative appended Mod1..Mod5 occupy AttackType ordinals6..10 and AttackableType ordinals5..9. These names and printed IDs are implementation assignments, not registrations made by this research. Attackable XML ID4 is absent, while native ordinal4 already means Seamine; the gap is not a free native slot. Do not equate asset GUIDs, printed dataset IDs, native ordinals and mask-bit positions.

Both asset Choice fields are WORDs; `FFFF` represents the empty/invalid choice in the inspected paths. It is not an extra name. BasicAttackType is a field using AttackType, not a third dataset. Preserve unknown/missing-token behavior as well as explicit `[NONE]`. Choice parsers can retain a preloaded value for unknown input; flags parsers skip an unknown token. Those are different contracts.

## All nine authoring bindings

| Property/path | Category | Physical/semantic role |
| --- | --- | --- |
| Attackable/AttackableType |AttackableType|Choice WORD+10 in ToolOne property13B; AllowEmpty=1.|
| Attacker/BasicAttackType |AttackType|Choice WORD+10 in ToolOne property13C.|
| MilitaryFeature/CanAttackTable |AttackType|A inline rows, each containing three target-category masks.|
| MilitaryFeature/CanAttackTable/CanDamageTargetedAttack |AttackableType|First DWORD target mask in each row.|
| MilitaryFeature/CanAttackTable/CanDamageTargetedAutoAttack |AttackableType|Second DWORD target mask.|
| MilitaryFeature/CanAttackTable/CanDamageUntargeted |AttackableType|Third DWORD target mask.|
| MilitaryFeature/DangerTable/InfluencedDangerLayer |AttackType|A WORD mappings, item field InfluencedLayer.|
| MilitaryFeature/DangerTable/RespectedDangerLayer |AttackableType|T WORD mappings, item field RespectedLayer.|
| MilitaryFeature/InfluencedDangerLayer |AttackType|Separate A WORD mappings, item field Layer.|

The last row must not be collapsed into DangerTable. Both are parsed, defaulted and copied independently. Their mapped values belong to the separate DangerLayer category (Ground/Air); additional attack categories do not themselves require more movement/danger layers. The selected danger consumers admit only those two layers; `[NONE]` suppresses a valid layer on those paths.

## Source defaults and balancing are part of the feature

Both properties.xml and propertiespc.xml author Ship as AttackableType default and Warship as BasicAttackType default. Native construction alone does not establish those effective defaults: the binders reset/inherit first and the common default-input stage applies source defaults. In particular, do not claim that every constructor initializes its Choice WORD.

MilitaryFeature has separate DefaultContainerValues: empty CanDamage flags, Ground for both nested danger element defaults and Ground for the separate top-level Layer default. Missing containers, inherited rows and explicit-empty flags must retain their native distinctions. GUID140999 MilitaryBalancing is the only explicit MilitaryFeature asset in each complete supplied asset scan. It overrides CanAttackTable and DangerTable, but not the separate top-level array.

The main assets.xml and assetspc.xml exports are separate sources. Their CanAttackTable differs, including BombardierAirship and Flak untargeted permissions. The data packet preserves both exact sparse tables; it does not invent a merged effective runtime table or assume PC-suffix precedence. The main table's Flak untargeted mask includes Ship/HarbourBuilding/Seamine despite targeted masks containing Airship. Existing native modes and item routes explain why target and ordinary-fire behavior must be audited separately.

Adding an AttackType requires its row and deliberate danger mappings. Adding an AttackableType also requires permissions in **old** attack rows if old attackers should hit the new category. An appended target is not included in an existing mask automatically. An empty new row supplies no permissions. A new category does not inherit special Flak, airship, harbour, island or mine rules merely because a related asset uses it.

Complete finite source coverage is retained: all nine schema references; both default/template families;96,102 unique GUIDs in assets.xml and85,668 in assetspc.xml;935 and422 explicit type tags independently crosschecked against source text. Source-only BaseAssetGUID/template lookups are qualified separately from native property composition.

## Concrete +5 capacity profile

| Contract | Vanilla | Five additional entries per category |
| --- | --- | --- |
| AttackType vocabulary/count |6|11; ordinary new ordinals6..10|
| AttackableType vocabulary/count |5|10; ordinary new ordinals5..9|
| Asset Choice width |WORD|WORD unchanged; FFFF remains outside ordinary values|
| CanAttack row |Three DWORD masks,0xC bytes|Same three DWORDs:10 target bits fit one word|
| CanAttackTable total |6*0xC=0x48|11*0xC=0x84|
| Nested danger mapping payload |6+5 WORDs=0x16 bytes|11+10 WORDs=0x2A bytes|
| Separate top-level mapping |6 WORDs=0xC|11 WORDs=0x16|
| MilitaryFeature inline owner |0x168|One coherent derived layout is0x1C8; see exact formulas and all moved fields in the owner chapter.|

Five new values fit the existing Choice and mask widths. They still require the complete count-dependent changes. There is no reason to widen the three masks just for this target. More AttackableType values can physically fit until T=32, but the27 unused original bits are not already registered, tested or automatically usable. T>=33 changes mask width, row stride, mask-column offsets and all mask copies/readers; that is an additional physical-width stage outside the requested +5 profile.

AttackType is an outer row/mapping domain, not the width of those target masks. Its storage grows with A independently of T. Selected signed WORD indexing supplies a necessary local nonnegative-ordinal limit below32768; a WORD does not certify65535 usable values. This audit provides count-parametric layout obligations and concrete A11/T10 contracts, not an arbitrary global maximum or gameplay acceptance of larger counts.

## Coupled consumer requirements

CanAttack13B14C0 independently validates source type, target type and mode. Change source/target domains and row addressing coherently; retain the six-value **mode** domain. Its source resolver13B1770 can substitute existing Seamine5/BombardierAirship2 for item/component routes. Extending ordinary configured types does not add another resolver mechanism.

Military AI1078540 interprets a restriction above5 as ALL. Its callers pass FFFF for ALL and4 for a Flak-specific subset. New normal type6 must become an equality filter while FFFF must remain ALL. Updating only enum parsing or CanAttack would therefore be incomplete. The AttackType dossier supplies the parameter and caller chain.

Danger registrationCFB3D0 reads the nested influenced mapping at MilitaryFeature+58+2*type and validates type<=5 plus layer<=1. Target danger helper13B1E90 reads the nested respected mapping at+64+2*targetType and validates type<=4 plus layer<=1, then emits a distinct four-byte layer/ParticipantID descriptor. The source and target mappings both move with the owner. Its layer byte and ParticipantID are not the two attack enums and do not grow with them.

Other explicit old-type branches remain explicit: harbour/mine handling, AI source restrictions and selected Flak/airship descriptor policy are not generic registrations. Preserve existing behavior; document which ordinary branches a newly configured type takes. Do not globally replace every literal5/6 or add new names to unrelated Ship/ItemAllocation vocabularies sharing a string such as Warship.

In particular, automatic candidate constructionCF7B40->CF7030 requires asset property13D for types1/4 and excludes it for other types, through the positively joined descriptor/composite/CAF250/7B5320 chain. New types6..10 take the latter family unless explicitly assigned to an existing air-search family. An air bit in CanAttackTable alone does not provide automatic air candidates. AI producer18C9110 separately classifies existing HarbourTower3/Flak4 for defense caching; its regional arrays are not AttackType arrays. Both classifications must be deliberate in an extension's type-policy manifest.

## Initialization, lifetime and compatibility

The category mapping/capacity must be immutable and installed before the first affected property/default/asset or derived consumer is created. The common [ToolOne audit](enum-toolone-initialization-20261215.md) and the owner chapter identify actual parsing/default stages. This is not a claim that the current host already exposes an early enum-registration API.

An implementation manifest must pin the supported EXE/data hashes, ordered old/new names and IDs, A/T counts, all native table references, Choice/flag/count sites, owner allocations/layouts, defaults, clone/copy/destructor/EH and affected consumers. Plan both categories together because they share MilitaryFeature. NativeModBase must own physical operations under its [host contracts](native-modbase-development.md); no consumer pointer/write/trampoline API is introduced here. Reject partial installation and conflicting capacities before exposing new values.

The selected ToolOne alternative archive slots are trivial for these three owners; inspected runtime routes reconstruct or consult asset configuration rather than establishing a new persisted combat-Type field. These are specific positive codec inventories, not a whole-game claim of XML-only storage. Preserve old identity semantics and define deterministic peer/save compatibility. Actual extended saves, peer disagreement, reload generations and runtime cache reconstruction need implementation acceptance.

No separate persistent-ID table for these two combat categories is positively established by this audit. The compiled name readers and exact property/runtime archive operations are the demonstrated contracts. Do not copy UniqueType's distinct persistent-ID patch list merely because these categories are also enums; keep source dataset IDs stable without inventing an additional native table or codec address.

Required acceptance includes all old types and each new type, old/new reciprocal permissions, every mode and source override, explicit-empty/unknown/missing input, inherited/default rows, cloned owners, factory/clone failure cleanup, affected tail fields/UI, AI ALL versus a specific new restriction, both danger layers and NONE, save/reload and supported multiplayer. Also reject an unsupported build and mismatched registration manifest. None of those modified-game outcomes was tested in this documentation-only task.

## Evidence boundary

The category dossiers, owner chapter and machine ledgers distinguish actual type consumers from other fields of the same properties. Original whole-EXEC direct-transfer and encoded-table fronts supplement the curated index and selected complete BN exports. These are finite reproducible native audits, not a mathematical exclusion of every indirect/protected alias or every future build. Producer/copy-only state is retained without inventing a gameplay reader. Historical chapters/receipts and the435-function curated catalogue remain unchanged.

The [validation receipt](../reference/validation/combat-enum-extension-20261215.json) records the current schema/artifact/original-byte checks, explicit vanilla and A11/T10 layout arithmetic, read-only view cleanup and documentation structure findings. A passing integrity check supports the evidence identities; semantic interpretation comes from the original chains documented above, and modified-game acceptance remains separate.
