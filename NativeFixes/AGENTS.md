# NativeFixes instructions

- First read the repository-root [required host/consumer boundaries](../AGENTS.md#required-host-and-consumer-boundaries). NativeFixes has no privileged host access: the same public capability, snapshot, composition and failure contracts apply to it and every other consumer. Missing SDK functionality requires an audited host extension, not a private fallback patch.
- Read and follow [native reverse-engineering decisions](../Documentation/reverse-engineering/AGENTS.md), [native safety](../Documentation/reverse-engineering/native-safety.md) and [NativeModBase development instructions](../NativeModBase/AGENTS.md).
- This project consumes NativeModBase. Do not install hooks, scan signatures, encode EXE RVAs/native object layouts, load a second host or write game memory here. Request typed capabilities and contribute documented decisions through the versioned C API.
- Keep fix policies independent and explicit about their intended scope. Use the base's build/capability information, not storefront guesses. An unavailable or incompatible capability must be reported, not replaced by a private detour.
- Correct verified root causes. Compensating or post-load repairs require the benefit/risk comparison specified above. Preserve original call/side-effect ownership in NativeModBase.
- Text is UTF-8/CRLF; keep build outputs in the configured ignored Documentation output directory. No installation, commit or publication without authorization.

## Optional local shared tools and guidance

When useful, consult [AI Agent Tools](<D:/CDesktopLink/Unterlagen/AI Agent Tools/AGENTS.md>) for general guidance, program notes and existing tools. This optional reference applies only when that local directory is accessible; it is not a prerequisite for cloud/GitHub-only chats. The project-specific instructions in this file remain unchanged.
