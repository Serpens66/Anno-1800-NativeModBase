# Lookup, text and script foundations

Runtime layouts and calls used to read single things from a script and to run Lua outside the normal script tick. Consumer: [LuaExtension](../../LuaExtension/README.md).

## Evidence and boundary

| Profile | SHA-256 |
|---|---|
| Ubisoft | `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535` |
| Steam | `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7` |

- **Static:** every address below was located in both images. Addresses are RVAs, written Ubisoft/Steam.
- **Live:** Ubisoft, single player, new free game, 2026-12-25. Marked "live" where it applies. A two-computer run on the same day is listed under [Multiplayer run](#multiplayer-run).
- **Open:** Steam at runtime, more than two computers, and anything marked as probable.

A global holds a pointer to the manager's secondary base. Subtract 8 to get the object. The asset manager and the role register are used without that offset.

| Global | Ubisoft | Steam |
|---|---|---|
| Session manager | `62B6F80` | `62BC260` |
| Role register | `62B6F50` | `62BC230` |
| Script manager | `62B6FA0` | `62BC280` |
| Text source manager | `62D14F8` | `62D67D8` |
| Game setup | `62D08B0` | `62D5B88` |
| Online manager | `62D08C8` | `62D5B98` |
| Meta message manager | `62D0980` | `62D5C50` |
| Asset manager | `62D5060` | `62DA330` |
| Quest manager | `62D08F8` | `62D5BC8` |
| Popup manager | `62D14C0` | `62D67A0` |
| Localized text manager | `62D08B8` | `62D5B80` |

## Threads

Role register: the thread ID of role `k` is at `+8+(k-1)*8`. Role 8, at `+40`, is the script role.

- Lua coroutines are pumped by `33B5E0/33E8D0` on a job thread that holds role 8 only.
- The main loop `E39C0` (Ubisoft) calls UpdateGameSpeed `753340/756C00` at `E404E` after the simulation and session jobs have finished. The main thread then holds roles 2, 3 and 6 to 10.
- Live: `753340` runs in pause, in menus and at slow speed. Coroutines do not advance in pause or in the menu.

### Scratch block in TLS 1578

The game's TLS slot `+1578` points to a block for short-lived strings.

| Offset | Meaning |
|---|---|
| `+00`, `+08` | start, current position |
| `+10`, `+18` | size, alignment (8) |
| `+20` | bytes that did not fit |
| `+28`, `+29` | both 1 while active |
| `+30` | address of the allocator global `62B6FA8` (Ubisoft) |

- `E593A` and `1037220` install it for jobs, `1F76A30` removes it (Ubisoft).
- `7C8C60` allocates from it without a null check. What does not fit comes from the normal heap and is freed by `43F39A4` only if it lies outside the block.
- 60 functions with 73 accesses use the slot in both images.
- Live: the slot is empty on the main thread at `753340`. Text evaluation there faults at `7C8C6A`. The access violation unwinds past Lua's `pcall`. After roughly 100 to 200 of these, Lua no longer ran at all in that process.
- Live: with a private block installed for the call and removed afterwards, more than 840 runs of text, object and asset reads finished without a difference.

## Running Lua text

`75FA40/763300` takes the script manager and an MSVC `std::string`. The inner function `15F0CB0` (Ubisoft) sets the session and participant context itself. It first compiles the text as `return <text>`. After any error it runs the text again as a statement, so a statement that fails halfway may run twice. Text that is only valid as an expression avoids this.

## Session and participant context

| TLS slot | Meaning |
|---|---|
| `1574` | current participant, WORD |
| `1568`, `1580` | session data, session |
| `15A8` | current area, AreaID at `+8` |

- `15F0CB0` always replaces the session with the one shown on this computer (`363C00`, session manager `+248`) and the participant with the local one (`21B080`). The participant and area fields of the script message therefore have no effect inside Lua.
- `25CA40/25FD30` `(saver, WORD area)` sets the three session slots. For an unknown area it falls back to the previous session without an error.
- Live: with the slots changed for one call and restored afterwards, `session` found objects of a loaded session that was not shown, and `SetUnlock` (`77FAF0/783460`) and `IsUnlocked` (`77FE20/783790`) worked on the participant in `1574`.

## Localized texts

`4024D00/40285E0` `(manager+30, GUID, BYTE create)` returns the stored MSVC `std::wstring` of a GUID in the current language, or 0. `7719C0/775280` copies it and evaluates expressions. `4E610` in both builds appends to a `std::wstring`; despite its use as assignment on empty strings it keeps the old content.

Live: changing the stored string in place changed a building name in the construction menu. A label that was already on screen kept its old text.

With `create` set, a missing GUID is only added as `TextID %d Added` when the second container at `+28` exists. Live on Ubisoft in the normal game it does not, so the call returns 0 and own GUIDs cannot be created this way.

## Popups

`355E50/359140` `(manager, WORD type, std::function*)` opens a GenericPopup on this computer only. It copies the settings of the type, checks `356AA0` (protected code) and may refuse.

| Place | Meaning |
|---|---|
| Asset 500115, property `271h`, settings`+10` | one entry of `28h` per type, 67 types in the order of `assets.xml` |
| Entry `+0`, `+4`, `+8` | header text, main text, vector of buttons with stride `28h` |
| Popup manager `+38` | pointer to a vector of open and waiting popups, stride `88h`, type at `+28` |

- `355680/358970` `(manager, button)` closes the top entry, then runs its `<Command>` locally. Type `38h` ignores a close without button.
- `NotImplemented` (type 2) is not opened by any of the 48 callers with a constant type. Dynamic callers were not traced to the end.
- Live: a header, a text and buttons set at runtime appeared. The scene shows at most three buttons. A popup opened during pause. A session change removed the popup from the vector without running a command.
- Live on Ubisoft: type 24 (`RestartRequired`, texts 16776 and 16777, one close button) opened on the title screen and in the main menu, called from the main loop after `A5FDE0/A63730`. Text 16777 extended in place before the call was shown with `<br/>` and escaped `<`, `>`. Replacing its content with that of text 18245 ("the game has to be restarted to apply the mod changes", present in all 11 languages) plus a list worked the same way.

## Keys

`7619C0/765280` receives keyboard events: state at `+10` of the second argument (0 is pressed), KeyboardKeyType at `+14`. Live: letters, F9 and Escape arrived, also with a popup open. Some keys were bound to an action as well. Keys consumed earlier are not expected here.

## Text expressions

`23C0850/23C4200` evaluates an expression and returns `{int status, shared_ptr<text>, int index}`. The UTF-16 string starts at text`+8`.

| Status | Meaning |
|---|---|
| 0 | invalid expression |
| 1 | argument missing |
| 2 | object or property does not exist |
| 3 | object without a value of its own |
| 4 | value |

A result that itself contains `[...]` is evaluated again. Expressions with setters change the game.

## Assets

The asset manager has a `std::map` with signed GUID keys at `+70`. Node: left `+0`, right `+10`, nil flag `+19`, key `+20`, asset `+28`.

| Asset field | Meaning |
|---|---|
| `+08` | properties: up to three WORD IDs, settings from `+10`, count at `+28`. If byte `+30` is set, a vector of `{WORD id, settings*}` with stride 16 |
| `+38` | component kinds of the object class |
| `+40` | base asset, the last one is the template |

Pool properties hold their entries in a vector at settings`+10`:

| Property | Pool | Stride | GUID at | Weight at |
|---|---|---|---|---|
| `13A` | AssetPool | 8 | 4 | 0 |
| `2BD` | RewardPool, RewardItemPool | 18h | 0 | |
| `2E6` | ItemEffectTargetPool | 4 | 0 | |
| `2BB` | | Ch | 0 | |
| `202` | | 8 | 0 | |
| `2A8` | | 4 | 0 | |
| `2BA` | RegionRewardPool, eight inline entries, no vector | 4 | 0 | |

`2E6` is read by `22983F0/229BDA0`. Both functions match instruction by instruction after removing addresses. Live: all 194 vanilla ItemEffectTargetPools gave the same number and sum of GUIDs as `assets.xml`.

### Quest pools, text pools and groups

Static read on 2026-12-30, Ubisoft `b02b7b98…` and Steam `c323fd6b…`. After removing addresses, the lines with field names, offsets and strides were the same in the readers of both builds. Not checked in the running game.

| Property | Readers (Ubisoft/Steam) | Vectors: offset, stride, content |
|---|---|---|
| `2B9` QuestPool | `234FB80/2353530` | `+18`, 8, quest and weight. `+30`, 8, group and weight. `+48`, Ch, pool, priority and weight |
| `2B6` QuestLine | `234B2E0/234EC90` | `+10`, 4, quest |
| `5` TextPool | `20F8CC0/20FC670` | `+10`, 8, text and weight. `+28`, 8, group and weight. `+40`, 8, pool and weight |
| `0` AudioTextPool | `206ED10/20726C0` | `+10`, 4, text. `+28`, 4, group. `+40`, 8, pool and weight |

`0` is a real property number. Assets of the template TextPool have `5` and `0`. In vanilla data nearly all content is in `0`.

A group number is the `<GUID>` of a `<Group>` in `assets.xml`, often negative. The asset manager keeps groups in a second `std::map` with signed keys at `+80`, laid out like the one at `+70`. Its virtual function 7 (`2033880/2037230`) looks them up.

| Group field | Meaning |
|---|---|
| `+0` | class table `52A7800/52AC008` |
| `+8` | vector of asset pointers |
| `+20` | GroupType |

- The loader `2031130` keeps the path of open groups. `20309A0` adds each asset to every group on that path (Ubisoft), so a group also contains the assets of the groups inside it.
- The quest pool `F35100` (Ubisoft) takes from a group only assets with property `2B4` (quest) or `2B6`. It replaces a quest line by its quests. The weight belongs to the group as a whole.
- The audio text choice `A601A0` (Ubisoft) takes every asset of a group. If the pool has sub pools, it chooses only among them and ignores its own texts and groups.
- Vanilla `assets.xml` has four TextGroups entries whose group does not exist. The lookup then returns 0 and the audited callers skip it.

## Objects

[Object enumeration](object-enumeration.md) describes how to reach an object. Its buffs are in component `34E`: a `vector<DWORD>` of GUIDs at `+28`, owner object at `+8`. The component index comes from asset`+38`, the component array from object`+10`. Live: a buff added by `addUpgrade` and one added by `ActionBuff` both appeared. The `addUpgrade` one was gone after `removeUpgrade`.

## Quests

Quest manager `+120` is a vector of quest pointers.

| Quest field | Meaning |
|---|---|
| `+1E8` | info: GUID at `+0`, settings at `+8`, quest giver at settings`+148` |
| `+1F0`, `+1F2` | state, participant |
| `+1F8`, `+200`, `+208` | end, start and active time |
| `+238`, `+23C` | quest ID, session GUID |

## Areas

The area manager is session`+208`. Its `+128` is an intrusive list. Each node has the AreaID at `+10` and the area at `+18`.

| Area field | Meaning |
|---|---|
| `+4A` | AreaID |
| `+4E` | owner, negative if none |
| `+50` | was ever owned |
| `+58` | OID of the kontor |

Live: owner and kontor matched the text source for all 8 settled areas of 22. [Island identity](island-identity-20261224.md) covers map files and labels.

## Owner change and loading

| Function | Address | Arguments and fields |
|---|---|---|
| `CGameObject::ChangeOwner` | `C19CD0/C1D670` | object, new owner. OID `+28`, old owner `+C`, GUID `+8` |
| `CConstructionArea::ChangeOwner` | `B0A8D0/B0E270` | area, new owner |
| MetaGameLoaded handler | `A8D790/A91130` | byte `+9` of the first argument is nonzero for a new game |
| Save scheduler, caller of the handler | `A85A60/A89400` | loader. Byte `+8` is set on entry and clear on return when a pending load event was handled, `+9` as above |

Live: loading a save raised the MetaGameLoaded handler once, after the last session was loaded, with byte `+9` at 0. A new free game raised it with a nonzero byte, after the area function had assigned the eight starting islands. Live: both ChangeOwner functions were reached by the XML action `ActionChangeParticipant`, and the object function also by `Sellable BuyNet`. Moving a kontor to another participant changed the object first and the area directly after it.

NativeModBase hooks the handler itself, so the draft observes `A85A60`. Live: loading a save inside a running process reported a load with `+9` at 0, a second match started as a new creative game reported 1. In the first match of a process the script that subscribes starts only after the load has ended, so it misses that one event.

Live: calling the object function from the script message, in the context of the ship's area and old owner, moved a ship to another participant and back, also in a session that was not shown.

### Trades and item actions

| Function | Address | Fields |
|---|---|---|
| FinishTrade | `1420190/1423B50` | participants `+48`, `+4A`, AreaID `+4C`, OID `+50`, money `+70`, `+78`, list of goods `+10` (node: GUID `+10`, signed amount `+1C`). The function empties the description afterwards |
| `CCommandItemAction::FireItemActionComplete` | `13C0B40/13C44E0` | item GUID at this`+A0`, target object as second argument, user in TLS `1574` |
| Common end of an item action | `13BE420/13C1DC0` | command, user object or 0, target object or 0. Item GUID `+A0`, state `+68` (2 = executed) |

FinishTrade, live: signs are from the view of `+48`. A human selling an item had `+70` = 6000, `+78` = 0, amount -1. Buying one ton of planks had 0, -10 and +1. A trader ship collecting 22 tons from an AI had -352, 0 and +22. The diagnostic names `+70` money by sells and `+78` money by buys.

FireItemActionComplete, live: not reached by several mortar shots (192164, no hit confirmed), by the repair item 191977 or by the treasure map 112933. Its two callers are `13BE8F0` (`ExecuteInteraction`) and `13BF8B0`. Static: it is reached only for channelled actions, which no stock item was found to use. The common end `13BE420` has the callers `13BD6E0`, `13BE2D0` and `13BE8F0`. Live: a mortar shot (192164) reached it once with the ship as user and no target. Live: a mortar aimed directly at a kontor also passed no target. With the test change `ActionTarget` = 2001748 on 192166, used on a damaged own ship, it passed that ship as target. In the asset data, 2001748 and 500659 are used by one item each (191451, 191605), and neither sets `HasAction` itself. 191451 showed no usable action in game.

### Further event producers

Hook points for a script event. All return through a common delivery and were read on both profiles. Status is one Ubisoft single-player session.

| Event | Address | Fields | Live |
|---|---|---|---|
| Quest state | `DEA1C0/DEDB60` | quest: descriptor `+1E8` (GUID first), ID `+238`, old state `+1F0`, participant `+1F2`; new state as argument | yes |
| Diplomacy | `10D3550/10D6EF0` | participants `+48`, `+4A`; added, removed as WORD, FFFF for none | yes |
| Reputation | `E30B30/E344D0` | judge from `+8` then `+A8`; other participant; change | yes |
| Damage | `CE8690/CEC030` | object `+8`, hit points `+3E`, maximum `+40`; float damage, attacker | yes |
| Item equipped, unequipped | `2E9090/2EC380`, `2E9770/2ECA60` | container: OID `+34`, GUID `+3C`; slot index | yes |
| Object sold | `DAC980/DB0320` | buyer `+0`, OID `+4`, GUID `+C` | yes. The entry is before the checks: also reached by a refused sale |
| `CSessionTransferManager::OnTransferChanged` | `843EE0/847830` | transfer: ID `+0`, state `+3C`; object | states 2, 4, 5 |
| Expedition state | `E93A30/E973D0` | GUID `+8`, participant `+C`, state `+10` (dataset ExpeditionState) | 0 to 5 and 7 |
| Incident started, resolved | `89F9F0/8A3340`, `AB5EF0/AB9890` | resolved: ID `+2C`, area `+30`, type `+32` | yes |
| Object paused | `10A2220/10A5BC0` | object `+8`, bit set of reasons `+10`; reason, flag | reasons 4 and 8 |
| GUID locked | `FFF010/10029B0` | GUID, selector | yes |
| Share sold | `B02FF0/B06990` | area, share, old and new holder | yes, also with two computers |
| Share bought (`CConstructionArea::BuyShare`) | `B041D0/B07B70` | same arguments and layout as the sale; called by the session message and by one other path at `E217E3` | yes, with two computers |
| Island takeover started, ended | `B12C60/B16600`, `B132D0/B16C70` | area, attacker | yes, end by timeout and by a fallen island |
| Newspaper published | `E5BBF0/E5F590` | participant `+6E` | yes |
| Research finished | `F5E1F0/F61B90` | state `+8` (2 while running), GUID `+28` | items only |
| Island discovered | `87D4F0/880E40` | participant and IslandID as arguments; the session is TLS `+1580`, its ID at `+C` | yes |

- The island argument is an IslandID, not an AreaID. An AreaID holds area index in bits 13 up, IslandID in bits 6 to 12 and SessionID in bits 0 to 5.
- Every change of a base relation was preceded by a diplomacy event with `removed` 6. Its meaning is not traced.
- An expedition sent home early produced state 5 and 7. Confirming its result produced no further call.

### Session transfer observed

One ship, one trip. State 2 carried the old OID, states 4 and 5 a new OID. The transfer ID stayed the same.

### Island takeover

Ubisoft addresses. The takeover component is area`+210`: maximum morale `+0`, current morale `+4`, attackers `+8` to `+18`, war active `+20`, time `+28`.

- `B136B0` lowers morale. It returns early if the attacker is the owner, or is neither human nor a second party.
- `B12C60` starts the war once the lost share exceeds `TakeoverStartWarThreshold` (0.05) and no cooldown runs.
- The attacker is read from the damaged object. `CE8690` stores it only if an object caused the damage, so damage by script lowers no morale.
- `7AFA90` calls `B11A40` to end a war by time. Asset 140999 holds 300000 ms until the end and 1800000 ms cooldown.

Live: a frigate firing at a kontor of participant 26 started the war after about 3 seconds. It ended after about 5 minutes of game time without damage. In a second run a modified mortar emptied the morale of an area of participant 29. The end was reported at once, while the choice between conquering and claiming shares was still open. Choosing to conquer changed the owner about 13 seconds later, in two steps: 29 to 65535, then 65535 to 0. Claiming shares was not observed.

### Research

Ubisoft addresses. `F5E1F0` works on the crafting controller, record`+30` of the participant's research record. State `+8` is 1 for a discovered trait and 2 for an item, remaining time `+10`, GUID `+28`, queue `+30` and `+38`.

- `F5D6B0` is the tick, `F5DD10` starts an item. The item must be in the known recipes at record`+28`.
- Time only runs while the record refers to an institute (record`+10`). Without one, an item stayed at its full time.
- `15261B0`, the skip cheat, calls `F5E1F0`.

Live: three items finished, two by time and one by the skip cheat, each with one call. Traits were not observed.

### `ActionChangeParticipant` observed

- It changed ships and a kontor without trade rights.
- `ObjectFilter/ObjectParticipantID` did not restrict it. With `Human0`, and in a second run with `Third_party_03_Pirate_Harlow`, objects of other participants with the same `ObjectGUID` changed as well. Static cause not examined.

## Participants of a match

| Field | Meaning |
|---|---|
| Setup `+200` | number of this computer |
| Setup `+62` | multiplayer |
| Setup `+C8`, `+E8` | participant of each peer as WORD array, inline up to 16, and its capacity |
| Online manager `+198` | vector of rows with stride `B0` |
| Row `+0`, `+A8`, `+AC` | peer number, in use, has left |
| Row `+AA` | host, probable |

The meta message `FC1F15C6/FEF36A5F` makes the script manager run a Lua text on every computer in the same tick. A sender appends the frame to the vector at meta message manager`+38`. See [the message pipeline](meta-message-pipeline.md). Live in single player and with two computers.

## Multiplayer run

Ubisoft, two computers, 2026-12-25. One co-op match on the same team, saved and reloaded, and one match on separate teams. Each lasted a few minutes.

- The number of this computer was 0 on the host. The guest had 4 in co-op and 1 on a separate team. Participants were 0/0 and 0/1.
- Lua texts sent by both computers at once ran in the same order and at the same game time on both.
- The owner change ran in that shared tick, between a human and an AI and between two humans. The buff, move and per-participant unlock calls also ran there, once while one computer displayed a different session.
- `debugStop` was issued by one computer only and took effect on both.
- A checksum of all objects in all sessions (about 6000, with owner, position and money) matched after every step. Neither log reported a desync.
- After the only flagship of a human went to an AI, one additional ship 101121 appeared each time, on both computers alike. Its cause was not examined.
