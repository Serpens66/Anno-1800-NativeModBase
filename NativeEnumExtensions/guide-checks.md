# Offline checks of the [modder guide](modding.md)

The checks below ran against the guide with SHA-256 `85e34b8f2ffe48e7088c60d749ed9f05c76c2f49a0f62fad69e53f67642aa85a` (UTF-8, normalized LF). They exercise examples and interfaces. See the [acceptance matrix](acceptance.md) for gameplay evidence.

## XML

- All 18 XML blocks passed. The script runs 17 separate `annomod diff 1800` checks on extracted game assets. The remaining block describes the Vanilla StartCredits entries. The script checks them before and after the capital patch.
- The script supplies missing context for fragments. It uses existing Region and quest fixtures, inserts the festival condition and action into their corresponding assets, and puts the popup actions into the quest start lists of 151389 and 151354. The generated inputs are offline fixtures only.
- Splitting the airport and its modules into separate mods gives 18 distinct ModIDs. Both forward and reversed prepatch orders preserved the expected fields on 35 assets. A final name change makes the tool return all affected assets. Assertions read the XML **before** that change. They check targeted values, repeated entries and their order, including when multiple mods edit separate fields on the same asset.
- A deliberate second writer to quest 151354 changed the result. The last assignment won in each order (`Mod111` or `Mod1`). This control concerns writes to the same XML field. Two mods using the same fixed number on different assets also share its meaning even when neither patch overwrites the other.

These checks do not validate native enum parsing, template inheritance at runtime, mod discovery, automatic dependency sorting, localization or game behavior.

## Lua and dependencies

The exact Lua example passed with the current [helper](difficulty.lua), instrumented at the two comment placeholders. Two mods shared a dispatcher. The checks cover repeated initialization, late subscription, unsubscribe and resubscribe, zero, a missing selection, new games and reloads. Six startup failures and four lookup diagnostics returned the expected messages. A separate run with LuaExtension 0.17.1 passed in both dispatch orders. The test covers late readiness on either side, leaving for the title screen with and without intermediate UI state 171, continuing the same world, cleanup of a paused game thread, replacement of a named listener and direct loading of another world. A resumed UI receives a fresh start callback while a persistent difficulty subscription keeps the previous generation marked as delivered. Game events, scheduling and DLL calls were simulated.

The guide's prerequisites follow [module initialization](NativeEnumExtensions.cpp) and the [host](../NativeModBase/host.cpp). The [descriptor test](descriptor_test.cpp) covers unavailable capabilities, version mismatches, rejected requests and independent groups. The scripts below do not install native files or run that C++ test.

## Repeat locally

From the Native checkout with Python 3.10+ and lxml, Lua 5.3, the local SharedMods documentation configuration (`vanillaPath` and `tools.annomod`), and the LuaExtension sources available, run each script and require exit status zero.

```text
python -B ModDrafts/EnumLab/tools/guide_xml.py
lua53 ModDrafts/EnumLab/tools/guide_lua.lua
lua53 ModDrafts/EnumLab/tools/difficulty_lua.lua
```

The XML test also needs local EnumLab fixtures under `out/fixed-b2-fixture/Serp_EnumB2Mod4` and `out/accept-c1/quest/Serp_EnumC1Quest`. Generated mods go under `ModDrafts/EnumLab/out/Guide14`. Keep them out of the game's mod folders.
