# NativeEnumExtensions 0.1.0

Experimental SDK 4 module for ordinary **UniqueType** keys on Ubisoft 21.35902.2.34203 and Steam 21.35902.2.34201 (offline only). Requires the matching [NativeModBase](../NativeModBase) with [table support](../NativeModBase/unique_types_api.h) and [active sources](../NativeModBase/enum_sources_api.h). NativeFixes is independent. Two experimental values remain reserved without XML.

| XML name | Ordinal | Persistent WORD ID |
| --- | ---: | ---: |
| Mod21 | 38 | 65 |
| Mod22 | 39 | 66 |

The original 38 triples stay unchanged. These IDs are fixed for this experiment. Keep the same host, extension, complete registration set and asset definitions on every load. Changing even an unrelated registration can renumber a dynamic entry after restarting. There is no global mod-ID coordination, save migration or enforcement if a DLL is missing. **Do not load an extended save without the same mapping.** A skipped or rejected module cannot stop Anno loading XML or a save. Test only with disposable single-player profiles.

The module automatically requests the Area parent correction, then the fixed extensions and active sources. If the correction is unavailable at registration, the module declines initialization. The extension group also requests the same parent hook. If hook preparation fails during later host validation, both groups are withdrawn. If the table edit alone is rejected cleanly, the independent correction remains available for Mod1 through Mod20. The host shares one parent hook across both groups. The host checks the executable SHA-256, five entries, 14 instructions, all original names and IDs, and the unpublished ToolOne registry. It copies the original pointers and IDs to read-only storage near the image, appends the two pairs and redirects six table operands with eight bounds. The row reader uses image-relative addressing. Other table references are RIP-relative. Neither the EXE file nor UniqueScope changes. The initial count moves to 40 and FFFF remains invalid. The host exposes the enlarged contiguous family range to the parent finder only after verifying the edit. The finder uses ordinals and retains the island, participant, object identity, scope and module compatibility checks. There is no NativeFixes option.

## Register an ordinary UniqueType

Put enums.xml next to modinfo.json in the declaring mod. The host collects the filesystem paths and ModIDs accepted by the final loader predicate during the first sorted pass. Sources backed by virtual file providers are skipped and logged. The second sort closes collection before Anno schedules its ToolOne reload. No scanning of installed mod directories occurs.

    <Enums>
      <UniqueType Name="My_Family"/>
    </Enums>

Use an ASCII letter or underscore first, followed by ASCII letters, digits or underscores, up to 63 bytes overall. Use the same spelling in assets. Names compare case-insensitively for ASCII registration. Built-in and fixed names are reserved. Another mod may reference a name without declaring it. Conflicting new declarations are all rejected. A previously registered owner retains its spelling and priority in the process. Use the same name in BuildingUnique/Uniques/Item/UniqueType and Building/ModuleParentType. The Area parent logic automatically sees newly published ordinals.

New entries are ordered by folded ASCII name and appended with IDs starting at 67 and ordinals at 40. The host writes unused slots first, retains old pointers and IDs, restores read-only protection and only then widens the eight bounds. The table never shrinks during the process. Restart after rejected publication, failed integrity checks or changing the mod set. No test establishes safe hot removal.

Absent files are silent. DTDs, files larger than 1 MiB and malformed documents are rejected per file. Unknown categories and invalid entries generate contextual diagnostics while independent valid siblings remain eligible. The module sends diagnostics to the host log. No dialog is opened.

## Saved directory under development

The separate directory codec records owner, category, spelling, ID, ordinal and a zero mask per UniqueType. Version 1 uses little-endian fields and a CRC32. The 40 reserved values leave 87 additional entries under the current instruction limit. The directory uses at most 30,205 bytes with 255-byte owner IDs. Runtime capacity and persistence still require in-game verification.

Reconciliation retains missing owners and translates both IDs and ordinals between a selected save and the process. It leaves the previous result intact on validation failure. The codec tests exercise damaged data and switching saves. The game archive reader and writer have yet to be connected.

## Build and verification

From Native with MSVC x64 and CMake 3.24 or newer. For a separate SDK checkout set NATIVE_MOD_BASE_SDK to its header directory.

    cmake -S NativeModBase -B Documentation/out/enum-host -G "Visual Studio 17 2022" -A x64
    cmake --build Documentation/out/enum-host --config Release
    ctest --test-dir Documentation/out/enum-host -C Release --output-on-failure
    Documentation/out/enum-host/Release/NmbUniqueTypeTests.exe "<absolute path to the audited Ubisoft EXE>" ubisoft
    Documentation/out/enum-host/Release/NmbUniqueTypeTests.exe "<absolute path to the audited Steam EXE>" steam
    cmake -S NativeEnumExtensions -B Documentation/out/enum-prep -G "Visual Studio 17 2022" -A x64
    cmake --build Documentation/out/enum-prep --config Release
    ctest --test-dir Documentation/out/enum-prep -C Release --output-on-failure

