# Enum expansion: initialization, restoration and migration contracts

This documentation-only continuation follows the open state chains in the [four-category capacity baseline](enum-capacity-followup-20261215.md). The earlier fixed-table/array findings remain valid. New evidence connects the creation and restore paths around those boundaries, including cases where current assets are reacquired and cases where old saved state is retained.

## New dossiers

| Category | Detailed evidence | New connected contracts |
| --- | --- | --- |
| ItemAllocation | [Reference repair and socket lifecycle](enum-itemallocation-statechains-20261215.md) | Nested ID/GUID codec -> reference repair -> conditional resize/activation -> count overflow -> allocation-sensitive relocation; separate current-data refresh. |
| ParticipantID | [Profile-map initialization and participant scope](enum-participant-statechains-20261215.md) | Profile producer -> dynamic map plus four fixed169-byte arrays -> reload/clear lifecycle; TLS construction/restoration, template/default value and bounded current-participant resolver. |
| Region | [Session identity, settings and archive boundaries](enum-region-statechains-20261215.md) | SessionDesc archive -> SessionContext creation/registration -> manager/context GUID lookup; explicit/template/asset source precedence -> numeric versus named Region codecs. |
| UniqueType | [Repair, reconciliation, keys and removal](enum-uniquetype-statechains-20261215.md) | Zero-Type replacement -> compound hash identity -> scope-presence retention -> scope-specific removal; ParticipantID access gate and bounded parser-discovery method. |

All new native semantics are tied to the original Ubisoft EXE SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, version21.35902.2.34203, image base `140000000`. Each dossier links its compact source/byte/export receipt. Binary Ninja Free6.0.10905 supplied selected complete decompiler/disassembly/SSA exports; original PE tables/instructions were independently checked with pefile/Capstone. The [combined validation](../reference/validation/enum-statechains-20261215.json) pins the new chapters and receipts and independently rechecks original evidence and local artifacts.

Raw research stays local-only in `ModDrafts/Enum-StateChains-20261215/out/`; [setup](../setup.md) resolves user-supplied sources. Earlier dated chapters/receipts and the435-function curated inventory are unchanged. No enum entry, asset ID, mod, host, game file or configuration was added or changed. No original-body execution, actual save/game scene, Steam equivalence or multiplayer acceptance is claimed.

## ItemAllocation: saved identity does not imply fresh eligibility

The socket row and its nested ItemReference have no direct Allocation ordinal in the fully examined codecs. ItemReference stores ID64 and GUID32. The callback reached from ItemContainer vtable slot`+20` repairs that identity through the current item manager and GUID lookup; successful repair does not test the allocation mask.

The callback can resize before walking rows for the still-unnamed context values7/14. Its later socket-count overflow loop attempts to relocate occupied excess rows through the normal AddItem path, which reaches the existing43-value mask gate. Rows already below the desired count are not individually passed through AddItem by that loop. A subsequent current-Item-data pass refreshes other state, with no Allocation WORD read or call to the bounded mask test.

This provides an explicit limit on the earlier open postload question: these selected bodies are not a blanket allocation revalidation pass. Their outer lifecycle dispatcher and its ordering across every load mode remain open, so a vtable callback must not be relabelled as a proven universal save-load event. Current socket count also depends on upgrade modifiers: base SocketCount is DWORD, individual modifiers are **signed WORDs** with a separate percentage BYTE. Those widths differ.

For future work, retain the earlier43-row AllocationText and single-QWORD mask layout barriers. Newly closed persistence nesting does not enlarge either layout. Next unresolved owners include the complete text-array construction/copy/readers, item-manager same-GUID selection, external socket buffs, generic lifecycle dispatch and later runtime/network consumers.

## ParticipantID: the dynamic profile map is accompanied by fixed flag arrays

Default-profile producer`203EA90` enumerates profile data, uses the ParticipantID WORD as the map key and fills the content-sized profile lists previously read by`203F100`. In the **same initialization chain**, it clears and writes four inline169-byte participant-indexed arrays. The first new ordinal169 would already cross into the next array if only the profile/name domain were widened. Dynamic map capacity therefore does not remove this physical owner-layout boundary.

