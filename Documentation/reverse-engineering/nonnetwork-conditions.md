# NonNetwork conditions and multiplayer sync checks

A condition instance carries a Boolean called `IsNetSafe`. When false, the condition manager uses its NonNetwork key space and skips selected sync records for that instance. The condition still receives events, changes state and can activate children. A child has its own flag. **A local event can therefore cause a multiplayer mismatch at child activation, before any action runs.** The flag describes how the engine treats one instance. It cannot certify the safety of a trigger tree.

See [event delivery for all 27 specializations](nonnetwork-event-delivery.md) to distinguish command dispatch, local callbacks, notification filters and unverified producers.

## Which conditions are marked NonNetwork?

For a freshly constructed `ConditionEvent`, these **27 of 129** specializations explicitly clear the flag. Names are the XML choice values. IDs and indexes are decimal. The last two columns give hexadecimal RVAs in the audited executable. The other 102 specializations have no equivalent direct clear in their inspected initializers.

| SimpleEventType | XML ID | Internal index | Initializer | Store of zero |
| --- | ---: | ---: | --- | --- |
| SessionEnter | 13 | 11 | 198F2F0 | 198F399, 198F47F |
| SessionLeave | 14 | 12 | 1990330 | 1990513 |
| ObjectSelected | 29 | 26 | 199F910 | 199F9B9, 199FA9F |
| CameraSequenceEnd | 36 | 31 | 19A6700 | 19A68A8 |
| ChangeSelection | 40 | 32 | 19A82E0 | 19A8389, 19A846F |
| UbiservicesNewsReceived | 46 | 37 | 19AD570 | 19AD619, 19AD6FF |
| NotificationTriggered | 52 | 43 | 19B4490 | 19B4638 |
| NotificationRemoved | 53 | 44 | 19B5560 | 19B5708 |
| EnterUIState | 56 | 47 | 19B9180 | 19B93E8 |
| LeaveUIState | 57 | 48 | 19BA050 | 19BA2B8 |
| CloseUIState | 136 | 49 | 19BB6A0 | 19BB908 |
| DragOperationInProgress | 58 | 50 | 19BCB00 | 19BCBA9, 19BCC8F |
| NewspaperEditNotificationClicked | 60 | 52 | 19BEBE0 | 19BEDC3 |
| IniFileChanged | 75 | 67 | 19D26E0 | 19D28C3 |
| TutorialSystemStateChanged | 80 | 72 | 19D7BA0 | 19D7D83 |
| OnlineStateChanged | 87 | 78 | 19E08C0 | 19E0969, 19E0A4F |
| MovieFinished | 91 | 82 | 19E3E20 | 19E4003 |
| UplayActionUnlocked | 92 | 83 | 19E55A0 | 19E576F |
| UplayRewardUnlocked | 93 | 84 | 19E6B40 | 19E6D0F |
| NotificationSideArchiveAdded | 94 | 85 | 19E7E20 | 19E7FC8 |
| NotificationSideArchiveRemoved | 95 | 86 | 19E8FF0 | 19E9198 |
| NotificationOnScreenAdded | 98 | 87 | 19EAB60 | 19EAD08 |
| ScreenshotTaken | 100 | 88 | 19EC070 | 19EC253 |
| NotificationOnScreenRemoved | 99 | 89 | 19ED1E0 | 19ED388 |
| ShortcutChanged | 104 | 92 | 19F03D0 | 19F05B3 |
| WorldMapClick | 106 | 94 | 19F3DD0 | 19F3FE9 |
| CameraControlSwitched | 119 | 102 | 19FF7B0 | 19FF993 |

Do not infer the flag from a name. For example, `ConditionEvent` with `ObjectSelected` and the separate `ConditionObjectSelected` use different constructors. The same distinction matters for `ConditionGUIEvent` versus `EnterUIState`. Local input can also reach an ordinary condition. Absence from the table provides no multiplayer guarantee.

## Scope and exceptions

- The serializer at 13C7CFE passes condition byte +40 with default one and field name `IsNetSafe` (50FC938). Base construction sets one at 13C6529. At 13C65D6..13C65FD a present manager +538 context with byte +31 set supplies its byte +30 instead. The specialized event stores above run after base initialization. This is native instance state. No corresponding XML switch was found in the extracted templates or properties.
- 1924A00 sets that optional value from DL. 98F841 passes false before 98EF30, while 990BAE passes true in the asset-created-by-participant path. 1924FB0 restores or removes the scoped context. DEFD00 also establishes false around an action path. Consequently an ordinary type can take the NonNetwork path depending on the caller. A type list alone cannot classify every live or restored instance.
- For the 129 condition name slots, 192CF50 dispatches through 1930A10. Event uses slot 2. HappyEvent and FakeDescription go to the default branch at 19309D8. The remaining 126 slots showed no additional condition-specific forced clear in the inspected construction paths. The review followed base and derived construction including forwarding thunks. Stores in action objects, creation contexts and unrelated temporary records with the same offset do not identify a condition. This is a static constructor inventory, with no universal claim about later mutations, mods or save restoration.
- SetupNewCondition at 98EACE selects +470 for ordinary IDs or +474 and `NonNetwork%d` for the separate series (98EE35..98EE5C). Both counters occur in manager serialization (989F6F..989FAD). A registration record alone does not imply a new ID allocation.
- The flag gates selected records in ActivateCondition (98CA3D), deactivation (98D04A), DeactivateDelayed (13CA1A5) and the event callbacks below. A skipped record does not suppress the underlying operation. In particular, the key lookup, possible insertion and activation checks at 98CE74 onward still run. Nothing here guarantees that actions, saved state or other conditions are ignored by multiplayer.

