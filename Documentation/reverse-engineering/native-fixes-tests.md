# NativeFixes open problems, alternatives and test plan

## SDK 4 offline review

NativeModBase 0.7.0 introduces per-listener access to borrowed pointer slots in generic calls. NativeFixes 0.2.0 uses only typed capabilities. The MSVC x64 Release native_release runs passed 42 tests with only the host sources and 56 with both optional projects. Both runs included the existing Ubisoft 34203 and Steam 34201 offline profiles. NativeFixes passed 13 tests against the staged standalone SDK. Anno1800Types passed its independent C++17 test. The diagnostic trace target built. The packaged C ABI sizes and C++17 examples were also checked together with synthetic profile-bound reads and writes.

In NativeModBase/tests/shared, generic_mod.cpp exercises opted-in and masked DLLs in both orders. The objects mode in generic_proof.cpp checks nulls, replacement, vetoes, live object mutation, invalid metadata, scalar mask rejection, per-listener projections, overlapping writer reports and fault counts. Independent review identified a helper reporting success without skip permission. SDK helpers now check permissions locally and the host validates metadata and edits independently. Regression cases cover missing permissions and preservation of the first veto. The earlier reviews below refer to previous ABIs.

Direct writes cannot be rolled back. Masking protects the callback interface only. Slot warnings cannot catch every alias or establish semantic compatibility. No new game class, field, target or gameplay behavior was inferred. Runtime validity of borrowed objects, real game startup, saves and multiplayer remain unverified for this build.

## SDK 3 offline review

NativeModBase 0.6.0 uses the pinned MinHook backend and statically linked libffi 3.4.8. The local MSVC 19.41 x64 Release native_release runs passed 41 tests from an isolated host source tree and 54 including NativeFixes. Both used the Ubisoft 34203 and Steam 34201 offline inputs. The separate trace target built. The earlier SDK 2 results below are historical.

NativeModBase/tests/shared/generic_proof.cpp and generic_mod.cpp exercise two separate SDK DLLs individually and together in both orders across 48 controlled entries. Cases include integer widths, void, bool, floating-point, seven mixed arguments, pointer preservation and rejected edits, vetoes and conflicting layouts. The compact suite in proof.cpp calls 65 simultaneous targets, including a mixed generic/compact site. TooShort in targets.asm produces a real unsupported-function failure before queueing. The fixture verifies group rejection and survival of a peer. This does not simulate an uncertain partial backend installation. Such a failure still disables the batch. The module and policy suites check rejected group diagnostics and publication. Profile tests check built-in reservations independently of preparation.

A separate local adapter microbenchmark (ModDrafts/NmbAdapterComparison/out/compare_static.cpp and results_static.txt, outside the checkout) used MSVC /O2, 10,000 warmups and 11 rotating rounds of 200,000 calls. Median nanoseconds for compiled C++ versus a closure with ffi_call were 5.28 vs 20.54 for int32, 5.87 vs 28.17 for seven mixed arguments, 4.09 vs 18.96 for void, 5.22 vs 19.67 for uint64, 5.66 vs 22.56 for int8 and 5.65 vs 27.20 for float. These figures exclude the dispatcher, backend installation and game. The host retains compact fast paths. Describing additional scalar layouts in the SDK leaves lifetime, pointer isolation and original invocation under host control.

No new game targets were introduced. These fixtures establish neither a particular game ABI nor performance under load. Every real target still needs its own build and caller audit. Live startup, concurrency with external modifications, gameplay, saves and multiplayer remain unverified for this revision.

This plan accompanies the [shared native contracts](native-fixes.md). The user clarified that the current task is the correct host/consumer structure, not completion of every fix. Policies/adapters are developmental, and no table below implies a passed game test. Follow [root-cause decision rules](AGENTS.md): prefer the faulty producer/state decision; justify a workaround only by an evidence-based benefit/risk comparison.

## SDK 2 offline review

The local Win64 Release build used MSVC 19.41 and the pinned, hardened MinHook backend. The standalone host passed 32 configured tests with no consumer checkout. The repository build passed 45 including the same 32. Both used the Ubisoft 34203 and Steam 34201 offline inputs. Run the existing native_release target with both profile paths for each configuration. The optional trace target also built separately.

Nine shared-detour cases in NativeModBase/tests/shared use a controlled executable test image and separate DLLs. They cover individual and reversed participant order, two distinct entries with the same signature, void calls, replacement and original paths, recursion and concurrency, conflicting contracts, reserved ranges, capacity and grouped activation. The module-loader suite covers migrated observational subscriptions and isolated payload mutation. See the [host contract](native-fixes.md) for ownership.

No new game function is certified by this fixture. A matching descriptor cannot establish ABI semantics, safe omission of side effects, compatibility with foreign writes after activation, multiplayer determinism or safe unload. The initial limits are 32 sites per signature, 64 participants per site and 16 callback frames. The test image uses the two supported integer signatures. No game installation, game launch or save round trip in the live application was performed for this SDK review.

