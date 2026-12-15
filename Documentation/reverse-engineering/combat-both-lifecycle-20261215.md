# Both continuation: replacement, failed construction and ground/air weapons

This documentation-only continuation deepens the [Both AI contract](combat-both-ai-20261215.md) and the [combat-type routing specification](combat-enum-functional-routing-20261215.md). There are two separate requirements: one weapon which can attack ships and air targets, and one constructed defender credited to both existing AI defense families. Enabling either one does not automatically implement the other.

Exact original Ubisoft Anno1800.exe21.35902.2.34203 SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred image base140000000. RVAs, offsets, flags and sizes are hexadecimal; stated ordinary counts, modes and type ordinals are decimal. Fresh read-only Binary Ninja Free6.0.10905 view33, original-PE Capstone5.0.7/pefile2023.2.7 and user-supplied source identities are pinned by the [machine receipt](../reference/combat-both-lifecycle-20261215.json) and [validation](../reference/validation/combat-both-lifecycle-20261215.json). Previous dated chapters and receipts are unchanged; corrections below supersede their specific interpretations.

Read the support dossiers for [replacement and destruction](combat-both-replacement-20261215.md), [late construction/finalization](combat-both-failure-20261215.md), [ordinary fire and operational source types](combat-both-firing-20261215.md), and [items/projectile overrides](combat-both-items-20261215.md). Raw exports remain ignored local research artifacts, not portable prerequisites. The [public repository map](../reference/public-repositories.md) supplies alternatives for sibling mod sources; local note/source hashes do not assert identical published contents.

## The remembered internal attack-type trick is real, with a precise scope

The user's HowTo.xml note around lines2596..2610 describes HunterAirship also behaving as BombardierAirship for item damage; Never Fixed vanilla Bugs.txt around lines271..278 contrasts Flak. Current native13B1770 confirms the corresponding operation-dependent source resolver: with mode2 it returns Seamine5 for runtime164, otherwise BombardierAirship2 for runtime Bombarder13D. The latter works without runtime Attacker. Other admitted modes use the single configured asset Attacker.BasicAttackType WORD10. One object can therefore use normal HunterAirship1 and mode2 BombardierAirship2 without a second BasicAttackType XML value.

This is not two independently scheduled normal weapons. A ground Flak without those special components retains Flak4 for mode2 and uses the extra Untargeted permissions in that row. Normal retention and primary/secondary fire use CanAttack mode5, the union of targeted/auto/untargeted columns. That explains a path through which an installed ground target can pass normal Flak fire admission, independently of whether its ordinary projectile has splash damage. CF7B40's automatic Bombarder require/exclude filter remains a separate restriction. The firing/item dossiers distinguish actual code, source configuration and the user's historical theory; developer intent and unprovided pre/post executable changes are not inferred.

A ship which fires one normal weapon at ships **and** air targets can use one registered Both source identity, suitable targeted/auto permission masks and a Both automatic query policy. No two-entry BasicAttackType field is required. Preserve geometry, LOS, cooldown, projectile, target-state/diplomacy, source-mode and impact contracts. Two weapon batteries, per-target ammunition or independent reload clocks would be a different feature. Existing mode2 substitutions must be mapped deliberately for a custom Bombarder carrier.

The actual item path is now explicit:13BE8F0 CCommandItemAction::ExecuteInteraction ->13C0420 creates SpecialAction.Projectile and passes the source OID through descriptor28 ->D8A650 ->runtimeProjectile38 ->D8AB40/D8BD60 ->mode2. Separately, UseItem2EB820 activates ItemAction.ActiveBuff through2EAE30/8A8960/8A8A70 and UpgradeList34E. DD47F0 rebuilds the vector consumed byCF7070's first-nonzero UseProjectile selector; EndUseItem2EBE20 disables the effect before clearing its row, and2EC7D0 invokes that end path on expiry. These mechanisms do not need to be inferred from an infotip-only projectile name.

The queued UpgradeList route is also joined: frame familyD77A5CE9 with add19462EE5/removeF296B7E2 dispatches through2A76C0 to151F540/151F7D0, which restore context, resolve full OID64, obtain34E and re-enterDD3A30/DD3C70. The original ownerBYTE54==4 readiness guard remains; a message handled result is not proof of application. This additionally closes the specific receiver handoff in the earlier [Python function surface](python-function-surface.md), without asserting a new synchronous or multiplayer-safe script API.

