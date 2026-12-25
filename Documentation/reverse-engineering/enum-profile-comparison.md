# Enum profiles, 2026-12-24

Addendum to the [category audit](enum-extension-specification-20261215.md), [UniqueType consumers](enum-uniquetype-specification-20261215.md) and [initialization audit](enum-toolone-initialization-20261215.md). Hexadecimal RVAs. Local original game images, SHA-256

    Ubisoft 34203 b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535
    Steam   34201 c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7

Run [verify_enum_inventory.py](../tools/verify_enum_inventory.py) with --json from the configured environment. Both images contain the same 520 names in ordinal order for the 12 reviewed categories. The 156 XML bindings use one local extraction. Each profile has 12 unique aligned pointer lists and six unique matching WORD sequences in readable non-executable file data. A sequence match alone does not establish a codec. Other representations and independent Steam XML parity remain open.

## Ordinary UniqueType

| Evidence | Ubisoft | Steam |
| --- | --- | --- |
| Names and WORD IDs, 38 pairs | 52BF130 / 512DB20 | 52C29F0 / 51311B0 |
| Building parser and forward conversion | 20775A0 / 213DFA0 | 207AF50 / 2141950 |
| Unique row and reverse conversion | 207A460 / 213E050 | 207DE10 / 2141A00 |
| Archive routines | E191F0 / E19AE0 | E1CB90 / E1D480 |
| Registry cell | 62D5060 | 62DA330 |
| Worker and stage dispatcher | 2043D90 / 2044830 | 2047740 / 20481E0 |

Check each instruction against the selected image in [the host layout](../../NativeModBase/unique_types.h). Indexed and RIP-relative references, bounds and function entries were compared separately. Steam 207C743 calls 2141950, default forwarding FBC2C2B reaches 207DE10. Steam 20478D1 publishes the registry before stage zero. The two offline image tests execute the original short-string inverse paths before and after the edit. The [parent tests](../../NativeModBase/tests/module_parent.cpp) exercise the original menu with fixture services. Neither test runs a Steam game.

## Name comparison and upper bound

On the same two images, Building calls the forward converter at 2078D93 / 207C743 and stores AX at +150. The independent row reader at 207A460 / 207DE10 writes its WORD at 207A5BB / 207DF6B. Both paths special-case the exact six bytes [NONE] as FFFF and preserve the previous field on an unknown ordinary name. The forward converter uses 50C20. Both scans compare byte lengths and fold individual bytes through 51370. This uses a locale facet from 4F6C0, slot +20. The default table 4ECC5F0 / 4ECF670 leads via 4CC70 to 43B2A18 / 43B62F8. The unnamed-locale branch maps ASCII A–Z to a–z. A named locale can follow another path. This does not establish Unicode equivalence or all runtime locales.

The inverse converters produce count, invalid or unknown(%i) outside the ordinary range. E19DBC / E1D75C compare with a sign-extended immediate byte. Keeping this instruction form sets a ceiling of 127 total values. Offline image tests exercised totals of 39, 40 and 127 and the original inverse routine for short names up to ordinal 126. The 63-byte name check covered table storage only. These tests do not establish live gameplay capacity or save compatibility.

## Two passes on the modded startup path

Two muted Ubisoft title-screen runs with a single local test mod (ordinary Mod9), no consumer DLLs. A temporary diagnostic host used the existing hook registry and backend. Matching SHA-256, 16 original bytes per entry, both direct sort calls and a null registry were required before activation. Entry observers preserved argument registers and tail-jumped to the original. Sort was observed on return with the original output vector still owned by the caller. Sequence numbers are observations across threads, not a synchronization mechanism. In the second run parser sampling restarted at each worker. The game was closed normally after each measurement.

| Second run, sequence | Thread role | Observation |
| --- | --- | --- |
| 0–1 | startup | Cache entry returns to E0424, worker entered with registry null |
| 2–10 | data tasks | Registry present. Stage 0, row from 7339D70, Building from 1FF0D1B, forward from 2078D98, stages 1 and 2 |
| 11–13 | loader | A5160 from 3BCAEE, A65DA then A6B56. One record each. First vector +00 path and +40 ID both end in the expected 12-byte fixture ID |
| 14–15 | original startup thread | Cache entry returns to A645B4, worker entered with registry null |
| 16–24 | data tasks | Stage 0, same row, Building and forward sites, stage 1 and another row from 207ADAA, stage 2 |

The first run also saw a second worker after both sorts. Its parser sampling limit was per process. Keeping the same mod selection in the second run does not establish a cache hit. Neither trace proves that an arbitrary active mod has finished patching or identifies the first access on every possible path.

Paired static evidence, Ubisoft / Steam. The initial jump at DF3E9 / DF689 preserves E0424 / E139C as the return site. The loader schedules a reload at 3BD20D / 3C04FD and 3BD214 / 3C0504. The due-time handler A5FDE0 / A63730 checks A619A0 / A652F0. A zero result leads to the reload at A5FFBD / A6390D, one cancels and two postpones. The old registry passes through the worker's deferred deletion task (52A7280 / 52ABE58 slot +10, 2045930 / 20492E0). A64598 / A67EE8 clears worker+40 and 204473E / 20480EE clears the global. The cache restarts at A645AF / A67EFF, before further property dispatch. The null global does not prove old users have quiesced. Preserve existing mappings and storage. A sort alone cannot authorize a table change.

Diagnostic ASI SHA-256 for the second run was 644f278657332e131b7a1120aa97e529f60312d0eaa6430371487fe356808ca9. Logs and diagnostic source are local test artifacts. Remaining cases include empty selections, repeated browser reloads, duplicate and disabled copies, subscriptions, actual cache hits and Steam runtime.

## Global registry access during reload

A later local Ubisoft diagnostic recorded a read access violation at 25E1A57 while registration work delayed the second cache startup. The original 25E1A50 loads RCX from 62D5060 and 25E1A57 immediately reads [RCX] before looking up GUID 7A3D3. The other thread has no null guard at this site. A second checksum can still appear after this fault. Both short and long mod names reproduced premature exit. No Steam crash claim.

Do not insert work between clearing the registry and starting its replacement. On the observed startup route, returning from the second sort at A6B56 still precedes scheduling the reload. A bounded normal-control-flow traversal from A5160 to A703F on both original images requires A6B51. This is a timing boundary only. It does not imply quiescence. Existing published pointers, ordinals and IDs must survive the transition. A local Ubisoft run using this earlier boundary reached gameplay, saved, reloaded and built a module using a new 25-byte name.

## Active mod source

The first sort applies ID and version selection (170BA7 / 171B27 and subsequent comparison) before A6950 resolves each path to a mod object. The first two activation predicates at A59CF and A5D96 precede this step. At A6A64 the selected object becomes the second argument of A3AC0 at A6A85. A3AFD keeps it in R15. A3B79 passes that object to B7400 in RCX. Only a nonzero AL on return to A3B81 takes the processing branch at A3B92. Recursive parent checks return elsewhere. B7400 consumes its selection copies. Do not invoke it again. The later list insertion alone does not prove a positive result.

On both images the LoaderModSource view covers three borrowed 32-byte string objects. The path at +48 is copied at A5C02 through 4E7F0 and used again at A3BDB. The ID at +D8 feeds the sorter at A5DF9 and the load message at A3C01. Length and capacity are unsigned 64-bit values at +10 and +18. Capacities below 8 wide or 16 narrow code units select inline storage, otherwise the first pointer addresses the data. Treat IDs as opaque bytes and validate UTF-8 before conversion. These records establish no ownership beyond the synchronous call. The second sort at A6B51 uses a different list, including potential exclusions.