## Architecture and host gates

| Area | Structural/offline assertions | Remaining runtime cases |
| --- | --- | --- |
| Profile and SDK | Exact Ubisoft/Steam hashes; wrong/unknown identity; null image; modified entry/helper/caller; loaded-byte validation repeated after module initialization. SDK reports actual profile, hash, version, capabilities and evidence. | Real ASLR process initialization, other hook providers modifying bytes, second-start behavior and actual Steam bootstrap. |
| Hook ownership | One base creates each interception; consumers contain no native detours/addresses. Disabled MinHook creation decodes real entries without writing them. Inventory includes every service target. | Concurrent thread creation/exit during activation, unwind/exception traversal through trampolines, debugger/other native tools and restart after failure. |
| Failure handling | Inject snapshot/open/suspend/context/set-context/protection/cache/resume failures into the actual generated dependency. No allocation/open after suspension starts. Report errors, resume owned handles and retain potentially reachable code. | A fully certified rollback is not provided. A moved instruction pointer may still enter an equivalent original-code trampoline after a failed transaction; do not free it. Windows thread creation after snapshot is outside the static guarantee. |
| Module transactions | Actual DLL loading: wrong ABI, missing export, duplicate ID, duplicate observer/policy IDs, duplicate hook, partial/throwing init; rejected callback rollback and unload; accepted code retained. | Worker/resource cleanup is a module contract, not a native sandbox. Do not start workers during provisional registration. Memory corruption/SEH is not made safe by catching C++ exceptions. |
| Composition | Two independent consumers, reversed discovery order, stable module-ID execution, NONE versus DENY, invalid votes, exceptions, immutable scalar facts and once-only state effect. | Conflicting value replacement needs a separate exclusive contract; no last-writer-wins API. Arbitrary external patches remain outside compatibility promises. |
| Activation/lifetime | No callbacks before publication or after failed activation; original-only wrapper paths before delivery is enabled; missing capability rejects its feature group; unrequested hooks remain disabled. | Real reload/session/participant transitions, accepted modules for process lifetime, no hot unload or runtime registry mutation. |

Run the CMake/CTest suite against both retained EXEs; native_release requires both inputs and passing configured tests before staging. Missing tests/inputs remain pending. A staging artifact is not a tested gameplay release.

## Blueprint target, strength and danger

Problem: native target/strength paths did not exclude all blueprint-bit objects. Danger activation must suppress a blueprint at its producer while preserving the native removal and re-registration lifecycle. State20 and21 are blueprint-bit encodings; normal20 already has active low bit clear. Event7 reevaluates activation even when21 becomes1.

Tests to perform in both games: build/place20 and21 cases; observe target eligibility, strength contribution and danger registration separately; convert to real building, pause/unpause, force update, demolish, change owner/participant, save/reload and switch sessions. Confirm recorded danger cells remove once, inactive repeats do not subtract twice and the finished building registers again. Compare normal buildings/ships and different participants.

Broad capabilities also serve non-AI callers. Exercise the damageable visitor and other strength users; do not assume the event is AI-only. A narrower AI-only policy would need caller classification rather than an arbitrary address guess. Adapter tests preserve original calls, argument widths, nonzero padding, LastError, negative-zero output and inactive delivery. Full loaded spans must be ASLR-independent or handle base relocations explicitly.

## Grouped status-effect chains

Problem: the same-group/different-current-effect impact transition ends an effect and appends a new chain but retains the old chain entry. The current bounded adapter retires that entry at the source transition, after native EndStep side effects and only at the two audited callers. This avoids delayed GUID0/duration0 neutralization.

Tests: current-step0 and later steps; same-effect timer refresh; group0 append unchanged; first/middle/last/single vector erase; nonzero group/index padding; multiple surrounding chains; repeated hits in one tick; two modules requesting retirement; callback exception/NONE; ticker/clear-all EndStep calls outside the replacement guards. Verify each buffer has one owner/destruction and effects/feedback occur once. Real fixtures include flyers/care packages and grouped/ungrouped torpedoes, followed by save/reload and removal of the mod.

Alternative: alter the impact producer's replacement transaction directly. A shared EndStep hook with exact caller guards currently reaches the same transition without a private inline patch. A general erase from every EndStep is invalid because ticker and clear-all have their own ownership progression. Persistence and MP remain unverified.

## Line of sight

The reported symptom is a retained obstructed target. Both native firing routes already check candidate-owned LOS. Compare the default Vanilla path against the optional reverse query at the primary getter. Record both owners, cache changes, primary result, scheduled fallback and actual launch independently. A null result leaves the stored target and orders intact. See [offline controls](nativefixes-los-controls.md).

Tests: static pirate gun/tower versus a target moving behind terrain, visible alternative target, explicit commanded target, return to visibility, open sea and stationary/mobile shooters. Preserve the native Walking shortcut; do not replace it in a fake model with terrain-only rejection. Test data mods/items with ranges beyond the native visibility-cache radius, including upgraded effective ranges, so lack of cache coverage is not mistaken for a proven mountain block.

