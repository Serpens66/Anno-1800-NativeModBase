# Island identity: area IDs, map file paths and labels

Which values identify an island at runtime, inside one save and across games. Static audit of the images named in the [scope chapter](construction-menu-scope-20261224.md#evidence-and-boundary), plus a read-only check of three retained test saves and the unpacked `assets.xml`. Nothing was run in the game. Function entries for both builds are in the [receipt](../reference/construction-menu-scope-20261224.json).

## Answer

| Key | Unique within | Stable in the same save | Portable to another game |
|---|---|---|---|
| Session GUID + map file path | One session, normally. See duplicates below | Yes, the path is saved | Yes, for the same map island |
| Session GUID + island label | Labelled islands only | Yes, the label is saved | Yes |
| AreaID or IslandID | One game | Yes by structure. The same ID was read again after reloading one save | No |
| Position, fertilities, size | Not guaranteed | Not evaluated | No |

Use the map file path as the primary key. The label suits story islands such as Crown Falls.

## AreaID layout

An AreaID is a packed WORD. `B4FCC0` and `AF8520` serialize its parts under these names.

| Bits | Part |
|---|---|
| 0 to 5 | SessionID |
| 6 to 12 | IslandID |
| 13 to 15 | AreaIndex |

Native validity test: `(id & 0x3F) != 0 && id >= 0x2000`. An object's OID (GameObject`+28`, u64) carries the AreaID in bits 32 to 47, so the WORD at object`+2C` is the area of a placed object.

SessionID is a runtime number. It is not the session asset GUID.

## From the current thread to an island

The thread-local block holds the current session at `+1580` and the current participant WORD at `+1574`.

| Step | Read or function |
|---|---|
| CGameSessionManager | session`+208`, getter `E9320` |
| Session asset GUID | manager virtual slot `+1E8` (`890B10`), which forwards to the object at manager`+40` |
| Area map | manager`+F8` width, `+FC` chunk stride, `+100` height, `+108` chunks |
| Area of a tile | 16 by 16 tile chunks of 16 bytes. A null pointer at chunk`+8` means the WORD at chunk`+0` applies to all tiles. Otherwise it points to 256 WORDs. Function `AFA820` |
| Area under the cursor | `AFACB0(manager+50, WORD* out)`. Falls back to the WORD at manager`+1A0` when the cursor has no valid area |
| IslandManager | session`+258`, getter `22E4B0` |
| Island | `8A30C0(islandManager, WORD islandId)`, a hash lookup. The node holds the key at `+10` and the island at `+18` |

Both getters check the session's virtual `+18` state first. Code that reads the fields directly skips that check.

Island`+0` is its WORD ID. Island`+8` points to its template element:

| Offset | Field |
|---|---|
| `+8` | Position |
| `+18` | MapFilePath, MSVC `std::wstring` |
| `+38` | Rotation90 |
| `+68` | IslandLabel, MSVC `std::string`, accessor `11705A0` |
| `+90` | FertilityGuids |
| `+B0` | MineSlotMapping |

The names come from the serializer pair `1174310` and `11734C0`.

## Map file path

All 187 RandomIsland assets in the unpacked `assets.xml` have a different FilePath. A path therefore names exactly one RandomIsland asset. Fixed islands of a session have a path without needing such an asset.

Duplicates are possible. The map generator has a fallback with the message "choosing island from duplicate pool". Two islands of one session may then share a path, and a path rule applies to both.

| Retained save | Sessions | `.a7m` paths | Duplicates | IslandLabel tag |
|---|---|---|---|---|
| 1 | One | 34 | 0 | No |
| 2 | Several | 97 | 0 | Yes |
| 3 | One | 26 | 0 | No |

This shows that paths and labels are written to saves. It does not show that the runtime strings are identical after loading.

Compare paths without case and with uniform slashes. That is a precaution, no differing spelling was observed.

## Island label

Vanilla uses labels as keys itself: `8EABD0` compares the label with `continental_island`. Assets use `continental_island`, `old_nate_island` and `continental_island_colony01` in `NameOfIsland`. Ordinary random islands have no label.

## Limits

- Live reads on 25.12.2026 covered single-player on the Ubisoft build only: map path and ID in sessions 180023 and 110934, and the label `continental_island` in 110934. They ran inside menu and placement callbacks after loading. Thread safety and the moment an island becomes available are unverified.
- Lua's `ts.Area.Current.ID` is unreliable over water and on the world map. No Lua binding for MapFilePath was looked for.
- Steam entries were located by unique masked prefixes. Full bodies were not compared.
