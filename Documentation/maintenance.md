# Native knowledge maintenance

Native/Documentation owns the maintained native knowledge. Update the relevant topic once, with exact input identity, audit scope, evidence tier and limitations; link the earlier finding when correcting it. Update coverage/discrepancies when scope changes.

Preserve dated receipts, hashes, source IDs, tool versions and original test certainty. A moved path is not a new binary identity or proof of portability. Keep pinned source chapters and compact machine evidence exact; preserve later corrections separately when a historical hash must remain verifiable. Do not silently update a receipt's expected digest to accept drift.

## Retained local output

Review generated output when work ends or a run is abandoned. Record findings with source identities, verification limits and any steps needed to regenerate output. Remove obsolete caches, build outputs and verified duplicate copies after checking for active consumers. Retain exact receipts, source snapshots and irreplaceable evidence. Keep `out/native-reference` and `out/modder-tools` as protected inputs. Ghidra's internal database generations belong to the imported project. Count shared NTFS hardlinks once when evaluating potential disk savings.

The retained native baseline keeps its selection pointer, generation manifests and hash-checked JSONL records. Historical receipts cite specific generations. The derived SQLite file can be recreated on demand using [the baseline recovery commands](reverse-engineering/baseline/README.md#restore-the-retained-sqlite-index).

The 2026-12-13 architecture runs recorded 11 passing suites for the host, 11 for the isolated host and 13 for the integration build. They exercised process ownership, callback isolation and SDK-only consumer integration. They established offline behavior. The [separation receipt](reference/native-separation-validation.json) and local `out/architecture-validation.json` retain the test and provenance details. Reconfigure a fresh build after relocation. The old caches contain absolute paths from their original environment.

Exact mixed/contextual source bytes are archived under history/ as .source files. They are provenance, not active instructions. Their former paths and digests are recorded in reference/relocation-20261213.json. Current tools resolve historical source identities through explicit aliases, not by requiring another checkout.

Run read-only documentation and native-tool checks, plus tests relevant to the change. Source checks, model tests, original-code execution and live game/save/MP evidence stay separate. No commit, publication, synchronization or game installation is implicit.

When citing a sibling repository, include its verified public repository/file link so readers do not need the local workspace. Keep local paths where tools need them. Prefer pinned revisions for evidence; identify private/unpublished inputs explicitly and preserve historical receipts. Current public mappings are maintained in [the reference map](reference/public-repositories.md).
