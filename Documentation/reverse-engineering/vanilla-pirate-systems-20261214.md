# Pirate diplomacy: counterproposal price and the selected level

This documentation-only follow-up closes a substantial part of report4's price path. The current XML coefficients **are read** by the native counterproposal producer. The scaling operand is the counterparty's population-based corporation `MetaProfile/Level`, rather than a direct read of the requesting human's `ProgressLevel` stage. This identifies a concrete comparison target for the reported missing progression scaling; it does not prove that the pirate's level is constant in every runtime mode or that the two historical screenshots isolate this operand.

The earlier [pirate report audit](vanilla-pirate-bug-followup.md#ceasefire-price-and-diplomacy-lifecycle) retains its original source pins and screenshot/save limits. The new [machine receipt](../reference/vanilla-pirate-systems-20261214.json) records exact input hashes, twenty complete Binary Ninja Pseudo C exports, selected independent instruction witnesses, XML field joins and remaining boundaries. No consumer/host code, game file, save or native policy was changed.

## Identity and evidence limits

The installed Ubisoft executable was freshly hashed as `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, and the retained Steam reference as `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7`. **New native semantics and all RVAs in this chapter are Ubisoft-only.** Hashing Steam is not a claim that its price path or addresses were independently matched here. Current `assets.xml`, `templates.xml`, `properties-toolone.xml`, `properties.xml` and `datasets.xml` reproduce the five configured extraction fingerprints in the receipt. The extraction is not independently paired to a full storefront archive set.

Binary Ninja Free6.0.10905 supplied complete selected Pseudo C, checked against Capstone5.0.7/pefile2023.2.7 reads of the original PE bytes. The receipt pins22 reviewed function/fragment extents and5,794 linearly decoded instructions. An unwind extent is not necessarily a complete C++ function. Remaining undecoded bytes are recorded explicitly; jump-table bytes are not silently promoted to executable logic. Function signatures inferred as `zmm` parameters/returns are not accepted as the ABI when actual register/stack instructions disagree.

Raw requests, exports and ad-hoc scripts remain local under `ModDrafts/Vanilla-Backlog-Research-20261214/out/pirates/`. Source paths resolve through [local configuration](../setup.md). The structural caller census uses the hash-matched existing generation `ed41b766afbe5fc3cbdb`, not a newly rebuilt whole-game analysis. No native original-code execution, game observation, payment test, save restoration or multiplayer test was run in this pass.

## Price chain and actual inputs

| Native boundary | Verified operation | Important distinction |
| --- | --- | --- |
| `E258D0 ExecuteNegotiationSynched` | Uses negotiation WORDs `+0/+2` as the two participants, resolves the counterparty and its diplomacy component, obtains acceptance category and a signed32 deficit, then constructs/updates a counterproposal. | A storage getter is not the price calculator. Human-party branches and existing proposal rounds have separate paths. |
| `10CB900` | Returns the acceptance category and writes signed32 deficit through its second argument. It uses thresholds/modifiers from `10CBBF0`, a native adjustment and the relevant relationship record `+30`. | The price input is an already evaluated negotiation deficit, not the displayed reputation alone. |
| `E28750` | Initial partial-acceptance counterproposal helper: consumes existing currency clauses into a signed amount, calculates an increment using the deficit and gift conversion, and writes lower/upper amount outputs. | Not the full repeated-round algorithm or final debit. |
| `A711D0(participant16, giftSize16)` | Reads the chosen participant's Diplomacy gift row, a corporation Level and a power/rounding calculation. | GiftSize8 is counterproposal; its base is currency **per reputation point**, not the whole ceasefire price. |
| `A71380` | Rounds the positive currency scale upward through a fixed preferred-value ladder. | It is not ordinary nearest-integer rounding. |

For the newly created partial-counterproposal leg, `E258D0` calls `E28750` at `E2625C`. The negotiation object is RDX; R9D is the signed32 deficit produced at the `10CB900` call. Two stack pointer arguments receive the signed32 amount range. The R8 argument is the resolved counterparty metaobject used for its percentage configuration. The first RCX argument is passed onward to currency-clause handling; no useful scalar return from `E28750` is established.

At `E28805`, `E28750` reads negotiation WORD `+2` into BX. `E28875..E2887D` sets EDX to8, copies that participant to ECX and calls `A711D0`. It does not substitute negotiation WORD `+0` or the human player's highest population tier here. After calculation, the caller updates proposal DWORD `+4` with the smaller lower amount, DWORD `+8` with the larger upper amount, resets DWORD `+C` round state, advances the separate sequence ID, and follows the original notification/negotiation route. Existing-counterproposal acceptance instead takes an earlier branch with its own interpolation, minimum increase and round count. The initial formula below must not replace that later-round behavior in documentation or code.

## XML to live row: the coefficients are active

Dataset344 `DiplomacyGiftSize` explicitly names indices0–8. Indices0/1/2 mean receiveSmall/receiveOrdinary/receiveGenerous;6/7 are receivePayment/givePayment;8 is `counterProposal`, described as the money equivalent of a single reputation point of the difference from the agreement threshold.

The complete Diplomacy parser `21DCB20` copies base/default rows and iterates nine entries. Its selected fragment at `21DCDBE..21DCE43` constructs `record+180+8*index`, binds `BaseValue` as a DWORD and `IncreasePerLevel` as float32 at the next DWORD. The named entry is selected from the checked nine-entry name table. The reader `A711D0` uses exactly these two addresses after resolving native property `2D0` through `20238E0`.

| Field | Current pirate profiles73/76 | Native storage/reader |
| --- | --- | --- |
| `Diplomacy/GiftBalancing/counterProposal/BaseValue` |300 | signed32 `record+1C0`, because `180+8*8=1C0` |
| `.../IncreasePerLevel` |7 | float32 `record+1C4` |
| `Diplomacy/CounterProposal/CounterProposalIncreaseModifierPercentage` |1000 | signed32 `record+398`; outer parser uses base `+380`, inner binder `21D8580` uses `+18` |
| `140054 DiplomacyConfig/Basic/CounterProposalMinIncreasePercentage` |10 | signed32 global-config record `+18`, joined by parser `21DF1E0` |

Both complete pirate profile assets have no BaseAssetGUID ancestor. Their explicit GiftBalancing values replace the owning defaults. `properties-toolone.xml` supplies default counterProposal300? No: its selected default is **BaseValue1000 / IncreasePerLevel3**, which must not overwrite those explicit pirate300/7 values when reconstructing effective data. The main global asset140054 is `DiplomacyBalancing`; its default CeaseFire length is7200000 time units (two hours in the established native time convention). An offer duration and a gift conversion row are independent inputs.

## What Level actually refers to

The component and field joins are closed without inferring class layout from a matching displacement:

1. Metaobject initializer `E1A250` clears a17-qword component table starting at object `+8`. For each enabled index it calls factory `E1BAD0(index)`, stores the returned component at that index and sets component `+8` back to the metaobject owner.
2. Factory case0 allocates `0x238` bytes and calls `E4D5D0`. That constructor installs the profile vtable, initializes Level storage at `+58` to1 and the adjacent state separately. The matching serializer `E4DA70` binds `Level` at component `+58` with default1. The native property-name entry `E4D8C0` returns `MetaProfile`.
3. `E50840`, explicitly diagnosed as `CMetaPropertyProfile::SetLevel`, writes the new signed32 value at `+58` and emits the separately named `CorporationLevelUpEvent`. `E505A0 UpdateLevel` reads the current participant's population-related count through `99AEA0`, compares the next threshold from `E50F90`, and repeatedly invokes SetLevel while thresholds are met. The threshold helper reads level-balancing asset2002447 and applies its configured curve. Complete meanings/edge behavior of that curve are not rederived here.
4. `A711D0` resolves its participant to the metaobject, reads that object's **component0 at `+8`**, then reads signed32 Level at component `+58`. Thus the price's pointer bases refer to this actual population/company Level. The `ProgressLevel` stage used elsewhere is a different field/container; a matching English word does not merge them.

The normal gift creation route `E267A0` independently calls `A711D0(recipient,0)` before adding Money resource1010017 to its negotiation clause. The second action-building route `E2DA80` uses its recipient argument for gift indices0/1/2 and, in its added-money branch,8; it then reaches `E258D0`. The selected level behavior therefore belongs to a shared gift converter, rather than a pirate-only missing multiplier. A blanket change inside that converter could affect gifts and payment paths outside ceasefires. The indexed incoming census finds21 direct transfers; this is not exhaustive indirect-call coverage.

## Formula, units and rounding

Let `B` be the row's BaseValue, `p` its float32 IncreasePerLevel percentage and `L` the selected counterparty corporation Level. For ordinary finite positive inputs the helper performs the following single-precision calculation:

    rawGift = float32(B) * powf(float32(1 + p * 0.01), float32(L - 1))
    giftValue = preferredRoundUp(truncate_to_integer(rawGift))

With a missing profile component, the exponent is the checked float literal10 instead. Missing participant/asset/diplomacy resolution follows separate zero paths, some returning directly and some proceeding to the rounding tail. Do not treat all lookup failures as one zero-money policy. The power routine `43FABE0` is independently identified through its error helper `4408DB4`, whose diagnostic name is `powf`; neither its entire floating-point library nor every special NaN/overflow case is certified here.

`A71380` chooses a decade scale1,10,100,… so the input is at most100 times that scale. It then selects the first adequate preferred value from:

    11,12,13,14,15,16,17,18,20,22,24,26,28,30,33,36,40,45,50,55,60,70,80,90,100

and multiplies by the scale. Normal scaled inputs are rounded upward; even a zero argument reaching this routine returns11. The comparisons are unsigned64 in the checked instructions. Negative/nonfinite/out-of-range inputs and decade-loop overflow are not safe mod parameter ranges established by this audit. Actual float32 multiplication, truncation and the preferred ladder can hide small changes in a coefficient or Level.

For initial counterproposal `E28750`, let `D` be its signed32 deficit (the surrounding negotiation system uses thousandths for these reputation values), `P` the signed money extracted from existing currency clauses, `M` the counterparty's IncreaseModifierPercentage, `m` the global MinIncreasePercentage and `G` the returned GiftSize8 value. In the ordinary no-overflow range the observed operations are:

    k = max(m, trunc_toward_zero(D * M / 100000))
    percentIncrement = trunc_toward_zero(abs(P) * k / 100)
    pointIncrement = trunc_float32(float32(max(D,1000)) * float32(low32(G)) / 1000)
    increment = max(percentIncrement, pointIncrement)
    lower = P
    upper = P + increment

These are actual finite-width operations: integer products use32-bit instructions and can wrap; `abs(INT32_MIN)` is not made safe here, the selected G is narrowed to EAX in this caller, and float conversion has its native edge behavior. The lower output is updated in place by the currency-clause helper `E2B3A0 → 6BD84B0`, which adds/removes the Money resource contribution from clause types8/9 and removes those clauses. It is not a pure preview over an immutable negotiation. This explains why calling the price function out of context is unsafe and why a later intervention must preserve the original owner/sequence.

Starting with no money clause (`P=0`), the percentage-on-existing-money branch contributes zero. The initial upper amount then comes from the deficit-to-money conversion. That does not make reputation and military evaluation the only possible contributors: `D` already comes from the negotiation evaluation, while `G` has the selected Level-dependent conversion. Full `10CBBF0` was inspected to distinguish its weighted clause thresholds, adjustments and relationship reads, but every upstream military/economy/progression modifier is not closed by this chapter.

## What this establishes for report4

Confirmed: the original player-request/AI partial-counterproposal route reads the authored counterProposal coefficients, and its conversion scales with the **recipient's company Level**. There is no direct requesting-human ProgressLevel read in the selected initial amount producer or gift converter. Normal gifts use the same participant-dependent conversion. A statement that the XML `IncreasePerLevel` is simply ignored is therefore incorrect for this route.

Still open: whether the pirate's Level remains1 through the reported worlds; how ordinary second parties update their Level relative to the human; the complete UI request/action mapping for each ceasefire button; all modifiers feeding the deficit; pirate-initiated offer settings versus this initial counterproposal; and final accepted storage/payment/save/MP behavior. The historical screenshots compare different pirates, strength inputs and build/save states, so they cannot prove the price's response to a single changed Level or progress stage.

A useful later controlled comparison records initiator/counterparty, negotiation clause, `D`, recipient Level, gift-row `B/p`, rounded `G`, existing `P`, computed lower/upper and quoted/charged payment separately. Hold reputation and actual military inputs fixed while changing company Level and progress stage independently. That can distinguish an operand-selection defect from intended recipient scaling, rounding, a threshold change or a pirate-specific Level lifecycle. No price policy or hook design is selected by this documentation task.

Reports2/3 retain their separate [comeback and harbour/task frontiers](vanilla-pirate-bug-followup.md). This price closure does not resolve them. New comeback serialization and ResettleIsland exports were shared with the owning parallel investigation instead of duplicating its maintained chapter.
