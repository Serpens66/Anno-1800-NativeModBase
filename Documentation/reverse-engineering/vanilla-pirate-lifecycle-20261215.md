# Pirate load lifecycle: presence producers and objective completion binding

This documentation-only continuation narrows the remaining bug-report-2 chain from [quest restore and retirement](vanilla-pirate-load-closure-20261214.md). It identifies the direct producers of Pirate presence, the quest manager's mode7 restoration pass and the callback that writes the objective completion byte. It does **not** establish which loaded prebuilt-group condition first becomes wrong in a reported save.

## Scope and evidence

New native semantics are static, **Ubisoft-only**, SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version `21.35902.2.34203`. All addresses are RVAs, preferred base `140000000`. The [receipt](../reference/vanilla-pirate-lifecycle-20261215.json) binds fresh original-PE bytes, independent Capstone instruction windows, complete selected Binary Ninja Pseudo C exports and the current Vanilla XML hashes. Raw work is local-only in `ModDrafts/Vanilla-Causal-Depth-20261215/out/pirates`. No original-code execution, game/save reproduction, mod change, Steam transfer or implementation acceptance follows.

## Presence-false is already a downstream action on the observed direct routes

The exact-image structural index finds two incoming direct tail transfers to `10A5E50(Pirate*, bool)`:

| Producer | Bool | Earlier operation |
|---|---|---|
| `10A5F00`, diagnosed `CPropertyPirate::ResettleIsland` | true | Resettlement operations and dispatch |
| `10A6CC0`, comeback deadline writer | false | Configuration resolution, optional deadline write, then `10A6C10` with byte1 |

`10A5E50` stores BYTE `Pirate+21`, obtains the participant WORD through `C19BB0(owner,0)`, and emits the packet immediately through `10C6070` or through the deferred wrapper `10C61A0`. It does **not** compare the new value with the previous presence byte before dispatch. Consequently repeated invocations of the deadline writer can issue another false packet even when the stored byte was already false. Whether deferred delivery coalesces, and whether such repetition occurs in an affected save, are separate questions.

In `10A6CC0`, a valid owner/configuration is required. A nonzero config QWORD `+70` controls the deadline calculation, but the following `10A6C10(...,1)` and `10A5E50(...,false)` execute on the valid-config path even when that duration is zero. Therefore “no new deadline was written” does not imply “no presence-false packet was issued.” `10A6C10` constructs a **different** participant-plus-byte packet for `10C6520` / deferred `10C6600`; it must not be conflated with the presence packet or given unverified downstream semantics.

The previous audit's conditional `false -> giver quest state5 -> OnEndQuest -> rearm` chain remains valid. The new producer join adds a causal restriction: **on the observed direct paths, false presence can be an effect of an earlier rearm**, rather than an independently proved original load trigger. A cycle cannot be declared solely from that graph: the callback clears tracked IDs, terminal quests reject subsequent transitions, and active/retired ownership changes constrain later passes. Indirect calls outside this structural census remain possible; no global negative claim is made.

## Additional routes into the deadline writer

`10A3510`, Pirate virtual slot `+28`, can invoke `10A6CC0` after clearing timer `+50`. The [earlier component audit](vanilla-pirate-comeback-20261214.md) owns its exact Kontor/area and Attackables conditions. Since the deadline writer emits false presence, a successful execution of that virtual branch supplies a concrete *possible* upstream route to the abort producer. This does not close the missing generic lifecycle caller or establish that a failed reload traversed it.

`10A4770(Pirate*, areaWORD)` is a separate registered area-related callback. Registration in `10A37C0` associates it with native key `62BC908`; the same method registers the quest-end callback under `62BD6A0`. `10A4770` first requires a valid Kontor weak reference and equality between its WORD area at `+2C` and the input area. With the selected resolved area object DWORD `+248==1`, it invokes `10A6CC0` and then `10A5CE0(Pirate,0)`. The alternative constructs/dispatches a message. The native key's external event name and the meaning of that area value are not independently established here; neither “load event” nor “destruction event” is asserted from this registration alone.

## A concrete mode7 quest reconstruction pass

QuestManager method `9C06A0(manager, context)` tests DWORD `context+10`. Its mode7 branch iterates both pointer vectors:

- active `manager+120..128`;
- retired `manager+138..140`.

