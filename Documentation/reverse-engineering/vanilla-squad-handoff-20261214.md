# Squad flee tasks and per-unit command handoff

This documentation-only continuation narrows report3's pirate attack/avoidance loop. It follows the native task decision, task deque, later task tick and per-unit CommandQueue. Read it alongside the [saved Blake/harbour observations](vanilla-pirate-bug-followup.md#blake-harbour-and-harlows-attack). A saved Flee task and a ship attack state are different layers; coexistence alone does not establish a permanent contradictory command.

## Evidence and scope

All new addresses below are **RVAs in the Ubisoft executable**, image base `140000000`, SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, freshly hashed in this pass. The [receipt](../reference/vanilla-squad-handoff-20261214.json) pins fourteen original-byte spans,3,262 independently decoded instructions,27 complete Binary Ninja Pseudo C exports and the two float constants. Task began2026-12-14 and completed2026-12-15. No Steam equivalence, original-code execution, game/save/MP observation or reproduced oscillation is claimed.

Binary Ninja Free6.0.10905 native MCP and pefile/Capstone were used read-only. Requests, exports and ad-hoc scripts remain local-only under `ModDrafts/Vanilla-State-Chains-20261214/out/`. Failed guessed/mid-function queries are excluded. Explicit contiguous bounds replace initially incomplete unwind fragments for `106DE70`, `106DC70` and `18E0FF0`. A complete returned text page is not necessarily a correct decompilation: `107A4A0` has Guided Analysis/unresolved control flow and is excluded from a complete harbour-classification claim. No annotations or analysis database were saved.

Names such as TickFleeTask and FinishCurrentTask have native diagnostic support. Other labels below describe inspected behavior rather than new public APIs. Register widths and original instructions take precedence over inferred Pseudo C types.

## Reusable function and state map

| RVA | Role and selected contract |
| --- | --- |
| `106DE70` | Decision coordinator; squad is the third register argument, R8. Checks current front Flee task before the selected flee/nearby-attack decision. |
| `106E310` | SquadCheckFlee; accepted flee handling can finish an existing task, find a destination and enqueue Flee. Boolean success does not prove a task was added. |
| `106E890` | Nearby attack decision, called by the coordinator when flee was skipped or returned false. |
| `18E0FF0` | Writes a two-byte movement-class/validity result to the second argument. This is not a single WORD enum. |
| `107ED00` | Flee-position search, with movement byte in R8B and output position in R9. Bounded candidates/navigation tests can fall back to the supplied position. |
| `18D78F0` | AddTaskFlee: RCX squad, RDX packed pair of destination floats. Stores destination QWORD at task `+8` and pushes task to front. |
| `18D6D00` | AddTaskDestroy: its third byte actually selects front versus back insertion. Do not copy that parameter meaning to AddTaskFlee. |
| `18DFAC0` / `901E60` | Current front task lookup / dynamic cast of that task to the Flee class. |
| `18DFB50` | FinishCurrentTask: pops front before type-specific cleanup. Destroy has type1; Flee type5. |
| `18D2E60` / `18DB270` | Squad AI tick dispatcher / TickFleeTask. Enqueueing the task and issuing unit commands are separate steps. |
| `D2F0B0` | CommandQueue position query: output float pair, third byte1 selects the inspected end-command search; AL indicates success. |
| `D246B0` | Positional command construction; selected Flee caller passes DL1 and R8D0. Requires Walking property `16F` before command construction. |
| `D2AEB0` / `D2AA70` | SetCommand clears with byte1, then adds / AddCommand appends the constructed command. |
| `D2B100` | ClearCommands with a conditional removal policy; byte1 does not mean unconditional removal of every command class. |
| `D373B0` | SetStance. The inspected Destroy-task cleanup calls it with byte0; this is not a target-clear method. |

Squad member count is **signed DWORD `+68`**, loaded with MOVSXD. Member records have16-byte stride; storage begins at squad `+8` inline for count≤6, otherwise through its pointer. Each record's QWORD `+8` is a cached object pointer. Pseudo C's inferred wider count does not override this load. Squad QWORD `+70` points to the task deque, whose `+18` head and `+20` count are distinct from the unit vector.

## Decision success, queue insertion and command issue differ

Coordinator `106DE70` first calls `901E60` on its squad. If a front Flee exists, this branch does not run its strength-based flee/nearby-attack decision again. With no front Flee and admitted prerequisites, it computes strength summaries and calls `106E310` when the selected opposing total is positive. A false result, or the branch without that positive total, can proceed to `106E890`. A true flee result suppresses this nearby-attack call for this invocation.

The coordinator writes selected simulation-time values to squad QWORD `+A0` for flee handling and `+A8` for an accepted attack. These are outcome timestamps. Their writes alone do not prove a particular cooldown or its duration; the readers would need a separate audit. This chapter does not promote the inferred strength-summary layout to a complete numeric formula.

