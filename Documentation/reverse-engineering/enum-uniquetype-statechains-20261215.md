# UniqueType: load repair, reconciliation and removal boundaries

This documentation-only continuation deepens the [capacity/save-codec audit](enum-uniquetype-capacity-20261215.md) and [scope-aware registry](module-parent-unique-registry-20261215.md). It distinguishes three operations that must not be treated as one automatic enum migration: legacy zero-Type repair, scope reconciliation and explicit removal. It also identifies a concrete ParticipantID bound on access to the uniqueness handler.

## Exact evidence and scope

All RVAs refer to the freshly hashed Ubisoft image `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, version21.35902.2.34203, image base `140000000`. Binary Ninja Free6.0.10905 supplied selected complete Pseudo C and disassembly; original PE/Capstone bytes independently establish field widths, branches and combined split-function spans. The [receipt](../reference/enum-uniquetype-statechains-20261215.json) records the inputs, exports, byte witnesses, bounded table-reference search and exclusions. Raw work is local-only in `ModDrafts/Enum-StateChains-20261215/out/`; resolve supplied inputs through [setup](../setup.md).

No original function body, new enum, mod, game or save round-trip was executed. No Steam or multiplayer equivalence is asserted. This is a connected static audit, not a complete census of every registration/bootstrap callback or an implementation design. Earlier pinned chapters/receipts remain exact; refinements below supersede only the explicitly identified broader descriptions.

## Load repair replaces zero-key nodes within their existing scope

The earlier audit established `E531A0` reading three scoped stores, then calling **`E55100(handler*)`**. The first Game-vector pass repairs Type0 in place. The newly followed Session and Area passes are different because their Type participates in a hashed key:

| Store | Gate and configuration selection | Result on the admitted path |
| --- | --- | --- |
| Game vector `handler+58` | Stored WORD`record+4 == 0`; resolve GUID and choose first current BuildingUnique element with Scope3. | Write the selected type WORD in place. |
| Session vector `handler+38` | Stored WORD`node+14 == 0`; resolve GUID and choose first current element with Scope2. | Stage a new `{GUID32, currentTypeWORD, OID64}` tuple under the existing session key, remove the old tuple, then insert staged tuples after traversal. |
| Area vector `handler+18` | Stored WORD`node+14 == 0`; resolve GUID and choose first current element with Scope1. | Corresponding staged replacement under the existing area key. |

Original Session gate **`E551E0`** is a WORD compare, and the Area gate **`E55794`** compares WORD`[nodePayload+4]` with0. The inferred C DWORD access on the Area payload must not override those instructions. Configuration rows remain four bytes: TypeWORD`+0`, ScopeWORD`+2`.

The Session branch copies node GUID DWORD`+10` and OID QWORD`+18`, substitutes the selected type WORD and appends a 16-byte tuple to a temporary vector (`E553B5..E553EB`). The old hashed tuple is found through `E66D50` and erased with its bucket/list bookkeeping; deferred insertions use **`E66E10`** (`E55712`, Session; `E55D82`, Area). Temporary outer rows have stride0x20, a WORD grouping key and a vector of 16-byte tuples. Both scratch structures are destroyed at the end. This is a key replacement, not an in-place mutation of a key still installed in a hash bucket.

The selected configuration scope must match the store already being repaired. An Area zero-Type node with only a current Session uniqueness entry does not take this Area replacement branch. That case belongs to later reconciliation; this repair does not itself move the node from Area to Session. Missing asset/property or no matching scope leaves the selected repair path without a replacement. Nonzero Type values, including invalidFFFF, bypass these zero gates. None of these branches performs a 38-name validation or supplies a new enum name/ID mapping.

## The actual hashed identity includes Type, GUID and full OID

**`E66D50(container*, outputPair*, tuple*, hash64)`** selects a bucket and searches for all three components:

- Type: tuple WORD`+4` equals node WORD`+14` (`E66D8B/E66D90`).
- Object identity: tuple bytes`+8..+F` are reassembled/compared with the complete node identity at`+18..+1F`.
- Asset GUID: tuple DWORD`+0` equals node DWORD`+10` (`E66DCF/E66DD2`).

The output pair contains a traversal boundary and a found-node pointer, with the latter zero on no match. **`E66E10(container*, output*, tuple*)`** hashes/searches that identity, allocates a0x20-byte node only when absent, copies the16-byte payload and maintains bucket/list counts. It deduplicates the complete key; it is not one slot per UniqueType or one global bit per type.

Hash thunk **`E657D0 -> 6C1D4F0`** reads GUID bytes0..3, Type bytes4..5 and full OID components8..15. Padding bytes6..7 are not promoted as key material. The original body also contains global-state operations; it is not offered as a pure callable utility or safe host API. No local 38/32 bound or enum-to-bit shift appears in these selected key comparisons. This still does not override the fixed vocabulary/save contracts.

## Reconciliation uses current scopes, not a universal Type refresh

Complete selected routine **`E53220(handler*)`** processes Game, Session and Area stores, resolves each stored asset GUID and reads its **current BuildingUnique** entries. It can erase records whose asset/property is missing, add representations in other scopes and retain records when the current asset still declares their own scope.

| Current store | Selected retention test | Other-scope work observed |
| --- | --- | --- |
| Game | At least one current configuration row has Scope3. | Scope1/2 branches can populate Area/Session containers using current type and stored OID/area. |
| Session | At least one current row has Scope2. | Scope3 branch can create a Game record; Scope1 branch can populate an Area container using the OID-derived area word. |
| Area | At least one current row has Scope1. | Scope3 branch can create a Game record; Scope2 branch uses `areaWord & 3F` to select the session grouping key. |

For example, the Game pass forms its keep flag from **Scope==3** at `E532C0..E532CC`; `E5375B/E5375E` use that flag to retain/advance the original0x14-byte record. That keep decision does **not** compare its stored Type with the current configuration Type, and does not assign a new Type to the retained record. Session/Area passes similarly accumulate their own-scope flags before choosing retain versus erase.

Cross-scope insertion has further existing-container/search gates. Do not simplify it to “every declared type is rebuilt in every destination on every tick.” The selected bodies can skip an insertion when the target grouping/record is already found. Game lookup/insertion additionally uses the GUID-key contract below. The full scheduler, initial world scan and interactions with normal object registration remain open.

A concrete conditional compatibility case illustrates the boundary: an already stored nonzero Game Type26 (Mod9) and the same asset's current Game Type27 (Mod10). The selected `E55100` pass skips the nonzero field; the selected `E53220` Game keep path retains it because Scope3 is still present. These two routines therefore do not establish automatic26->27 migration. Both are ordinary compiled values, so this issue is distinct from parsing an unknown name. Other load/object-registration callbacks may affect the final state; no complete live load outcome or Vanilla bug is asserted. The same caution applies to assuming that adding new enum vocabulary will normalize all old records automatically.

## Game records have a different key and erase contract

**`E6B0D0(vector*, insertionHint*, record20*)`** searches/inserts0x14-byte Game records by **asset GUID DWORD`+0`**, using signed32 comparisons in the inspected implementation. Its duplicate-GUID route returns the existing record without replacing its Type/OID payload; the exact equality route at `E6B17F..E6B187` reaches return through `E6B1DB`. It is not a map keyed by UniqueType and not an unconditional upsert of all fields. The combined body `E6B0D0..E6B255` spans more than its first unwind fragment.

Explicit removal **`E542E0(handler*, OID64, assetGUID32)`** first resolves current BuildingUnique data, then iterates those current Type/Scope rows:

- **Area/Session:** derive the area word from the supplied OID (Session key masks it by3F), find the tuple by current Type, GUID and full OID, then erase it. A changed Type is a changed hashed key; removal is not a sweep for every old record belonging to the OID.
- **Game:** binary-search the Game vector by supplied GUID and erase the matching record through **`E63220`**. This branch does not compare the supplied OID or configured Type against the stored payload before erasing.
- A zero Scope or zero Type **ends this configuration traversal**, through `E54378/E54387 -> E5463E`; it is not simply a continue to later entries. Other unhandled nonzero scopes take the advance path.

This refines the earlier registry chapter's broad “type, full identity and GUID” removal description: that complete tuple match is the **Area/Session** contract. The Game route is GUID-keyed and must be kept separate. This does not claim that deleting the wrong live object occurs in normal Vanilla; the upstream uniqueness/lifetime constraints matter. It does mean that a future expansion or asset migration must not model every scope as the same container/erase operation.

## ParticipantID expansion also affects handler availability

Fresh original instructions and Binary Ninja disassembly of **`E55E40(participantWORD)`** confirm an unsigned upper bound: **`E55E63` loads A8**, `E55E72` compares the supplied WORD and **`E55E75` rejects values above168**. The admitted path joins participant-key -> MetaOID and MetaOID -> object registries, requires object state BYTE`+AA == 0`, and returns handler QWORD`+70`. Missing managers/mappings or a disallowed object state returns0; the selected registry route dereferences its resolved object before the later null test, so this is not a general null-pointer-safe API.

Thus a hypothetical ParticipantID169 would currently fail this accessor even if a separate creation path and dynamic participant map had been extended. This is a concrete dependency between [ParticipantID capacity](enum-participant-capacity-20261215.md) and UniqueType consumers, separate from the ParticipantID TLS count sentinel. A WORD parameter and generic unique registry do not guarantee that the owning participant can reach them.

## Bounded reader census and a false friend

An exact search of the current structural index found five RIP-relative references into the38-name table`52BF130` or ID table`512DB20`: name codec, ID codec (two sites), forward converter and reverse converter. That search alone misses a known independent generated reader: BuildingUnique element parser **`207A460`** uses **`mov rsi,[rsi+rax*8+52BF130]`** at`207A523`, with the table RVA encoded as a non-RIP memory displacement.

A second bounded scan searched those two exact encoded table-RVA displacements in executable sections and verified candidates against original unwind instruction boundaries. It recovered that reader. This is a useful audit-method limit: a list of RIP xrefs cannot certify that every generated enum reader has been extended. Aliased pointers, other table-base arithmetic, indirect consumers, leaves outside the structural index and future builds remain outside this search.

The similarly named **ShipUniqueType** field in parser`208E480` uses the separate dataset **UniqueShipType**: four names at`52BF0E0` (None, Flagship, DivingBellShip, GreatEastern), written to WORD`+3A`. It is **not** a newly discovered38-entry UniqueType consumer. Its original parser and separate table are recorded only to prevent mixing the two domains.

## Remaining extension gates

The new evidence closes the selected Area/Session zero-key replacement, compound-key identity, scope-retention/removal differences, cross-category handler bound and bounded-reader-discovery limit. It does not complete global registration/scheduler closure, an exhaustive enum consumer census, save migration acceptance, network/MP, Steam mapping or a host-owned expansion implementation. Preserve existing ordinals/IDs and audit old records separately from recognizing newly appended names. A permissive numeric load or flexible hash container does not supply those missing contracts.
