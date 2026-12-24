# Secondary sight checks during a blocked attack

24 December 2026. [Image hashes and inspected byte windows](../reference/secondary-sight-20261224.json). RVAs hexadecimal, counts decimal. Read with [fire and command state](los-command-and-fire-20261223.md), [candidate predicates](combat-enum-target-search-20261215.md) and [terrain visibility](projectile-terrain-visibility-20261215.md). This is an analysis of the shipped code. The instrumented single-player results belong to the separate mod test report.

## Evidence

Binary Ninja pseudo-C on a checked working copy of the local Anno 1800 database (file SHA-256 3a5f0e52bb848eb791a1f24856e30f464d0948893b7877a2ee0fbd890d030198). Its PE view matched the six Steam windows byte for byte. The database uses Steam RVAs. Checked the matching full-hashed Ubisoft and Steam original images independently with pefile and Capstone. Addresses are paired by call and data flow, not a global relocation delta. The named functions and decompiler variable types in a donor view are hints. In particular, do not infer a longer HasLOSTo signature from the decompiler's extra vector-register arguments or a zero grid radius from an uninitialized global.

| Path | Ubisoft | Steam |
| --- | --- | --- |
| TickLaunchAttacks | CF5FE0 | CF9980 |
| Collect candidates | CF7B40 | CFB4E0 |
| Stance-based target selection | D29F40 | D2D8E0 |
| Rank | CF6B80 | CFA520 |
| HasLOSTo | CF3550 | CF6EF0 |
| ExpandLOSCache helper call | CF1AEB → 8B95B0 | CF548B → 8BCF00 |

## What actually bounds the scan

The stance-based path collects and ranks. Its search radius can exceed firing range for a mobile attacker. The separate fire path calls the collector at CF652A/CF9ECA using effective weapon range. It consumes a local vector. The ranker is not called from this loop. In particular, an idle ranking limit does not restrict this scan. The scheduled modulo-12 gate decides whether to search, not how many entries the search visits.

At CF6730/CFA0D0 each pass starts at the vector beginning. Tracking is called at CF675A/CFA0FA. An unaligned candidate or one using the reserved slot is skipped. Further gates include the target property, mode 5 permission, snapshot readiness and map bounds. The source position comes from the firing object's horizontal coordinates. The target's Attackable receives the sight query at CF68AD/CFA24D. A failed result advances the local iterator by one pointer at CF68CA/CFA26A without removing the entry. On success the tail is shifted, the end reduced by eight, and CF6911/CFA2B1 calls launch with the selected target. The pass is then spent. An exhausted list also spends a pass. These operations do not write a persistent replacement order.

A pass can therefore test every surviving candidate when none is visible. A later pass may revisit failed entries, and a new scheduled invocation builds another list. The budget limits passes, not sight calls. The collector does not exclude a target merely because it was blocked as primary. For a stationary gun the Walking requirement still applies. No sorted-nearest or stable cross-machine enumeration contract follows from the pointer vector alone.

## Why directions cost different amounts

The visibility cache belongs to the candidate. A gun testing a moving fleet can touch many different grids and moving owners. A fleet firing at a few stationary guns can share already expanded grids. A change of quantized owner cell can clear a grid. Increasing the radius within a cell can also trigger work. Expansion walks precomputed predecessor records in four rotations. This explains a possible asymmetry, not a measured rebuild count. Timing alone cannot distinguish cache expansion from preemption or other work. Reversing the arguments changes the owner and can change the answer.

## Boundaries for optimization

Rejecting after the first N failures can lose the only visible candidate at N+1. Reordering candidates also changes the first success. A safe shortcut would need to prove that it suppresses only redundant work, including any observable cache updates. Matching IDs alone do not prove equal positions, grid validity or session state. The adjacent primary and secondary calls have an intervening candidate collection and different gates. No general reuse guarantee is established. Do not select candidates using timing, memory addresses, local load or unsynchronized cross-tick history. Multiplayer requires separate tick-aligned evidence.
