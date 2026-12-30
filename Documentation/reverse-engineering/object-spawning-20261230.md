# Creating objects from scripts and actions

Evidence status: **static**, 2026-12-30, with the points under [Observed in game](#observed-in-game) confirmed on Ubisoft only. Addresses are RVAs, Ubisoft first, then Steam. "Ubisoft" is `Anno1800.exe` with SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, "Steam" the private image `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7`.

## Paths

| Path | Function | What it does |
| --- | --- | --- |
| XML `ActionSpawnObjects` | `0x153AE50` / `0x153E810` | Finds positions, calls the group helper, then applies the optional XML settings to each object |
| Group helper | `0xCB4CF0` / `0xCB8690` | Shuffles positions with the session's random generator, resolves pools, sets the height, creates each object |
| `CObjectSpawner::SpawnWalkingNearPosition` | `0xCB53F0` / `0xCB8D90` | Finds a free position for one unit and creates it. Used by the start ships and four other callers |
| `CObjectCommandManager::BuildGameObject` | `0x8C04E0` / `0x8C3E30` | Building, see [construction build paths](construction-build-paths-20261224.md) |
| XML `ActionBuildObject` | `0xA94D80` / `0xA98720` | Rail pieces between grouped markers: `0xB402A0` picks a piece, `0xB40800` creates it. All 12 vanilla uses name a `BuildObjectGroup` |
| Projectile `SpawnImpactObject` | `0xD8E660` / `0xD92000`, then `0xE0C690` / `0xE10030` | Queues an action that calls the shared creator directly |
| Lua `session.spawnDebugGameObject(s)` | receiver `0x14EC9D0` | **Creates nothing.** The receiver sets the context and skips the payload |

All rows except the Lua one reach the shared creator below.

## Shared creator

`0x887510` / `0x88AE60`: object manager, GUID, variation, owner WORD, pointer to three floats (x, height, z), rotation float, flags, area WORD, two QWORDs. The group helper and the unit spawner pass flags `0x47`, area 0 and zero for both QWORDs. It returns the object or null. The object ID is at object `+0x28`.

- The object manager is session `+0x2E8`, from the session at TLS `+0x1580`.
- Area 0 means: assets with Walking (367) or property 731 get the area returned by a session object at manager `+0x30` (inferred to be the ocean area), other assets the area below the position. The function enters that area and restores the previous context.
- `0x7B5DB0` / `0x7B9720` returns null for GUID 0, an unknown asset or an asset without Object (345).
- `GetNewObjectID` (`0x7B67C0` / `0x7BA130`) increments a counter of the area at `+0x568`. Local objects use `+0x570` and ID bit 62. The counter has no random part.
- `CGameObject::Create` (`0xC09640` / `0xC0CFE0`) registers the owner, binds the properties and sets state byte `+0x54` to 2, then 4. An owner missing in the session is created there ("object {} implicitly created participant {}").

Both the new ID and the creation event are written to the [compared trace](notification-cursor-traderoute-20261229.md#why-the-lua-call-can-desync). Creating an object on one computer only therefore changes the counter and leaves a differing record. The same call in the same simulation tick on every computer takes the same next ID, provided the counters already agree.

## Free position for a unit

`FindFreeSpawnPos` (`0xCB57B0` / `0xCB9150`) takes GUID, a DWORD that is not read in the inspected parts, owner WORD, a search block and an output pointer to two floats (x, z). It needs a session and an asset with Walking.

| Search block | Content |
| --- | --- |
| `+0`, `+4` | x, z |
| `+8`, `+0xC` | smallest and largest distance |
| `+0x18` | optional condition object, 0 for none |
| `+0x20` | optional second point for a direction, 0 for none |
| `+0x28`, `+0x2C` | index and count, used with the direction. Callers without one pass 0 and 1 |

With a largest distance above 0 it tries up to 20 positions, from the session's random generator if no direction is given. If none is reachable, it tests the requested position. It returns false and leaves the output unchanged when that fails too.

**`SpawnWalkingNearPosition` ignores this result.** It fills the output with the requested position first and creates the unit there after a failed search. A caller that must not place a ship on land has to call the search itself and check the result.

The random generator is session `+0x3E8`, then `+0x38`. It is part of the simulation, so the search also has to run on all computers.

## Work after creation

- `SpawnWalkingNearPosition` returns directly after the shared creator. It does nothing else to the unit.
- The shipyard (`0xDB3C70`) adds a map visibility entry, an optional move order and its ObjectBuilt event. The start ships get cargo and an optional skin.
- The group helper changes one Mesh field (`+0x44`) of each object. Items, damage, labels and owner display in `ActionSpawnObjects` follow XML settings.

No extra step required for a plain ship was found. That does not prove a finished ship is identical to one from a shipyard.

## Buildings

### Projectile impact

`SpawnImpactObject` passes GUID, position, owner of the projectile and rotation 0 to the shared creator. There is no placement check, no cost and no ObjectBuilt event. The missing event agrees with the earlier [in-game observation](https://github.com/Serpens66/Anno-1800-SharedMods-for-Modders-/blob/main/Documentation/reference/personal-test-evidence.md). The user reports that buildings of another participant can be placed on islands this way. It is the same creator, so owner and island owner do not have to match there.

### BuildGameObject flags

`0x8C04E0` / `0x8C3E30` arguments: command manager (`0x2AE470` / `0x2B1760`), GUID, pointer to two DWORDs (skin, variation), owner WORD, position, rotation, OID of a module owner or none, flags, WORD, two QWORDs. The memorization rebuild `0x8B1E80` / `0x8B57D0` passes `0xFFFF` for the WORD, none for both QWORDs and flags `0xC` or `0xD`.

| Flag | Effect seen in the function |
| --- | --- |
| `1` | Skips the construction sound (SoundEmitter, 665) |
| `2` | Inverted argument of the follow-up `0x8889E0`, not resolved |
| `4` | Skips every placement check and the cost |
| `8` | Skips the cost only |
| `0x20` | Creates a blueprint |
| `0x40` | Fails instead of creating a blueprint when the cost cannot be paid |
| `0x100` | Leaves out the module owner checks and uses another attachment path |

With flag 4 it still removes leftovers at the target, looks up the slot, sets the skin, attaches modules, sends ObjectBuilt and runs the follow-up steps. The shared creator alone does none of this. Unlocks and AssociatedRegions are not checked in either mode.

The removal runs before all checks, with or without flag 4. The query `0x888C40` selects objects of the same GUID on the target tile whose state mask at object `+0x58` lacks bit 1 and has bit 4 (filter `0xCB3620`). A building in its normal state has bit 1 and is not removed.

The module owner is resolved with state mask `0x21` (`0x886C20`). An OID that is not found or has neither bit counts as no owner, and the module checks are then skipped.

Without flag 4 the function returns null if the position is not already aligned to the grid.

### Single placement checks

`0xB18680` / `0xB1C020` (placement block, output x and z, output rotation) returns 0 if the building fits and writes the aligned position. BuildGameObject fills the block itself, with the footprint from `0xCA2740` / `0xCA60E0` and `0xCA2470` / `0xCA5E10` and asset defaults from `0xB1D560` / `0xB20F00`. Bytes in the block switch the checks separately:

| Byte | Check |
| --- | --- |
| `+0x3C` | Blocked tiles of a session map |
| `+0x3D` | Terrain, streets and obstacles (`0xB1C810` / `0xB201B0`) |
| `+0x3F` | Extra check for harbor and water types (`0xB1AD40`), set from the asset |
| `+0x41` | All tiles lie on one island and in a permitted zone (`0xB19FD0`) |
| `+0x44` | Within `+0x41`: the island has an owner |
| `+0x45` | Within `+0x41`: the island owner is the participant at TLS `+0x1574`, not the owner argument |

The search for other objects in the footprint has no byte of its own. The unique limit `0xE54FB0` / `0xE58950` and the overlap check `0xB2F820` / `0xB331C0` are separate calls in BuildGameObject.

Assets with a limit have property 278 with entries of two WORDs, both nonzero (`0xE54970` / `0xE58310`). For them BuildGameObject also searches the target area for an object of the same GUID with state mask `0x21` and fails if there is one. This search does not compare owners. It is part of the checks that flag 4 skips.

The block starts with the rotation, `+0x08` points to the footprint, `+0x30` holds x and z, `+0x38` the search radius. With radius 0 only the requested position is tried. `0xB198C0` / `0xB1D260` (pointer to x and z, rotation, footprint `+0x80`) aligns a position to the grid and checks nothing.

### Slots, modules and height

- Assets with Slot (297) and a true byte `+0x10` do not run `0xB18680`. The function requires a free slot from `0x269BE0` / `0x26CED0` (session `+0x408`, position, GUID, unused, OID on the slot or 0, owner WORD) with the same position and rotation. That lookup takes the nearest slot of the asset's slot type, at most 5 units away including height, on an island owned by the given participant.
- The follow-up `0x8889E0` repeats the lookup with the building's owner, from `0xC19BB0` with selector 0. A slot on another participant's island is then not bound.
- `0x108AA60` / `0x108E400` (ModuleOwner component, module GUID, option) returns 0 if the main building does not accept the module. Without a main building this check is skipped, and the attachment functions `0xD16CF0` and `0xD17380` return early.
- The caller supplies the height. The projectile path uses the terrain height from `0x116A400` / `0x116DDA0` (map at session `+0x430`, then `+0x78`; x, z) and replaces negative values by 0.

A caller can therefore run the wanted checks itself and then build with flags `0xC`. This combination does not occur in Vanilla. It worked in the game run below.

## Observed in game

Ubisoft build, 2026-12-30, single player and two computers (separate teams and co-op), through a Lua test module that calls the functions above in the same tick on every computer.

- Ships, residences, factories, farm fields with a module owner, town halls and mines were created and kept their OIDs, owners and positions after saving and loading. The four rotations gave valid placements.
- A mine or clay pit took over the position of its slot. A second one on the same slot found no free slot.
- Buildings of one participant on an island of another participant were created. The construction menu counted a foreign residence under "on this island".
- No construction cost was taken.
- A lumberjack of participant 17 on the player's island took 5 farmers from the workforce shown for that island and worked. The player's influence did not change (single player, read from the screen).
- Island conquest, one run each in single player. After "conquer" the buildings of the former owner were gone except the kontor. Buildings of the conqueror, of another AI player and of participant 17 on that island kept OID and owner. After "claim shares" the island and all these buildings were unchanged, the player's influence fell from 105 to 55. Two computers, separate teams, one run each: the same result on both, with matching checksums. Buildings of an AI player on another island disappeared when that player was defeated.
- A ship requested at a harbor position did not stay there. The search accepted the position, also with radius 0, and the new ship stood up to 11 units away when it was first read. Which code moves it was not traced.
- Both computers returned the same OIDs, also when both requested objects at the same time and when one of them showed another session. A checksum over OID, GUID, owner, position and money matched, without a desync entry in the logs. The matches lasted a few minutes.

## Comparison and limits

The instructions of the group helper and the shared creator match completely on both builds after removing addresses. The unit spawner, position search, ID function and `Create` differ only in call targets. `0x7B5DB0` was compared up to its jump table. The building functions listed with two addresses match in the same way, except for jump table bytes at the end of BuildGameObject and `0xB18680`.

Open: behavior outside the map, ship limits (no check was seen in these functions), statistics and quests that wait for ObjectBuilt, and how the area counter is saved. For buildings also: overlapping footprints, the meaning of the rotation direction, effects of a foreign building on streets, and buildings that need a slot or a module owner but have none.
