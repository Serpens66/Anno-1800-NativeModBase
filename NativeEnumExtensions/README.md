# NativeEnumExtensions 0.1.0

Experimental SDK 4 module for ordinary **UniqueType** keys on Ubisoft 21.35902.2.34203 and Steam 21.35902.2.34201 (offline only). Requires the matching [NativeModBase](../NativeModBase) with [table support](../NativeModBase/unique_types_api.h), [active sources](../NativeModBase/enum_sources_api.h) and the [private enum archive](../NativeModBase/enum_archive_api.h). NativeFixes is independent. Two experimental values remain reserved without XML.

| XML name | Ordinal | Persistent WORD ID |
| --- | ---: | ---: |
| Mod21 | 38 | 65 |
| Mod22 | 39 | 66 |

The original 38 triples stay unchanged. These IDs are fixed for this experiment. Use the matching host and extension on every load. Changing even an unrelated registration can renumber a dynamic entry in the process after restarting. Current archives carry a per-world directory. Older experimental saves with bare numbers have no such information. **Do not rely on recovering an extended save without its directory.** A skipped or rejected module cannot stop Anno loading XML or a save. Test only with disposable single-player profiles.

The module automatically requests the Area parent correction, then the fixed extensions and active sources. If the correction is unavailable at registration, the module declines initialization. The extension group also requests the same parent hook. If hook preparation fails during later host validation, both groups are withdrawn. If the table edit alone is rejected cleanly, the independent correction remains available for Mod1 through Mod20. The host shares one parent hook across both groups. The host checks the executable SHA-256, five entries, 14 instructions, all original names and IDs, and the unpublished ToolOne registry. It copies the original pointers and IDs to read-only storage near the image, appends the two pairs and redirects six table operands with eight bounds. The row reader uses image-relative addressing. Other table references are RIP-relative. Neither the EXE file nor UniqueScope changes. The initial count moves to 40 and FFFF remains invalid. The host exposes the enlarged contiguous family range to the parent finder only after verifying the edit. The finder uses ordinals and retains the island, participant, object identity, scope and module compatibility checks. There is no NativeFixes option.

## Register an ordinary UniqueType

Put enums.xml next to modinfo.json in the declaring mod. The host collects the filesystem paths and ModIDs accepted by the final loader predicate during the first sorted pass. A filesystem source can come from a local or online search root. ZIP-backed sources are skipped and logged with their ModID when readable. No similarly named directory is substituted. Offline tests used synthetic online selections. Real subscriptions remain unverified. The second sort closes collection before Anno schedules its ToolOne reload. No scanning of installed mod directories occurs.

    <Enums>
      <UniqueType Name="My_Family"/>
    </Enums>

Use an ASCII letter or underscore first, followed by ASCII letters, digits or underscores, up to 63 bytes overall. Use the same spelling in assets. Names compare case-insensitively for ASCII registration. Built-in and fixed names are reserved. Another mod may reference a name without declaring it. Conflicting new declarations are all rejected. A previously registered owner retains its spelling and priority in the process. Use the same name in BuildingUnique/Uniques/Item/UniqueType and Building/ModuleParentType. The Area parent logic automatically sees newly published ordinals.

New entries are ordered by folded ASCII name and appended with IDs starting at 67 and ordinals at 40. The host writes unused slots first, retains old pointers and IDs, restores read-only protection and only then widens the eight bounds. The table never shrinks during the process. Restart after rejected publication, failed integrity checks or changing the mod set. No test establishes safe hot removal.

Absent files are silent. DTDs, files larger than 1 MiB and malformed documents are rejected per file. Unknown categories and invalid entries generate contextual diagnostics while independent valid siblings remain eligible. The module sends diagnostics to the host log. No dialog is opened.

## Saved directory under development

The separate directory codec records owner, category, spelling, ID, ordinal and a zero mask per UniqueType. Version 1 uses little-endian fields and a CRC32. The 40 reserved values leave 87 additional entries under the current instruction limit. The directory uses at most 30,205 bytes with 255-byte owner IDs. The maximum combined byte size was exercised separately below. Failure handling remains experimental.

Reconciliation retains missing owners and translates both IDs and ordinals between a selected save and the process. It leaves the previous result intact on validation failure. The codec tests exercise damaged data and switching saves. The experimental enum archive adapter connects the ordinary single-player manager paths described below.

