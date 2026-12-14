# StatusChains: replacement, phase timing and retirement contracts

This documentation-only continuation concerns report 9 and the current `StatusChains` decision in NativeFixes. It adds branch details to [the defense/status audit](vanilla-defense-bug-followup.md#grouped-status-chains-survive-replacement) and [the host contract](native-fixes.md#correct-grouped-chain-replacement). [The dated receipt](../reference/nativefixes-statuschains-audit-20261214.json) pins exact binaries, reviewed mod/host source, complete current XML context, independently decoded spans and six complete Binary Ninja Pseudo C/MLIL SSA exports. No mod code, host code, executable, save or game installation was changed.

## Audited scope and input identity

The installed Ubisoft EXE is SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`; the retained Steam reference is `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7`. Both were rehashed before independently decoding the selected functions. Binary Ninja inspected Ubisoft only; Steam equality is not inferred from one relocation delta. The existing [reference caveats](local-references.md) still apply to the supplied Steam distribution. Source hashes identify the reviewed local files, including uncommitted state, rather than asserting those exact edits are published.

| Function/boundary | Ubisoft RVA | Steam RVA | Closed role |
| --- | --- | --- | --- |
| Status-chain impact owner | `0xD8B660` | `0xD8F000` | Copy configured chain, check applicability, nonzero-group scan, refresh or end-and-append. |
| Chain ticker | `0xCEE880` | `0xCF2220` | Due comparison, one phase transition, terminal retirement/ownership compaction. |
| Start current step | `0xCEEA40` | `0xCF23E0` | Valid-index/owner gate, timestamp write, native buff application and auxiliary feedback/event work. |
| End current step | `0xCEEF20` | `0xCF28C0` | Remove current buff/feedback; does not itself destroy the entry or clear index/time. |
| Owned step-vector destructor | `0x82530` | `0x82530` | Native allocator release and clearing of the three vector pointers. |
| Two replacement CALLs | `0xD8B856`, `0xD8BABC` | `0xD8F1F6`, `0xD8F45C` | The return addresses, not all EndStep calls, delimit the current host retirement. |

Full spans in the receipt include surrounding alternatives, not only the hook prologues. Each profile has 876 decoded instructions across these five selected spans. Reconstructed C sometimes widens array members; actual instructions establish dword group/index and qword timestamps/durations. These observations do not certify every external callee, a safe raw-pointer SDK or live hook execution.

## Current XML and the native entry contract

Five complete owning assets were read from the current main `assets.xml`: Flyer 1049, Care Package 1050 and Torpedoes 192187–192189. All five use `ExplodingProjectile` and have no BaseAssetGUID ancestor. The complete owning template, Projectile property schema/default record and exact main source hashes were rechecked. The chain schema declares an effect Asset and `StatusDuration` of datatype Time; its local definition declares no minimum or special negative sentinel. The group default is 0. This does not close the global Time parser's accepted input range.

Care Package 1050 uses nonzero groups 1295/1300 with authored times 330000, 600000, 2700000. Flyer 1049 uses groups 1290/1291 with 330000, 900000, 3600000. The torpedoes omit the group, taking group 0, with 60000, 300000, 900000. The primary witness and existing time interpretation remain in the earlier audit; do not convert the raw integer fields a second time or treat an omitted group as exclusive.

The live entry remains 0x30 bytes: step-vector pointers +0/+8/+0x10, signed 32-bit group +0x18, signed 32-bit current index +0x20, signed 64-bit start +0x28, with padding between scalars. Each 0x10-byte step has effect DWORD +0 and duration QWORD +8. The owning Attackable list header is +0x88/+0x90/+0x98. A copied configured chain is not a permanent pointer to its originating XML definition.

## Refresh does not mean restart or replace the definition

On both impact legs, a nonzero group searches entries for the same group **and a current index within its stored step count**. At the first valid match, it compares only that entry's current effect GUID with the incoming chain's first effect GUID. When equal, it writes the selected current time to `entry+0x28`, marks local result 2 and bypasses append/start. It neither resets the current index to 0 nor copies the incoming tail/durations into the existing entry.

The first Ubisoft comparison is `0xD8B7DE..0xD8B7E5`, with the refresh timestamp stores at `0xD8B82F`/`0xD8B845`; the second comparison/store path is `0xD8BA42..0xD8BAAE`. If the current effect differs, calls `0xD8B856`/`0xD8BABC` end the old step, then the code reloads the owning list's current end before appending a new entry with index 0 and calling StartStep.

Consequently, a same-group hit while the original chain has advanced to an effect also used as another incoming chain's first effect refreshes that existing phase, not necessarily phase 0. Two definitions sharing group/first GUID but differing in later steps or durations also retain the already-stored definition on this branch. These are exact native comparison semantics, not an independently established additional bug. The current StatusChains fix deliberately does not intercept this refresh path. A later change promising “restart the whole chain on every hit” would be a different gameplay policy requiring its own authorization and audit.

Empty incoming step vectors are skipped before first-effect evaluation and append. Group 0 bypasses the exclusive-group search entirely. Applicability failures also skip the corresponding application; the mere presence of a projectile chain does not guarantee a fresh entry. The two impact input containers have analogous guarded legs and both must remain covered.

## Phase duration and delayed ticks

Ticker computes step count from the stored pointer difference/0x10 and sign-extends the current dword index. For a valid current step, its signed due predicate is `(selectedTime - currentDuration) >= startTime`: equality is due. There is no separate positive-duration branch. StartStep validates owner/index, writes the selected **current** time to +0x28, and applies the effect/feedback; it does not skip a step merely because its duration is 0 or negative.

For ordinary representable values, a materialized zero-duration step can therefore be applied by StartStep and remain until a subsequent ticker visit. A materialized negative duration can likewise be immediately due on that later visit. This is a statement about native fields and branches, not proof the authored Time parser accepts every negative value or that signed extreme-value arithmetic is supported. It is not a new forced zero-duration test in the game.

When a step expires, ticker ends it, increments the dword index, starts the next step if present, and advances to the next surviving list entry. It does **not** repeatedly catch up through all overdue phases in the same entry in that invocation. StartStep resets the next phase's timestamp to the current native sample, rather than `oldStart + oldDuration`. A late visit therefore does not automatically consume accumulated lateness from the next phase. Terminal retirement can leave the iterator at the same address to process a *different* entry shifted into that position; that is not multiple-phase catch-up of one surviving chain.

Ticker, refresh and StartStep independently choose the same style of context-dependent clock: selected context+0x518, or the global clock's +0x78 value plus 0x64. This is not a promise of wall-clock time, a generic Python timer or every possible context's lifetime. Existing pause/speed/game-clock contracts remain separately owned by their clock audits.

## Ownership and the current fix boundary

EndStep removes the active GUID through the owner's upgrade component and conditionally updates feedback. It leaves the step vector, group, index and start intact. That explains the confirmed old-entry resurrection on a later ticker visit. Calling EndStep is not equivalent to retiring the chain.

The current host first calls the original, then only considers retirement at the two audited replacement returns. It checks owning-list membership/alignment, the step-vector bounds, a nonnegative valid index and bounded count; after the value-only subscriber vote, it re-reads list/entry identity before ownership transfer. NativeFixes denies only for a nonzero exclusive group. These are reviewed source conditions, not a proof of live callback safety or protection from arbitrary external memory corruption.

Native expiry destroys a destination's old step buffer, moves the next entry's three pointers, clears the source pointers, copies dword group/index plus qword start, and destroys the final moved-from slot before shortening the list by 0x30. `EraseChain` follows that ownership pattern with the native `0x82530` destructor. Padding is not promoted to extra native fields. At both replacement continuations, the caller stops using the old entry pointer and reloads the end used for append, so the selected erase does not invalidate a subsequently dereferenced old pointer in those callers. Extending the same erase after unrelated EndStep calls would not inherit this proof.

This supports the current bounded causal correction for **new different-effect replacements**. It is not a general duplicate purge, repair of old saves, invalid-record recovery, same-GUID restart or a proof that every configured group has one currently applied effect after arbitrary prior corruption. The local serializer's preservation of duplicate list entries and historical save witnesses remain qualified by the earlier audit. No world-restoration or multiplayer success was newly tested.

## Conditional invalid-record non-progress: a frontier, not a confirmed report cause

The ticker assumes the current entry has a valid step index. On Ubisoft `0xCEE925` its unsigned count/index check branches to `0xCEEA13` when `count <= signExtendedIndex`; the only ordinary pointer advance is at `0xCEEA0F`. Thus the invalid branch reaches the final list-end comparison without changing the current entry address, and repeats while those fields remain unchanged. Steam has the corresponding independently decoded branch `0xCF22C5` -> `0xCF23B3`, skipping the advance at `0xCF23AF`.

Examples of this conditional state are an empty stored vector with index 0, index==count, or a negative index whose sign extension compares as a large unsigned value. Binary Ninja's complete ticker control flow agrees with the instruction trace. This establishes lack of forward progress for that fixed invalid state; it does not establish that ordinary Vanilla creation/restoration reaches it. No deliberate hang or native original-code execution was attempted. It must not be reported as a confirmed extra game bug or as the cause of the valid-index duplicate-chain witness.

The current host's post-original validity guard correctly declines to erase an invalid entry and is not an invalid-record repair service. Any later proposal to normalize or discard restored records must first close the relevant creator/reader and valid transient-state contracts. Do not weaken the host guard merely to make this hypothetical state pass.

## Useful follow-up controls for the implementation chat

Review both guarded impact legs, first/middle/last retirement, same-GUID refresh with different incoming tails/durations, zero-group append, two independent groups, an empty incoming chain and failure of first-effect applicability. Separate native ownership/original-once checks from live buff/feedback effects. Test delayed phase visits and any materialized zero-duration policy independently; do not infer multi-phase catch-up or a universal “instant no-op” from duration 0. Existing duplicate saves need a separate restore/reconciliation decision, and all peers need a separately validated consistent simulation policy.

These are grounded investigation/test targets, not a request or implementation plan to alter the current mod. The implementation and all historical pinned chapters are unchanged.
