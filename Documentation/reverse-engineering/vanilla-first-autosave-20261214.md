# First autosave: request, readiness and actual snapshot

This documentation-only audit follows report5 beyond the filename formatter. On the inspected ordinary fresh-world route, Vanilla **requests** an autosave before invoking MetaGameLoaded subscribers, but builds the save snapshot **after** their synchronous return. The immediate request also uses a different entry condition from the periodic interval check. These distinctions narrow the investigation; they do not prove which reported state is lost or that the first autosave is generally corrupt.

## Evidence and identities

The [compact receipt](../reference/vanilla-first-autosave-20261214.json) records freshly full-hashed Ubisoft `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535` and retained Steam `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7`, reviewed instruction spans, eighteen Binary Ninja outputs, local report-probe source hashes and the exact structural-index generation. All locations below are RVAs, Ubisoft first, Steam second where paired.

Binary Ninja Free6.0.10905 supplied complete selected Ubisoft functions and scheduler MLIL SSA. The 1,059-line submission function was read in two pages (1,000 +59), not treated as complete after its first truncated page. Capstone independently decoded 3,427 Ubisoft and1,749 Steam instructions in the selected ranges. New detailed readiness, periodic-timer and filename-parser findings below are Ubisoft-only unless paired explicitly. Paths resolve through [local configuration](../setup.md); raw requests, exports and scripts are local-only under `ModDrafts/Vanilla-Backlog-Research-20261214/out/`.

The [earlier publication audit](save-publication-audit.md) already established qualified queue/event ordering and reproduced counterexamples using isolated original code. This pass rechecks and extends the relevant native contracts statically. It does not rerun those fixtures, start the game, load a save or certify multiplayer. The older [issue register](vanilla-bug-research-register.md) retains the original report's uncertainty and private source identities.

## State and function map

| Boundary | Ubisoft / Steam | Inputs and state relevant here |
| --- | --- | --- |
| Finalize selected load/fresh setup | `A86FA0` / earlier paired audit | RCX meta loader. Stores retained selection at loader `+110/+118`, sets byte `+8`, derives byte `+9` from byte `+80 ==0`. |
| Ordinary scheduler | `A85A60/A89400` | RCX loader, DL invocation gate. Handles pending-load event, then examines queued request at loader `+130/+138`. |
| Autosave request helper | `A87830/A8B1D0` | RCX loader. Returns without replacing an already pending `+130` request; requires three resolved service owners. |
| Shared request creation | `A87E30` / target independently decoded from Steam caller | RCX loader, RDX owned name string, R8B policy byte. Autosave passes1; this is not a first-save success flag. |
| Request object factory | `AA3440` / not paired here | Returns retained pair: logical request pointer plus control owner. Zeroes request storage and initializes strings/arrays; snapshot-ready byte starts clear. |
| Snapshot admission predicate | `A8C090` / not paired here | Checks loader/world/session/UI state and separate guard helper; returns bool AL. Missing intermediate session records can be skipped. |
| Build and schedule snapshot | `A89E30/A8D7D0` | Retained request pair in RDX. Invokes `A8A060/A8DA00`; dispatch/compression follows its result. |
| Snapshot writer | `A8A060/A8DA00` | Mode11 serialization, session work/join, meta/global component data and final request snapshot-ready byte `+43`. |
| Compression/dispatch stage | `A8E2F0/A91C90` | Uses that retained request's buffers. Selected synchronous path sets request byte `+42`; async path delegates the request. |
| MetaGameLoaded event | `A8D790/A91130` | Copies native subscriber list and delivers Boolean from loader byte `+9` synchronously. |
| Final submission from scheduler | `A8A990` / earlier paired audit | Called when request `+42` is set. Output and callback results remain separate from snapshot preparation. |

Do not infer that every memory access at `+42` or `+43` in these functions belongs to the request. For example `A8A358` writes `+42` through a FileDB serializer base, while `A8A92D` writes the request's `+43` through the retained-pair base. The receipt includes context; matching displacement alone is not field ownership.

## Exact fresh-world order

Finalize writes loader `+8=1` at `A86FDE`, then `+9=(BYTE[loader+80]==0)` at `A86FE3..A86FED`. The latter is the marker used by the inspected fresh-world autosave branch. This is the actual predicate; a filename or the invocation of Finalize alone does not establish a successful fresh world. The earlier publication audit records a missing-dependency early return and other reasons why a later event need not prove full load success.

On scheduler DL nonzero and loader `+8` set, the session readiness query `722E10` must return false before this branch proceeds. The scheduler then clears `+8`. If `+9` is nonzero it calls the autosave request helper at **`A85B08/A894A8`**, then unconditionally invokes MetaGameLoaded at **`A85B10/A894B0`** within the accepted branch. Native subscribers run synchronously in that call.

After the event returns, the same scheduler continues to the pending-request block. Subject to its additional guards, it calls snapshot builder at **`A85C0B/A895AB`** when request byte `+43` is clear. Only afterward can it take the `+42` submission branch. The current request is re-read after callbacks; a callback can therefore affect the state subsequently inspected. No unconditional first-save capture before MetaGameLoaded is present on this route.