`106E310` can finish selected existing front-task classes before adding Flee. The movement helper `18E0FF0` loops members and writes **byte0 movement class, byte1 validity**. The class originates from a Walking-related helper; a checked missing second lookup uses fallback8. Final WORD copying merely packs the pair. At `106E812`, the caller tests byte `[rsp+45]`, the validity byte. If false it jumps directly to `106E84B`, which returns AL1. Thus a handled-flee outcome can suppress nearby attack **without reaching position search or AddTaskFlee**.

On the valid path it calls `107ED00` at `106E839` and `18D78F0` at `106E846`. The position search checks candidate patterns, map bounds and a navigation predicate, with a fallback to its input position. A returned coordinate is not proof of a danger-free destination or successful travel.

AddTaskFlee obtains a pooled task, stores the float pair at task `+8/+C`, and calls deque push-front `8FA960` at `18D7C02`. An incoming third byte is homed at entry, but no meaningful policy read is demonstrated in this body. In particular, do not expose it as a proved put-in-front switch: AddTaskDestroy has a separate real conditional insertion branch. No per-unit CommandQueue update occurs merely by storing this Flee task.

## Finishing Destroy does not itself clear the ship command

`18DFB50` removes the front deque entry before dispatching on virtual type getter `+20`. For Destroy/type1 it visits members with CommandQueue property `141` and calls **`D373B0(queue,0)`**. That body's diagnostic is SetStance. It writes stance BYTE `+29` and copies owner position to queue `+2C/+30/+34`; it is not the selected ClearCommands path and does not erase the command list merely by this call.

The task is then cleaned through virtual `+8` and returned to its pool. Some squad-AI tracking values are reset if no later task remains. Flee/type5 has its own cleanup/pool return. These operations retire a squad task; they are not interchangeable with destroying the unit's current attack command.

The dispatcher `18D2E60` runs a sequence of task-type tick routines when its unit-count and other guard admit the update. `18DB270` is one of those calls. Each tick checks its relevant front task. The precise world scheduler order against every combat property remains open, but the explicit later command-writing stage is now identified.

## TickFleeTask replaces the destination conditionally

`18DB270` obtains the front Flee with `901E60`, reads destination floats `+8/+C`, and visits members having both a cached object and CommandQueue. It calls `D2F0B0(queue,outXY,1)` at `18DB4D5`. That query initializes the output from owner position and tries a command-position virtual call; its boolean result must be checked separately from those output bytes.

When the query fails, or the queried destination is more than **2.0 native coordinate units** from the Flee destination, the tick constructs a positional request and calls **`D246B0(queue,1,0,...)`** at `18DB5CB`. Threshold2.0 is independently read as float bits `00000040` at data RVA `550A568`. A valid destination at distance≤2 takes the branch without this replacement; equality does not force a new command.

With Walking present, the selected constructor builds the command record through `13B7E10`. Its false third argument takes `D2AEB0` SetCommand, which invokes **`D2B100(queue,1)`**, then AddCommand `D2AA70`. ClearCommands temporarily moves the old list aside, asks each command virtual `+48` whether it can be removed, and partitions removable entries from survivors. It clears queue `+28` when the removed entry was current, invokes a Walking helper on admitted removals, runs termination virtual `+68`/destruction, restores survivors, resets queue `+B4` and calls another helper. The complete meanings of every command-class policy and that final helper are not established here.

Consequently, a future fix must not assume that SetCommand always discards every previous command subtype. Conversely, observing an old attack state before this later tick is insufficient evidence that the Flee task never issues movement.

## Completion requires any admitted member near the destination

The same tick then computes distance from the object's position floats `+40/+48` to the task destination. The second threshold is **10.0**, bits `00002041` at `550A7B4`. Strict distance **<10** latches a boolean true; subsequent farther members do not reset it. After the loop, a true latch calls **FinishCurrentTask at `18DB643`**.

This is **any processed member near the target**, not an all-members-arrived test. It is also not a checked path-completion or successful-shot result. Members without the cached object/CommandQueue do not participate. For a one-member squad, the any/all distinction disappears. The earlier saved Blake examples must not be reinterpreted as a multi-unit completion defect solely from this condition.

Once Flee leaves the front, the coordinator's front-Flee guard no longer prevents a later nearby-attack decision. This closes a concrete place where attack/flee cycling could resume. It does **not** show which hostile tower contributes danger, why that destination was selected, whether the next decision really reacquires the same target, or whether the reported back-and-forth is persistent. No unconditional fix policy follows from the static chain alone.

## Remaining causal joins

- Record the exact selected squad/task, unit command and position around successive decision/tick boundaries in a failing scenario; saved-state coexistence alone cannot supply their order.
- Close harbour/tower danger collection and the numeric strength operands with original instructions. The unresolved `107A4A0` export is not that proof.
- Close relevant command-class virtual removal policy, failed navigation and reacquisition/cooldown readers before changing command cancellation or Flee completion.
- Keep property-level `D32DD0` ExecuteFleeBehaviour separate: it has its own CommandQueue/retaliation gates and is not automatically the producer of a squad Flee task.

All changes in this pass are documentation. Earlier pinned chapters and receipts retain their original bytes; this chapter is an additive refinement.
