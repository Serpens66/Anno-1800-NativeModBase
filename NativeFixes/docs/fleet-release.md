# Large fleet checks for LineOfSight

Local 0.6.0 with NativeModBase 0.11.0. Experimental and off by default. [Decision register](review.md#lineofsight) and [original assignment paths](../../Documentation/reverse-engineering/los-command-and-fire-20261223.md#observable-writers).

## What can be remembered

A ranker result is a proposal. A positive marker would need a confirmed unassigned search, the same winning full target identity at the subsequent successful assignment, and matching resulting queue and primary IDs. A new assignment attempt must invalidate previous authority even for the same ID. Do not tag every call from the two search sites. Retaliation, pursuit transitions and a continuing target can reach adjacent paths. No persistent marker may rely on a raw object pointer.

A local experiment uses a 4,096-entry table of four 64-bit values per entry (128 KiB). It checks world generation, owner, target and assignment sequence on each lookup. Direct indexing and full equality avoid a fleet scan. Collisions evict evidence and cannot authorize a different owner. Simulated same-ID reissue, different target, changed sequence, high owner bits, collision and new generation passed. Both generation and sequence are supplied by the test. They are **not verified game fields**. A stale record for the same owner and target would pass if a reissue went unobserved. Even safe evictions could diverge between peers if event ordering differs.

Before using a marker in simulation, prove ownership and ordering across command admission, AI assignment, setters, direct StateParams writes, destruction, transfer, save load, replay and peer join. Unknown history must preserve orders. Require a synchronized reconstruction or discard protocol. Never use a wall-clock timeout. Recheck retained target validity, target-side visibility and current weapon range on a native scheduled opportunity. Identify the accepted new target in the original assignment flow before changing retention. Do not call the queue setter from inside a fire callback.

## Offline load fixture

Local ModDrafts/NativeFixesReview/out/los-rank/Fleet.cpp SHA-256 bb0772ed8e1bfa50d5318d1fc784cfb01fcd3193d345d7cff786abf2cb19822b and CompileFleet.cmd. Recreate the integrated x64 Release tree under sibling los-build/all and the pinned MinHook checkout in the path named by the driver. Compile from los-rank and run the resulting Fleet.exe with the matching executable path and ubi or steam. Builds use MSVC /O2 /MD /W4 /WX. TowerRank.cpp and CompileTower.cmd repeat the stationary controls with a mobile target fixture.

Each row covers 1,000 synthetic owners, 10 warmups and 201 measured batches. Values are median / p95 microseconds per batch in one local run. These are isolated CPU costs, not game frame time. Tests invoke the original ranker with its optional range gate off. The adapter receives substituted property, config, range, visibility, alignment, clock and policy services. No original fleet dispatch, target collection, actual cache expansion, hook backend dispatch, launch, secondary search, pathfinding or renderer is timed. Different rows exercise different amounts of original work.

| Scenario | Ubisoft | Steam | Added sight calls |
| --- | --- | --- | --- |
| Idle, eight candidates, first blocked | 90.7 / 99.5 | 88.3 / 108.6 | 8,000 |
| Idle, nine candidates | 67.8 / 74.6 | 65.2 / 74.2 | 0 |
| Pending command, eight candidates | 61.7 / 66.3 | 60.6 / 65.5 | 0 |
| Active, retained first candidate | 7.5 / 7.6 | 7.7 / 7.8 | 0 |
| Same active input, original ranker only | 3.4 / 3.4 | 3.5 / 5.1 | 0 |
| Ready, sequential IDs, index zero | 8.4 / 8.5 | 8.8 / 11.9 | 83 |
| Ready, IDs spaced by 12, index zero | 15.1 / 25.5 | 15.1 / 15.4 | 1,000 |
| Reloading | 7.0 / 7.0 | 7.0 / 7.0 | 0 |
| Experimental marker insert, check and reissue | 6.3 / 6.5 | 6.4 / 6.5 | 0 |

No new selection loop runs when issuing a group command. If the ranker runs with a pending command or retained target, the preference returns before any added Walking config, range or sight calls. The reservation check remains active for blocked assignments. Sequential IDs gave 83 or 84 scheduled queries across each of 12 indices, 1,000 in total. Clustering shows why the average is no per-tick bound. One secondary pass per released ship can still scan many objects. A bound on added checks per owner does not bound total native combat cost.

## Assignment history decision for 0.6.0

Keep persistent retargeting disabled for ships and towers. The [paired native audit and save census](../../Documentation/reverse-engineering/los-command-and-fire-20261223.md#assignment-lifetime-across-restore-and-multiplayer) found that restoration bypasses the setter and can preserve the handle for the same ID. Neither equal IDs nor a missing human bit authorizes switching. A received archive or recovery event cannot certify a common simulation checkpoint.

The [host contract](../../NativeModBase/docs/session-data.md) provides a regional module record through a registered gameplay policy in the requesting group. Shared detour callbacks cannot use it. It provides no live replication. Records may survive a re-save without the module. In NativeModBase, session_data.h copies a whole record on put. Rewriting a full 24,012-byte payload on 1,000 individual events would copy about 24 MB before encoding. The archive modes in slot_ore_archive.h, local owner serial in slot_ore_world.h and request ID in slot_ore_mode.h do not supply a shared assignment generation. The host does not advertise NMB_CAP_SAVE_DATA or NMB_CAP_BEFORE_SAVE_JOBS.

Local offline fixtures live in ModDrafts/NativeFixesReview/out/los-rank in this repository, ignored by Git. From there create an empty sibling los-build, run CompileHistory.cmd and run TargetHistory.exe from the output directory. For the native controls use CompileArchive.cmd and pass the pinned executable path and matching ubi or steam selector to TargetArchive.exe. TargetSaves.py runs from Native with the configured Python and local archive inputs. These files are local research materials.

TargetHistory.cpp (SHA-256 aa1a3b0c60f1ef5797b7730a6dff7a65fd1088348b89ca4d0e0b6bd4341f5e44) passed 21 model checks using the host save_data_codec.h. Opposite insertion orders for 1,000 owners colliding at slot zero left different survivors in the direct table. Retire that design for simulation. A sorted model with 64-bit owner, target and synthetic assignment serial plus region and checkpoint gave identical bytes in either order (24,047 bytes including the fixture envelope). It rejected duplicates, truncation, wrong version, region and checkpoint, and a known serial mismatch. A peer missing a same-ID reissue still accepted a stale snapshot with stale confirmation. The test deliberately reproduces that divergence. It does not measure live multiplayer or prove those serials exist.

Before integration, verify all writers including indirect routes, queue cancellation and reuse, ownership changes and world replacement. Demonstrate a common restore barrier and fresh independent assignment evidence, or synchronized invalidation for all peers including the continuing host. Unknown entries must stay protected. Keep updates local to the affected owner and serialize once at a proven checkpoint. Measure group orders and restoration under load before enabling this in gameplay.

## Operating without extra save data

The current initial preference and temporary shot need no mod record. Vanilla already stores the primary in the inspected regular archives. If a switch to B has actually committed and Vanilla restores B, leave B in place. Losing the automatic marker costs permission to switch again when B becomes blocked. Likewise a restored blocked A may fire temporarily at B and resume A. The user accepts this loss of continuity after loading. Do not add a save record for this feature.

For a new world, start empty. A save alone must have no effect. Discard old markers on world replacement before the first relevant decision, including same-ID restores. Never infer a marker from a load. An ordinary region view change is not evidence of world replacement. In multiplayer a continuing peer must also discard at the same simulation boundary, or all participants must use only current shared inputs throughout. A local load callback cannot implement this. See [native admission and recovery](../../Documentation/reverse-engineering/los-command-and-fire-20261223.md#command-admission-and-recovery-without-a-history-record). Do not clear orders or mutate game state to implement a reset.

Local los-rank/TargetReset.py (SHA-256 0cab5d798f99cbd8cd40c8a6f014c04291e00a552b32e82b37a6fb4c4cfdb64b) models eight combinations of prior authority, obstruction and valid alternative. Losing authority on just one peer diverged for an automatic blocked primary with a valid alternative, even though both fired at B. With symmetric reset, 1,000 synthetic owners and both prior histories agreed through reset, fresh acquisition and same-ID reissue. The model assumes those events are delivered. It neither tests game synchronization nor benchmarks overhead.

## Live release gates still open

1. Use copies of the same saves, matching assets, identical camera, simulation speed and settings. Compare disabled and enabled after restart on both builds. Capture cold and warm runs with 100, 500 and 1,000 ships in a session. Include a shared target behind terrain, many distinct blocked targets, visible controls, and dense candidate lists. Record actual concurrent search counts, launch counts, cache growth, simulation tick median, p95, p99 and maximum, command latency, frame spikes and memory over repeated orders. Separate native search and LOS time. Investigate spikes before sign-off.
2. Issue one attack to all ships, repeat on the same target, then redirect, queue movement and stop. Check assignment and launch independently. Preserve deliberate human and AI pursuits and resume blocked ordered fire when clear. Verify both broadsides, reload, in-range and out-of-range candidates, water versus air, cold caches, extended item ranges, mortar mode, expiry and recovery after obstruction.
3. Save and reload during pursuit, change session, destroy and recreate targets and test synchronized peers including join or restoration. Compare decisions, stored IDs and command completion. A mismatch, lost order, double release, hang or unexplained slowdown blocks release. No claim of live acceptance or of a solved persistent switch.

## Temporary history acceptance

The user accepts starting with unknown provenance after reload and requires multiplayer safety before enabling any temporary marker. [Locked commands and recovery phases](../../Documentation/reverse-engineering/los-command-and-fire-20261223.md#locked-commands-and-recovery-phases) establish two additional checks. Never grant a marker inside a replacement while the queue list is detached. An attempted replacement may conservatively revoke an existing marker but cannot establish a new active order. Check the actual committed state after nested processing and protect any retained command. A squad patrol or guard transition may bypass append entirely.

For isolated controls run CompilePeer.cmd from the local los-rank directory with the sibling los-build directory present. Run PeerPhase.exe with the same arguments as TargetArchive.exe. For live qualification compare per-peer simulation tick, recovery phase, world replacement, first subsequent combat step, full owner and target IDs, queue head and lock, accepted source and resulting primary. Include a continuing host, same-ID replacement, an aborted recovery and any supported reconnect. Require identical authority before the first decision on every peer. Log only during qualification. An online notification, a pending setup change or an elapsed interval is insufficient.

## Recovery and first combat decision

Keep temporary history disabled. The [clock and recovery audit](../../Documentation/reverse-engineering/los-command-and-fire-20261223.md#recovery-and-simulation-resumption) found a local readiness switch which phase 5 can disable and the existing-save callback can enable before all regions have started. A phase value, the first observed local step, and an individual network switch are each insufficient to reset gameplay history. Do not rely on waiting a fixed number of ticks after a local event.

Reproduce the isolated controls using CompileStep.cmd from the local los-rank directory with sibling los-build present. Run StepGate.exe with the same image arguments as TargetArchive.exe. For synchronized qualification, compare the last common combat decision before recovery and the first after it on both participants. Correlate OnlineManager +14B, +141, the network readiness byte, actual regional publication, selected step code, commit outcome, simulation tick and any command replay. Include a previously automatic blocked A with visible B, a second same-ID order and a continuing host. Verify both the resulting primary and actual shot. An identical shot can hide a divergent retained target. Repeat for aborted recovery. A reset on one machine must never change its next decision relative to the other.

## Command timing across sessions

The [native order audit](../../Documentation/reverse-engineering/los-command-and-fire-20261223.md#network-messages-and-combat-update-order) establishes an opportunity to process an already staged regional attack before local target selection. Do not clear automatic attribution merely on dispatcher success. A missing receiver or locked command can leave the prior order intact. Conversely, observing just a target ID change misses a reissued order on A.

Keep the temporary table outside gameplay. If a continuing peer retains an automatic A while a recovering peer has no marker, one can retain B and the other A even if both fire at B. The accepted loss of attribution after load requires a common cutoff. Trace the recovery writer through packet framing to the receiving collector, including the separately submitted active session. Compare actual collector drain, accepted queue head, first area update and retained target by simulation tick on continuing and restored peers. Cover delayed messages, same-ID reissue, replay and aborted recovery. A local buffer reset or waiting a number of ticks gives no such guarantee.

For local controls run CompileOrder.cmd in ModDrafts/NativeFixesReview/out/los-rank with sibling los-build present and run MessageOrder.exe from the build directory with the same image arguments as TargetArchive.exe. Both profiles passed. The 2,000 property visits use repeated synthetic indices and cannot establish throughput for 1,000 attacking ships.

## Target identity guard in NativeModBase 0.11.1

NativeFixes 0.6.0 keeps the same policy. Test with matching host versions across all peers. Local FleetGuard.cpp SHA-256 b4ae505a8567beb006d811e43eb7d5c48a5d372938db857dad1dcc0411b8e327 and CompileGuard.cmd use the Fleet setup above with guard-build replacing los-build. Both profiles passed original early identity rejection and the following synthetic tests. With 1,000 owners due at once and a warm target cache, flagged or missing identities generated zero extra visibility calls and zero releases. Restoring the ordinary ID yielded 1,000 calls and 1,000 releases with the blocked visibility stub. This does not measure native secondary search or actual ship combat.

The [separate recipient paths](../../Documentation/reverse-engineering/los-command-and-fire-20261223.md#recovery-recipients-and-scheduling-queues) make a local sender reset unsuitable. Prioritize a paired trace of accepted same-ID commands and retained targets at recovery over more synthetic timing models. Keep history out of production until both provenance and a shared reset have evidence.

Local ZIP NativeFixes-0.6.0-NativeModBase-0.11.1.zip SHA-256 e75a8f818c4078d8f6bcae92f26041535319961a5f22e46a6a0a647a74bdd097. Release passed 59 integrated, 43 standalone host and 14 SDK-only consumer tests (overlapping suites). Archive entries matched the previous package layout and staged bytes. No live multiplayer or save testing for this change.
