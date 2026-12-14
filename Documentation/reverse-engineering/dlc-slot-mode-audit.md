# Single-player admission for DLC slots and save data

## What identifies the mode

The GameSetupManager promotes a **pending** multiplayer byte to a **current** byte before the two ordinary load requests examined here. A positive observation of that promotion can classify the request. An isolated zero read cannot. A preparation step can clear the current byte while the previous game is still selected, and the archive decoder treats a malformed field like an omitted zero. No live gate was installed.

This supplements the [DLC lifecycle audit](dlc-slot-vanilla-lifecycle-audit.md), [save request audit](native-save-data.md) and [earlier ToolOne check](season-and-ecosystem-sandbox.md#scenario-hot-load-gate). All locations are hexadecimal RVAs in Ubisoft / Steam order.

| Source | SHA-256 |
| --- | --- |
| Ubisoft 21.35902.2.34203 | `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535` |
| Steam 21.35902.2.34201 | `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7` |

### Owner, preparation and storage

Constructor `33F370/342660` publishes the secondary interface at owner +08 to global `62D08B0/62D5B88` before it finishes initializing the manager. The concrete vtable is `50BACE0/50BE370`. Destructor code clears the global at `33FB73/342E63`. Publication alone cannot establish readiness. The associated TextSource checks another owner through `33D160/340450`. Its Ubisoft path acquires a copy of the selected reference at GameManager +198 +110/+118, tests its first pointer, then releases the reference. This check can return false during transitions and supplies no request generation.

| Operation | Ubisoft / Steam | Verified effect |
| --- | --- | --- |
| Prepare existing archive | `340290/343580` | Increments QWORD +70 at `34032A/34361A` and clears current byte +62 four bytes later, **before** the parser at `340384/343674`. Failure after this point can leave the zero in place. |
| Prepare from an asset | `340070/343360` | On the resolved path clears +62 at `34017D/34346D` before testing pending +63. |
| Read named setup | `34041B/34370B` | Virtual +A8 after the group opens. Missing group can skip this call. The later setup return alone is insufficient. |
| Serialize GameSetupManager | `345640/348930` | RCX manager, RDX archive, R8 context. Accepts DWORD context +10 values 7 and 11. Nonzero archive +40 reads `IsMultiPlayerGame` into +63. Zero writes +62. The calls to `099A40` use a default byte of zero in R9B. |
| Serialize separate next-setup data | `342833/345B23` and `34318F/34647F` | Both take the address of +63 for `IsNextMultiplayer`. The latter path increments +70 at `3431FA/3464EA`. |
| Build ordinary save | `A8A686/A8E026` then `A8A753/A8E0F3` | Request slot +68 feeds the GameSetupManager writer before slot +78 and MetaGameManager at `A8A899/A8E239`. The setup member is separate from the proposed generic data carrier. |

The byte helper checks DWORD length exactly one at `099AA1`. A missing dictionary entry, absent record or wrong width produces the default. The write comparison at `099AAF` skips the default. Any nonzero value must exclude a single-player extension. Legacy omission and malformed nonempty fields need distinct handling if validating the file independently.

### Which setup reaches the loader

The preparation dispatcher `34C880/34FB70` chooses between closures. Its selected setup predicate `350520/353810` follows a pending-multiplayer branch testing a field in the next setup or a separate check over four retained entries. Neither closure implies single-player. The two descriptor tables `50B45A0/50B7C28` and `50B45D8/50B7C60` have +10 targets adjusting RCX by eight before the transfers below.

| Path | Closure | Promote setup | Invoke loader | Call shared acceptance |
| --- | --- | --- | --- | --- |
| Existing save | `34CC20/34FF10` | `34CC65/34FF55` | `34CD0C/34FFFC` to `A86A50/A8A3F0` | `A86B1C/A8A4BC` |
| Fresh world | `34CE50/350140` | `34D294/350584` | `34D422/350712` to `A85CD0/A89670` | `A86217/A89BB7` |

Both call `A86B80/A8A520`, which can reject the request. State 1 publication at `A86E59/A8A7F9` belongs to the accepted path. The earlier initialization call at `33FCBD/342FAD` also promotes a setup without establishing either load. Finalize later checks current +62 at `A87226/A8ABC6` on a conditional path after the saved-state reader.

Promotion `353440/356730` receives the setup owner in RCX. If the second manager at global `62B6F80/62BC260` or its adjusted base is null, it returns without applying the setup. The normal path proceeds as follows.

1. Pending +63 equal to zero selects a separate branch containing the call at `3534A4/356794` to `34F250/352540`. It precedes several other calls. Recheck the actual committed state after the operation.
2. The byte is read again at `35353C/35682C` and copied to +62. Additional setup and peer operations run before `3535C9/3568B9` copies QWORD +70 to +48.
3. At `3537C3/356AB3` the pending byte is cleared, including after a multiplayer promotion. The later branch at `3538E1/356BD1` checks current +62.
4. Reverse synchronization `353B30/356E20` skips equal revisions. For unequal revisions it restores +63 from +62 and +70 from +48. Thus equality can be restored by cancellation. These two QWORDs cannot serve as unique host generations.

### Multiplayer and co-op

An OnlineManager route imports next setup at `3DBE86/3DF176` before dispatching via `3DBEA4/3DF194`. Another imports it at `3DB6BC/3DE9AC`, calls `BAE170/BB1B10` and stores AL in OnlineManager +14A at `3DB7C2/3DEAB2`. This predicate counts qualifying peers within each of four groups and can succeed at two. The fresh-world closure tests pending +63 at `34CEAA/35019A`. One nonzero path reaches `352D40/356030`, which can call this same peer predicate at `352DB0/3560A0`.

The `isCoop` label is tied independently to the +14A byte. At `362988/365C78` it is loaded into R15B, then passed at caller stack +28 to `778310/77BC80`. The callee reads the sixth argument from frame +77 at `77843D/77BDAD` for `isCoop`. No guarantee that the value is freshly initialized for every local world was established. Zero also cannot exclude ordinary non-co-op multiplayer.

## Offline evidence

The local-only `outputPath/dlc-mode-check` receipt `witness.json` contains 70 instruction checks and three vtable joins per profile, verified using Python 3.12.8, pefile 2023.2.7 and Capstone 5.0.7. The isolated `mode_probe.cpp` fixture uses the repository offline image loader (`NativeModBase/tests/offline_image.h`) and test heap helpers, MSVC 19.41.34123 x64 Release. Its SHA-256 is `daaf9484d9d770f4c433f0e84c47738a0089d19c3f9e1967a328d46c7fa2fc13`. The profiles run in separate processes with fixture-owned storage. The checks cover the original FileDB parser, group lookup, named setup byte, setup promotion and reverse synchronization. Peer and difficulty codecs, setup normalization, auxiliary setup operations, clock, seeding, notifications and allocation use test substitutes. This does not execute the game loader or test scheduling.

The synthetic setup round trips test 0, 1, 2 and 255, a deliberately wrong-width DWORD 1 and mode 4 exclusion. The reader leaves a sentinel current byte intact. Promotion tests include a missing second manager, a zero-only branch recorder, distinct QWORD revisions with equal low halves, rollback and equal-revision no-op. Each profile passed 184 checks.

For four historical sources from the [save census](dlc-slot-persistence-design.md#scope-across-sessions-and-add-ons), the fixture also parsed the actual unmodified `gamesetup.a7s` member from memory and ran the original setup mode reader. All eight runs passed 193 checks each, including the 184 shared checks. The independent header field `CorporationProfile/Multiplayer` and setup field `GameSetupManager/IsMultiPlayerGame` agreed on presence and value. The local receipt `fixtures.json` records member hashes and runs. The input hashes refer to the full save stream, including the selected save inside the co-op ZIP.

| Historical source | SHA-256 | Both fields | Result +63 |
| --- | --- | --- | --- |
| Co-op autosave | `030b3cd66319723408956bafbbd03f0ec2d6eebd06cf91fe49a9b8d38ec635e8` | 01 | 1 |
| MP quest | `d716ec3fc316c7e7c17937c93a6153425714615f647ba2dda8ebc9c5889030d1` | 01 | 1 |
| Vanilla MP | `64db825b0287a75397d3af5513b1cbeaff4ba5abbd163aa3547a8c0271b6b711` | 01 | 1 |
| Vanilla Africa control | `cb55772a0c1b03d7bedb80fb67ec6842b8927c9cfcfdaffef82aae7290508bbf` | omitted | 0 |

All four records contain `PeerCount=16`. The Africa control alone among these four contains `GameSetupManager/Peers/Peer/Values/Available/Coop=1`. Neither supplies an active network-mode test. Historical file labels and stored flags do not prove which peers were online or the build that created each save.

## Admission boundary and limits

A fail-closed candidate would require an observed zero-only branch inside the matching promotion, the same owner and completed revision transfer with current zero, and actual acceptance in the same closure. Reject a missing, conflicting, malformed or superseded setup observation. A missing optional zero field in an otherwise valid setup is normal. Require the exact selected archive for restored worlds. Use a host-owned token instead of a reusable native revision. Invalidate the affected observation on reentry, reversal, replacement or teardown. Keep the token provisional through the [session handoff](native-save-data.md#session-success-and-request-retirement). Match every subsequent snapshot, reconstruction and activation to the owning world. An unknown origin cannot inherit a prior single-player result.

The above closes the named byte semantics and two ordinary preparation routes. It leaves concurrent setup transitions, any bypass of these closures, online reconnect and desync flows, callback reentry, and the world-to-slot lifetime join open. A codec call on a worker cannot settle them. There was no gameplay, save write, multiplayer connection or production-hook test.

## Ordinary multiplayer archive path

Follow-up on 2026-12-14 using the same two image hashes. Static inspection of the online setup import at `3DBE86/3DF176` identifies `342D80/346070` as its target. The following dispatch at `3DBEA4/3DF194` reaches `34C880/34FB70` and the ordinary closures above. In promotion, pending 1 takes the branch at +47 to +D4 (`353514/356804`), skipping the zero-only call. The byte copy at +FC, revision copy at +189 and pending clear at +383 still execute. Require exact pending 1, same owner and completed current 1. Skipping the helper alone is insufficient.

The saved-state path reaches the archive read at `A871DF/A8AB7F` and the common reader at `A89933/A8D2D3` before the conditional current-mode check at `A87226/A8ABC6`. The [session worker](dlc-slot-vanilla-lifecycle-audit.md) consumes nested session data. All three archived multiplayer examples have session blobs but no allocated DLC rows. Their setup flags and the Africa control were checked again with both mapped readers. These examples cannot demonstrate a changed multiplayer deposit.

In isolated component tests, the original writers on both profiles emitted identical 408-byte FileDB members (SHA-256 `a2b77bba937c6970e852af22ae5db5a5a509f1f0b90913b94fefd619cf640021`) containing two test namespaces and one independent ore edit. The original readers accepted both fields. The fixture supplied an accepted multiplayer setup and separate session context for reconstruction. The original allocation driver applied the changed GUID and preserved a subsequent edit across another entitlement. A second member with no deposits retained the remaining namespace after deletion of the other. The mode harness separately exercises native request acceptance. These tests establish component compatibility and deterministic fixture bytes. They do not establish which archive reaches a remote peer, the order of consumer policies, live synchronization, reconnect or desync recovery.