## Why an extra registration can cause a desync

The displayed line is evidence of a call into the sync tracer. The tracer uses binary argument data for the comparison. Reading a text diff alone does not reproduce the compared values.

1. With tracing enabled and +40 nonzero, ActivateCondition prepares key, type and GUID, then calls 12F780 at 98CDC4 for ConditionManager.cpp line 541. The call precedes the existing-key check at 98CE87 and optional immediate evaluation at 98CF3A. A failed or pending result cannot undo it.
2. 12F780 increments a statistics counter at 12F820 and passes the argument buffer to 131990 at 12F92A. The latter reads its length and pointer (131AD3..131AD7), processes the payload via 1F8AB40 at 131BE0 and updates two running values at record +30 and +38 (131CB0..131D22). The tracer therefore does more than count messages. Do not equate the printable line, stack metadata or the statistics counter with the compared value.
3. 12FC90 selects records matching the network step at record +18, including the checks at 12FD62 and 12FDC2. 128DD0 combines their +30/+38 values and stores the result and step at +12C0/+12C8. It puts the same pair into the outgoing record at +1308, offsets +18/+10, and hands it to 110E50 before advancing the step.
4. 129900 passes the received record to 12B9E0. With the sync checks enabled, 12BA5A..12BA83 selects a slot by step modulo ten. An empty or older slot can accept a first value at 12BCE7. For the same step, 12BAAC compares the value and 12BAB5 marks a mismatch when unequal. Further handling depends on the number of reports and the controller callback. A matching later game state cannot retroactively change the value already compared for that step.

### SessionEnter and SessionLeave

The [entry and leave comparison](session-leave-conditions.md#why-sessionenter-differs-from-sessionleave) found network command delivery for both events and an additional direct local dispatch for leave. An ordinary child under SessionEnter can register consistently on both machines. The flag alone does not establish a timing difference.

### SessionLeave with a negated multiplayer child

See [event delivery and child evaluation](session-leave-conditions.md). Each machine can process conditions for the same simulated company even if different people control different companies. The event handler checks the current participant context. A local leave can be observed before the corresponding network command is processed elsewhere. If the parent's update falls between those deliveries, only the first machine may activate the ordinary child in that step. This needs no second user controlling that company. The event can also arrive on both machines in time for the same update. Dual delivery alone proves no mismatch.

A supplied three-tick comparison showed one extra host registration of IsMultiplayer at GT 351. This identifies a concrete input to the sync calculation. The extract lacks both raw step values, earlier state and callback timing. It does not show whether delivery was early, absent, filtered or already divergent. A game tick label alone does not establish a network step number. The same mechanism can affect other normal children even if they never succeed.

### NotificationRemoved in Coop

RemoveNotificationFromQueue (3CD8B0) dispatches key 62BD7F0 at 3CE08E and 3CED76 on different paths. 195E0D0 binds 1970840. At 1970879..197088B the callback requires the current participant to match the condition owner. +40 zero skips the event trace and reaches 1970D7B. Waiting/ancestor checks, optional context matching (including comparison with payload +8 at 1970DFB) and 1975ED0 still apply. The latter can increment +278 and set +285 once the threshold is reached. The XML template defaults EventCount to one. Vanilla assets.xml:751348 illustrates ContextData `Noti_DynamiteHit`.

A participant check cannot distinguish two Coop peers sharing the same company. If only one peer removes a matching notification, only that peer may advance the condition. A subsequent ordinary child activation or a gameplay change can then diverge. The reported Coop failures are consistent with this mechanism. We did not reproduce them or establish which downstream operation differed. No direct comparison of visible notification queues is implied.

## Verification and limits

Static x64 audit using pefile 2023.2.7 and Capstone 5.0.7. Anno1800.exe SHA-256 `B02B7B98761D6138093010B0E01C327C14F904822A4391D2C32A10E27E709535`. Extracted data/config/export/main/asset/datasets.xml SHA-256 `814E866F3BD38B271E0AA4FA91A1080E9E64121D54431D98C74D916739C30A48`. See also templates.xml:1086, properties-toolone.xml:1775 and datasets.xml:2836, 2970, 3124.

To reproduce, resolve condition names via 212FB50 and pointer table 52BB1B0. Follow Event through 19344D0 to the comparison chain at 194D5C0. Follow each mismatch to the next specialization, including cases with a separate allocation helper. Join all 129 internal indexes through 19766E0 and WORD table 50EAF60 to SimpleEventType by ID. The two ID sets match exactly. Inspect each derived initializer after 1AF6550 for writes to the condition base and check the return paths. Recheck all mappings for another executable.

For a specific incident, compare the earliest disagreeing network step on both machines, the preceding state, participant and peer, direct and command delivery times, parent latch, child key and first differing trace payload. Test the same start state with the local branch excluded from multiplayer. No live multiplayer, save/load or action-by-action certification was performed.
