# AI construction resource accounting and failure retirement, 2026-12-16


Maintained evidence: [consolidated receipt](../reference/combat-construction-readiness-20261216.json), [validation](../reference/validation/combat-construction-readiness-20261216.json). The named raw subpacket receipt is retained locally under ignored task output and embedded with its digest in the portable consolidated receipt; no access to that local directory is required to read this contract. Read the [failure reconciliation contract](construction-failure-reconciliation-20261216.md).

Static original-PE evidence for Ubisoft SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base `140000000`. Addresses, offsets and native constants below are hexadecimal unless explicitly marked decimal. No game, original function body, save or multiplayer test was run. This packet describes existing Vanilla contracts and does not implement a fix.

## The three different resource layers

1. `1A245D0(island, ConstructionAI)` constructs the island wrapper: `*island = ConstructionAI`; `island+18` owns a **398-byte CAIBalanceIsland**, with vtable `5170238` and `balanceIsland+8 = island`. Its GUID-keyed resource tree at `+10` starts empty with a 28-byte sentinel. A real GUID node has DWORD GUID at `+1C` and FLOAT balance at `+20`. These are estimated/simulated AI goods, not automatically a live player product-storage account.
2. `1489B80` constructs `CConstructionAI`, whose `+40` owns a **580-byte CAIBalanceSession**, constructed by `146D120`, vtable `5170198`. `balanceSession+8 = ConstructionAI`. The WORD category / signed DWORD delta vector at `+548/+550/+558` starts empty. It is an integer Coins accumulator, not a FLOAT resource tree and not the runtime AI property from `D38900`. `D38900` instead constructs the runtime AI property and its separate job handler and notification collector.
3. `D3ADE0(runtimeAIproperty)` resolves participant AI state. Its `+98` points to the participant budget object. The budget's sorted vector at `+30` contains **1C-byte account rows**, with WORD category at `+0` and a signed DWORD account at `+C`. `18E8F70` returns a full row or end; `18E9010` returns an existing/new row **plus 4**, a material difference for interpreting its consumers. `145E310` reads full row `+C` for Coins admission.

The asset identity is independently checked in the configured current unpacked `assets.xml`: `F6961` = **1010017 decimal**, `Standard/Name=Money`, `ID=ProductMoney`, English text `Coins`. **Influence is a different product, 1010190 decimal.** None of the special `F6961` branches should be described as Influence accounting. Source hashes and selected asset evidence are in `sources.json`.

## Exact debit, credit and borrowing primitive

`145E870(balanceIsland, costVector, WORD category, signed DWORD multiplier, stack BYTE borrowFlag)` is the common primitive. Ignore invented extra SIMD arguments from Pseudo C: the original instructions establish the scalar inputs used here. The cost vector stores 8-byte GUID32/signed amount32 rows, with 20 inline rows and count at `+A0`.

For every row it computes `delta = float32(int32(multiplier * amount))` and flips the FLOAT sign bit. The IMUL is 32-bit before conversion. Ordinary positive costs therefore debit for multiplier `+1` and credit for multiplier `FFFFFFFF` (`-1`). FLOAT rounding, signed multiplication overflow, and for Coins subsequent truncation matter; this is not unlimited integer precision. The ordinary material branch adds the FLOAT delta directly to the GUID tree node, creating a zero entry when absent.

An `E19160(ConstructionAI+E0, 2)` policy check governs a negative-result correction: the correction uses **min(previousBalance, 0)**, not `max(newBalance,0)`. With the stack borrow flag set and a still-negative result, it visits other islands from `*(ConstructionAI+50)+A8` (inline capacity A), skips the current island and transfers up to the deficit from positive donor balances. It updates **both** donor and recipient FLOAT nodes. A later credit with borrow flag zero credits the recipient; it does not remember or reimburse the original donors. Even when total goods cancel, per-island distribution is not an inverse transaction.

For `F6961`, the same primitive finds/creates the category row through generic sorted helper `149ABB0(balanceSession+548,&category)`. The decisive original bytes are `145E955: CVTTSS2SI ECX,XMM6` and `145E959: ADD DWORD PTR [RAX],ECX`. **Pseudo C's `*result += zmm6` must not be interpreted as FLOAT storage.** This branch does not execute the material clamp/borrowing loop. The helper is generic: other ToolOne callers use its DWORD payload as an index, so its function name alone does not establish a money API.

## Admission reservations, pending debits, and old replacement credits

`145E310` admits a request using its costs from `1463F80(request,ConstructionAI)`. For ordinary GUIDs it reads the island's FLOAT tree. For Coins it reads the participant's signed category account. Its optional aggregate argument subtracts already reserved amounts: per-area material reservation vectors and the separate Coins/category vector at `aggregate+3C8`. Successful admission records reservations via `1464C90`. This aggregate reservation is separate from changing `balanceIsland+10` or `balanceSession+548`.

