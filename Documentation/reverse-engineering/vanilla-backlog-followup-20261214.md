# Additional Vanilla bug systems, 2026-12-14

This documentation-only continuation investigates the reports outside the earlier [NativeFixes implementation review](nativefixes-vanilla-review-20261214.md). It adds native functions, argument/state relationships, serialization and error/alternative branches to the baseline. The implementation chat owns mod corrections; this research changed no mod, host, INI or game/save file.

The new results are exact-build **static evidence**, with Binary Ninja Pseudo C/SSA where available and independent instruction checks. They narrow potential faults without promoting every unclosed contract to a confirmed bug. Read each chapter's exact input hashes and Ubisoft/Steam scope; paired executable identities do not automatically make all new semantics cross-build.

## Report map and new results

| Report | New maintained evidence | What remains unknown |
| --- | --- | --- |
| **2. Pirate resettlement failures** | [Comeback state/quests](vanilla-pirate-comeback-20261214.md): saved timer/deadline/quest values, participant War filter, quest-end branch to resettle or rearm, and native presence/event path. | The actual load-time quest abort and surviving fleet state; normal war-fleet/sale-ship counters and AI handoff. |
| **3. Pirate attack/avoidance loop** | The [earlier Blake audit](vanilla-pirate-bug-followup.md#blake-harbour-and-harlows-attack) remains the owning evidence: saved attack waypoints reach nominal firing distance, while squad flee and ship attack states can coexist. This pass does not assert a new causal closure for that task chain. | Persistent versus transient handoff, abandonment/reacquisition, actual danger contribution and per-ship command invalidation. Comeback or LOS findings do not solve this automatically. |
| **4. Ceasefire price/progression** | [Price producer](vanilla-pirate-systems-20261214.md): active XML coefficients, deficit-to-currency formula, preferred upward rounding, company Level read from the negotiation recipient, plus shared normal-gift converter. | Pirate Level evolution, all deficit modifiers, complete button/direction mapping and final quote/debit/restore/MP behavior. |
| **5. First autosave** | [Request/event/snapshot order](vanilla-first-autosave-20261214.md): immediate request before MetaGameLoaded, snapshot after synchronous callbacks, separate periodic-interval path, retained request readiness/publication stages. | One concrete missing state owner and matched first/stable/load observation. Delayed startup work is not automatically completed by the loaded event. |
| **6. Large-island flicker** | [Terrain/cache and shadow audit](vanilla-render-state-20261214.md): TMC pending/outstanding-request chain, conditional80MiB byte accounting/eviction and conditional shadow history swap. | Failing-frame correlation, resource/cancellation ownership, effective cache-factor consumers and session-reset cause. The80MiB value is not a proved VRAM limit. |
| **7. Black/coloured world or portraits** | [Render-context lifecycle](vanilla-render-state-20261214.md#alternate-render-context-changes-the-shadow-path): concrete writer/reset and consumers change shadow work/history for alternate targets; an actual caller is an impostor atlas. | Newspaper/portrait target join, retained-invalid-state/resource failure and the reported recovery on session switch. A shared cause with report6 is not proved. |
| **8. Hotel attractiveness happiness extremes** | [Formula and persisted state](vanilla-tourism-spawn-20261214.md): actual hotel cache/area-manager chain, current-versus-required attractiveness levels, balancing factor and serialized manager fields. | The reported failing save's first divergent value, invalid-index reachability, restore/recompute timing and final UI path. Ordinary high island attractiveness alone is insufficient to explain ±90000. |
| **12. Quest spawn near water Kontor** | [Spawn provider selection](vanilla-tourism-spawn-20261214.md): XML/parser/request/native position lookup chain, runtime enum distinction and automatic versus explicit provider masks. | Selected automatic provider, rejected candidate geometry/reachability, failure and retry for a specific affected quest. Empty XML defaults do not prove an explicit universal Land mask. |

Reports1/9/10/11/13 and optional DLC ore persistence remain in the earlier implementation-oriented review and later corrections linked there. This page does not expand NativeFixes' advertised coverage or choose new gameplay policy.

## Important refinements to earlier assumptions

**Pirate comeback information is serialized.** The current Pirate codec saves `ComebackQuestIDs`, `ComebackAt`, `ComebackTimer`, Kontor and presence/message state. Its quest values originate from runtime quest `+238`, a different identity from configured asset GUIDs. A matching quest-end callback clears its stored list before branching on the resolved quest state; a non4 state can rearm the deadline. The actual reload-abort producer and ship lifetime remain the missing causal join.

**The price growth coefficient is active.** The inspected initial counterproposal calls the shared gift converter with recipient participant and GiftSize8. Its scaling Level is the recipient's population/company MetaProfile.Level, not simply the human's highest population-tier ProgressLevel. Rounding can hide small input changes. The screenshot comparison does not isolate those operands.

**Autosave request time is not capture time.** On the audited ordinary path, subscribing synchronous startup changes to MetaGameLoaded is different from scheduling future actions from that callback. The first request does not go through the periodic interval branch, so changing that interval is not evidence that the first capture moved. Filename numbering and an AutoSave metadata flag are not initialization-completion evidence.

**Four rendering quantities have different owners.** The three-request throttle, conditional80MiB terrain accounting target, quality cache-factor settings and four-cascade shadow macro are separate contracts. None proves an island-count limit or a portrait/news-related resource failure. The alternate render context also serves impostor rendering and normally has an observed clear path.

**Hotel effect and island total are different values.** The effect uses an attractiveness **level difference**, then a balancing factor, through a cache/area-manager path. The inspected unmodified Moderate balancing and valid level/requirement state bound this contribution to **-48..+48**. A high raw island attractiveness total is therefore not a sufficient explanation of an extreme hotel effect. Saved derived fields and the recomputation order are now concrete audit targets. A retained index is read before a later bounds check, but no ordinary unchanged-Vanilla sequence producing an invalid index has been demonstrated.

**SpawnAreaType omission is not an explicit land-only value.** The verified XML default is empty, and native position selection has automatic-provider behavior as well as a supplied mask. A water-Kontor report must be joined to the exact quest, native provider choice and candidate rejection. Changing content rules without that join can change intended quest placement rather than repair a demonstrated engine fault.

## Functions and relationships for later chats

Use the chapter tables for exact RVAs and ABI/field widths. The reusable producer-to-consumer chains now include:

- Pirate config delay → simulation deadline → scheduled quest/trigger dispatch → participant relation/treaty filter → returned runtime quest values → quest-end callback → resettle/rearm and presence event.
- Negotiation evaluation deficit → recipient component/profile Level → XML gift coefficient → float power/conversion/preferred rounding → initial amount range; existing-clause consumption remains a mutating operation.
- Fresh-world marker/readiness → pending retained save request → synchronous loaded subscribers → snapshot admission/serialization → readiness flags → compression/submission.
- Terrain lookup/request → pending/count → completion/accounting → eligible eviction/retirement; render begin context → shadow pass/history gates → stage end/swap → context clear.
- Island attractiveness total → native attractiveness level → required level/city-size state → balanced happiness contribution → area summary → residence category cache → tooltip query.
- QuestSpawnArea/parser mask and anchor → constructed request → native GetPositions → automatic or explicit candidate providers; placement success is later than request construction.

These are semantic chapters with receipts, not newly exported callable APIs. No arbitrary game pointers, permissive hooks or runtime annotations are introduced. The curated catalogue's inventory count is unchanged; text search and the chapter entry links expose these deeper contracts without a needless whole-game reindex.

## Evidence and validation

Each topic links a compact JSON receipt in `Documentation/reference`, pinning executable/data identity, selected instruction/data witnesses and actual export completeness/limits. Generated tools, request logs and raw exports stay in the task's `ModDrafts/.../out/`, without another executable/database copy. Prior receipts and source snapshots are preserved.

The [dated validation receipt](../reference/validation/vanilla-backlog-20261214.json) records checks performed for these additions. No game/save/multiplayer claim follows from documentation, static decoding or a successful tool call. Any future concrete correction must complete the remaining feature-specific audit and its relevant acceptance checks.
