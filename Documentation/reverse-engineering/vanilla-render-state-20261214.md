# Rendering backlog: terrain streaming and shadow context state

This documentation-only continuation concerns reports 6 (world flicker with large/continental island combinations) and 7 (black or coloured world/portraits, reportedly after the newspaper). It establishes concrete native resource/state chains that were absent from the [issue register](vanilla-bug-research-register.md). It does **not** establish the reported failure's root cause, a shared cause of the two symptoms, or a safe patch. No game, driver, native function body, mod, save or external injector was executed.

## Evidence boundary

The installed Ubisoft executable was freshly hashed to `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`; the retained Steam reference to `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7`. All locations below are Ubisoft RVAs unless paired explicitly. This audit used Binary Ninja Free6.0.10905 native MCP and independent pefile/Capstone decoding. The [compact receipt](../reference/vanilla-render-state-20261214.json) retains 15 complete selected Pseudo C exports, exact source identities,2,777 decoded Ubisoft instructions and two independently found/decoded Steam terrain cores. Local paths come from the [source configuration](local-references.md).

The decompiler was unavailable for `1D9E8C0` and `1C3AF60`; those claims below use original instructions instead. In particular, the first is a complete104-byte function, and the second is only a selected initializer branch before its jump-table data. Split unwind records were joined for the promoted byte-accounting bodies and shadow pass; an individual unwind range was not mistaken for a full function. Reconstructed XMM arguments, wide array elements and unresolved imported calls do not override the instructions. The end-render Pseudo C has unresolved imports outside the promoted field-reset branch; there is no whole-function error/lifetime certification.

Raw exports, discovery queries and scripts are local-only under `ModDrafts/Vanilla-Backlog-Research-20261214/out/graphics/`. No Binary Ninja annotations or database were saved, and no existing source/historical receipt was rewritten.

## Terrain TMC requests have a bounded outstanding counter

The supplied local `powerfullflickerfix` package inventories as one JSON manifest and 2,994 `.tmc` files; no DLL or XML patch is in that tree. Its manifest names particular island/session mods and declares `flickerfix`/`anotherflickerfix` incompatible. This establishes resource replacement as its intervention level. Neither a manifest claim nor the `.tmc` suffix proves the internal modification, reduced complexity, visual correctness or root cause; this pass did not decode all TMC contents. The local `HowTo.xml`'s shadow explanation remains a reporter hypothesis.

Native paths actually construct `%ls%d/%d%s%d.tmc`. The owner-specific wide-string prefix lives at `tileOwner+60`, followed by a level/directory argument and two integer coordinates. The checked lookup `1DD9520` selects one of `0x28`-byte level records in the owner's `+48..+50` vector; the record's two DWORD dimensions bound the coordinates, and its pointer table is indexed by `width*y+x`. The lookup ABI is owner RCX, coordinate x in EDX, coordinate y in R8D and level in R9D. Level is zero-extended and compared unsigned; both coordinate bounds use unsigned JAE rejection. The in-range product/index is calculated in32 bits and then sign-extended for addressing. Valid dimensions remain a producer contract; this audit does not establish a reachable overflowing grid. An out-of-range level or coordinate returns zero.

| Storage/boundary | Actual role in this chain |
| --- | --- |
| `*(global 62B7450 + C0)` | Shared terrain resource/cache owner used by the checked request and completion cores. This is a different object from an individual tile owner or tile. |
| Cache owner byte `+20` | Enables the inspected accounting/throttle path; its activation writer is not closed here. |
| Cache owner signed DWORD `+3088` | Outstanding-request count in the inspected request/completion code. It is not an island count or memory size. |
| Tile byte `+8` | Set before submission; cleared by the checked successful completion branch. Other writers/error cleanup remain open. |
| Tile byte `+40` | Membership/accounted marker for the cache list, independently maintained by add/remove. This is not the completion payload's separate success byte at its own `+40`. |
| Cache owner DWORD `+24` | Accounted size used by eviction; see the next section. |

Request `1DDA680` takes owner RCX, three DWORD parameters EDX/R8D/R9D and a fifth byte on the stack. It proceeds if the fifth flag is nonzero, the cache-mode byte is zero, **or** outstanding count is signed-less-than3. Otherwise it returns before lookup/submission. This is a conditional submission throttle, not a maximum of three loaded islands or three resident TMC files. The flag's public meaning and every caller are not established.

The inspected submission branch requires an initially absent lookup, calls `1DDA080` with the owner and first integer, then repeats the lookup. If it now obtains a tile, it writes pending byte1, increments the shared count, formats the TMC path and calls resource service `1F74AE0`. The filename, owner and tile token are passed onward. Its return is not a dependable public success result: the function's final return can come from temporary-string cleanup.

