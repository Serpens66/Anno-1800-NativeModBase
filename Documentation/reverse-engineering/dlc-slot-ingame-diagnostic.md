# DLC mine observation in the game

## Test question

Can a normal single-player run join a recorded allocation to a real change, a session write, and a later reconstruction of the same ledger key? In particular, do the session reader and Init use the same SlotManager and session context, and is the existing-entry setter reached with the original GUID after a player change? Check the separate later activation path with an unsaved edit as well.

This is an offline-tested measurement build. No live result is claimed. The broader [persistence design](dlc-slot-persistence-design.md), [native lifecycle](dlc-slot-vanilla-lifecycle-audit.md), [single-player audit](dlc-slot-mode-audit.md), [save transactions](native-save-data.md), [research command](changemine-persistence.md) and [host safety checklist](native-safety.md) remain applicable. The loader, game configuration and graphics coexistence need their own checks. No unload or atomic patching guarantee is implied.

## Isolated build

With both audited local executable inputs configured in a NativeModBase build, run the Release tests, then explicitly build target `NativeModBaseOreTrace`. The normal package excludes the resulting ASI. This host skips both observer and module loading. Do not combine it with the regular host. It shares the process claim, backend ownership checks, activation barrier, byte inventory and integrity check. Save data, the pre-job event and DLC persistence stay unavailable. No provider receives a world, a change decision or a save payload. The diagnostic itself has no save writer. The game can still write saves and settings normally.

The trace adapter (`NativeModBase/slot_trace.h`) pins these entries by exact executable hash, image extent, 16 loaded bytes per entry and additional call, TLS and state guards. The inventory includes calls on other paths, even when the sampling filter is closed. Every wrapper forwards the original once. All RVAs are hexadecimal and specific to the indicated profile.

| Role | Ubisoft 34203 | Steam 34201 | Inputs or observation |
| --- | --- | --- | --- |
| Setup promotion | 353440 | 356730 | Setup owner, pending/current mode, two 64-bit revisions |
| Enqueue | 7298B0 | 72D170 | Loader, descriptor, retained pair and byte argument, tail after return |
| Execute | 72E380 | 731C40 | Loader and front on entry, result byte after return |
| Init | 72DBB0 | 731470 | Node and descriptor ID supplied separately by FinishLoading |
| Start | 72E0C0 | 731980 | Front on entry, count after return |
| Writer | A8A060 | A8DA00 | Owner and retained pair before release, AL passed through |
| Producer | 7244F0 | 7277D0 | Stack holder token |
| Save worker | 724760 | 727A40 | Payload holder and DWORD session ID |
| Slot codec | 267870 | 26AB60 | Manager, archive, mode 7/11, direction, counts at +70 and +B0 |
| Allocation driver | 26CCF0 | 26FFE0 | Manager and counts, including activation return 995C85/9995D5 |
| ChangeGUID | C16310 | C19CB0 | Object token, full OID, entry GUID, requested GUID, variation and flags |
| Post-store lookup | AAEF30 | AB28D0 | Two DWORD arguments, DWORD result forwarded, only the audited return emits a store |

The local instruction receipts under the original ignored documentation output are `dlc-slot-diagnostic/entries-{u,s}.json`, `dlc-diag-save/{u,s}.json`, `dlc-diag-binding/witness.json` and `dlc-diag-mode/witness.json`. Both profile pins are listed in the mode audit and profile table (`NativeModBase/profiles.h`). All twelve sites start at function entries. Displaced lengths are five bytes except seven for the component codec. Static scans found no confirmed direct interior branches in the examined spans. They cannot exclude every dynamic entry or later patch. Reject a different trampoline prefix, jump back, patch address or five-byte patch size. Recheck guards before enabling. Partial activation keeps delivery closed and requires process restart.

## Reading the evidence

