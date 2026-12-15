# Pirate comeback: restored quests, terminal states and presence removal

This additive audit extends [Pirate comeback](vanilla-pirate-comeback-20261214.md) for bug report 2. It establishes how a restored runtime quest can reach the Pirate callback, why an aborted quest rearms the comeback deadline, and why removal from the active quest list does not itself break callback lookup. It also corrects the earlier field-width description: **QuestState is WORD at `+1F0`, with a separate assignee WORD at `+1F2`.** Historical receipts remain unchanged.

## Evidence and boundary

All new native semantics are **Ubisoft-only**, full image SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version `21.35902.2.34203`. Addresses below are RVAs, image base `140000000`. The [receipt](../reference/vanilla-pirate-load-closure-20261214.json) records a fresh full-image hash, five current Vanilla XML hashes, 21 complete Binary Ninja Pseudo C exports, and independent Capstone decoding of 3,818 instructions in 17 selected byte windows. Small no-unwind lookup/conversion leaves were checked through all local exits. Larger byte windows are selected PE unwind extents, complemented by full decompiler bodies; they are not a claim that every called subsystem was audited.

Raw exports and source probes are local-only under `ModDrafts/Vanilla-State-Chains-20261214/out/pirates`. No game, save, original-code execution, mod edit or Steam equivalence test was performed. The exact load-time producer in a reported failing save remains open: the audit proves a compatible **presence-removal abort path**, not that every reload executes it.

## State storage and ordinal correction

`DEA1C0`, diagnosed as `CQuestInstance::SetQuestState`, reads the old state with `movzx r15d, word ptr [rcx+1F0]` at `DEA1EE` and writes `mov word ptr [rdi+1F0],r14w` at `DEA2A2`. The Pirate callback at `10A68AB` likewise compares **WORD** `[quest+1F0]` against 4. A DWORD read here would combine the state with its assignee. Use instruction widths when correcting inferred Pseudo C types.

The current `QuestState` dataset 382 has noncontiguous public IDs. Native helper `DF7170` reaches `6BCE2A0`, which bounds a signed16 native ordinal to 0..6 and reads WORD table `5122160`. Its exact values are `[0,2,3,4,5,6,7]`:

| Native WORD | Dataset ID | Name | Terminal |
|---|---|---|---|
| 0 | 0 | Triggered | No |
| 1 | 2 | Active | No |
| 2 | 3 | Reachable | No |
| 3 | 4 | Reached | Yes |
| 4 | 5 | Failed | Yes |
| 5 | 6 | AbortedAutomatically | Yes |
| 6 | 7 | AbortedManually | Yes |

This is independently consistent with the state setter's dispatch: native3 calls success routine `DEB0C0`; native4 calls failure routine `DEBF40`; native5 and6 call `DEC800` and `DECB50`. Therefore **Pirate's native state4 branch is quest failure**, not success and not public Dataset ID4. For a player objective to destroy the returning pirate ships, a failure leading to Pirate resettlement is coherent. It does not prove which particular fleet movement or objective transition makes that quest fail.

## Actual runtime quest restoration

The component serializer in the preceding chapter already proves that Pirate stores `ComebackQuestIDs`, timer/deadline and presence. The quest instance side is now joined:

1. List codec `9F0A80(serializer, name, vector, factoryContext)` uses serializer byte `+40` to select its read direction. On read it resets the vector end, enters the archived children, and calls `9F6450` for each saved quest definition GUID. When a runtime instance was created, it calls **`DE9430(instance, serializer)`**.
2. `9F6450` reads the `questGUID` DWORD, resolves its definition through `F43D90`, then calls `F349F0` with fifth argument byte1 and appends the returned instance to the supplied vector.
3. Factory `F349F0` obtains a provisional runtime ID from context `+40` through `0962F0`, allocates `0x248` bytes, and invokes constructor `DE6E80(instance, runtimeID, definition, startData, metadata)`. The ordinary factory callback at context `+38`, virtual slot `+10`, is called only when fifth argument is false. **The load flag1 bypasses that ordinary new-instance callback.** This does not imply that all load registration is absent.
4. The subsequent instance codec **restores `QuestID` into DWORD `+238`**, replacing the provisional constructor value. A saved runtime ID is therefore handled as data, not silently equated with the definition GUID at `+1E8`.