B7C4E through B7C69 bind ModID to +D8. For modinfo.json the checks at B9854 and B94B9 distinguish a provider pointer at +68 from a filesystem root. With a null provider, B99A6 through B99CE join the wide root at +48, the wide relative subpath at +1D0 and then the filename. A non-null provider uses its own file access. Never fall back to a similarly named folder.

## Save boundary and identity translation

The following paired evidence comes from the same original hashes, 97 static instruction checks per image plus vtables and name, three private current-format Ubisoft saves, and isolated execution of the two original codecs. It extends [save publication](save-publication-audit.md) and [UniqueType state chains](enum-uniquetype-statechains-20261215.md). No generalized save capability is implied.

* MetaGameManager constructor 35D170 / 360460 publishes this+8 at 62B6F80 / 62BC260. Primary vtable 50B98F0 / 50BCF80 at +A8 gives 35FE90 / 363180. The +108 accessor at 4EB10 returns the name at this+10.
* The reading caller returns to A899D5 / A8D375 after selecting the manager. RDX is FileDB, R8 the context. Context DWORD +10 is 7 and archive byte +40 is 1. Consuming a field through the ordinary cursor before the children can move it past required data. Inspect the bounded current member and both dictionaries independently. A missing group can bypass the call entirely.
* Writing returns to A8A89F / A8E23F with 11 and 0 respectively. The initial eight-byte group header is a candidate for B1840 before the original manager. Deferred children invalidate an earlier proposal to write after the original returns. B1EE7 increments the attribute dictionary WORD unchecked. Distinguish scheduler, backup, upload and direct recovery. A ready snapshot can bypass the writer. A callback is not confirmation of durable storage.
* Each of three archive members began with the manager, then MetaGameObjectManager before GameSessions. The group ID happened to be 2. Resolve it per archive. Footer DWORD +4 was one less than the number of nonempty atom IDs in each member.

For the tuple at E19EC0 / E1D860 the GUID is at +0, Type WORD +4 and ObjectID +8. The Type wrapper E831B0 / E86B50 returns directly to E1A197 / E1DB37 for reading and E1A1CE / E1DB6E for writing. Distinguish its recursion. The regular record is Type/value/id with a two-byte ID. With matching FileDB and cursor, 99350, 99860 and 9C440 read that ID. 98F20, 99860 and 98EC0 write it. Missing Type leaves the initialized ordinal alone. An unrecognized ordinary ID can already have collapsed to FFFF after the original reader. Legacy numbers and names need separate handling.

Offline fixtures with a private allocator adapter and 43 table entries executed 260 checks per original image with 1,212 allocations and matching frees. For ordinals 0, 14 and 37–42 the regular helper sequence reproduced the finalized original bytes. In a deliberately mismatched process, ID 67 resolved directly to ordinal 40 but needed 42 for its saved owner. The directory mapping recovered 42 and reproduced the original bytes. ID 1000 resolved to ordinal 41 only with translation. The legacy DWORD 0x1012D yielded 301 despite the table size. These checks do not establish live archive ownership, game load completion, unknown-format recovery or the survival of missing assets.

A follow-up fixture on both images finalized a synthetic MetaGameManager with Type/value/id followed by a NativeModBase buffer via B1840, then parsed it again via 99120. Three cycles preserved an unrelated record and the removed owner's assignment through reactivation. The incoming lookup rejected newly assigned ID 1001 until the next archive. Totals including the original cases were 302 checks and 1,357 matched allocations and releases per build. Six unmodified disposable data members (46,053,392 to 46,377,192 bytes) independently yielded manager ID 2 and no host field. Both dictionaries end at eight-byte boundaries. Truncating only the last padding byte with an intact footer must fail. Local fixtures are in ModDrafts/EnumLab/out/save2. These are isolated writer and reader checks, without the game's asynchronous save scheduler.

Both writer profiles use the field dictionary at FileDB +50. On a missing key B1EDA reads its next unsigned WORD at +90, B1EE3 stores the assigned number, B1EE7 increments AX and B1EEA writes it back without checking overflow. This is a borrowed dictionary during an exclusive write only. Require a new named field in 0x8001–0xFFFE before B1840 and check its actual ID and appended bytes after reacquiring the stream. Neither the pointer nor its counter establishes exclusive ownership or completion of parallel writers.

## Deferred child data and single-player observation

In the paired images the GameSessions path 73EBC0 / 742480 calls 743160 / 746A20 and then 723A80 / 726D60. A mode-11 write can submit a child with R8D = 1 to 9D090 at 72403A / 72731A. The child borrows both parent dictionaries (9D2D1–9D2DD). The attachment stores parent length at +0 and child FileDB at +8. The call at 9D382 uses the +B0 queue for this case. A8A91B / A8E2BB waits for +A0. The finalizer 993E0 also waits for +B0, sizes recursive children at 9D020, interleaves them at 9CED0 and appends the root close and dictionaries. A post-manager dictionary counter check can race with the deferred work even when earlier world workers have already finished.

On Ubisoft 34203 an isolated observer recorded one fresh SP game, two reloads, four writes and a separate mode-10 call on exit. Both mode-7 reads occurred inside stage-4 finalization before session enqueue. The selected pair at +110/+118 distinguished three generations despite repeated loader and manager addresses. One thread finalized and handled the exit backup. Another consumed queue nodes and wrote ordinary snapshots. The mode-11 writer saw length 8 on entry and the matching slot-3 pointer. The exit backup had no pending pointer at +130. A thread-local owner or a required pending pointer would lose valid requests. No UniqueType tuples occurred in this unmodified early-game sample.

A local replay split each of the four saved data members at SessionData, simulated a new first field and shifted the other named attribute IDs and dictionary accordingly. Both original merge routines reconstructed the expected record bytes and the original parsers opened GameSessions after the host field. Allocation counts balanced at 5,877 per image. This exercises a simulated attachment with completed bytes. It does not execute the asynchronous scheduler or demonstrate live save extension safety. Local evidence in ModDrafts/EnumLab/out/meta-trace and out/save2/merge.py, unavailable in a clean checkout.

## Ordering constraints

The integrated loader returns a first sorted vector at A65DA in both profiles. Its 98-byte (hex) records carry path, name and ID at +0, +20 and +40. A6B56 belongs to a separate sort. Startup paths through 2037DB0 / 203B760 can publish the registry independently of the loader pass from 3BCAE9 / 3BFDD9. The first sort is not proven to precede the current startup gate. Measure first use and reload separately before enabling dynamic content.

The meta manager call at 360B39 / 363E29 precedes GameSessions at 360CA7 / 363F97. Its child dispatch at 70656C / 70984C can already deserialize the MetaObjectMap (9E30EB / 9E6A3B). Session callbacks alone are too late for a general saved mapping. The pre-meta load boundary, successful publication, cancellation and translation of process ordinals versus saved identities require separate runtime tests.

## Save result propagation, 2026-12-25

Static check of the same two original PE profiles above, Ubisoft / Steam RVAs. Compared decoded calls, branches and flag stores at the caller boundaries using the local Capstone reader and the PE unwind spans. The following differences are between save routes within each executable.

- The builder at A89E96 / A8D836 tests AL from the mode-11 writer and skips compression at A89F7E / A8D91E on failure. On a normal writer return, the request has already received its snapshot-ready byte at +43 (A8A92D / A8E2CD). The compressor separately sets +42 at A8E8D3 / A92273.
- The scheduler checks +43 at A85BC9 / A89569. It can skip a rebuild. Immediately after the builder call at A85C0B / A895AB it reloads the request and gates submission on +42 at A85C18 / A895B8. It does not consume the builder's AL as a cancellation decision.
- The call at A8C8BC / A9025C branches on AL before A8C8FC / A9029C. In contrast A87CA1 / A8B641 reloads the pointer at loader +160 and tests the pointed byte. A zero there can proceed to A87CEF / A8B68F independently of the builder's AL.

