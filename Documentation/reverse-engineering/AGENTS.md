# Native reverse-engineering decisions

- Prefer correcting a defect at its verified source: the faulty predicate, transition, producer or owner of state. Trace the causal chain before selecting an interception point.
- Workarounds, consumer-side compensation and post-load/state repair are acceptable only when an evidence-based benefit/risk comparison establishes them as the most sensible solution. Document the alternatives, affected behavior, lifecycle/persistence/MP risks and reason for that choice. Ease of hooking or resemblance to another mod is not sufficient justification.
- User-provided root-cause explanations guide the investigation; verify their native control/state paths before implementing them. Do not silently substitute a different effect for the requested causal correction.
- For the DLC mine issue, the requested investigation is repeated DLC replacement during save loading despite the DLC already having been active. Inspect activation/load gating and saved state first. Do not replace this task with a post-load asset mutation or query fallback without the preceding comparison.
- Keep provisional policies and their trade-offs explicit. Flak targeting is a provisional feature; preserve documentation of the mortar-item problem and alternatives while investigating a more precise fix.
- These rules supplement, and do not weaken, the feature-specific Vanilla audit, native safety checklist and evidence requirements in the parent documentation instructions.