Selected `DE9430` fields:

| Archive field | Runtime storage | Native codec / consequence |
|---|---|---|
| QuestState | WORD `+1F0` | `DFD640`; enum codec with name/value fallback |
| QuestAssignee | WORD `+1F2` | `234D80`; participant, distinct from state |
| QuestAssigneePeer | WORD `+1F4` | `41F1E0` |
| AbortReason | WORD `+1F6` | `DFD820`; separately persisted enum |
| QuestID | DWORD `+238` | `099720`, default0 |
| StartTime / ActiveTime / EndTime | QWORD `+200 / +208 / +1F8` | `2353D0` |
| Quest objectives | container pointed to by `+210` | Objective graph is serialized; its correctness is not established by field presence |
| StartQuestData | structure `+20` | `E08A20` |
| StartSessionGUID | DWORD `+23C` | `099720` |
| QuestMetaData / SpawnedObjectsByAction | `+190 / +1D0` | Metadata and spawned-object reference collections |
| SerializeReferences | DWORD `+240` | `099720` |
| IsTimedQuest / IsMinimized | BYTE `+246 / +247` | `099A40` |

Constructor `DE6E80` initializes invalid/default state and participant values and creates the objective container. Initialization method `DE7350(instance, loadFlag)` resolves definition-related data but returns early for a nonzero flag before the ordinary assignee/time/session initialization. Its complete load caller ordering has not been joined. Do not infer either that saved assignments are overwritten unconditionally or that every objective reference necessarily resolves.

Current direct quest assets `153262` (Harlow) and `153272` (La Fortune), template `A7_QuestDestroyObjects`, have no BaseAssetGUID. They identify giver73/76, immediate activation, `QuestTimeLimit=0`, `IsAbortable=0`, hidden tracking, and destroy-object prebuilt groups `PirateHarlowResettleGroup` / `PirateLafortuneResettleGroup`. The companion trigger quests are `153266` / `153274`. Full extracted assets and their hashes are recorded locally. These values establish the intended references; they do not prove that the loaded prebuilt groups are populated correctly.

## From a state writer to OnEndQuest and Pirate handling

The state write and the manager's end event are separate stages:

```mermaid
flowchart TD
  A[Quest update or external writer] --> B[DEA1C0 writes WORD state]
  B --> C[Terminal state 3 through 6]
  C --> D[9C65B0 removes from active list]
  D --> E[9C44C0 appends to retired list]
  E --> F[OnEndQuest registry 62BD6A0 emits runtime QuestID]
  F --> G[10A6860 checks Pirate tracked IDs]
  G --> H[9C39B0 searches active then retired]
  H --> I{Resolved state is native4?}
  I -->|Yes| J[10A5F00 resettle path]
  I -->|Other state| K[10A6CC0 rearm deadline]
```

`9BFB80` performs the selected ordinary QuestManager tick: it copies the active list, sets the recipient TLS context for each instance, calls `DE9DA0`, then later drains terminal quests through `9C65B0`. The drain selects unsigned16 `(state-3)<=3`, compacts active pointer vector `manager+120..128`, and calls `9C44C0` for each collected instance with its assignee WORD `+1F2` as recipient context.

`9C44C0` requires an instance and its definition/configuration. It appends the quest pointer to retired vector `manager+138..140` **before** dispatching copied callbacks under key `62BD6A0`; each receives runtime DWORD `quest+238`. Lookup leaf `9C39B0(manager, runtimeID)` scans active pointers first, then retired pointers, testing DWORD `+238`. Therefore **removing a quest from the active list before OnEndQuest does not imply lookup failure**. The second list specifically permits this ordinary callback path to resolve the ended instance.

Pirate callback `10A6860` first requires the emitted runtime ID in its tracked ID vector. On a match it clears that vector's logical end to its beginning, resolves the quest, and branches on the WORD state. State4 tail-calls `10A5F00`; every other resolved state tail-calls `10A6CC0`. A missing instance returns after the IDs were cleared, without either tail-call. This missing-lookup case is distinct from an automatic abort: automatic abort state5 is found and rearms. The preceding timer audit owns the deadline formula and its admission conditions; invoking its writer is not evidence that a fleet immediately spawned.

