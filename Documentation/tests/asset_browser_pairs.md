# Anno 1800 function matching benchmark

[Reference cases](asset_browser_pairs.tsv) use one line per function. Columns are preferred Ubisoft VA, preferred Steam VA and maximum accepted rank (one-based). There is no header. The [upstream twin input parser](https://github.com/Gosolceser1/anno-asset-browser/blob/b7f674c37377c2cfb5b8e56da3c6ae63c39f169d/rust/research/src/main.rs#L310-L329) reads only the first two fields. The local wrapper checks the third. Run the [offline benchmark](../reference/anno-asset-browser.md#run-anno_research) after reviewing upstream changes.

## Scope and selection

[Image identities](../reverse-engineering/build-comparison.md) are Ubisoft 34203 and Steam 34201, with image base 0x140000000 on both. Both executable hashes were checked against [host profiles](../../NativeModBase/profiles.h). Reference pairs come from existing paired audits independently of the matcher. Add the image base to each cited hexadecimal RVA. Search the linked chapter for the Ubisoft RVA without leading zeros.

The original 13 cases are unchanged apart from the new rank column. Rows 1-6 cover participant functions, 7-8 free-area logic and 9-13 XML readers. New cases follow the source order below, taking up to ten per chapter in reading order. We used explicit Ubisoft/Steam pairs separated by a slash. Both RVAs had to begin a PE exception-directory range in the first image section and be 16-byte aligned. We skipped identical RVAs, previously selected addresses on either side, interior instruction sites and outlying sections. These filters only apply to new rows. They reduce ambiguity in the sample and exclude many leaf functions. No cases were removed based on rank.

| Rows | Existing audit |
| --- | --- |
| 1-13 | [Enum profiles](../reverse-engineering/enum-profile-comparison.md) |
| 14-15 | [changemine-persistence](../reverse-engineering/changemine-persistence.md) |
| 16-25 | [dlc-slot-mode-audit](../reverse-engineering/dlc-slot-mode-audit.md) |
| 26-35 | [dlc-slot-vanilla-lifecycle-audit](../reverse-engineering/dlc-slot-vanilla-lifecycle-audit.md) |
| 36-45 | [flak-fire-20261223](../reverse-engineering/flak-fire-20261223.md) |
| 46-55 | [lookup-foundations](../reverse-engineering/lookup-foundations.md) |
| 56-65 | [los-command-and-fire-20261223](../reverse-engineering/los-command-and-fire-20261223.md) |
| 66-74 | [multiplayer-mod-match-20261225](../reverse-engineering/multiplayer-mod-match-20261225.md) |
| 75-84 | [nativefixes-combat-audit-20261214](../reverse-engineering/nativefixes-combat-audit-20261214.md) |
| 85-90 | [nativefixes-notification-dlc-audit-20261214](../reverse-engineering/nativefixes-notification-dlc-audit-20261214.md) |
| 91-100 | [object-enumeration](../reverse-engineering/object-enumeration.md) |
| 101-110 | [save-publication-audit](../reverse-engineering/save-publication-audit.md) |
| 111-116 | [vanilla-first-autosave-20261214](../reverse-engineering/vanilla-first-autosave-20261214.md) |
| 117-126 | [water-and-item-limits-20261223](../reverse-engineering/water-and-item-limits-20261223.md) |
| 127-136 | [water-building-reachability-20261223](../reverse-engineering/water-building-reachability-20261223.md) |
| 137-146 | [water-updates-and-current-range-20261223](../reverse-engineering/water-updates-and-current-range-20261223.md) |

## Initial measurement

On 2026-12-28 at upstream b7f674c, 143 of 146 expected targets were first, and all 146 were in the top three in two runs. Among first-place results, 107 were labelled Place, 33 Marks and three uncertain. The matcher marked all three lower-ranked cases uncertain.

| Row | Case | Ubisoft RVA | Steam RVA | Rank |
| --- | --- | --- | --- | --- |
| 100 | Lua getObjectGroupByProperty | 15FE960 | 1602320 | 2 |
| 119 | IsWater reader | 454870 | 457BF0 | 2 |
| 145 | RemoveFromWater enumeration callback | 2C2CD0 | 2C5FC0 | 3 |

Retain these counterexamples when checking updates. Better ranks are acceptable. Investigate worse ranks, omitted cases and changed output before adjusting expectations. A rank measures retrieval of an audited counterpart in this direction on these two builds. It establishes neither semantic equivalence nor general precision on new builds.
