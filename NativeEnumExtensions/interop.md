# Module registration, storage and Lua events

[Acceptance matrix](acceptance.md) · [Test project](../ModDrafts/EnumLab/tools/interop/CMakeLists.txt) · [Harness](../ModDrafts/EnumLab/tools/interop/interop.cpp)

## Reproduce the 92 cases

Use a complete Native source checkout, CMake 3.24 or later and Visual Studio 2022 x64 with the C++ toolchain. From the repository root, choose a new output directory under EnumLab/out. No external build dependencies, game files, installation or Lua interpreter are needed for this suite.

```text
cmake -S ModDrafts/EnumLab/tools/interop -B ModDrafts/EnumLab/out/myinterop -A x64
cmake --build ModDrafts/EnumLab/out/myinterop --config Release
ctest --test-dir ModDrafts/EnumLab/out/myinterop -C Release --output-on-failure
```

Each case starts a separate test process. E, F and L mean NativeEnumExtensions, NativeFixes with its supplied INI and LuaExtension. The project builds all three DLLs from source. They share the ABI 4 registration table in the harness. The real [Policies](../NativeModBase/policies.h) implementation owns the groups, rolls back rejected registrations, publishes the surviving subscriptions and dispatches the enum payloads. The harness supplies capability descriptions and a stub for generic request registration. It uses both profile identities from [profiles.h](../NativeModBase/profiles.h). It never installs hooks or executes the game.

| Cases per profile | Test | Expected outcome |
| ---: | --- | --- |
| 16 | Empty host, three singletons, six ordered pairs, six permutations of all three | 11 E groups, 8 F groups and 29 L groups when present. Duplicate module IDs and registrations after publication fail. |
| 6 | Partial registration in each full order | Missing quest and danger capabilities withdraw the quest and blueprint groups. Refusing the Lua owner request withdraws only owner-events. |
| 6 | Rejection after registration | Unavailable battle and status-chain capabilities and a rejected Lua share-event leave all sibling groups active. |
| 18 | Roll back each complete module in each full order | The rejected module keeps no active group. The two other modules retain their subscriptions. |

The full [mixed world test](fixed_world_test.h) runs through host dispatch whenever E survives. A separate [host envelope](../NativeModBase/save_data_codec.h) round trip changes player zero's last tracker slot while preserving another player's flags, a regional menu, two difficulty choices and two independent synthetic records with different versions. A truncated envelope must leave the previous result intact. The foreign records stand in for other save providers. This does not imply F or L writes those records.

## Results and limits

Both runs passed 92/92 with NativeEnumExtensions 0.1.0 and NativeFixes 0.12.0. The first source set was a fresh archive of the required source directories at `5c129d5` plus this harness, with LuaExtension 0.17.0 and 35 generic requests. The second used the local LuaExtension 0.17.1 work in progress, with 36 requests. The additional request shares a group. The two runs cover the same scenarios. If the shipped defaults or descriptor inventory change, review the expected groups alongside the changed consumer. Local receipts are under `ModDrafts/EnumLab/out/Interop14`.

The current check for physical places is the [host conflict check](../NativeModBase/docs/collisions.md). It plans with the real host, including the quest group, and takes any set of modules. It replaced the test described in the next two paragraphs.

A separate offline check used the former LuaExtension collision test (`test/collide.cpp`) from the 0.17.1 working tree. Its original reservation list omitted the quest group. In an isolated copy we included `quest_table.h` and added `nmb::quests::claim(base, steam, hooks, &reserved, bool(regional), true)` after battle and before popups, following the [host order](../NativeModBase/host.cpp) with battle present. The original source SHA-256 was `4495A7D6A29C83F42C815EBE96F65C3D702F0CAC97D941BE5A72835B0E613618`. The LuaExtension C source SHA-256 was `2A7F3D31B1C7657F0093611BA0E00075D58A86C8A1134EDD20BAB2F40FDC6BEF`.

Both hash-checked reference images (Ubisoft 34203 and Steam 34201) yielded 2,093 range submissions and zero rejected groups for 36 Lua locations in 29 groups. The deliberate `COLLIDE_CLASH` control rejected only owner-events in both profiles. This additional check needs local reference images and the host build inputs described in the former `collide.cmd`. Its link mode leaves unused host jump targets unresolved. The probe only checks reservation and validation, never invokes these targets and must never be installed. It is separate from the 92 portable source tests.

The [current host collision check](../NativeModBase/docs/collisions.md) supersedes the earlier copy. The [full offline suite](../ModDrafts/EnumLab/offline-suite.md) passed 113 integrated cases, the 92 registration cases and all 15 nonempty combinations of the four modules per profile including NativeUiExtensions. The 30 plan checks verify registration and reservations before installation. They cannot establish live callback behavior.

## Ubisoft single-player with LuaExtension

On 30 December 2026 the regular NativeModBase 0.19.1, NativeEnumExtensions 0.1.0 and LuaExtension 0.17.1 ran together on Ubisoft 34203. The host accepted both consumers. The first launch lacked a fresh XML loader receipt. No save was opened until the next launch confirmed both the shared load trigger and Echo. The following observations came from a single game process with copied saves and a separate test profile.

The Echo fixture embeds both Lua helpers, subscribes to difficulty once and adds another listener after 20 yields. That second listener stays registered across loads, so only generation 2 tests a newly added late listener. A named LuaExtension listener records game starts and ends. It also reads the current difficulty snapshot on entry. The invalid Mod2 definition returned nil throughout.

| Step | LuaExtension onStart (NewGame, Resumed) | C2 generation | Mod1 / Mod66 | New deliveries per C2 listener |
| --- | --- | ---: | --- | ---: |
| Load Echo | false, false | 2 | 2 / 1 | 1 |
| Title screen and Continue | false, true | 2 | 2 / 1 | 0 |
| Load older Vanilla control | false, false | 3 | nil / nil | 1 |
| Load Echo again | false, false | 4 | 2 / 1 | 1 |

One end event preceded each of the three transitions. The first Echo autosave and the final session backup contained slots 1 and 66 with indices 2 and 1 and valid checksums. Neither the old input nor its autosave had a host field. This run observed a ready snapshot at every start. Code should still handle both readiness orders as shown in the [Lua checks](guide-checks.md). Use one difficulty subscription for persistent choices. Use LuaExtension when a mod also needs to rebuild UI on Continue or dispose of temporary state on exit.

No new game, delayed text recovery, mixed Region and tracker record, Steam gameplay or multiplayer was tested in this run. Local evidence is under `ModDrafts/EnumLab/out/Live15` (events.log, active.log, loader.log, files.csv and saves). The test profile was deleted in game after a restart. All prior saves, mod files and engine settings matched the initial inventory. Only the game's account metadata changed. Both versions were retained privately.
