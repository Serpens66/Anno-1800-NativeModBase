# Save compatibility and offline costs

Follow-up to `57b9421` for the regular fixed build. No game, launcher or player profile was opened. See [acceptance](acceptance.md), the [guide checks](guide-checks.md), [quest fixtures](../ModDrafts/EnumLab/quest-pack.md) and [regional fixtures](../ModDrafts/EnumLab/regional-pack.md).

## Archived saves

The [reader](../ModDrafts/EnumLab/tools/save_corpus.py) inspected 123 distinct EnumLab copies and ten independent single-player controls from two other local archives. Whole-file hashes distinguished the 133 copies. They contained 238 session payloads. Two headers listed six active DLCs and 131 listed twelve. Seventeen listed no local mods. The header alone cannot prove which native DLLs ran. No result depends on overwriting an original.

The input covered 67 saves with no host field, 44 with a supported fixed record and 22 with an earlier dynamic development record. The 44 cases represent nine distinct payload hashes. Repeated payloads across different saves are useful for continuity checks but do not increase format coverage. The controls with six DLCs contained no module record. We have no combined live save covering both DLC sets.

The following table concerns only the module record. Each C++ reader decoded the copied bytes and re-encoded them. Success required a byte-for-byte match. Rejection means the reader returned an error without emitting replacement bytes. The two older readers were built from their respective local revisions using the matching API and the record formats available at that revision.

| Source format | Copies | Region only `f478428` | Difficulty `7f2bf2a` | `57b9421` | Revised |
| --- | ---: | --- | --- | --- | --- |
| NEEM menus | 35 | Exact | Exact | Exact | Exact |
| NEEC difficulty with optional menus | 3 | Rejected | Exact | Exact | Exact |
| NEET preferences with optional inner record | 6 | Rejected | Rejected | Exact | Exact |
| Historical dynamic directory | 22 | Rejected | Rejected | Rejected | Rejected |

The earlier and revised current codecs also rejected each supported sample after flipping one bit of its checksum. Independent Python decoding uses zlib for checksums. The [C++ comparison](region_mapping_test.cpp) tests the standard CRC-32 check string, every byte value and records up to 1 MiB against the previous bitwise calculation. The change uses a 1 KiB constant table and introduces no format version. Keep a backup before enabling a newer feature. A downgrade can make the entire wrapped record unreadable, including the menus inside it.

### What can be inferred for each category?