Consequently, substituting a false return after serialization does not establish a safe cancellation mechanism across these callers. No proof of a later retry, failed disk submission or ownership of the +160 flag follows from these instructions. No live fault was injected.

## Region UI reader comparison, 2026-12-25

The local script ModDrafts/EnumLab/out/region/compare.py rechecks both image hashes and all 415 first and additional source records of the [Region specification receipt](../reference/enum-region-specification-20261215.json). There are 413 distinct listed function RVAs. Searching within ±10000 hex among identical-length first unwind spans and comparing decoded bytes after normalizing external rel32 transfers and RIP-relative references gives 287 single candidates, 15 ambiguous candidates and 111 without a match under this rule. The latter include missing unwind entries, tiny bodies and indexed absolute RVAs. These counts do not measure semantic coverage.

| Property | Constructor Ubisoft / Steam | Vtable Ubisoft / Steam | XML reader at slot +8 Ubisoft / Steam | Checked indexed references to Region names |
| --- | --- | --- | --- | ---: |
| ColorConfig | 208C580 / 208FF30 | 52B0F48 / 52A9068 | 208CFF0 / 20909A0 | 6 |
| ConstructionMenu | 2191790 / 2195140 | 52D8480 / 52DBC50 | 2191D20 / 21956D0 | 4 |
| ItemFiltersScene | 22997F0 / 229D1A0 | 52E4A78 / 52EBA10 | 2299990 / 229D340 | No indexed substitution needed |
| ObjectmenuKontorScene | 2303460 / 2306E10 | 52EEC30 / 52F23B0 | 2303690 / 2307040 | 2 |
| ObjectmenuCommuterHarbourScene | 2300910 / 23042C0 | 52EEF50 / 52F2220 | 2300B50 / 2304500 | 2 |

Each matched constructor references its own vtable. For the four readers requiring indexed displacement changes, independently checked the instruction lengths and the exact operand bytes against the table pairs. The eight pointers at 5199830 / 519CED0 resolve in order to Meta, Moderate, Colony01, Arctic, Africa, Mod1, Mod2, Mod3. The first eight strings at 52CE090 / 52D1A00 and 52C12C0 / 52C4570 identify separate color and rarity lists. The ten bytes at 504D9D9 / 5050A59 are decimal digits. With those specific indexed references accounted for, the normalized first spans agree. The comparison does not certify external callees, all array lifetimes, gameplay consumers or the safety of a ninth entry. No runtime change.


## Region specialist pools, 2026-12-25

The [capacity audit](enum-region-capacity-20261215.md) also applies to the Steam specialist pool geometry. Local tourism.py in ModDrafts/EnumLab/out/region checks the two image hashes, the original capacity ranges and 16 paired unwind spans. It checks calls between the selected functions independently of the normalized external displacements. In the XML reader the indexed operands for two other name tables, decimal digits and Region change. The Region references are 2101A08 / 21053B8 and 2101A43 / 21053F3. The default helper and vector copy helper have multiple normalized candidates. The original XML calls select 20FEE10 / 21027C0 and 20A7710 / 20AB0C0. The latter is also the target of 21029BB / 210636B.

| Boundary | Ubisoft RVA | Steam RVA |
| --- | --- | --- |
| Construct eight headers at +1F8, stride 18 hex, call site | 20FFD3C | 21036EC |
| Destroy the same array, call site | 20FFE55 | 2103805 |
| XML reader, first following notification field address | 2101AC6 | 2105476 |
| Copy, first following DWORD read | 21029CB | 210637B |
| Live pool selector, signed Region WORD load | 10054D7 | 1008E77 |

An independent decode of the two originals confirmed the signed load, addition of 15 hex, multiplication by three and eight-byte scaling with no intervening upper bound. An ordinal of eight would read the four DWORDs at +2B8 through +2C4 as two pointers. The selected XML and copy loops each stop at eight. This check covers neither general allocator behavior nor the separate happiness path on Steam. No ninth ordinal was installed.


## Filesystem selection and archive sources, 2026-12-25

The online path and ZIP handling are separate. On both original profiles the two gates at 3C0ECF / 3C41BF precede 3C0EEA / 3C41DA calling 3B0710 / 3B3A00. The resulting paths reach A39C0 at 3C0F48 / 3C4238 with R8B zero. A39C0 stores the flag at +20 in a 28-hex-byte search record. The local roots use one. The flag reaches the mod object at +90 via the call at A5885 and store at B5916. The online numeric ID is at +1C8. The provider pair at +68/+70 is independent.

* B7400 first delegates to a parent at +1F0. A local object with +90 set is excluded by an exact narrow ID match against the optional string set. Otherwise the online branch admits a matching numeric key or an absent numeric set. The by-value parameter copies are consumed even on a negative decision.
* B53F0 copies a supplied archive pair, otherwise tests for a ZIP path at B5B47 and can construct CSortedZipArchive and assign the pair at B630E. The child path at B671D through B67E0 can include a filesystem subdirectory. At B689D a null provider selects an empty fifth argument string (B68EB through B6912, copied at B6BF3). B6C1E through B6C49 forward the parent pair and flag. In this branch B5522 stores the already prepared filesystem path at +48 with no second suffix. A nonempty archive suffix can instead contribute to a virtual path. Do not read it as an ordinary folder.
* In the archive branch the metadata reader calls B4FF0 at B957D, then B51E0 at B958E. B4FF0 searches a folded name tree. B51E0 uses the selected entry's original path at +138 and calls CE6D0 at B52A0. The latter allocates a 19000-hex-byte scratch block and repeats reads and vector appends at CE860 through CE897. That block size does not limit the accumulated file length. This observation does not establish a bounded XML source or authorize retaining a loader object.

Local selection.py under ModDrafts/EnumLab/out/loader compares 17 paired unwind spans and seven selected direct calls after verifying the two hashes. It allows relocated RIP references and external call/jump operands. The isolated SelectionProbe in the adjacent save2 test project called B7400 on both originals with synthetic one-node sets, a parent and two roots sharing a folder name and ModID. Switching exclusions selected the expected enums.xml in each iteration order. The source callback and table publication ran in private images with an empty registry. Each profile passed 113 checks with 62 balanced fixture allocations. This does not execute discovery, sort, the live provider, an authenticated subscription, a hot reload or ZIP decompression.

## Region archive routes and load order, 2026-12-25

All pairs below are Ubisoft / Steam RVAs in hex. Local region/archive.py checked 42 paired bodies, 76 selected transfers (56 distinct caller/callee pairs), four virtual slots per image and the table contents on the two pinned originals. The isolated RegionArchive fixture executed 662 checks per image with 3,482 balanced fixture allocations. These are three distinct representations.

* MapGeneratorSettings uses lowercase region. From 723A80/726D60 through 728860/72C120 the call in 1186EF0/118A890 at 1186F5C/118A8FC supplies WORD +0C with default 1. The numeric helper 7D0FC0/7D4930 sign-extends to a DWORD. A default produces an empty group. Eight survives, 45670008 hex becomes eight on import, a two-byte field or absent container gives one. Numeric acceptance does not validate consumers.
* The name writer BDA300/BDDCA0 uses 5199830/519CED0 (Meta, Moderate, Colony01, Arctic, Africa, Mod1 through Mod3). Equal defaults and ordinals at or above eight omit the name. The locale-dependent reader 213A950/213E300 was inspected statically only.
* The AI ID codec BDABF0/BDE590 uses WORDs 0,1,2,3,4,9,10,11 at 5105AD0/5109160. In particular Mod1 has ordinal five and ID nine. Resolve by the caller and table, since a similar Steam body at BE0940 references another table. Tests cover ID conversion, direct and nested export and present ID imports. Missing ID coverage reaches the inner reader only. Full legacy fallback remains open.