Use a local ASI loader, scripts/NativeModBase.asi and NativeModBase/modules/NativeEnumExtensions.dll beside the EXE. Check the current process in NativeModBase/host.log for the 14 verified sites and active enum.unique_type.mod21_mod22 before using test content. Also require active module_parent.area_mod_types and enum.active_sources.v1. Expect three physical hooks for this module alone and the publication message for a new registration. Exit completely before removing test files.

Configure NMB_UBISOFT_EXE and NMB_STEAM_EXE with absolute paths to include the image tests in CTest. See the [paired profile checks](../Documentation/reverse-engineering/enum-profile-comparison.md).

## Review and evidence, 2026-12-24

[Category contracts](../Documentation/reverse-engineering/enum-extension-specification-20261215.md), [UniqueType consumers](../Documentation/reverse-engineering/enum-uniquetype-specification-20261215.md), [ToolOne ordering](../Documentation/reverse-engineering/enum-toolone-initialization-20261215.md), [combat routing](../Documentation/reverse-engineering/combat-enum-functional-routing-20261215.md).

UniqueType was the only reviewed candidate with two scalar bindings and dynamic registries requiring no owner expansion. ItemAllocation needs fixed text, weight and reward rows despite mask space. Region requires 55 bindings and fixed arrays including persistent UI state. ParticipantID requires 65 bindings, sentinel changes and archive migration. AttackType requires physical arrays, AI ALL and role routing. AttackableType also needs shared owner changes, target masks and danger lookups. No other category is enabled.

- Standalone host build and package, 47 CTests passed with both executable paths configured. The separate descriptor test checks rejected APIs, missing capabilities, payload versions, group dependencies and subscription results. The hash-gated image test checked all mappings, 14 modified operands, page protections, rejection at each changed instruction, changed tables, late startup, duplicate activation and cross-profile rejection. Executed the original inverse routine for short names and sentinels before and after the edit.
- Two background single-player runs with only the local test mod. Both logged the early edit before registry publication. For Area, Trade Union 1010516 and Town Hall 100415 each built once and independently blocked duplicates after reload. The save contained two-byte IDs 65 and 66. Demolishing and rebuilding the union changed its object ID and retained the town hall.
- Second fresh game with two rows per building. Trade Union used Session Mod21 plus Area Mod20. Town Hall used Game Mod22 plus Area Mod19. The save and post-reload session backup retained the same GUID, object ID and persistent ID per scope, including 64 and 63 for the controls. The town hall showed a profile limit. The union showed an island limit, so the session record alone does not establish cross-island enforcement.

- Offline revalidation with the host's Policies class reproduced the previous late-hook failure. With the additional parent subscription, a late parent rejection leaves zero subscriptions, a late table rejection leaves only the original parent group, and success retains both groups with three subscriptions. This test simulates capability rejection before publication.
- Ubisoft 34203 before adding the second parent subscription, with NativeEnumExtensions alone and one test mod. Platform 962 used Area keys AirshipPlatform and Mod21. The direct menu entry for terminal 964 used ModuleParentType Mod21 and highlighted the correct platform before and after reload. Both the terminal and the vanilla mail module 966 could be built after reload and each reached 1/1. The manual save and exit backup retained 41 and 65 on the same platform object. Ubisoft Connect displayed an achievement when the control completed the platform. Disposable profiles do not isolate account achievements.

- Ubisoft 34203 with the dynamic source callback. AnotherFamily and Serp_CustomTerminalFamily shared one file with a reserved name and a duplicate pair. All three invalid claims produced log diagnostics. The long name selected platform 962 for terminal 964 directly and after reload. The terminal reached 1/1 after construction. The manual save and exit backup retained IDs 41 and 68 on the same platform. This test used exactly the same active definitions on reload. Later group and integrity checks were tested offline.

## Safety limits

The startup edit reuses the hardened backend's thread snapshot after queued hooks. The host reserves the five function ranges against generic detours, checks the inputs again while stopped, acquires all protections before writing, verifies the result and attempts restoration before resuming on a failed check. Successful tables remain resident for process lifetime. No hot unload, live retry, full rollback guarantee, concurrent thread-creation exclusion or detection of all third-party modifications. Restart after any incomplete activation. The existing hook diagnostic covers detour jumps only. OS failure injection for this edit, other provider combinations and startup races remain open.

No live verification of Mod22 as ModuleParentType, custom defaults or inheritance, named/legacy archive fallback, old-save migration, intentionally changed mappings, GUID changes, cross-island or cross-session limits, Steam or multiplayer. The game can synchronize session backups automatically.
