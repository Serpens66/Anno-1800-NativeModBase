# NativeModBase development instructions

These instructions apply to this directory and its descendants, including future native fix and observer modules.

- First read the repository-root [required host/consumer boundaries and verification rules](../AGENTS.md#required-host-and-consumer-boundaries). They apply to every provider, SDK change, fixture, build and package; a successful NativeFixes integration cannot replace generic host acceptance.

- Use the [NativeModBase development guide](../Documentation/reverse-engineering/native-modbase-development.md) for hook ownership, build-specific addresses, patch conflicts and public SDK changes.

- Follow the [native reverse-engineering decision rules](../Documentation/reverse-engineering/AGENTS.md): prefer correcting verified root causes; use workarounds or post-load repairs only when a documented benefit/risk comparison establishes them as the most sensible solution. Verify user-provided causal explanations before implementation.

- Before reviewing, planning or changing native code, read [native safety and release gates](../Documentation/reverse-engineering/native-safety.md) and the [native baseline](../Documentation/reverse-engineering/baseline/README.md). The safety chapter is the maintained checklist; do not copy it into a second handbook.
- Complete the existing feature-specific Vanilla audit before game-dependent decisions. A signature hit, simulation or historical dossier does not replace the target-build parameter/state/consumer audit.
- Preserve the exact executable identity gate and loaded-byte checks. Supporting another build requires its own audited profile; never relax the gate because signatures match.
- Use the existing hook library and review its pinned implementation and failure behavior. Do not introduce a handwritten trampoline, thread-suspension loop or memory writer without an explicit design review and user approval for a broad replacement.
- Keep migrated observer events read-only in the unified SDK. Preserve existing reductions and once-only operations. Shared entries may only use the audited signature and value operations in [SDK 4](docs/shared-hooks.md). Adding another mutation, original-call suppression or gameplay feature requires explicit feature authorization plus its own native contract and API design; only generic callbacks may request borrowed addresses for declared slots. Use the narrowest access, test redaction between listeners and distinguish object mutation from replacing the pointer. No consumer gets a trampoline. Test without Anno1800Types present.
- NativeModBase must configure/build/test/package with no NativeFixes checkout. Keep optional integration at repository level. Prepare only each capability's own dependencies, register physical hooks explicitly and create only requested hooks. Deduplicate identical ownership and reject conflicts before writes; claim process-wide ownership before registration. Test independent consumers and isolated payload mutation/re-entry handling.
- Every native change must address the applicable safety checklist and retain a review record of evidence, tests, unsupported cases and open gates. Mark a gate not applicable only with a reason; unavailable evidence is pending, never passed.
- Do not claim atomic installation, safe unload, save compatibility, multiplayer support or a completed fix from successful loading or model tests alone. Report the exact evidence tier and unresolved failure paths.
- Keep initialization completion distinct from initialization started, publish shared state with synchronization, and define the lifetime/reset of every cache or cooldown. Match every native field's width, signedness and layout; exercise padding in layout tests.
- Preserve existing encoding, CRLF, structure and useful comments. Keep build/research outputs under the configured ignored Documentation output directory. Mod installation and testing are pre-authorized under the [project rules](../AGENTS.md). Commits and publication still require authorization.

## Optional local shared tools and guidance

When useful, consult [AI Agent Tools](<D:/CDesktopLink/Unterlagen/AI Agent Tools/AGENTS.md>) for general guidance, program notes and existing tools. This optional reference applies only when that local directory is accessible; it is not a prerequisite for cloud/GitHub-only chats. The project-specific instructions in this file remain unchanged.

Shared game field offsets belong in layouts/*.def. Use anno1800::game descriptors via layouts/offsets.h in production. This aliases the common catalog in integrated builds and exposes the same .offset from Both records in standalone builds. Keep code addresses and executable checks profile-specific. Keep independently checked expected bytes and test fixtures separate. Regenerate the optional Anno1800Types snapshot from the full repository whenever these records or profiles.h change. A standalone host requires neither the generator nor its output.