The concrete completion-shaped body `711FF10` decrements the same outstanding counter **before** testing its payload. It then requires a non-null payload, nonzero payload byte `+40` and non-null tile pointer at payload `+58`. Only that branch clears tile byte `+8`, calls cache accounting and considers eviction. The null/unsuccessful branches still return1 but do not explicitly clear that tile marker in this body. There is no demonstrated permanently stuck request: registration of this completion body in the asynchronous service, cancellation, failure cleanup and tile lifetime outside it remain open. Its Boolean-looking return is not proof of successful resource loading.

Steam request core `1DDE030` and completion core `F9937F0` were found independently through unique checked byte sequences, then decoded. They reproduce the owner/counter widths, three-request comparison and completion decrement/80MiB threshold guards. These small paired witnesses do not turn all Ubisoft shadow, field-lifetime or callback-address claims into Steam findings.

## The checked terrain cache has an 80MiB eviction target

After successful completion and accounting, the code checks cache-mode byte `+20` and a **signed DWORD** comparison of owner `+24` against `0x05000000` (83,886,080). When over that threshold, it searches the tracked list for a qualifying tile and invokes `1DD8A80` followed by `1DDA7E0`, repeating while the accounted size remains above the threshold.

The unit comes from the accounting producer, not from guessing that a large constant is VRAM:

1. `1DD87F0(tile, out)` walks the tile's `0x60`-byte records and accumulates byte spans of owned index/vector/metadata allocations, including nested `0x70`-byte records and their subordinate vectors. Pointer differences and element strides establish byte-size accounting for these containers.
2. `1DD8960(cache, tile)` adds the low DWORDs of the five selected output members at offsets `0/8/10/18/30` to cache DWORD `+24` on first membership. Existing members are repositioned in the linked tracking list without adding their size again. It sets tile membership byte `+40`.
3. `1DD8A80(cache, tile)` checks membership, recomputes the same selected size terms, subtracts them from DWORD `+24`, unlinks the tracking record and clears tile membership. The matched add/subtract widths are DWORD even though the helper accumulates wider byte totals.
4. `1DDA7E0(tileOwner, tile)` clears the tile's level-grid slot, clears subordinate references and owned vectors and returns the tile record to the shared owner. This is an owning retirement path, not merely a visibility toggle.

Thus `0x05000000` is an **80MiB target in this conditional native container-accounting path**. It is not a proved total process-memory, graphics-driver allocation, shadow-map or VRAM budget. The reviewed add/subtract does not introduce an overflow guard; reachability of wraparound with valid Vanilla resources is not established.

The threshold is not an unconditional hard cap. The eviction scan has level/size-related eligibility conditions and can exit when no qualifying tracked tile is found, even if the total remains above target. Those selection operands, their geometric units, failure cases and fairness are not all closed. A queue of3 and a target of80MiB are different controls. Increasing either without closing those contracts would be a policy/performance change, not a demonstrated flicker fix.

This is a concrete pressure/retirement chain relevant to a terrain-resource replacement workaround. No failing frame or controlled cache trace links it to report6 yet, and it does not explain a portrait-only failure by itself.

## Engine settings: native fields are not interchangeable budgets

The complete current `data/config/engine/enginesettings/default.xml` and `extended.xml` were read and fingerprinted. Both contain the ViewDistance quality tree. Loader `1C6E7D0` reads named values into a dedicated settings record and, on its read-mode path, precomputes squared distances.

| Settings-record offset | XML key / derived storage |
| --- | --- |
| `+0/+4` | ViewDistance and its square |
| `+8/+C` | ObjectViewDistance and its square |
| `+10/+14` | ClusterStartDistance and its square |
| `+18/+1C` | ClusterViewDistance and its square |
| `+20` | TerrainCacheSizeFactor, float |
| `+24` | DClusterCacheSizeFactor, float |
| `+28/+2C` | MinimumObjectSizeInPixels / PropFadeDistanceMultiplier |
| `+30..+40` | Five LOD distances; corresponding squares at `+44..+54` |

Default quality levels 0..4 have TerrainCacheSizeFactor `1.05,1.15,1.25,1.40,1.55` and DClusterCacheSizeFactor `1.0,1.1,1.2,1.4,1.6`. Extended has `1.25,1.40,1.55,1.65,1.75` and `1.2,1.4,1.65,2.0,2.4` respectively. The file selection/effective quality and the consumers of these factors are not traced here. In particular, this loader does not establish that either factor scales the fixed terrain eviction threshold.

Keep storage bases separate: settings float `+20/+24`, shared cache byte `+20` and DWORD `+24`, and the ShadowOwner fields below belong to different objects. An identical displacement is not a shared contract. Neither engine-settings file contains the native shadow-buffer allocation descriptor or the80MiB constant. Shader source at the native path `data/shaders/fx/shadow.fx` was absent from the current extraction; no source-level shader claim is invented.

## Shadow resources and their conditional double-buffer swap

