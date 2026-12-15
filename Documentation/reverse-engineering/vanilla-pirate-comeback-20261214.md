# Pirate comeback: saved state, quest filtering and resettlement

This read-only audit adds native state/parameter relationships for report2. Comeback is not a single fleet counter: the Pirate component persists a return deadline, a separate timer field, runtime quest values, a Kontor handle and presence/message state. A matching quest-end callback can either resettle the island or schedule another comeback. The native participant filter also requires an active war treaty for the selected normal quest path. These facts give concrete investigation points for duplicate returns and neutrality; they do not prove every reported fleet symptom has this cause.

## Sources and scope

All new native semantics in this chapter are **Ubisoft-only**, SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version `21.35902.2.34203`. Addresses are RVAs. The [receipt](../reference/vanilla-pirate-comeback-20261214.json) records the current full image hash, five current Vanilla XML fingerprints, selected byte spans, vtable bytes and complete Binary Ninja output hashes. Capstone independently decoded2,326 instructions in15 selected spans; a no-unwind leaf was checked through its terminal RET and local branch targets. The full tick includes its later dispatch/clear extent, not only the first unwind fragment ending at `10A5539`.

The companion [price/MetaObject audit](vanilla-pirate-systems-20261214.md) independently closes component index1 as Diplomacy. The [quest-event audit](python-quest-unlock-events.md) supplies the existing OnEndQuest source/key join. User notes and the local ComebackFleet workaround are observation/compensation inputs; they are not original-code proof. [Public mod-source alternative](https://github.com/Serpens66/Anno-1800-Mods/tree/master/YouKnowWhatYouDo-Mods/P%20PirateComebackFleetFix%20%28Serp%29); local source hashes remain distinct from that moving branch.

Raw exports/scripts are local-only under `ModDrafts/Vanilla-Backlog-Research-20261214/out/`, including selected shared `pirates/` exports. No live game, save, native-code fixture, foreign DLL or multiplayer experiment was run. Initial requests with incorrectly concatenated VAs were rejected and excluded; later requests use numerical imagebase plus RVA. Two unavailable text queries are also excluded. No types/names were persisted into the native analysis or game image.

## Pirate component storage and lifecycle

The component's native name getter `10A33D0` returns `Pirate`; vtable `5144968` points at the methods below. Its RTTI is obfuscated, so no expanded class spelling is invented.

| Component-relative field | Native evidence | Meaning and limit |
| --- | --- | --- |
| `+8` | Used by owner/configuration and participant lookups | Owning game object; distinct from a MetaObject's component table. |
| `+10/+14` | Initialization and serializer/helper | Center coordinates for area of activity. Separate from fleet positions. |
| `+18/+1C` | Area growth helper; serializer | Current range and derived chase range. No claimed direct tower-danger equivalent. |
| BYTE `+20` | Serialized `UsesEntirePlayableArea` | Area-of-activity policy. |
| BYTE `+21` | Serialized `IsPresentInSession`, default1; writer `10A5E50` | Pirate presence state; not a count of owned ships. |
| `+28/+30` | Named `Kontor` handle codec and resolver `ADE000` | Full native object-handle storage, not merely an asset GUID. |
| vector `+38/+40/+48` | Serialized `ComebackQuestIDs`; DWORD append | Values copied from runtime quest object `+238`; not the configured quest asset GUIDs. |
| QWORD `+50` | Serialized `ComebackTimer`; selected initialization read/reset | Separate saved timer state. This pass does not close every writer or equate it with the absolute deadline. |
| signed QWORD `+58` | Serialized `ComebackAt`; writer `10A6CC0`, tick `10A5410` | Absolute deadline in the selected simulation-time domain; zero disables this due check. |
| DWORD `+60` | Serialized `RebuildMessageID`; selected cleanup callbacks | Retained message identity; not a quest ID or fleet counter. |

Serializer **`10A3EE0`**, at vtable `+98`, handles context modes7 and11 and returns outside those modes. Both its field sequence and named codecs include `ComebackTimer`, `ComebackAt`, `ComebackQuestIDs`, `Kontor`, `IsPresentInSession` and `RebuildMessageID`. Therefore “Vanilla never saves comeback IDs/timing at all” is contradicted by this native component path. Correct end-to-end restoration and active quest survival are separate questions.

Vtable `+28` points at `10A3510`, which resolves the Kontor/area and can clear timer `+50` before invoking the deadline writer. One selected condition is deadline zero with timer positive; another depends on the callback inspecting area Attackables. It also recovers the activity center when needed. The complete generic lifecycle caller ordering for this virtual slot, including every load/start variant, was not joined here. Treat it as a verified reinitialization method, not proof that a particular failing save executed that exact branch.

Destructor `10A3310/10A3380` destroys the owned quest-value vector and clears the Kontor handle. Registration method `10A37C0` installs the quest-end callback and removes selected old listeners; teardown/lifecycle ownership should be checked before using any native callback as a new SDK contract.

## Deadline writer and due processing

`10A6CC0(Pirate*)` resolves the owner's Pirate configuration through `20234E0`. The XML binder **`2322600`** maps `ComebackAfterKontorDestruction` to config QWORD `+70`. Current profile73 (Harlow) and76 (La Fortune) explicitly configure **9000000ms**, or150 simulation minutes. Their `RebuildAfterIslandWarTimer=1500000` is a different field and delay; it must not be substituted for the comeback delay.

If config `+70` is nonzero, the writer assigns:

    Pirate.ComebackAt = selected_simulation_time + config.ComebackAfterKontorDestruction

The time read chooses context signed64 `+518`, or global clock `+78 +100`, under the inspected context-type rules. The [clock audit](game-clock-integration.md#corporationtime-is-a-context-aware-next-boundary-query) closes this numerical domain. A zero configured delay **skips this assignment**, rather than unconditionally clearing a previous deadline or proving instant comeback. The writer also routes a true control byte through `10A6C10` and calls the presence writer with false. `10A6C10` creates a participant-keyed immediate/deferred native operation; it is not itself a direct timer store.

`10A5410` performs its activity/due work only when a packed owner identity plus the selected context/next-index value is divisible by `0x258` (**600**). It is an index schedule, not600 milliseconds and not proof every call advances the index. It then requires `ComebackAt >0` and `ComebackAt <= selected_simulation_time`.

When due, this method invokes the comeback quest launcher `10A55B0` immediately or routes it through the native role/deferred operation path. **It clears `ComebackAt` to zero afterward at `10A55A0`, without testing that a quest or fleet was successfully created.** Thus “deadline consumed”, “launch operation admitted”, “quest created” and “ships spawned” must be logged separately. This does not establish that the normal branch fails; a retained positive deadline is not a native retry guarantee.

## Launch list, participant filter and runtime IDs

`10A55B0` first submits its false control byte through `10A6C10`, then resets the quest-value vector's end to its begin. It resolves the configured Pirate data and selects a `ComebackQuests` row using `9B7820(...,0)` and a24-byte row stride. The complete selected progress accessor's writers are not re-derived here; the row selector must not be confused with the company-level pricing operand in the companion audit.

Current Harlow data pairs a spawn trigger (for example153266 at EarlyGame) with quest153262; La Fortune pairs153274 with153272. Other progression rows change the spawn trigger. These are configuration asset GUIDs. The launcher checks each asset's runtime type: the quest branch uses participant-filtered quest creation, while a distinct non-quest branch invokes a trigger/action route. A universal statement that every PossibleQuests entry follows the same participant callback would be wrong.

For the selected **quest branch**, the captured functor has vtable `5144388`; slot `+10` is **`10B4AE0(functor*, candidateParticipantWORD*)`**. It resolves the Pirate owner's participant, then that participant's MetaObject, reads its Diplomacy component at MetaObject `+10`, and calls `E30AA0` with the candidate participant. The [price audit](vanilla-pirate-systems-20261214.md) verifies that component-table join independently, including instruction `E25C45` and factory case1.

`E30AA0` returns the selected relation's payload or null. Predicate **`10CFE10(relation*, treatyWORD)`** walks24-byte records at relation `+18/+20`. The caller passes treaty **0**, which current `Treaty`, dataset345, defines as **War**. A matching record passes when expiry QWORD `+8` is zero or is greater than or equal to selected simulation time; absent relation/treaty rejects. The zero-expiry case means no expiry check in this predicate. These are participant relation and treaty-lifetime tests, not the current selected ship's pirate-flag appearance.

This closes a concrete war requirement in quest creation. It supports the reported neutrality problem as a specific audit lead, but does not yet prove the whole outcome “all neutral cases leave all comeback ships idle”: the separate spawn trigger, quest actions, actual candidate list and fleet AI handoff still intervene.

Created runtime quest pointers returned by that branch supply DWORD `quest+238`; the launcher appends these into `Pirate.ComebackQuestIDs`. The [existing event audit](python-quest-unlock-events.md#quest-start-and-resolution-where-the-integer-comes-from) independently distinguishes this value from authored identity at `quest+1E8`. A saved vector of these values is not proof that the corresponding quests restored successfully.

## Quest-end transition and resettlement

`10A37C0` registers **`10A6860(Pirate*, questValue32)`** against native registry key **`62BD6A0`**. This is the same OnEndQuest key used by Python `Anno6.GameEvents.onQuestResolved`; the event carries the runtime integer, not a result flag or participant. The event audit identifies its producer independently.

The callback searches the stored DWORD vector for the incoming value. On a match, it clears the **entire vector** by setting end equal to begin, resolves the runtime quest through `9C39B0`, and branches on quest DWORD `+1F0`:

- Resolved quest exists and that field equals **4**: call `10A5F00`, the resettle route.
- Resolved quest exists and the field differs from4: call `10A6CC0`, which can schedule another comeback deadline.
- Quest lookup fails: the vector is already clear, and this invocation does not call either of those transitions.

The state4 comparison is a native branch fact; this pass does not relabel the complete quest-state enum. The callback does not remove just one matching ID while retaining all others. Whether a modded multi-quest configuration needs independent completion tracking is a separate policy question.

This chain provides a bounded explanation to investigate after reload: **if** a tracked quest is ended on load with a resolvable non4 state, the native callback schedules a later comeback even though old ships may still exist. The callback does not inspect a comeback fleet's membership or delete all its ships before rearming. The missing causal link remains the actual load-abort producer and corresponding ship/quest state in a matched save; this audit did not reproduce that sequence.

Resettle route **`10A5F00`** invokes `10A5B50` and `10A5CE0(...,true)` in the Kontor's session/area context, emits the native `PirateResettledEvent` to copied subscribers with the owner's participant WORD, performs another participant-routed operation, and finally calls `10A5E50(...,true)`. That last method stores presence byte `+21` and forwards participant/presence state through the immediate/deferred path. The earlier helper `10A5CE0` calls `D3C6C0(areaWORD, byte)`; this pass does not expand all its building/AI side effects. An event or presence byte is not proof that every normal war-fleet member/counter was reconstructed.

## Remaining report2 and report3 frontiers

The local workaround's invincible harbour, neutral-owner fleet cleanup and forced-human-war policies compensate for multiple observations. They are not equivalent to changing only the native timer/quest chain. Preserve their trade-offs when considering a later correction.

The next targeted evidence is now precise: the lifecycle call reaching reinitialization; the quest-end state and runtime lookup during reload; current IDs before/after callback; actual spawn-trigger versus quest branch; relation filter outcome for each human; and subsequent AI ownership/command and normal war-fleet accounting. Ships for sale, normal fleet caps and approach danger-layer handling remain outside this bounded audit.

For report3, the [earlier Blake analysis](vanilla-pirate-bug-followup.md#blake-harbour-and-harlows-attack) already preserves a save with reachable attack waypoints and concurrent squad-flee/ship-attack states. None of the comeback findings proves its abandon/reacquire cause. These two pirate problems must remain distinct.
