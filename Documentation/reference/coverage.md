# Native coverage and current work

[Enum profile comparison](../reverse-engineering/enum-profile-comparison.md) covers 12 name inventories, the two ordinary UniqueType layouts and original offline paths.

[Paired layout evidence](../reverse-engineering/layout-parity.md) covers the remaining 344 partial views on Steam 34201.

The [shared layout catalog](../reverse-engineering/native-modbase-development.md#shared-layout-catalog) covers exact-build storage slices, their sources and standalone SDK generation.


The [SDK 4 offline review](../reverse-engineering/native-fixes-tests.md#sdk-4-offline-review) covers per-slot object access, optional layout views and independent module builds.

The [SDK 3 offline review](../reverse-engineering/native-fixes-tests.md#sdk-3-offline-review) covers Win64 scalar layouts, group isolation and mixed registration paths.

The [SDK 2 offline review](../reverse-engineering/native-fixes-tests.md#sdk-2-offline-review) covers shared function entries, independent feature groups and observer migration.

[Session music](../reverse-engineering/lua-multiplayer-audit.md#local-session-music-and-lua-audio) traces Lua play and stop calls to the sound engine and distinguishes AudioText.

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

The [native mod save-data audit](../reverse-engineering/native-save-data.md) maps a shared carrier under `MetaGameManager`, tests the named native FileDB byte attribute in both exact builds, and documents the reserved NativeModBase consumer API. Global runtime capture, publication and module callback delivery remain gated. The separate [session archive comparison](../reverse-engineering/dlc-slot-mode-audit.md#ordinary-multiplayer-archive-path) verifies identical component bytes for two independent namespaces and one ore edit across both profiles. Online transfer remains unverified.

The [DLC mine diagnostic](../reverse-engineering/dlc-slot-ingame-diagnostic.md) adds an isolated observation build, twelve guarded entries per profile, the original vanilla reset as a control, a trace reader and separate reload and late activation cases. Offline checks passed on both profiles. One modded Ubisoft single-player run reproduced the script change reset on manual reload, autosave reload and live DLC activation. Independent archive reads confirmed the 9, 14 and 36 original-allocation sets.

The [DLC slot lifecycle audit](../reverse-engineering/dlc-slot-vanilla-lifecycle-audit.md) adds both-build Binary Ninja and instruction witnesses for registry lifetime, pre-publication OID remap, scoped worker results and post-join role reacquisition. It traces the existing-slot reconstruction operand separately from original allocation and quota bookkeeping. The [component and gameplay follow-up](../reverse-engineering/dlc-slot-ore-roundtrip.md#component-lifetime-and-game-test) records a Ubisoft same-OID reload and a second edit through later DLC activation.

The [offline DLC roundtrip](../reverse-engineering/dlc-slot-ore-roundtrip.md) exercises the actual weighted driver, GUID store and first subsequent call, FileDB component, registry promotion and post-load world dispatch on both builds. The [registry follow-up](../reverse-engineering/dlc-slot-ore-roundtrip.md#registry-ownership-and-mixed-allocations-2026-12-14) observes original registry mutations in owned buckets, tests early and unsaved edits and verifies all quota counts across 36 synthetic keys. The original bucket locator also distinguishes two selected test areas with the same full OID. A separate historical archive control retains all 55 original rows. The [transaction provider](../reverse-engineering/save-provider.md) exercises typed namespace isolation and private publication. The [mode audit](../reverse-engineering/dlc-slot-mode-audit.md) and [publication audit](../reverse-engineering/save-publication-audit.md) identify positive observations and counterexamples. Live admission remains open.

## NativeFixes implemented-feature audit, 2026-12-14

The [implementation follow-up](../reverse-engineering/nativefixes-los-controls.md) records paired original-code LOS early exits and offline validation of NativeFixes 0.1.1. The reverse query is now opt-in.

The [new review map](../reverse-engineering/nativefixes-vanilla-review-20261214.md) maps all thirteen user reports to the current switches and distinguishes unimplemented topics from the five report-related policies plus optional DLC ore persistence. Four dated chapters add fresh Binary Ninja and independent exact-image instruction evidence: [blueprint registration/state](../reverse-engineering/nativefixes-blueprint-audit-20261214.md), [chain refresh/timing/ownership](../reverse-engineering/nativefixes-statuschains-audit-20261214.md), [LOS/target retention/Flak resource selection](../reverse-engineering/nativefixes-combat-audit-20261214.md) and [notifications/fight retirement/DLC acknowledgement](../reverse-engineering/nativefixes-notification-dlc-audit-20261214.md). Receipts pin the current local source and exact Vanilla inputs. New fight-retirement details are Ubisoft-only; paired selected boundaries elsewhere are independently decoded. No game, save, multiplayer or implementation acceptance was performed in this research pass. The curated catalogue counts above are unchanged; these are deeper contracts and corrections to existing topics.

## External graphics coexistence

The [Frame Generation 1.1.4 review](../reverse-engineering/frame-generation-compatibility.md) records package identities, distinct proxy names, observed graphics write sites and the host comparison. It is bounded static evidence; external patch-range closure and combined Ubisoft/Steam runtime acceptance remain open.

## Binary Ninja and scripting argument contracts

[The actual MCP session](../reverse-engineering/binary-ninja-followup.md) adds complete selected Pseudo C, MLIL SSA and disassembly outputs for current Anno/Python-DLL functions, validated against original PE bytes. The retained donor database's embedded file hash matches the separate Steam reference;45,632 persisted symbol records and eight user type records are discovery scope only. Current native layouts and addresses are not inherited from those annotations.

[The integer converter](../reverse-engineering/python-integer-conversion.md) now records signed32 limits, float rejection, error clearing, a one-retry numeric fallback and custom-code execution during conversion. Two new functions and three relationships extend the curated baseline; outer overload/error handling and game/save/MP acceptance remain open. See [the dated validation](../reverse-engineering/baseline/validation-binary-ninja-20261213.json).

## Python events and parallel Lua paths

The [current event map](../reverse-engineering/python-event-map.md) accounts for all20 named selector-backed Python attributes plus three separate timer lists. Actual Binary Ninja Pseudo C/SSA, independently decoded instructions and selected view-byte joins now distinguish eight integer arguments, two Unicode arguments, nine typed-object conversion paths and one typed-element set path. Timer getter storage is closed; their firing/arity/time bases remain open.

Selected native producers/consumers establish GUID-change previous/current GUID32 and fullOID64 with post-write/pre-refresh timing, collection/unlock native field sources, runtime quest integer origin, and scenario data-string emission before clearing. Session callbacks share actual native keys with separate Lua/Python adapters; Lua LoadedContext has four named fields while Python contexts remain opaque in the inspected registration. Successful public converters for several object/collection/selection/unlock types and runtime/error/teardown/MP behavior remain unclosed. See [the dated validation](../reverse-engineering/baseline/validation-python-events-bn-20261213.json).

## Additional bug-system audit, 2026-12-14

The [backlog follow-up](../reverse-engineering/vanilla-backlog-followup-20261214.md) extends reports2–8/12 through five new topic chapters and exact-input receipts: [pirate comeback state and quest-end decisions](../reverse-engineering/vanilla-pirate-comeback-20261214.md), [counterproposal price/recipient Level](../reverse-engineering/vanilla-pirate-systems-20261214.md), [first autosave request/event/snapshot ordering](../reverse-engineering/vanilla-first-autosave-20261214.md), [terrain cache and shadow-context lifetimes](../reverse-engineering/vanilla-render-state-20261214.md), and [hotel formula/persistence plus quest position providers](../reverse-engineering/vanilla-tourism-spawn-20261214.md). New contracts are primarily Ubisoft-specific; selected autosave and terrain counterparts have their own bounded Steam instruction evidence. The task changes documentation only. Failing-save/frame reproduction and remaining causal joins are explicit; report3's task conflict is not declared solved. Curated function-count inventory is unchanged.

## Bug state-chain continuation, 2026-12-14/15

The [new continuation](../reverse-engineering/vanilla-state-closure-20261214.md) adds four exact-input static dossiers: [Pirate quest restore/retirement/presence abort](../reverse-engineering/vanilla-pirate-load-closure-20261214.md), [Squad Flee to per-unit CommandQueue](../reverse-engineering/vanilla-squad-handoff-20261214.md), [Terrain completion/error/cancellation](../reverse-engineering/vanilla-render-failure-20261214.md), and [Hotel restore/dirty/refresh plus concrete quest placement](../reverse-engineering/vanilla-hotel-restore-20261214.md). Callback joins, storage widths and failure/cleanup edges are now explicit. New semantics are Ubisoft-only; no failing-game/save reproduction, Steam transfer, implementation acceptance or full async lifecycle claim follows. The curated function inventory is unchanged.

## Further causal boundaries, 2026-12-15

The [new causal-depth audit](../reverse-engineering/vanilla-causal-depth-20261215.md) adds four static dossiers: [Pirate presence producers and restored objective callbacks](../reverse-engineering/vanilla-pirate-lifecycle-20261215.md), [military strength and harbour aggregation](../reverse-engineering/vanilla-combat-strength-20261215.md), [global Terrain cache ownership/mode versus session cleanup](../reverse-engineering/vanilla-terrain-lifetime-20261215.md), and [hotel archive conversion/index lifetime](../reverse-engineering/vanilla-hotel-index-lifecycle-20261215.md). Exact image/data pins, function/parameter/field relationships and explicit exclusions are retained. The new joins narrow first-cause searches but do not reproduce the reports or validate implementation, Steam parity, game/save or MP behavior. Curated function-count inventory is unchanged.

## Projectile clearance and targets, 2026-12-15

Ordinary ship/built-gun content, 2D LOS masks/cache, actual Arc creation/movement and target selection/retention/movement are now joined. New exact-input static findings are Ubisoft-only, with bounded uncertainties; no live outcome, safe replacement, Steam/game/save/MP acceptance or inventory expansion is claimed. See the [new audit and dossiers](../reverse-engineering/projectile-terrain-overview-20261215.md).

## Enum vocabulary and extension, 2026-12-15

The full supplied XML inventory records472 categories,5037 entries and1218 schema bindings. Native dossiers close selected compiled codecs, Region/ItemAllocation mod slots and combat consumer/table/layout limits. These are exact-input Ubisoft static contracts, not certification that every category grows dynamically or that a new value works in game/save/MP. Unreviewed categories remain explicit. See the [audit and exact evidence](../reverse-engineering/enum-extension-overview-20261215.md). Curated function inventory is unchanged.

## ModuleParentType Mod values, 2026-12-15

The new audit joins38-name enum parsers, Building fields, a four-value automatic-parent whitelist, build-entry selection and the separate scope-aware uniqueness registry. Mod9 parses as26 but is excluded before automatic lookup; the generic Area registry can still count/search it. Exact Ubisoft static cause is established; no live reproduction, safe patch design or Steam/save/MP acceptance is claimed. See the [cause, exact contracts and fix handoff](../reverse-engineering/module-parent-mod-values-20261215.md). Curated function inventory is unchanged.

The [implementation follow-up](../reverse-engineering/module-parent-build-contract.md) independently checks the exact Steam profile and joins the `ModuleOwner` construction options with the manual entry and the automatic-selection handoff. The opt-in host provider has isolated original-code tests on both profiles. Live gameplay, blueprint, save/reload and multiplayer are pending.

## Four enum capacity chains, 2026-12-15

The new Ubisoft-only static follow-up joins ItemAllocation asset choice to actual socket eligibility, fixed masks/text and socket persistence; ParticipantID profiles/save IDs to dynamic Meta/Session registries, callback scope and cleanup; Region to the eight-slot TourismFeature lifecycle and live pool consumer; UniqueType scoped records to compiled name/ID codecs and restricted read-time repair. The first additional ordinals43/169/8/38 encounter independent storage, bounds, sentinel or persistence contracts. These are bounded connected chains, not a complete consumer census or accepted extension. Curated function inventory and earlier dated evidence remain unchanged. See the [category dossiers, contracts and remaining gates](../reverse-engineering/enum-capacity-followup-20261215.md).

## Enum initialization and restore chains, 2026-12-15

The additive Ubisoft-only audit follows ItemReference ID/GUID repair and conditional socket-count relocation; Participant profile-map production/reload plus four fixed169-byte arrays and TLS consumers; SessionDesc identity allocation, fresh/reused generation settings and numeric/named Region codecs; and UniqueType zero-key replacement, compound hashing, scope retention and scope-specific removal. It adds concrete writers/restore branches around the earlier capacity limits. Source, static, game/save and MP evidence remain separate; no enum or implementation was changed. See the [new state-chain dossiers and remaining extension gates](../reverse-engineering/enum-statechains-followup-20261215.md). Historical pins and the curated function inventory remain unchanged.

## Additional Mod enum implementation worklists, 2026-12-15

Four new Ubisoft-only static dossiers close ItemBalancing allocation/lifetime/default/copy and actual text/icon readers; Participant classification-array semantics/readers and cache allocation; HappinessFeature regional owner lifecycle, Building Region flags and55 schema bindings with explicit native gaps; and UniqueType component creation/archive/reconciliation/destruction plus object registration/queued/GUID-change requests. The combined worklist identifies known change-sensitive sites for further Mod values without claiming a complete extension implementation. No enum/mod/host/game configuration changed. See the [extension worklist, exact dossiers and remaining gates](../reverse-engineering/enum-mod-extension-worklist-20261215.md). Curated function inventory is unchanged.

## Four-category enum extension specification, 2026-12-15

The [current extension specification](../reverse-engineering/enum-extension-specification-20261215.md) is the implementation-research entry for ItemAllocation, ParticipantID, Region and UniqueType. It covers all128 exact schema bindings, independent vocabulary/codec bounds,926 ToolOne property selectors, owner/default/inheritance/copy/destruction contracts and actual consumer families. Additive width chapters cover ItemAllocation beyond64 bits, ParticipantID beyond192 bits and Region beyond32 bits, including fixed pools, protected stack frames, generated metadata, derived Building/UI records and the shared data cache. Machine-readable category/site ledgers and the [final validation receipt](validation/enum-specification-20261215.json) pin the supported original Ubisoft EXE and evidence. Earlier worklist/discovery gaps are historical, not the current category disposition.

This is a static exact-build extension contract, not a released enum-registration API or an accepted mod. Implementation must select a finite capacity and coherent layouts, preserve identity mappings and install all coupled changes before use. Game, save-migration and multiplayer acceptance remain implementation work. Curated function inventory and historical receipt bytes are unchanged.

## Combat enum extension, 2026-12-15

The [AttackType/AttackableType specification](../reverse-engineering/combat-enum-extension-20261215.md) covers all nine exact schema bindings and a concrete five-additional-values profile (A11/T10). It adds independent compiled vocabularies, asset/runtime owner separation, complete selected MilitaryFeature layout/default/inherit/copy/clone/normal/EH contracts, following-field consumers, permission modes, source substitutions, AI ALL/specific filters, actual automatic candidate-family predicates and danger-key transport. Both supplied asset families retain separate inventories and balancing tables. The separate top-level influenced-layer array is preserved as generated authoring/default/copy state without inventing a runtime reader. New exact native evidence is Ubisoft-only/static; no enum, mod, host, game/save/MP state or curated catalogue was changed. See the [validation receipt](validation/combat-enum-extension-20261215.json) for exact identities and checks.

## Functional combat-type routing, 2026-12-15

The [additive routing audit](../reverse-engineering/combat-enum-functional-routing-20261215.md) deepens the behavior required after registering new combat identities: concrete query/descriptor/shape/lifetime and Both-family construction; exact restriction versus Flak-role membership; cached defense family/radius, insertion/removal/recompute and single-result outputs; physical airship and military-point data; actual explosion shooter identity, mode2 projection, direct/area/status distinctions and harbour/mine roles. Three detailed native dossiers and the current source-membership census make these independent dimensions explicit. Both candidate admission needs no new spatial class, while genuine parallel AI defense valuation needs the enumerated derived-state/reader changes. Evidence is exact-Ubisoft static and original-source only; no mod/game/save/MP implementation or new native catalogue generation is asserted. See the [dated validation](validation/combat-enum-functional-routing-20261215.json).

## Simultaneous Both AI defense valuation, 2026-12-15

The [Both AI continuation](../reverse-engineering/combat-both-ai-20261215.md) closes the positive two-family demand/configuration, base/desired weight, GUID count/reservation, OID admission/add/remove, independent radius/coverage/recompute, candidate choice, queue/pending and physical-action chains. Four support dossiers give exact fields and call transitions plus a derived compact carrier and explicit task-family/coalescing contract. Native demand already evaluates both families; full Both support additionally needs both memberships and request-scoped family context. One physical object/action/cost is preserved. Original static evidence and source hashes are pinned by the [new validation](validation/combat-both-ai-20261215.json); implementation/game/save/MP acceptance remains separate. Historical combat chapters and receipts are unchanged.

## Both replacement, world failure and operational weapon types, 2026-12-15

The [new continuation](../reverse-engineering/combat-both-lifecycle-20261215.md) joins replacement selection to immediate virtual/AI retirement and old-budget credit, remove-first flushing, buffered destruction commands and registry teardown. It deepens new-build publication through processed-command acknowledgements, normal/late factory failures, finalization and the21-admitted-iteration timeout. Independent normal weapon/ItemAction chains join the user's remembered HunterAirship/Bombardier mechanism to13B1770 mode2 source substitution, Flak mode5 union eligibility, actual SpecialAction shooter identity, ActiveBuff upgrade installation/expiry and normal projectile selection. The appended upgrade-command consumers also close the specific addUpgrade/removeUpgrade receiver handoffs left open in the earlier script-function surface, while retaining state/timing qualifications. Four detailed dossiers retain original widths/branches, source hashes and explicit protected/indirect/game limits. [Validation](validation/combat-both-lifecycle-20261215.json) checks the exact static packet; no host/mod/game/save/MP implementation or curated catalogue regeneration is asserted.

## Actual AI construction-notification producer, 2026-12-15

The [closed source/ordering chain](../reverse-engineering/ai-construction-notification-20261215.md) resolves the specific indirect producer left open by the Both failure packet: runtime Building callbacks ->D155F0 ->typed8595A0 getter ->cached vtable method inR15 ->859B30 ->931BB0 ->1453C70. Original RTTI/factory/holder proof distinguishes the real context+58 manager from unrelated virtual-slot and generic-container candidates. Actual AI flags47/initialization0 establish one ADD before later factory failure; ordinary destruction emits REMOVE before identity clearing. Snapshot drainage and matched/unmatched mapping branches explain normal created-then-destroyed virtual cleanup and avoid duplicate enrollment/removal. Early no-publication failures, suppressed gates and dependent children remain distinct outcomes; no blanket null-result rollback or planner-budget refund is inferred. Three support dossiers and the [validation](validation/ai-construction-notification-20261215.json) retain exact bytes, parameters, owners and static scope. Curated function inventory and historical evidence are unchanged.
## Combat combination readiness and early construction failure, 2026-12-16

The [combination handoff](../reverse-engineering/combat-type-combination-readiness-20261216.md) and [machine ledger](combat-type-combination-readiness-20261216.json) consolidate the scoped ordinary Both surface source: one configured source identity/Ship target, exact per-mode masks, Bombarder source-versus-candidate coupling, narrow AND-family omission, ordering/retention, direct versus area impact, AI exact filters/role/points and two independent danger channels. Fresh danger evidence closes shared participant-mask suppression, old geometry, decimal10 grid contribution, active/remove/rebuild dispatch and separate military callbacks. Physical airship identity, optional composite target aggregation and independent batteries remain distinct features.

The [construction continuation](../reverse-engineering/construction-failure-reconciliation-20261216.md) positively closes missing-parent attempts consumed without a factory, actual REMOVE recursion0 versus planned recursion1, retained hierarchy/count/timeout/archive consequences and request/virtual/refund/resource-sync ownership. Materials are AI FLOATs with borrowing; Coins are signed category deltas/accounts, not Influence. Common4/5 credit uses current cache; state2 has none. Availability projection writes storage-node20 without changing underlying1C. Three detailed supplements and [validation](validation/combat-construction-readiness-20261216.json) retain exact source/PE identity and evidence qualifications. All eight current schema/data sources were rehashed; existing chapters/receipts and curated catalogue remain unchanged. Documentation only; no mod/game/save/MP acceptance.
## Both danger transitions and reconstruction, 2026-12-16

The [new danger continuation](../reverse-engineering/combat-danger-lifecycle-20261216.md) connects archived WalkingBYTE28 IdleTickCount to its exact50-before-increment add opportunity, movement removal/completion, recent-combat hold and no unconditional later retry. The actual UpgradeList before/rebuild/after protocol is joined through component virtual38/8/10, with early dependent DD47F0 rebuilds explicitly distinguished. Weapon disabled/blinded fields are separate from the selected danger producer's activation policy.

Typed diplomacy production/payload, directional recipient-vector changes, Blocking/Walking owner filters, explicit participant removal and immediate/deferred captured-context delivery are now connected. The all-selector re-enumerates current eligible hostile participants rather than old registered bits. Runtimecomponent106B8D0 creates threat rows at virtual8; constructor/subscription do not prove row readiness.

The indirect load chain now reaches object+30/C0DA70 ->ordered property visitor ->member thunk ->property+28/BlockingCFFF70 andWalkingDDCD20, with the earlier property20 military route kept separate. A local modeE materializer positively orders both object passes. World loader manager visitation is established; its complete per-session composite membership and universal fresh-grid replacement/first-ready order remain bounded unknowns. CPathManager+220/+78 grid ownership, zero-only-on-missing row insertion, unstable vector-element addresses and bulk cell freeing distinguish live-source subtraction from generation retirement. [Validation](validation/combat-danger-lifecycle-20261216.json) pins complete selected exports, original bytes and unchanged historical dependencies. No mod/game/save/MP implementation or acceptance.

## NonNetwork event delivery

[The delivery inventory](../reverse-engineering/nonnetwork-event-delivery.md) maps 27 subscriptions and 35 dispatch sites across 25 keys. It distinguishes notification queue, archive and display paths and records two unresolved producers.

## SessionLeave trigger timing

[SessionEnter compared with SessionLeave](../reverse-engineering/session-leave-conditions.md#why-sessionenter-differs-from-sessionleave) traces the entry command and listener on the B02B build.

[NonNetwork conditions](../reverse-engineering/nonnetwork-conditions.md) covers the 129 condition dispatch slots, 129 SimpleEventType mappings, 27 explicit IsNetSafe clears, NotificationRemoved and the trace payload path to the per-step comparison.

[SessionLeave and child conditions](../reverse-engineering/session-leave-conditions.md) traces direct and network delivery, NonNetwork setup, child activation and negated mode evaluation on the B02B build.

## DLC geometry selection, 2026-12-23

The [ChangeGUID input check](../reverse-engineering/dlc-slot-vanilla-lifecycle-audit.md#geometry-input-selection-2026-12-23) confirms first-entry geometry inputs on both profiles.

## Flak firing and mixed orders, 2026-12-23

[Paired command and firing audit](../reverse-engineering/flak-fire-20261223.md) follows selected player and squad orders into assignment, retention and ordinary fire. It distinguishes live upgrade sources and includes bounded original-code controls.

## Orders, retention and firing, 2026-12-23

[Paired LOS audit](../reverse-engineering/los-command-and-fire-20261223.md) traces direct and formation orders, squad assignments, geometric retention, tracking and both launch paths. Includes 28 isolated ranking controls per image.

## Water and building targets, 2026-12-23

[Paired reachability analysis](../reverse-engineering/water-building-reachability-20261223.md) covers direct admission, retention, grid comparisons and eight isolated checks per profile.

## Range and grid controls, 2026-12-23

[Paired experiment](../reverse-engineering/water-building-reachability-20261223.md#effective-weapon-range-and-ring-search-controls) covers live range arithmetic and bounded grid cost on both images.

## Water grids and item reach, 2026-12-23

[Paired navigation and weapon audit](../reverse-engineering/water-and-item-limits-20261223.md) follows the Water callback, coarse clearing, packed cells, equipment effects, item admission and splash. Includes isolated cell and radius controls and a finite spread model.

## Water and equipment lifetimes, 2026-12-23

[Paired follow-up](../reverse-engineering/water-updates-and-current-range-20261223.md) covers full and partial Water reads, object update masks, a campaign deletion and same-storage upgrade controls.

## Firing positions and tick state

[Navigation timing and position samples](../reverse-engineering/water-updates-and-current-range-20261223.md#navigation-update-timing) and [primary reservation outputs](../reverse-engineering/los-command-and-fire-20261223.md#firetick-frame-and-reservation-outputs) cover both profiles.

[Idle stationary searches](../reverse-engineering/los-command-and-fire-20261223.md#idle-stationary-search) include paired original ranking with substituted visibility and range. [Manager byte and incremental updates](../reverse-engineering/water-updates-and-current-range-20261223.md#manager-byte-and-incremental-updates) separate the observed post-call write from tick processing.

[Reissuing the same target and water searches](../reverse-engineering/los-command-and-fire-20261223.md#reissuing-the-same-target-and-water-searches) covers two inner writers on 1,000 fixtures per image, direct StateParams callers and stationary assignment limits.

[Target lifetime, FileDB restore, three archive fixtures and multiplayer boundaries](../reverse-engineering/los-command-and-fire-20261223.md#assignment-lifetime-across-restore-and-multiplayer) cover paired component and handle paths. The original FileDB helper controls passed on both pinned executables.

[Command admission and recovery](../reverse-engineering/los-command-and-fire-20261223.md#command-admission-and-recovery-without-a-history-record) traces append, replacement, a fourth StateParams call and the conditional online report callback.

[Locked command retention and recovery phases](../reverse-engineering/los-command-and-fire-20261223.md#locked-commands-and-recovery-phases) include isolated original cancellation predicates and bounded recovery transitions for both builds.

[Recovery and simulation resumption](../reverse-engineering/los-command-and-fire-20261223.md#recovery-and-simulation-resumption) connects detection, phase 5, load callback, network readiness, step selection and commit with 194 isolated checks per profile.

[Network messages and combat update order](../reverse-engineering/los-command-and-fire-20261223.md#network-messages-and-combat-update-order) traces regional attack dispatch to the combat property update and records isolated batch and ordering controls on both profiles.

[Recovery recipients and scheduling queues](../reverse-engineering/los-command-and-fire-20261223.md#recovery-recipients-and-scheduling-queues) traces local and remote sender branches. [Identity rejection](../reverse-engineering/los-command-and-fire-20261223.md#identity-rejection-before-visibility) includes original execution on both profiles.

[World coordinates and ordinary fire](../reverse-engineering/water-building-reachability-20261223.md#world-coordinates-and-ordinary-fire) covers both profiles from the class-based lookup through original dense cell selection and conversion back to world coordinates.

[Initial water selection](../reverse-engineering/water-building-reachability-20261223.md#synchronous-water-layer-reads-during-initial-selection) includes paired mask, layer and tree reads and 30,000 original grid comparisons per profile.

[Ungated empty-ID ranking](../reverse-engineering/water-building-reachability-20261223.md#ungated-ranking-with-an-empty-primary-and-queue-target) covers Attacker priority, stable ties and 5,000 filtered original comparisons per profile.

[Initial selection return and priority controls](../reverse-engineering/water-building-reachability-20261223.md#initial-selection-return-and-priority-controls) compare stable priority under a bounded visibility search against repeated original subset ranking on both images.

## LOS fleet cost (2026-12-24)

Ubisoft original HasLOSTo and expansion ran offline with live single-player lookup tables and synthetic fleet inputs. See [measurements and scope](../reverse-engineering/projectile-terrain-visibility-20261215.md#offline-fleet-measurements-2026-12-24).

## Secondary sight (2026-12-24)

Paired original fire, stance search, rank and sight windows checked against Steam Binary Ninja working view and original PE files. The secondary loop consumes a pass on success or exhaustion, not after a fixed number of failed candidates. See [evidence and limits](../reverse-engineering/secondary-sight-20261224.md).

## Construction menu scope (2026-12-24)

Static Ubisoft audit of menu state, placement preview, list validation, BuildGameObject admission, [streets, trees, upgrades and blueprints](../reverse-engineering/construction-build-paths-20261224.md) and [island identity](../reverse-engineering/island-identity-20261224.md), with uniquely located Steam entries. Three retained saves were read. A single-player run on the Ubisoft build confirmed menu, preview, upgrade and island reads. No multiplayer or live Steam run. See [evidence and limits](../reverse-engineering/construction-menu-scope-20261224.md).

## Multiplayer mod comparison (2026-12-25)

Static paired audit of the shared mod list, the join popup and the checksum gate for "ready". Publishing, comparison and the success path of the mod switch ran offline from both executables on synthetic objects. No live lobby. See [evidence and limits](../reverse-engineering/multiplayer-mod-match-20261225.md).

## Region building index (2026-12-25)

Original builder and selector exercised offline on both builds with synthetic assets. The extra lists are private test data. Inline readers and lifetime across asset changes remain open. See the [paired evidence](../reverse-engineering/enum-profile-comparison.md#region-building-index).