`DEA1C0` itself rejects transitions from a state already in3..6, invokes copied before-change handlers, re-reads the current state before its WORD store, executes state-specific hooks, and stores terminal end time before the ended hook `DED790`. It later publishes a state-change event. The manager's end event is not a direct call at the state store; reentrant handler effects and tick scheduling must be kept separate.

## A concrete external abort producer: Pirate presence becomes false

The previous audit established `10A5E50(Pirate, bool)` as a presence writer with immediate/deferred dispatch. The receiving operation `10C6070(packet)` now closes an important downstream edge: **packet byte0=false calls `9C8F70(QuestManager, participantWORD at packet+2)`**. A true packet takes a different participant-pool operation and is not assumed symmetric. Deferred wrapper `10C61A0` transports the captured packet; this audit does not prove all scheduling and multiplayer orderings.

`9C8F70` walks participant pools and active quests. Its instance branches are:

| Instance relationship to removed participant | Write | Terminal result |
|---|---|---|
| Assignee WORD `quest+1F2` equals participant | `SetQuestState(4)` | Failed |
| Otherwise, quest definition's giver resolves to that participant | WORD `AbortReason+1F6=3`, then `SetQuestState(5)` | AbortedAutomatically / ParticipantRemoved |
| Neither relationship resolves/equates | No selected instance-state write | Other pool effects remain separate |

The giver branch resolves config `+148` through the asset/property route `20243E0` and reads participant WORD `+2C`. Exact instruction context fixes reason3: `9C9095` sets EBP=-1; `9C909A` forms R14D=EBP+4; `9C9101` stores R14W at `+1F6`; `9C9109` prepares state5. Current `QuestAbortReason` dataset1806 names ordinal3 `ParticipantRemoved` (public ID3). The distinct dataset entry `PiratePresenceChanged` has public ID13; it must not be substituted as this branch's observed reason.

This gives a concrete conditional causal chain: **if the false-presence operation is processed for a Pirate while a tracked destroy-fleet quest remains active with that Pirate as giver**, it can write reason3/state5; manager retirement preserves lookup; Pirate OnEndQuest clears the tracked IDs and rearms instead of resettling. The giver/assignee distinction matters: an instance assigned to the removed participant takes state4 instead. What remains unproved is whether a particular bad reload sends the false operation, when giver properties become valid, and whether it happens before normal objective completion. Static compatibility is not a reproduced root cause.

## Other terminal writers and the load-repair exclusion

Selected update `DE9DA0` can write native3 when objective-container byte `+8` is true; it can write native5/reason0 after the configured preactivation timeout, native4 after the active timed-quest timeout, and native5/reason1 after a requested precondition recheck fails. The comeback XML's zero `QuestTimeLimit` should not be used to erase every other timeout or precondition contract without checking its actual configuration binding. No evidence here establishes that an empty or unresolved loaded prebuilt group sets the completion byte, or that it causes a particular failure/abort state.

Load-repair routine `9C9700` is **not a blanket comeback abort**. Its selected zero-argument branch explicitly cancels quests `0x25662`, `0x25663`, `0x25664` with native abort reason10 and state5, and invokes participant repair helpers with version flags at `+230/+234`. Current `QuestAbortReason` ordinal10 names `SavegameFix` while its public ID is12. The directly selected repair bodies target tutorial/special quests, not comeback GUIDs153262/153272. This narrows the search; it does not exclude other load-time participants, event handlers or objective processing.

## Remaining work for a bug-specific investigation

The useful observation points are now the values and ordering at actual instance restore `DE9430` (`QuestID`, state, assignee, reason, objective graph), presence packet `10C6070`, giver/assignee branch `9C8F70`, terminal write `DEA1C0`, retirement/event `9C44C0`, and Pirate callback `10A6860`. A future permitted runtime investigation could correlate these against the saved tracked ID vector and group names without conflating definition IDs, runtime IDs or public enum IDs.

Still open: the complete generic lifecycle caller ordering for Pirate virtual `+28 ->10A3510`; loaded prebuilt-group/objective restoration and completion semantics; the first erroneous state writer in an affected save; all peer/deferred dispatch timing; and whether a proposed mod fix preserves every normal comeback outcome. No code change is justified solely by the conditional abort path documented here.
