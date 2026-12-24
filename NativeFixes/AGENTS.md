# NativeFixes instructions

- First read the repository-root [required host/consumer boundaries](../AGENTS.md#required-host-and-consumer-boundaries). NativeFixes has no privileged host access: the same public capability, snapshot, composition and failure contracts apply to it and every other consumer. SDK 4 permits other consumers to opt into direct object access. Check unchanged snapshot value types against the shared catalog at compile time in integrated builds. Preserve independent SDK-only builds. Keep NativeFixes on typed snapshots and fixed host operations for the existing features. A new feature requiring object access needs its own audited contract and explicit permission scope.
- Read and follow [native reverse-engineering decisions](../Documentation/reverse-engineering/AGENTS.md), [native safety](../Documentation/reverse-engineering/native-safety.md) and [NativeModBase development instructions](../NativeModBase/AGENTS.md).
- This project consumes the NativeModBase ABI 4 public SDK. Verify the module against mock hosts with and without the optional generic detour entry. Do not install hooks, scan signatures, encode EXE RVAs/native object layouts, load a second host or write game memory here. Request typed capabilities and contribute documented decisions through the versioned C API.
- Keep fix policies independent and explicit about their intended scope. Use the base's build/capability information, not storefront guesses. An unavailable or incompatible capability must be reported, not replaced by a private detour.
- Read the [decision register](docs/review.md) before reviewing or changing any option. Update its decision, rationale, evidence and remaining tests after each change. An opt-in default does not establish an accepted exception.
- Correct verified root causes. Compensating or post-load repairs require the benefit/risk comparison specified above. Preserve original call/side-effect ownership in NativeModBase.
- Text is UTF-8/CRLF; keep build outputs in the configured ignored Documentation output directory. Mod installation and testing are pre-authorized under the [project rules](../AGENTS.md). Commits and publication still require authorization.

## Optional local shared tools and guidance

When useful, consult [AI Agent Tools](<D:/CDesktopLink/Unterlagen/AI Agent Tools/AGENTS.md>) for general guidance, program notes and existing tools. This optional reference applies only when that local directory is accessible; it is not a prerequisite for cloud/GitHub-only chats. The project-specific instructions in this file remain unchanged.
