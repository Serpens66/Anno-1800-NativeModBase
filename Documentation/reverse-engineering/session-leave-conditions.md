# SessionLeave and activation of child conditions

Offline static audit of the installed Anno1800.exe, SHA-256 B02B7B98761D6138093010B0E01C327C14F904822A4391D2C32A10E27E709535, pefile 2023.2.7 and Capstone 5.0.7. Hex addresses below are RVAs. Recheck the supplied executable by following the tables and call sites below. XML references use the extracted data/config/export/main/asset directory. No multiplayer run or save test.

See [NonNetwork conditions and multiplayer sync checks](nonnetwork-conditions.md) for the serialized IsNetSafe field, complete event inventory, NotificationRemoved comparison and the path from activation to a per-step mismatch.

For comparison with the other 25 specializations, see [the complete event delivery inventory](nonnetwork-event-delivery.md).

## Event delivery

- datasets.xml:2836 gives SimpleEventType SessionLeave ID 14 decimal. Internal index 12 decimal maps to 14 via 19766E0 and the WORD table 50EAF60. Follow CConditionEvent<12>, not specialization 14. Factory 198A7B0 selects vtable 51A97E8. Initializer 1990330 enables empty context matching for the event property and explicitly clears condition byte +40 at 1990513. SetupNewCondition 98EA60 uses manager counter +474 and NonNetwork%d for this branch, versus +470 for the ordinary branch. These are setup counters, not increments inferred from an activation log.
- LeaveSession 891140 writes command data and also dispatches key 62BD5C8 directly at 891546..891589. Command handler 14EC1F0 establishes participant TLS +1574 (serialized or current context), reads a DWORD and WORD and calls PeerLeftSessionNet 890460 at 14EC3BD. That path also dispatches 62BD5C8 at 890A61..890AB9. The direct path obtains its DWORD via virtual slot +1E8. Equal payloads, ordering across peers and duplicate delivery to a given active listener are not assumed.
- Subscription 198CA80 binds 198D4A0. The callback compares TLS participant with the condition manager lookup (13C91D0, record +10) before proceeding. This is not a shared-slot requirement. Byte +40 zero skips the event diagnostic but still reaches 1975D30 (waiting state and ancestor checks) and the context checks at 198D9E2. With +287 set and empty context length +1C8 the event matches without comparing the session value. Accepted events passing optional filters increment +278 and can latch +285 at 1975ED0. Default threshold is one (198A878). Evaluator 1934C90 returns zero on latch, otherwise -1.

## Why SessionEnter differs from SessionLeave

Both specializations clear IsNetSafe. Their event producers differ. A condition can omit its own sync trace even when the event that feeds it arrives through network command processing.

| Event | XML ID / internal index (decimal) | Event key RVA | Directly observed dispatch sites |
| --- | --- | --- | --- |
| SessionEnter | 13 / 11 | 62BD5B0 | PeerEnteredSessionNet at 89007D |
| SessionLeave | 14 / 12 | 62BD5C8 | LeaveSession at 891546 and PeerLeftSessionNet at 890A61 |

On the same executable identified above, 14EBF80 installs participant TLS +1574 (14EBFF2). With a world available it reads a DWORD and WORD from the command stream, calls 88FD00 at 14EC14D, then restores the previous participant at 14EC1CB. PeerEnteredSessionNet assembles the DWORD, a per-peer byte and the peer WORD at payload offsets 0, 4 and 6. The diagnostic-off branch at 88FD6E also reaches 89007D. The listener loop passes the payload address at 8900D4..8900DC.

198B8A0 binds 198C3D0 for the entry key. 198C409..198C41B checks the current participant against the condition owner. With +40 clear, control still reaches 198C90B. The waiting and ancestor checks, empty-context match or predicate/field comparisons and call at 198C973 lead to the shared event counter and latch. Check the actual XML context before generalizing across filters.

With matching prior state, listeners and command delivery, both machines can thus evaluate the same participant's entry in the same step while their local cameras show different sessions. An ordinary child can then produce matching registrations. The extra local leave path provides a possible timing difference that the observed entry path lacks. Even for leave, delivery through two paths does not guarantee two accepted events or different updates. The parent must still accept the event and advance at a different time for this explanation to apply.

Scope is the direct code references to the entry key, its event name and the identified network handler. No second direct local entry producer was found. Indirect producers, all load paths, arbitrary child predicates, Lua and action side effects are not certified. This comparison does not date either leave callback in a particular multiplayer report.

## Activation precedes the child result

- Update 13CAED0 calls slot +130 and stores the result at +15C. On transition to zero the ordinary parent path reaches 13CB042 then 13C9A70. Child activation at 13C9AF5 or 13C9B51 precedes aggregation at 13CB1C3 for sequential/parallel modes. A pending child in 13C9900 can return -1 and defer completion at 13CB1CC.
- IsMultiplayer is internal index 81 decimal (name resolver 212FB50, pointer table 52BB1B0). Factory jump table 1930A10 leads to 192F9B7, constructor 19439B0 and vtable 51CE680. Base constructor 13C64E0 defaults +40 to one with an optional creation-context override. Slot +108 at 1B05360 reads the game mode byte at manager +62 and returns zero when set, one otherwise. Wrapper 13CBE70 uses +16C (loaded at 13C8A0B, serialized as IsNegated at 13C7D8C) to turn zero into -1 and -1 or one into zero when negated. See properties-toolone.xml:3730 and the top-level negated mode check in assets.xml under GUID 10000108.
- ActivateCondition 98CA00 requires a non-null condition, nonzero +40 and enabled diagnostics (62B6FC8) for the ConditionManager.cpp line 541 registration record at 98CDC4. The record precedes the existing-key check 98CE87, conditional insertion, already-active check and optional immediate update at 98CF3A. It establishes an ordinary activation attempt, not a fresh allocation, successful evaluation or action execution.

A local leave can therefore advance a parent before corresponding network processing and expose an ordinary child to different activation timing even with one peer per company. To exclude multiplayer from the whole branch, place the negated mode check above the event and keep actions behind that check. Verify reset and repeat behavior separately. An isolated registration difference cannot establish the first divergent writer, the compared checksum or the cause of a specific disconnect. Compare earlier state, both delivery paths, active keys and later ticks on both peers. No claim about all event types or all multiplayer configurations.
