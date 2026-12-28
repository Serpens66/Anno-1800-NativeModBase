# Anno Asset Browser for native Anno 1800 research

[Gosolceser1's repository](https://github.com/Gosolceser1/anno-asset-browser) contains engine research alongside the graphics browser. Start with the [upstream index](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/README.md) or search the optional local clone from the Native root. The GUI is unnecessary.

    rg -n -i 'ParticipantID|FreeAreaType' Others/anno-asset-browser/docs/anno1800
    rg -n -i 'twin|writers|callers' Others/anno-asset-browser/rust/research/src/main.rs

## Quick lookup from Native

Use [asset_browser.ps1](../tools/asset_browser.ps1) from the Native root. It uses the configured Python interpreter. With Python on PATH the equivalent is `python -B Documentation/tools/asset_browser.py ParticipantID`. From the parent workspace prefix the script path with `Native/`.

    $a = './Documentation/tools/asset_browser.ps1'
    & $a ParticipantID --links --limit 2
    & $a FreeAreaType
    & $a 'BuildingRotationOffset' --scope maps
    & $a 'ParticipantID' --scope names
    & $a 'twin' --scope tools
    & $a 'D5CA40' --scope native
    & $a --status

Search is literal and case-insensitive. Results show Native-relative paths, 1-based lines, sections and excerpts. Read the surrounding section before citing it. The default keeps upstream maps and our own chapters separate. `--limit` defaults to four per group. `--links` adds upstream commit links based on local HEAD, assuming an unmodified checkout. No Git invocation, network, persistent index or rebuild is needed after an update. Exit 1 means no matches.

| Starting point | Search term or scope | Useful next step |
| --- | --- | --- |
| Participant limits or profile loading | `ParticipantID` | Compare the AI pipeline and gameplay map with [paired profiles](../reverse-engineering/enum-profile-comparison.md#participantid-profile-lookup-and-classification). Try `--scope names` for compiled strings. |
| Productivity, tree selection | `FreeAreaType`, `InfluenceRadius` | Compare [property inheritance](../reverse-engineering/enum-profile-comparison.md#freeareaproductivity-property-inheritance) and [neighbor selection](../reverse-engineering/enum-profile-comparison.md#freeareaproductivity-neighbor-selection). |
| Startup, loading, threads | `Manager registry`, `Session loader job`, `Registration, submit` | Check the load sequence's corrections section as well as job ownership. |
| Input, archives, serialization | `Input action ids`, `file.db and VFS`, `FileDB documents` | Check the reader inventory and distinguish archive order from modded data. |
| Tool command or implementation | `--scope tools` with `twin`, `schema`, `writers`, `callers` or `cmd_stat` | Search Rust research, Binary Ninja and file readers, selected Python helpers and developer notes without running them. |

The default excludes the large name tables, rendering folder, Anno 117, generated output and historical snapshots. Use `--scope names` for classes, functions, messages and words. For an exhaustive fallback including shared notes use `rg -ni -F -- 'ParticipantID' Others/anno-asset-browser/docs/anno1800 Others/anno-asset-browser/docs/shared`.

## Read-only archive queries

These two modes explicitly run the external Python extractor with the configured `gamePath` and game 1800. They emit JSON and request no extraction. Review changed upstream scripts after updates. Search and status do not execute external code.

    & $a --order | ConvertFrom-Json
    $layers = & $a --stat 'data/config/export/main/asset/assets.xml' | ConvertFrom-Json
    $layers.winner
    $layers.layers

Local smoke test at b7f674c returned 38 archives and 25 layers for assets.xml, with data33.rda last. Counts depend on installation and languages. Check stderr for skipped archives. This describes the installed RDA files before mod operations.

## Where to look

Paths below start at `Others/anno-asset-browser/`. The maps are under [`docs/anno1800/engine`](https://github.com/Gosolceser1/anno-asset-browser/tree/main/docs/anno1800/engine). Search by XML tag, class, log message or function name before relying on an address.

| Native question | Upstream starting points |
| --- | --- |
| Startup, manager ownership, session loading, job scheduling | [engine](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/anno1800/engine/ANNO1800-ENGINE-MAP.md), [load sequence](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/anno1800/engine/runtime/ANNO1800-LOAD-SEQUENCE-MAP.md), [job system](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/anno1800/engine/runtime/ANNO1800-JOB-SYSTEM-MAP.md), [class, function, file and message indexes](https://github.com/Gosolceser1/anno-asset-browser/tree/main/docs/anno1800/engine/names) |
| NativeEnumExtensions, participant profiles, AI decisions | [asset enum](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/anno1800/engine/runtime/ANNO1800-ASSET-ENUM-MAP.md), [gameplay](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/anno1800/engine/runtime/ANNO1800-GAMEPLAY-MAP.md), [ai pipeline](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/anno1800/engine/runtime/ANNO1800-AI-PIPELINE-MAP.md). Check open questions and historical test failures against [our paired enum research](../reverse-engineering/enum-profile-comparison.md). |
| FreeAreaType, workers, productivity and radius | [Free-area analysis](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/anno1800/gameplay/free-area.md). Search our paired research for `D5CA40` to compare the same Steam function. |
| Object conditions, placement, session templates and island files | [object state](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/anno1800/engine/runtime/ANNO1800-OBJECT-STATE-MAP.md), [session](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/anno1800/engine/world/ANNO1800-SESSION-MAP.md), [island data](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/anno1800/engine/world/ANNO1800-ISLAND-DATA-MAP.md) |
| Input, configuration, diagnostics and script bindings | [input](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/anno1800/engine/runtime/ANNO1800-INPUT-MAP.md), [engine settings](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/anno1800/engine/runtime/ANNO1800-ENGINE-SETTINGS-MAP.md), [diagnostics](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/anno1800/engine/runtime/ANNO1800-ENGINE-DIAGNOSTICS.md), [python scripting](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/anno1800/engine/runtime/ANNO1800-PYTHON-SCRIPTING-MAP.md) (separate from Lua) |
| FileDB, RDA precedence and data readers | [archive filedb](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/anno1800/engine/resources/ANNO1800-ARCHIVE-FILEDB-MAP.md), [reader inventory](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/anno1800/engine/resources/ANNO1800-READER-INVENTORY.md), [`rust/files/src/filedb.rs`](https://github.com/Gosolceser1/anno-asset-browser/blob/main/rust/files/src/filedb.rs), [RDA CLI](https://github.com/Gosolceser1/anno-asset-browser/blob/main/app/anno_rda_extract.py) (`order`, `overwrites --trace`, `verify` with `--game 1800`) |

## Optional tools

Read the [anno_research command help and argument parser](https://github.com/Gosolceser1/anno-asset-browser/blob/main/rust/research/src/main.rs) first. Use `1800` and explicit `--exe` paths from your configured sources. The [Cargo manifest](https://github.com/Gosolceser1/anno-asset-browser/blob/main/rust/research/Cargo.toml) uses sibling crates. Review source and dependencies before running tools. No plugin installation or build is required to consult these files.

- **Compare builds.** [twin](https://github.com/Gosolceser1/anno-asset-browser/blob/main/rust/research/src/twins.rs) ranks candidates using strings, constants and neighbouring calls. Set `--other` to the second Anno 1800 image explicitly. The default comparison targets the other game.
- **Trace fields and readers.** [Field searches](https://github.com/Gosolceser1/anno-asset-browser/blob/main/rust/research/src/fields.rs) include `readers` (float loads), `storers` and `writers`. Check the owner and access width independently. Combine [callers](https://github.com/Gosolceser1/anno-asset-browser/blob/main/rust/research/src/callers.rs) with `tag` and [serializer analysis](https://github.com/Gosolceser1/anno-asset-browser/blob/main/rust/research/src/serializers.rs). Indirect table calls can be missing.
- **Inspect analysis methods.** [Binary Ninja queries](https://github.com/Gosolceser1/anno-asset-browser/tree/main/rust/binja/src) and [the host plugin](https://github.com/Gosolceser1/anno-asset-browser/tree/main/rust/binja-host) use the upstream author's own setup. Compare with [our Binary Ninja workflow](../reverse-engineering/binary-ninja-followup.md). The [Python interpreter](https://github.com/Gosolceser1/anno-asset-browser/blob/main/app/exe_interpreter.py) models a limited instruction subset and stops on unknown instructions.

## Run anno_research

From Native use the same launcher for the compiled offline CLI. With the local setup the binary is ready. Python 3.11+ is needed for image hashing. The default source is Ubisoft. Use full preferred VAs as hex strings (image base plus RVA). For a batch, supply several addresses to one invocation so the tool indexes the images once.

    $a = './Documentation/tools/asset_browser.ps1'
    & $a --status
    & $a --research tag FreeAreaType SocketScopeRadiusOverlapCategory ExclusiveGroup
    & $a --research schema 0x142243af0
    & $a --research writers 0x1C --span 0x142243af0 0x142243cd3
    & $a --research callers 0x140d590a0
    & $a --research twin 0x140d590a0 0x142243af0
    & $a --profile steam --research twin 0x140d5ca40
    & $a --profile steam --research callers 0x140d5ca40
    & $a --research benchmark

For a new XML field, start with `tag`, pass its **function** column to `schema`, then cross-check the actual reader. A dash in the field column leaves the offset unresolved. For cross-build work, use `twin` on known source functions, check the candidate in the target image and confirm the surrounding calls. `--limit` follows each upstream command's semantics. For example, `twin --limit 12` prints one candidate per address. The default allows five. Some commands such as `tag` can still print all matches.

The launcher resolves `gamePath/Bin/Win64/Anno1800.exe` and `nativeReferences.steamExe` via [local configuration](../setup.md). It checks each required SHA-256 against [host profiles](../../NativeModBase/profiles.h) and sets both images explicitly for comparisons. It never starts the game. `--status` only checks paths and revisions. The stamp tracks Git HEAD and assumes a clean trusted checkout. It cannot detect uncommitted changes or replacement binaries.

### Rebuild after an upstream change

When requested, run `./Others/update.bat /nopause` from Native. The local batch checks the expected HTTPS origin, fast-forwards clean main, runs the offline Cargo build and benchmarks the result. It repeats these checks even on an unchanged revision so failed steps can be retried. Cargo reuses current artifacts. A failed build skips the benchmark. Missing pairs, a rank below first or an unrecognized result format produce a nonzero exit. The checkout and built files stay in place on failure. Inspect the output before using them. For a manual rebuild use `& $a --build` followed by `& $a --research benchmark`. A changed HEAD blocks research until rebuilt. The wrapper builds only `anno_research` and its dependencies with Cargo's locked offline release mode and records the revision under ignored `Documentation/out/asset-browser/release/`. Keep the clone clean. No host or consumer build depends on Rust.

The shared Windows setup uses the portable `Start/cargo.cmd` from AI Agent Tools via `tools.cargo` in ignored local.json. Other setups can use Cargo on PATH with Rust edition 2024 support and an appropriate linker. For MSVC this requires Visual Studio C++ Build Tools and Windows SDK. Rust and Cargo 1.101.0 x64 MSVC were tested with the existing linker. To recover a missing binary, use the same build command. [Upstream source and command help](https://github.com/Gosolceser1/anno-asset-browser/blob/main/rust/research/src/main.rs).

### Offline comparison on 2026-12-28

Checked upstream b7f674c on Ubisoft 34203 and Steam 34201 against the existing [paired enum audit](../reverse-engineering/enum-profile-comparison.md). Local release EXE SHA-256 was `ac4c6240b05d0145af558c24056ef0a4ab5ab9c3c886bb12b6c58075737f2f50`. These are tool checks using previously documented cases. No new gameplay, ABI, save or multiplayer conclusions follow.

| Query | Measured result and limits |
| --- | --- |
| `benchmark` | All [13 known pairs](../tests/asset_browser_pairs.tsv) ranked first in one Ubisoft to Steam run (~3.2 s including launcher and image checks). Rows 1–6 cover participant functions, 7–8 free-area logic, 9–13 XML readers. The upstream matcher normalizes addresses to containing functions. Seven matches relied on placement, six on distinctive marks. This small, selected sample gives no general accuracy estimate. |
| `callers` | Four known direct call sites matched across both images (Ubisoft RVAs 25D61C, D5AAB0 and Steam 26090C, D5E450). Check virtual calls separately. |
| `tag` and `schema` | All three example tags led to the expected enclosing readers on both images. The Ubisoft schema listed 19 entries including `[NONE]` and a repeated tag. It left FreeAreaType's storage unresolved. |
| `writers` | Ubisoft +1C returned 46,503 candidates without a range. The example span isolated the documented WORD store at VA 0x142243c91. The corresponding Steam range 0x1422474a0 to 0x142247683 yielded one store at 0x142247641. Check widths and ownership manually. |
| `readers` and `storers` | Common offsets 0x10 0x14 0x18 returned 337 and 3,859 functions respectively on Ubisoft. Use distinctive combinations. Float-load searches cannot establish every read of an integer field. |

The [upstream Binary Ninja host guide](https://github.com/Gosolceser1/anno-asset-browser/blob/main/tools/dev/binja/README.md) describes a project-specific file restriction. Use our existing Binary Ninja workflow with our own databases. The CLI build above requires no plugin.

## Provenance and updates

Reviewed source snapshot [b7f674c](https://github.com/Gosolceser1/anno-asset-browser/tree/b7f674c37377c2cfb5b8e56da3c6ae63c39f169d). The full SHA-256 in the AI map's participant section matches `steam-34201` in [profiles.h](../../NativeModBase/profiles.h). This identifies only that cited image. Other sections may combine older builds, experiments and Anno 117 material. Preserve upstream uncertainty labels even when an older quote says VERIFIED.

Record the consulted commit, path and section with each lead. Verify all relevant paths independently under the [feature audit](../foundations/vanilla-research.md) for each supported build. Keep the same author's earlier private import (`Documentation/out/modder-tools/IMPORT.md`, when available) intact. Overlap between the sources provides no independent confirmation.

Native tracks [Others/update.bat](../../Others/update.bat) and ignores the external checkout. To set up the optional clone from the Native root, run `git clone https://github.com/Gosolceser1/anno-asset-browser.git Others/anno-asset-browser` once. Run the batch manually when an update is requested (`/nopause` for automation). It updates only the clean `main` branch by fast-forward and stops on divergent history. Check the resulting commit before citing it. Without the clone use the public links above. No automatic synchronization is needed.