MetaConstructionAI at E22780/E26120 reaches UnlockHanlder (archive spelling) +D0 via 18BB420/18BEDE0. Requirements at +8 has stride 10 hex. Read 1909180/190CB40 and write 18F5D30/18F96F0 reach 1463180/1466B40, row WORD +0 default one, then BD7D80/BDB720, BDAF30/BDE8D0 and the AI codec for Region/id.

ConstructionAI at D38F60/D3C900 passes +30 on the observed tags to 1457360/145AD20. The selector 1457E50/145B810 uses +118 or [+120]+80. The call at 1457B26/145B4E6 passes the selected object to 148BAB0/148F470. SessionGUID +BC and Region +C0 belong to that inner object. Read 148BDAC/148F76C and write 148BDEA/148F7AA use BD50E0/BD8A80 with default FFFF, nesting value above the ID.

The local region/scan.py decoded 14 distinct Ubisoft save copies by hash, including embedded sessions. It found 14 empty lowercase groups, 56 direct groups with 30 explicit two-byte IDs of four, and 42 nested IDs of one. This sample does not cover every session type.

### Profile before manager

A86B80/A8A520 accepts four shared pairs into loader +40 with presence at +80. When [R8] is zero and byte [R9+40] is nonzero the call at A86BFC/A8A59C enters 9CF450/9D2DA0, which can already call the profile reader at 9CF926/9D3276. This is a separate earlier route. A86B1C/A8A4BC supplies a zero pair and a set presence byte, satisfying both tests. A86217/A89BB7 instead passes a copied pair. Three other calls into the same header helper at 343A98/346D88, 9CF3BB/9D2D0B and 9D1826/9D5176 are independent of this acceptance check. The local region/header.py validated 13 direct transfers across these four targets on each original. Indirect routes remain possible.

On the ordinary saved branch A86FA0/A8A940 selects +110 from +30 and calls A89370/A8CD10 at A871DF/A8AB7F with loader +40. Header +50 goes through 99120 at A894ED/A8CE8D and CorporationProfile at A8950C/A8CEAC before data +70 at A89933/A8D2D3 and the manager virtual +A8 at A899CF/A8D36F. Export A8A060/A8DA00 likewise writes the profile at A8A631/A8DFD1 before the manager at A8A899/A8E239.

After successful parsing the early helper sets mode five at 9CF90B/9D325B. The later path sets seven at A893FF/A8CD9F. The dispatch at 217881/21AC21 admits modes five and eleven for PeerData. The distinct test at 21817C/21B51C selects mode seven for an optional Settings group via 234EB0/2381A0. Both can reach the same settings codec, so a probe before finalization cannot establish coverage of PeerData.

The profile path 9E4720/9E8070 to 217840/21ABE0, 234320/237610, 23FB70/242E60, 218700/21BAA0 and 226200/2295F0 reaches fixed settings counts. The active FileDB frame at [db+90] minus 10 hex supplies a node count at +28. RightClickMenuSettings clamps to eight at 226537/229927 with stride 50. ConstructionBarSettings +280 clamps to eight at 226916/229D06 with stride 30. ButtonConfig at 25A990/25DC80 has limit nine and QuestTrackerSettings at 2269B3/229DA3 has limit eleven. Each sampled header contained 128, 128, 1152 and 176 respective tag1 groups under PeerSettings. Counts alone do not prove the meaning of each axis.

A private read-only probe on two Ubisoft single-player continues compared the data vector start, size, field state and field bytes before ordinary finalization with the manager input. Independent decoding confirmed header/data byte lengths 469832/46120856 with no field and 470088/46171200 with a 165-byte field. This establishes availability for these two loads only. It does not cover the earlier conditional reader, other profiles or Steam execution. No ninth region enabled.

## Selection replacement and queued snapshot, 2026-12-25

At A86FD9/A8A979 the first shared assignment in finalization calls BA870 with destination loader +110 and source +30 on both profiles. It retains the incoming control at BA894 when present, stores the incoming pointers at BA8B2 and BA8BE, then releases the old control. The ready byte store at A86FDE/A8A97E follows. In particular there is no requirement that the incoming addresses differ.

The loaded dispatch A85B10/A894B0 calls the subscriber through +18 at A8DC59/A915F9. The scheduler later checks pending +130, calls its gate at A85BB9/A89559, and can call A89E30/A8D7D0 at A85C0B/A895AB. The builder retains a second copy, reaches the writer at A89E96/A8D836 and tests AL. With AL zero the scheduler can retain the original unready request at +130.

The paired private fixture in NativeModBase/tests/slot_ore_publication.inl uses an actual scheduler, subscriber dispatcher and builder with a mock positive gate, no clock update and a replacement writer. A synthetic subscriber sets the pending pair. Both profiles reached the writer only after the callback returned, with the original selected pair and a control count of three (pending, scheduler, builder). The substitute consumes its copy and returns zero. The remaining count after the tick was one. No evidence of spontaneous nested ticks, successful disk writes, interruption or general cancellation follows from this fixture.

The same fixture repeated the scheduler with the retained unready request. Both builds reached the writer again without repeating the loaded notification. Setting snapshot-ready +43 while leaving compression +42 clear skipped the next build and kept the request. This shows a possible retry with the simulated positive gate, not a guarantee of progress.

The teardown dispatcher requires the manager and a zero readiness result from 722E10/7260F0 called at A8DCF5/A91695. At teardown +C8 state 2 the branch at A8E2A9/A91C49 can bypass the wait, run A87A10/A8B3B0 and advance, or call A87830/A8B1D0 and set state 3. That helper first checks pending +130, returning early if occupied. Its candidate creation call is A878F4/A8B294 to A87E30/A8B7D0. In that target the ordinary empty branch stores the object at A88A7F/A8C41F and control at A88A92/A8C432. An existing request can instead receive a string update at A889C5/A8C365. State 3 branches through A8DD14/A916B4 and tests pending at A8E281/A91C21. In the isolated test, directly entering state 3 with the retained request kept state 3. Running the original pair reset 858E0 on +130 under a fixture reference cleared both pointers and the next step reached state 4. Submission calls this reset at A8B791/A8F131 and the scheduler at A85C65/A89605. No universal wait or ownership of other direct backup paths is inferred.

## Shared membership predicate and Region GUID index, 2026-12-25

The local region/mask.py checked the two PE hashes, 415 original records and nine normalized pairs. Scanning executable sections for E8/E9 transfers to 9D9900/9DD250 and joining them to decoded operands gives exactly four sites per profile. No exclusion of indirect callers is implied. The helper requires unsigned RDX below eight, reads DWORD [RCX+4*(RDX>>5)] and returns bit RDX&31 in AL. The out-of-range path calls 22FDB0/2331A0 followed by INT3. That path was not executed.

| Source | Ubisoft / Steam transfer | Input |
| --- | --- | --- |
| Newspaper | 9AFF0C / 9B385C tail jump | +178, GUID lookup at 9AFEF1/9B3841, independent unsigned WORD bound seven |
| Building AI | 147B91B / 147F2DB | +16C and sign-extended runtime WORD +C0 |
| Military AI | 106DD02 / 10716A2 | +3E0 and classification from 10782C0/107BC60 |
| Ship path | 1AFD766 / 1B01126 | table indexed by the result of DDA410/DDDDB0 |

