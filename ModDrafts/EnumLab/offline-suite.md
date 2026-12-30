# Offline checks for the fourteen fixed enum categories

Run [offline_suite.py](tools/offline_suite.py) from a trusted Native checkout. It builds Release targets, starts local test programs and uses reference executables as data. It does not start Anno or a launcher, install mods or edit a profile. Use the [acceptance matrix](../../NativeEnumExtensions/acceptance.md) for gameplay evidence.

## Quick checks with tracked files

From Native, Python 3.10+ suffices for the first two commands. The [module combination project](../../NativeEnumExtensions/interop.md) also requires CMake and the Visual Studio 2022 x64 toolchain. These tests are usable without the archived game data.

```text
python -B ModDrafts/EnumLab/tools/check_ranges.py
python -B ModDrafts/EnumLab/tools/offline_suite_test.py
```

The [range check](../../NativeEnumExtensions/development.md) compares fourteen categories across code, fixtures and documentation. The runner tests cover failed, missing, duplicate, skipped and changed cases, preservation of a previous good report and isolation of generated fixtures.

## Full local suite

Use a dedicated build directory for this checkout. Supply existing local copies of MinHook and libffi matching [the host build](../../NativeModBase/CMakeLists.txt), Python, and the audited Ubisoft 34203 and Steam 34201 image files. Use the same Python environment for configuration and execution. Configure once, then repeat the second command. Replace the angle-bracket arguments with absolute paths. CMake 3.24 or newer, Visual Studio 2022 with C++, MASM and the Windows SDK are required.

```text
cmake -S . -B ModDrafts/EnumLab/out/mychecks -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON -DNATIVE_BUILD_FIXES=ON -DNATIVE_BUILD_TYPES=ON -DNATIVE_BUILD_ENUM_EXTENSIONS=ON -DFETCHCONTENT_FULLY_DISCONNECTED=ON "-DFETCHCONTENT_SOURCE_DIR_MINHOOK=<minhook>" "-DFETCHCONTENT_SOURCE_DIR_LIBFFI=<libffi>" "-DPython3_EXECUTABLE=<python>" "-DNMB_UBISOFT_EXE=<ubisoft-image>" "-DNMB_STEAM_EXE=<steam-image>"
python -B ModDrafts/EnumLab/tools/offline_suite.py --build ModDrafts/EnumLab/out/mychecks --lua "<lua53.exe>" --workspace-mods
```

Use the regular integrated configuration. Do not point the command at a live install or a build being used by another process. The suite reserves `enum-checks/bench` and `enum-checks/interop` below the build directory. It only builds the record tester in the benchmark project. Timings and historical reader comparisons are separate [offline measurements](../../NativeEnumExtensions/offline-review.md).

| Check | Additional inputs and scope |
| --- | --- |
| Native and interop | Full Native repository including LuaExtension, NativeFixes and Anno1800Types. CTest must return successful named cases for both profiles. The 92 interop cases exercise all orders and failure modes listed in the [module report](../../NativeEnumExtensions/interop.md). The additional physical reservation probe there is separate. |
| XML and Lua | Lua 5.3, Python lxml, extracted data, annomod, sibling SharedMods configuration and original [guide inputs](../../NativeEnumExtensions/guide-checks.md). Use Python with assertions enabled. |
| [Quest](quest-pack.md) and [regional](regional-pack.md) packs | Original private inputs named in those guides. Each run builds new XML in a temporary directory under EnumLab/out. The Lua test uses that fresh quest pack. The previously prepared packs stay in place. |
| [Festivals](../../NativeEnumExtensions/festival-checks.md), [forests and regions](../../NativeEnumExtensions/region-forest-checks.md) | Native Documentation local configuration, pefile, capstone, matching data and trusted local FileDB readers and original copies. |
| [Save corpus](tools/save_corpus.py) | Local D123 reader, archived EnumLab fixtures and separate single-player control archives. Both passes use a newly built C++ codec. The reader logs one digest per distinct file in each pass. |
| [Local mod survey](mod-usage.md) | The optional `--workspace-mods` adds a survey and requires both pinned XML samples for the loader comparison. Omit the option for the regular suite. |

A checkout alone cannot reproduce private archive and XML observations. Do not substitute active player files for missing fixtures. Keep paths, logs, save digests and survey data private.

## Read the result

- Exit 0 requires a complete pass. BLOCKED identifies missing prerequisites detected before a step. FAIL indicates an unsuccessful command or invalid result, including missing files found by a child tool. Independent steps continue.
- Each UTC run writes `report.md`, `report.json`, individual logs and available CTest XML under `out/OfflineSuite/regular` or `out/OfflineSuite/workspace`. Compare runs within the same mode. Only successful runs replace that mode's `last-pass.json`.
- On the first run check the inventory in the report. The initial native guard requires at least 109 unique tests and selected mandatory names. All 92 order and failure cases are required. The initial archive inventory depends on available local copies. Later loss of an entire step, CTest name or previously observed archive digest prevents a pass. A changed survey count is reported for review because local content can change.
- The JSON tracks hashes of selected module sources, build files, lab tools and guide inputs. A change to these during execution prevents promotion of the run. It does not snapshot external dependencies or every file in the workspace.
- If a test or archived copy is deliberately retired, review the difference and preserve the previous baseline outside the active history before accepting a new inventory. A failed run never updates the baseline automatically.

## Local verification

In a temporary source subset with the build, private configuration, Lua interpreter and archives absent, the range and runner checks passed. The full command returned an incomplete report with the remaining prerequisites blocked and created no successful baseline. An initial trial passed each command but detected four test sources changing during development. It correctly withheld a baseline. A separate report test replayed the actual 109 native test names, 92 interop names, 123 EnumLab digests and 10 additional control digests in a scratch directory. Removing one entry from each set in turn prevented promotion in all four cases. Restoring every entry allowed promotion.

The dedicated workspace run used LuaExtension 0.17.1 from the local working tree. See the [interop results](../../NativeEnumExtensions/interop.md) for the comparison with 0.17.0. The XML checks include both orders of the guide examples, tracker assignments up to 111 and the generated combined world with three helper configurations. Lua callbacks and starts remain simulated. No live behavior is inferred from this run.
