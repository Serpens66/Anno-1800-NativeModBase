# Python object events: native payloads, copying and language boundaries

This continues [event/update foundations](event-update-foundations.md) and [the earlier payload audit](python-event-payloads.md). All RVAs belong to current Ubisoft executable SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`. [The evidence receipt](baseline/evidence/python-object-events-20261213.json) pins complete selected Binary Ninja outputs, independently decoded instructions and current source identity. No event, Python callback, native operation or game was executed.

## The closed registry-to-adapter associations

The event map constructor `0x15F80A0` assigns the following wrappers to internal selectors. Getter names come from current Anno6 registration, not from invented callback signatures. Register/unregister addresses are the corresponding vtable slots +8/+0x10. The register routine supplies its specific invoker and the existing captured-receiver thunk `0x1FCDC0` in a 32-byte callback descriptor.

| Attribute | Key | Vtable | Register / unregister | Python invoker | RTTI | Copier and byte count |
| --- | ---: | --- | --- | --- | --- | --- |
| `onObjectSelected` |26| `0x517D050` | `0x1605230` / `0x16051C0` | `0x1609400` | `0x5F65938` | `0x16386F0`,12 |
| `onObjectBuilt` |27| `0x517D010` | `0x1605010` / `0x1604FA0` | `0x1609200` | `0x5F65A48` | `0x1638720`,16 |
| `onObjectDestroyed` |28| `0x517D030` | `0x1604DF0` / `0x1604D80` | `0x1609000` | `0x5F65A10` | `0x1638740`,48 |
| `onObjectGUIDChanged` |29| `0x517CFF0` | `0x1604BD0` / `0x1604B60` | `0x1608E00` | `0x5F659D8` | `0x1638720`,16 |

These are not XML SimpleEventType numbers. `onObjectSelected` and `onChangeSelection` are separate native selectors; a selected-object event must not inherit a selection-collection signature. Their payload sizes likewise must not be interchanged just because two invokers share a generated loop.

For each inspected invoker the normal path takes the Python GIL, obtains the callback-list size and unregisters on an empty list. A nonempty list attempts RTTI conversion through `0x209F70`, passes mode3 and the listed copier to `0x209B80`, then calls the common one-argument handler helper `0x161F5C0`. Normal cleanup decrefs temporaries and releases the GIL. Lazy subscription, cached list alias re-arm, initial-count iteration and unclosed exception/mutation/teardown conditions from the earlier audit still apply.

The copy helpers establish byte ownership without inventing fields. `0x1638720` allocates 16 bytes and copies one SIMD block; `0x1638740` allocates 48 and copies three blocks. `0x16386F0` allocates 12 and copies a qword plus a DWORD. Binary Ninja's inferred pointer type makes the latter look like two qword assignments; the actual DWORD store at `0x163870E` is authoritative. The shared 16-byte copier does not make built and GUID-change payload types interchangeable. A shallow byte copy also does not retain any pointer target that an unclosed payload might contain.

The earlier mode3 converter audit establishes the supplied-copy branch. Successful conversion consequently owns the copied native payload storage. Successful RTTI/type registration and public member exposure remain separate prerequisites below; a copied 16-byte native struct is not automatically a Python object with `.oldGUID` and `.newGUID`.

## GUID-change native payload and timing

The immediate native event used by selector29 is backed by descriptor `0x62BD778`. Register `0x1604BD0` uses that descriptor and invoker `0x1608E00`. A producer in `0xC16310` is identified by the original `rdgs::CGameObject::ChangeGUID` diagnostic and independently decoded full inspected span `[0xC16310,0xC175B6)`.

| Native payload offset | Width and meaning | Dataflow evidence |
| --- | --- | --- |
| `+0` | DWORD previous Asset GUID, signedness not independently assigned | Old object GUID is read from object+8 at `0xC1675F` and saved; reloaded at `0xC16F36`/`0xC16FA1`, stored to payload at `0xC16FE1`. |
| `+4` | DWORD current/new Asset GUID, signedness not independently assigned | Object+8 is written from the requested GUID at `0xC16BD7`; its later value is loaded at `0xC16FE5` and stored at `0xC16FE8`. |
| `+8` | Full64-bit live object identifier (OID) | Object+0x28 is read at `0xC16FEB` and copied at `0xC16FEF`; native listener `0xB92000` reads this qword and resolves it through `0x886C20` with lookup flag1. |

These are **native field meanings**, not recovered public Python property names. Both GUID fields describe asset definition identities; neither is an OID, participant ID or selection index. The OID is not narrowed to32 bits by this event.

The selected producer snapshots registered native callback records through `0xD2F00` at `0xC172A4`, passes the 16-byte stack payload at `0xC172E4`, and calls each descriptor's +0x18 thunk at `0xC172EB`. The sequence is after the object's GUID write and payload creation but before later cache/refresh operations in the same function. The event is therefore not a pre-change veto, nor evidence that all subsequent updates have finished. The snapshot copies callback records, not captured receivers; existing lifecycle limitations remain.

The initial guard requires a nonzero requested GUID and either a GUID difference or a difference in the third integer/variant state at object+0x38. Thus the surrounding native route can be entered for a variant difference even when old/new GUID values are equal. Additional asset/configuration/context branches can return before emission, and the function has a recursive alternate path. Do not equate any attempted ChangeGUID call, the direct Python method's None result, this selected event emission and fully completed gameplay transformation. The third argument's valid variant domain and full mutation/failure semantics remain outside this bounded payload audit.

As an independent consumer check, native listener `0xB92000` uses payload+8 for a live OID lookup, forwards old GUID from+0 to `0xB91E30`, and builds another local record with that OID and new GUID from+4 before `0xB91C80`. This confirms the field split and later readers. Its downstream bookkeeping is not promoted into a complete changeGUID implementation contract.

## Public Python usability remains a different question

Each object invoker attempts one typed argument. The selected direct-RIP reference index has exactly one reference to each RTTI `0x5F65938`, `0x5F65A48`, `0x5F65A10` and `0x5F659D8`: the respective invoker. This bounded index does not establish a successful type registration or Python member binding. The converter's `Unregistered type : ` branch remains relevant. Indirect tables, other modules and live registration were not excluded by that negative search.

No public Python `.objectID`, `.GUID`, `.oldGUID`, `.newGUID`, owner, selection collection or destroyed-object member is established here. Only the GUID-change native payload's field meanings are newly closed. Built 16, destroyed 48 and selected 12-byte snapshots retain unclosed public layouts, pointer semantics and retention beyond interpreter teardown. A consumer should not ship guessed property access merely because the native list getter exists.

## Relationship to Lua

The common source is the typed native game event and its registry descriptor, not one language's handler list. Python's selector map and generated typed converter are distinct from the known Lua `event.On...` adapters. The current passive Lua capture explicitly marks `event` and GameObject roots as dynamic-index/lookup-not-evaluated. Missing exact object-event spellings in that capture are not proof that Lua cannot expose them.

This pass does not establish a native-to-Lua adapter for these four object events. It therefore neither promises a working Lua `event.OnObjectGUIDChanged` table nor describes the Python event as a supported Lua-exclusive replacement. The [session event continuation](python-session-events.md) supplies concrete parallel Lua/Python paths where the mapping is actually traced. Event names, capitalization and payload representation must be checked separately for each language.

For a future shared scripting bridge the reusable boundary is the native producer and a copied, explicitly typed value payload. The verified GUID-change scalars provide a candidate value schema after host registration/ownership/phase/error contracts are completed. They do not authorize a private consumer detour, raw-pointer exposure or multiplayer authority. NativeModBase remains the physical owner of any audited interception.

## Remaining work

Close successful object-event RTTI registration and public Python member binding, selected/built/destroyed producer fields and pointee ownership, object deletion validity, deferred event delivery, outer exception containment and teardown. A focused passive live type observation would distinguish missing converters from incomplete static registration coverage. No live event, save or multiplayer acceptance is claimed by this static continuation.