Possible later extension: retarget to another visible unit. This requires a separate queue/stance/tracking contract. Native SetPrimary clears more than one pointer and can issue messages; the former patch's forced target clearing is not an established safe improvement.

## Flak and item attacks (provisional)

Problem: group orders can bypass native targeted CanAttack. Current optional policy checks native Flak/HunterAirship type and table-driven eligibility before queue mutation. It can prevent useful orders involving mortar items. The effect on separate special actions remains unverified. Keep this explicit and opt-in.

Tests: individual/group/AI orders; Flak, HunterAirship and ordinary ships; air/ground/harbour/mine targets; valid/invalid/empty handles and clear-target commands; invalid type/validity padding; modified CanAttack table; diplomacy/ruins/deleted targets; mortar and other attack-providing items. Verify rejected orders preserve earlier native order/target state and original accepted calls occur once.

Possible better corrections: select/validate the actual usable weapon or item attack; fix fleet-order distribution without forbidding all non-air item targets; enforce the appropriate check at the attack producer. Each needs its own native capability contract and expected item behavior. The current basic-type restriction is not declared final.

## Attack notifications

Confirmed offline: jump-target equality rejects changed XYZ for the same object/session. The adapter scopes actual attack consumption, normalizes only the comparison-local right view when policy requests stable identity and lets the native matcher/cooldown decide. It does not impose a new minute timer or persist state across worlds.

Tests: same OID/session moving versus stationary; changed OID/session/string/type/flags must still fail; zero/invalid OID, NaN/infinite positions, explicit native bypass, unrelated notification/caller, nested consumption and no policy. Verify source/target notification bytes and real jump destinations remain untouched. Existing original-code tests exercise both EXEs; add heap-backed/inline string cases before broad claims about every representation.

Live controls: ordinary war versus Pirate Flag outside war, ships versus buildings, same/different victims and participants, queued versus immediate delivery, settings/audio, clock speed/pause, save/world replacement. Count damage events, dispatch attempts, accepted entries, visible notifications and voice lines separately. The payload recipient is not an island ID. Building duration0 is still0; adding a minimum would be a distinct optional feature with its own design. If moving-target matching is not the observed cause, trace the next actual difference instead of broadening suppression.

## Pirate/Archibald loop (research only)

Vanilla pirate profiles73/76 already enable SkipTargetWhenInHarbourArea. Both selection paths honor harbour classification, which depends on a nearby eligible harbour building and positive defence strength. The old candidate hook occurs before the selected squad's firing envelope is known. A positive target danger cell proves neither a harbour nor inability to attack from outside it.

Capture a failing scene with target OID, classification result, recognised guards/strength, chosen attackers/ranges, desired firing position, danger layer/mode, path result and repeated task transitions. Controls: NPC/player harbour, target just inside/outside, long-range attack, mixed fleet, moving target, neutral/hostile towers and normal reachable targets.

Candidate source corrections after evidence: fix incorrect NPC harbour classification; correct reachable firing-position/path-to-order transition; or fix failure/retarget state that recreates a non-progressing task. None is selected yet. A global positive-cell veto is a workaround requiring separate benefit/risk justification and cannot be advertised as the original bug's correction.

## DLC mines and ChangeMine (research only)

The user's reload explanation led to a confirmed separate post-load tail jump into replacement. Do not patch the already guarded explicit activation handler. Do not skip the full post-load handler: preceding partner reconstruction is required. The replacement pass both materializes saved mappings and considers weighted choices for newly active DLCs; entering it does not prove a reroll.

Use three disposable copies: before ChangeMine, after successful ChangeMine and save, and after reloading that copy. For the same DLC-derived and ordinary control slot, compare full OID, live/saved asset GUID, ReplacedDLCSlots entry, ReplacedDLCSlotsActiveDLCs membership and any deliberate-override record. Observe activation, post-load, materialization, weighted selection and AssetSwap callers separately. Keep the actual ChangeMine producer distinct from generic ChangeGUID message handlers.

Controls: new world with DLC already selected; ordinary reload without research; activate24962 on an existing save; add24963 later; repeated reloads/session switches; normal/DLC-derived slots; quest102988 jump-to; valid registration and counts after every transition.

| Result | Source correction to audit next |
| --- | --- |
| Saved deliberate override exists but stale replacement wins during reconstruction | Give verified override precedence at materialization while preserving untouched map-backed deposits. |
| ChangeMine only changes live identity and not the authoritative saved map | Correct the ChangeMine write transaction, including rollback/counters/save ownership; let native reload consume that record. |
| Already-active membership is wrong and weighted selection actually runs again | Correct only that new-activation decision, including OrDLC cases. |
| Native map-backed deposits need reconstruction on first/repeated load | Preserve this materialization; no blanket reload skip or process-global once marker. |

These are alternatives, not selected fixes. No post-load asset walker, quest-filter fallback or global skip is installed by the current architecture.