For **each** pointer it calls `DE9C70(instance)`. This closes the earlier unknown use of the load flag in `DE7350`: `DE9C70` explicitly passes byte1, so that ordinary new-quest assignee/start-time/session initialization is skipped on this route. Mode4 takes a different preparation route; mode4 and7 subsequently register additional work. These are native context modes, not an asserted complete order of public Lua/Python loaded events.

`DE9C70` then:

1. Obtains objective container `instance+210`; returns early if absent.
2. Writes `container+20 = instance`, restoring its owning instance link.
3. Uses the stored string at `container+30` with resolver `98D850` and passes the resulting shared reference to `F46750(container, reference)`.
4. Clears/releases the instance's previous shared reference at `+228/+230`.
5. Calls `DEDA30` with a visitor whose virtual call target is thunk `DFEBC0 -> E0B0B0`.

`E0B0B0` examines each supplied reference with `9E3BB0`. A selected reference is stored at `instance+228` through `3FC2D0`; it returns false to stop traversal, while the nonselected branch returns true. `DEDA30 -> F45AF0 -> 13CE720` explains that traversal: a present explicit shared reference is used; otherwise the objective container's reference at `+10/+18` is acquired. The visitor runs for the node and, while it returns true, recursively for children from virtual slot `+A8`. This is a real rebuild/selection pass, not an unconditional state write.

The precise selected node semantics and whether all saved prebuilt-object references resolve are still open. Restoring owner/root references is necessary machinery; its presence does not certify the graph's runtime validity.

## Completion callback: storage, execution and byte writer

`F46750(container, resolvedReference)` stores the shared reference at container `+10/+18`. If the referent exists, it updates the stored name from referent `+8`, creates a callable capturing the container, and installs it at referent **`+E0`** through `05A2D0`.

`05A2D0` is a callable **swap/move helper**: it handles storage pointer `+38`, embedded/heap cases, moves/copies through virtual slots0/8, and destroys prior storage through `+20`. It does **not** invoke the callable's execution slot `+10`. Thus simply executing `F46750` during load is not proof that the objective completion byte becomes true. This distinction prevents a false serializer-to-completion causal claim.

The callback's vtable `5133FB8`, slot `+10`, points at **`F7DAE0`**. Its execution calls `F45EA0(capturedContainer)` and then **`F45DA0(capturedContainer)`**. `F45EA0` performs condition traversal and description/derived-data work; it is not itself treated as the boolean result. The second call is the concrete writer:

| RVA | Instruction / meaning |
|---|---|
| `F45DB0` | Compare BYTE `[container+8]` against zero |
| `F45DB4` | Already true: branch to return |
| `F45DBA` | Store BYTE `[container+8]=1` |
| later `F45DA0` body | Traverse with another visitor, clear selected reference-list contents, and perform further owner-related traversal when `container+20` exists |

This makes completion idempotent on this selected path. The earlier `DE9DA0` audit supplies the downstream reader: for native state0/1/2, a true objective-container byte `+8` requests native state3 (`Reached`, public dataset ID4). That then reaches ordinary terminal retirement and the Pirate callback; it is the **rearm** branch because Pirate resettles only on native4 (`Failed`). The body above does not explain the separate source of native4 for a returning fleet.

A concrete condition-side emitter is now joined too. `13CBD50(condition)` runs `13CD950`, checks `condition+118` (callable `+E0` storage pointer `+38`), acquires a shared self reference and calls **`13CF550(condition+E0, reference)`**. `13CF550` requires nonnull callable storage and invokes its vtable **`+10`**, then releases the reference. If that field still contains the callable installed by `F46750`, execution reaches `F7DAE0` and the completion-byte writer above. Later replacement or teardown is a separate lifetime concern.

The method is reached indirectly; no direct incoming transfer was indexed. Its precise virtual dispatch site for `A7_QuestDestroyObjects` and the first incorrect loaded condition/group evaluation remain unjoined. This audit therefore proves **which callback can mark the restored objective complete**, not **why a particular restored objective is incorrectly marked complete**.

## Useful remaining boundaries

The next bug-specific evidence should distinguish these sequences: an initial rearm/false-presence/giver abort; a condition emitter/completion-byte/state3 transition; or an independent native4 failure/resettlement. Their common OnEndQuest callback does not make them the same cause. Full generic `+28` lifecycle ordering, prebuilt-group membership restore, virtual condition emit admission and deferred participant-event ordering remain open. No save-repair policy or change to NativeFixes is proposed by this chapter.
