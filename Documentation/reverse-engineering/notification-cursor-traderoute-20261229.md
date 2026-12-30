# Local notifications, cursor target and trade route layout

Evidence status: **static**, 2026-12-29. No game run has confirmed these findings. Addresses are RVAs. "Ubisoft" is `Anno1800.exe` with SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, "Steam" the private image `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7`. Global slots hold the object address plus 8. All offsets below are relative to the object itself.

The function pairs in the tables were disassembled in both images. Their instructions and field offsets match after removing relative addresses.

## Why the Lua call can desync

`showNotification` (`0x1603560` / `0x1606F20`) checks the trace flag at `0x62B6FC8`. When set, it writes a record containing the notification GUID through `0x12F780` / `0x130700` before showing anything. The game compares these records between computers. A call on only one computer therefore produces differing records. The link from a differing record to the reported desync is an inference from the static code and the user's observation.

### The switch that keeps local events out of the comparison

Ubisoft build, static. `0x1279F0` returns whether the current thread belongs to the synchronized simulation: the byte at TLS `+0x1570`, or true if the global byte `0x5E5FD08` is zero (its initial value is 1). 225 of the 226 trace calls that write an "Event ..., Participant ..." record sit in functions that call this gate. The show function clears the byte while it works, so the events of the display leave no record. How the records are compared is described under [extra registrations](nonnetwork-conditions.md#why-an-extra-registration-can-cause-a-desync).

Of the 1,229 direct calls of `0x12F780`, only three are in the Lua callbacks of `ScriptGame.cpp`, `ScriptGameSession.cpp` and `ScriptUI.cpp`:

| Callback | Record | Gate |
| --- | --- | --- |
| `ui.showNotification` (`0x1603560`) | always | no |
| `game.gainAchievement` (`0x15F58F0`), also used by `gainRandomAchievement` | always | no |
| shared start of camera sequences (`0x15FC4E0`) | event record when no sequence is started | yes |

Callbacks that only reach event records further down include the stop and restore of camera sequences (`0x873840`), and the camera control switch (`0x8EE1F0`). From a script that every computer runs inside the simulation, calling them on one computer only can therefore leave a differing record. The gate does not stop event listeners: a condition that waits for such an event can still advance on one computer. Limits: direct calls only, four levels deep, no game test, Steam addresses not determined, and the byte is used in about 3,300 functions whose other uses were not reviewed. Clearing it around arbitrary calls is not established as safe.

Correction to an earlier version of this section: on-screen notifications do not belong in that list. `ui.showCharacterNotification`, `ui.playAudioText` and `ui.playCharacterAudioMessage` share `0x1603420`, which reaches the accept function `0x3D09A0`. `ui.showDebugOnScreenText` calls `0x3D20C0`. Both functions save the byte, clear it and restore it.

### Camera commands and multiplayer

Ubisoft build, static. The start function in the camera sequence manager's method table (`0x50E8788`, slot `+0x1E0`: `0x872660`) returns false before doing anything if the multiplayer byte `+0x62` of the setup object (`0x62D08B0`) is set. `startSequence`, `startSequenceByAsset`, `startIslandSequence` and `startLoopSequence` go through this slot. The manager's concrete class at run time was inferred from the table, not observed.

`session.switchCameraControl` accepts 0 to 6 (`0x6983A40`) and `game.storeCameraView` / `restoreCameraView` accept slots 0 to 9. Outside these ranges the store and restore functions do nothing. `SwitchControl` changes camera objects, informs the UI (`0x141EB90`) and announces `CameraControlSwitchedEvent`.

### Lua object commands: direct change or own message

Ubisoft build, static. In the registration code the callback is loaded before its name, so pairing a name with the following callback shifts the whole list by one.

| Command | Callback | Behavior |
| --- | --- | --- |
| `addUpgrade`, `removeUpgrade` | `0x15FA8B0`, `0x15FA930` | direct change if the object byte `+0x54` is 4 (fully built), otherwise a message |
| `moveTo` | `0x15F8DF0` | direct, two integers x and z |
| `kill` | `0x15FA680` | writes a record at once, without the gate, then sends a message. Its receiver `0x14E9D90` skips missing objects. Called on one computer, the record differs. Called on all in the same tick, the record is equal and the repeated message harmless. |
| `debugStop`, `setDebugInvincible`, `addDamagePercent`, `addHealPercent`, `changeGUID` | `0x15FA580`, `0x15FA500`, `0x15FA3F0`, `0x15FA480`, `0x15FB0B0` | send themselves |
| `setStance` | `0x1600420` | acts on the local selection |
| `unloadSession` | `0x15FC150` | local step (`0x4AAB20`) before its message. Not checked for a session that is being displayed. |

The state test for the upgrade commands is `0xDD3A6F` (add, Steam `0xDD740F`) and, for remove, in `0xDD3C70` (Steam `0xDD7621`), all on the byte `+0x54`. Because the other states send a message, a script that runs on every computer would apply the change once per computer there.

Two-computer evidence exists only for `addUpgrade`, `removeUpgrade` and `moveTo` on a ship. The rest has not been run in the game.

Display itself is local. The attack warning audited in [attack notifications](attack-notification-audit.md) uses the same acceptance function without this record.

| Purpose | Ubisoft | Steam | Contract |
| --- | --- | --- | --- |
| Show | `0x3CD710` | `0x3D0A00` | manager, `int32* id`, GUID, WORD participant, WORD peer (`0xFFFF` any). Clears TLS byte `+0x1570` while working. |
| Show with target | `0x96B5C0` | `0x96EF10` | pointer to a 28-byte request. Does not clear the TLS byte while creating the object. NativeModBase owns a hook at its entry. |
| Create | `0x3CCE20` | `0x3D0110` | returns null for a GUID without a notification property |
| Accept | `0x3D09A0` | `0x3D3C90` | decides whether the notification appears |
| Manager slot | `0x62D09B8` | `0x62D5C78` | |
| Local player slot | `0x62D0920` | `0x62D5BF0` | WORD participant at `+0x72` |

Request: u32 GUID `+0`, u64 OID `+4`, WORD participant `+0xC`, three floats x, y, z `+0x10`. The function first resolves the OID, then overwrites the position with the three floats. The session comes from the current TLS session, not from the OID. If the created object is not the jump-capable class, nothing is shown and no error is stored.

Accept refuses another participant than the local one, another peer than the own one, the first seconds of a session, locked entries, and entries that match one still blocked or marked unique. The reason is a narrow `std::string` at manager `+0x388`. The DWORD at manager `+0x30` increases with every accepted side or on-screen notification (`0x3D0E6E`, `0x3D0335`).

## Cursor target of a session

Fields of the session object, valid for the displayed session (session manager `+0x248`):

| Field | Meaning |
| --- | --- |
| session `+0x430` | object with the world position under the cursor, vector3 at `+0x40` |
| session `+0x3B0` | selection manager. Hovered OID at `+0x110`, or at `+0x2B8` while the byte `+0x2C0` is set (`0x8E0F30` / `0x8E4880`). |
| session `+0x208` | session data with the area raster: width `+0xF8`, stride `+0xFC`, height `+0x100`, cells `+0x108` |

`0xAFACB0` / `0xAFE650` reads the area: cells cover 16 by 16 units and take 16 bytes. The WORD at `+0` is the area unless the pointer at `+8` names a table of 256 WORDs, indexed by `z % 16 * 16 + x % 16`. Values below `0x2000` or without session bits are no area. The game then falls back to the area stored at session data `+0x1A0`. Behavior over UI elements and on open water is untested.

## Trade routes

Manager slot `0x62D0968` / `0x62D5C38`. Routes form an `unordered_map`: list sentinel at manager `+0x88`, node key `+0x10`, route pointer `+0x18`. Route class table `0x513E470` / `0x5141B00`. Field names come from the serializers `0xFEC280` / `0xFEFC20` (route), `0xFF2670` / `0xFF6010` (station) and `0x1034B40` (good, Ubisoft).

| Object | Fields |
| --- | --- |
| Route | Type WORD `+8`, ID `+0xC`, FolderID `+0x10`, IsDefaultName `+0x14`, Name (UTF-16 string) `+0x18`, Stations (pointers) `+0x38`, Ships (OIDs) `+0x50`, LostShips (0x40 bytes each) `+0x68`, UseAbsoluteValues `+0x80`, Owner WORD `+0x82`, OwnerType `+0x84`, LastErrors (16 bits, numbered like dataset `TradeRouteError`) `+0x1598`, CharterRouteDescription `+0x159C` |
| Station | TradeRouteID `+8`, StationID `+0xC`, AreaID WORD `+0x10`, GoodInfos (pointers) `+0x18`, VanishGoods `+0x48`, ThrowGoodsOverboard `+0x49`, WaitUntilFull `+0x4A`, WaitUntilEmpty `+0x4B`, RouteOwner `+0x60`, AreaOwner `+0x62`, HasTradeRights `+0x64` |
| Good | ID `+8`, StationID `+0xC`, ProductGUID `+0x10`, IsLoading `+0x14`, Amount `+0x18`, Index `+0x1C` |

Type is stored as an ordinal. The table at `0x513E480` maps 0, 1, 2, 3 to the dataset IDs 0, 1, 3, 4 (Normal, Charter, Oil, Mail). The values of OwnerType, and the lock contract remain open. LastErrors, observed in game on 2026-12-30 (Ubisoft, single player): the bits disappeared after the stations were corrected. Bit 13 has no name in `TradeRouteError`; it was set together with NoTradeRights or NoValidPier on routes whose ship paused, and its meaning is not traced. With two computers (separate teams) each one held LastErrors only for the routes of its own participant, for both directions and in the same simulation time, while all other compared route data matched and no desync was logged. Treat the field as local; co-op partners were not compared. Replacing a route while its edit view is open leaves the view's copy, which overwrites the route on confirmation. Removing it closes the edit view.

## Changing trade routes

The route menu edits a copy at manager `+0x110` (created by `0x25886C0`) and sends it with `0x258AA30`. Every computer runs the received command. The command dispatcher `0x2A76C0` selects by two hashes. All route commands share the class hash `0xB51CCFEB`.

| Command | Method hash | Receiver | Arguments used by the receiver |
| --- | --- | --- | --- |
| Create | `0x778EBB1D` | `0x152D450` | two WORDs and a DWORD, passed to `0x84AB40` |
| Replace | `0x37D2F799` | `0x152D6E0` | route ID, serialized route, restart byte (the menu sends 0) |
| Remove | `0xB17F5F3F` | `0x152D970` | passed to `0x84BEE0` |
| Remove ship | `0x91ECBCF8` | `0x152DBD0` | passed to `0xFED350` |
| Rename | `0x53421699` | `0x152E890` | passed to `0xFEE800`. An empty name restores the default name. |
| Charter setup | `0xD62BCBD4` | `0x152DE50` | passed to `0x84C670` |
| Create folder, remove folder, set folder | `0xFB56D66A`, `0xA1D88F5E`, `0x43C7F252` | `0x152E130`, `0x152E3C0`, `0x152E620` | |

`0x1A3B000` performs the same change without the menu or a command: it copies the route, clears its goods, adds stations and goods, writes the amounts, appends a ship and calls Replace directly.

| Function | Ubisoft | Steam | Contract |
| --- | --- | --- | --- |
| Find route | `0x84E990` | `0x8522E0` | manager, ID, returns the route or null |
| Copy constructor | `0xFEBBD0` | `0xFEF570` | 0x15B0 bytes from the game allocator, source route |
| Add station | `0xFECC00` | `0xFF05A0` | route, area WORD, returns the station |
| Remove station | `0xFECDB0` | `0xFF0750` | route, station ID. A jump into another code section on Ubisoft. |
| Add good | `0xFF2870` | `0xFF6210` | station, product GUID, loading flag, slot, returns the good. The constructor `0xFF2020` sets Amount (`+0x18`) to the default of the route type. The caller overwrites it. |
| Replace | `0x84B240` | `0x84EB90` | manager, ID, new route, restart flag. Takes ownership of the new route and destroys the old one. |
| Create | `0x84AB40` | `0x84E490` | manager, type WORD, owner WORD, owner type (the menu passes 0), returns the live route with its new ID |
| Remove route | `0x84BEE0` | `0x84F830` | manager, ID. Also discards an open menu copy of the same ID and releases the ships. |
| Set name | `0xFEE800` | `0xFF21A0` | route, UTF-16 string object, which the function frees |
| Add ship, remove ship | `0xFED000`, `0xFED350` | `0xFF09A0`, `0xFF0CF0` | live route, persistent ship ID, see below |
| Clear goods | `0xE61970` | `0xE65310` | goods vector of a station. Return the IDs first with `0x96390` (both builds) on the ID manager at station `+0x50`. |
| Check ship | `0x84E060` | `0x8519B0` | manager, 8 result bytes, object, type WORD, byte from `0xFF08B0` / `0xFF4250` (route) |

### Ships on a route

The vector at route `+0x50` and the second argument of Add ship and Remove ship hold a persistent ID, not the OID. It is the QWORD at `+0x10` of the object component `0x154` (340). Callers in both builds read it there first, for example Ubisoft `0x15DC3CA` and Steam `0x15DFD8A`. Add ship looks the ID up with `0x9A3DB0` in the MetaGameObject map and does nothing if it is unknown. An OID therefore fails without an error. Observed in game on 2026-12-30 (Ubisoft, single player): routes created with OIDs had no ships and reported NoShips, with the persistent IDs the ships were on the route and stayed there after saving and loading. The object component is reached like any other, through the asset's component list. A ship between two sessions has the ID but no object to read an OID from.

### Limits and ship checks

`0x84F000` / `0x852950` fills a sorted table at manager `+0x60` from the `TradeRouteFeature` property (ID `0x1BB`, 443) of asset 140011. One entry per type, 0x68 bytes:

| Offset | Content |
| --- | --- |
| `+0` | type WORD |
| `+8`, `+0xC`, `+0x10` | smallest, largest and default amount. The largest charter amount is calculated from the ship to rent. |
| `+0x14`, `+0x18` | MaxTradeActionsPerStation, Unlock |
| `+0x20` | vector of RestrictedGood: only these are allowed. Empty for Normal and Charter. |
| `+0x38` | vector of suitable ship GUIDs |
| `+0x50` | vector of further object GUIDs, collected from assets with property `0x121` |

ExcludingGoods is not copied. It stays in the property at `+0x38 + type * 0x98`. Loading and unloading goods have separate slots: the menu looks up station, loading flag and index together (`0x2590AE0`).

The ship menu (`0x2588AB0`) refuses a ship when result byte 1 (object flag bit 4), 2 (busy), 5 (GUID not suitable for the type) or 7 (unsuitable for a station) is set, or when the owner differs. Bytes 1 and 2 are named after their inputs, not after observed behavior.

- Replace does nothing if the ID is unknown and then does not free the new route. A route without stations and ships is removed.
- Ships missing from the new route leave it, added ships start it. A remaining ship keeps its order while its current station ID still exists (`0xDC1D60`). Otherwise the log reads "current station removed".
- No owner check was found in the command receiver or in the inspected parts of Replace. The amount and slot are also not limited there. A caller has to check all of them.
- Lua registers only getters for a route good (`GetLoading`, `GetGuid`, `GetAmount`, registration `0x15A0900`), although the text source description says "Gets/Sets".

Twelve of fourteen compared function pairs match instruction by instruction on both builds after removing addresses. Find route and `0xFEE0A0` / `0xFF1A40` have no unwind entry and were matched by instruction count and surroundings only. The functions added later match as well. The bodies behind Check ship (`0x6956EC0` / `0xF3F4DF0`) differ only in obfuscation arithmetic. Open: a replacement while the menu has the same route open, and all runtime behavior.

## Buttons of character notifications

Static read on 2026-12-30, Ubisoft `b02b7b98…`. The Steam reader of the runtime button (`0xBD0930`) has the same fields and offsets. Not checked in the running game.

Property `0x20C` CharacterNotification has the vector ThirdpartyNotificationButtons at `+0x18` of its settings, stride `0x28`, and ThirdpartyDefaultCommand at `+0x30`. The reader is `0x2085340`:

| Offset | XML field |
| --- | --- |
| `+0`, `+4`, `+8` | Infotip, Icon, ButtonSound |
| `+0x10` | Command |
| `+0x18` | PreventAutoClose |
| `+0x20` | ActiveCallback |

`0xB9DA90` copies them into the shown notification, vector at `+0x1D8`, stride `0x78`. Its reader is `0xBCCF90`:

| Offset | Runtime field |
| --- | --- |
| `+0` | AutoClose, the inverse of PreventAutoClose |
| `+4`, `+8`, `+0xC`, `+0x10` | IconGUID, SoundGUID, Infotip, RefGUID |
| `+0x18` | Callback, UTF-16 string, from Command |
| `+0x38` | UpdateCallback, not settable in XML. The manager update `0x3D13D0` evaluates it. If it is false, the notification is removed. |
| `+0x58` | ActiveCallback, evaluated by `0xB9B2B0`. Empty counts as true. |

- All three are plain texts until they are evaluated. They can differ for each shown notification.
- All of them are evaluated by the function behind the text expressions of Lua. There is no Lua call on this path, unlike in GenericPopup buttons.
- **Click:** the views evaluate the Callback on the computer of the click with `0x773790` / `0x777100` (manager, result, `wstring*`) and then close the notification if AutoClose is set. Seen in `0x248ECA0` (this, index). A second view is `0x288D4D0`. The function has 10 callers, so a hook has to check the text. An unknown expression fails there without an exception.
- **Corrected 2026-12-30:** `0x3CEF20`, called by `0x4FB9D0`, does not run button commands. It runs only ThirdpartyDefaultCommand.
- The view `0x248EF30` creates one element for each button. No upper limit was found in the code. The game's own assets use at most two.

### Creating one with other text and buttons

Static read of both builds, Ubisoft / Steam. Not checked in the running game.

| Function | Address | Contract |
| --- | --- | --- |
| Show | `0x3CD710` / `0x3D0A00` | calls Create at `+0x44` and Accept at `+0x94` |
| Create | `0x3CCE20` / `0x3D0110` | (unused, out pointer, GUID): writes the new object or 0 |
| Accept | `0x3D09A0` / `0x3D3C90` | (manager, `int32* id`, pointer to the owning pointer, WORD participant): always takes the object. Writes the id, or -1 with the reason in the manager at `+0x388` |
| Remove | `0x3D12E0` / `0x3D45D0` | (manager, id, byte 1). Runs ThirdpartyDefaultCommand if it is not empty and object `+0x268` (a button was used) is 0 |

- Waiting and shown notifications are in the vector at manager `+0x68`, stride `0x10`. The first pointer of an entry is the object, its id is at `+8`.
- Class table of the character notification: `0x50B2F70` / `0x50B65F8`. Slot 1 is the destructor (object, 1). WORD `+0xD4` is the peer, `0xFFFF` for any.
- Asset: property `0x212` Notification holds the inner asset at `+0x10` of its settings. There `0x20A` BaseNotification has the text GUID at `+0x18` and the text group at `+0x1C`. `0x20C` CharacterNotification has the profile at `+0x10`, the female text group at `+0x38` and the female text at `+0x3C`.
- Create copies text, profile and buttons into the object. Changing the asset only during this call therefore affects only the new notification.

Seen in the running Ubisoft game in single player on 2026-12-30:

- With four buttons in the object the view showed three. Three buttons stick out a little at both sides and all react to clicks.
- During the normal pause the interface is hidden, including the notification.
- An open notification is part of the savegame, with its text GUID and its button texts. After loading it has the same id. Text set at runtime for that GUID is lost.
- Loading within a running game does not reset the Lua state. A script that knows a notification only by its id therefore takes the loaded one for its own. LuaExtension compares the object address as well, which was different after loading. An equal address by chance is not excluded.
- Without an answer the character notification of LuaExtension disappeared after about 30 seconds on screen (one observation). Its asset has NotificationMinDisplayTime 30000 and DisplayTimeout 60000.

Open: multiplayer, and all of this on Steam.