## Region translation tests

Region is still unavailable in enums.xml. The internal RegionMapping test translates map ordinals, AI IDs and one DWORD of membership bits between two directories. It keeps the original eight positions and IDs 0–4 and 9–11. The test allocator starts new IDs at 12 and preserves the gaps. Bit 31 is the last position representable in this test, not a game capacity claim. Missing owners remain in the selected directory. A new claim cannot reinterpret ordinal eight in a save without an input definition. Unmapped bits reject the entire translation.

An internal version-2 directory carries existing Region definitions through the host even when no content owner is present. The writer emits version 1 for UniqueType alone. Both use the same outer module record version 1. Version 2 groups rows by category, UniqueType first and Region second, in increasing ordinal order within each group. A category may reuse a name or ID belonging to the other category. An invalid row rejects the entire directory. The private service enum.archive.v4 reserves 38,437 bytes for 87 UniqueType and 24 Region definitions at their maximum lengths. An older host or module cannot register the combined group. Use a matching pair on every launch.

Only UniqueType obtains live routes. The isolated FileDB tests used synthetic Region definitions. Retaining those definitions does not preserve gameplay objects that depend on unsupported regional behavior. The original Region count sentinel, fixed arrays, UI, cache and session consumers require coordinated support before a ninth value can be enabled.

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

To include all five module tests in the repository-level build, configure Native with -DNATIVE_BUILD_ENUM_EXTENSIONS=ON and BUILD_TESTING enabled. The option defaults to OFF. The experimental DLL is excluded from installation and package contents.

Use a local ASI loader, scripts/NativeModBase.asi and NativeModBase/modules/NativeEnumExtensions.dll beside the EXE. Check the current process in NativeModBase/host.log for the 14 verified sites and active enum.unique_type.mod21_mod22 before using test content. Also require active module_parent.area_mod_types and enum.active_sources.v1. Require active enum.archive.v4 in the same group as the sources. Check the 15 physical hooks for this module and the publication message for a new registration. The host can add independent hooks. The combined-directory test logged 22 in total, including seven match hooks. Exit completely before removing test files.

Configure NMB_UBISOFT_EXE and NMB_STEAM_EXE with absolute paths to include the image tests in CTest. See the [paired profile checks](../Documentation/reverse-engineering/enum-profile-comparison.md).

## Review and evidence, 2026-12-24

[Category contracts](../Documentation/reverse-engineering/enum-extension-specification-20261215.md), [UniqueType consumers](../Documentation/reverse-engineering/enum-uniquetype-specification-20261215.md), [ToolOne ordering](../Documentation/reverse-engineering/enum-toolone-initialization-20261215.md), [combat routing](../Documentation/reverse-engineering/combat-enum-functional-routing-20261215.md).

UniqueType was the only reviewed candidate with two scalar bindings and dynamic registries requiring no owner expansion. ItemAllocation needs fixed text, weight and reward rows despite mask space. Region requires 55 bindings and fixed arrays including persistent UI state. ParticipantID requires 65 bindings, sentinel changes and archive migration. AttackType requires physical arrays, AI ALL and role routing. AttackableType also needs shared owner changes, target masks and danger lookups. No other category is enabled.

- In the paired module_parent tests the original construction menu, finder and registry routines run with simulated services. Each newly eligible ordinal from 40 through 126 was selected for a matching Area owner. Five controls per ordinal rejected the next unpublished key, Session and Game definitions, another island and a missing runtime owner. The 174 positive results across both images establish the bounded lookup behavior. They do not test 87 simultaneous in-game buildings.
- Standalone host build and package, 47 CTests passed with both executable paths configured. The separate descriptor test checks rejected APIs, missing capabilities, payload versions, group dependencies and subscription results. The hash-gated image test checked all mappings, 14 modified operands, page protections, rejection at each changed instruction, changed tables, late startup, duplicate activation and cross-profile rejection. Executed the original inverse routine for short names and sentinels before and after the edit.
- Two background single-player runs with only the local test mod. Both logged the early edit before registry publication. For Area, Trade Union 1010516 and Town Hall 100415 each built once and independently blocked duplicates after reload. The save contained two-byte IDs 65 and 66. Demolishing and rebuilding the union changed its object ID and retained the town hall.
- Second fresh game with two rows per building. Trade Union used Session Mod21 plus Area Mod20. Town Hall used Game Mod22 plus Area Mod19. The save and post-reload session backup retained the same GUID, object ID and persistent ID per scope, including 64 and 63 for the controls. The town hall showed a profile limit. The union showed an island limit, so the session record alone does not establish cross-island enforcement.