## Replacement has three different commit points

The newly closed positive chain is:

    1BA00A0 selects old full OID
      ->14550E0 builds opcode1, request180 bit1
      ->1492B00 mutates virtual state and emits AI Event1
      ->1491630 flushes removal before addition
      ->1494540 resolves old world OID
      ->0C12B40 queues DestructNextGameTick
      ->command dispatch2A76C0 /14E9D90
      ->C12750 CGameObject::Destruct and registry teardown

The old AI contribution disappears at the **virtual/AI publication**, before physical destruction.0C12B40 is not an immediate destructor; it schedules a later destruction command. The concrete command IDs, fields, context flags and teardown callees are retained in the replacement dossier. A later unsuccessful new placement cannot be described as leaving the old defense untouched.

The selected removal request also credits the old **AI planning budget** through145EB80(oldGUID,-1,...)->145E870 when its flag applies. This is separate from the new job's pending debit and planner failure refund. World destruction has its own context/resource-policy builder C10CB0/D14AD0; it is not established as the same amount or the same account. A replacement journal must not treat all three effects as one refundable scalar.

**Correction to earlier admission shorthand:**1BA17C0 returns an asymmetric Ground minimum predicate, but its false result is not a direct build/removal veto at these callers.1466220 writes reasonDWORD8=3C and can still enqueue the new request.147B9C0's result similarly becomes the reason through147A1B0 and queue resorting.1BA00A0 does not call that predicate before its destructive selection. A derived Both minimum/coverage protection must be enforced before the first destructive transition; the original minimum-reason code does not provide it automatically.

14921D0 has a concrete same-OID pending-command reconciliation path, but it is not a general rollback API. Its opcode1 scan removes matching30-byte rows by swapping the last row into the slot, then tests the opcode in the now-overwritten slot before deciding whether to suppress the removal. Preserve that original ordering; do not infer a saved-old-opcode decision from Pseudo C or advertise arbitrary cancellation of an already dispatched destruction command.

## Late failure is a publication/finalization problem, not just a null return

| Phase | Verified transition and consequence |
| --- | --- |
| Pending job accepted |147C0C0 debits its AI resource/capacity ledger once through145E870; this is one physical planning job, not one charge per contribution family. |
| Planner states4/5 |1A52C30's existing failure branch can reset pending and refund that job's AI debit once. |
| Planner state2 |The planner completed virtual emission; reset/clear does not establish a world object or the states4/5 refund. |
| Virtual publication |1492B00 creates the virtual/accounting record and its AI coverage contribution before world factory success. |
| World command dispatched |1492370 appends a processed30-byte record before1494180. Only successful result handling supplies the temporary virtual-to-world mapping. |
| Factory early rejection |08C04E0 may return null without a constructed object; absence of a matching world event leaves an acknowledgement outstanding in the selected normal chain. |
| Factory late failure |08C04E0 can already have emitted ObjectBuiltEvent before a later placement/attach failure and queued destruction.1494180's postlookup failure is another created-then-cleaned-up route. Null does not universally mean 'no build event'. |
| Finalization |1458200 matches world notifications to processed commands by their native opcode/GUID/coordinate contract.148CEF0 can bind an acknowledged world object to the existing virtual record without adding its AI contribution twice. |
| Waiting and timeout |1491F50 includes processed rows in its pending result; ordinary AI scheduling respects that result.14554D0 clears the processed/street acknowledgement barriers after more than14 hex, i.e.21 admitted blocked iterations. This is not a duration in seconds. |
| Timeout limitation |That clear block does not remove the published virtual AI record or invoke145E870 refund. It is not complete rollback or proof of permanent waiting. |

The failure dossier gives exact owner bases, pointer fields, match epsilon/ordering, actual add/remove notification distinctions and reset/cleanup paths. The selected positive code establishes an acknowledgement barrier and a bounded escape, rather than a universal permanent hang. Late-built-then-destroyed objects require both event outcomes to be considered; early no-object rejection cannot rely on a build notification which never occurred. A final return pointer alone is insufficient to certify either outcome.

