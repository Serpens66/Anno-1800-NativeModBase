# Projectile obstruction: target selection, retention and attack movement

This documentation-only audit addresses the alternative to changing projectile terrain traversal: whether an attacker can avoid choosing or retaining an unreachable target. It extends the [combat audit](nativefixes-combat-audit-20261214.md) beyond the existing primary-getter veto. It establishes several selection, invalidation and movement edges; it does not prove a safe replacement policy or that an apparently sufficient projectile arc actually clears terrain.

## Evidence and scope

New semantics are static and **Ubisoft-only**, SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version `21.35902.2.34203`. Addresses are RVAs, preferred base `140000000`. The [receipt](../reference/projectile-target-selection-20261215.json) records fresh original-image hashes, Capstone byte windows, selected complete Binary Ninja Pseudo C and paged evidence, with limitations. Raw work is local-only under `ModDrafts/Projectile-Terrain-20261215/out/targets`. No game/save reproduction, original-code execution, mod edit or Steam equivalence test was performed.

The engine stages below must remain separate: order admission, stored target assignment, retained-target validity, candidate search/ranking, movement toward a firing position, FireTick LOS, actual projectile trajectory and collision. A visibility failure is not itself proof of a physically impossible projectile arc, and a movement reachability check is not a projectile test.

## Target state and admission

`D28750(queue, targetHandle)` is the ordered-target setter already identified in the [earlier audit](vanilla-combat-bug-followup.md). Fresh full-body evidence confirms that it resolves the source Attacker (`13C`), checks a resolved target for the selected deletion/session/Attackable-blocking conditions, and requires Walking (`16F`) on at least one of the source/target pair. Accepted assignments write the queue's handle at `+40` through `D38630` and call **`CF58B0`**, whose diagnostic name is `CPropertyAttacker::SetPrimaryAttackTarget_Internal`.

No direct `HasLOS`, ballistic-arc or terrain-height query occurs in this setter body. It also has no direct `CanAttack` type-mask call. An empty/unresolved handle uses its update/clear route. This is native per-object admission; it does not characterize every player's UI predicate or fleet distributor. Both sides lacking Walking are rejected on the inspected resolved-target branch, so “this accepts every building-to-building target” would exceed the evidence.

`CF58B0` compares the packed old/new identity before updating state and auxiliary tracking/message work. `CF6E80` subsequently resolves that packed primary from Attacker `+18/+1C/+1E`. A getter-only null return still does not call either setter or clear the CommandQueue handle.

## Retention and concrete invalidation

Attack behaviour entry **`D302C0`**, diagnosed `CPropertyCommandQueue::ExecuteAttackBehaviour`, obtains Walking, Attacker and Attackable and invokes **`D298D0(queue, attacker, walking, resolvedQueueTarget)`** at `D307C4`. The smaller method is useful for distinguishing actual target release from inability to shoot.

`D298D0` checks the resolved queue target against the Attacker's packed primary identity. A mismatch enters an empty-target setter route. On its other selected path, it resolves the existing primary and checks:

- required owner/Attacker pointers and target presence;
- target state low bit and selected session identity bits;
- target Attackable existence;
- `CanAttack(source,target,5)`;
- the separate range/reachability result from `D29C30`.

The invalidation paths construct an empty handle and call **`D28750`**, resetting queue fields `+A4/+AC` on the selected routes. That is a real canonical clear, unlike a filtered getter return. Different invalidation reasons can also set BYTE `queue+B4=1` and call `D29DD0`; the latter creates a position/session/participant-bearing operation with immediate/deferred dispatch. Its full recipient behavior is not named here.

**ABI correction for the decompiler.** Binary Ninja displays a fifth byte parameter at stack `+21` for `D298D0`. Original instructions show that this later byte is part of an **output word from `D29C30`**, not a proved incoming option. Five pushes establish RBP=`entryRSP-28`. The caller passes output address RBP`+48` (`entryRSP+20`) at `D29B46`; after the nested call it reads low byte at `D29B52` and later high byte at `D29BF0` (RBP`+49`). The observed result combinations are:

| `D29C30` result WORD | Selected consequence in retention |
|---|---|
| `0000` | No clear requested by this check |
| `0001` | Clear requested |
| `0101` | Clear plus the additional B4/operation route |

`D29C30(queue,out,attacker,walking,target)` uses queue state bytes `+39/+29/+B1` to decide whether to enforce its distance gate. It selects a reference point from Walking helper `DDC630`, or the source position if Walking is absent; compares squared XY distance against **`CF6FC0(attacker)` squared**; then invokes `D296D0(source,target)` when admitted. Missing/null state has distinct outputs. The two bytes must not be collapsed into one arbitrary bool option.

Neither `D298D0` nor `D29C30` contains a direct HasLOS call. A retained in-range target can pass these checks even if a later firing query rejects it. This is a bounded function claim; the called reachability helpers below have their own contracts.

## Walking compatibility is not projectile clearance

**`D296D0(source,target)`** obtains each object's Walking component. If present, it resolves a value through **`DDA410`**; otherwise its selected value remains zero (or8 in the separate missing-required-lookup case). If the two values are equal, it returns true immediately. Only unequal values take the manager/path-related route, which can call `1BDDFA0` or `8CCB50`, with distance checks using source attack range `CF7230`.