- Offline revalidation with the host's Policies class reproduced the previous late-hook failure. With the additional parent subscription, a late parent rejection leaves zero subscriptions, a late table rejection leaves only the original parent group, and success retains both groups with three subscriptions. This test simulates capability rejection before publication.
- Ubisoft 34203 before adding the second parent subscription, with NativeEnumExtensions alone and one test mod. Platform 962 used Area keys AirshipPlatform and Mod21. The direct menu entry for terminal 964 used ModuleParentType Mod21 and highlighted the correct platform before and after reload. Both the terminal and the vanilla mail module 966 could be built after reload and each reached 1/1. The manual save and exit backup retained 41 and 65 on the same platform object. Ubisoft Connect displayed an achievement when the control completed the platform. Disposable profiles do not isolate account achievements.

- Ubisoft 34203 with the dynamic source callback. AnotherFamily and Serp_CustomTerminalFamily shared one file with a reserved name and a duplicate pair. All three invalid claims produced log diagnostics. The long name selected platform 962 for terminal 964 directly and after reload. The terminal reached 1/1 after construction. The manual save and exit backup retained IDs 41 and 68 on the same platform. This test used exactly the same active definitions on reload. Later group and integrity checks were tested offline.

## Save directory integration under test

The internal WorldDirectory now stages a module record against the published source sequence, table and host limit. Confirmation rechecks the full table before a reader gets its immutable mapping. Only a matching generation and original record can commit. A canceled load retains published process slots without giving them a place in the next unrelated save. Capture preserves the existing record when possible. Before using translated IDs the host must verify the final record for the exact snapshot with Frozen. KEEP alone cannot establish that the directory is present.

The active source tests cover a clean launch with different mods, swapped numeric assignments, removal and return, aborted loading, stale events, a smaller host limit, rejection after submission and complete versus partial rollback. The original-image fixture exercises the XML reader, appended table, current FileDB record and restored mapping together. Its source event and world lifecycle are simulated. See the [archive adapter review](../NativeModBase/docs/meta-archive.md).

The DLL now subscribes to enum.archive.v4 in the same group as the source reader. The general save provider remains unavailable. The dedicated adapter stages a saved directory before the manager reads its children. An ordinary new world gets an empty input only after positive identification of the fresh path. After queue consumption and normal return from the native loaded event, the host may use an immutable directory for the matching selected world. A successful archive write must place the host field before native child serialization. The log message about emission is not proof of disk persistence.

## Ubisoft single-player evidence, 2026-12-25

Two fresh disposable profiles, three launches and two active content mods per launch. The first owner registered Serp_CustomTerminalFamily for the Area row of building 962. A different mod referenced it through ModuleParentType on 964. The original build menu selected 962 after a manual reload. On a clean launch the second mod was removed, changing the order of registrations. Its replacement referenced the same family. The automatic selection still worked and 964 could be built. Independent decoding of the autosave, manual save and exit backups showed both original identifiers on object 36842229465090 (41 and 68). Terminal 36842229465091 retained ID 43.

The removed owner's unused AnotherFamily stayed at save ID 67. The replacement's ZLastFamily received 69. After restoring the previous mod selection, the older world retained all three definitions. A second world created in that process had only the two active definitions. Loading the first world again preserved both buildings and all three definitions. This verifies the tested removal of an unused declaration and renumbering of an actively referenced family. The defining mod for 962 stayed active. Anno displayed its own missing-mod confirmation.

A third disposable profile tested removal of the owner itself across three more launches. After building 962 and attaching 964 through the menu, both the declaring and referencing mods were removed. The only active test mod declared DifferentA and DifferentB, leaving the two buildings' original type configuration intact. Continuing and saving assigned 69 and 70 in the archive and preserved the absent declarations at 67 and 68. Restoring the original two mods and saving again retained all four definitions. Two readers confirmed identical building IDs and type tuples in all three exit backups. The first 64-bit word of the platform's 16-byte ModuleOwner/BinArray matched the terminal's object ID in each session. Both buildings were vanilla assets throughout.

