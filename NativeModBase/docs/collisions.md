# Offline conflict check for native modules

[Test](../tests/collisions.cpp) · [Shared hooks](shared-hooks.md) · [Guide](native-mod-guide.md)

Checks whether any set of native modules can be active together with every feature of the host. It never starts the game and changes nothing in it.

If the executable reports `fixture base conflict` (direct exit code 3), Windows mapped the game away from the address recorded in the mapped header. Absolute pointers may still refer to the original location. The test stops before host initialization. Run a byte-identical copy of NmbCollisionTests.exe from a separate build directory with the same arguments and dependencies. Verify the SHA-256 before repeating. The batch wrapper reports all failures as 1, so check the message. An unavailable provider, a rejected request or an overlap after initialization is a separate failure and must be investigated.

A controlled Ubisoft offline test with an address reservation reproduced nine unavailable providers in the old checker. The guarded version exited with 3 before registration and passed without the reservation. Both runs used the original SEC_IMAGE mapping. An ordinary private byte copy cannot replace that mapping because production checks require MEM_IMAGE.

```text
set UBISOFT_EXE=C:\Path\to\Anno 1800\Bin\Win64\Anno1800.exe
collide.cmd MyMod.dll OtherMod.asi
```

Run [collide.cmd](../collide.cmd) from this folder in a Visual Studio x64 command prompt. Set STEAM_EXE as well, or instead, for the Steam build. Both must be [supported builds](../profiles.h). Modules are optional and load from their own folder, so their settings files apply.

| Option | Meaning |
| --- | --- |
| `--places N` | Fail unless the modules request N hooks of their own in total. Finds a hook that is no longer requested. |
| `--probe RVA` | Report whether a hook at this hexadecimal RVA is `free` or `taken`. May be repeated. |

A probe tests one void function with one pointer. `taken` at the same place as a module's hook can therefore only mean a different signature.

## How it works

The test compiles the real [host.cpp](../host.cpp). It answers the host's questions about the running program with a mapped image of the game that is never executed. The host then registers the modules and plans all hooks. The run ends at MH_Initialize, before anything is written. The test itself registers as the last module and requests every capability the others left out, so all optional host hooks take part.

The test obtains the active plan from the host. A new reservation, capability or category in host.cpp is part of the next run. The test fails if:

- a group is rejected, a module does not load, or two modules overlap
- the host stops before its plan is complete
- a capability is unavailable, except the two save capabilities that the host does not implement yet
- a host hook has no reservation. A module at that place would stop the whole host instead of losing its own group.
- the built-in control, a request for one of the host's own hooks, is not rejected

A renamed plan variable or a changed start sequence breaks the build or the run instead of hiding a gap.

The host knows no particular module. The normal test suite runs `collisions_ubisoft` and `collisions_steam` without any.

## Direct edits in the regular fixed enum plan

The additional `checkEnumWrites` check in [collisions.cpp](../tests/collisions.cpp) uses the final registry before installation. It compares each half-open edit interval with one complete reservation or the guarded interval of one reserved host hook. Merely protecting the first byte would miss an edit extending past the end. No test access to a consumer checkout is needed.

| Host writers in the combined plan | Intervals per profile |
| --- | ---: |
| [UniqueType](../unique_types.h), including full instruction restoration | 14 |
| [Difficulty](../difficulty_table.h) and [popups](../popup_table.h) | 127 + 61 |
| [Attack and target](../battle_table.h) and [quest categories](../quest_table.h) | 28 + 134 |
| [Region masks](../region_bounds.h) and [reward walks](../enum_reward_walk.h) | 20 + 6 |
| [Building lists, maps and AI](../region_building_readers.h) | 24 |
| [Allocation display](../item_allocation_display.h), [search](../item_allocation_text_hooks.h) and [reward](../item_allocation_candidate.h) | 10 + 1 + 1 |
| [Tree cell](../free_area_cell.h) | 1 |

The check uses the writer tables for operand offsets and widths, independently of the range claims. It also checks secondary operands and paired calls. Update the independent test values for the private cell, allocation reward and building limits when changing those writers. Other fixed groups using host hooks alone already participate in the hook check.

The standalone Release tests on Ubisoft 34203 and Steam 34201 each covered 427 intervals, summing to 1,837 bytes including rollback extents. Both passed without modules. In a separate disposable copy, shortening the first UniqueType reservation to end immediately before the final byte of its second instruction produced exactly one rejected interval per profile. No game code ran.

## Limits

- Only modules that use NativeModBase are covered, not independent ASI files.
- It checks places, bytes, signatures and registration. It does not install hooks and does not show that callbacks work together in the game.
- The interval check covers the listed direct edits to the image in the combined fixed plan. It does not discover new writers, verify every fallback combination or track writes to dynamically allocated objects. Extend the check when introducing another direct edit.
