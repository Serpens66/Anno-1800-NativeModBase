# Which NonNetwork events arrive through multiplayer commands?

All 27 events below explicitly clear `IsNetSafe` in their initializers. That flag affects tracing of the condition instance. It says nothing about how a message reaches the listener. See the [constructor inventory and sync checks](nonnetwork-conditions.md) for XML IDs, instance overrides and the consequences of activating an ordinary child.

## How to read the evidence

- **Command** (1) means the event dispatch was found inside a multiplayer command handler. No separate local dispatch was found. This is the strongest evidence for matching delivery, assuming identical prior state and listeners.
- **Both** (1) means the same listener list is invoked by a command handler and separately by a local operation.
- **Filtered** (4) means a multiplayer command can lead to the operation, but each machine decides whether to emit the event from its own queue, archive or display state. There are also local paths. Never assume a matching callback merely because a command was shared.
- **Client** (19) means only client-side emission was established in this audit. This includes account/service callbacks and local queue processing. A scenario, simulation event or network command can still be an earlier cause. Static evidence cannot exclude every indirect caller.
- **Open** (2) means the listener was found but delivery to that listener remains unresolved. Treat these events as unsuitable for assuming synchronous delivery.

The two session rows are the comparison cases. Among the **other 25**, no additional event met the Command criterion. This does not imply that every use of a Client or Filtered event desynchronizes. The important question is whether machines produce the same downstream sync inputs in the same step.

## Delivery inventory

All addresses are hexadecimal RVAs. The key is the address of the listener list. The callback is the native ConditionEvent receiver. Dispatch sites are the instructions loading the list for invocation, in the order discussed in the last column. A dash indicates missing evidence.