A fourth profile used all 87 dynamic slots. Two conflicting claims, a reserved name and an overflow entry produced four log diagnostics. The menu automatically selected the platform with the last family (ordinal 126, save ID 153). After building its terminal, both content mods were removed. The host and extension stayed installed. On restart with an empty content mod folder, loading and saving preserved the exact 4,688-byte host field, including all 87 definitions, and the same two linked objects. Only the last dynamic family was used on a building. The maximum-length payload is covered offline.

A fifth Ubisoft profile started with an active folder mod without enums.xml. Adding only that file and continuing the previous save registered DifferentA and DifferentB at IDs 67 and 68. The old save contained no host field. The next two exit saves, separated by a restart, contained the same 165-byte field. No buildings used the new names in this test. The loader log does not report whether it used a cache.

A sixth Ubisoft profile exercised the maximum combined directory. A private test build supplied 87 synthetic UniqueType declarations and 24 Region definitions on a fresh game. The first 24 names and IDs were shared across categories. The initial autosave and exit backup contained the same 38,437-byte module payload. After restarting with the regular DLL and no content mods, the new exit backup retained the entire host field byte for byte. This verifies storage only. No new region was used by a building or session.

**Experimental, disposable profiles only.** The current ID route supports the exact Type/value/id and Type/id forms checked by the offline fixture. The module cannot recover lost content or safely infer mappings for existing dynamic saves with no directory. Missing callbacks, secondary save paths, failed writes and interrupted loads may produce incomplete output. Do not rely on switching the mod set in real games until cancellation, damaged input and additional save routes are verified.

## Safety limits

The startup edit reuses the hardened backend's thread snapshot after queued hooks. The host reserves the five function ranges against generic detours, checks the inputs again while stopped, acquires all protections before writing, verifies the result and attempts restoration before resuming on a failed check. Successful tables remain resident for process lifetime. No hot unload, live retry, full rollback guarantee, concurrent thread-creation exclusion or detection of all third-party modifications. Restart after any incomplete activation. The existing hook diagnostic covers detour jumps only. OS failure injection for this edit, other provider combinations and startup races remain open.

No live verification of Mod22 as ModuleParentType, custom defaults or inheritance, named/legacy archive fallback, old-save migration, GUID changes, cross-island or cross-session limits, Steam or multiplayer. The game can synchronize session backups automatically.

## Region development status

The live source callback still supplies only the UniqueType table. Region declarations are logged as unsupported in the game. The internal multi-category collector reads one document per selected source and checks each name within its own category. The offline enum_registration test supplied 88 UniqueType and 25 Region names in one document. The test domains accepted 87 and 24 respectively, rejected the two excess entries and preserved the combined directory byte for byte without the owner. A second owner could not take either name. Reintroducing the first owner at zero remaining capacity reclaimed the same entries.

The paired enum_pools tests exercise generated XML readers and simulation code in private images. See the [paired profile record](../Documentation/reverse-engineering/enum-profile-comparison.md). These tests do not create a new live session or demonstrate a playable ninth region. In particular, no stale city-size index recovery is enabled.

## Menu record under test

The matching host and module require enum.archive.v4. A world with menu values uses inner format 3. It wraps an intact version-2 directory, its byte length, the menu count and an outer CRC32. Menu rows are strictly ordered by peer index and saved Region ID. Every ID must exist in the incoming Region directory. The positional indices used by the running game are resolved separately. Each row stores the eight-byte lock position, two pin counts, nine fixed buttons and both variable pin lists. A button uses four GUID bytes and one production-chain byte. No native pointers, padding or global lock flag are included. Unknown fields and other mods' records remain subject to the host's preservation rules.

The 1 MiB module record reserves the full 38,437 bytes for definitions and 20 bytes for framing, even with a small current directory. Each menu consumes 69 bytes plus five per pin. Invalid, duplicate or oversized menu rows reject the record without replacing the decoder's prior outputs. The live adapter currently carries supplied menu values unchanged through the stage and confirm exchange. It does not collect player edits from the UI or assign live Region ordinals.