Only the first two are the Region uses identified by the [mask width audit](enum-region-mask-width-20261215.md). A global bound change would also alter the other domains.

The original 2039FA0/203D950 binary search accepts a sorted span at +160/+168 with signed DWORD GUID and WORD ordinal at +4, stride eight. The isolated RegionArchive test on each image used nine synthetic rows. Every exact hit returned the supplied ordinal including eight. Gaps and out-of-range keys returned FFFF. This does not establish that the game builds a nine-row index or that downstream callers admit eight. For all 256 low bytes and each of the eight admitted positions the original predicate returned the same bit before and after a test-only translation of bit eight to nine. The extended fixture including the earlier serialization controls passed 8,867 checks per image with 3,482 balanced allocations.

## Tourism specialist selection and inheritance, 2026-12-25

The generated TourismFeature reader 2100650/2104000 opens RegionSpecialistPools at 21019A0/2105350. For each of the eight names at 5199830/519CED0 it first assigns from the parent or default using 20A7710/20AB0C0. On successful group open it calls 20FE910/21022C0 at 2101A31/21053E1. The loop bound is eight at 2101A6B/210541B. The next four DWORDs at +2B8 through +2C4 are SpecialistNotification, SpecialistNotificationNoButtons, SpecialistSideNotification and FirstIslandShipArrivalNotification. Extending the loop in place would overwrite them.

At 20FE94D/21022FD the presence test 8CBC0 controls resetting the end pointer before 8C250 opens SpecialistPools. Child Item records may obtain an inherited row via VectorElement and InheritedIndex. The unsigned bounds comparison at 20FECF8/21026A8 rejects out-of-range indices. The default helper is 20FE870/2102220. The row reader 20FE680/2102030 handles CityLevel as a WORD using 22 names at 52BD9E0/52C0D60, from Hideous to Exquisite, with [NONE] as FFFF. Unmatched text retains the initial level. Pool is a DWORD at +4. The copy loops transfer these fields separately, skipping the two padding bytes.

The selector 1005420/1008DC0 resolves TourismFeature on asset 2001173 through 20120E0/2015A90 before entering area scope 25CA40/25FD30. It obtains the level from [area+58]+1EC, uses E9320/EA2A0 and 890B20/894470 to resolve the session's region GUID, then 20227E0/2026190 to read Region +18. The signed WORD indexes +1F8 with stride 18 hex without a bounds check. The first matching level wins even with a zero GUID. Empty lists and misses yield zero.

The paired enum_pools tests run these original selectors in private images with synthetic registry callbacks, session and area objects, and a reserved TLS range. Per profile, 1,131 calls cover eight stock lists, projections of nine and 32 lists, 22 levels and one miss, duplicates, empty rows and four missing-context cases. Separate calls to the original copy and list readers with preallocated storage and synthetic nodes confirmed inheritance when the group is absent or differently cased, and clearing on an empty exact group or one trailing space. A further 28 nonempty synthetic groups per image exercised the original Item reader with three test substitutes in the private image. ASCII folding at 51370, decimal conversion at 43EE600/43F1EE0 and the zero default row at 20FE870/2102220 replace dependencies on runtime initialization. All 22 levels resolved in order. With no Pool override, index one retained GUID 456, [NONE] set FFFF, unknown level text retained the inherited level, and indices two and minus two fell back to the zero row for a two-row parent. This tests the generated traversal under those substitutions. XML byte parsing, locale behavior, numeric error handling, allocation growth, live hooks and game-owned lifetime remain untested. Checking a caller-supplied ordinal cannot guarantee the later independent Region read. The test-only projection therefore puts the zero header at index 32768 in a separately owned array of 65536 headers (1.5 MiB). Subtracting 21 headers gives the selector's expected base. In the nine-list case another 65,527 original calls per image with WORD values 9 through FFFF all returned zero, including signed -32768 and -1. Only 32 lists can be populated in this experiment. No other property consumer may use that interior pointer. Live routing, lifetime through reload and all other fixed consumers remain gated.

## Area happiness and persisted city-size index, 2026-12-25

The full writer spans [AB3F50,AB4176) and [AB78F0,AB7B16) each cross eleven unwind records. Paired decoding joined asset 141576, getter 20106E0/2014090 (property 19E), session, GUID and region getter. See the [earlier Ubisoft state audit](vanilla-tourism-spawn-20261214.md). The unsigned branch AB3FD0/AB7970 exits without writing for an existing ordinal above seven. A missing Region asset or property instead selects ordinal one. The disabled row path clears only +54. The row at +40 with stride 28 hex contains a flag, vector at +8 and float factor at +20 hex.

AreaHappiness serialization AB1CC0/AB5660 passes +A4 as citySizeIndex, default minus one, through the tail jump AB2679/AB6019 to 99720. In the writer every index except minus one selects the required WORD at rule+8 at AB407F/AB7A1F *before* testing the logical length. Rule stride is twelve bytes. The subsequent loop starts at the cached position or zero. Shrinking the rule list across saves therefore requires separate validation before this call, even if the Region ordinal was translated correctly.

In enum_pools both original writers ran with synthetic session and population callbacks. With current level ten the two rows required levels six and twelve at populations one and five. Cached index one retained level twelve after population dropped. A physically allocated third control row with level seventeen beyond the two-row logical end produced minus seven times the region factor for cached index two across all eight regions. This control never accessed unallocated memory. Missing Region yielded contribution eight via ordinal one. Ordinals 8, 31, 8000 hex and FFFF preserved all receiver bytes. This establishes behavior under supplied states, not that any particular save has a stale index or that every load reaches this writer before validation.

## Happiness configuration and single-region input, 2026-12-25

The [regional owner audit](enum-region-expansion-20261215.md) is supplemented by paired decoding of the property reader at 2266E10/226A7C0 through 2267168/226AB18 exclusive. It selects parent+40 or the eight-row default from 22668C0/226A270. Regional copy 2266670/226A020 jumps to 7665670/183483F0. Reset 2266610/2269FC0 jumps to 7663310/18346D50. Both copy the nested lists through 22EF3C0/22F2D70. The latter was matched by the actual calls and the full split span, since its first unwind record has two Steam candidates.

The AttractivenessConfig reader calls 2266470/2269E20. Its destinations 76614C0/183458D0 open Region, iterate eight names at 5199830/519CED0 and invoke 2265E50/2269800 with a destination, reader and inherited row. The local paired check matched 109 instructions by control flow with a seven-byte XOR at 76615C5 only on Ubisoft's other branch after 8B280. The fixture uses read mode (+91 set) and does not execute this difference. The 12-byte CitySizes reader 2265B90/2269540 reads Population, Amount and RequiredAttractivenessLevel. The separate scalar HappinessPerAttractivenessLevelDif uses 90960.

The isolated enum_pools fixture copies eight regional rows into preallocated storage and supplies Mod3 plus an extra named group. The original loop only updates Mod3 from XML. After a missing-name control, 8C250 opens the extra group by name in both images. The single-row reader can separately process that group, inheriting population 321 and overriding amount, level and factor. This is a node-level experiment. Test substitutes supply the default row and city element, ASCII folding and decimal integer and floating conversions. All eight original regions also ran through a differential comparison with the host's value calculation across 1,440 combinations per image of list length, valid cache, level and population, including signed levels and negative factors. Additional checks covered an unallocated empty list, signed negative thresholds and required levels FFFF and 8000 hex. Invalid cached positions are rejected by the value calculation before any population lookup. No recovery policy, live registration or allocation across native and host heaps is implied.

## Menu rows in the profile archive, 2026-12-25

