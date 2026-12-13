# Python events and their Lua connections: current map

Use this map before implementing a handler or extending the scripting API. [Machine-readable contracts](baseline/python-event-contracts.json) join all23 named attributes to their current native targets, representation, copy/type status and owning audit. The executable is SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`. These are static contracts, not game-tested subscriptions.

The20 selector-backed events each have a selected **one-argument** Python dispatch path. Their arguments are not uniformly context objects. The three timer attributes are separately initialized lists; neither callback arity nor native firing is established for them.

| Attribute | Key | Selected Python argument | Detail |
| --- | ---: | --- | --- |
| `onDataUnload` | 4 | Python str from native wide string via UTF8 | [audit](python-misc-events.md) |
| `onDataReload` | 5 | Python str from native wide string via UTF8 | [audit](python-misc-events.md) |
| `onSessionLoad` | 6 | Python int from signed32 EDX | [audit](python-session-events.md) |
| `onSessionLoaded` | 7 | one opaque copied SessionLoadedContext | [audit](python-session-events.md) |
| `onSessionUnloaded` | 9 | Python int from signed32 EDX | [audit](python-session-events.md) |
| `onSessionEnter` | 11 | one opaque copied SessionEnteredContext | [audit](python-session-events.md) |
| `onSessionLeave` | 12 | Python int from signed32 EDX | [audit](python-session-events.md) |
| `onAssetCreated` | 15 | Python int from signed32 EDX | [audit](python-misc-events.md) |
| `onAssetRemoved` | 16 | Python int from signed32 EDX | [audit](python-misc-events.md) |
| `onAssetWatcherDone` | 17 | Python int from signed32 EDX | [audit](python-misc-events.md) |
| `onQuestStarted` | 19 | Python int from signed32 EDX | [audit](python-quest-unlock-events.md) |
| `onQuestResolved` | 20 | Python int from signed32 EDX | [audit](python-quest-unlock-events.md) |
| `onQuestObjectCollected` | 23 | one typed native snapshot conversion attempted | [audit](python-quest-unlock-events.md) |
| `onObjectSelected` | 26 | one typed native snapshot conversion attempted | [audit](python-object-events.md) |
| `onObjectBuilt` | 27 | one typed native snapshot conversion attempted | [audit](python-object-events.md) |
| `onObjectDestroyed` | 28 | one typed native snapshot conversion attempted | [audit](python-object-events.md) |
| `onObjectGUIDChanged` | 29 | one typed native snapshot conversion attempted | [audit](python-object-events.md) |
| `onGUIDUnlocked` | 30 | one typed native snapshot conversion attempted | [audit](python-quest-unlock-events.md) |
| `onCameraSequenceEnd` | 31 | one copied CameraSequenceEventIdentifier | [audit](python-event-payloads.md) |
| `onChangeSelection` | 32 | attempted Python set of converted native records | [audit](python-misc-events.md) |
| `onGUITimer` | separate | dedicated initialized list attribute only | [audit](python-misc-events.md) |
| `onGameTimer` | separate | dedicated initialized list attribute only | [audit](python-misc-events.md) |
| `onRenderTimer` | separate | dedicated initialized list attribute only | [audit](python-misc-events.md) |

## Native values, Python properties and Lua fields differ

SessionLoaded/Entered copy12/8 bytes and have registered Python classes, but no public Python member-binding chain was found in the inspected registration. Lua SessionLoaded explicitly binds `sessionGUID`, `isNewSession`, `sessionID` and `allSessionsLoaded`; those are not automatically Python properties. Camera is the selected Python type whose two public scalar properties are actually closed. Object/collection/unlock events still require successful event-specific RTTI conversion before their copied native bytes become usable Python objects.

GUIDChanged now has a closed native field split: previousGUID32, currentGUID32 and fullOID64. Its selected event occurs after the object's GUID write and before later cache/refresh operations, with guarded/alternate paths still qualified. This is not a pre-change veto or proof the entire operation finished. Collection/unlock native fields are likewise useful for future host adapters without inventing public Python property spellings.

## One producer can have separate language adapters

The [session bridge](python-session-events.md) joins actual Lua and Python subscribers to common typed native keys and selected producers. SetEnablePython selects an input path; it does not switch these event listeners between languages. The audited Lua initializer binds five event tables: OnSessionLoad, OnSessionLoaded, OnSessionEnter, OnCameraSequenceEnd and OnLeaveUIState. Absence of other bindings in that bounded initializer is not global Lua impossibility.

Python's selected session invoker constructs one converted object before its handler loop, so its handlers receive that same object. The loaded-session Lua adapter creates a userdata copy within each handler iteration. Separate language storage is therefore established, while universal per-subscriber isolation is not. A future host should explicitly own payload snapshots, conversion policy, subscriptions, mutation/error handling and teardown.

## Remaining useful closures

Next investigations are successful public converters/member bindings for object/collection/unlock/selection records; the runtime quest integer's assignment/serializer; scalar asset/session ID domains; built/destroyed/selected field origins; native timer producers/time bases; and actual callback error, removal/reentrancy and session teardown behavior. Live/save/MP acceptance remains separate. Current source/byte checks and [the continuation receipt](baseline/validation-python-events-bn-20261213.json) preserve prior evidence rather than rewriting the earlier frontier statements.
