# Projectile terrain: what the existing LOS actually tests

The inspected `HasLOSTo` normal path uses a **two-dimensional, owner-specific cached visibility test**. Its terrain mask uses height samples during construction, but the eventual query does not compare the planned projectile trajectory with those heights. Raising a projectile arc does not change an input to this particular native test.

This documentation-only dossier extends the [combat audit](nativefixes-combat-audit-20261214.md) and contributes to the [projectile overview](projectile-terrain-overview-20261215.md). No gameplay policy, safe hook or implementation is selected here.

## Evidence and bounds

New semantics concern the freshly full-hashed Ubisoft executable `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version `21.35902.2.34203`. RVAs and object offsets are hexadecimal. [The receipt](../reference/projectile-terrain-visibility-20261215.json) pins original PE spans/data, Capstone decoding and complete selected Binary Ninja Free 6.0.10905 Pseudo C/MLIL SSA exports. Split exception spans are not treated as entire functions.

Raw artifacts are local-only under `ModDrafts/Projectile-Terrain-20261215/out/los/`. No native body, game, projectile, save, graphics driver or mod was executed or modified. Static formulas are not a failing-scene reproduction, Steam equivalence, physics certification or public invocation contract. The source mask's actual build/rebuild scheduling and second input mask remain qualified below.

## Query geometry and cache

`CF3550` receives Attackable in RCX, a pointer to two floats in RDX and optional caller object in R9. Its owner is `Attackable+8`. Owner coordinates are object `+40/+48`; the passed pair is read at `+0/+4`. The normal path computes:

    d = sqrt((owner[+40] - position[0])^2 +
             (owner[+48] - position[1])^2)
    requestedExpansion = min(truncate(d) + 2, 108)

This expansion is an integer in the horizontal coordinate calculation. It is not flight time, height, collision radius or update frames. The body reads neither object vertical coordinate `+44` nor projectile asset, muzzle transform or arc samples for its final cached query. R9's object fields occur in the diagnostic branch, not in the mask/bit decision. The incoming third byte remains the historical ABI qualification: it is homed but has no demonstrated semantic read before being overwritten; it is not a proved terrain/ballistic selector.

`Attackable+60` points at the cache:

| Cache-relative field | Inspected role |
| --- | --- |
| floats `+0/+4` | Owner coordinates at last rebuild. |
| DWORD `+8/+C` | Quantized horizontal base-cell coordinates. |
| `+10` | Embedded bit-grid header. |
| DWORD `+18/+1C` | Grid width/height, relative to the full cache object. |
| DWORD `+20`, pointer `+28` | DWORD row stride and packed bits. |
| signed DWORD `+30` | Maximum calculated expansion; rebuild initializes `-1`. |

The observed conversion is `Q(v)=truncate(F(0.5*v+0.5))`, with native scalar helper `F=4C07668`. This preserves the expression without extending that helper's partially reconstructed negative/special-value behavior into a universal floor/round contract. Both owner and queried coordinates use it, yielding a two-coordinate-unit grid.

When the owner changes quantized cell, the cache stores the current coordinates/base, resets expansion to `-1`, clears its bits and expands. Within the same cell it expands only if the requested distance exceeds the stored expansion. The query has no direct terrain-revision comparison; this does not exclude external invalidation.

With `R=global DWORD 62D1B64`, queried local coordinates are `Q(position[0])+R-baseX` and `Q(position[1])+R-baseY`. Bounds/storage failures return false; otherwise the result is one packed bit at DWORD index `rowStride*localY+(localX>>5)`. Allocation uses `(2*R+1,2*R+1)` through `1F76FD0`. A true bit is not a continuous three-dimensional clearance test.

## Expansion uses predecessor visibility and a session mask

Native diagnostics name `CF1800` `CPropertyAttackable::ExpandLOSCache`. It passes the selected manager from `22EF70`, cache grid `+10`, base pair `+8`, old expansion `+30` and requested expansion to **`8B95B0`**. The getter returns TLS-selected context `+2C0`. Constructor `8B2C10` names this owner **`MilitaryManager`** and initializes its packed mask at `+C8`.

| MilitaryManager-relative field | Role |
| --- | --- |
| DWORD `+D0/+D4` | Source-mask width/height. |
| DWORD `+D8` | Source-mask DWORD row stride. |
| pointer `+E0` | Source-mask bits. |

`8B95B0` uses prepared records at `62BC3A8..62BC3B0` with `0x14`-byte stride and an expansion-index table at `62BC3C0..62BC3C8`. Helper `8B9C20` prepares the records, which contain cell offset, predecessor offset and distance/order value. Expansion applies four rotated coordinate forms per record.

Initial expansion admits the center bit. A candidate is cleared when its required predecessor is outside the local grid or not visible. With a visible predecessor, an in-range manager-mask coordinate supplies the pass bit; a source coordinate outside the manager mask is admitted by that branch. Obstruction can therefore propagate through predecessor relationships. This is not a newly cast segment between the supplied positions and has no projectile-height parameter. The source mask and Attackable cache have different owners/bases. No reverse-query symmetry follows from the rotated records.

## The actual mask producer: height and another mask

**`8BB810(MilitaryManager*)`** constructs the source grid read through `+E0`. Getters `22E8C0` and `22E860` return TLS-context slots `+430` and `+4C8`. The former supplies width/height at owner `+6C` and a terrain-height grid at `+78`; the latter supplies a separate bit-grid pointer at `+78`. These are distinct owner bases. The second grid's full semantic name and upstream generation are not closed here.

Destination dimensions are signed halves of the width/height pair. For each cell `(x,y)`, the code constructs four horizontal samples:

    (2*x,     2*y)       (2*x+2, 2*y)
    (2*x,     2*y+2)     (2*x+2, 2*y+2)

For each sample it calculates two independent counts:

- **H:** Missing height-grid pointer or an out-of-bounds sample contributes height zero. Otherwise coordinates are doubled again for `116C350`. Its returned WORD is explicitly interpreted as **signed16** at `8BBA0E`, converted to float and multiplied by **1/128**. H increments for height **strictly greater than 3.0**; equality does not increment it.
- **N:** Increments when the corresponding integer coordinate is outside the second grid, its storage is absent, or that grid's bit is false. A valid true second-grid bit does not increment N.

After four samples, the destination bit is **`passBit=(H<=N)`**. At `8BBB0C..8BBB1D`, signed `H>N` clears it and the alternative sets it. This compares two independent counts, not a per-sample `height>3 AND mask` condition. If all second-grid bits are true, N=0 and one high sample can clear the cell. If all four are false/absent, N=4 and even four high samples do not clear it through this rule. Guessing a water/land name would conceal this contract.

Height reader `116C350` clamps negative indices to zero and indices above a stored dimension minus three to that upper value, resolves a `16x16` tile record and returns its constant WORD or a WORD from its allocated tile data. It returns an unsigned representation; the caller's `MOVSX ECX,AX` establishes signed height here. This does not certify malformed dimensions or exceptional floats.

The fixed 3.0 threshold constructs a **binary horizontal pass mask**. It is not a muzzle-to-target ray height, terrain maximum, projectile apex or trajectory-clearance margin. Building height and active projectile trajectory are not operands to this producer. Its registration/rebuild timing is still a separate lifecycle question.

## Direction and Walking early acceptance

Before cache work, the owner's deleted flag returns false. Walking can instead lead to early true through `DDA410`, before reading the MilitaryManager mask. That helper uses a **signed WORD at Walking config `+30`** to index a BYTE table at **`5496B10`**. The original RIP join is LEA at `DDA435`: next RIP `DDA43C+46BC6D4=5496B10`. The caller tests AL for zero/nonzero. This is classification, not a terrain-ray helper; preceding missing-property variants retain the previously documented acceptance branches.

Ordinary firing already uses **candidate-target Attackable with shooter position/object**. Thus target Walking/classification/cache are selected. Reversing the query selects the shooter's state; ship and stationary tower can reach different branches. This dossier does not derive a ship/building-wide classification from property presence alone. See the [target-selection audit](projectile-target-selection-20261215.md) for the byte-return contract and targeting consequences.

## Remaining causal joins

This LOS can produce a terrain veto insensitive to a higher projectile arc: its ordinary cache path has no arc input and uses the coarse source mask above. It cannot certify which actual shot clears an island, later projectile collision, or replacement of a blocked canonical target.

Remaining work is specific: selected ordinary-shot muzzle/target and effective resource, motion/trajectory collision evaluator, second-grid producer, mask rebuild timing, and target-retention/reacquisition writers. Bypassing the current bit before those joins would not establish the requested actual-trajectory rule. No implementation or gameplay acceptance is claimed here.

## Offline fleet measurements (2026-12-24)

Follow-up on the same Ubisoft SHA-256. A separate local single-player run of The Silver Cage supplied only lookup data. Two matching reads of the initialized record and index arrays above yielded 2444 records and 109 indices, with R=55. The front end alone gave zero sizes. Local input SHA-256 2028e21b989cd7aeb46709039a2babc9e1ed46257250d8494487c59c7835a336 covers three little-endian DWORDs (55,48880,872), then records and indices. No game memory writes. The input is local only.

OfflineImage ran original CF3550 including CF1800 and 8B95B0 when needed. Fixtures supplied a test TLS context for 22EF70, no optional property 16F, diagnostics off, finite coordinates, 256-square synthetic source mask and preallocated 111-square packed grids. Cold means empty bits and expansion -1 at the correct cell. Allocation, clearing, cell changes, map construction, scheduling and candidate ranking were outside the timed interval.

Local MSVC /O2 /fp:strict, one thread. 1000 distinct synthetic callers in a 40 by 25 formation queried the same 16 targets each, regardless of earlier successes. Across 51 forward and 51 reverse traversals on a mixed mask, 11728 of 16000 results were visible. Every individual result matched on reversal and immediate repetition. Final packed grids matched. Median and p95 milliseconds per batch were 0.644 and 0.666 starting empty, 0.455 and 0.474 warm. No real fleet, Steam equivalence or peer simulation is implied.

Separate sensitivity sweep over 16000 calls at fixed distance using one reused caller, 11 samples per case. Each range spans the medians on fully blocked and fully open masks, in milliseconds.

| Distance | 16 empty grids | 1000 empty grids | 16000 empty grids |
| --- | --- | --- | --- |
| 20 | 0.469–0.471 | 1.707–2.016 | 24.954–30.890 |
| 40 | 0.516–0.530 | 4.454–5.424 | 70.538–87.624 |
| 80 | 0.664–0.721 | 14.214–18.439 | 233.059–290.632 |
| 106 | 0.809–0.932 | 24.192–30.400 | 385.190–491.204 |

The last column is an extreme synthetic workload. Warm medians across the sweep were 0.442–0.945 ms. These timings depend on this machine. Query order agreement on a fixed mask does not establish agreement across terrain changes, load, rejoin or differing cache invalidations. Keep wall time and locally observed cache warmth out of simulation decisions.