The settings codec 226200/2295F0 selects right-click wrapper 242F40/246230 and bar wrapper 242FC0/2462B0. The direct calls identify the correct Steam right-click wrapper among three similar bodies. Both button routes reach 25AB80/25DE70. This encodes BuildingGUID as four bytes through 99720 and IsProductionChain as one byte through 99A40 with zero defaults. Each in-memory row is eight bytes. The last three bytes do not participate in this record.

Right-click settings at 25A230/25D520 serialize IsLocked from a global byte at 62D0910/62D5BE0. The row-local LockPosition is eight bytes via 25A180/25D470. On read the ButtonConfig loop takes the smaller of nine and the child count. The two PinConfigLeft and PinConfigRight headers at offsets zero and 18 hex use 25AC40/25DF30. Their own loop resizes to the child count and does not apply the nine-button clamp.

An isolated FileDB test on both originals wrote left lists of every length from 0 through 17 and corresponding right lists of 17 minus that count. Both sides restored their exact lengths, GUIDs and flag bytes into preallocated storage. The nine-button case used the native wheel writer. For other lengths the fixture composed matching groups with the native lock-position and button writers. The original wheel reader retained the initialized suffix for short input and left the next guard untouched for long input. Missing IsLocked reset the private global from one to zero. A one-byte field containing one written via 99A40 set the global to one. A test mapping then routed the decoded values for synthetic peer 15 from saved ID 12 to runtime ordinal nine and back to eight in a fresh mapping after a separate NEE3 encode/decode. The extended RegionArchive run passed 10,075 checks with 5,504 balanced allocations per image.

These are isolated row calls with a synthetic association after decoding. The normal outer arrays still stop at eight. The test did not serialize extra regional menus through the game profile, exercise native pin reallocation, resolve UI widgets or change game saves.

## Menu defaults, profile repair and local pin changes, 2026-12-25

The settings receiver has eight 50-hex-byte wheel rows at offset zero, with the first button at +8. The eight 30-hex-byte bar rows start at +280, with the right header at +298. The profile loop at 2181F0 on Ubisoft calls 2272B0 sixteen times with stride 568 hex. The paired settings resolver 219040/21C3E0 reads the storage discriminator at +5730 and uses inline or indirect storage at +B0.

The full initialization spans 226B50–226DA7 and 229F40–22A197 (ends exclusive) require asset 17D7863 hex, property 229 via 20191E0/201CB90. For each of eight regions the initializer also requests 7A18B hex, property 234 via 2019CE0/201D690. Missing wheel data does not prevent bar updates. Wheel sources at property +18 with stride 18 hex supply at most nine positions. Bar sources at +350 and +368 with stride 30 hex supply two lists. A non-null asset with property 110 via 20078E0/200B290 supplies the DWORD at property +10 and a cleared chain flag. Null or unresolved sources leave wheel positions alone and are skipped for bars. Bars append even to populated sides.

In contrast, 2272B0/22A6A0 (757 bytes) requires both menu properties. Each side is filled only if empty. Within the wheel source length capped at nine, a nonzero existing GUID survives when its registry lookup has property 3 via 1FF6C00/1FFA5B0. Otherwise the same source resolution is attempted. A failed replacement leaves the old slot untouched. The private RegionArchive comparison used the original four getters and preallocated destinations. Across 2,496 rows per build it varied missing menus, wheel length 0 through 12, populated sides, absent references, wrong properties, zero GUIDs and existing validity. Registry dispatch was synthetic. Neither allocation on growth nor live profile timing was tested.

Pin editing 24AC150/24AFAC0 (401 bytes) sends or queues an event before local validation. The synchronous target 24AC2F0/24AFC60 emits the index, side, GUID and chain byte after two context fields. The local path asks 226150/229540 for settings and traverses the list from registry +208 matching node +14 against the current ID. A missing match or unsigned WORD at +10 above seven selects ordinal one. Nonzero side selects left. A negative or out-of-range signed index skips both stores and refresh. Otherwise the routine writes the GUID and chain byte before calling 24AA230/24ADBA0.

On both hash-checked private images 1,386 combinations each exercised the synchronous branch, with substitutes for event delivery, peer lookup and refresh. The tests compared all pin bytes and settings headers and checked the corresponding value update in a separate extra-region row. The original loop still redirects ordinal eight to one. No deferred delivery, actual repaint, live extra-region routing or persistence of interactive changes was demonstrated.

The pin event identifier AC7A861B hex links the sender to dispatcher 14FE140/1501B00. The equal branch at 14FE348/1501D08 reaches the call at 14FE39A/1501D5A. The handler 1503800/15071C0 reads the six fields after optional context fields. The comparison at 1503A30/15073F0 skips the profile write when the transmitted WORD equals the result of 3DB030/3DE320. The other branch acquires the profile, resolves the supplied region GUID through the same list with the same ordinal-one fallback and uses the transmitted peer index rather than the local selection. Both complete dispatcher and handler spans matched after joining their external references. This is static evidence only. No multiplayer or remote events were run.

## Region lookup used by local construction pins, 2026-12-25

The paired initializer 2040C60/2044610 holds the receiver in R13. Its loop beginning at 2040E0D/20447BD clears receiver +200 hex via 22E510/231900. It enumerates property 2BF through the asset registry at 62D5060/62DA330, virtual +28. For each asset with both getters it takes the GUID DWORD at property 3 +10 (1FF6C00/1FFA5B0) and the ordinal WORD at property 2BF +18 (20227E0/2026190). At 2040E7B/204482B it supplies this pair to 20A5A10/20A93C0. The return is ignored. The initializer's full 8,079-byte body matched after displacement normalization. Only the relevant external calls and references were joined.

This insertion hashes both bytes of the WORD. Equal keys return the existing node with a zero insertion flag before allocation. An inserted node is 24 bytes with the ordinal at +10 hex and GUID at +14. The list sentinel is at table +8. The local pin consumer uses the same offsets relative to the object reached via 62D5050/62DA320. It scans the list by GUID. This differs from the signed GUID binary search at 2039FA0/203D950. The matching offsets do not by themselves establish runtime object identity or lifetime.

The [session context audit](enum-region-statechains-20261215.md) is consistent with the paired 2A4F50/2A8240. State 7 at +20 hex returns zero. The normal path uses the context's own Session GUID at +8, a virtual +18 lookup and property 2C0 via 20228E0/2026290 to obtain the Region GUID DWORD +10. It does not read the ordinal from a saved map setting.

RegionArchive ran the original insert, clear, context getter, Session property getter and local pin writer together on both private images. Two cycles each supplied ordinals 0 through 31, 8000 hex and FFFF to a synthetic 64-bucket table. Each duplicate key carried a different GUID and retained the first node. The same 140 selection checks per image included low and high-bit GUIDs, duplicate misses, state 7 and cleared lists. The table admitted ordinal eight but the writer still changed ordinal one. The private allocator counted 5,644 allocations and releases per image including all other fixture cases. No rehash, full initializer execution, live mapping, asset ownership inference or game UI was tested.

Two caller pairs explicitly join the global receiver. A65D33/A69683 and A66647/A69F97 load RCX from 62D5050/62DA320 directly before calling the initializer at A65D3A/A6968A and A6664E/A69F9E. Thus both call sites build the map at the global used by the local pin path. A separate tail jump at 2037EEB/203B89B forwards the receiver supplied to 2037E40/203B7F0. This does not prove that the global stays constant between initialization and UI use.

Two additional eight-row runs used GUID 500 for both ordinals three and five. Both insertions succeeded. Reversing which of those keys was first in the linked list changed which ordinal received the pin. This demonstrates first list match, without assuming insertion order survives rehash. The expanded run passed 65,857 checks per image with 5,660 balanced allocations. The fixture used 64 buckets and only exercised the dense clear branch.

