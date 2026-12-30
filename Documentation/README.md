# Native Anno 1800 research and patching

This independent knowledge base owns executable/DLL analysis, ABI/layout contracts, native hooks and native consumer modules. Read [instructions](AGENTS.md), [coverage](reference/coverage.md), [discrepancies](reference/discrepancies.md) and [maintenance](maintenance.md). Repository prose is English; user-facing replies follow the user's language.

Public entry points: [repository](https://github.com/Serpens66/Anno-1800-NativeModBase), [this documentation on GitHub](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/Documentation/README.md), and [public repository/reference map](reference/public-repositories.md). Relative links within this checkout remain usable offline.

## Start here

1. Configure your own [local sources and tools](setup.md), then follow the [native workflow](workflow.md).
2. Match the executable identity and complete the [feature audit](foundations/vanilla-research.md) before choosing a native intervention.
3. Use the [native baseline](reverse-engineering/baseline/README.md), [system dossiers](reverse-engineering/baseline/game-systems.md) and original topic audits. Structural indexes and signatures are discovery aids.
4. Apply [root-cause decision rules](reverse-engineering/AGENTS.md) and [safety/release gates](reverse-engineering/native-safety.md). Distinguish source, offline, game, save and multiplayer observations.

## Topics

| Task | Entry |
| --- | --- |
| Construction menu, placement and build admission by region, session or island | [Decision points and scope](reverse-engineering/construction-menu-scope-20261224.md), [streets, upgrades, blueprints and other paths](reverse-engineering/construction-build-paths-20261224.md), [island identity](reverse-engineering/island-identity-20261224.md) |
| Island conquest, ruins, Copy and DontTouch, lost field links | [Takeover sequence and TakeoverBehaviour](reverse-engineering/island-takeover-transformation-20261230.md) |
| Desync of the unmodified game when an AI builds a house, reading desync reports | [Residence path event](reverse-engineering/residence-path-desync-20261230.md) |
| InfoTip layouts: file reader, conditions, element types and enums | [Native contract and UI classes](reverse-engineering/infotip-layouts-20261230.md) |
| Hook points for infotip conditions, ValueAssetMap and the PC ship list | [Contracts on both builds](reverse-engineering/ui-extensions-20261230.md) |
| Ship lists: PC tabs, console type and task filters | [Shared ship records and list functions](reverse-engineering/ship-list-views-20261230.md) |
| Active mods and checksum in the multiplayer lobby | [Shared list, join popup and ready gate](reverse-engineering/multiplayer-mod-match-20261225.md) |
| Trigger activation and multiplayer sync checks | [NonNetwork condition inventory](reverse-engineering/nonnetwork-conditions.md), [delivery of all 27 events](reverse-engineering/nonnetwork-event-delivery.md) and [SessionLeave](reverse-engineering/session-leave-conditions.md) |
| UI files and other whole-file replacements in the loader pass | [Order, file list and registration](reverse-engineering/modloader-ui-files-20261230.md) |
| Both danger state changes, removal and actual post-load callbacks | [Idle/upgrade/diplomacy transitions, reconstruction and grid generation](reverse-engineering/combat-danger-lifecycle-20261216.md) |
| Complete scoped Both ship capability: permission modes, native search and dual danger state | [Combination readiness and portable requirements ledger](reverse-engineering/combat-type-combination-readiness-20261216.md) |
| Early construction failures, dependent objects and actual AI refund ownership | [Failure outcomes, hierarchy and resource reconciliation](reverse-engineering/construction-failure-reconciliation-20261216.md) |
| Functional routing for additional combat types: AI, Ground/Air/Both search and impacts | [Role manifest, actual source/target paths and dual-AI limits](reverse-engineering/combat-enum-functional-routing-20261215.md) |
| Simultaneous Both AI defense evaluation | [Two-family demand, radius/coverage, request provenance and one physical build](reverse-engineering/combat-both-ai-20261215.md) |
| Both replacement/failure and weapons attacking ships plus air targets | [Virtual/world commit, acknowledgement timeout, internal source switch and item lifetime](reverse-engineering/combat-both-lifecycle-20261215.md) |
| Actual AI construction notification producer and late-failure cleanup | [Building callbacks, typed manager, ADD/REMOVE order and once-only virtual reconciliation](reverse-engineering/ai-construction-notification-20261215.md) |
| Quest categories on Ubisoft 34203 and Steam 34201 | [Quest assignment, scene groups, tracker settings and history](reverse-engineering/paired-quest-categories.md) |
| AttackType and AttackableType on Ubisoft 34203 and Steam 34201 | [XML input, permissions, AI, danger, damage and saved fields](reverse-engineering/paired-combat-types.md) |
| Additional AttackType and AttackableType Mod entries | [Five-entry extension specification, native owners and consumer classifications](reverse-engineering/combat-enum-extension-20261215.md) |
| Additional Mod enum entries: ItemAllocation, ParticipantID, Region, UniqueType | [Extension specification, category contracts and evidence](reverse-engineering/enum-extension-specification-20261215.md) |
| Earlier Mod-enum discovery coverage | [Historical extension worklists](reverse-engineering/enum-mod-extension-worklist-20261215.md) |
| Enum initialization, restore and migration boundaries | [Four connected state-chain audits](reverse-engineering/enum-statechains-followup-20261215.md) |
| ItemAllocation, ParticipantID, Region and UniqueType capacity | [Four native consumer/storage/persistence chains](reverse-engineering/enum-capacity-followup-20261215.md) |
| ModuleParentType ignores existing Mod UniqueType values | [Automatic parent whitelist and separate uniqueness registry](reverse-engineering/module-parent-mod-values-20261215.md) |
| More entries in existing enum categories | [Enum extension audit and category inventory](reverse-engineering/enum-extension-overview-20261215.md) |
| Shots across islands and obstructed targets | [Trajectory/terrain audit](reverse-engineering/projectile-terrain-overview-20261215.md) |
| C++ host providers, native hook ownership and third-party modules | [NativeModBase development guide](reverse-engineering/native-modbase-development.md) |
| Host independence, composition and repository split | [Architecture review and corrections](reverse-engineering/native-host-independence.md) |
| Shared hooks, typed consumers and unfinished fixes | [Host/consumer contracts](reverse-engineering/native-fixes.md), [tests and alternatives](reverse-engineering/native-fixes-tests.md) |
| Vanilla bug evidence and open causes | [Research and source register](reverse-engineering/vanilla-bug-research-register.md) |
| Further presence/objective, strength, terrain lifetime and hotel archive causes | [Causal boundaries and new contracts](reverse-engineering/vanilla-causal-depth-20261215.md) |
| Open quest/load, Squad command, terrain failure and hotel restore chains | [State-chain continuation and corrections](reverse-engineering/vanilla-state-closure-20261214.md) |
| Pirate comeback/prices, first autosave, rendering, tourist happiness and quest placement | [Additional bug-system audit](reverse-engineering/vanilla-backlog-followup-20261214.md) |
| Current NativeFixes against Vanilla, all thirteen reports and implemented-feature boundaries | [Dated review map](reverse-engineering/nativefixes-vanilla-review-20261214.md) |
| Exact Ubisoft/Steam profiles | [Comparison](reverse-engineering/build-comparison.md), [retained local sources](reverse-engineering/local-references.md) |
| External graphics injectors and loader coexistence | [Frame-generation compatibility review](reverse-engineering/frame-generation-compatibility.md) |
| Native tools and repeatable queries | [Tools](tools/README.md), [baseline queries](reverse-engineering/baseline/README.md) |
| Objects, clocks, storage, unlocks, commands and scripting | [Platform overview](reverse-engineering/baseline/platform-overview.md), [system dossiers](reverse-engineering/baseline/game-systems.md) |
| External Anno 1800 engine maps, AI, enums, FileDB and cross-build analysis tools | [Run anno_research](reference/anno-asset-browser.md#run-anno_research), [update reports](reference/anno-asset-browser.md#update-reports), [benchmark cases](tests/asset_browser_pairs.md), [search both sources](tools/asset_browser.ps1), [Anno Asset Browser guide](reference/anno-asset-browser.md) and [upstream](https://github.com/Gosolceser1/anno-asset-browser) |
| Binary Ninja MCP, donor database and script conversion follow-up | [Verified analysis workflow](reverse-engineering/binary-ninja-followup.md), [Python integer contracts](reverse-engineering/python-integer-conversion.md) |
| Contents of saves, FileDB, RDA archives, islands and Phoenix UI files, and assets per game system | [Anno Toolbox guide](reference/anno-toolbox.md) with uses, commands and limits, [upstream](https://github.com/SunnyM00n/anno-toolbox) |
| Python event parameters and Lua/native connections | [23-attribute event map](reverse-engineering/python-event-map.md), [sessions](reverse-engineering/python-session-events.md), [objects](reverse-engineering/python-object-events.md), [quests/unlocks](reverse-engineering/python-quest-unlock-events.md), [assets/data/selection/timers](reverse-engineering/python-misc-events.md) |
| Lua/Python registration and event contracts | [Function surface](reverse-engineering/python-function-surface.md), [binding extension](reverse-engineering/script-binding-extension.md), [library loading](reverse-engineering/lua-loadlib.md), [Lua and Python gaps](reverse-engineering/lua-python-gaps.md), [object enumeration](reverse-engineering/object-enumeration.md), [lookup, text and script foundations](reverse-engineering/lookup-foundations.md) |
| Evidence from earlier host versions | [Original workflow](reverse-engineering/README.md), [relocation manifest](reference/relocation-20261213.json) |

[Attack-notification source correction](reverse-engineering/attack-notification-followup.md) and [script-manager interpreter audit](reverse-engineering/script-manager-interpreter.md) retain previously mixed findings under native ownership.

## Evidence and retained context

Full executables, generated indexes and old CMake outputs are local-only under ignored out/. Never reuse an old moved CMake cache as a new build. No compiled native binary is required in a source checkout. Exact historical native chapter/receipt bytes are retained; later corrections are additive and source identity must stay explicit.

A small set of contextual pages preserves paths used by earlier audits. They summarize only the prerequisite needed here and link to independently maintained ordinary-mod guides. Exact original contextual and mixed-page bytes are archived as .source under history/; these snapshots are not another maintained modding handbook.

<a id="ordinary-modding-topic-index"></a>
Ordinary XML/Lua/resource modding is documented in the [separate modding knowledge base](https://github.com/Serpens66/Anno-1800-SharedMods-for-Modders-/blob/main/Documentation/README.md). It is not a local prerequisite for this repository's build or native queries.
