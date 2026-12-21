# Native Anno 1800 development

## Start every new chat here

Read these repository-wide rules first, then [documentation entry](Documentation/README.md), [coverage](Documentation/reference/coverage.md), [open contracts](Documentation/reference/discrepancies.md) and the affected directory's AGENTS.md. Before host/SDK/module architecture work, read the [independence review](Documentation/reverse-engineering/native-host-independence.md). These instructions and linked contracts are available in this repository; a surrounding workspace or the author's local tools are not prerequisites.

## Required host and consumer boundaries

These are architectural contracts for all current and future consumers, not just NativeFixes. Preserve them in implementation, build scripts, packaging and tests:

1. **Independent host.** NativeModBase must configure, build, test and package with every consumer checkout physically absent. Never import consumer headers, policies, configuration or test/release prerequisites into the host. Optional integration belongs at repository level. Consumers depend only on the versioned public SDK.
2. **One physical owner.** Only NativeModBase owns game interception, original calls, native layouts and memory operations. Reuse an existing audited boundary for multiple subscribers. Declare physical hook targets, detours, original slots and guarded ranges explicitly; deduplicate identical ownership and reject conflicts/overlaps before writes. Claim process-wide host ownership before registration/preflight so a second DLL copy cannot install another host. Consumers must not scan, detour or patch privately when an API is missing.
3. **Independent capabilities.** Prepare and create only requested capabilities' actual dependencies. An unused or failed optional capability must not disable unrelated consumers merely because they share a provider. Registration success is provisional until post-module-initialization validation; then freeze descriptors before activation. If a dependency fails, remove the entire affected feature group. Preserve independent groups. A failed module initialization still rejects every registration by that module.
4. **Isolated callbacks.** Give each subscriber its own bounded, aligned value snapshot; never share mutable payload/event storage or expose game pointers/trampolines. Detect contract-breaking mutation/invalid votes, discard the offending vote and preserve later subscribers' facts and host inputs. The ABI is not a security sandbox for arbitrary native DLLs.
5. **Explicit nesting.** Keep recursion tracking per capability and bounded. Suppress same-capability cycles/excessive depth without silently dropping unrelated nested capabilities. Do not infer permission for gameplay re-entry or deferred native work from allowed nesting.
6. **Defined composition.** Aggregate only the advertised typed decisions and apply the resulting native effect once. Existing NONE/DENY reductions are monotone; callback/load order must not become an implicit winner. SDK 3 shared entries use the [ordered value and veto contract](NativeModBase/docs/shared-hooks.md). New mutation semantics require an explicit conflict and ownership contract. Surface contradictory gameplay goals; sharing a hook cannot resolve them automatically.
7. **Exact profiles and honest failure.** Preserve executable identity, ABI/version and loaded-byte checks independently for each supported build. Use host-provided build/capability information, not storefront guesses. Do not bypass an unavailable capability with a private patch or lower a guard to make a consumer load. Incomplete activation must retain reachable code and require the documented restart; do not claim rollback or safe unload without proof.

## Verification when these boundaries change

Use existing relevant regression tests and extend them for a concrete missing case. For changes to the corresponding host/SDK/build paths, demonstrate: a host-only build/test/package with no sibling consumer; two unrelated SDK consumers sharing one hook in both registration orders; unavailable/unused capability independence and whole affected-group rejection and module initialization rollback; conflicting physical ownership and duplicate host copies; callback mutation isolation and same/different-capability nesting. Do not substitute NativeFixes-only tests for generic host evidence. Record what was actually checked and remaining limits; documentation-only edits need link/text checks, not a game run. Offline architecture checks do not certify gameplay, saves or multiplayer.

## Further project instructions

- This repository owns executable/DLL research, native hooks and native consumer modules. Read Documentation/README.md, Documentation/AGENTS.md and the coverage/discrepancy registers first. Ordinary XML/Lua/resource guides are maintained separately; no sibling checkout is required to build or query this repository.
- Follow Documentation/reverse-engineering/AGENTS.md: correct verified root causes; justify consumer-side workarounds by a recorded benefit/risk comparison. Do not treat user hypotheses as native proof.
- Before game-dependent design or changes, complete the feature-specific audit using the user's own matching executable/data. Match full hashes, ABI/field widths, parameter/state/lifetime flows and alternative/error paths. A signature hit, inventory or model is not closure. Keep static/offline/live/save/MP evidence distinct.
- NativeModBase owns audited physical hooks, helpers, original calls and native state operations. Consumers use its typed value ABI. Never add private consumer detours or raw memory/EXE addresses to NativeFixes. Multiple consumers must share one physical hook; reject conflicting ownership, ABI/module IDs and unavailable dependencies before effects.
- NativeModBase must configure/build/test/package without NativeFixes or any sibling module. Aggregate consumer integration belongs at repository level and remains optional. Do not weaken build/profile rejection or safety gates to make an example module load.
- Read each project's AGENTS.md before modifying it. Preserve encoding, CRLF, structure and useful comments. Use existing tools; consult the configured central tool instructions before general downloads/installations. No lasting PATH/system changes.
- Put generated binaries, executable references, decompilations and native databases under ignored Documentation/out, with local source paths in ignored Documentation/local.json. Protect retained reference inputs from cleanup. Retain historical receipts/hashes and source snapshots rather than silently rewriting their evidence.
- Do not install into the game, commit, publish or send messages without authorization. Local creation/testing is not deployment. Ask about material alternative solutions; necessary questions have no timeout. Git/Lua use the prescribed outside-sandbox route.

## Optional local shared tools and guidance

When useful, consult [AI Agent Tools](<D:/CDesktopLink/Unterlagen/AI Agent Tools/AGENTS.md>) for general guidance, program notes and existing tools. This optional reference applies only when that local directory is accessible; it is not a prerequisite for cloud/GitHub-only chats. The project-specific instructions in this file remain unchanged.

For local ASI tests, check for the optional, Git-ignored `Documentation/out/ASILoader/version.dll` first. It is a test input only. Never bundle it with NativeModBase or require it for builds. See the [loader guide](ASILoader/README.md) for the official source. Game installation requires separate authorization.

Local retained modder tools and donor analysis, when available: [import inventory](Documentation/out/modder-tools/IMPORT.md). Resolve paths via ignored `Documentation/local.json` under `retainedImports.modderTools`; these are protected reference inputs, not disposable build output or audited Vanilla contracts.
