# UniqueType expansion: component ownership and object registration

This documentation-only continuation closes selected construction, dispatch, registration and destruction joins around the [UniqueType state chains](enum-uniquetype-statechains-20261215.md). Its purpose is to identify what a future mod adding further Mod values must preserve. The generic handler stores three dynamic registries; its component count and object size are not the UniqueType cardinality. Recognition/save mappings and specialized consumers remain separate extension gates.

## Evidence scope

All RVAs refer to the freshly hashed original Ubisoft image `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, version21.35902.2.34203, image base `140000000`. Binary Ninja Free6.0.10905 supplied selected complete Pseudo C/disassembly; independently decoded PE bytes establish the factory switch, virtual slots, field widths and split registration body. The [receipt](../reference/enum-uniquetype-expansion-20261215.json) pins inputs, exports, original spans, tables and exclusions. Raw work remains local-only under `ModDrafts/Enum-Expansion-20261215/out/`; [setup](../setup.md) resolves supplied paths.

No enum, mod, host, game file or configuration was changed. No original-body execution, gameplay, actual save round-trip, Steam transfer or multiplayer acceptance was performed. Semantic labels below are bounded internal roles, not public callable APIs. Native routing predicates, full command scheduling and every object-state producer are not inferred from nearby diagnostics or a successful structural lookup.

## Profile component creation owns the handler

Meta-object initializer **`E1A250`** first zeroes17 component pointers beginning at owner`+8`. For each component index it selects a required profile property and creates a component only when that property exists. **Index13** corresponds to property selector **`2DD`**. The returned pointer is installed at owner`+8+13*8 = +70`; the component's owner pointer at component`+8` is set to the Meta object.

Factory **`E1BAD0(index)`** dispatches through17 DWORD targets at`E1C220`. Original target13 is **`E1BF8B`**. That branch:

- allocates **0x78 bytes**;
- initializes the component vtable to **`512D788`**, owner QWORD`+8` and state BYTE`+10`;
- zeroes the three registry vector headers at **`+18/+20/+28`**, **`+38/+40/+48`** and **`+58/+60/+68`**.

The 17 entries count **profile component kinds**, not UniqueType values. The0x78-byte handler contains header/owner state and these three vector headers; it is not an inline38-element UniqueType array. No enlargement of these two numbers follows merely from wanting a39th Type. Their owning contracts still matter if some separate representation change is chosen later.

The factory's full unwind extent includes a switch table after code. Its failed Pseudo C query is excluded; the selected original case and jump-table bytes are the evidence. The Meta-object initializer also has a trailing17-DWORD switch table, excluded from its checked code-body span. Code-shaped table bytes are not additional constructor instructions.

## The archive and reconciliation dispatchers are connected

Selected handler vtable slots are:

| Offset | Target | Established role |
| --- | --- | --- |
| `+0` | `E1C300` | Deleting destructor. |
| `+20` | `E53220` | The scope-reconciliation routine audited earlier. |
| `+48` | `E53160` | Supplies literal component name **MetaUniqueBuildingHandler**. |
| `+58` | `E531A0` | Scoped registry archive routine. |
| `+68` | `E1C660` | Conditional component state activation. |
| `+70` | `E1C640` | Conditional state deactivation. |

**`E1B140(metaObject*, archive*, context)`** walks the17 component pointers. For each present component it obtains the name through virtual`+48`. Writing opens that component node and calls virtual`+58`; reading calls`+58` only when the named node exists. Consequently the handler archive/zero-Type repair chain is now connected to its actual Meta component owner. A missing entire component node is a different branch from a present handler node with an absent Type field.

There is also a real route to reconciliation: **`E1AE00(metaObject*, capturedArgument)`** constructs a callback wrapper at`512CBE8`, then calls **`E1A720`**. The wrapper's virtual`+10` target **`C2EF50`** loads a component pointer and tailcalls that component's virtual`+20`, passing its captured argument. For this handler the target is therefore **E53220**.

`E1A720` first requires the Meta object's current asset pointer at`+98`, records which of the17 components exist, then repeatedly visits pending components through the supplied callback until each reports success. This is a dependency-style component pass, not simply evidence of a fixed-frequency simulation loop. The earlier chapters' convenient **tick** label for E53220 should be read as a role label: this audit proves the component-dispatch route but does **not** establish its outer clock/frequency or every scheduling caller. Do not design periodic cleanup from that label alone.

## Handler lifetime and deactivation are different operations

Native `CMetaGameObject::Deactivate` route **`E1AED0`** walks components, calling virtual`+70` and`+38`, then writes owner status BYTE`+AA = 1`. For the selected handler, `+70 -> E1C640` clears component BYTE`+10` only when its owner pointer is present and the byte was set. Its`+38` target is the shared return stub`4EE00`. These selected deactivation calls do not empty the uniqueness containers.

The companion leaf **`E1C660`** sets component BYTE`+10` only when owner`+8` exists, owner status BYTE`+AA == 0`, and the byte was previously clear. Both helpers return a Boolean reporting whether they changed the byte. This is separate from changing a UniqueType value or restoring registry entries.

Destructor **`E1C300(handler*, deletingFlags)`** frees the Game-vector allocation at`+58`, walks Session and Area vectors at0x48-byte strides and destroys their nested containers through`73AC0`, then frees those outer allocations. With deletingFlags bit0 set it frees the handler using size0x78. Actual storage destruction is thus distinct from the admitted deactivation branch. The complete Meta-object retirement scheduler and quiescence of queued commands remain open.

## The object-side registration gate also reads ParticipantID classification

**`E549D0(object*, mode32)`** is reached by selected object component/lifecycle and GUID-change routes. It resolves the object's current asset GUID DWORD`+8` to BuildingUnique, scans for a nonzero Type/Scope pair, then requires **object flags BYTE`+58 & 21` hex**. The meaning of every bit in that mask is not reassigned here.

It gets the owner Participant WORD through **`C19BB0(object,0)`**. A Human classification via`203F220` admits ordinals0..7. Otherwise it normalizes an owner above168 to **Neutral8 for the classification lookup**, then checks data-cache BYTE`+FC0+participant`, the earlier verified **SecondParty** flag. A nonhuman participant whose classification flag is clear does not proceed. This is a cross-category constraint: more ParticipantID vocabulary alone does not grant registration for its objects.

On the admitted route it snapshots:

| Value | Actual source |
| --- | --- |
| Participant | owner WORD returned by`C19BB0` |
| Object identity | full OID QWORD`object+28` |
| Asset GUID | DWORD`object+8` |
| Remove/add decision | BYTE1 only when mode32 equals1; otherwise0 |

The native routing predicate chooses immediate work or a queued command. The immediate branch obtains the participant's handler through`E55E40` and invokes **`E540D0`** for add or **`E542E0`** for remove. E55E40's independent participant<=168 and object-state gates still apply. The routing predicate includes reconstructed native/global operations; this audit does not name it universally as a main-thread test or promise execution timing.

## Deferred commands preserve identities, not an enum array index

Builder **`E869E0`** admits selected routing-header kinds1..3 with a positive count, allocates a0x40-byte command and copies the20-byte registration payload. It captures the current TLS participant WORD and Session context pointer. Original stores confirm:

| Command-relative field | Width / role |
| --- | --- |
| `+18` | WORD participant in the registration payload. |
| `+1C` | QWORD full OID; unaligned storage must not be narrowed. |
| `+24` | DWORD asset GUID. |
| `+28` | Decision byte within a copied DWORD tail; padding is not another enum. |
| `+30` | Saved TLS participant WORD. |
| `+38` | Saved Session context pointer. |

The builder creates base vtable`512C050` and selected context-bearing vtable`512C070`. Their execution targets at`+8` are **`E8AC00`** and **`E8AAF0`** respectively. The former directly resolves the handler and dispatches add/remove; the latter establishes the captured context through`ECC90`, performs the same decision and restores its scope with the established A9 participant-restore rule.

No UniqueType ordinal is saved in this command payload. Handler execution resolves the carried GUID to the current BuildingUnique list. A future mod must therefore distinguish saved/queued object identity from the Type obtained at execution time. FIFO behavior, every queue owner/error route and changes to asset definitions between enqueue and execution are not closed by this payload audit. This also supplies no multiplayer command-protocol acceptance.

## Registration preserves WORD types and skips empty entries

Add thunk **`E540D0 -> 6C105E0(handler*, OID64, GUID32)`** resolves current BuildingUnique and walks all four-byte Type/Scope entries. The combined original body is`6C105E0..6C107F6`; its first unwind fragment is insufficient. Zero Type or Scope is skipped and traversal continues. The Area/Session branches insert the complete tuple through the already audited dynamic containers; Scope3 uses the GUID-keyed Game vector. All three admitted scopes require a nonzero OID area WORD on this path.

The Game branch searches by GUID, inserts only when absent and writes its area WORD at record`+10`; an existing GUID record is not an unconditional Type/OID replacement. Its reconstructed body contains global writes, so the complete raw routine is not offered as a pure helper. No local38/32 Type bound or enum bitmask occurs in the selected traversal.

This **skip-and-continue** behavior differs from explicit removal`E542E0`, where zero Type/Scope terminates the current configuration traversal, as shown in the [preceding state-chain audit](enum-uniquetype-statechains-20261215.md#game-records-have-a-different-key-and-erase-contract). A vector with default/empty rows must not automatically be modelled as equally traversable in both directions. No ordinary current content bug is asserted from this conditional distinction.

## Object GUID changes bracket the registration request

Selected object route **`C0A520`** invokes component virtual initialization and then `E549D0(object,0)` after its area/manager checks. **`C0B910`** requests removal through`E549D0(object,1)` before later selected teardown work. Their exact outer lifecycle mode names are not assigned here.

The separately identified **`C16310`, CGameObject::ChangeGUID**, has a useful concrete join: **`C16B82`** calls E549D0 with mode1, the selected intervening path rebuilds object data through`C0BED0`, and **`C16EF5`** calls E549D0 with mode0. This brackets the selected GUID-change work with remove/add requests. Alternative exits and queue execution timing still matter; the two callsites do not make the entire operation atomic. See the [earlier object-event audit](python-object-events.md) for its separately established event timing and payloads.

## Worklist for additional Mod types

The combined evidence now supplies concrete owner/dispatch/lifetime contracts alongside [names, IDs and save codecs](enum-uniquetype-capacity-20261215.md). A future extension still needs to coordinate:

1. The38-name/ID tables, all relevant generated asset readers, converter count handling and save representations, preserving old ordinals and IDs.
2. Specialized consumers such as [automatic module parent selection](module-parent-mod-values-20261215.md), whose dispatch is independent of generic uniqueness.
3. Profile property availability, owner classification and ParticipantID handler gates; additional Type and additional participant are different changes.
4. Registration versus removal order, deferred payload/asset resolution, old nonzero-Type migration, scope-specific identity keys and actual old/new-save behavior.
5. Any remaining consumers not found by the bounded table-reference census, exact supported-build counterparts, physical host ownership and runtime/MP acceptance.

This locally generic storage path reduces one uncertainty: the17 component slots and0x78-byte header are not proved per-Type capacity barriers. It does not certify a complete Mod21 implementation or select a native patch/API. The outer reconciliation schedule, command lifetime and complete world bootstrap remain explicit investigation fronts.
