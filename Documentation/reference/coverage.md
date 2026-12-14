# Native coverage and current work

The curated catalogue currently contains 435 function dossiers, 240 field records and 377 typed relationships. Counts are inventory/curation scope, not whole-game understanding. Read the [baseline](../reverse-engineering/baseline/README.md) and original dossiers for exact closure and limits.

NativeModBase owns audited hooks; NativeFixes is one optional consumer. Shared-hook composition, independent build/activation, profile rejection and module error handling are being critically separated from consumer policy. Source/runtime acceptance will be recorded after the relocated build's checks; earlier [validation](../reverse-engineering/native-fixes-validation.json) remains historical.

The [relocation manifest](relocation-20261213.json) records exact moved source bytes and archived mixed/contextual pages. Executables and generated datasets moved under ignored out/. Historical build caches are retained, not reused. The [test/research plan](../reverse-engineering/native-fixes-tests.md) keeps unfinished pirate/DLC/flak/game/save/MP work explicit. No publication or installation is implied.

## Independent host review and relocation

The [host independence chapter](../reverse-engineering/native-host-independence.md) records standalone builds, explicit physical ownership, per-capability dependencies, process-wide host arbitration and isolated callback copies/recursion. Final checks are recorded in [the new receipt](native-separation-validation.json); old receipts retain their original scope.

The [NativeModBase development guide](../reverse-engineering/native-modbase-development.md) covers site ownership, exact-build addresses, patching, SDK compatibility and hot paths. The host identifies rejected physical hook claims and legacy observers receive individual event copies. On 2026-12-14, the standalone Windows x64 `native_release` run with MSVC 19.41 and the pinned MinHook source passed all 15 CTest entries against the audited Ubisoft and Steam EXEs. The checks exercised rejected hook claims, legacy observer isolation, both profile preflights and the Save Data codec, then staged the host-only package and public headers. The run establishes host and offline behavior. In-game verification remains open.

The RoN-inspired diagnostics were checked in a separate host-only Windows x64 `native_release` run on 2026-12-14 using MSVC 19.41 and the existing pinned MinHook revision. All 16 CTest entries passed. The registry test covered empty and unique trampoline slots; the instrumented backend compared both supported write shapes with its actual writes; the host fixture called the read-only export on unchanged and modified bytes. Both audited EXEs supplied the real provider targets for decoder-only write-range checks. This evidence covers synthetic hook activation and offline profile preparation. Automatic rechecks and in-game acceptance remain open. [Diagnostic contract](../reverse-engineering/native-modbase-development.md#diagnose-the-installed-host)

## Vanilla bug research

The [source and findings register](../reverse-engineering/vanilla-bug-research-register.md) covers the Community Bugfixes backlog and the NativeFixes cases. It links fresh exact-profile traces, historical fixtures and separate limits for current save and gameplay behavior. [Defense and status-chain evidence](../reverse-engineering/vanilla-defense-bug-followup.md) includes duplicated serialized exclusive groups and a correction to the native visibility call direction.

[ChangeMine persistence](../reverse-engineering/changemine-persistence.md) now anchors both exact UI command paths, the saved per-OID DLC assignment that wins on load, ordinary object persistence and the separate role of the original GUID in later allocation accounting. The [DLC slot storage audit](../reverse-engineering/dlc-slot-persistence-design.md) compares the ordinary codec, source ownership and five-session save evidence. Its follow-up executes the named slot-map codec in both isolated native profiles and traces the save-worker ownership boundary.

The [native mod save-data audit](../reverse-engineering/native-save-data.md) maps a shared carrier under `MetaGameManager`, tests the named native FileDB byte attribute in both exact builds, and documents the reserved NativeModBase consumer API. Runtime capture, publication and module callback delivery remain gated.

The [DLC mine diagnostic](../reverse-engineering/dlc-slot-ingame-diagnostic.md) adds an isolated observation build, twelve guarded entries per profile, the original vanilla reset as a control, a trace reader and separate reload and late activation cases. Offline checks passed on both profiles. One modded Ubisoft single-player run reproduced the script change reset on manual reload, autosave reload and live DLC activation. Independent archive reads confirmed the 9, 14 and 36 original-allocation sets.

The [DLC slot lifecycle audit](../reverse-engineering/dlc-slot-vanilla-lifecycle-audit.md) adds both-build Binary Ninja and instruction witnesses for registry lifetime, pre-publication OID remap, scoped worker results and post-join role reacquisition. It traces the existing-slot reconstruction operand separately from original allocation and quota bookkeeping.

The [offline DLC roundtrip](../reverse-engineering/dlc-slot-ore-roundtrip.md) exercises the actual weighted driver, GUID store and first subsequent call, FileDB component, registry promotion and post-load world dispatch on both builds. The [registry follow-up](../reverse-engineering/dlc-slot-ore-roundtrip.md#registry-ownership-and-mixed-allocations-2026-12-14) observes original registry mutations in owned buckets, tests early and unsaved edits and verifies all quota counts across 36 synthetic keys. The original bucket locator also distinguishes two selected test areas with the same full OID. A separate historical archive control retains all 55 original rows. The [transaction provider](../reverse-engineering/save-provider.md) exercises typed namespace isolation and private publication. The [mode audit](../reverse-engineering/dlc-slot-mode-audit.md) and [publication audit](../reverse-engineering/save-publication-audit.md) identify positive observations and counterexamples. Live admission remains open.

## External graphics coexistence

The [Frame Generation 1.1.4 review](../reverse-engineering/frame-generation-compatibility.md) records package identities, distinct proxy names, observed graphics write sites and the host comparison. It is bounded static evidence; external patch-range closure and combined Ubisoft/Steam runtime acceptance remain open.

## Binary Ninja and scripting argument contracts

[The actual MCP session](../reverse-engineering/binary-ninja-followup.md) adds complete selected Pseudo C, MLIL SSA and disassembly outputs for current Anno/Python-DLL functions, validated against original PE bytes. The retained donor database's embedded file hash matches the separate Steam reference;45,632 persisted symbol records and eight user type records are discovery scope only. Current native layouts and addresses are not inherited from those annotations.

[The integer converter](../reverse-engineering/python-integer-conversion.md) now records signed32 limits, float rejection, error clearing, a one-retry numeric fallback and custom-code execution during conversion. Two new functions and three relationships extend the curated baseline; outer overload/error handling and game/save/MP acceptance remain open. See [the dated validation](../reverse-engineering/baseline/validation-binary-ninja-20261213.json).

## Python events and parallel Lua paths

The [current event map](../reverse-engineering/python-event-map.md) accounts for all20 named selector-backed Python attributes plus three separate timer lists. Actual Binary Ninja Pseudo C/SSA, independently decoded instructions and selected view-byte joins now distinguish eight integer arguments, two Unicode arguments, nine typed-object conversion paths and one typed-element set path. Timer getter storage is closed; their firing/arity/time bases remain open.

Selected native producers/consumers establish GUID-change previous/current GUID32 and fullOID64 with post-write/pre-refresh timing, collection/unlock native field sources, runtime quest integer origin, and scenario data-string emission before clearing. Session callbacks share actual native keys with separate Lua/Python adapters; Lua LoadedContext has four named fields while Python contexts remain opaque in the inspected registration. Successful public converters for several object/collection/selection/unlock types and runtime/error/teardown/MP behavior remain unclosed. See [the dated validation](../reverse-engineering/baseline/validation-python-events-bn-20261213.json).