The AI wrapper supplies factory flags containingC plus its retainedD8-dependent bit. In the selected factory, flags&4 bypass a large ordinary validation/cost branch. A rejection found elsewhere in the large factory must therefore be checked against this actual call's flags before being presented as an AI failure cause. AI planning-budget changes likewise do not by themselves prove changes to the player's world-stock balance.

The targeted collector continuation further joins887510 ->TLS contextE8 ->7B5CF0 ->7B5DB0 object-provider/OID ->C09640 initialization ->C0A520 component callbacks and C08F40 registration. Missing TLS/asset/provider/OID exits can therefore be separated from an initialized object and later outer-factory cleanup. This does not prove that the outer factory performed no unrelated or overlapping-object side effects. It also fixes the actual AIConstructionManager vtable base50E9150 and slot1A0=859B30. However, the finite admitted factory/destruction/virtual-slot front does **not** establish which exact indirect manager call invokes that notification in every late-failure branch. Same-offset UI/selection calls were explicitly excluded. Generic ObjectBuilt/Destroyed names do not fill that gap. The precise remaining boundary is actual manager-notification production and late-cleanup acknowledgement ordering; it needs an admitted additional caller or observed call-stack/order evidence before a universal compensation policy can be certified.

## Concrete change surface for a later Both implementation

These are derived implementation requirements based on the verified transitions, not new Vanilla APIs or an implementation performed here:

1. **Guard replacement before14550E0/1492B00.** Evaluate the selected old OID's contributions to both families before publishing its removal. If the policy cannot safely lose the other family's coverage/minimum, do not schedule the old removal merely because one family found its GUID overrepresented. A delayed or transactional replacement needs explicit geometry/limit/resource handling; the existing native sequence is not atomic.
2. **Keep typed phase ownership.** Correlate request intent, trigger/interested families, old OID/GUID, new virtual OID/GUID/session, processed-command identity, new world OID when present and the separate AI ledger effects. Do not use GUID alone, a mutable queue address or a failed factory pointer as the transaction key.
3. **Distinguish synchronous failure and asynchronous acknowledgement.** Record whether a virtual contribution was published, whether a world build event occurred, whether physical destruction was scheduled/observed and whether the corresponding processed record was consumed or timed out. Use the actual native match/identity contracts; do not replay the full add path on acknowledgement.
4. **Reconcile each ledger/contribution once.** Retire a failed new virtual OID through its normal accounting/removal path when appropriate, removing both family memberships. Reconcile only the intent's actual scheduled GUID reservation and owned AI debit/refund. Do not add a blanket resource credit for already-refunded planner failure or assume a planning-ledger credit restores the physical world.
5. **Treat old physical destruction as an independent irreversible phase.** Its queued command and later registry removal have their own side effects. Clearing a pending AI command or refunding a new build does not recreate the old object, its contents, damage, module relationships or previously emitted events. Source-side protection is preferable to speculative reconstruction.
6. **Reevaluate after the correct terminal boundary.** Clearing the21-iteration barrier is not successful completion. Before issuing another Both job, reconcile prior virtual membership, both family deficits and request provenance, including late add/remove events. One physical object remains one main OID/GUID/accounting transaction with two defense contributions.

Any host intervention must own the physical operations, exact build profile, copied typed values and concurrency/lifetime contract. These findings do not grant consumer modules raw pointers, private detours or a public rollback helper. The original source-gate versus compensation choice can now be assessed against concrete early-publication, destruction, acknowledgement and budget transitions.

## Evidence limits and later acceptance

The source and native packets retain exact original identities, chained unwind fragments, positive field widths/branches, complete selected renderings and separate discovery/opaque scopes. Static closure does not certify actual event timing, every indirect consumer, live save migration, unloaded callbacks, multiplayer or a supported hot-reload operation. No game/mod/host changes or original-body execution occurred.

Later acceptance must include: failed placement before virtual emission; early factory rejection; created object followed by factory/postlookup failure; matched and unmatched notifications; near-identical same-GUID locations; acknowledgement timeout; queued versus already-dispatched demolition; old AI credit versus new debit/refund; both-family membership and overlap after each path; late notifications after timeout; normal Both ship acquisition/fire against both target families; normal Flak and item controls; active override expiry; source loss in flight; save/reload and peers. These are implementation acceptance requirements, not results from this documentation task.
