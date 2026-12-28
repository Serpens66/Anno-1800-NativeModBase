# Native reverse-engineering decisions

- For discovery, consult [Anno Asset Browser](../reference/anno-asset-browser.md) for engine maps, name indexes, field readers and cross-build candidates. From Native search `./Documentation/tools/asset_browser.ps1 twin --scope tools` or replace `twin` with a command. Omit `--scope tools` for a feature search across both documentation sets. Run [anno_research](../reference/anno-asset-browser.md#run-anno_research) via `./Documentation/tools/asset_browser.ps1 --research twin 0x140d590a0` (Ubisoft to Steam by default). Batch VAs. For fields use `tag`, then `schema`, then `writers` with `--span FIRST LAST`. Verify each candidate in the matching image before relying on it.
- Prefer correcting a defect at its verified source: the faulty predicate, transition, producer or owner of state. Trace the causal chain before selecting an interception point.
- Workarounds, consumer-side compensation and post-load/state repair are acceptable only when an evidence-based benefit/risk comparison establishes them as the most sensible solution. Document the alternatives, affected behavior, lifecycle/persistence/MP risks and reason for that choice. Ease of hooking or resemblance to another mod is not sufficient justification.
- User-provided root-cause explanations guide the investigation; verify their native control/state paths before implementing them. Do not silently substitute a different effect for the requested causal correction.
- For the DLC mine issue, the requested investigation is repeated DLC replacement during save loading despite the DLC already having been active. Inspect activation/load gating and saved state first. Do not replace this task with a post-load asset mutation or query fallback without the preceding comparison.
- Keep provisional policies and their trade-offs explicit. Flak targeting is a provisional feature; preserve documentation of the mortar-item problem and alternatives while investigating a more precise fix.
- These rules supplement, and do not weaken, the feature-specific Vanilla audit, native safety checklist and evidence requirements in the parent documentation instructions.

## Optional local shared tools and guidance

When useful, consult the AI Agent Tools entry point identified by the surrounding workspace AGENTS.md for general guidance, program notes and existing tools. This optional reference applies only when that local directory is accessible; it is not a prerequisite for cloud/GitHub-only chats. The project-specific instructions in this file remain unchanged.
