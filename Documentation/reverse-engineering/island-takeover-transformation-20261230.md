# Island takeover and TakeoverBehaviour

Evidence status: **static**, 2026-12-30, plus older observations by the mod author where marked. The sections [In-game test of the replay](#in-game-test-of-the-replay), [DontTouch in NativeModBase](#donttouch-in-nativemodbase) and [Module links in NativeModBase](#module-links-in-nativemodbase) contain observations in the game on Ubisoft. Addresses are RVAs, Ubisoft first, then Steam. "Ubisoft" is `Anno1800.exe` with SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, "Steam" the private image `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7`. `0xB06160`, `0xB0D650`, `0xB0D290`, `0xB0DCC0`, `0xB0E130`, `0xC19CD0` and `0xB5DD10` match completely on both builds after normalizing addresses. The other addresses were read on Ubisoft only.

`TakeOverTransformation` has four values: Destroy 0, RuinState 1, Copy 2, DontTouch 3. The profile property `TakeoverBehaviour` loads all of them (reader `0x23390E0`, WORD at Profile `+0x78`). In Vanilla only 0 and 1 have an implementation. NativeModBase 0.16.0 with NativeFixes 0.10.0 adds 3 for human conquerors, 0.18.0 with 0.11.0 repairs the [module links](#module-links-in-nativemodbase) of 1.

## Sequence

| Step | Function | Effect |
| --- | --- | --- |
| Conquest | `0xB06160` / `0xB09B00` | Area in RCX. New owner at area `+0x48`, old owner at `+0x4E`. Reads the mode from the **old owner's** profile at `+0x70D` |
| Collect | `0xB0D650` / `0xB10FF0` | Area, output list, mode WORD. Builds 0x40-byte records and destroys every collected building |
| Kontor | `0xB0DCC0` / `0xB11660` | Saves GUID, variation, position, rotation and name, then destroys the kontor |
| Streets | `0xB0DED0`, `0xB0DFB0` | Remove them. Called here only if the mode is 0 |
| New kontor | `0x8C04E0` / `0x8C3E30` | Built for the new owner, which gives the area its new owner |
| Rebuild | `0xB0D290` / `0xB10C30` | Area, list, flag "new owner is second party", new owner. Builds the records |
| Kontor removal | `0xB08CA0`, then `0xB0E130` / `0xB11AD0` | `DestroyAllBuildings` removes what still belongs to the old owner. `0xB08CA0` also deletes the island's economy object (area `+0x178`) |
| Object owner | `0xC19CD0` / `0xC1D670` | `CGameObject::ChangeOwner(object, WORD owner)` |

A scan of the 154 direct calls of the Profile getter `0x20243E0`, up to 23 instructions after each, found the WORD read at `0xB0686D` as the only one of this field. Reads through other paths are not excluded.

## What each value does

The collector takes objects of the area that belong to the old owner, match state mask `0x21`, have component 276 and no component 283. It leaves out Slot (297) assets with a zero byte `+0x10` and the kontors listed in asset 142306.

| Case | Record | Result |
| --- | --- | --- |
| `Building/OwnerChangeTarget` set, any mode | target GUID, bytes `+0x18` = 0, `+0x19` = 0 | rebuilt intact |
| 0 | none | building and streets gone |
| 1 | own GUID, `+0x18` = 1, `+0x19` = 1 | rebuilt, then turned into a ruin (component 315, `0xCEC6F0`) |
| 2, 3 | none | building gone, streets stay |

- The comparison is `mode == 0`, else `mode == 1`, else nothing. There is no leftover code for Copy or DontTouch here. This agrees with the author's in-game observation that both destroy the buildings but keep the streets.
- If the new owner is a second party (AI), the rebuild skips records with `+0x19` = 1. An AI therefore gets no ruins, but the streets stay.

## Why fields lose their farm

The rebuild calls BuildGameObject with a zero module owner OID (seventh argument). BuildGameObject passes that value to the module component 277 (`0xD16CF0`, parent OID at component `+0x10`). Every rebuilt module is thus created without a parent. The record has no field for it. This affects RuinState and OwnerChangeTarget alike. The skin is also passed as 0, the variation is kept.

**A ruin keeps its links.** Static, same code on Steam after normalizing addresses:

- `0xCEC6F0` / `0xCF0090` sets bit 4 at component 315 `+0x3C`. The object stays the same live object.
- The repair `0xCED530` / `0xCF0ED0` works on that object in place. Module list and parent OID stay valid, so modules can be attached to a ruined farm.
- Farm fields have no component 315 and stay intact beside the ruin. Farms, zoo and museum modules have `HasRuinState` = 1. Assets with component 315 but without `HasRuinState`, for example monuments, palace modules and oil pumps, are destroyed instead (`0xC12B40`).
- Vanilla also attaches modules later with the same functions (`0x8719B0`).

## Ways to implement the missing values

Copy has not been built.

**DontTouch: change the owner before collecting.** Built, see [below](#donttouch-in-nativemodbase). Collector and `DestroyAllBuildings` both compare the object owner with the old owner. Objects that already belong to the new owner pass both filters. They keep their OID, so parent links do not have to be rebuilt.

- Vanilla uses the same function in bulk: when a kontor changes owner, `0xD3D6F0` runs `0xB5DD10` over the buildings, which calls ChangeOwner.
- Observed by the author with Lua: changing the owner of the buildings first and conquering afterwards kept them intact, and fields that had changed too still worked for their farms.
- The kontors of asset 142306 must stay excluded. Their owner change moves the whole area (`0xB08AF0`). The author observed side effects on that route: the AI keeps building, the storage stays locked and the storage UI breaks.
- Collect the objects first, then change them. ChangeOwner updates owner indexes, so do not change objects while walking the manager's lists.

**Copy: rebuild without the ruin.** Record as in mode 1, but with `+0x18` = 0. Set `+0x19` to 0 as well, or keep 1 to exclude AI owners. Before the destruction store the parent OID of each module. After the rebuild map old to new objects and attach with `0xD16CF0` and `0xD17380`, as BuildGameObject does. The rebuild restores only GUID, variation, position and rotation. Other runtime state is not carried over.

**RuinState: repair the links.** Built without a rebuild, see [below](#module-links-in-nativemodbase).

## AI participants

Read on Ubisoft. `0xD155F0`, `0x148AD50`, `0x14554D0`, `0x1458880`, `0x148CEF0`, `0x1A33FF0`, `0x1A30ED0`, `0x1B8ED30`, `0xD3AC70`, `0xD3ACF0`, `0xD13EB0` and `0xC0BD60` match completely on Steam after normalizing addresses. `0xB1C420` differs only in its jump table and one byte decoded as data.

The construction AI keeps its own model per island (list at manager `+0xA8`, count `+0xF8`). It learns of buildings through add and remove records, see [AI construction notifications](ai-construction-notification-20261215.md).

**ChangeOwner sends no such record.** It runs the component callbacks with reason 5 (`0xC0BD60`) and 4 (`0xC0BED0`). The Building callbacks send only for the reasons 0, 3 and 6: `0xD13EB0` (remove), `0xD13F50`, `0xD13F20` and `0xD13BA0` (add, update).

### AI as old owner

- `DestroyAllBuildings` calls `0xD3AC70` for the old owner at `0xB0E730`, whatever is left on the island. The AI tick `0x148AD50` then drops the whole island model (`0x1A288B0`).
- The map from world object to model object (AI `+0x2C8`) loses an entry only through a remove record of this AI. Destroyed buildings send one, kept buildings do not. These entries would stay and are saved.
- Remedy: call the producer `0xD155F0(buildingComponent, 1, 0)` before the owner change. This is the record the destruction would send.

### AI as new owner

1. The conquest builds no kontor for a second party. It rebuilds the records and queues the island with the old kontor position (`0xD3ACF0`, call at `0xB06B07`).
2. The AI tick starts a settle job for each queued island (`0x1A30ED0`, up to six attempts, then the queue is cleared). The job requires an area without owner (`0x6F23510`, area `+0x4E` = `0xFFFF`).
3. `0x1A33FF0` creates a new model. Its object counts start empty. No step was found that enters existing buildings of the island.
4. The tile map of the model (`0x1B8ED30`) does see the world. A tile counts as free only without a blocking object and without a street. Tiles with a street get their own class.

So the AI plans around kept buildings but does not count them. That it builds the same things again was expected, but not seen in 72 seconds at top speed. Kept buildings are also missing for all decisions that use the model.

Vanilla has this gap too. `0x14554D0` runs the tick `0x148AD50` only when no records are pending (`0x1458880`). The add records of rebuilt OwnerChangeTarget buildings are therefore consumed before the model exists, and `0x148CEF0` then only stores the object mapping.

Remedy: after the model exists and the kontor stands, call `0xD155F0(buildingComponent, 0, 0)` once per kept building. `0x148CEF0` treats an unexpected add record of its own participant as a new building and enters it into the model (`0x148D4D0`, `0x146C3D0`). This path is Vanilla. The replay works in the game, but the AI then demolishes production buildings, see the test below.

Two details of `0x148CEF0` matter for a replay (Ubisoft, static):

- **Foreign buildings are adopted.** If the AI has a model of the area and flag 1 of its set at `+0xE0` is on (`0xE19160`), an add record of another owner makes the AI call ChangeOwner itself (`0x148CFB0`) and continue as with its own building. Without a model, or with the flag off, the record is ignored. The meaning of the flag is open.
- **An add does not replace an old mapping.** The insert `0x149D070` keeps an existing entry, while the model gets a new number. For a building the AI already knows, send the remove record first. A remove record without a mapping does nothing.

Further risks for an AI as new owner:

- Between conquest and settle job the kept buildings belong to an AI on an island without owner and economy.
- The new kontor needs a free site. If all attempts fail, the island stays without owner while the buildings stay. Whether the job reuses the exact old position was not settled.
- Module records of a replay carry no parent. How the model then counts fields of a farm is open.
- Buildings the AI does not know from its own configuration, and its handling of residents, are open.

### In-game test of the replay

Ubisoft, single player, new game, 30.12.2026. A local Lua module called the Vanilla functions and read the model, without hooks. `OwnerChangeTarget` pointed to the own GUID, so the buildings survived. The takeover was started with `0xB05AA0(area, owner, 1, 0)`, from one AI to another AI.

| Step | Result |
| --- | --- |
| Remove and add record for a known building | leaves the model, comes back under a new number, count correct |
| ChangeOwner of a player's building to the AI | the AI does not know the building. After an add record it does |
| Add record for a player's building on the AI island | ignored, no adoption. One attempt, new game |
| Takeover, 48 objects kept | the model of the island lists only the new kontor. The object mapping grew by the other buildings, as read in the code |
| Replay, run 1 | 46 of 48 listed. The other two are dirt bridges (101328) |
| Replay, run 2 | 31 of 33 listed, again without the two bridges |
| Save and load in the same process, run 1 | world and model unchanged |

**The AI demolishes surplus production after the replay.** Run 2 has its own control phase:

- 72 seconds at top speed without a replay: the 33 objects stayed unchanged and the AI's main island grew from 95 to 165 objects.
- 21 seconds after the replay: three of four lumberjacks (1010266) and three of four sawmills (100451) on the captured island were gone. The only lumberjack and the only sawmill of the main island were gone too. One of each was left, on the captured island. Nothing more changed in the next 25 seconds.
- In run 1 the main island also lost its potato farm with 72 fields and its sheep farm. The captured island kept one of each, without modules, because the takeover had removed them. This run had earlier interventions on the main island, so it only supports run 2.

The model followed every demolition. The deciding code was not searched. The pattern fits a shared demand over both islands that ignores missing modules.

A replay for all buildings can therefore cost the AI working farms. Residences and public buildings were not demolished. Open: replay without production buildings, replay with kept fields, longer games, a restart before loading, human as old owner, Steam and multiplayer.

### Consequence for DontTouch

| Old owner | New owner | Extra work |
| --- | --- | --- |
| human | human | none known |
| AI | human | remove record before each owner change |
| any | AI | add replay after the settle job. It works but triggers demolition, see the test. Plus the risks above |

The implementation uses DontTouch only for human new owners and leaves Vanilla's handling in place for AI ones.

## DontTouch in NativeModBase

NativeModBase 0.16.0 offers `area.takeover_buildings.v1` (`NativeModBase/takeover_api.h`), NativeFixes 0.10.0 uses it in the option `TakeoverDontTouch`.

**Hook site.** The first call of the collector `0xB0D650` / `0xB10FF0` goes to `0xB0EAD0` / `0xB12470` (at `0xB0D68C` / `0xB1102C`). This function destroys the old owner's blueprints in the area and has no other caller. The collector has set the session scope by then and ignores the result. The provider `NativeModBase/takeover.h` hooks this entry, so the sites with other owners stay free.

**Sequence.** After the original function, only if the new owner is Human0 to Human7:

1. Read the mode from the old owner's profile, with the same functions as the conquest.
2. Ask the modules. Without a DENY nothing happens.
3. Collect the buildings with the collector's own conditions, except the kontor at area `+0x58`.
4. For each building send the remove record `0xD155F0` / `0xD18F90` and then call ChangeOwner `0xC19CD0` / `0xC1D670`.

Vanilla continues and finds only the kontor of the old owner.

**Test in the game.** Ubisoft, single player, new game, 30.12.2026, all AI profiles set to DontTouch. Takeovers were started with `0xB05AA0(area, owner, 1, 0)`, not by an attack. The host log counts one building more than the list if the AI built between the two calls.

| Case | Result |
| --- | --- |
| Player takes an AI's only island, 162 objects | 161 kept with the same OID and place, now owned by the player. Only the kontor is new. All 72 fields keep their farm |
| Production afterwards | potato farm shows 72/72 fields and 100 %, goods arrive in storage (timber 24 to 70 in half a minute), workforce is counted |
| Storage | starts without the AI's goods. The number of residents fell from 295 to 271 and then stayed there |
| Save and load in the same process | the same 161 objects and field links |
| AI takes the island of another AI, 121 objects | 0 left, no event. The conqueror got only its new kontor, as in Vanilla |
| Player takes the main island of an AI that keeps another one, 132 objects | 131 kept. The AI knew all 132 before and none afterwards, its object mapping fell from 133 to 2 entries |
| Player takes the pirate island, profile unchanged (Destroy) | no event, Vanilla only. 43 of 55 objects stayed with the pirates |
| 70 seconds at top speed afterwards | unchanged, no fault in the host log |

Steam has the same functions and passes the offline test, but was not started. Multiplayer: see the [test with two computers](#test-with-two-computers).

## Module links in NativeModBase

NativeModBase 0.18.0 offers `area.takeover_modules.v1`, NativeFixes 0.11.0 uses it in the option `TakeoverModuleLinks`. Only for the new owners Human0 to Human7.

**RuinState without a rebuild.** Vanilla turns living buildings into ruins in place elsewhere: `0xB0E8B0` / `0xB12250` calls `0xCEC6F0` for every building of the old owner in an area (component 276 and 315), and SetHitpoints calls it at zero hitpoints. The provider does the same instead of destroying and rebuilding.

1. The hook at `0xB0EAD0` / `0xB12470` collects the buildings as for DontTouch and splits them. A main building and its modules go to Vanilla's rebuild if one of them has an `OwnerChangeTarget` (asset property Building `+0x14C`, getter `0x2007CE0` / `0x200B690`). The destruction of a main building would take its modules along.
2. For RuinState all others change their owner with the remove record for the AI. Vanilla then finds only the kontor and the rest.
3. The hook at the entry of the rebuild `0xB0D290` / `0xB10C30` runs the original function. The new kontor stands by then. The provider sets the session scope (`0x25CA40` / `0x25FD30`) and calls `0xCEC6F0` / `0xCF0090` for each kept building with component 315, at the same point as Vanilla for its new buildings.
4. Modules from Vanilla's rebuild are attached afterwards, for every behaviour. New objects are found by exact position and new owner, places with several candidates are skipped. `0xD16CF0` / `0xD1A690` sets the parent and registers the module, `0xD17380` / `0xD1AD20` follows as in BuildGameObject. The acceptance check `0x108AA60` / `0x108E400` runs only if one of the two assets has changed. It also refuses when the main building is full.

The rebuild is also called when an island is given up (`0xB0E745`, owner 8). Nothing is noted for that call, so nothing happens.

**Test in the game.** Ubisoft, single player, new game, 2026-12-30. A test mod set all AI profiles to RuinState and `OwnerChangeTarget` of the sheep farm to its own GUID. Takeovers were started with `0xB05AA0(area, owner, 1, 0)`, not by an attack. The control used the save from before the takeover with the option off.

| Case | With the option | Control (Vanilla) |
| --- | --- | --- |
| Player takes an AI's only island, 168 and 169 objects | 163 kept with the same OID. The other five are the kontor and the rebuilt sheep farm with its three pastures | 0 kept |
| Ruins | 48 | 49, same kinds of buildings. The AI had built one more house |
| Links of 72 potato fields and 3 pastures | 75 of 75 with the right farm | 0 of 75 |
| All ruins repaired with `0xCED530`, half a minute later | potato farm shows 72/72 fields and produces, 64 % for lack of workforce | 0/72 fields, 0 % |
| Upkeep and workforce while in ruins | only those of the intact sheep farm (20 coins, 10 farmers) | not read |
| Save with ruins, loaded in the same process and after a restart | 75 links unchanged. The restarted game had the option off | |
| AI takes the island of another AI, 126 objects | 0 kept, no event, no ruins, rebuilt sheep farm without modules | |

A second run by another agent session on the same day used the same binaries, save and island together with building limits that forbade seven of its building types. DontTouch kept 168 of 168 buildings and all 75 links, also when loaded after a restart. RuinState kept 164, 49 became ruins, all 75 links were right. A forbidden sheep farm was still rebuilt with its three pastures. A lumberjack's hut could be repaired through the user interface.

No fault in the host log. Conquest by an attack and multiplayer: see the [test with two computers](#test-with-two-computers). Not tested: a human as old owner, Steam in the game, zoo and museum modules, buildings with items, a building with a changed asset in the game.

## Test with two computers

Ubisoft, private match with separate teams, 2026-12-30, NativeModBase 0.18.0 and NativeFixes 0.11.0 with the same files on both computers. A test mod set one AI profile to DontTouch and another to RuinState. Each computer destroyed one kontor with a mortar shot and chose "Conquer" in the dialog, so this also covers a conquest by an attack.

| | DontTouch, conquered by the host | RuinState, conquered by the client |
| --- | --- | --- |
| Buildings according to the host log | 182 of 182 kept | 161 kept, 26 of them ruins |
| Same OID as in the list from before | 181 of 183. The kontor is new, the other one was a dying object 1001521 | 159 of 160, the kontor is new |
| Links of 72 fields and 3 pastures | 75 of 75 | 75 of 75 |
| Ruins | only the fishery that the shot had destroyed | 26. Streets, fields and pastures stay intact |
| One ruin repaired through the user interface | yes | yes |

Both computers listed OID, GUID, owner, ruin state, parent and position of every object on the two islands. The lists were identical before the conquest, after it, after the repairs and after loading the save together (448 lines each time). A checksum over all objects of the session was equal at every comparison, the last one about five minutes of game time after the conquest. No fault in either host log, no desync entry in either game log.

The first attempt of the day crashed on the host before any conquest. The match was loaded and the game waited in the loading screen for "Set sail", 44 seconds after the last log line. The launcher log shows the start of UplayCrashReporter.exe two seconds before the process ended, so nothing closed the game from outside. No dump, no event log entry and no error in the game or host log. The cause is unknown. It did not happen again in eleven further new matches and one reload with the same files, ten of them with a crash recorder. One of these ten ended in a [desync of the unmodified game](residence-path-desync-20261230.md) in the same phase, before any conquest.

Not covered: co-op in one team, `OwnerChangeTarget`, an AI as conqueror, long games.

## Hook ownership

- `0xB0D650` is already a NativeModBase site for added regions (`enum.harbor.takeover`), `0xB06160` one for added participants (`+0x786`). A separate consumer detour would conflict. DontTouch therefore uses `0xB0EAD0` (`area.takeover`) in the host, the module links also `0xB0D290` (`area.takeover_rebuild`). NativeFixes only supplies the decision.
- The log name of the conquest is `OnParticipantLeftForHostileTakeoverMetaTick`, and Vanilla changes the world there itself. A deterministic change at this point should need no additional message. The [test with two computers](#test-with-two-computers) agrees with this.

## Open

- AI participants: the cause of the problems the author observed with leftover streets was not found.
- Buildings the new owner has not unlocked, AI-only buildings, unique buildings and monuments, residents without supply, workforce, items in sockets, trade routes, queued ships in shipyards.
- Goods: the economy object is deleted with the kontor in every mode, so the storage is expected to start empty.
- Objects with component 283 and their purpose. They are not collected but can fall to `DestroyAllBuildings`.
- DontTouch and the module links: a human as old owner, co-op in one team, `OwnerChangeTarget` in multiplayer. Objects with component 283 are treated as in Vanilla.
- Timing of the destruction in Vanilla.
