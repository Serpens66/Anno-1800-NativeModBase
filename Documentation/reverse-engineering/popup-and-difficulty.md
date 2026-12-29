# Popup responses and difficulty selections

29 December 2026. Static checks use the two original EXEs identified in [Lookup foundations](lookup-foundations.md#evidence-and-boundary), Ubisoft 34203 and Steam 34201. Paired addresses are RVAs in that order. Addresses, offsets and strides are hexadecimal. GUIDs, counts and ordinals are decimal. Game observations use only the Ubisoft single player executable, with XML test content. The initial Lua, setup and menu observations used private native probes. The object exchange check also used the integrated host. No Steam runtime or multiplayer claims.

## GenericPopup

Dataset 307 and asset 500115 have the same 67 names in order. Neither defines a ModN. Name pointers at 52CE1E0/52D1B50 and WORD IDs at 51D8910/51DBAE0 are distinct. Ordinals 7, 8 and 9 have IDs 32, 31 and 7. Maximum ID is 94. The name writer 21432F0/2146CA0 treats ordinal 67 as count and FFFF as invalid. The translation at 1BCFB50/1BD3510 searches the 67 IDs. Gaps do not establish free storage.

The getter 201D9E0/2021390 selects property 0x271. The property constructor 2253800/22571B0 builds 67 rows starting at +10 with stride 28. The next address +A88 holds ErrorPopups, followed by ErrorCategories at +F68. The XML reader 2253D30/22576E0 resets inherited defaults through 2253970/2257320 and reads individual named rows. The clone 22542C0/2257C70 copies owned vectors. The visitor 2253C60/2257610 visits button Actions. A shallow copy cannot establish independent lifetimes.

| Source | XML reader and WORD offset | Response path |
| --- | --- | --- |
| ActionTriggerPopup/PopupType | 205B1F0/205EBA0 +10 | 1543A30/15473F0 supplies an empty callable to 355E50/359140. The action does not wait for a reply. |
| Building/MoveConfirmationPopup | 20775A0/207AF50 +1C | B2C9F0/B30390 checks MoveConfirmation at +1B. Slots 0 and 1 lead to B2CEA0/B30840 and B5D650/B60FF0. Ordinal 41 has a separate suppression check. |
| QuestConfig invitation cancellation | 2348FC0/234C970 +4 | 9C7230/9CAB80 searches 140496, last matching quest GUID wins. TriggerAbortPopupNet carries the instance and type. DF09D0/DF4370 sets two callbacks. 1521450/1524E10 looks up the quest again and takes the abort or return path. |
| ScenarioMetaInfo/ScenarioResetPopupType | 237CD70/2380720 +218 | 2551CA0/2555610 supplies only slot 0. 25B7FD0/25BB940 uses the captured GUID and writes one to +7C of the selected record. |

The manager's vector path 355F90/359280 first runs 356AA0/359D90. If it removes a CloseOnSelectionChange entry, the caller branches from +2A to +29F and drops the incoming request. Otherwise 356D60/35A050 builds the entry and checks the WORD ordinal against 66. The shortcut search at 355300/3585F0 takes the first matching substring on the top entry.

355680/358970 removes the top entry before running the local Command, dispatching Actions and calling a populated callback slot. A negative button index skips those operations. OldSavegame (ordinal 56) has a special rule. A third button uses index 2 and does not create a third callback. The sender 357550/35A840 and receiver 3577F0/35AAE0 read the property row independently using a signed ordinal, excluding only FFFF before indexing. The message carries a WORD type and DWORD index without an instance key. The receiver reaches 9905F0/993F40 and the action runner. A displayed button, its command, an executed action and the result at a native caller are four separate observations.

### Ubisoft controls

On five loads of the same creative save, two delayed requests used ResetConsoleOptionsConfirmation (A) and NotImplemented (B). Click pairs 0/1, 1/2, 2/0, then Return/Escape and Escape/Return produced exactly the expected ten command markers. Escape chose 1. There was no separate window close icon. In reverse order B0 A1 B2 A0 B1 A2 each request was logged immediately before dispatch, and each command was followed by one distinct ActionExecuteScript marker. The second A received two quick clicks and yielded one action. These observations do not measure callback counts or guarantee protection against late inputs.

With A unpaused and CloseOnSelectionChange enabled, the first B request closed A without a marker. Neither dialog appeared in seven successive samples over six seconds. Only the repeated B request eight seconds after the first produced a usable dialog. This reproduces the early return with existing types.

For a farmer residence (1010343) bound to B, cancel retained its location and confirm moved it to the destination. The third button ran its XML action and left the house in place during the reverse move. That observation does not establish a native cancel response. In a separate free game the controlled invitation 135710 used its original mapping in 140496. Direct acceptance produced Start then Active. Declining opened DLC09StoryPopup. Button 0 produced Declined and End. Button 1 and Escape each produced Active. The resulting quest matched direct acceptance. Markers in the button command and quest lifecycle were independent. This fixture suppressed story effects.

For two delayed ActionTriggerPopup actions (type 45) the saved ActionByID records contained PopupType/id words 78 and 2, also after loading and saving without the fixture's scheduling trigger. After confirming the first request only 2 remained. Reloading and cancelling the second left neither record. These are serialized type IDs, not request identities.

### Scenario reset

Only a pending flag is set by the confirmation callback. AccountScenarioData (2F9140/2FC430) serializes ResetScenario at value +64 in 255640/258930. In 8421E0/845B30 the pending check precedes the new-game check, so a load can also consume it. The four installed handlers forward to 15D8F90/15DC950. For configured milestones the single-player path requests relocking via 780250/783BC0 for ProjectTrigger, Technology and resolved nonzero CraftableItem/ResearchingGUID. Account unlocks use GUID keys. Saving a copy of the world does not isolate them.

Extracted scenario overlays for 650, 24719, 1583 and 5858 contain respectively 3, 4, 5 and 8 project triggers, all with account scope. Only 650 adds ten item research keys. No technology list was populated. No direct deletion of saves or reset of run statistics was found on this path. Other event consumers and account synchronization were not tested. The reset control depends on the selected account entry and pending flag independently of the Continue button. No live confirmation was performed.

## DifficultyCategory

Dataset 416 has 33 names without ModN. StartCredits is ordinal 15, dataset ID 2. Passing ordinal 2 to the selection getter addresses Fertility. In 2002450, Descriptions starts at +630 with stride 8. After 33 entries comes PointsNeeded. OptionOrder, FixedForCampaign and FixedForCreativeMode start at +780, +900 and +95C with byte stride. The scene reader 21BB0A0/21BEA50 stores the category as a WORD at +2. The menu at 282E960/2832240 uses the options in 500679 for page position and reads the separate description, inversion and lock fields. None of these five XML bindings allocates a selection.

The three dispatchers A6E8B0/A72250, A70350/A73CF0 and A6F780/A73120 select names, points and current choices. StartCredits has three separate DCStartCredits rows at +2D8 with stride 20 and a WORD in DifficultySetup at +2C. A6F8D0/A73270 writes the choice. The Lua binding GetDifficultySelection at 1784950/1788310 reaches A6F710/A730B0 for the editable setup at manager +58. A6F6A0/A73040 reads the active setup at +38. 353440/356730 copies the former to the latter via 352520/355810. An empty text result can become zero, which is also a valid choice. ThirdParty and DifficultyPreset are exceptional cases in the common getter.

At 99A830/99E180 the active selection selects a start product vector at +2E0 with stride 20 between choices. Within a vector each product and amount pair occupies 8 bytes. For product 1010017 an additional conditional minimum can raise the amount. At +3ED the virtual call receives product and amount. The profile copy at 218A40/21BDE0 +308 uses the active setup. The archive path through 217840/21ABE0 and 21D4630/21D7FE0 processes SetupStartCredits separately.

### New game or load

On ordinary new and saved paths A85CD0/A89670 and A86A50/A8A3F0 pass different optional arguments to A86B80/A8A520. A86FA0/A8A940 sets loader +8 pending and +9 according to whether +80 is zero. A85A60/A89400 clears pending and calls A8D790/A91130 with the new-game indicator at +9. The initial autosave can precede a later script poll. A late subscriber can miss the first event, see [Owner change and loading](lookup-foundations.md#owner-change-and-loading). Session entry, short game time and absent mod data cannot distinguish these cases reliably.

### Ubisoft comparison

Two new free games used seed 4735, the advanced preset, the same portrait and flag, flagship, standard trading post and hidden map. Changing only product 1010017 in StartCredits/Medium from 50000 to 51234 changed the displayed and saved balance by 1234. In all seven inspected files the header path CorporationProfile/Difficulty/SetupStartCredits/value/id held bytes 01 00. In data, the MetaGameManager/EconomyManager/Pair with ParticipantID/value/id 0 contained one MetaEconomy/StrgLrg pair, product 1010017 and a signed 32-bit amount.

| Files | Amount |
| --- | ---: |
| Baseline manual save and autosave, then a separate save after loading with the control enabled | 50000 |
| Control manual save and autosave, then a separate save without the control and a session backup after enabling it again | 51234 |

These values are observations for this single-product state. They do not specify a general storage decoder, persistence of additional choices or the first safe time for Lua to read a newly loaded game.

### Active selection in Lua on Ubisoft 34203

A private read-only experiment observed the ordinary single-player loader after the host confirmed the current world. It checked the request generation, loader identity, completed state and the active setup pointer before delivering a result. The selection came from the signed WORD at active setup +2C for ordinal 15. The observer restricted results to 0 through 2. A second Lua listener subscribed after 20 coroutine yields in the first world of each process.

| Process | Worlds in order | Observed (new game, StartCredits index) |
| --- | --- | --- |
| 1 | Load an existing save, start Medium, load its first autosave, reload the original | (false, 0), (true, 1), (false, 1), (false, 0) |
| 2 | Start Spare, load that game | (true, 2), (false, 2) |

Both listeners received each world once in these traces. The first generation observed in each process was 2, so the number alone cannot identify a save across restarts. A delayed subscriber received the current state from the observer. This does not establish replay by a Vanilla event. The test did not cover failed loads, delivery before the first autosave, additional categories or a public API.

### Comparing active choices with saved IDs

The common getter at A6F780/A73120 reads 31 signed WORD fields. In private images of both builds, the menu and game getters returned distinct marker values from the preview and active structures at all 31 positions. ThirdParty (ordinal 10) takes the default branch. DifficultyPreset (ordinal 30) takes a separate path in the outer getters. Neither was included in the following comparison.

On one Ubisoft Creative load, a private Lua reader reported all 31 direct values for the confirmed generation. A later listener confirmed StartCredits separately. For each category, follow the Setup field in properties-toolone.xml to its dataset in datasets.xml. Find the saved ID in the list and compare its zero-based position with the active value. The header and gamesetup parts agreed both before loading and in the session backup on exit. All 31 positions matched. These five raw IDs differed from their positions.

| Category | Choice | Saved ID | Active position |
| --- | --- | --- | --- |
| InactiveCosts | Off | 0 | 1 |
| Incidents | Easy | 1 | 0 |
| VictoryConditionAllOrOne | Off | 2 | 0 |
| VictoryConditionDiplomacy | Off | 1 | 0 |
| Influence | Plenty | 1 | 0 |

Use the dataset spelling `SkyscraperMaintentance` for the category and `SetupSkyscraperMaintenance` for its field. The additional saved field `SetupLoseConditionIslandHealth` has no corresponding direct entry in this comparison. The observation covers one choice per category. It does not establish visible order when an option is inverted.

### Which difficulty definition does the menu use?

In the editor at 282E960/2832240 +B68 and summary at 2E1D080/2E20960 +4BD, lookup through 62D5060/62DA330 and virtual slot +18 selects asset 2002450. The getter 20163E0/2019D90 asks for property 507 through 209B5A0/209EF50. The original getters returned the replacement property after pointer substitution in both inline and sorted synthetic collections. They returned null for a missing key. The last XML read alone does not establish which property is in use.

For StartCredits the editor reads InfoTip at +B87 and Description at +BE3. The two numbers serve different purposes. In assets.xml, 500792 identifies StartCreditsInfoTip. In export_bin_infotips.xml its TextGUID is 11610. Description 11026 and text 11610 resolve in texts_german.xml. Looking up 500792 as a string incorrectly rejected this row.

A Ubisoft probe inspected the current property after Vanilla built the list for ordinal 15. It found the expected four and two extra test labels on both visits to Start Conditions, including a return from Victory Conditions. The registry pointer and captured definition matched on recheck. The German hint was visible on StartCredits. This covered neither a new visible row nor concurrent registry replacement, a language switch or the summary at runtime.

### Why the start menu can lose a custom selection

A successful template application is ambiguous. In both original images, the mode screen can apply the campaign, sandbox or Creative template. It can also keep the current template. Calls to the display function at 2792E40/2796720 return to 7989842/1865B1AA, 798ACBB/1865E1F2 and 2792BE7/27964C7 respectively. Those three sites indicate mode selection. Other calls refresh the display. The common single-player start path applies the template again through 340070/343360 with return address 79A2DCA/18681AAC. This call alone does not indicate a new menu visit.

The setup manager's virtual slots +168 and +170 pair a backup with a restore. Check the original vtables at 50BACE0/50BE370. In 3435D0/3468C0 the game saves active data at +318 and pending data at +328, then replaces both pending objects at +50 and +58. Never dereference their earlier addresses after the call. The pending writer is 342060/345350. In 3438E0/346BD0 the pending reader 342D80/346070 checks the buffer pair at +328/+330, reads both objects and advances the revision at +47A. Failure branches at +A5 and +B9 skip that increment. The active reader is 342900/345BF0. The buffers are released before return. The later promotion uses the newly prepared objects.

In the Ubisoft sandbox, the menu revision was 4, template reapplication advanced it to 5 and promotion saw 6. The manager, mode and XML source stayed the same while both object addresses changed. The integrated comparison followed the paired replacement and checked two independent selections through the first autosave, reload, a save without the module record and another reload. These extra choices were stored in the host's existing module field. This does not establish that the Vanilla setup stream can carry arbitrary additional fields or that Lua runs before the first autosave.

### Setup transfer and save failure boundaries

The setup reader at 340290/343580 increments the pending revision at +9A before parsing. The promotion at 353440/356730 copies the pending revision at manager +70 to +48 at +189 through +18D. A read-only Ubisoft trace saw a startup copy without world publication. Two subsequent loads showed revisions 4 and 6 after the setup manager read and 5 and 7 respectively at promotion. Each confirmed world retained its applied revision at save time. Neither a copy nor a specific revision increment proves a successful load. Both saves used the setup pair at request +68/+70, separate from the world pair at +78/+80. The probe wrote no additional data.

A false return after writing cannot guarantee cancellation. The following is a static comparison of both originals with a modeled failure. No failure was injected into a running game.

- A8A060/A8DA00 +8CD sets request byte +43. Forcing AL to zero on return at A89E9B/A8D83B would skip compression in A89E30/A8D7D0. The scheduler at A85A60/A89400 +1B0 overwrites RAX and still checks request +42. With +43 set and +42 clear, the same pending request skips both rebuilding and retirement on the next tick. A87830/A8B1D0 +17 and A8DCA0/A91640 +5E1 check the occupied loader slot +130 before another autosave and during teardown.
- A87A10/A8B3B0 +296 discards the result and can still submit at +2DF, depending on a separate flag. A8C670/A90010 +251 checks AL and skips submission on failure. A88CB0/A8C650 +B0 calls the writer directly.

The positive load checks in [Save publication](save-publication-audit.md) do not establish safe cancellation, release of queued jobs or preservation of a prior file on these paths.