Fresh instructions in `DDA410` establish its actual result contract: resolve the Walking configuration through `200D7E0`, read **signed WORD config`+30`**, index table **`5496B10`**, return a zero-extended **BYTE**. It is not a demonstrated boolean ray/path result. The selected no-asset branch in the original code is unsafe-looking and has no live witness here; it does not justify replacing the game's data contract with an invented valid range.

Thus equal Walking-derived values can admit retention **without invoking the later path helpers**. Whether two particular ships map to the same value still requires their actual data. This does not certify water navigation, firing-position availability or an arc over an island. The exact table enum mapping and every path-helper decision remain open.

This also refines earlier shorthand around the HasLOS Walking shortcut: the helper `DDA410` returns a table byte, and a caller treating nonzero as success is a caller-specific test. Do not globally rename it `CanReach` or interpret its AL as a terrain ray test.

## Automatic candidate choice and persistence preference

**`D29F40`** has native diagnostics `FindNewAttackTargetBasedOnStance`. It first attempts a recent attacker from source Attackable through `CEC550(...,2710)`, checks squared source/target distance against `CF7230` squared, then checks `CanAttack(...,3)`. Successful selection returns that object. The raw argument `2710` is recorded without assigning an unverified time unit.

Otherwise it computes a search range through `D27F00`, calls **`CF7B40`** (`FindPotentialAttackablesInRange`), then ranks the resulting container through **`CF6B80`**. The caller at `D2A157` supplies a stack byte derived from `queue+29==0`, enabling an extra candidate-distance gate on that selected ranker path.

`CF6B80` iterates object pointers from the candidate container at `+40`, computes squared source/candidate XY distance, and applies preference rules including existing Attacker primary identity, a CommandQueue-associated identity, candidate Attacker presence and distance. In particular it can immediately return a candidate matching the existing packed primary identity after the selected range gate. It has **no direct HasLOS or CanAttack call**. Its input collection is already filtered elsewhere; the ranking result alone must not be called a complete attack-permission decision.

**Enumeration evidence limit.** `CF7B40`'s current Binary Ninja output reports `truncated:false` but also Guided Analysis and bogus/out-of-module switch targets. It is **excluded as a full semantic decompilation witness**. Original bytes establish property/spatial-query construction and its call to the query evaluator; they do not justify inventing the whole hidden predicate chain from that broken Pseudo C. In particular, “all automatic candidate enumeration is entirely LOS-free” is not established by this audit. Its jump-table bytes and code boundary are separated in the receipt. This is why a candidate-side eligibility veto cannot yet be chosen solely from the ranker's lack of LOS.

## Attack behaviour already uses LOS for movement

The large `D302C0` body has additional checks beyond retained-target validity and candidate search. Its later movement analysis obtains the **target's Attackable**, then makes two original HasLOS calls:

| Site | Receiver / position / object |
|---|---|
| `D31577` | target Attackable; source current XY; source object in R9 |
| `D3159B` | same receiver; a selected computed position; source object in R9 |

Each call is conditional on different local state. Their boolean results feed subsequent movement/turn/admission logic, along with range, stance, attack-state, orientation and other computed fields. The selected false-visibility branches can request movement; later native diagnostics include `Atck: move` / `Atck: turn`, and movement dispatch reaches **`DD7B80`**. This is not a missing-LOS-everywhere design: the command layer can use LOS to search for a position rather than immediately abandon the target.

The movement branch has an explicit no-Walking return. A static owner without Walking therefore cannot use that branch to solve the obstruction by moving. The selected no-Walking return does not itself call `D28750` or prove that another target is selected. This concrete distinction is more useful than treating all ships and buildings as one policy. Buildings often lack Walking, but actual component/data resolution remains necessary before applying that label to an arbitrary object.

Other `D302C0` branches clear/reassign targets or leave active/passive attack states; they depend on current queue state and movement results. Selected candidate search is scheduled by an object/index modulo condition as well as local flags, while some immediate-invalidity routes can request a search sooner. Consequently repeated null getter returns or false LOS results are not a guarantee of immediate reselection. The exact queue-state enum names, every movement failure/retry path, and complete behavior under explicit player attack, patrol, stance and AI fleet orders remain unclosed.

## Implication for the requested investigation

There are now concrete alternate boundaries to inspect after the projectile audit: the candidate filter before ranking; `D298D0/D29C30` canonical invalidation; `D302C0`'s current/prospective-position LOS and its movement outcome; and static owners that cannot move. A future target correction would need to distinguish a temporarily unavailable firing position from persistent obstruction, preserve explicit orders and movement, and ensure the rejected target cannot be immediately preferred again. The existing getter veto owns none of those state transitions.

These are investigation boundaries, not a proposed patch. The primary question remains whether Vanilla rejects a feasible projectile arc at a visibility gate or loses the actual projectile to terrain/collision later. Until those contracts and the reported geometry are correlated, clearing targets could hide a projectile bug while changing valid siege behaviour.
