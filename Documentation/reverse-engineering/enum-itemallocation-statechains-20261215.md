# ItemAllocation: ItemReference repair and socket lifecycle chains

Status: verified static Ubisoft findings, 2026-12-15. This additive follow-up closes selected persistence and lifecycle edges left open by [the capacity audit](enum-itemallocation-capacity-20261215.md). Executable SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base `0x140000000`; addresses below are RVAs. No mod, dataset, game, save or native implementation was changed or executed.

The new distinction is between **restoring an item reference**, **repairing socket-count overflow**, and **checking allocation eligibility when inserting an item**. They are separate paths. A lifecycle callback repairs references for existing socket rows, but its explicit allocation-sensitive relocation is conditional on rows exceeding the current socket count. It is not a universal call to AddItem for every restored row.

## Evidence and remaining outer boundary

The [receipt](../reference/enum-itemallocation-statechains-20261215.json) records complete selected Binary Ninja Pseudo C/disassembly exports, original-PE Capstone ranges and instruction witnesses, fresh executable and five XML hashes. Raw local-only evidence lives under `ModDrafts/Enum-StateChains-20261215/out/items/`. Original byte decoding confirms widths where decompiler pointer types misleadingly suggest QWORD fields.

The ItemContainer vtable starts at **5146040**, established by its destructor **104A5E0** writing that address. Its `+98` slot contains serializer **104A840**; `+20` contains **104ABC0**. Original bytes at 104ABC0 are a five-byte jump to **6D1B080**, whose complete callback body performs the reference/activation/count repairs below. The adjacent type getter **104A670** returns property ID `2E4`.

This establishes the actual vtable-to-callback relationship. The outer generic lifecycle dispatcher, its ordering relative to every property decoder, and the semantic names of context DWORD `+10` values **7/14** and context QWORD `+8` remain unclosed. The callback is a concrete restore/reconfiguration investigation target, not proof that every save-load mode dispatches it identically. Do not equate the separate diagnostic name `OnLoadChanged` with this callback or with a generic save-load event.

## ItemReference is a saved ID/GUID pair, not a saved allocation

The complete **40A190(serializer, nodeName, reference)** codec handles a nested node in both directions. Within it:

| Field | Reference-relative storage | Codec |
| --- | --- | --- |
| `ID` | QWORD `+0` | **2353D0** |
| `GUID` | DWORD `+8`, default 0 | **99720** |

`ID` is the literal key at string RVA **506BC88**. **2353D0** writes serializer type code **8**; on read it accepts that exact type and copies eight bytes, otherwise writes zero. If the **outer ItemReference node is absent**, 40A190 does not call either scalar codec and leaves existing reference storage alone. Thus an absent nested node is different from a present node with a missing/wrong-type ID attribute.

The complete ItemReference body has no ItemAllocation ordinal or flags codec. Combined with the earlier complete socket-entry codec **4A2950**, this closes that particular nesting gap: the row stores its own item GUID at `+8`, and a separate ItemReference at `+10` whose GUID is row `+18`. These two GUID locations must not be conflated. Other save domains and item-manager persistence are not thereby exhausted.

## Reference repair uses saved identity and current item-manager state

**6D1B080(property, context)** walks the main socket vector at property `+10`, using stride `38` hex / 56 bytes. Each row is passed to **2E2640(row+10)**, independently of its activation byte.

**2E2640(reference)** has these verified branches:

1. If reference **GUID DWORD +8 is zero**, return immediately. Capstone confirms DWORD access despite the Pseudo C `int64_t*` presentation.
2. Resolve a session using saved **ID QWORD +0 >>58**, temporarily installing that session in TLS. With an item manager, look up the saved ID through **8A8870** and compare the found item's virtual GUID getter against the saved GUID. Missing item or GUID mismatch records a repair condition. A matching item has a separate conditional call to **AD4B20(item,0)** based on **2335BD0(GUID)** and item field `+14`; this audit does not name that predicate's policy.
3. Restore the former TLS session and obtain its native ID through virtual slot `+10`. If there was no recorded repair condition and the saved ID's session matches that ID, return. If the current item manager is absent, also return.
4. Otherwise call **8A72E0(manager, GUID)**. If it returns no item, leave the old reference ID unchanged. If it returns an item, take that item's ID from `+8`, verify it through **2E2530**, and **write reference QWORD +0** to the verified ID or zero if verification fails.
5. If the saved and current sessions differed, revisit the old ID's session; when the old item still resolves, copy its `+14` value through **AD4B20** and its QWORD `+18` into the replacement item. Restore TLS afterwards.

**2E2530(reference)** returns zero for a zero ID. Otherwise it selects the ID's session, calls the current item manager's **8A8870** for that ID, restores prior TLS context and returns the item pointer or zero. It does not itself test ItemAllocation. The branch does not prove which of several same-GUID items **8A72E0** selects; that manager's selection contract remains open.

No allocation mask or Item property WORD `+10` is consulted by these two fully inspected reference helpers. A successful identity repair therefore does not certify that the item is currently eligible for its socket.

## The callback's actual sequence

The complete **6D1B080** body performs this order:

1. If the slot-container pointer at property `+18` exists, call **2E5C00** on it; that separate slot-container helper is outside this audit.
2. If a socket container exists and context DWORD `+10` is **7 or14**, call **2E89B0** before walking rows. That helper reacquires the owner's ItemContainer property and resizes the main socket vector to **104CA60(property)** when its length differs. No equivalent early resize is taken for other context values.
3. Walk the resulting main socket rows. Repair each ItemReference through **2E2640**. For a row with IsActivated byte `+32` set, call **2ECF60(container,row.GUID,1)**, rebuilding activation-related effect state. The exported 2ECF60 body resolves current property data and maintains a container-side effect map; its subsystem-wide effect semantics are not claimed here.
4. Copy container byte **+41** (`ActivateEquippedItems` in the earlier save codec) to byte **+40**. With that byte enabled and exactly one main socket row, call **2EAA10(container,firstRow.GUID,1,null)**. The original unsigned size comparison excludes an empty vector; it is not an all-row loop.
5. Call **104B9E0(property)** for count/overflow reconciliation, then **104B300(property,context.QWORD+8)**. 104B300 is a five-byte jump to **6D1C7E0**.
6. For context values other than 7/14, enqueue through **141D3D0** using the session manager's alternating queue. Finally reacquire property `16F`, call **DD6500** if present, and return true.

This is the main socket vector, not an observed traversal of `ExternalSocketBuffs`. Exact external-buff restore/revalidation and outer dispatch order remain open. In particular, the pre-walk resize for context7/14 and later overflow relocation are distinct operations; do not assume the overflow relocation always sees the original saved vector length.

## Current socket count and overflow relocation

**104CA60(ItemContainerProperty)** resolves the owner's current ItemContainer asset data, obtains property `34E` and passes its `+10` upgrade vector (or null) into **2295610(config,upgrades)**. It then adds DWORD `+14` from optional property **11C**. No ItemAllocation indexing is involved in this count calculation.

**2295610** starts from config SocketCount DWORD `+10`. For each upgrade entry with a **202A7E0** property, add its signed WORD `+10` (sign-extended to 32 bits by MOVSX at 229567B/2295688) either to the absolute count or, when byte `+12` is set, to a percentage accumulator. Its result is `absolute + percentage*absolute/100`, using signed integer arithmetic/truncation. It clamps a negative result to zero when the original base is positive and a nonnegative result to zero when the original base is negative; base zero retains the computed result. No blanket nonnegative/max-count contract is established.

**104B9E0(property)** compares current socket-vector length with that desired count. Only occupied rows with index **>=desired count** enter its explicit relocation loop:

- Form the row's ItemReference, then find a suitable socket through **2E8AB0(container,itemGUID,...)**.
- If the resulting index is below the desired count, try **2E9090/AddItem** with the resolved ItemReference and flag0. This reaches the allocation eligibility chain documented in the earlier capacity audit, including **4018A0**'s hard bound43.
- If relocation fails or the candidate is not below the desired count, call **104FD40/UnequipSocket(property,index,-1,3,1)**. The complete callee's diagnostics identify `socketIndex`, `targetSlotIndex` and `failBehaviour`; flag3 enables its documented storage fallback branches. The final destination/success of every dependent storage helper is not certified here.
- If relocation succeeds, remove the old row's item through **2E9770** with flag0.

After reacquiring the owner, the helper updates container owner ID/GUID fields, removes remaining excess rows through **2E9770(...,1)** and resizes through **401D50**. It also reconciles the separate slot container through **2E4FC0 ->104C400**. The latter chain was not expanded into a general inventory audit.

The important boundary is precise: **existing rows below the desired count are not individually passed to AddItem by this overflow loop**. Other subsystems can still act on them; this is not proof of global immunity to later rejection.

## The subsequent all-row pass refreshes other Item-dependent state

**6D1C7E0(property,contextWord)** gates on `high32(contextWord)!=0` and `low32(contextWord)!=1D`. It then visits occupied socket references and resolves each reference GUID through the asset manager and **20249E0/Item**.

It follows Item DWORD `+20` into a second property getter **20250E0**, tests an upgrade list there at `+40`, and may call **2ECC20**. It separately tests an Item list at `+48`; when that matches, it resolves the live item and current Item data, reads Item WORD `+1C` / field `+1A`, and may call **2EA910**. The list helper is **8AACF0**, with the low context DWORD as its key.

This complete pass reads current asset data after reference repair, but **does not read Item Allocation WORD +10 or invoke 4018A0**. Its existence must not be misreported as a general allocation revalidation pass. Exact semantic names for the context word and these effect/upgrade policies remain open.

## Extension implications and retained gaps

The nested socket save representation stores ID/GUID identity; a larger ItemAllocation domain is not directly serialized in these inspected fields. Current asset definitions are reacquired during identity/effect/count reconciliation. This makes save behavior depend on more than a widened XML reader, while still providing no blanket compatibility guarantee.

The hard43 eligibility reader remains reachable when overflow items are relocated. In-range restored rows have a distinct path, and activation/reference repair are not substitutes for that eligibility check. Changes to socket counts, upgrade modifiers or lifecycle mode can therefore alter which validation path is reached. These are native branch contracts, not game-observed failure rates.

Still open: outer lifecycle dispatch/order and context enum names, ItemReference manager selection policy, all external-buff and inventory save domains, runtime/MP acceptance, and the complete ItemBalancing inline-array owner constructor/copy/readers. The earlier array collision finding remains valid; this follow-up deliberately deepens the connected persistence/lifecycle chain instead of repeating its layout audit. No implementation or patch design is approved here.
