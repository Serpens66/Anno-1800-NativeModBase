# Desync when an AI builds a residence

Ubisoft 34203 (`v18.4.1412158`), RVAs of that image. Read from the game's own desync reports, with static inspection of the call sites. This is a Vanilla fault in the order of the jobs of a game step. The cause was found and reproduced on 30.12.2026 without any mods. NativeModBase 0.19.0 contains the [repair](#repair).

## What happens

An AI player builds a farmer residence (GUID 1010343). The connection from the house to its neighbours is entered through a queued event (`CAreaPathManager::AddTrack`, then `CPropertyResidence7::CreateOrUpdateOutgoingConnection`). Two jobs can take that event from the queue:

| Job | Call site in the stack | Time |
| --- | --- | --- |
| Closing job `E7340 -> E7110 -> 336FB0` after all regions finished their tick | `1F6E6D9` | same step |
| Meta game dispatch `333DE0` | `333FAC` | start of the next step |

If the closing job runs too early, the event waits for the next step. When this happens on one computer only, the game reports a sync error for the step in which the house was built. The path to the closing job is described in the [save design](dlc-slot-persistence-design.md).

## Cause

The game computes the regions of a step in parallel. Every region job has a completion byte `+8`. The last finished job starts the closing job. The completion bytes still hold "finished" from the previous step and are cleared one by one:

1. The dispatcher `E39C0` updates the list of regions (`E432B -> E6230`) and submits the group job (`E4491`). It clears the byte of the region on screen only afterwards (`E44A5`).
2. The group job `E61A0` clears the byte of one region (`E61D9`), submits this region (`E61F3`) and only then goes on to the next one.
3. Each region job `E82D0` sets its own byte at the end (`E8314`) and calls the check `E6BD0`. The check submits the closing job `E7340` (`E6C77`) if all bytes are set, once per step (armed flag, group `+38`, consumed at `E6C2F`).

If the first region finishes before the byte of another region was cleared, the check reads the old value and submits the closing job too early. Events of the slower region then wait for the next step, on this computer only. That is the desync.

The dispatcher reads the bytes of the group job and the closing job before the next step, but not those of the regions. After an early closing job it can therefore start the next step while a region still computes.

## Reproduction

Test module `racetest`, 30.12.2026, private matches of two computers with no mods and no NativeModBase. It counts closing jobs that start while a region still computes ("early") and steps that start while a region still computes ("overlap"). It can pause the game at both gaps.

| Setup | Result |
| --- | --- |
| No pause | 3 early closing jobs by themselves, one on the host and two on the second computer, in about eight minutes of play together. No desync from them |
| 3 ms after the first region was submitted, host only | 25 early closing jobs in a row, desync in step 559. Same event as in the reports below: farmer house of an AI, handled one step later on the host |
| Same pause, all bytes cleared before the first region starts | 0 early in 2.5 minutes, no desync |
| 3 ms before the byte of the region on screen is cleared | 0 early |
| 25 ms at this second gap | 30 early, desync in step 2239, same pattern |
| 5 ms and 25 ms on both computers, bytes cleared first | 0 early in 2 minutes, no desync |
| Host alone, 3 ms, slowest region needs 150 ms more, bytes cleared first | 0 early, 0 overlap in 75 seconds |
| Same match, clearing switched off | overlap in every step, crash after 10 seconds |

A first run of the last setup also crashed. There the repair had been switched on in the middle of a match, and the overlap kept itself going: a late region marks itself as finished in the following step. Both crashes ended in exceptions thrown by the access check `D2C10`, once called from the event dispatch `1F6D7F0` and once from `40F5F0`.

The pauses are artificial. They show that the gap is sufficient for the desync and for a crash, not how often this happens in normal play. The module's hooks also shift the timing slightly.

## Repair

Clear `+8` of all regions in the group list (`+10..+18`) at the end of `E6230`. It runs once per step, before any region is submitted, and the group job is always submitted after it (`r13b` at `E4325` and `E4467`). The later clearing by the game stays harmless. The dispatcher does not read these bytes in between.

Each computer needs the repair for itself. It only restores the intended order, so a mixed match should not be worse than an unrepaired one. NativeModBase owns this place as [simulation.step_order.v1](../../NativeModBase/step_order_api.h), NativeFixes requests it with the option StepOrder.

The functions involved are identical in the Steam version, instruction by instruction, except for addresses:

| Function | Ubisoft | Steam |
| --- | --- | --- |
| Update of the region list | `E6230` | `E71B0` |
| Dispatcher | `E39C0` | `E4940` |
| Group job | `E61A0` | `E7120` |
| Region job | `E82D0` | `E9250` |
| Check that starts the closing job | `E6BD0` | `E7B50` |

An offline test runs the original group job and the original check of both versions with three regions that finish at once. Without the repair the step is closed after the first region, with it after the third. The Steam version was not run.

Test in the game, Ubisoft, two computers, 30.12.2026. An artificial pause of 3 ms after the first region was submitted, in part of the runs with 20 ms more for the last region:

| Setup | Result |
| --- | --- |
| Host alone, StepOrder off, 3 ms | 11 early closing jobs in about 150 steps |
| Both computers, StepOrder on, 3 ms and 20 ms | 0 early, 0 overlap in about 2700 steps, no desync |
| Three more starts with the final version, two of them from a save | 0 early, 0 overlap, no desync |

The lobby shows a different StepOrder setting as a mod difference and does not let the second player become ready.

## The match runs behind the loading screen

The game asks for a pause while it loads and again when the loading screen waits for "Set sail". Both requests do not allow multiplayer, so they are dropped there. A common start would not remove this desync, because the gap exists in every step. It avoids that the AI plays ahead. See [pause while loading](simulation-clock.md#pause-while-loading).

## Evidence

| Report | Failing step | House built in step | Event handled |
| --- | --- | --- | --- |
| 27.06.2025, own computer only | 591 | 591 | next step |
| 05.07.2025, own computer only | 6015 | 6015 | same step |
| 30.12.2026, host | 541 | 541 | next step |
| 30.12.2026, second computer | 541 | 541 | same step |

- For 30.12.2026 both reports were compared. All 1885 log entries of the three steps are equal except for this one event, five entries that moved to another place.
- No own module appears in the logged call stacks of the event. The two reports of 2025 are older than NativeModBase (first commit 13.12.2026). Which XML or Lua mods ran in 2025 is not known.
- Frequency on 30.12.2026: one desync in ten new matches, each with two people and two AI players and at least 65 seconds in the loading screen.
- The match already runs behind the finished loading screen. Step 540 is about 50 seconds after loading, when the AI places its first houses. The fault can therefore appear before anyone presses "Set sail".

Four other desync reports from 2025 do not show this pattern.

## Crash in the same phase

On 30.12.2026 the host crashed once in the finished loading screen of a new match, 44 seconds after loading. It did not return in ten further matches with a crash recorder. The time fits the first houses of the AI, but there is no crash address. An early closing job can lead to a crash (see Reproduction), so the same cause is possible but not proven.

## Reading a desync report

`Documents/Anno 1800/desync/<id>/*_Partialreport.zip` holds `report.bin`, on every computer its own. It contains the log of the last steps with source file, line, message and call stack. Records are `int32 size, int32 id, data padded to 8 bytes`, ids from `0x8000` are values. The numbers of the ids differ between reports. The main log file of the game does not mention the desync.
