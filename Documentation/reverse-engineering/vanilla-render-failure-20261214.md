# Terrain streaming: completion, failure and cancellation

This documentation-only continuation closes the missing callback join in the [terrain/shadow audit](vanilla-render-state-20261214.md). The TMC request really reaches the previously inspected completion body through the Terrain owner's virtual table and a five-byte thunk. It also exposes two different error-state frontiers: an unsuccessful normal completion leaves an existing tile pending, while a cancelled completion selects a no-op virtual instead of the normal shared-counter decrement. Neither is yet a reproduced cause of report 6 flickering or report 7 black portraits/world.

## Evidence and bounds

All new native semantics and RVAs here concern the freshly full-hashed Ubisoft executable `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version `21.35902.2.34203`. [The compact receipt](../reference/vanilla-render-failure-20261214.json) records 26 reviewed native spans, 2,279 independently decoded instructions, four exact vtable records and 32 complete Binary Ninja Pseudo C/MLIL SSA export records. An individual unwind extent is not a complete C++ function; the selected full completion body is explicitly read through `7120067`. No Steam equivalence is inferred.

The audit used the existing Binary Ninja Free 6.0.10905 native MCP and Capstone/pefile. Generated work is local-only under `ModDrafts/Vanilla-State-Chains-20261214/out/render/`. Failed function/text queries are retained as excluded evidence. In particular, decompiler text for the small thunk `1DD90D0` was unavailable; its sole executed five-byte JMP is independently decoded. Bytes after that unconditional jump were not treated as its fallthrough implementation. Earlier receipts remain unchanged.

No game, resource failure, asynchronous callback, native body, mod, driver or save was executed. This is static control/state evidence. The method names below are analyst roles except where a native diagnostic/string supplies a name. The complete concurrency, import/error and queue lifetime is not certified by reconstructed C.

## Exact owner and callback join

Constructor **`1DD1FD0`** includes the literal `CTerrainMeshClusterTree`. It embeds the TMC resource-owner object at tree **`+148`** and installs vtable **`51F6C58`** there. The final constructor table is distinct from the temporary base table used earlier in the same constructor. Teardown **`1DD2370`** calls `1DD8F40(tree+148)` before later embedded-owner destruction.

Selected virtual slots on that actual Terrain owner are:

| Slot | Original target | Closed role |
| --- | --- | --- |
| `+10` | `4EE00` | Empty return stub for selected request preparation. |
| `+18` | `6B010` | Returns true (`MOV AL,1; RET`), used by the resource job's readiness branch. |
| `+28` | `1DD9230` | Parse successful request data into its tile token. |
| `+30` | `1DD90D0` | Normal completion; thunk `E9 3B 6E 34 05` jumps to `711FF10`. |
| `+38` | `4EE00` | Cancelled completion is an empty `RET 0` stub (`C2 00 00`). |
| `+40/+48/+68` | `4EE00` | Selected post-completion/path/error hooks have no body here. |
| `+60/+70` | `6B010` | True-returning selectors used by resource-job routing. |

`4EE00` does not write AL or a counter. It must not be interpreted as a Boolean false merely because it has no body. The cancelled branch does not use it as the normal-completion success predicate.

The request path is now joined end to end:

    1DDA680(TerrainOwner, x, y, level, bypassByte)
      -> 1F74AE0(ResourceHandler, name, TerrainOwner, kind0, tileToken, flags70, priority0)
      -> request.owner = TerrainOwner, request.token = tileToken
      -> async/direct resource processing and completion queue
      -> 1F74420(ResourceHandler, optionalWaitRequest)
      -> owner virtual+30 -> 1DD90D0 -> 711FF10

The creator receives the owner in R8 and stores it at request `+48`; the fifth argument is stored at request `+58`. At the Terrain call, that fifth argument is the tile pointer. The original source's combined `0x100000070` decompiler expression was not accepted as a 64-bit flags contract: instructions set DWORD `0x70` at the sixth argument's stack slot and the separate final byte to zero.

## Request flags and data are separate from tile state

| Request-relative storage | Writer/reader facts |
| --- | --- |
| DWORD `+8` | Resource flags. `1F74AE0` adds bit 0x8 to the incoming flags on this path. |
| `+10..+28` | Owned filename string; not the tile's coordinate storage. |
| `+38` | Resource data/ownership object, released through the native owner contract. |
| BYTE `+40` | Resource-success marker; initialized/reset false and set by `1FBBA40` after accepting data. |
| BYTE `+41` | Done/available-for-pump marker; set by success/error/job completion, independently of success. |
| BYTE `+42` | Cancellation marker read by the completion pump. |
| pointer `+48` | Borrowed callback owner pointer, here the embedded Terrain owner. |
| DWORD `+50`, pointer `+58` | Request-map kind and opaque token, here 0 and the tile pointer. |

The request pool path `1F74720 ->1F75DB0` installs request vtable `52A17C8`; reset `1FBB820` clears all three status bytes. Request virtual `+10` is the actual resource job `1FBB8A0`, and `+18` is another failure/cancellation-shaped continuation `1FBB9A0`. The latter clears success, sets done and enqueues the request; it does not directly clear a tile.

The async registration `1F75970` constructs actual continuation descriptors, not merely function addresses found by proximity. Error functor vtable `529DB00+10` points at `1F76020`, which forwards to **`1F74F60`** with the captured manager/flags/request. Success functor `529DB38+10` points at `1F76090`, forwarding to **`1F75180`**. The success path transfers data through `1FBBA40`, then routes the request's job; the job invokes owner `+28` and finally enqueues a done request. The error continuation instead sets done and enqueues without setting success.

The named error continuation has a diagnostic for `Resource '{}' load error`, guarded by the absence of resource flag `0x40`. The checked TMC call supplies `0x70` (and creation adds `0x8`), so that **specific optional error message is suppressed** for this flag set. This does not establish that all resource diagnostics or external error reporting are suppressed.

## Normal unsuccessful completion: balanced count, retained tile

`1F74420` takes a request from its completed queue. It first checks request done byte `+41`. With a non-null owner and cancellation byte `+42` clear, it calls virtual `+30`, passing the request in RDX. The Terrain thunk reaches `711FF10`, whose first state change is:

    sharedTerrainCache.outstandingDWORD[+3088] -= 1

Only afterward does it require non-null request, success byte `request+40` and non-null `request+58` tile token. A successful request clears **tile byte `+8`**, then performs accounting/possible eviction. On the unsuccessful request path, the callback still returns true but does **not** clear that tile byte. Thus a true normal-completion return is not proof of a loaded tile, and a load-error continuation need not leak the outstanding count.

The request producer `1DDA680` checks for an existing tile through `1DD9520` before it allocates/submits. A non-null lookup returns without issuing another request; this test does not distinguish an existing successful tile from an existing pending/failed one. Consequently the selected combination is:

    new tile -> tile.pending=1; outstanding++ -> load-error continuation
      -> done queue -> normal callback -> outstanding--
      -> tile remains present with pending=1
      -> later ordinary request for that same tile returns at existing lookup

The fifth bypass byte relaxes the cache-count throttle; it does not bypass this existing-tile test. There is no retry in that producer for this retained-error state. This is a concrete conditional state contract, not proof that a valid shipped TMC file fails in the reported scene. Other retry/retirement producers, exact visual fallback and real failure frequency remain outside this result.

The successful data parser `1DD9230` separately checks request data, success and token, creates a FileDB reader and calls `1DD84D0` only after parse acceptance. Its void return does not add a new success result to the completion pump. This distinction matters for malformed-data questions; a resource-read marker alone does not certify every decoded mesh field.

## Cancellation and owning cleanup

`1DD8F40(TerrainOwner*)` traverses its level grids. For each existing tile with pending byte `+8`, it reconstructs the TMC filename and calls **`1F74820`** with the owner and full tile token; only afterward does it call **`1DDA7E0`** to retire the tile. The token is the fifth stack argument in that cancellation helper; the decompiler's four-argument shorthand hides the unused/reserved register position. It is not a 32-bit tile index.

The cancellation helper searches the handler's tracked map by the inspected `(kind0, token)` key. Its selected cases differ:

- An existing unfinished request gets cancellation byte `+42=1`. This is a cancellation mark, not a joined worker return.
- An existing already-done request is removed from the tracked map, marked cancelled, and has done byte `+41` cleared. A queued pump record can therefore be skipped without the normal callback.
- With no tracked match, it creates a synthetic done request with owner/token and invokes owner virtual `+38` immediately, then returns the synthetic record to the handler's pool. The Terrain slot is empty.

When a done, cancelled request reaches `1F74420`, the pump calls owner **`+38`**, rather than normal **`+30`**. For this Terrain table the former is the empty stub, so that branch does not execute `711FF10`'s outstanding decrement. Request-map/pool cleanup has its own counters; these must not be mistaken for the shared Terrain counter at a different owner/base.

This leaves a precise **conditional counter-balance frontier**. The selected cancellation paths and tile retirement contain no compensating write to shared `+3088`. A persistent throttle stall would additionally require cancellation of genuinely counted requests, no later balancing/reset in the real owner/worker lifecycle, cache-mode byte `+20` enabled, and a count reaching the signed threshold 3. Those additional conditions were not observed in a live trace. This chapter therefore does not announce a confirmed permanent count leak or a flicker fix.

Retirement `1DDA7E0` clears the tile's grid slot, subordinate references and owned allocations, and explicitly clears pending byte `+8` at `1DDA880`. After all tiles, cleanup releases/clears the owner's grid records. This closes the earlier missing cleanup writer for pending. The failed-tile state is therefore not shown to survive destruction of that owner; its lifetime before cleanup remains the relevant interval.

## What remains open for reports 6/7

The most useful next evidence is now bounded: resource success/done/cancel markers, original tile token, pending state, normal versus cancelled virtual dispatch, shared outstanding count before/after, and the cache owner generation/reset. The limited global-reference/nearby-code searches did not close every write/reset of `+3088` or activation of cache byte `+20`; neither absence of indexed references nor a constructor-like memory clear proves their absence.

No native callback lifetime, cross-thread cancellation safety or raw-pointer extension API is certified. The successful registration/dispatch join is stronger than the previous “completion-shaped body” lead, but it does not make arbitrary instrumentation safe. Scene-specific failure, camera/LOD fallback, session resource reset and graphics-driver state still need their own evidence.

There is no new newspaper/portrait caller join in this continuation. The previously documented alternate render context also serves impostor rendering. A TMC load/cancellation anomaly, whole-world black output and a portrait-only colour failure remain separate observables until an actual producer/consumer connection is established. No implementation or configuration change is selected here.