| XML event | Route | Key | Callback | Dispatch sites | Observed producer or boundary |
| --- | --- | --- | --- | --- | --- |
| `SessionEnter` | Command | 62BD5B0 | 198C3D0 | 89007D | PeerEnteredSessionNet. See the [entry and leave comparison](session-leave-conditions.md#why-sessionenter-differs-from-sessionleave). |
| `SessionLeave` | Both | 62BD5C8 | 198D4A0 | 890A61, 891546 | PeerLeftSessionNet and a separate direct LeaveSession path. |
| `ObjectSelected` | Client | 62BC3F0 | 199CF00 | 8DB23F | SelectionManager.AddToSelection. This row concerns the event variant. |
| `CameraSequenceEnd` | Client | 62BDA90 | 19A2DC0 | 873C62, 15FC84C | CameraSequenceManager.EndCameraSequence and ScriptGameSession.StartInitialCameraSequence. A scripted start does not establish synchronized completion. |
| `ChangeSelection` | Client | 62BD7A8 | 19A4980 | 8DDFBB | SelectionManager.SelectionChanged. Local selection state matters. |
| `UbiservicesNewsReceived` | Client | 62B9718 | 19AA0D0 | 1D3B09 | NewsClient.OnReceiveProfileNews, reached from the profile news request path at 1D1E70. Service delivery has no demonstrated common game step. |
| `NotificationTriggered` | Client | 62BD7D8 | 19B11E0 | 3D1F25 | NotificationManager.ActivateNewNotifications processes the local queue. A shared cause for enqueueing does not establish simultaneous activation. |
| `NotificationRemoved` | Filtered | 62BD7F0 | 1970840 | 3CE08E, 3CED76 | RemoveNotificationFromQueue. Removal can follow a command, UI action or queue update. |
| `EnterUIState` | Client | 62BD808 | 19B5880 | 243E20D, 2476C7A | UI state entry in two implementations. The first sets its active byte and obtains the state ID before dispatch. |
| `LeaveUIState` | Client | 62BD820 | 19B6B00 | 243E261, 2476CC1 | Corresponding UI state exit paths. |
| `CloseUIState` | Client | 62BD838 | 19B86A0 | 24882FF | Closing a matching UI state record. Distinct from leaving it. |
| `DragOperationInProgress` | Client | 62BD850 | 19B9590 | 246A5AF, 246A862 | Drag state transitions. DL is one at 246A5AD and zero at 246A860. |
| `NewspaperEditNotificationClicked` | Client | 62BD868 | 19BBAB0 | 9B1D97 | NewspaperManager.ShowLatestNewspaperUI. This is separate from publishing the newspaper. |
| `IniFileChanged` | Open | 62BC880 | 19CEEB0 | - | Listener bound at 19CD840. No matching emitter recovered. The callback also lacks the usual participant lookup. |
| `TutorialSystemStateChanged` | Client | 62BD8E0 | 19D5030 | 223236 | AccountSettings.SetEnableTutorialMode. A local settings change can drive the event. |
| `OnlineStateChanged` | Open | 62BDB38 | 19DC3B0 | - | Listener bound at 19DAF10. The similarly named connection event has a different listener list. |
| `MovieFinished` | Client | 62BDA48 | 19E1A50 | 9A359A | FullscreenMovieQueueManager.PopCurrentMovieFromQueue. The observed calls include 274F330, 274FE0D and 2750D15. |
| `UplayActionUnlocked` | Client | 62BD910 | 1972620 | 31BBF5, 3322C2 | FirstPartyUnlockManager.PausePersistentMetaGameTick and OnUnlock. Account callbacks may be processed at different times. |
| `UplayRewardUnlocked` | Client | 62BD928 | 1972BE0 | 31BF7B, 332590 | The reward branches of the same two first-party unlock methods. |
| `NotificationSideArchiveAdded` | Filtered | 62BD940 | 19E4180 | 3CE582 | RemoveNotificationFromQueue can transfer an entry into the side archive. |
| `NotificationSideArchiveRemoved` | Filtered | 62BD958 | 19E58E0 | 3CF841 | RemoveNotificationFromArchive. The ID lookup must succeed in an archive. |
| `NotificationOnScreenAdded` | Filtered | 62BD970 | 19E6E80 | 3D07B6 | AddNotificationOnScreen checks the current participant and active session. Command and script routes exist. |
| `ScreenshotTaken` | Client | 62BD988 | 19E8140 | 72086B | FrameGrabber.TakeScreenshotInternal. |
| `NotificationOnScreenRemoved` | Client | 62BD9A0 | 19E9310 | 3CFE07 | RemoveNotificationOnScreen through display-list processing. No matching direct removal command found. |
| `ShortcutChanged` | Client | 62BC088 | 19ED500 | 3ED58F, 3F0705 | OptionsManager.ChangeShortcut and OnOverrideKeyAccepted. |
| `WorldMapClick` | Client | 62B9B20 | 19EF610 | 296C37, 297825 | WorldMapSelectionManager.ProcessMouseEvent and OnZoomedInOnObject. More than a literal mouse-click handler. |
| `CameraControlSwitched` | Client | 62BD9B8 | 19FB0D0 | 8EE605 | SessionCameraManager.SwitchControl. Includes callers in camera and presentation code. |

## Notifications and multiplayer

**Queue removal and archive changes.** One verified command path starts with the newspaper publish command. The writer stores the command code at 69B95CD, calls 2A55B0 and writes a DWORD at 69B9601. Dispatcher 2A76C0 selects 14F9280 at 2A7B33. A matching newspaper record reaches CNewspaper::Publish at 14F9468. Its removal branch passes the notification ID from +60 and a true flag at E5C6EA..E5C6F1. Separately, the UI path at 24F2CF0 uses its own ID at +A8 and calls the same helper at 24F2D2C. Queue maintenance also reaches removal at 3D15DB. These are possible paths with preconditions.

- Helper 3D12E0 ignores ID -1. It looks for a matching object ID in the queue (+68/+70). On a hit it calls 3CD8B0 at 3D134E. Otherwise it searches seven archive lists and calls 3CF410 at 3D13B7 only on a hit. A miss can produce no callback.
- 3CD8B0 tests the passed flag, the record and byte +150 at 3CDA2D..3CDA46. Its archive branch can emit NotificationRemoved and then NotificationSideArchiveAdded. The other path can emit NotificationRemoved without that addition. An archive removal uses a third key. A separate command decoder at 14F9D20 also calls 3D12E0 at 14F9ED2. A corresponding direct sender for that decoder was not established. The publish path above provides independent evidence.
- **NotificationTriggered** is emitted during activation at 3D1720, called at 3CC73A. The queue checks at 3D180F onward and peer-related state at 3D19CF precede dispatch. The addition path 3D09A0 includes rejection messages for a different participant, a target peer and a locked session. An identical request can therefore encounter different queues.

**On-screen display.** A command writer at D094C8..D09514 and dispatcher branch 2A8D29 lead to 150C2C0. Follow 150C4A9 to CPropertyBombarder::StartTargetMode, D098E2 to 2746B0, then the conditional call at 2748E6 to 3D20C0. A separate script binding named `showDebugOnScreenText` at 15EBB3F..15EBB5A also reaches 3D20C0 at 16037B5. Calls at 3D21EB and 3D0A90 reach 3D0150. Its participant/session rejection paths precede the event. Removal follows a separate display list check at 3D1680..3D16E4 through 3CF9D0. An addition command gives no timing guarantee for removal.

## Two unresolved producers

- **IniFileChanged** has a subscription and receiver. 8F162C and 8F176E also reference the list in listener management. Neither establishes delivery. Receiver 19CEEDE can skip the trace and proceed to 19CF3C3 without the participant check seen in the other 26 receivers.
- **OnlineStateChanged** illustrates why a matching string alone is insufficient. CConnectionController::SendOnlineStateEvent references the name OnlineStateChangedEvent at BA73A4 but dispatches **62BD238** at BA75FC. The condition subscribes to **62BDB38** at 19DAFA1 and 19DB016. No forwarding edge between these lists was established.

## Reproduction and limits

Offline x64 audit. Anno1800.exe SHA-256 `B02B7B98761D6138093010B0E01C327C14F904822A4391D2C32A10E27E709535`, pefile 2023.2.7 and Capstone 5.0.7. Same [extracted datasets and index mapping](nonnetwork-conditions.md#verification-and-limits) as the constructor audit.

1. Follow each factory specialization through the event-type setter to the subscription, list address and named OnEventReceived callback. All 27 reach 1975D30 and 1975ED0 on eligible paths. For 26, the receiver also references participant TLS +1574 and lookup 13C91D0. Sharing a participant in Coop does not share the UI, account or display queue.
2. Check references to the list addresses in executable sections, including the additional executable resource section. Separate subscription, removal and list cleanup from invocation. The 35 dispatch sites found across 25 keys use D2F00 directly or via D2CD0, 1EB370, 1EB290 or 2AF580 to snapshot and iterate listeners. Two other keys remain open.
3. Compare producers with command dispatcher 2A76C0. The bounded reverse search followed up to five direct call/jump edges in primary code using PE function ranges, excluding caller ranges above 50,000 bytes. It was supplemented by inspection of senders, decoder branches, dispatch loops and virtual table references. A call graph path alone does not establish that all branch guards pass. Indirect calls, split functions, generated code and later changes to listener membership can limit static coverage.
4. No live multiplayer test was run. To test a disputed route, compare the same command step, participant, peer, key, payload, callback acceptance, and first downstream traced operation on both machines. For notifications record queue/archive membership before the operation. For the two open keys first establish that their specific listeners actually receive an event.