Only request kind 1 can admit against totals from other islands when local material is insufficient. Kind 1 also sets the actual debit's borrow flag in `147C0C0`. Coins use their category account, without island borrowing. The preliminary capacity/requirement check uses cached FLOAT `+11C` for kind 0, or regional-feature `+B4` for kind 1, plus the WORD category from `14641B0`; near-zero/category-zero bypass is explicit. Do not equate this FLOAT requirement with the signed product rows.

`147C0C0` (`CAIConstructionQueue::TrySetRequestAsPending`) creates/initializes the selected pending job and then calls `145E870(...,1463F80(request,root),category,+1,kind==1)`. It is one physical-request debit. Its existing-pending check through `1A28A40` serializes the planner; it is not a per-GUID refund journal.

`145EB80(balanceIsland,GUID,multiplier,alternateCostFlag)` is the separate virtual-command cost path. It gets cached WORD category `+118` and normally uses cached costs `+8`. If the flag is true and cached `+174` is nonzero, it attempts the ConstructionAI's other GUID-keyed cost map at `+90/+A0/+B8`; a found node supplies costs at `+18`, otherwise it falls back to `+8`. It passes borrow flag zero to `145E870`.

`1492B00` performs resource changes only in its **request+180 bit 1** branch after matching the relevant island and excluding virtual kinds D and 3. Opcode 1 calls `145EB80(oldGUID,-1,1)`; opcode 0 calls `145EB80(newGUID,+1,1)`; other nonzero opcodes take cached `+8` with multiplier `+1`. These flag-gated changes are not interchangeable with the pending debit. `1897860` clears the low two flag bits and sets bit 1 from its last BYTE argument. In the normal successful `1BB8FD0` ADD producer this argument is explicitly **zero**, so that ADD does not charge the same building again. Producers with a nonzero argument, including independently created dependants, require their own flag/GUID audit; there is no blanket 'all virtual ADDs are free' rule.

## Failure matrix and current-cache refund amounts

`1A52C30` (`CAILayoutPlanner::GameSyncAfterAIThreadRun`) first captures job state BYTE `+10` and uses the job's virtual validity method `+20` to decide whether to retain a job pointer/GUID for the later accounting block. It then applies the existing state machine:

| Captured state | Pending handling | Common resource credit here |
| --- | --- | --- |
| 2 | Calls reset virtual `+48(job,0)`, clears planner pending pointer | **None**, even if an earlier physical-build attempt produced no object/notification |
| 3 | Clears pending only under existing policy B | None in this state arm |
| 4 or 5 | Calls reset `+48(job,0)`, marks failure, clears pending | Calls `145E870(...,-1,borrowFlag=0)` only if the retained job pointer is valid and virtual kind `+18` is not B |
| Other | Clears pending | No failure credit in this block |

The failure block preserves the GUID before reset but **does not preserve the original debit vector**. After reset it calls `18C3330(1450130(root),savedGUID)` again for category `+118` and costs **current cached `+8`**, then credits. It does not use a frozen `1463F80` cost snapshot, the alternate cost map, donor journal or the physical object's actual paid materials. Equality with the initial debit is conditional on the same relevant cost definitions/routes; live cost/profile changes are not proven safe by this code. A mod must not refund an expected old debit merely because a factory returned null or no `OnCreate` arrived.

The reset/dependency/notification sequence must be joined with the independent children packet and the existing failure/replacement chapters. Actual-object REMOVE uses a different recursive flag from planned virtual removal; an unspawned dependent can remain virtual after its real parent disappears. Its retained virtual cost, an explicit flag-gated REMOVE credit, and the parent's new-request failure credit are separate effects.

## Coins transfer, accumulator clearing and persistence

`146D7E0`, identified by the embedded name `CAIBalanceSession::EconomyTick`, totals accumulator DWORD payloads with integer ADD for debug `AI Money Delta`. It does **not** reload the category accounts from a real player Coins bank or clear `+548` merely because an economy tick occurs.

`148AD50` (`CConstructionAI::GameSyncTick`) packages the current balance snapshot (`balanceSession+1D0+selectedIndex*1E8`, where selectedIndex is the field at `balanceSession+540`) and a deep copy of `balanceSession+548` through `10ABD30`. The payload includes participant WORD and session/region key. It sends through direct `14D4DF0` or deferred wrapper `14D4F70`, **then sets `balanceSession+550 = +548`**, consuming the accumulator rows while retaining allocated storage. The deferred wrapper copies the vectors into an 80-byte command (vtable `516FB38`); its `+8` executor `14D6870` calls the same `14D4DF0(command+18)`.