- The sampling window opens only for an ordinary promotion caller with zero pending and current bytes, matching revisions and matching setup and second manager observations. A new promotion clears the window. Nonzero mode, failed promotion reads or overlapping promotions disqualify sampling. A setup window can precede a rejected request. It cannot certify absence of co-op, successful acceptance, continued world ownership, or a valid archive. Run only on an independently identified single-player copy. Exclude network, reconnect, desync and upload tests.
- `NativeModBase/ore-<pid>-<creation>.csv` uses a process-specific file and pseudonymous native tokens. Tokens can recur after address reuse. The sequence orders reservations, with per-thread parent frames. It does not impose a happens-before relation between native stores on different threads. Context samples use the observed main-image TLS slot at +1580. Zero means unavailable. A failed scalar read flags the record. No object is dereferenced after ChangeGUID returns. Game-thread timing can change because probes perform bounded reads and atomic operations.
- The logger (`NativeModBase/slot_trace_log.h`) has 65,536 preallocated rows and a process-lifetime background writer. First loss stops useful sampling. Wait for a five-second status record with equal counts after the last action. There is no shutdown flush, and a crash can lose a suffix even after an earlier complete status. Preserve the observed action log, loader log and host inventory independently.
- Run `python -B ore_trace.py <csv>` using the reader (`NativeModBase/tests/ore_trace.py`). Keep the original trace. It rejects fixture input by default, unknown profiles, gaps, unreadable observations, unfinished scopes, wrong store parents, exclusions and pending output. A structurally readable trace can lack the required scenario. Inspect missing candidate fields and absent actions explicitly.
- Load candidates require one matching enqueue tail, successful Execute enclosing a mode 7 read, matching node, descriptor and retained pair, manager and nonzero TLS context at the nested Init driver, then a matching Start with count decrease. Failed attempts stay visible. A replay without an observed write can be an equal-GUID no-op or a rejected change. A repeated node tuple can make a join ambiguous. Neither pointer tokens nor queue consumption alone certify publication.
- Save candidates require an enclosing mode 11 worker with the same holder as a producer within the ordinary writer interval. Other origins stay unassigned. Writer return is not a disk commit. There is no inferred write-to-load edge. Verify the selected file independently by hash, session and full ledger key. Do not match by time, GUID or address alone.
- `store_order` lists setter sequence IDs at the observed post-store helper in reservation order. For nested setters, inspect each corresponding requested GUID. The helper's first argument can be an older copy. The research and generic script paths share a caller. Record the action separately. Neither tokens nor a store prove the lifetime of an incarnation, successful downstream indexing or an exhaustive set of valid change methods.

## One authorized run

1. Recheck all package and executable hashes, other loaders, active mods, runtime dependencies and the background desktop helper. Use a disposable single-player profile and a copy of the input, with isolated autosaves and no cloud writes to original saves. Stop if isolation is uncertain. Existing user mods must be accounted for. The diagnostic only excludes native host consumers.
2. Start once. Verify the same process, expected profile, sole diagnostic ASI, twelve installed trace entries, no activation failure and a fresh CSV. Check the first ordinary setup, Execute and Init. If absent, record the missing boundary before attempting a change.
3. For the Africa control in the mode audit, session 180025 has 55 rows, with 22 for GUID 1372 and 11 each for 1375, 1386 and 1387. Both 24962 and 24963 are processed. Sessions 180023 and 112132 have no such ledger rows. Compare a confirmed ledger OID and an ordinary mine. Use an available legitimate method, record the exact time, session, visible types, permit use, and any cancellation. Repeat with a different value and a second method when available. Never infer the script action from the shared sender. Do not edit the source or force a permit.
4. Save to a new slot, observe an autosave where possible, record the actual file hashes and compare the selected session ledger externally. Reload the selected test copy, switch between disposable saves, and inspect the same OID and a control. Compare entry GUID, requested GUID and observed stores. Check for duplicate objects and partner/index effects separately.
5. The Africa control cannot test first activation of the second DLC. In the same process if possible, use a separate world with only one of 24962 and 24963 enabled. Observe fresh allocation, make an unsaved change and activate the other DLC through a supported flow. Require the late caller and distinguish first from existing entries. If unavailable, record this as pending. Do not simulate activation by editing a save.
6. Wait for drained output, exit normally, preserve the test logs and hash the test saves. Verify the initial saves are unchanged. Remove only the test-owned installation after the process has exited. A missing stage, conflicting ownership or a truncated log prevents a positive finding for that scenario.

## Offline review record

Both profiles passed 326 checks each in the trace fixture (`NativeModBase/tests/slot_trace_native.inl`) plus reader checks (`NativeModBase/tests/check_ore_trace.py`). The private images run the original allocation driver, setter, variant helper, FileDB component write/read, enqueue, Execute, FinishLoading, Init and Start against controlled services. Save scheduling, setup qualification and world services use fixtures. A separate pump check exercises the background writer. The two profiles each produced 11 setter entries, 10 stores including two nested setters, one rejection, and two existing-entry resets. The emitted ledger retained its original value and the private extension was absent. The negative tests break the queue pair, context, holder, frame, sequence and output. A four-thread saturation check accounts for all dropped rows.

The integrated Release build passed 25 tests. The isolated host-only build passed 19 tests and packaged only the ordinary ASI. Both diagnostic binaries rejected an unsupported test executable on repeated initialization. This does not execute the full loader or validate timing in a live process. The controlled dependency checks and earlier background startup are local prerequisites only. The first gameplay run, reliable object incarnation, transaction identity, positive publication and multiplayer exclusion remain open.
