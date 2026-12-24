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

## Ordering constraints

The integrated loader returns a first sorted vector at A65DA in both profiles. Its 98-byte (hex) records carry path, name and ID at +0, +20 and +40. A6B56 belongs to a separate sort. Startup paths through 2037DB0 / 203B760 can publish the registry independently of the loader pass from 3BCAE9 / 3BFDD9. The first sort is not proven to precede the current startup gate. Measure first use and reload separately before enabling dynamic content.

The meta manager call at 360B39 / 363E29 precedes GameSessions at 360CA7 / 363F97. Its child dispatch at 70656C / 70984C can already deserialize the MetaObjectMap (9E30EB / 9E6A3B). Session callbacks alone are too late for a general saved mapping. The pre-meta load boundary, successful publication, cancellation and translation of process ordinals versus saved identities require separate runtime tests.
