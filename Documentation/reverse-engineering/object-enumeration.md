# Enumerating game objects across loaded sessions

Evidence status: **static**, 2026-12-25. No game was started. Addresses are RVAs, written Ubisoft / Steam, for `Anno1800.exe` SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535` and the private image `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7`. Steam addresses come from code-pattern matches. The walk, the session-state filter, the owner field and the thread-role slot were disassembled a second time independently on Ubisoft, the walk also on Steam. The manager global, the minus 8 and the displayed-session pointer were rechecked at their references on both builds.

## Scope of the object manager

The lookup component described in [object foundations](object-component-foundations.md) belongs to an **area**, not to a whole session. TLS `+0x15A8` is the current area and `area+0xE8` its AreaObjectManager (constructor `7B1760 / 7B50D0`). A session owns a vector of areas. `getObjectByID` (`886C20 / 88A570`) selects the area through the context helper before the seven-bucket search.

| Item | Location |
| --- | --- |
| Session manager | Global `62B6F80 / 62BC260`, complete object is the stored pointer minus 8. 64 slots at `+0x48`, displayed session at `+0x248`. |
| Session context | `+0x08` DWORD session GUID, `+0x0C` WORD session ID, `+0x20` DWORD state, `+0x208` GameSessionManager |
| GameSessionManager | Area vector `+0x58..+0x60`, 16-byte entries: WORD area ID, pointer at `+8` |
| Area | `+0x08` WORD area ID, `+0xE8` object manager |
| Object manager | Seven buckets from `+0x40`, stride `0xB8` |
| Bucket | Primary list sentinel `+0x20`, count `+0x28`. Alternate sentinel `+0x60`, count `+0x68`. Bytes `+0xB0` blocked, `+0xB1` visiting, `+0xB2` deferred. |
| List node | `+0` next, `+8` previous, `+0x10` OID, `+0x18` object |
| Object | `+0x08` DWORD asset GUID, `+0x0C` WORD owner, `+0x0E` WORD kind, `+0x28` QWORD OID, `+0x40/+0x44/+0x48` float position, `+0x58` DWORD state mask |

Owner getter `C19BB0 / C1D550` returns WORD `+0x0C` in mode 0. The bucket index equals the kind. Kind 4 was identified earlier as the building-slot category. The other kinds and most state bits remain unnamed.

## Original loops

`930930 / 934280` walks the primary list of all seven buckets for the current area. It starts at the node after the sentinel, stops when it returns to the sentinel, skips null objects and reads neither guard bytes nor state mask. `7B4000 / 7B7970` and `7B4140 / 7B7AB0` set the visiting byte during their loops. Objects added meanwhile enter the alternate list and are merged by `C22CC0 / C26660`. **This protects against callbacks on the same thread. It is not a lock.**

`707130 / 70A410` visits the session slots and accepts only states 4 and 5. Observed states: 1 created, 2 loading, 3 loader finished, 4 finalized, 5 running, 6 unloading, 7 invalid.

`getObjectByID` requests state mask 1. The loop above applies no mask, so its result can contain objects that a script cannot resolve by ID.

## Thread evidence

- `system.start` coroutines resume through `33B5E0 / 33E8D0`, reached from the call at `E6B46` in meta-tick job `E6980 / E7900`. The condition-manager call at `E6B2B` directly precedes it.
- The job is posted after the session jobs of the previous round have finished. Jobs of sessions not on screen are posted after it returns. The displayed session shares its single-thread scheduler class.
- The job records its thread ID in role slot 8 before these calls, using compare-exchange. The slot is at `+0x40` of the registry stored in global `62B6F50 / 62BC230`. A mismatch does not block other threads.

This supports reading from a coroutine. Trigger scripts are likely in the same phase, but not every ActionExecuteScript route was followed. Sessions not on screen simulate on other threads, therefore a call from inside a session job could race. The absence of every other concurrent writer is unproven.

## Existing enumerators

`887BA0 / 88B4F0` visits every object of the current session through a native `std::function` and changes the TLS area. `887C90` filters by property ID. The Lua binding `getObjectGroupByProperty` (`15FE960 / 1602320`) builds a filter from a participant and the current session GUID. None of them covers another session without a context change.

## Open

Runtime confirmation of completeness, preplaced objects with the editor bit, water areas, position units, state bits and the thread role for each script entry path. Object count, cost and behavior during load, unload and multiplayer are unmeasured. No Steam run.