The new reload chain connects clear, load work, completion and profile-table rebuilding; construction/clear/destruction of the profile-map values are separately identified. Participant TLS also has multiple contracts: the inspected initial template/reset value is **FFFF**, while **A9/169** is a **restore-control sentinel** in selected scopes. The scope constructor can install a WORD that later readers reject: the current-participant resolver accepts only unsigned values0..168 before its dynamic lookup. [UniqueType handler access](enum-uniquetype-statechains-20261215.md#participantid-expansion-also-affects-handler-availability) independently imposes the same maximum.

Consequently an extension must address profile registration, the fixed flag owners, scope producers/restorers, reader bounds and lifecycle consumers together.169 is neither proved to be the thread's initial current-participant value nor a global simultaneous-player limit. The earlier eight Human labels and separate16-slot structures retain their own meanings. Network, diplomacy/UI/AI relations, every sentinel reader and a real additional-participant lifecycle remain open.

## Region: SessionID capacity and Region capacity are independent

SessionDesc carries SessionGUID32 and SessionID16. The selected creation routine registers contexts by SessionID and searches positive IDs1..63, with a pointer table and separate GUID-to-ID mapping. None of that makes the Region-eight consumer arrays larger. Conversely a63-session bound must not be reported as a63-Region allowance.

Two region states must be distinguished:

- Current Session asset -> Region asset GUID -> Region property WORD, used by the earlier tourism/happiness consumers.
- MapGeneratorSettings.region WORD, which on fresh creation can come from an explicit settings property, otherwise a MapTemplate override, otherwise the Region asset/default. Reused descriptor settings follow a different branch and need not be rebuilt from current assets.

The settings archive stores its Region as a sign-extended DWORD numeric payload and reads the low WORD, without a local Region<8 gate. A separate named Region codec still has eight compiled names. Thus a numeric value8 can fit one inspected transport while still addressing beyond an eight-slot downstream owner. This is not a successful ninth-Region test.

The new dossier connects concrete Session startup/context/region lookups. Still open are outer descriptor-registry restoration, full SessionData contents, all loaded-state transitions/cleanup, other Region-indexed owners and actual save-version/MP behavior. The established source precedence is useful when comparing new versus loaded content; no ordinary Vanilla mismatch is asserted.

## UniqueType: three operations, three different guarantees

`E55100` repairs legacy zero-Type entries. Area/Session tuples are staged and reinserted because Type belongs to their hash key, together with GUID and full OID. This is not a universal rewrite of every stored Type or a cross-scope migration in that routine.

`E53220` can reconcile scopes using current BuildingUnique data, but its selected retention tests ask whether the current configuration still contains the store's scope. They do not prove that a nonzero stored Type is refreshed after the asset's Type changes. Recognizing additional names/IDs does not automatically migrate all old records.

`E542E0` removes Area/Session tuples by current Type, GUID and full OID; its **Game** branch instead erases by GUID. This explicitly refines the earlier broad removal summary. Game insertion also returns an existing GUID record without an unconditional Type/OID overwrite. A future extension must preserve these scope-specific key/lifetime contracts rather than assuming all containers use the same generic enum key.

A bounded reader census additionally demonstrated why RIP xrefs alone are incomplete: BuildingUnique's generated reader encodes the table RVA as a non-RIP memory displacement. The similarly named ShipUniqueType field belongs to **UniqueShipType**, a separate four-member domain, and must not be counted as a38-member UniqueType reader. Exhaustive parser/codec/consumer discovery, world registration/scheduling, save migration acceptance and supported-build implementation remain open.

## What this baseline now supports

The four new chains give later chats concrete places to distinguish **definition**, **initialization**, **saved representation**, **restored identity**, **current-asset interpretation**, **retention**, **revalidation** and **removal**. Each dossier records actual functions, parameters/field widths, branch conditions, relevant alternatives and evidence limits. That should reduce repeated discovery work and prevent one flexible container or permissive codec from being mistaken for category-wide extensibility.

The first additional ordinals43/169/8/38 still require coordinated native work. This task does not select a replacement layout, reserve new IDs, expose native pointers or approve a patch. A focused future implementation must finish its feature-specific audit and verify actual old/new values and lifecycle/save/runtime/MP behavior; the [earlier extension worksheet](enum-extension-overview-20261215.md#required-work-for-a-real-extension-of-one-chosen-category) remains applicable.