`14D4DF0` resolves the same participant state used for admission, obtains budget `state+98`, and updates the relevant snapshot. For each category delta it gets `row+4` from `18E9010(budget+30,key)`, adds the signed DWORD at returned-pointer `+8` (= full account row `+C`), and clamps the result to **[-1FFFFFFF,+1FFFFFFF]**. It then calls `18AD5D0`, which recomputes budget share/maintenance allocations; this is not an inverse refund of omitted build costs. The original signed-add width and post-add clamp must be preserved; do not model an arbitrary-precision addition followed by clamping.

The sender clears its accumulator after the send route regardless of `14D4DF0`'s participant/registry/state rejection gates. Thus 'cleared accumulator' proves it was handed off, not that every invalid-participant case committed a budget update. Direct and deferred command paths are established; queue acceptance, peers and save/load execution were not tested.

`146DF30` archives the pending `+548` vector (direction-specific `14BD530`/`14BCFD0`). `148ABB0`'s broad ConstructionAI reset explicitly clears that accumulator and broader planner/virtual state. Neither is a per-null-build refund API. Once a debit is transferred, the category account contains the signed change; the investigated normal sync does not reconstruct it from player Coins or a successful-object census. A qualifying 4/5 credit can cancel it through a later transfer; an uncredited state-2 failure remains charged in this accounting chain.

## Material import, production tick, and available-goods projection

`1460130(balanceIsland,elapsed)` integrates the island production/rate lists into the same FLOAT tree. It converts elapsed*1000 to integer, bounds it to 0..1D4C0 and scales back to seconds. For each rate it adds rate*time. Above the per-GUID capacity from `145B640` it uses `max(previous,capacity)`; on a newly negative downward change it uses `min(previous,0)`. `145B640` resolves a per-GUID capacity from the map at `+318/+320/+330/+348`, falling back to default DWORD `+310`. This normal production can refill goods over time; that is not recognition or reversal of an earlier failed construction.

The function tail-calls `145ECD0`, identified by embedded source/name `AIBalanceIsland.cpp` / `CAIBalanceIsland::SyncAreaEconomy`. The method locates the live area component through the area lookup and `area+178`, with its existing context and virtual-availability gates. Its exact synchronization is **delta import followed by availability projection**, not a fresh assignment of simulated balances from physical stock:

1. Iterate the component's list at `+1C8` (sentinel pointer `+1D0`); each node's `+10` contains GUID32/signed deltaDWORD. Convert the delta with CVTDQ2PS and **add** it to the AI FLOAT tree. Clear that pending-delta list with `23E550` afterwards.
2. Resolve the component's storage map through its embedded provider at `+18` virtual `+18`. Zero each map node's `+20`.
3. Iterate AI FLOAT resource balances. `145EFF7` uses **CVTTSS2SI** (truncate toward zero) on the FLOAT. For a matching storage node write `node+20 = max(0,min(signed node+1C,truncated AI balance))`. This does **not** write underlying node `+1C`, and it must not be described as direct deletion/refund of the player's physical stock. The `Available Goods Sum` diagnostic sums AI FLOATs, not an independent actual-stock restoration pass.

`1460090` is an additional per-GUID FLOAT adjustment using the same tree and optional capacity/negative correction controls. `145B270` archives the resource tree at `+10` with direction-specific `14B6520`/`14B5BD0`; it separately archives `EstimatedConstructionGoods`, `ConstructionMaterialUnlocks`, `AreaNeedUnlocks` and `Balance`. These persisted layers are not synonyms.

Consequently, a debit omitted from the 4/5 refund route survives in the AI FLOAT balance and can restrict the area's projected available goods until explicit credits, pending deltas, production, broad reset or an archive restore changes it. This packet proves the listed consumers/producers and the absence of a refresh-to-node1C in these normal sync functions. It does not prove all possible pending-delta producers or all world storage/Coins APIs, nor that physical storage node1C loses the same amount. Future fixes should trace their actual physical build-cost route separately before adding any player-stock refund.

## Evidence and implementation limits

`refunds-receipt.json` records complete single-page Binary Ninja exports, full original unwind owners with chained fragments, bounded original leaf CFG, byte identities, source hashes and excluded exploratory output. Original widths take precedence over Pseudo C variable types and argument artifacts. The incomplete generic `1FE8000` exploration and unsupported guessed entries are expressly excluded. The bounded `548` displacement/immediate census covers `1450000..149B000`; same offsets outside the established owner paths are not aliases.

No native hook, Both counter update, synthetic refund, mod change, publication or runtime acceptance is supplied. For extending Both evaluation, deduplicate physical cost changes by the actual command/job and GUID; category evaluation multiplicity is not evidence that materials/Coins should be debited, refunded or removed twice.