## Local peer and Region property join for pins, 2026-12-25

The sender's local peer getter 3DB030/3DE320 jumps to 68FCF90/F3ABCD0. The entire 102-byte destinations agree after matching references. Like profile selector 219040/21C3E0 they use global 62D08C8/62D5B98 minus eight. With a list at +198 hex they get the local key through +38 and 1069E0/107960. The selected key is at +788 in the object behind +10. An empty key skips lookup. BAE4E0/BB1E80 scans rows with stride B0, comparing the field at +20 through 4E920 (both). On success the raw peer getter returns the leading WORD. No context or no match yields zero. The profile selector substitutes slot zero for values above fifteen. These are different contracts.

The pin settings getter 226150/229540 loads 62B6F70/62BC250 minus eight and calls A85C80/A89620 with +198. The latter copies the selected pair at +110/+118, incrementing the control block's strong count at +8 when present. The settings getter calls the profile selector, releases the reference and returns a borrowed pointer. The private test supplied a live control block with count two and checked restoration of that count. This does not grant ownership of the returned pointer. A separate join of 2364C50/2368600 identified the Region property lookup via registry virtual +18 and the direct tail jump to 20227E0/2026190 among several identical-looking getter wrappers.

RegionArchive supplied a synthetic list with one nonmatching and one matching short key, a null lock handle and inline profile storage. The original raw getter and profile lookup ran for all 65,536 peer WORDs on each image. The test also covered a missing context and no matching key. A temporary MinHook interception on the private 24AC150/24AFAC0 entry then used the original context GUID getter, Region asset lookup and peer getter. Eight original ordinals reached the trampoline. Four negative cases covered a duplicate asset ordinal, past-end logical slot, raw peer 16 and missing property. Two edits targeted the extra Region at ordinal eight, peer 15 left and peer zero right. The test observed no writes to the corresponding Vanilla fallback slots and verified the changed values after native FileDB serialization. Both images passed 131,725 checks with 5,670 allocations and releases per image.

The fixture supplies the session, assets, Region names and ready world. Event delivery and repaint are substitutes. The additional ten index rows and intercepted calls are separate from the earlier index-only counts. There was no live detour, native UI refresh, real session switch or verification of concurrent registry lifetime.

A follow-up repeated the entire WORD sweep with the profile discriminator set to 17 and a separate array behind +B0. Both original selectors returned the expected pointer in every case. The expanded fixture also requires a positive list match before routing an extra-region edit, since the raw getter returns zero for both an unknown account and a valid first slot. A missing account with a valid Region and a missing Region with a confirmed peer zero were tested independently. The final fifteen intercepted calls covered eight Vanilla forwards, five rejected inputs and two successful updates. Each profile passed 197,263 checks with 5,670 allocations and releases.

### Region name conversion and independent bounds

On both verified images the eight pointers at 5199830/519CED0 resolve to Meta, Moderate, Colony01, Arctic, Africa, Mod1, Mod2 and Mod3. The two converters have identical normalized instruction streams across builds. The reader at 213A950/213E300 checks the six literal bytes of [NONE] and exact length before returning FFFF. Otherwise it searches eight entries with 50C20, which compares lengths and folds bytes through 51370. Failure returns the caller's WORD default. The formatter at 213AA00/213E3B0 calls 4F950 with the table entry for 0–7, invalid for FFFF and count for 8. Treating every eight as a new region would change the sentinel path.

The paired local names.py scan checked the instruction boundaries of direct relative calls or jumps within unwind ranges. It found five reader calls per image. The named archive call is BDAB24/BDE4C4. TemplateRegion at 22AA6BF/22AE06F writes AX at +42. AutoSpawn_Regions at 20625F4/2065FA4, AssociatedRegions at 207865E/207C00E and ActiveInRegion at 22E260C/22E5FBC each sign-extend AX, skip -1 and branch out of the membership update for unsigned values at least eight. The bound is independent of the name table. The formatter has six direct callers per image. A separate byte search found 67 candidate RIP-relative LEAs of the table per image, including the converters. This is a candidate count without a reachability claim. Indirect calls and other addressing modes are outside this search.

A private-image test used both original converters, comparison and construction, substituting the locale-dependent byte helper with ASCII folding and redirecting the allocator. All eight original names and 24 additional slots round-tripped through the ordinal-specific adapter. Two additional names came from XML, the remaining 22 were synthetic, up to 63 bytes. The unmodified formatter still returned count for eight. Tests included unknown strings, four fallback values, case handling and both short and heap-backed input. Each image passed 197,473 checks with 5,714 allocations and releases in the combined Region fixture. There was no live change to either converter or the independent bounds.

### Paired Region XML readers

The original mask and Choice blocks were compared across the two pinned images. The comparison normalizes external relative targets and the indexed Region name-table displacement. The table below lists the return PC immediately after the relevant direct call, separately from the reader start. All addresses and offsets are hexadecimal RVAs or byte offsets. The actual field descriptors are in [region.def](../../NativeModBase/layouts/region.def).

| XML field | Reader Ubisoft / Steam | Return PC Ubisoft / Steam | Storage |
| --- | --- | --- | --- |
| AnimalBase AutoSpawn_Regions | 2061CB0 / 2065660 | 20625F9 / 2065FA9 | DWORD +30 |
| Building AssociatedRegions | 20775A0 / 207AF50 | 2078663 / 207C013 | DWORD +70 |
| NewspaperBalancing ActiveInRegion | 22E1280 / 22E4C30 | 22E2611 / 22E5FC1 | DWORD +178 |
| Region RegionID | 2361620 / 2364FD0 | 23616CA / 236507A | WORD +18 |
| MapTemplate TemplateRegion | 22A9CE0 / 22AD690 | 22AA6C4 / 22AE074 | WORD +42 |
| MapGeneratorInput SetRegion | 22A8900 / 22AC2B0 | 22A8F98 / 22AC948 | WORD +1A |
| PopulationGroup7 Regional | 232C0C0 / 232FA70 | 232C614 / 232FFC4 | WORD +28 |
| RegionGoodFilter Region | 23030C0 / 2306A70 | 230313F / 2306AEF | WORD +8 |
| CrafterConstruction Region | 217BA40 / 217F3F0 | 217BAAC / 217F45C | WORD +4 |
| MonumentConfiguration Region | 2186F70 / 218A920 | 2186FDA / 218A98A | WORD +4 |
| ProductionRegions RegionType | 23340D0 / 2337A80 | 233412D / 2337ADD | WORD +0 |

The first three readers check presence at 8CBC0 and reset a single DWORD for a present field. They tokenize with 506F0 using the semicolon delimiter. The listed mask PCs follow 213A950/213E300 with fallback FFFF. TemplateRegion calls the same converter with the previous WORD. All seven other Choice searches are inlined. Their PCs follow 77B40 with XML reader in RCX, key in RDX and borrowed string output in R8. RegionID indexes the original table directly at 2361733/23650E3. An unmatched name preserves its previous WORD, while the literal [NONE] writes FFFF. The seven top-level property readers use RCX for the property, RDX for the reader and return AL. The four row readers have no observed return contract. The production row consumes its third argument at 23345DC/2337F8C. Its two direct callers supply an inherited row or null. The other three row paths require the destination and reader.

The [private-image tests](../../NativeModBase/tests/region_xml.inl) run the original readers, XML string lookup and conversion with synthetic XML nodes, no-op resets, zero defaults, ASCII folding and a substitute allocator. Each image covers 424 reader invocations including every ordinal for every field. For Extra00 they compare all bytes of the synthetic destination outside the field with the same original reader without capture. Missing keys retain the preinitialized value in this fixture only. Null production parent, no nested vector contents, and synthetic nesting and concurrency tests do not establish live inheritance, cache rebuild, real locale behavior, or safe use of any extra ordinal downstream. See the [width audit](enum-region-mask-width-20261215.md) for consumers with their own admission checks.

