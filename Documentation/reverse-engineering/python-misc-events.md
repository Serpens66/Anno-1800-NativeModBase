# Remaining Python event forms and timer attributes

This continues [the earlier payload audit](python-event-payloads.md), [sessions and Lua](python-session-events.md), [object events](python-object-events.md) and [quest/unlock events](python-quest-unlock-events.md). All RVAs use current Ubisoft EXE SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`. [Evidence](baseline/evidence/python-misc-events-20261213.json) joins actual Binary Ninja Pseudo C/SSA/selected byte reads with independently decoded PE instructions. No callback or game operation was executed.

## Six remaining selector-backed events

| Attribute | Key | Wrapper vtable | Register | Invoker | Native descriptor | Selected Python argument |
| --- | ---: | --- | --- | --- | --- | --- |
| onAssetCreated |15| 0x517CEB0 |0x1606990|0x160A780|0x62BD610| one int |
| onAssetRemoved |16| 0x517CED0 |0x1606770|0x160A5D0|0x62BD628| one int |
| onAssetWatcherDone |17| 0x517CE90 |0x1606550|0x160A420|0x62BD640| one int |
| onChangeSelection |32| 0x517D130 |0x1604130|0x1608550|0x62BD7A8| one attempted set of converted native elements |
| onDataReload |5| 0x517D150 |0x1604350|0x1608700|0x62BC5D8| one str |
| onDataUnload |4| 0x517D190 |0x1604570|0x1608880|0x62BC708| one str |

The constructor's selector-to-vtable assignments and register routines join these names to actual invokers. Register sets wrapper+0x10 and installs its typed callback record immediately or through the existing deferred branch. Each selected invoker takes the GIL, checks backing-object length, detaches an empty-list wrapper, converts its argument once and uses the existing one-argument helper for handlers. The original initial-count iteration, error containment, reentrancy, cached-list re-arm and teardown limits remain. A callback argument is not universally a typed event struct.

The three asset invokers sign-extend EDX before original cell `0x4EC7388`, independently identified as `PyLong_FromSsize_t`. Their representation is signed32 promoted to a Python int, not a pointer to a public payload class. They do not require the event RTTI converter used by object events. Producer ID namespaces, zero/sentinel meanings and participant scope remain unassigned; do not rename the values to asset GUIDs solely from the attribute names. No Lua counterpart for these events is established by this pass.

## Data unload/reload: one owned Unicode value

Both data invokers pass the native wide-string object to `0x15F7EF0`. This helper chooses inline versus heap UTF-16 storage using capacity+0x18, calls `WideCharToMultiByte` with code page65001, then calls `PyUnicode_FromString` through original cell `0x4EC74C8`. Thus the callback receives one Python str, not zero arguments and not a guessed context object's filename member. It owns the converted value rather than borrowing a wide-character buffer.

The helper starts with an empty narrow string. If the required UTF-8 length excluding its terminator is nonpositive, it skips the buffer-fill branch and still attempts Python-string construction. A null Python-string result takes the existing error helper; other conversion failures and final callback error containment are not runtime-certified here.

Two selected producers close a useful source/lifetime chain. In `0xA65810`, diagnostic `CGameToolOneDataHelper::LoadScenario` identifies a route that emits DataUnload through descriptor `0x62BC708`, with RDX pointing to helper+0x218. It snapshots callbacks, invokes the records, performs later external data work and sets byte+0x4C0 to1. In `0xA65C90`, `LoadScenarioFinalize` returns early when that byte is0; otherwise it performs preparatory work, emits DataReload through `0x62BC5D8` with the same wide-string storage, then clears the string and writes byte+0x4C0=0.

These are selected scenario data lifecycle routes, not a universal save-loaded or all-resources-ready event. The surrounding services, all writers of the source string, other emitters and full reload ordering are outside closure. In particular, the Python callback receives a converted value before that native string is cleared, but the event name does not promise that every later cache update is complete.

## ChangeSelection: a set conversion with an unresolved element type

`0x1608550` calls `0x1638540` with conversion mode3. The latter creates `PySet_New(NULL)`, walks native linked nodes, and converts each node's value at+0x10 using RTTI `0x5F650D0` through `0x209F70`/`0x209B80`; successful elements are added with `PySet_Add`. An empty source returns an empty Python set. An element-conversion or set-add failure releases temporaries and returns a null result. Full outer propagation is not newly established.

The supplied callbacks `0x1644EC0` and `0x1644F10` both allocate0x20 bytes and transfer three qwords at+0,+8,+0x10 plus a **DWORD** at+0x18. That is28 defined copied bytes in a32-byte allocation; four tail bytes are not assigned by these bodies. The second callback is another transfer variant, not a destructor. Binary Ninja's inferred qword assignment for the last field must not replace the actual DWORD store.

The raw direct-RIP index has one reference to this RTTI, in `0x1638540`; no public class/member registration is established here. An indirect registration is not excluded. Consequently this is an attempted set of typed native records, not a certified set of integer OIDs, GameObjectID objects or live object pointers. Its three copied qwords may contain unclosed pointer/ownership semantics. Do not retain or dereference guessed members, and do not conflate this selector32 with ObjectSelected selector26.

## Three separate timer-list attributes

| Attribute | Exact getter | Returned native reference storage |
| --- | --- | --- |
| onRenderTimer |0x208B80| registry+0x10 |
| onGUITimer |0x10B900| registry+0x18 |
| onGameTimer |0x133A40| registry+0x20 |

Each complete five-byte getter is only `LEA RAX,[RCX+offset]; RET`. Registration and independently checked memory bytes establish the name/slot association. The initialized backing lists are allocated by the already audited namespace publisher and released by the registry destructor. Unlike the twenty selector-backed accessors, these getters contain no call, selector lookup or lazy-subscription path.

This closes storage/access behavior only. It does not establish a native emission path, callback arity, delta-time field, time unit, pause/speed behavior or execution thread. Do not install a recurring handler on the assumption that a timer-named list necessarily fires. Two leaf getters were not present as analyzed Binary Ninja functions; their exact MCP memory bytes and independent Capstone decoding were used instead. Missing function analysis is not missing game code.

## Lua relationship and remaining limits

[The concrete session bridge](python-session-events.md) demonstrates how separate Lua/Python adapters subscribe to the same native event. These six event names and three timer attributes do not acquire that proof by analogy. The complete selected Lua initializer has its own bounded five-event registration surface; dynamic Lua roots and alternate bindings remain separately searchable. Neither a Python attribute name nor passive Lua capture absence proves that a language can or cannot reach the feature.

Reusable closed facts are scalar-versus-string-versus-typed-set forms, conversion/copy widths, selected source-string lifetime and exact timer getter storage. Remaining work includes asset-value identity, successful selection element registration/public fields, full reload ordering, timer producers, callback errors/mutation/teardown, and game/save/MP acceptance.
