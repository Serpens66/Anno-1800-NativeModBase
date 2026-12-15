# UniqueType: additional-value implementation contracts

This specification consolidates the exact two schema bindings, independent vocabulary/codecs, dynamic owner lifetimes and connected consumer frontier for additional UniqueType entries. It supplements the [field audit](module-parent-enum-fields-20261215.md), [capacity/codec dossier](enum-uniquetype-capacity-20261215.md), [state chains](enum-uniquetype-statechains-20261215.md) and [component lifecycle](enum-uniquetype-expansion-20261215.md). Historical receipts remain unchanged.

## Evidence and identities

The [new receipt](../reference/enum-uniquetype-specification-20261215.json) pins current original Ubisoft bytes, Binary Ninja exports, exact schema inventory and the newly classified getter frontier. EXE SHA256 is `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, version21.35902.2.34203, image base `140000000`; all addresses here are RVAs. This is static code/data evidence, not an installed extension or game/save/MP acceptance.

The current38 ordinal/name/persistent-ID triples are retained in the [capacity receipt](../reference/enum-uniquetype-capacity-20261215.json). Ordinal18..37 is Mod1..Mod20; first appended ordinal38 would currently mean **count**, not Mod21. IDs are a different mapping: Mod1=45, Mod9=53, Mod20=64. No new name or ID is reserved by this document.

## Complete schema binding set and physical owners

Independent traversal of the supplied properties-toolone.xml finds exactly two fields typed by the UniqueType dataset. The six-file schema/default/template inventory is pinned in the receipt; name strings elsewhere are not silently treated as additional dataset bindings.

| Binding | Physical representation | Native field reader | Default/copy contract |
| --- | --- | --- | --- |
| Building/ModuleParentType | WORD+150 in Building property114, owner0x158 | `20775A0 ->213DFA0` | `2077300` resets from inherited/default record; clone/copy`2079060` retains the WORD. Following CreativeMode field is+152. |
| BuildingUnique/Uniques/UniqueType | WORD+0 in a four-byte row; UniqueScope WORD+2 is a separate dataset | `207A960` outer vector ->`207A460` row parser | Dynamic header at+10/+18/+20; inherited row copies both WORDs; `207A7A0` initializes the container default tuple to zero. |

Current supplied defaults use None. Initialization to zero and subsequent property/default application are different phases. The newly connected container-default route is `2034360 ->1FF13C0 ->207A810 ->7339D40`: name slot`5F059E0` identifies BuildingUnique/property116; the original207A810 entry is a JMP to7339D40. When its **Uniques** node exists, that loader obtains the default tuple, clears DWORD`641D5C4`, then calls the same row parser207A460 on it. Thus the effective default pair can be replaced by XML; the initialized zero tuple is not immutable. Expanded names must be available before this default-reader call as well as before ordinary assets.

Building's factory table entry114 at`1FEFCB8` selects case`1FEA42F`: allocate0x158, construct`20771C0`. Its vtable`52A4E90` has deleting destructor`2077250`, XML reader`20775A0`, reset/inheritance`2077300`, clone/copy`2079060`. Destructor`2077290` releases its dynamic containers; its seven-row unrelated array is not a UniqueType count. A new UniqueType does not itself enlarge Building+150 or this owner.

BuildingUnique's entry116 at`1FEFCC0` selects case`1FEA471`: allocate0x28, construct`207A880`, initialize the dynamic vector header. Vtable`52A50C0` selects destructor`207A8B0`, XML reader`207A960`, reset/inheritance`207A910`, clone`207AEF0`. The clone also allocates0x28 and deep-copies rows through`20A8750`; reset clears the end or copies an inherited vector through the same helper. Destructor releases the vector through`94E00`. Growth`20A0A40` allocates by actual row count, copies both WORDs, and updates begin/end/capacity; it has allocation overflow checks, not a38-row enum capacity. The number of uniqueness rows and the number of registered UniqueTypes are independent dimensions.

For both vtables,+10 is`4EE00` (`ret 0`, zero stack-pop adjustment; it does not initialize the return register), and the inspected postprocessing slots are separate from the XML reader. The common [ToolOne audit](enum-toolone-initialization-20261215.md) distinguishes those dispatches; do not infer a generic cache serializer from slot numbering.

## All established vocabulary and persistence change sites

| Site | Current contract | Requirement when count becomes N>38 |
| --- | --- | --- |
| `52BF130` |38 name pointers in ordinal order | Preserve old entries; provide stable backing for all N names. |
| `512DB20` |38 persistent WORD IDs | Preserve old IDs; append explicitly assigned nonconflicting persistent IDs. |
| `213DFA0(string*,defaultWORD)` | `[NONE]`->FFFF; scan38 names; unknown->prior/default | Scan N; retain fallback and invalid distinction. |
| `213E050(outputString*,ordinal)` |0..37->name; FFFF->invalid;38->count; otherwise unknown(n) | New ordinary38 must return its name; count moves to N and remains outside ordinary values. |
| `207A460(row*,reader*)` | Independent38-name scan for row.Type | Update this generated reader as well; changing213DFA0 alone misses it. UniqueScope's four-name domain remains unchanged. |
| `E191F0` | UniqueType named archive; writer bounded0..37; reader uses converter | Name and bound must agree with N. |
| `E19AE0` | Persistent-ID writer/default lookup bounded0..37; reverse scan38; exact2-byte ID payload | Update both directions and default handling, retaining old IDs and unknown behavior. |
| `E19E20`, `E831B0` | ID/numeric/name and nested compatibility wrappers, selected defaultFFFF | Preserve ordering/default behavior and wrappers; low-WORD numeric admission does not register a value. |
| `E19EC0` and registry archive | GUID32, TypeWORD, OID64 payload; content-sized Area/Session/Game stores | Keep Type as the registered ordinal at this boundary and use the expanded codec mapping. |

The new original-byte encoded-displacement search finds the independent generated access at`207A523` (`imagebase + ordinal*8 +52BF130`). The indexed RIP-relative frontier contains the name converter/inverse/named codec and ID codec. An additional raw E8/E9 relative-transfer scan covers all403,466,752 executable-section bytes for both typed getters, both converters, the row parser and both primary codecs:140 candidates, all140 independently on decoded unwind instruction boundaries, with no remaining outside-unwind raw candidate for those exact targets. This adds the7339D40 default-row caller to the ordinary207A960 caller and confirms the two213DFA0 callers (Building parser and named codec), sole213E050 caller (named codec), and the already audited compatibility wrappers around both codecs. Binary Ninja's **data**-xref query returned zero here; that result is not a code-reference absence proof. The receipt records the different search scopes and the excluded failed queries. No whole-image indirect semantic completeness is inferred from a raw string or pointer search alone.

## Connected consumer frontier

The structural baseline has23 direct BuildingUnique-getter calls in16 unwind-owner ranges. Chained unwind records were resolved to canonical functions before exporting; a mid-fragment address is not a different consumer or a valid decompiler entry. The previously audited registration, reconciliation, removal and repair owners are joined to the newly reviewed front below.

| Owner(s) | Use of UniqueType | Expansion meaning |
| --- | --- | --- |
| `E54970` | Scan dynamic rows; predicate requires nonzero Type and Scope | No38-indexed store; preserve None/empty-row semantics. |
| `E54D90` | Dispatch by Scope1/2/3, invoke generic queries and choose presentation/error values | Preserve scope dispatch; Type remains a WORD key. |
| `E54FB0` | Generic type comparison/query | Not a fixed per-Type array. |
| `1279540` selected expression branch | Whether BuildingUnique vector is nonempty | Does not itself validate a new enum or iterate a38-domain. |
| `207AE70`, `207AF70` | Inheritance/GUID lookup wrappers around getter2007EE0 | Preserve typed property116 resolution. |
| `2856960` | Any row has Type5 = OilHarbor | Specialized semantic predicate; additional Mod values should not match it. |
| `84F000`, `8ADCB0`, `8AE310` | Selected first-row checks for Type14 = AirshipPlatform | First-row and specialized identity behavior remain intact; not generic unique registration. |
| `2EAF4E0` | Selected UI branch scans for Type12 = HighLifeMonument | Not a count bound; preserve vanilla identity-specific choice. |

The Building getter has a larger frontier:103 structural calls in87 canonical owner functions. All selected exports are paginated. An offset+150 census is only a discovery aid: most such fields belong to other types. In the connected Building path, the direct ModuleParentType consumer is the previously audited `E55F10`. Other+150 occurrences in this export set are pointer/vector/UI fields, not that WORD.

In particular, `E92DD0/E95F10/E9B290/26DFBD0/270C740/270E140` obtain property2A4 through **2020CE0**, not Building114 through2007CE0. The factory2A4 ->ctor21F5F70 ->vtable52D7440 ->XML21F64B0 join identifies **Expedition/Captain WORD+150**, parsed by2138410. They are explicitly excluded from the UniqueType site set. Equal displacement and a nearby small enum constant are not sufficient type evidence.

## Registration, scope, commands and load retention

The existing [lifecycle dossier](enum-uniquetype-expansion-20261215.md) establishes the profile component allocation0x78 at component13/property2DD. Its Area/Session/Game headers+18/+38/+58 hold dynamic records. Seventeen profile component kinds are not seventeen UniqueTypes. Participant handler acquisition independently rejects IDs>168; ParticipantID expansion therefore affects this path even when UniqueType's own containers are flexible.

Add registration skips rows whose Type or Scope is zero and continues. Explicit removal stops at such a row. Area/Session keys carry GUID/Type/OID; Game lookup/insertion/erase is GUID-based and duplicate insertion does not simply overwrite every field. Deactivation and actual freeing are separate operations. GUID changes bracket the rebuild with remove/add requests.

Queued commands carry participant, OID, GUID and add/remove state; current BuildingUnique data are resolved on execution. The payload is not a saved Type value. The routing branch is now more precisely connected: E549D0 takes the immediate path when thread-registry pointer`62B6F50` is null, its first BYTE is nonzero, or the registered routing-kind1/channel8 thread identity equals the current thread identity. Otherwise it calls E869E0. Helper`D2C10` maps kind1/channel8 to registry QWORD`+40`; original E54B16 calls through slot`4EC6458`, whose original unbound pointer targets the hint/name bytes for **GetCurrentThreadId** at`5E4CAEC`. This is a concrete thread-identity predicate, not proof that channel8 universally means the main/render/simulation thread or that the queue is FIFO. The current EXE's import-descriptor enumeration does not expose that protected slot as an ordinary named import; the original slot, hint/name bytes and call are pinned separately.

`E55100` repair acts on **zero Type** and picks current matching-scope data; it does not remap an arbitrary nonzero old Mod value or recover every FFFF result. Reconciliation`E53220` is attached to component dispatch; a periodic clock has not been proved and is not required as an invented extension hook.

These are preserved behavior contracts, not reasons to add a fixed N-element registry. A future implementation must demonstrate actual new-Type add/query/remove/save/load behavior in every intended scope with these key and retention rules unchanged.

## Module parent selection is a separate existing defect

`E55F10` checks BuildingType6 (BuildingModule), then ModuleParentType WORD+150. Vanilla automatic selection explicitly supports Palace7, Dockland10, Hacienda13 and AirshipPlatform14. It does not generically select an arbitrary existing Mod9 parent, and appending Mod21 cannot repair that predicate. See the [reported cause and selection chain](module-parent-mod-values-20261215.md). The separate fix-chat's work is not silently folded into this documentation-only enum task.

## Concrete implementation and verification obligations

For additional **ordinary Mod UniqueTypes**, the established direct capacity changes are the two compiled tables, independent parsing/format/count bounds and ID/name codec family. The typed properties and general registry retain their scalar/dynamic shapes. Do not widen unrelated UniqueScope, property-class counts, seven-row Building data or specialized vanilla-Type predicates.

An implementation must provide early immutable mappings before the ToolOne paths, coordinate shared ownership with [NativeModBase](native-modbase-development.md), reject unsupported builds/incomplete site sets, and define compatible save/peer behavior. No enum-registration SDK, hook ABI or safe arbitrary maximum WORD value is established here. An implementation specification must distinguish these proposed host/policy choices from the native contracts above.

Required future acceptance includes preserving all38 old triples; first new ordinal38 and its persistent ID through both field parsers, inverse/count/invalid conversion and all archive representations; inherited/default/vector growth/copy/free; each intended unique scope; queued and GUID-change work; old/new saves and changed/missing configuration; unchanged specialized vanilla behavior; and deterministic peer mappings. None was executed in this documentation-only task. Unresolved whole-image indirect/protected use and runtime acceptance must remain visible in the master completion register rather than being described as a tested Mod21 patch.