A disposable Ubisoft single-player test on 2026-12-25 exercised the complete 1 MiB record. A private seed build supplied 111 definitions and 381 synthetic menus on a fresh world. The regular standalone module loaded the game after restart without any content mods. A new exit save retained all 1,048,621 bytes of the host field exactly, including both checksums. Independent parsing confirmed every definition, button and position. The original autosave stayed unchanged. This tests carrying values already present in the archive. Live UI capture, profile application and Steam gameplay remain open.

The offline row model supports overwriting an existing left or right pin, applying resolved defaults, and repairing a loaded row. The initializer appends pins. Repair instead fills only empty sides and preserves valid wheel choices. Callers must supply the resolved assets, including both menu properties for repair. The model never redirects an unknown region to a Vanilla row. The enum_region_mapping test edits both sides of all 384 peer and extra-region combinations with separate identifiers under reversed slot order. See the [paired comparison](../Documentation/reverse-engineering/enum-profile-comparison.md) for private-image tests and limitations.

The internal MenuEditor holds a copy of the process mapping, world generation and source receipt. It rejects mismatched generations, receipts, Region directories and absent pin slots. Successful edits re-encode only the current owner record with the same definitions. Paired offline [writer tests](../NativeModBase/docs/meta-archive.md) span an edit between two saves. The UI does not yet invoke this adapter.

The matching enum.archive.v4 event carries a named Region pin edit through the DLL subscription. Mod IDs match exactly and Region names follow the ASCII case rules used at registration. The module copies reserved names at stage and validates both definition directories before returning an edited record. Source collection and world loading do not borrow the editor's working buffers. A subsequent stage invalidates old edits. Live player input still needs a verified Region resolver and a UI adapter.

A second Ubisoft single-player test on 2026-12-25 used the regular DLL and a private host that issued one named pin event only after the known 1 MiB test record was loaded and published. Peer 15, saved Region ID 87, left index 257 changed from GUID 962 and chain byte zero to GUID 964 and byte one. An independent comparison found only these two changed data bytes plus the outer record checksum. After a restart with the regular host and DLL and no content mods, the new exit save preserved the complete 1,048,621-byte field exactly. This verifies the actual event dispatch, save and reload for synthetic data. Interactive editing is still open.

### Region registration in isolated tests

Only the private extended source event enables Region claims. The normal host still reports Region as unsupported. No extra ordinal is published to the running game. A selected mod can supply a Region element with a Name attribute beside UniqueType in the same enums.xml. The trial reserves eight original names, count and invalid, and allows up to 24 extra names. Registration and ownership checks are independent per category. The host stages both proposals together and retains the old table if either fails.

The paired test loads the regular DLL, registers South from B, then North from A, and rejects A's claim on south and B's claim on Mod1. The process uses South first while the fresh archive uses North first. Named pin edits reach the intended saved IDs. A Region-only world retains its directory after both sources disappear and return in reverse order. A valid but incompatible Region archive keeps its saved rows and menus with edits disabled for that world. Independent UniqueType routes remain available. No game assets are reconstructed.

The tests cover process-prefix rollback, changed ownership, truncated confirmed prefixes and mismatched payload sizes. Remaining work includes the original XML readers and bounds, lifecycle of the published index, dependent fixed arrays and live UI integration. See the [paired comparison](../Documentation/reverse-engineering/enum-profile-comparison.md) for conversion evidence.

A Ubisoft single-player test on 2026-12-25 loaded a disposable world without an existing host field. A private host enabled only the extended source event for one active XML mod. The regular DLL saved all 24 Region definitions and no UniqueType definitions. After a restart with the regular host and DLL and zero active content mods, the game showed its standard missing-mod notice. Continuing and saving again preserved the entire 1,285-byte host field byte for byte. Independent parsing verified all owners, names, IDs 12–35, ordinals 8–31, masks and CRC. No live asset received an extra Region ordinal.

The two offline enum_xml tests now exercise eleven original Region field readers. The isolated bounds tests cover nine AnimalBase guards and two Building predicates. A separate building index copies candidates for eligible extra regions during a stable registry pass. Its two search paths are compared with the native eight-list index. A change to the filters requires rebuilding the copy. Ten direct searches still read the original headers. No extra gameplay region is enabled by these tests.