| Categories | Evidence and limits |
| --- | --- |
| UniqueType / ModuleParentType | Fixed copies include save IDs 65 and 153 alongside 41–43. The earlier parent tests cover module attachment. An ID in a file cannot prove that the correct building was chosen in the menu. |
| Region, FreeAreaType | Explicit map positions include 8 and 31. Tree pages include 20 and 255. Missing fields are kept separate from explicit zeroes. See the [coordinate checks](region-forest-checks.md) for removal and reactivation. |
| ItemAllocation, SocketExclusiveGroup, SocketScopeRadiusOverlapCategory | 26 saves contain item references in socket containers. An item GUID is not a saved category. Allocation, mutual exclusion and overlap rules still need their XML assets. See the equipment and radius controls in [acceptance](acceptance.md). |
| FestivalType, GenericPopup | Session managers expose active ordinals 25 and 31. Five saves contain explicit popup IDs in queued actions, including 95 and 154. An omitted default cannot be counted as a pending action. |
| DifficultyCategory | Every header exposed 32 setup fields. Custom options come from NEEC, possibly inside NEET. Removing a definition does not assign an absent option a default. |
| AttackType, AttackableType | Attack targets and hit points belong to game objects. A stored target reference cannot establish which of the three target lists allowed a hit. See [attack controls](modding.md#attack-rules). |
| QuestCategory, QuestTrackerCategory, QuestBookCategory | 113 saves include quest GUIDs. Every inspected header had 16 × 11 stock tracker settings. Additional collapse bits belong to NEET. The quest definition and current scene assignments determine the two groups. |

This was a read-only comparison. It cannot prove live reactivation, mod loading order, actual UI state or that a future game save will leave all Vanilla bytes untouched. See [the next runs](acceptance.md#next-ubisoft-runs-when-game-testing-resumes).

## Performance

The [offline driver](../ModDrafts/EnumLab/tools/bench/bench.cpp) verifies the two reference image hashes before reading their tables. Building and mapping the images are outside the timed sections. Each operation has one warmup batch and 21 measured batches. The order per reference image was previous, revised, revised, previous. The tables report the median of four run medians and, in parentheses, the highest run p95. Values are wall time per operation, including the indicated consistency checks. Both profiles use the same portable record codec. These numbers do not estimate frame time or disk access.

| Record | Decode before → after, µs | Encode before → after, µs | Validated tracker change before → after, µs |
| --- | ---: | ---: | ---: |
| 561 bytes, one menu, two pins | 8.92 (9.59) → 2.57 (2.81) | 8.37 (9.10) → 1.97 (2.19) | 13.68 (14.65) → 3.64 (3.84) |
| 26,978 bytes, 384 menus | 718 (787) → 173 (186) | 696 (753) → 166 (169) | 965 (1,048) → 260 (289) |
| 1,026,978 bytes, 384 menus and 200,000 synthetic pins | 27,614 (29,836) → 7,631 (8,041) | 26,146 (27,348) → 6,233 (6,612) | 36,622 (40,151) → 9,717 (10,178) |

The host envelope round trip with one additional record took 0.48, 21 and 451 µs respectively in the revised runs. It includes decoding, re-encoding and equality checks. The largest case is an artificial stress test. The repeated bytewise checksum work was measurable even in the middle case. The menu and difficulty checksums are still verified before the tracker data can be changed.

### Fixed tables and memory

- Both socket ranges share a 6,896-byte Names object. The fixed path stores counts and resolves a candidate from the suffix. It does not allocate 130,959 owner/name objects. The socket catalog took 68 µs (73). Adding tree and item tables brought this to 673 µs (737). Enumerating **every** name with a length check took about 497 µs per range. XML calls, string comparisons in the game and actual load time are outside that measurement.
- The [exclusive label column](../NativeModBase/item_allocation_xml.h) is separate. A fully sized column needs 65,536 four-byte values, or 256 KiB of payload per live column, for signed WORD indexing. The XML reader probes up to 65,450 added names when the text container exists. There is no equivalent text column in this path for radius groups. A sparse replacement would need to preserve the contiguous native view.
- The fixed Region table occupies 7,780 bytes inside the 7,856-byte catalog. Its build and verification took 5.57 µs (5.77). A regional menu Rows object uses 1,216 bytes before allocations for the actual buttons and inherited assets.
- The added tracker and book property snapshots occupy 1,784 and 760 bytes respectively. Batches of 20, 50, 111 and 116 sequential simulated clicks took 0.31, 1.52, 6.85 and 7.42 µs respectively. This measures the row lookup with a stub save callback. It excludes rendering, real native getters and persistence. No widget cache was introduced.

All object sizes are MSVC x64 Release sizes. They exclude allocator metadata, shared pointer control blocks, variable vector storage and other live game assets. The tests isolate selected host operations. Total game memory and the end-to-end overhead of an enabled host remain unmeasured.

## Repeating locally

Use an x64 MSVC Release build and the existing MinHook source directory. No library download is required. From the Native checkout, choose a fresh ignored output folder. Run with Python assertions enabled. The archive scan requires the private EnumLab readers and copies listed in the script. It emits local JSON lines with file names and hashes. Keep those under out/.

```text
cmake -S ModDrafts/EnumLab/tools/bench -B ModDrafts/EnumLab/out/mybench -A x64 -DMINHOOK_SOURCE=<MinHook-source>
cmake --build ModDrafts/EnumLab/out/mybench --config Release
ModDrafts/EnumLab/out/mybench/Release/EnumLabBench.exe ubisoft <Ubisoft-reference>
ModDrafts/EnumLab/out/mybench/Release/EnumLabBench.exe steam <Steam-reference>
python -B ModDrafts/EnumLab/tools/save_corpus.py --codec ModDrafts/EnumLab/out/mybench/Release/EnumLabRecord.exe
python -B ModDrafts/EnumLab/tools/save_corpus.py --controls
```

The optional repeatable `--codec` argument expects a trusted local build of [EnumLabRecord](../ModDrafts/EnumLab/tools/bench/record.cpp) supporting all fixed formats. For historical comparisons, use the matching signature and expected formats from the table. The `--controls` option selects the separate control set. The regular pass requires the archived fixed and historical fixture folders. The local comparison receipts are in `ModDrafts/EnumLab/out/Offline14`.
