# Independent shared host and repository split

## Ownership review and corrections

The 2026-12-13 review found that the earlier separation was incomplete: the Base build/release required the example consumer, capability availability was grouped by provider family, unused hooks were created and legacy hooks were mandatory, only a DLL-local start flag prevented duplicates, payload copies were shallow and one recursion flag suppressed unrelated nested capabilities.

The host now separates three layers:

| Layer | Owner and rule |
| --- | --- |
| Audited native adapter | NativeModBase owns exact-profile targets/layouts/helpers and original-call/state-operation semantics. Scope is not widened merely to appear generic. |
| Physical HookSpec | One target/detour/original-storage/range ownership record. Identical requirements share one creation; conflicting or overlapping ownership fails before instruction writes. |
| Capability and policy | Independent modules register typed value decisions. The host resolves only requested capabilities' physical dependencies; consumer configuration/selection stays outside the host. |

Each capability preflights its own target/helper/caller dependency set. A changed unused ordered-target or danger boundary does not disable a valid unrelated fire/eligibility capability. After external module initialization the host rechecks requested dependencies and rejects affected feature groups while retaining independent groups. A failed module initialization still rejects all of its groups. The loader/attack observers are optional physical requirements, not prerequisites for new consumers.

Descriptor addresses remain stable, but PREPARED availability may finalize during this registration/preflight phase. Registration return1 alone is provisional. No background polling/worker may race initialization; descriptors freeze before activation. Complete activation remains a separate global state. A physical creation/activation failure can still disable the selected set: retaining reachable code and requiring restart is intentional, not a promise of per-hook transactional recovery.

A process-wide named kernel object keyed by PID arbitrates distinct host DLL copies before registration/preflight. The winning handle remains resident for process lifetime. The DLL-local flag still prevents repeated initialization of one image but is no longer mistaken for process-wide ownership.

Policy callbacks receive separate aligned value copies, capped at NMB_MAX_PAYLOAD. Changes to payload/event metadata discard that callback's vote and are counted/logged, leaving later consumers' facts and the native operation inputs unchanged. This catches accidental contract violations, not arbitrary native memory corruption. Same-capability cycles and excessive depth are suppressed by a bounded per-capability scope; a different capability may nest without the former blanket loss. Gameplay re-entry and deferred native work remain unsupported.

NONE/DENY votes are monotone and applied once after aggregation. This prevents load-order replacement conflicts, but a denial may intentionally constrain another mod's desired behavior. General value replacement or contradictory policy goals need their own explicit semantic conflict contract. Arbitrary foreign private detours remain outside compatibility promises.

## Independent builds and packages

NativeModBase/CMakeLists.txt has no NativeFixes source/build/release prerequisite. Its tests use unrelated fixture consumers. The optional repository-level CMakeLists integrates NativeFixes, while NativeFixes may also compile solely against the published SDK headers. Base-only staging contains host, public headers and license/readme without a consumer DLL/INI. Combined staging is an explicit aggregate choice.

A clean source-copy test configures/builds/stages Base with no sibling NativeFixes. The root integration separately tests the real consumer through a mock public C ABI; that consumer test does not link host private code. Exact build/runtime tests and output hashes are recorded in the [separation receipt](../reference/native-separation-validation.json). These are offline structural tests, not game/save/MP acceptance.

## Adding another consumer or capability

An independent consumer includes only the versioned public SDK, exports its own module descriptor and checks the requested payload version/availability before subscribing. It does not import NativeFixes, include host-private headers or obtain native addresses. A read-only observer contributes NONE; a documented reduction contributes only the advertised vote bits. Test it with unrelated consumers and reversed registration order.

A new engine boundary is a host provider extension: first complete its native audit on each supported profile, then define a versioned value-only payload and explicit physical HookSpec/dependencies. Join an existing physical interception when its contract permits; never register a second private patch for the same target. Keep selection/configuration in consumers. New value-replacement semantics require an explicit conflict/ownership contract rather than extending monotone DENY by analogy.

## Repository and evidence migration

Native was separated as a local Git repository. It is now available as the [public Native repository](https://github.com/Serpens66/Anno-1800-NativeModBase); see the [public reference map](../reference/public-repositories.md). Projects, the native chapter tree, native tools/tests/template and all existing local native output/reference directories moved from SharedMods. Output and personal configuration are ignored. Old CMake caches retain historical paths and are not reused; new builds live under Native's ignored output directory.

The [byte-preserving relocation manifest](../reference/relocation-20261213.json) records initial moved files and exact mixed/contextual page hashes. Original mixed pages are retained as history/sharedmods-documentation/*.source and contextual pages as history/context-source/*.source. These are provenance, not another active modding handbook. Current Native contextual pages are small independent prerequisites. Historical SharedMods source identities resolve through explicit local aliases; a sibling checkout is not needed.

The curated catalogue pins native chapter hashes. A pre-existing appended attack-audit correction was separated only after its original prefix matched the pinned digest exactly. The full former file and restoration receipt are retained under history/source-corrections; the current [follow-up](attack-notification-followup.md) preserves the correction. No historical expected digest was silently changed.

[SharedMods](https://github.com/Serpens66/Anno-1800-SharedMods-for-Modders-) retains ordinary XML/Lua/resource documentation and one short public related-project link to Native. Workspace entry-point rules and the separate automation note point to the appropriate owner. The migration itself did not rewrite Git history or publish either repository; the earlier receipts retain that historical state. Public availability was verified separately on 2026-12-13.

## Remaining gates

Full live initialization, concurrent thread churn, unwind behavior, failed activation recovery, game/save/Coop/MP outcomes and unfinished fix causes remain pending under the [safety checklist](native-safety.md) and [test/research plan](native-fixes-tests.md). New adapter capabilities still require a matching native audit; structural generality does not justify guessing an ABI or broadening mutation scope.
