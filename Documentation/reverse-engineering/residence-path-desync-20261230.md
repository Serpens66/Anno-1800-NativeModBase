# Desync when an AI builds a residence

Ubisoft 34203 (`v18.4.1412158`), RVAs of that image. Read from the game's own desync reports, with static inspection of the call sites. This is a Vanilla fault. No fix exists.

## What happens

An AI player builds a farmer residence (GUID 1010343). The connection from the house to its neighbours is entered through a queued event (`CAreaPathManager::AddTrack`, then `CPropertyResidence7::CreateOrUpdateOutgoingConnection`). Two jobs can take that event from the queue:

| Job | Call site in the stack | Time |
| --- | --- | --- |
| Closing job `E7340 -> E7110 -> 336FB0` after all regions finished their tick | `1F6E6D9` | same step |
| Meta game dispatch `333DE0` | `333FAC` | start of the next step |

If the event arrives after the closing job has taken its events, it waits for the next step. When this happens on one computer only, the game reports a sync error for the step in which the house was built. The path to the closing job is described in the [save design](dlc-slot-persistence-design.md).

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

Not traced: which thread posts the event and why it can miss the closing job. No run without mods was made. Four other desync reports from 2025 do not show this pattern.

## Unexplained crash in the same phase

On 30.12.2026 the host crashed once in the finished loading screen of a new match, 44 seconds after loading. It did not return in ten further matches with a crash recorder. The time fits the first houses of the AI, but there is no crash address, so a connection is only a guess.

## Reading a desync report

`Documents/Anno 1800/desync/<id>/*_Partialreport.zip` holds `report.bin`, on every computer its own. It contains the log of the last steps with source file, line, message and call stack. Records are `int32 size, int32 id, data padded to 8 bytes`, ids from `0x8000` are values. The numbers of the ids differ between reports. The main log file of the game does not mention the desync.
