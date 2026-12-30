# Public repositories and workspace references

Verified on 2026-12-13 against the configured repository origins and public GitHub metadata. These links let readers find source without the author's local directory structure. A public repository does not imply that every local working-tree change has been pushed.

## Source locations

| Local workspace name | Public source | Entry points |
| --- | --- | --- |
| Native | [Anno-1800-NativeModBase](https://github.com/Serpens66/Anno-1800-NativeModBase) | [Documentation](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/Documentation/README.md), [host and SDK](https://github.com/Serpens66/Anno-1800-NativeModBase/tree/main/NativeModBase), [NativeFixes](https://github.com/Serpens66/Anno-1800-NativeModBase/tree/main/NativeFixes) |
| Native/Others/anno-asset-browser (optional, ignored) | [Gosolceser1/anno-asset-browser](https://github.com/Gosolceser1/anno-asset-browser) | [Native research guide](anno-asset-browser.md), [upstream index](https://github.com/Gosolceser1/anno-asset-browser/blob/main/docs/README.md) |
| ../Tools/anno-toolbox (optional, outside the mod workspace) | [SunnyM00n/anno-toolbox](https://github.com/SunnyM00n/anno-toolbox) | [Native research guide](anno-toolbox.md), [upstream format notes](https://github.com/SunnyM00n/anno-toolbox/blob/main/docs/formats/README.md) |
| SharedMods | [Shared mods and ordinary modding guides](https://github.com/Serpens66/Anno-1800-SharedMods-for-Modders-) | [Documentation](https://github.com/Serpens66/Anno-1800-SharedMods-for-Modders-/blob/main/Documentation/README.md) |
| Anno-1800-Mods | [Serp's mod collection](https://github.com/Serpens66/Anno-1800-Mods) | [Published tree](https://github.com/Serpens66/Anno-1800-Mods/tree/master), including recommended, retired and work-in-progress examples |
| BugFixes | [Community bug fixes](https://github.com/anno-mods/BugFixes) | [Published tree](https://github.com/anno-mods/BugFixes/tree/main); separate from this repository's NativeFixes consumer |
| Anno1404SoundsTo1800 | [Sound resources](https://github.com/Serpens66/Anno1404SoundsTo1800) | [Published tree](https://github.com/Serpens66/Anno1404SoundsTo1800/tree/main) |
| shared-resources | [Community shared components](https://github.com/anno-mods/shared-resources) | [Published tree](https://github.com/anno-mods/shared-resources/tree/main) |

## Local third-party native reference

The foreign mod attributed locally to vadim now resides at `Others/Bug Fixes Mods- vadim/` relative to the Native checkout. It is the reference previously reviewed as "Bug Fixes Mods - 2026-12-12". `Others/` is deliberately ignored and is not included in the public repository. No verified public repository for that exact native package has been identified; the community BugFixes repository above must not be presented as its equivalent.

For local analysis, set `sources.vadimMod` in ignored `local.json` to your own copy (here `../Others/Bug Fixes Mods- vadim`, relative to Documentation). The local configuration aliases the former Downloads path to this directory. The move changes lookup location, not the audited source version or any previous evidence qualification. Do not execute or rebuild the foreign package merely to resolve a documentation reference.

## Resolve older references

- A path beginning `Native/` is relative to this repository after removing that prefix. Older `SharedMods/NativeModBase/`, `SharedMods/NativeFixes/` and `SharedMods/Documentation/reverse-engineering/` references now belong here at `NativeModBase/`, `NativeFixes/` and `Documentation/reverse-engineering/` respectively. The [relocation manifest](relocation-20261213.json) records the exact move and original hashes.
- Other `workspace:<repository>/<path>` or surrounding-workspace references use the corresponding repository above. Browse its default branch for current source; use the original pinned commit and line link when checking historical evidence. URL-encode spaces and other special path characters. A locally changed file may differ from the published version.
- The [reviewed public research projects](../reverse-engineering/public-projects.md) and their pinned links remain the source index for third-party native examples. Their historical compatibility qualifications still apply.
- Historical receipts, source snapshots and their paths/hashes are preserved. In particular, the [separation receipt](native-separation-validation.json) records the earlier unpublished state; this page records the later public availability rather than rewriting that receipt.

Game executables/DLLs, extracted Vanilla data, saves, ignored local configuration, generated databases and private notes have no public source replacement here. Supply your own matching inputs through [setup](../setup.md); the [retained local references](../reverse-engineering/local-references.md) describe identities, not downloadable game binaries. The central local AI-tool catalogue is also machine-specific and is not required to browse the public research.
