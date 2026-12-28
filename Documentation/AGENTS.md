# Native documentation instructions

- Read README.md, reference/coverage.md and reference/discrepancies.md before relying on a topic. This documentation is the maintained owner of native research and patching; it is independently usable without a modding repository checkout.
- Read reverse-engineering/AGENTS.md, reverse-engineering/native-safety.md and reverse-engineering/baseline/README.md for native work. Audit the exact feature/build before proposals, edits or dependent tests; retain unknown native contracts as unknown.
- Check the [Anno Asset Browser research guide](reference/anno-asset-browser.md) for relevant external sources and tools. From Native use `./Documentation/tools/asset_browser.ps1 FreeAreaType --links` with the feature term. For [compiled queries](reference/anno-asset-browser.md#run-anno_research), use the same launcher with `--research tag FreeAreaType`, `--research callers 0x140d590a0` or `--research benchmark`. Use `--changes` to read the latest relevant report and check its revision range. See [the benchmark sources](tests/asset_browser_pairs.md) for per-pair expectations. Preserve exceptions when comparing updates. Cite the upstream commit and section, preserve uncertainty and independently verify evidence before updating our contracts.
- Use setup.md and workflow.md. Source binaries/game data are user supplied. Resolve local paths through ignored local.json and tools/workspace_paths.py; no personal paths in active portable commands.
- Preserve evidence qualifications, raw receipts, historical source bytes, KIT IDs and timestamps. Do not silently repin old source hashes after moving files. Native ownership and activation are not gameplay, persistence or multiplayer certification.
- NativeModBase is independent of NativeFixes. Separate physical hook ownership from consumer decisions, and test multiple unrelated consumers, incomplete capabilities and unsupported profiles. Built-in events stay value-only. SDK 4 generic listeners may explicitly borrow particular pointer slots. Record the lifetime, thread, extent, mutation and ownership contract for each target. Trampolines stay private.
- Keep new text UTF-8/CRLF and preserve existing encoding. Generated references/builds/databases stay under ignored out/. Historical .source files are exact, non-rendered snapshots, not active instructions.
- Keep generated output small. At the end of a task or an abandoned run, check dependencies, record reusable findings and how to regenerate needed outputs, then delete unneeded generated files. Follow [the retention guidance](maintenance.md#retained-local-output) for evidence and reference inputs.
- Validation must be read-only. Document reusable corrections in the relevant chapter plus coverage/discrepancies. No game installation, commits/publication, downloads or external messages are implied by local research.

- In the managed workspace, create task-specific mod drafts and test artifacts under `ModDrafts`. Keep verified Vanilla findings in this documentation and use the owning mod folder for mod-specific documentation.

When a verified field changes, check its canonical layout record in the local Native repository if present. Research prose and immutable receipts document evidence. Do not copy a second editable SDK table into this knowledge base. Keep this documentation usable independently.

## Optional local shared tools and guidance

When useful, consult the AI Agent Tools entry point identified by the surrounding workspace AGENTS.md for general guidance, program notes and existing tools. This optional reference applies only when that local directory is accessible; it is not a prerequisite for cloud/GitHub-only chats. The project-specific instructions in this file remain unchanged.
