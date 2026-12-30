# Ubisoft 34203 single-player checks, 30 December 2026

Regular NativeEnumExtensions 0.1.0 and NativeModBase 0.19.1 in an isolated Ubisoft session. The last exercise also used LuaExtension 0.17.1. All examples used temporary test mods and disposable copies. No Steam or multiplayer inference. Private evidence below is relative to EnumLab/out/Live16 unless stated otherwise.

## Save isolation

A manual save, its autosave and the session backup after loading B and returning to A contain an identical 399-byte module payload. A has menu 12 for Mod4 at position 8, player zero, nine occupied wheel positions and two occupied positions on each four-slot bar. Echo has Mod1 index 2 and Mod66 index 1. Only tracker 116 is folded. Both quests remained active at 75 research points. B is an older unmodified save. Neither B nor its autosave has the test session, module record or test quests.

The combined run exercised existing menu contents. It did not edit a pin. The quests started on the world map (180039), while the saves show the Old World (180023). Keep the ordinary Old World check strict. The independent comparison used aba.py and the raw records in enumcomboa, autoA, old16, autoB and comboagain.

An automatic enter action on load from the world map left a blue view. The isolated test process needed forced termination after normal close failed. The repeated test with manual entry worked. The [fixture](../ModDrafts/EnumLab/quest-pack.md) now only unlocks and loads the session.

## Quest load

The incremental run saved 20 and 50 distinct active quests. A fresh direct start confirmed 111 distinct active quests and 111 groups. All started in 180023 for player zero. Scroll to the bottom in the tracker and select Q111 in the book. Its target is 650 and progress was 75. Large wheel movements initially stopped around Q92–97. A short reversal and the lower scroll track exposed the final entries. Scrolling back and down worked too. The list window is not a group cap.

After reload Q111 remained folded. Raising the stock to 100 produced Succeeded and End for Q1. Q2–111 kept their instance IDs and the same 252-byte tracker record. Separate earlier run with a click on the right-hand control recorded Aborted and End for Q111. Use the heading to fold. See enumq20, enumq50, enumq111, quest, abort111.log and quest-Serp_QuestPack14.log. The subsequent interrupted-batch guard was tested with Lua mocks.

## Festival

On island 10883 in session 1500009863 the setup limited the remaining pool to 10. The active Mod7 retained start 1702700, ordinal 31, bonus 337 and effect 141896. Reloading with normal drain and tick settings cleared the active type, bonus and effect without a stop command. Start became zero, pool −155 and next tick advanced from 1750800 to 1810800. This covers the final tick, not an entire unaccelerated cycle.

On Manola the player selected the world championship (6497) in the powered stadium (6121), reached score 800 and claimed the last chest once. Influence rose from 11,328 to 11,478. The inactive island gained ordinal 24, effect 6945 and bonus 100. The closing ceremony UI showed the same bonus and a timer. After expiry the active fields disappeared and start returned to zero. Test XML shortened preparation, event and cooldown and reduced staffing needs. Preparation attractiveness was set to 800–801. The 800-point threshold and reward were unchanged. Compare enumready.bmp, enumpayout.bmp and cupui.bmp. The optional helper rejected its object check, so the test used manual navigation and no forced draw. Replacement of an active Mod7 and full-duration play remain open. See ../Fest16/{before,after,ready,payout,ended}.a7s.

## Region Mod27

Start from again27 at position 31 with the extra follow and route test rules. The initial local version had no construction AI in this session. The first save (ships) has two settlement plans and ai2 has three. In nopier and both each plan has turned into one trading post at its own planned position.

| AI asset | Target area | Coordinates |
| --- | --- | --- |
| 79 | 10499 | 877 / 699.5 |
| 80 | 10435 | 389.5 / 1421 |
| 82 | 10563 | 487.5 / 815 |

No AI building was spawned by the test. The fixture enabled settlement and following the player, with added transfer routes. A settlement permission prompt from Qing was accepted. This does not isolate which setting was necessary or demonstrate later city growth. No new explicit 35/300 population requirement was seen. Match by island, object and position, since displayed Lua owner numbers and serialized owner values differed. No general conversion inferred.

The player founded both trading posts through the ship UI. The test spawned two residences and a market on 10883, a lumberjack on 10627 and commuter piers on both. Roads were built manually. With one connected pier, membership was visible but the network stayed inactive. With both connected, supply stayed 10 and 0, transfers were −5 and +5 and available balance was 5 on each island. Ship 101743 served the route. Lumberjack productivity went from zero to one and wood reached one while active and four by the first paused reading. Pausing the receiving pier reset both transfers to zero, deactivated the network and stopped production. Resuming restored the transfers and wood reached six. Reloading the earlier both save restored both pier IDs, network, transfers and full productivity.

See region-Serp_Region16.log reports 34, 48, 53–60, both and region saves, and ../Region16/{missions,piers}.py. The test supplies region-specific pier and ship data, changes costs and founding range, and uses LuaExtension for placement and measurements. Ordinary pier construction through the build menu remains unverified. A radial menu stayed visible over part of the unowned-region view across a restart. The UI recovered during ship orders. This observation needs a separate reproduction before attributing it to a module.
