# DLC deposit persistence

Enable the v1 operation through a subscribing module before loading a game. Back up the entire profile first. A request requires both the exact image and all fourteen audited hook sites. A successful startup log only confirms installation. Check the actual save and the reconstructed object.

## Storage and lifetime

The host keeps the original allocation unchanged. A private field `GameSessionManager/CSlotManager/NmbDlcSlotOre` in each session contains the bytes ORE, version byte 1, a little-endian 32-bit count and sorted rows of full OID64, original GUID32 and current GUID32. Only differences matching the allocation serialized by that session qualify. No separate file or filename lookup is involved.

* The [setup and mode guard](../slot_ore_mode.h) associates a promoted setup with the accepted native load. Unknown callers, conflicting requests and unmatched setup state do not authorize a new world.
* [World ownership](../slot_ore_world.h) ties the private reader to the component and session context. Destruction or another read retires the old instance. The two host-local serials identify the component instance. They are not engine queue identifiers. No generic consumer commit follows from this.
* Allocation visits establish identity through the effective registry entry. The [registry tracker](../slot_ore_registry.h) revokes incarnations on removal, replacement or area clear. The [store observer](../slot_ore_capture.h) records changes after the GUID store, before subscriber callbacks. A failed setter without that store cannot assert a new live value.
* Existing allocations can use a compatible current value in the normal setter. First assignments still use the game's weighted choice. The original quota path, indexing and partner work remain in place. The archive writer uses values only. A log entry for a snapshot does not confirm disk success.

## Acceptance and limits

The [original failure](../../Documentation/reverse-engineering/dlc-slot-ingame-diagnostic.md) was reproduced independently. In the 2026-12-14 Ubisoft 34203 single-player test the original New World allocation for OID `8064218200000040` was 1372. Changing it through the generic script setter to 1375 produced a single 24-byte field. Manual reload returned 1375. A subsequent unsaved edit to 1386 survived activation of DLC 24963. The DLC save retained 1372 as the original and 1386 as the current asset. All nine original rows were preserved. The allocation count rose from 9 to 14. A timed autosave restored 1386. A separate pair of deposits exchanged 1372 and 1375 and survived both reload and process restart. Reverting one to the original left only the other row in the field.

During a load, the next setup revision can advance before the departing component is serialized. The original implementation dropped this save. The export path now checks the previously admitted component, TLS context, setup and meta owners, both mode bytes and the still-applied revision. The separate successor check is limited to the preceding generation and the same setup owners. Neither exception authorizes a new allocation, a read or a setter. In the final Ubisoft test, the departing save restored 1387 and 1372 after an intervening load of the unmodified profile returned 1372 and 1375. Activating the second DLC preserved both values. The exit backup contained the same two rows. A snapshot refused during a transition can still omit edits. No failure is promoted to a successful public save event.

MSVC 14.41 default mutex initialization faulted in a standalone lock probe with the game's MSVCP140 14.23. Building with `_DISABLE_CONSTEXPR_MUTEX_CONSTRUCTOR` passed that probe with both 14.23 and 14.52 and allowed the same game load to complete. Keep this definition for all host C++ translation units.

Coverage is limited to changes reaching the observed store after allocation binding. Direct memory edits, alternate stores, pre-binding edits, removed assets, changed allocation keys and previously lost choices cannot be recovered reliably. Unsupported, missing or rejected data leaves vanilla reconstruction in control. Saving without the provider may discard the extra field. A changed mod pack can change compatibility. The asset check requires a concrete target, compatible relation and compatible first variation or bounds. Additional slot layouts and concurrent third-party mutations need individual testing.

Steam is tested offline only. Ordinary multiplayer and co-op loads are enabled for testing. No multiplayer run, live research permit path, arbitrary mod pack, unsafe unload, or universal save transaction guarantee is claimed. The optional public save-data provider and pre-job callbacks remain unavailable.

## Multiplayer test

All peers need matching host and module versions, options, game data, DLC and mods. Use a disposable profile. Check the startup log for an active dlc_slot_ore_persistence capability on each machine. Load the same save and confirm `mode=mp` on each side. Use a synchronized in-game ore change, save as host and reload together. Compare the same deposit before and after reload, then repeat after another DLC activation. Stop on a mismatch. Preserve both logs and the test save.

Compare `snapshot_digest` on the saving side with `read_digest` on each recipient for the same nonempty, unchanged allocation set. The former covers candidate rows before filtering against the serialized ledger. The latter covers decoded rows. Both hash the sorted OID, original and current values. Local request and generation counters can differ. The digest is diagnostic only. Check the actual result even when digests match.

The native online import reaches the shared setup and session archive paths on the two audited builds. No peer packet is added. A local script edit is not broadcast. Actual peer transfer, reconnect, desync recovery and late join require separate live evidence. The host-wide multiplayer flag stays unset. Other mods can use the separate [session store](session-data.md) without requesting deposit behavior.
