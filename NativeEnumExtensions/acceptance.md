# Fixed enum acceptance and next checks

Review of 30 December 2026, following `9eadd26`. [Modder guide and XML](modding.md) · [SDK and host](../NativeModBase/README.md#enum-extensions-and-socket-support)

The gameplay column records **earlier Ubisoft 34203 single-player runs**. This follow-up was offline only. Both Ubisoft 34203 and Steam 34201 reference images were used for host tests. No Steam gameplay or multiplayer claim. The first unsupported names below are invalid inputs for offline checks. Never put them into a continuing save.

| Package and fixed XML range | First invalid | Offline coverage | Earlier gameplay evidence | Focus of any further playthrough |
| --- | --- | --- | --- | --- |
| B1 UniqueType / ModuleParentType Mod21–109 | Mod110 | Family lookup, shared names, Area selection, save IDs 65–153 | Built 964 and 966 on 962, rebuilt and loaded with and without NativeFixes | Regression control when the parent hook changes |
| B7 SocketExclusiveGroup Mod21–65470 | Mod65471 | Group boundaries and equipment comparisons | Mutual exclusion in both directions, unrelated item accepted, gear survived mod changes | Recheck messages if the equipment path changes |
| B6 SocketScopeRadiusOverlapCategory Mod21–65529 | Mod65530 | Radius comparisons and last usable WORD value | Post office and trade union blocked each other, independent and distant controls passed | Repeat move and demolition only if the placement path changes |
| B5 FreeAreaType Mod11–246 | Mod247 | Byte range, tree replay and [coordinate comparisons](region-forest-checks.md) | Growth, clearing and reload in two regions | Capture a tree between removal and regrowth. The 14 type changes have no intermediate save |
| B3 ItemAllocation Mod21–41 | Mod42 | Bit 63, overflow rejection, names and weights | Socket rejection, search, icons, damage and diving rewards | Keep a known ship and a competing allocation as controls |
| B2 Region Mod4–27 | Mod28 | Positions 8–31, IDs 12–35, menu repair, worker and AI field inspection | Construction, session changes, pins and reload at both ends | Observe live XML repair, actual commuter transfer and an AI requirement in a mod region |
| C1 FestivalType Mod1–7 | Mod8 | [Pool, expiry and stadium checks](festival-checks.md) | Accelerated natural draw, quest start and stop, condition, effects, display and reload | Unforced end and stadium reward at normal settings |
| C2 DifficultyCategory Mod1–66 | Mod67 | List indices 0–32767, text recovery, Lua and combined saves | New game and reload gave 2/1, old save gave no custom selections. [Continue with LuaExtension](interop.md#ubisoft-single-player-with-luaextension) delivered no duplicate | Verify recovered labels and event delivery in a mixed save |
| C3 GenericPopup Mod1–60 | Mod61 | Name and action IDs, input routing, scenario reset path | Both orderings, delayed requests, one pending answer after reload | Keep account-affecting reset disabled. No third move callback |
| C4 AttackType Mod1–122 | Mod123 | Signed byte boundary and separate attack lists | Manual and automatic orders, explosion effects and reload | Regression only. No added AI roles |
| C5 AttackableType Mod1–27 | Mod28 | Last target bit and independent masks | Damage and exclusion against the high target, resumed orders | Verify all three lists when adding content |
| D1 QuestCategory Mod1–111 | Mod112 | All 111 additional sources assigned without redirecting stock quests | Two concurrent quests, acceptance through completion | Many simultaneous active instances |
| D2 QuestTrackerCategory Mod1–116 | Mod117 | 116 settings per player, 126 side rows, 20/50/99/100/111 assignment tests | First and last groups, independent collapse, restart and resave | Scrolling, selection and interaction beyond 99 rows |
| D3 QuestBookCategory Mod1–115 | Mod116 | Separate group and heading reads for the same sources | Reopen, select, update, reload and finish separately | Check book selection under load. Completed history is a separate rule |

## What the offline tests establish

- [DLL test](fixed_world_test.h) runs inside `enum_descriptor` against the loaded module. It creates 66 choices through the SDK, then tests a synthetic record with 384 menus (16 peers × 24 regions). It switches between that record and a menu-only world, changes one player's pin and tracker bit, and checks every other byte against the expected result. Invalid outer and inner data must fail before any replacement is submitted.
- [Record tests](region_mapping_test.cpp) include full budget, first edit, older saves and clearing the last bit. A tracker edit validates the full record, then copies the existing inner bytes and recomputes only the outer checksum. A menu edit still encodes the changed menu. The host owns the envelope and its separate size limit.
- A local replay used the host codec and the DLL with extracted menu, difficulty and tracker records from three different saves. Twelve A → B → A cycles preserved two unrelated records and their versions when provider insertion order changed. Truncated envelopes failed. This combines copied fields offline. It cannot establish the timing of an actual mod removal or a real combined save.
- [Scene tests](../NativeModBase/tests/quests.cpp) read back both scene tables at 20, 50, 99, 100 and 111 assignments, then shrink to 20. The [XML check](../ModDrafts/EnumLab/tools/tracker_load.py) compares both patched scenes with the original rows. These tests do not create running quests. Group 116 is reachable even when only one group is occupied.
- The regular module requests fixed capabilities. Historical registration code is confined to comparison targets. The shared host retains private trial support and the independent active-mod observer. In the fixed path the filter bypasses legacy source capture and the selection pass publishes the fixed catalog. The two build switches that always enabled Region and FestivalType in the consumer have been removed. Runtime prerequisite checks remain.

## Repeating the checks

Use a Release build with testing and `NATIVE_BUILD_ENUM_EXTENSIONS=ON`. Run CTest for the integrated project, then separately for the standalone host and consumer built against its exported SDK. The suites overlap. From the Native repository root the following are additional offline checks. Use Python with assertions enabled.

| Check | Command or inputs |
| --- | --- |
| Patched quest assignments | `python -B ModDrafts/EnumLab/tools/tracker_load.py --annomod <annomod> --rda <unpacked-data-root>` with lxml. Temporary files under EnumLab/out are removed automatically |
| Lua integration | `lua53 ModDrafts/EnumLab/tools/difficulty_lua.lua` with both local Lua sources and LuaExtension v17. Game events, ticks and DLL results are simulated |
| Regional evidence | `python -B ModDrafts/EnumLab/tools/region_forest.py` requires the existing private save copies and local FileDB reader listed in the [regional notes](region-forest-checks.md) |
| Festival evidence | `python -B ModDrafts/EnumLab/tools/festival_check.py` with the [local reference inputs](festival-checks.md) |

## Offline follow-up

See [save compatibility and offline costs](offline-review.md) and [guide checks](guide-checks.md). The [quest and combined fixtures](../ModDrafts/EnumLab/quest-pack.md) and [commuter, AI and festival variants](../ModDrafts/EnumLab/regional-pack.md) are ready for isolated testing. None of the 133 archived copies provided a confirmed stadium control. These preparations leave the following gameplay checks open.

## Next Ubisoft runs when game testing resumes

These are proposed checks, not completed runs. The names below refer to private lab copies under `ModDrafts/EnumLab/out`. Use a free disposable profile, inventory and back up current files, and isolate the desktop. Never overwrite the source saves. Keep matching host, module and dependencies active. Stop if capabilities are missing. Preserve evidence before removing the test profile in game, then restore and verify the original installation.

1. **Combined persistence first.** Use the combined fixture with C23 Echo (choices 2/1), a Mod4 session and two independent quests derived from D123 in a fresh disposable world A. Keep an unmodified old world B without these choices. Give A a custom pin, a working wheel entry, an obsolete entry with a replacement and an empty bar side. Collapse only Mod116. Compare manual save and autosave. Make a separate XML variant that changes only the defaults. Reload A, then B, then A without restarting. Expect only the empty side and obsolete entry to change. Check the host log for `region menu repair staged`, the Lua generation and both quest groups. Save and reload once more. Repeat after reordering content mods and removing only an optional definition with no live asset dependencies. Do not remove the region or a running festival. The older `fixed-b2-live/menu4.a7s`, `C23/live/echo-first.a7s` and `D123/core/enumd123high.a7s` are individual controls.
2. **Regions and forests.** Start from copies of `fixed-b2-live/assoc27.a7s` and `again27.a7s` for the ID 35 control. A valid flow test needs two connected settled islands and a measurable shortage on one side. Record supply before connection, after transfer and after reload. For AI, require an actual regional decision. Empty fields cannot pass either test. Use the fixed-live tree coordinates in the regional notes for a separate short before/after harvest comparison with a control outside the logging radius.
3. **Festivals.** Use `accept-c1/c1natural.a7s` and `reload.a7s` only as accelerated controls. Prepare a normal-settings save just before an eligible tick and a separate championship reward. Check the pool, bonus and effects as described in the festival notes. Do not infer completion from a displayed zero.
4. **Quest load and Lua.** Start with 20 distinct active quest definitions, then 50 and 111. Include high-numbered tracker and book groups. Verify the last entry can be selected and collapsed, scrolling works across row 99, and a completed quest affects only the expected group. Use a smaller set again to detect stale labels. For C2, test a delayed valid label and repeat the title screen control in the combined world. Use the two-quest control `D123/core/enumd123both.a7s` first. Use the matching QuestPack14 variant and Lua controls to start the quests. Verify the actual active count before evaluating the tracker.
