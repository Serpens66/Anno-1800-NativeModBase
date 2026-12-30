# Quest Pack 14 – isolated single-player checks

Run from Native/ModDrafts/EnumLab. These are private test fixtures. The scripts do not install mods or start the game. Keep every generated file, log, command and save copy outside Git. Only use a disposable Ubisoft profile on an isolated background desktop. See the [profile and cleanup procedure](../../../SharedMods/Documentation/recipes/fast-ingame-tests.md) and its [public source](https://github.com/Serpens66/Anno-1800-SharedMods-for-Modders-/blob/main/Documentation/recipes/fast-ingame-tests.md).

## Build and evidence

    python -B tools/quest_pack.py
    lua53 -E tools/quest_pack_test.lua

Use the configured Python with lxml, the workspace's local SharedMods/Documentation/local.json and annomod for 1800. Run Lua outside the Windows sandbox. The generator needs the local D123/third/both, C23/live/echomod, accept-c1/mods, fixed-b2-fixture and fixed-b2-ui inputs under out/. Save analysis also needs the local D123/fixtures and fixed-b2-live readers with their Documentation/out dependency. These private fixtures are absent from a standalone clone. The generator reuses the same 111 allocated IDs across mutually exclusive variants. The [ID list](tools/quest_pack_guids.txt) remains visible to the inventory scanner when generated files are removed.

The generated assets use the TutorialQuest template with immediate QuestStart activation and a StatusQuoObjective. Each has a separate name, description, tracker heading, book heading and numeric target. The original 151389 remains unchanged. This test takes its counter, activation and action patterns from the D123 probe. It inherits the template's default preconditions without the original tutorial's mission checks. It adds no reward or time limit. German and English labels show the slot and target. A global GoodsInStock counter for 119392 starts with a target of 100 and rises by five per slot up to 650. Targets are cumulative. A single high value can complete multiple quests. The fixture unlocks research 120244 and 119392. Its highest goal is below the initial capacity of 1000 in balancing 123399. Use Land of Lions and check the actual capacity before starting.

Offline, all four packs passed annomod check for three XML files each and diff for the asset patch against Vanilla plus the shared trigger. Local GUID checks used the Serp register and the installed range metadata. Online registry retrieval was unavailable. The three combined asset replays used the component patches concatenated in dependency order, 181 changed assets each. This verifies patch composition without testing automatic mod ordering. Lua 5.3.5 mocks checked stale and duplicate commands, ownership or Echo guard, insufficient capacity, quest IDs, progress requests and event script outputs. Old D123, Echo and Region save copies were read separately. Combined and high-count inputs to the evaluator were simulated. No live result for these generated quests is implied.

## Running one load level

Use exactly one Serp_QuestPack14 from out/QuestPack14/20, 50 or 111 alongside shared_EventOnGameLoaded_Serp and the current host and module. Restart the game for each changed mod set. Use a fresh copy of the isolated C23/live/enumc2a2912.a7s fixture. The guard checks the expected flagship, owner 0 and session 180023. This cannot identify a user profile. Remain in the Old World.

Reserve Serp_QuestPack14.txt and Serp_QuestPack14.log in the isolated process working directory. Do not overwrite pre-existing files. After ready, replace the command file with one ASCII line without BOM per step, always increasing the sequence. A pre-existing command is ignored on loading. Wait for the corresponding sent line and check the actual result separately. A request does not prove activation.

1. Send `1 report`. Expect a true guard, stock below 75, sufficient capacity and both unlocks. If locked, `2 research` explicitly requests missing unlocks, then `3 report`. Stop on unexpected quest events or a wrong fixture.
2. Send `4 start 20`, substituting 50 or 111 for the other packs. One request per tick, once per script run. Never start the same quests again after reload. Confirm one Start and Active per slot, the active count, labels and scrolling in tracker and book. Inspect slots 1, 20, 50, 99, 100 and 111 where present. Slot 111 maps to tracker Mod116 and book Mod115. Earlier slots use their own number.
3. Send `5 step` to target 75 points. Verify counts, distinct goals and progress in both views. Collapse selected groups, record the tracked quest, save and preserve the log and save outside the profile. Reopen a copy with the same definitions and compare a second save. Commands after loading start with a higher sequence and no new start.
4. Send `6 finish 1` for the first target. Verify only the first quest completes, then `7 finish 20` for the final target in the 20-pack. Use the actual pack count for other packs. Check Succeeded, End and removal in both views. Use report between steps if the counter changes independently. Send `8 stop` to stop the command watcher.

## Combined Echo, Region and two D123 quests

Use the complete combo folder plus the shared trigger, Land of Lions and Sunken Treasures. Start a new sandbox with Echo Mod1 index 2 and Mod66 index 1. Mod2 must remain hidden. Confirm early and late Echo records in Serp_C2Echo.log. Keep a clean copy before travel. Only on the first load of that copy, add optional/Serp_EnumB2Travel to unlock and load the test session. Enter it manually from the world map and save there. Automatic entry left a blue view on a copy already on the world map. Rebuild old generated packs before using Travel. For one subsequent load remove Travel and Serp_EnumB2Costs, then add optional/Serp_EnumB2Found to spawn a flagship. Found contains the same cost edits. Establish the trading post and save. Remove Found, restore Costs and retain the other combo components. Never load a normal game with these global test cost and region changes.

In Mod4 pin a building and change a wheel entry. Verify the market preview and session selector, then return to the Old World before starting quests. The combo guard checks only Echo's two indices. Manually establish the correct fixture and session. Use the same command sequence with `4 start 2` and `7 finish 2`. These are slots 1 and 111, targeting 100 and 650. Collapse both groups. Save, reload and compare the two selected values, the pins, wheel and group states. Compare a separate legacy copy and then return to the combined save. Keep the travel and founding helpers disabled for these reloads.

## Evaluation

Copy evidence under out/QuestPack14 before removing the disposable test profile in the game. Supply paths relative to that directory.

    python -B tools/quest_pack_check.py 111 before.a7s reload.a7s --fold 1,116
    python -B tools/quest_pack_check.py 20 after-first.a7s --done 1
    python -B tools/quest_pack_check.py combo pinned.a7s reload.a7s --fold 1,116
    python -B tools/quest_pack_check.py combo --log fresh.log

For a stepped test on a fresh 111 fixture use report and research as above, then issue `4 batch 20`, `5 batch 50` and `6 batch 111` in order instead of start. Wait for the matching requested count and all Active events before saving each checkpoint. Only the missing suffix is requested. Keep this in one load and restart from the clean baseline after any interruption. A request does not prove activation. Compare the active IDs with the corresponding manifest. Use `7 step` only after all three checkpoints if you want to observe progress separately. Direct `start 111` remains available on a clean load.

Use a separate fresh-run log with one start batch and no reload for --log. Set --done to the number of completed targets in ascending order. The log checks callback counts. The save reader checks the remaining active set for player zero in the Old World. Combined mode also requires Echo 2/1, the additional session and an occupied Mod4 menu. Multiple saves must agree on tracker, tracked ID, choices and complete Region rows. Inspect labels, counters, actual pin positions and the native UI separately. Remove temporary command files and mods, restore the original installation and verify the profile cleanup.
