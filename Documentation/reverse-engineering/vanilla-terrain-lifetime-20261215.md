# Terrain cache activation, generations and session retirement

This documentation-only continuation narrows the reset/lifetime frontier from the [completion and cancellation audit](vanilla-render-failure-20261214.md). It identifies the actual allocation, default activation, initial counter value and destruction of the shared TMC cache. It also joins the named session-terrain deletion path to the previously verified pending-tile cleanup. These are different lifetimes; a session switch is not established as recreation of the shared cache.

## Evidence boundary

All new native semantics below concern the freshly full-hashed Ubisoft executable `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version `21.35902.2.34203`. [The dated receipt](../reference/vanilla-terrain-lifetime-20261215.json) records independent Capstone decoding, original PE data and Binary Ninja Free 6.0.10905 Pseudo C exports. RVAs and object offsets are hexadecimal. Names supplied by native diagnostic strings are distinguished from analyst roles.

The audit only reads original bytes and analysis output. No game, native body, failing frame, device, save or mod was executed or changed. Generated exports and scripts are local-only under `ModDrafts/Vanilla-Causal-Depth-20261215/out/render/`. Historical chapters/receipts remain exact. Selected dispatcher pages are complete pages of a larger function, not a complete-function export. A discovery factory export with `needsUpdate:true` is excluded from promoted decompiler evidence.

## Shared cache allocation and default mode are now closed

Here `TerrainManager` means the object published at global `62B7450`; this is an analyst role, not a newly recovered public class name. Its constructor `1EB3690` installs vtable `5203220`, publishes the global and initializes manager `+C0` to null. The final table has:

| Slot | Target | Inspected role |
| --- | --- | --- |
| `+18` | `1EB3BE0` | Allocates and initializes the shared cache and other terrain resources. |
| `+20` | `1EB4270` | Releases those resources, including the shared cache. |

`1EB3BE0(TerrainManager*)` requests **`0x3090` bytes** and constructs the shared object there. The exact publication sequence is:

| Instruction RVA | Original write | Meaning |
| --- | --- | --- |
| `1EB3EFB` | BYTE `[cache+20]=1` | The mode checked by ordinary TMC throttling/accounting starts enabled. |
| `1EB3EFF` | DWORD `[cache+24]=0` | The previously described conditional byte-accounting total starts zero. |
| `1EB3F03` | DWORD `[cache+3088]=0` | Outstanding TMC request count starts zero. |
| `1EB3F0A` | QWORD `[manager+C0]=cache` | Publishes this initialized allocation. |

The zero source is explicitly cleared R14D in this body. The stores are BYTE/DWORD/QWORD, respectively; the decompiler's inferred array element widths are not accepted as the layout. Allocation size `0x3090` is the cache control object's byte size, not the terrain data budget or a GPU allocation size.

This closes a specific earlier unknown: mode `+20` is not merely an unobserved Boolean that might always be disabled, and counter `+3088` has a concrete initialization writer. The table establishes the owner's lifecycle methods, but not every renderer startup/reinitialization caller or its synchronization policy.

## A render message can change the same mode

The renderer's large dispatcher `1C42790` accepts message IDs through `0x152`. Its **case `0x9C`** reads one argument through the current message's parameter-reader virtual `+50`, takes a **BYTE** from the returned pointer and writes it directly to `*(global 62B7450+C0)+20` at **`1C494B3`**. The inspected case has no counter reset, normalization or tile reconstruction.

The parallel native message-name array at `51ED710` contains `TERRAIN_ENABLE_MESH_CLUSTER_CACHE` at index `0x9C` (pointer storage `51EDBF0`, string `51E2BB0`). This is supported by debug consumer `1EB2FC0`: it iterates `0x153` message entries and advances the name pointer by eight bytes beside per-message activity/counter records. Together with the actual dispatcher case, this closes the message-name/ID/mode-storage relationship.

The payload is therefore one byte for this internal renderer message; zero disables the checked mode and a nonzero byte enables its conditional branches. No allowed caller, public Lua/Python binding, queue-ownership protocol or gameplay-facing API is established by this finding. The name describes a broader cache mode: the same byte controls the earlier conditional accounting/eviction path as well as the request-count gate. It is not a dedicated "increase request limit" switch. Toggling it would be a behavior change without a demonstrated fix contract.

## Global release is allocation destruction, not a per-tile reset

`1EB4270(TerrainManager*)` checks manager `+C0`. On the non-null branch it clears the cache's tracking-container storage, invokes its subordinate owner's destructor, frees the **`0x3090`-byte allocation** and sets manager `+C0` to null at `1EB4458`. This is a proven end of that cache allocation's lifetime. A subsequent call to the inspected initializer would create a new allocation with a new zero count and enabled mode; actual reentry ordering is not established here.

Manager destructor `1EB39B0` separately clears global `62B7450`. That global clearing, the cache release virtual and an individual session-terrain deletion must not be collapsed into one operation. In particular, tile retirement can return a tile to the still-live shared cache without destroying that cache.

The previous normal-completion body `711FF10` obtains the cache through the **current global manager `+C0`**, rather than carrying an independently verified cache-generation pointer in the request. This makes generation/drain ordering a concrete remaining contract: the caller must establish which cache is live when queued callbacks execute. It does not prove a late callback, an invalid access, a counter written into a new generation or a missing synchronization step. The full scheduler and lifecycle joins remain unclosed.

## Named session-terrain deletion reaches tile cancellation/cleanup

The native diagnostic identifies `1C5FEC0` as `rd3d::CRenderInterface::ProcessSessionDeleteTerrain`. Its selected session argument is a DWORD handle/index: all-ones chooses the current session from global `62B7498+10`; otherwise it resolves through the interface's typed handle tables and requires type `0xC` with the inspected invalid-state bit clear. This handle is not an asset GUID or an OID.

Once a session is admitted, the actual ownership chain is:

    ProcessSessionDeleteTerrain 1C5FEC0
      -> session+80 terrain object
      -> 1EB5880(global TerrainManager, session terrain)
      -> 1DC8D70(session terrain)
      -> each tree in terrain+10..+18
      -> 1DD2370(tree)
      -> 1DD8F40(tree+148)
      -> pending request cancellation followed by tile retirement

`1DC8D70` really calls `1DD2370` for each non-null tree and frees it, then reduces its tree vector to empty. Its complete selected native body spans five contiguous unwind records; the first ten-byte record alone does not describe the operation. The earlier exact cleanup contract remains applicable: `1DD8F40` cancels pending requests through `1F74820` before `1DDA7E0` clears the tile's grid slot and pending byte.

`1EB5880` also retires selected manager records and terrain shader-parameter bindings, and `1C5FEC0` clears the session's `+80` pointer after the call. These are concrete reset edges relevant to a scene being rebuilt. The session-terrain deletion body does not itself call the shared-cache release virtual or initialize `+3088`; its direct chain retires trees within the shared manager's lifetime. An ordinary camera/session switch is not proven to issue this deletion message, so even this stronger join must not be advertised as the reason switching sessions recovers a black frame.

The entry to `1DC8D70` first calls `1DCA020` to release another session-terrain resource owner. The inspected body is resource/registration teardown, not a proved resource-worker join. Pending request cancellation and the complete outer worker-drain policy remain separate questions.

## What this changes for the conditional failure candidates

The earlier two state contracts remain distinct. A normal unsuccessful completion decrements outstanding count but leaves its existing tile pending; that producer does not retry the same existing tile. Cancellation chooses the empty cancelled-completion callback and has no balancing decrement in the selected callback/retirement bodies. Neither contract is a reproduced rendering bug.

The newly closed reset boundary narrows the second question: any count that remains unbalanced can survive local tree retirement while that shared allocation remains live, but cannot survive destruction of the allocation as the same stored counter. It is still necessary to show counted cancellation in a real trace, all subsequent balancing behavior, effective mode and actual count reaching the signed gate at three. The new initializer is evidence for one reset, not proof that no additional aliased/bulk/indirect reset exists.

A bounded global scan of PE exception ranges for decoded literal displacement `+3088` found the initializer, producer compare/increment, completion decrement and unrelated stack references. This discovery method enabled the positive initializer finding. It cannot cover functions outside those ranges, unindexed control flow, aliases with a shifted base or bulk clears, and must not be used as an exhaustive no-reset proof.

No new portrait/newspaper producer joins this chain. The useful remaining observations are now specific: cache allocation generation, init/release dispatch, message `0x9C` payload/effective mode, per-request token and done/cancel state, tree retirement, completed-queue delivery and the corresponding counter before/after. Device-loss, alternate render context, portrait-only failure and world flicker retain their own causal frontiers.