Here `ShadowOwner` is an analyst label for the object stored at global `62B73C0`, not a recovered public API type. A selected branch in initializer `1C3AF60` stores vtable `51F8DA0`, publishes the owner at `1C3BCFF` and zeros the resource fields. Its RTTI is obfuscated, so pointer identity and instructions provide the meaningful join.

| Native boundary/storage | Closed contract |
| --- | --- |
| Initialize `1D9E1E0` | Builds the `shadow.fx` request with compile macro `SHADOW_MAP_CASCADE_COUNT=4`; calls the shared device virtual `+A8` three times and stores resulting handles. The macro is not a count of islands. |
| Owner `+28` | Effect object used by the checked shadow passes; readiness byte `effect+151` is tested. |
| Owner `+30` | Resource named `ShadowSDSMTempBuffer(SB)`. |
| Owner `+38/+40` | Separate resources named `ShadowInfo0(SB)` and `ShadowInfo1(SB)` at initialization. Their field roles swap later; names do not permanently identify current/previous frame. |
| Release `1D9E840` | Independently tests each of `+30/+38/+40`, invokes shared device virtual `+F8` for non-null handles and clears the corresponding field. |
| End-phase method `1D9E8C0` | Calls child end-phase virtuals, then swaps owner `+38/+40` **only when the shared render context field described below is null**. |

The initializer supplies fixed native descriptor values (including `0x70` for the temporary allocation and `0x200/0x80` in the subsequent descriptor); the device's descriptor type and units were not recovered. These are not proved texture dimensions or a configurable cache budget. The initializer's normal return sets AL1 without an additional explicit handle-null rejection at those stores; device allocation/error policy is an unresolved callee contract, not a new confirmed error-handling defect.

The `1D9E8C0` swap is independently decoded in full: at `1D9E8FE` it checks shared-context QWORD `+388`; the non-null branch jumps directly to restoration/return. Otherwise `1D9E908..1D9E914` exchanges the two handles. Its address also appears at vtable `51F8DA0+68`. This is a concrete double-buffer state transition; it must not be described as unconditionally advancing once per every rendered surface.

## Alternate render context changes the shadow path

Global `62D2480` points to the shared render coordinator inspected here. Begin-shaped function `1C3D320` uses that global owner rather than treating its first argument as the owner. After its preparation gates, it writes its second incoming pointer argument (RDX) to coordinator `+388` at `1C3D55F`, then selects screen/alternate-target setup. End-shaped function `1C3D930` uses the same global, invokes its stage end-phase work and, on the non-null context branch, clears `+388` at `1C3E02C` after that work.

`1DBD9A0` is an actual consumer: it requires the inspected renderer's virtual availability check, mode DWORD `+204==4`, effect pointer/readiness and local pass-valid byte `+10`. It reads ShadowOwner's three handles and binds them through the current native context and shader-parameter virtuals. Its size path takes screen dimensions when `+388` is null, otherwise dimensions from the alternate target's attachment `+8`, with `+48` as fallback. It also zeroes one continuity/weight term on the alternate path. This term's complete shader meaning is not established.

The separate pass `1DBE380` returns before its work whenever coordinator `+388` is non-null. Consumer `1E9AF50` binds ShadowOwner `+38` to one of its native shader-parameter interfaces. Together with the conditional swap, this establishes that alternate rendering deliberately changes shadow generation and history advancement, rather than sharing every normal-world transition unchanged.

The begin caller `1C5D8F0` contains explicit `IMPOSTOR_ATLAS0` and `_impostor_atlas0.png` work and uses this alternate render path. Therefore a non-null context is **not** proof that a portrait or newspaper is rendering. Another wrapper `1C58F70` forwards a resolved render object; its public caller semantics remain open. A separate scene helper `4223D00` allocates an ID only when its DWORD `+14` equals all-ones and constructs `scene_rtt_<id>`, then registers it with native manager operations. Its direct path does not close the newspaper/portrait join either.

The inspected end-render normal path clears the field. No missing clear, incorrectly retained pointer, use-after-free or resource reuse after the newspaper was observed here. Session switching as a reported recovery does not prove which of these owners was reset. Full session teardown/recreation, exception exits, device-loss paths and actual render-target ownership remain unclosed.

## Concrete remaining evidence targets

For report6, a useful later trace distinguishes tile requests/submissions/completions, pending flags, accounted bytes and actual evictions, together with the affected surface's shadow pass and alternate-context state. A coherent trace can test terrain churn and shadow-history hypotheses separately. Failure/cancellation ownership and the callback registration must be closed before instrumenting or changing them.

For report7, first identify the exact portrait surface or world target through newspaper entry/exit, then join its begin/end calls and target lifetime to this coordinator. A portrait-only black result, a black whole world and a terrain shadow flicker remain distinct observables. The four-cascade macro, three-request throttle,80MiB accounting target and settings cache factors are four different quantities. None supplies a justified universal fix on its own.

No native hook or configuration recommendation is made from the present static evidence.
