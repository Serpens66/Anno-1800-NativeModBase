# Session events: common producers and different Python/Lua payloads

This continues [the earlier payload frontier](python-event-payloads.md#two-registered-session-context-types-with-a-narrower-public-surface) and [event/update foundations](event-update-foundations.md). Current executable SHA-256 is `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`; all addresses below are EXE RVAs, not live addresses. New evidence is Binary Ninja MCP Pseudo C/selected MLIL SSA plus independent Capstone, exact vtable bytes and selected BinaryView-to-PE byte joins. [The receipt](baseline/evidence/python-session-events-20261213.json) pins inputs and complete selected exports. No callback, interpreter or game operation was executed.

## The five Python session events are no longer unmapped

The named getters already select internal keys. Map constructor `0x15F80A0` assigns typed wrapper vtables, whose register methods capture these exact invokers:

| Attribute | Key | Vtable | Register / unregister | Invoker | One Python argument |
| --- | ---: | --- | --- | --- | --- |
| `onSessionLoad` | 6 | `0x517CE70` | `0x1606330` / `0x16062C0` | `0x160A270` | Signed32 value converted with PyLong_FromSsize_t. |
| `onSessionLoaded` | 7 | `0x517CE30` | `0x1606110` / `0x16060A0` | `0x160A070` | Copied SessionLoadedContext, registered RTTI `0x5F65EE8`. |
| `onSessionUnloaded` | 9 | `0x517CE50` | `0x1605EF0` / `0x1605E80` | `0x1609EC0` | Signed32 value converted with PyLong_FromSsize_t. |
| `onSessionEnter` | 11 | `0x517CF28` | `0x1606BB0` / `0x1606B40` | `0x160A930` | Copied SessionEnteredContext, registered RTTI `0x5F65EB0`. |
| `onSessionLeave` | 12 | `0x517D0B0` | `0x1605670` / `0x1605600` | `0x1609800` | Signed32 value converted with PyLong_FromSsize_t. |

The three scalar invokers sign-extend EDX before original import slot `0x4EC7388` (PyLong_FromSsize_t); they do not pass an event object or a native pointer. This proves representation and one-argument dispatch, not the valid ID domain for every integer. They retain the existing GIL/list-count/one-tuple invocation structure. Empty lists detach through the selected unregister virtual; native subscription/list lifetime rules remain as in the previous audit.

For loaded/entered events the map-vtable-register-invoker join now establishes the exact class correspondence previously left open. Both invokers use conversion mode3; the already audited mode3 constructor calls the supplied copier and owns its allocated value. Loaded uses `0x16386F0`, which allocates12 bytes and copies one qword plus a DWORD at+8. Entered uses the existing eight-byte copier `0x13A5790`. These are snapshots of scalar context storage, not retained session-manager pointers. Python class publication still has no public member-binding chain for either context. Thus **do not use Python `info.sessionGUID`, `info.sessionID`, `info.isNewSession` or `info.allSessionsLoaded` merely because the native bytes or Lua members are now known**. Live class inspection, outer conversion errors and interpreter teardown remain untested.

## One native event can reach Lua and Python independently

Initializer `0x3341E0` publishes Lua `event` tables and installs native callbacks. It binds exactly the selected internal keys6,7,11,31,48 as OnSessionLoad, OnSessionLoaded, OnSessionEnter, OnCameraSequenceEnd and OnLeaveUIState. It also registers the two session Lua classes through `0xE8D860` / `0xE8DAF0`. The callback records for load/loaded/entered use the same registry manager and typed keys as the Python subscribers:

| Native event | Typed key storage | Python register | Lua initialization callback / registration helper | Selected producer |
| --- | --- | --- | --- | --- |
| SessionLoad | `0x62BD538` | `0x1606330` | `0x334B20` through `0x462FD0` | `0x72D090` |
| SessionLoaded | `0x62BD550` | `0x1606110` | `0x3350B0` through `0x464640` | `0x88F7D0` |
| SessionEnter | `0x62BD5B0` | `0x1606BB0` | `0x3357D0` through `0x4647C0` | `0x88FD00` |

This closes an actual shared native producer/key/consumer join. The Lua and Python callbacks are separate subscriptions/converters; delivery is not a switch choosing one language. These selected routes do not read SetEnablePython. An input-language flag therefore does not select which of these native listeners receives an event.

The same Lua initializer installs camera callback `0x335C90` through `0x464940`, key `0x62BDA90`, and UI-leave callback `0x3361C0` through `0x464AC0`, key `0x62BD820`. It does not install object/quest/unlock Lua adapters in this bounded function. This is bounded registration coverage, not proof those events are impossible through every Lua state, dynamic member or other native extension. The keys are not the XML SimpleEventType dataset numbers.

## Loaded context: Lua fields and native value origins

Lua `SessionLoadedContext` registration `0xE8DAF0` explicitly binds four member names and offsets:

| Lua member | Native offset / observed width | Selected producer `0x88F7D0` |
| --- | --- | --- |
| `sessionGUID` | +0 DWORD | Session-owning object's virtual+0x1E8 result EAX. |
| `isNewSession` | +4 byte | Owner byte+0x1FA. |
| `sessionID` | +6 WORD | Owner+0x40 interface's virtual+0x10 result AX. |
| `allSessionsLoaded` | +8 byte | Producer's input DL. |

Producer creates this local context, optionally emits diagnostic/telemetry work and always reaches its typed callback snapshot on the inspected normal path. It copies callback descriptors via `0xD2F00` and supplies the address of that local12-byte context to the registry callbacks. Names/offsets and byte/WORD/DWORD storage are closed here; complete owner bootstrap, ranges, sentinels and every member's Lua coercion/signedness policy are not inferred from them. Padding bytes are not public fields.

Lua adapter `0x3350B0` selects event.OnSessionLoaded and calls `0x40F0C0` -> `0x40F0F0` -> `0x43D780`. The last helper establishes the userdata type and copies the same qword plus DWORD into Lua userdata. The callback therefore receives a typed value copy, not the producer's transient stack pointer. Both runtimes may observe the same event while receiving independent value storage. This is not per-handler isolation inside Python: the Python invoker converts once before its handler loop and passes that same converted object to each selected Python callable. The Lua adapter creates its userdata value inside its per-handler loop. A future host requiring isolated subscriber snapshots must implement that contract explicitly; it cannot infer it from the existing Python list. The existing shipped bench.lua read of `levelLoadedInfo.sessionGUID` matches the native member registration. No writing of this context is shown to mutate game-session state.

The copied layout is12 bytes despite Binary Ninja's inferred int64-pointer Pseudo C displaying the second store as an indexed qword. Actual instructions in both `0x16386F0` and `0x43D780` use a DWORD for the final+8 transfer. The instruction-width contract takes precedence over that inferred pointer type.

## Entered context: eight copied bytes, opaque public classes

`0x88FD00` creates an eight-byte local record: +0 is supplied EDX; +4 is a byte loaded from a manager-selected entry; +6 is supplied R8W, with a sign-extending input operation in this producer. It dispatches the typed key `0x62BD5B0`. Its diagnostic identifies CGameSessionManager::PeerEnteredSessionNet. That name does not establish a safe scripting ABI or global multiplayer authority.

Python receives the registered SessionEnteredContext copy through `0x160A930`. Lua receives its own qword copy through `0x3357D0` -> `0x40F410`. Lua class registration `0xE8D860`, like the inspected Python registration, has no named member-binding chain. Native scalar positions do not thereby become public `sessionGUID` or `participantID` fields in either language; those names/domains remain unassigned for this raw entered-context prefix.

For SessionLoad, `0x72D090` reads a DWORD from its selected loader record+8 and dispatches key `0x62BD538`. Both inspected language adapters convert that supplied scalar to a signed integer. SessionUnloaded and SessionLeave integer conversion is closed, but their complete producers, ID domains and ordering remain follow-up work. It would be incorrect to give all five session callbacks the same payload schema.

## Practical use and remaining limits

The already shipped registration patterns remain `Anno6.GameEvents.onSessionLoaded.append(handler)` in Python and `table.insert(event.OnSessionLoaded, handler)` in Lua. With the verified Lua class, a proposed Lua handler can read its argument's four members above. Python handlers should treat the two context objects as opaque until public member access is independently established. The three scalar Python handlers accept one integer; do not assume one of the opaque classes or call a getter on every event just to enumerate it.

These are static use contracts, not game-tested recipes. GIL management does not identify an OS thread or confer simulation authority. Handler exceptions, concurrent/list mutation, precise ordering across the two language listeners, deferred registration, full teardown, save restoration and multiplayer delivery/duplicate-execution policy remain open. No callback was forced, no host/consumer hook changed and no mod installed.
