# Native workflow

1. Identify the concrete failure, game build/storefront, DLC, current data, participants/session, reproduction and control case. Complete [feature-specific research](foundations/vanilla-research.md).
2. Read the original [native audit and baseline](reverse-engineering/baseline/README.md). Trace the relevant caller/ABI, fields, state writers, alternatives and downstream consumers. Report missing contracts explicitly.
3. Prefer correction at the faulty producer or state decision. Compare workaround benefits and lifecycle/persistence/MP risks under [decision rules](reverse-engineering/AGENTS.md).
4. Keep host-owned hooks/native operations separate from consumer decisions. Declare capabilities and physical ownership; preserve original calls and error states. Apply [safety gates](reverse-engineering/native-safety.md).
5. Validate structure and both exact profiles offline, inject meaningful failure cases, test unrelated consumers independently and preserve actual logs. A static match or successful registration is not live activation or a fixed bug.
6. Stage only validated local artifacts in ignored output. Live game/save/multiplayer tests, installation and publication are distinct authorized steps. Record unresolved gates rather than broadening completion claims.

For discovery during steps 1 and 2, check [Anno Asset Browser maps and analysis tools](reference/anno-asset-browser.md). Use [anno_research examples and measured limits](reference/anno-asset-browser.md#run-anno_research) for paired builds, direct callers and XML readers. To compare native readers with real saves, FileDB documents, islands or UI files, use the [Anno Toolbox readers](reference/anno-toolbox.md). Record relevant leads separately from verified results.

Maintain findings through [maintenance](maintenance.md); use [native contract](templates/native-contract.md) and [finding record](templates/finding.md) checklists. Historical native receipts remain immutable and byte-bound.