The sequence is consequently:

    load/session readiness
      -> enqueue autosave request if loader+9
      -> synchronous MetaGameLoaded subscribers
      -> additional snapshot-admission checks
      -> build the retained request's snapshot if not already built
      -> dispatch/compress and later submit

This does not say all initialization is finished by the event. A synchronous callback that directly mutates state differs from one that merely schedules a trigger, timer, command or job for later. The selected scheduler contains no explicit wait for arbitrary pending mod startup work or for a particular feature-unlock condition to become true. Neither that absence nor the observed order proves a defect in the serialization of such work.

## The immediate request differs from the periodic timer

The automatic interval path `A85830` first calls `A8C090`, selects a time interval from global configuration vector `+10E0/+10E8` using a setting's DWORD `+34`, converts the selected integer through a division by1000, and compares elapsed sampled time with the resulting positive value. It initializes/updates the saved last-time field at loader `+120` through `A8CE90`. Further context/state guards precede its call to the common helper `A87830`.

The fresh-world branch above instead calls `A87830` from the `+9` event branch. **Neither that branch nor the common helper reads the periodic interval vector.** Altering an interval is therefore not evidence that the first-request timing moved. This is a distinction between the inspected native paths, not a live claim about every UI setting or every game mode. The configuration's exact XML field-to-runtime binding and time-import implementation were not re-derived here; the interval layout remains a static consumer observation.

The common helper rejects an existing pending request at loader `+130` before naming anything. It also requires resolved owners from globals `62D09C0`, `62D0990` and `62D08B0`. It calls name builder `9D02E0` with R9D=0, submits the name to `A87E30` with R8B=1 and sets byte **request `+41=1`** if a request is then present (`A87905/A8B2A5`). This byte marks the autosave request here; it does not mean “first autosave” or “save committed”. Ordinary periodic requests use the same helper and assignment.

## Snapshot readiness is more specific than the loaded event

`A8C090` requires its service owner, a resolved global world/meta owner, loader `+8` clear and retained loader `+110` present. It rejects the context-owner byte `+89`, pending session work reported by `722E10`, and a resolved session context whose state DWORD `+20` equals5. Missing holder/descriptor/context links in its map iteration are skipped. A further native guard `8555C0` must return false for the selected participant WORD from another owner `+72`. Its complete semantic name was not established here.

The outer scheduler adds its own byte guards before calling this predicate. These checks show that snapshot admission is not identical to “MetaGameLoaded was invoked”. They also do not prove every session record exists or every startup task completed; the skipped-null cases and external guard retain their exact limits. State5's broader meaning must not be assigned from this branch alone.

The snapshot writer uses mode11, invokes the actual component serialization and joins its session jobs before setting request `+43` at `A8A92D/A8E2CD`. A later scheduler pass observing that byte does not rebuild that request from newly changed gameplay state. The [ordinary save-data audit](native-save-data.md#ordinary-request-identity) connects its buffers to the same retained request and archive submission. Byte `+43`, a successful submission return, callback delivery and durable disk publication remain different observations.

## Filename and metadata are not initialization evidence

The name builder `9D02E0` creates `Autosave `, asks the saved-file catalogue helper `9D0390` for an index and appends the next number. Empty/missing eligible catalogue results can produce the `-1 ->0` numbering case. Its optional limit branch can select an existing slot through `9D0790`; the common helper above passes limit0. The parser `9D4E10` separately checks prefix/suffix and returns an integer plus validity storage. No world-initialization marker is passed into this filename pipeline.

Thus `Autosave 0` is insufficient to identify the first snapshot of a newly initialized world, especially when comparing different save folders, existing catalogues or copied files. Likewise the saved `AutoSave` Boolean noted in the earlier register describes save metadata, not a proof of startup completion or a distinct codec for the first save. This pass does not infer a first-autosave-only serialization branch from either marker.

## The reported mod probe and the remaining causal test

The existing local report singles out `shared_WhichModPlayer` unlocks after first-autosave reload. The reviewed current mod is an input for interpreting that observation, not Vanilla evidence. Its assets use `ConditionPlayerCounter` on temporary test objects and `AutoRegisterTrigger`/`AutoSelfUnlock`. The spawn-test trigger first depends on a Kontor-pool counter (`700000`), then participant-presence subconditions before spawning owner-specific probes. Its source comments explicitly warn that identification conditions become usable after later gameplay conditions. These are multiple transitions, not an immediately established new-world invariant. [Public source alternative](https://github.com/Serpens66/Anno-1800-SharedMods-for-Modders-/tree/main/shared_WhichModPlayer); the receipt pins local bytes without asserting publication of those exact bytes.

The next causal comparison must identify **one missing state owner** and observe it at request creation, actual snapshot entry and restoration. For this probe, compare participant identity, test-object counter, trigger registration/completion, resulting unlock and their serialized fields. A never-executed startup action, a missing serialized pending action, a wrongly restored trigger and a correctly saved false unlock are different diagnoses. A later manual save from the same world is a useful control, with equal mod/data settings and the exact file identity recorded.

The present audit closes entry/order/flag contracts. It does not establish that the broad “never load the first autosave” report has one universal Vanilla cause, that a delay fixes it, or that skipping the first request is the appropriate correction. No implementation was changed.