### AnimalBase and Building membership checks

The [mask-width ledger](enum-region-mask-width-20261215.md) identifies nine AnimalBase consumers. Each has a single unsigned rejection at eight following sign extension of a WORD. The sequence then selects DWORD +30 with a four-byte stride using ordinal >> 5 and tests bit ordinal & 31. The table gives the actual byte of the comparison immediate. Each paired function has matching normalized instructions. The independently checked [host manifest](../../NativeModBase/region_bounds.h) records complete original unwind ranges and FNV-1a checks for detecting incidental edits after executable verification.

| Function Ubisoft / Steam | Immediate Ubisoft / Steam |
| --- | --- |
| EA48B0 / EA8250 | EA4A2C / EA83CC |
| EA5090 / EA8A30 | EA51CE / EA8B6E |
| EA5D40 / EA96E0 | EA5EC1 / EA9861 |
| EA64B0 / EA9E50 | EA65ED / EA9F8D |
| EA6D60 / EAA700 | EA6EAC / EAA84C |
| EA78D0 / EAB270 | EA7A59 / EAB3F9 |
| EA8AB0 / EAC450 | EA8E5C / EAC7FC |
| EAD090 / EB0A30 | EAD20A / EB0BAA |
| EAD7E0 / EB1180 | EAD92A / EB12CA |

EA8731 compares a different loop variable with seven. It is unrelated to the DWORD guard. The nine immediate changes to 32 were read back on both private images. The full animal simulation has not been run with extra regions.

Two Building consumers have two independent guards each. EDDBC0/EE1560 follows the current session to Region property WORD +18, rejects values above seven, resolves the supplied Building via property 114 and rejects ordinals at least eight before testing DWORD +70. Its maximum and count bytes are EDDC06/EE15A6 and EDDC33/EE15D3. 1002690/1006030 uses the same Region lookup and tests Building entries from the type 12D list. Its maximum and count bytes are 10026E6/1006086 and 1002722/10060C2. It also checks optional property 12C DWORD +30 and returns property 3 DWORD +10 on acceptance. In both paths the independent maximum and count must agree.

The paired enum_pools and enum_bounds tests supply synthetic session state, registry and property records to the original predicates. They exercise all 65,536 possible Region WORDs before and after the combined bounds change. Missing assets, individual bits and the independent type filter are separate controls. Tests cover two of the Building consumers. For example, 2039C00 still iterates eight owned vector headers at stride 18. Increasing its loop count alone would access unrelated storage.

### Newspaper activation

9AFE90/9B37E0 checks the setup flag at current setup +93 before querying asset 22322 through the global registry. Its property getter 20147E0/2018190 selects property 1DF. The original code keeps the returned pointer in volatile R10 across 2039FA0/203D950. That leaf searches signed GUID keys at manager +160/+168, stride eight, and returns the WORD at row +4 or FFFF. Neither original leaf changes R10. A normal C++ detour of that leaf could destroy the retained register. Only values through seven reach the tail jump with the mask at property +178.

The shared helper 9D9900/9DD250 has four direct relative callers in the bounded scan. Newspaper at 9AFF0C/9B385C and cached Building data at 147B91B/147F2DB use Region. The other calls at 106DD02/10716A2 and 1AFD766/1B01126 have different domains. The private-image adapter leaves the helper and index search untouched. It observes the property only on return to 9AFEE0/9B3830 during the original query, copies its DWORD, and checks the same manager before a second lookup for an eligible high bit. The manager globals are 62D5050/62DA320. Original setup suppression and missing asset or property paths never contribute extra bits.

Paired private-image tests exercise all 65,536 ordinal values, individual bits, disabled registration, absent GUIDs, setup suppression, missing assets and missing properties. Synthetic setup, registry and index records are used. A matching manager address alone does not establish a stable live index or object lifetime. Concurrent mutation, real newspaper generation and live installation remain open.

### Region building index

Correction to the historical [mask audit](enum-region-mask-width-20261215.md) at line 221. The entire 8B-byte query at 2039DC0/203D770 is identical. Both 2039E26 and 203D7D6 compare R8D with **DWORD** +50 only when the tag is nonzero. The tag is token bits 32 through 39. Token bits 40 through 63 and payload +54 through +57 do not participate. The comparison order is +5C (tag), +5D, +69, +62, +63 (four byte arguments), then the conditional DWORD. The first matching row returns its GUID even when zero. DX above seven returns zero before indexing.

2039C00/203D5B0 resets exactly eight 18-byte headers, including releasing previous allocations. Registry 62D5060/62DA330 virtual +28 with selector 16B returns a borrowed pointer range at +0/+8. For each asset the builder reads properties 3 (1FF6C00/1FFA5B0), 16B (200D3E0/2010D90), 114 (2007CE0/200B690). All are required. At least one of the five compared bytes must be nonzero and +5E must be zero. Each set bit among the low eight of Building DWORD +70 appends a 10-byte row containing Standard DWORD +10 at +0 and the borrowed 16B pointer at +8. Order and duplicates matter. There is no room at cache +C0 for a ninth header.

Both enum_xml tests execute the original builder repeatedly and the original selector with a synthetic registry and redirected allocator. They compare disjoint extra storage with repeated bit patterns, including bit 31, mismatched high token bits, tag zero, ignored assets, duplicate keys, a zero first GUID and clearing the registry. The original rows track later payload changes, whereas the copied extra records require a new generation on mutation. Stable registry and payload lifetime between rebuilds, inline readers and in-game routing remain open.

### Criteria and inline building searches

C67D00/C6B6A0 takes a Region WORD, criteria pointer and suppression byte. Call pairs C5FE14/C637B4 and C603D7/C63D77 supply the low five mask bits. The entire 11F-byte selector differs only in the RIP displacement of the cache global. The key is **zero-extended BYTE +20**, compared against DWORD +50. The unsuppressed five-byte tuple is (1, bit 1 of +34, bit 6 of +34, bit 0 of +35, bit 1 of +35). Each set suppression bit forces its corresponding criterion to zero. A zero first criterion removes the key comparison. Both original selectors ran in enum_xml against the same 32 synthetic candidates for 16 input bit combinations and all 256 masks with matching and mismatched keys. Extra ordinals 8 and 31 were compared with an identically populated native list at ordinal 7. The caller must take cache identity from the global and retire snapshots when eligibility or source data changes.

The following direct readers bypass both helpers. Each loads 62D5050/62DA320 and guards the resolved WORD before indexing. Values are Ubisoft/Steam RVAs. The first load in the five-search group is in the preceding unwind fragment C642E6/C67C86.

| Cache load | Unsigned comparison against 7 |
| --- | --- |
| 7C0EF4/7C4864 | 7C0F2B/7C489B |
| A9528E/A98C2E | A952D4/A98C74 |
| B35E25/B397C5 | B35E6F/B3980F |
| B41125/B44AC5 | B41165/B44B05 |
| B4508F/B48A2F | B450D8/B48A78 |
| C642EE/C67C8E | C6434F/C67CEF |
| C643BA/C67D5A | C643FF/C67D9F |
| C6446B/C67E0B | C644B2/C67E52 |
| C6451A/C67EBA | C64561/C67F01 |
| C645CA/C67F6A | C6460A/C67FAA |

This static list does not establish that all references have been found. Raising any guard while referencing the original cache can read beyond its eight headers.
