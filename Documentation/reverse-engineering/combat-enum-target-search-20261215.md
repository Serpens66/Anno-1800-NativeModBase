# Additional combat types: candidate search and Both routing

Read with the [functional routing contract](combat-enum-functional-routing-20261215.md) and the [earlier storage/vocabulary specification](combat-enum-extension-20261215.md). The [machine receipt](../reference/combat-enum-functional-routing-20261215.json) pins this maintained chapter and its exact original-code/source packet. This additive chapter preserves the earlier dated dossiers and does not implement a mod.

Status: exact-original Ubisoft static native findings, 2026-12-15. Anno1800.exe21.35902.2.34203 SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred image base140000000. Addresses and offsets are hexadecimal; stated counts are decimal. Fresh read-only Binary Ninja view25 and independent original Capstone decoding support this packet. No game/original native body, changed enum, save, multiplayer or mod code was executed. Old chapters/receipts are unchanged.

## The positive automatic-search entry and its callers

CF7B40 takes runtime Attacker in RCX, caller-owned output aggregate in RDX and a FLOAT radius in XMM2. It returns the supplied output pointer in RAX. The radius is horizontal search geometry, not an AttackType or an extra enum count. Original callsites:

| Caller | Site | Radius origin and use |
| --- | --- | --- |
|CF5FE0, FireTick|CF652A|CF7230 result moved from XMM0 to XMM2. CF7230 resolves the asset Attacker and component34E upgrades, then20677C0 computes from base FLOAT+20 (AttackRange).|
|D29F40, FindNewAttackTargetBasedOnStance|D2A151|D27F00 result. It selects CF6FC0 when queue+29 is not1 and the source has Walking16F; otherwise CF7230. Its absent-source path yields negative1. CF6FC0 reaches20679A0, a different configured range. The candidate batch is ranked by CF6B80 atD2A165.|
|CF8510, projectile launch/multiple candidate route|CF8B04|Twice the caller's XMM9 value; the original instruction ADDSS doubles it before CF7B40. Do not equate this caller-supplied value with the first caller's effective AttackRange without the separate launch context.|

A whole403,466,752-byte EXEC E8/E9 census covers CF7B40, CF7030, CF6B80 and CAF530:7 transfers total, all independently on decoded pdata instruction boundaries, with no outside-pdata raw candidate for those exact targets. The index confirms three direct CF7B40 callers. This is a finite direct frontier, not an indirect whole-program absence proof.

CF7B40 immediately requires source runtime CommandQueue141. Missing queue, query-factory failure and its specific incompatible-blindness branch return an empty output through2B2BD0. It constructs a fresh local query through CAEB10; it does not persist a new family enum in that query.

## Independent predicates, in actual producer order

The property factory CB0D30 produces the descriptor manager. CF7B40 constructs a dynamic vector of descriptor pointers, not a fixed array indexed by AttackType. CB2900 joins these descriptors through intrusive next links at+10 and installs composite vtable5117A60; mode WORD0 is stored in composite+20. CB3300 virtual+8 evaluates that mode as AND, whereas mode1 is OR. The vector length and linked-list extent are dynamic. CC23C0 allocates/reuses0x30-byte composite slots; additional enum names do not grow those slots.

| Predicate | Original construction | Meaning independently established |
| --- | --- | --- |
|Required candidate Attackable|CF7CC3..CF7CCE -> CB19D0(selector13B,flag0)|Require asset property13B.|
|Existing family restriction|CF7CEA CF7030, compares AX4/1, thenCF7D03..CF7D0B -> CB19D0(selector13D,flag)|Type1 or4 passes flag0, all other types flag1.|
|Permission/diplomacy descriptor|CF7DF0 -> CB14D0(source-object record,mode)|Factory stores source identity and mode in vtable510F560 descriptor. Its virtual+8=CAFD40 resolves the source and calls13B14C0(source,candidate,mode); missing source/candidate rejects.|
|Mobility/visibility restrictions|CF7E5A / CF7F0C / CF7F58 -> CB19D0|Additional Walking16F require/exclude and Attacker13C requirements, described below.|

CB19D0 creates a descriptor with vtable5117BE0, selector DWORD+20 and flag BYTE+8. Its virtual+8=CB34A0 calls1FE7F30 on the candidate's asset pointer+18 and returns `flag != hasAssetProperty(selector)`. Therefore flag0 requires the property and flag1 excludes it. The null-candidate shortcut in that descriptor does not admit a null result: CAF250 independently rejects null.

Selector13D is **Bombarder**, not an enum name or the AttackableType Airship ordinal. Root's independent complete source join establishes which current templates/assets carry it. Native membership remains independent of target AttackableType; a new target category on an existing Bombarder asset still matches this predicate. Old source type2 (BombardierAirship) takes the flag1/no-Bombarder candidate family, despite its own Bombarder source component. The classification is about candidates, not a direct test of the source's physical altitude or source property presence.

The permission descriptor's mode is not hardcoded to automatic1: original CF7D50 compares **CommandQueue BYTE+39 with3**, and CF7D55 SETNE forms its mode. Equal3 produces0, otherwise1. CB14D0 stores the integer at descriptor+30, and CAFD40 forwards that value to13B14C0. Both candidate family and the selected CanAttackTable column must therefore be supplied correctly; changing a mask alone does not bypass family rejection, and removing family rejection alone does not supply permission.

## Runtime blindness and Walking are a separate filter axis

Runtime Attacker DWORD+40 is passed under archive field IsBlinded in the complete CF4DA0 route. Constructor CF4580 clears this DWORD. CF7B40 derives three independent bits from it; they are not AttackType bits and do not grow with the vocabulary. Let B0/B1/B2 be its bits0/1/2 and HasWalking indicate the source runtime Walking16F.

| Condition | Actual construction/result |
| --- | --- |
|ForceWalking = B0 OR !HasWalking|Adds require-Walking descriptor16F flag0.|
|ForceWalking AND B1|Returns empty before building the query predicates; requiring/excluding Walking simultaneously would be incompatible.|
|B1 when not ForceWalking|Adds exclude-Walking descriptor16F flag1.|
|B2|Adds require-Attacker descriptor13C flag0.|

These are exact behavioral meanings of the selected bits; the packet does not invent broader friendly names for the blindness enum. A stationary source without Walking thus requires a moving/Walking candidate even when its masks permit a target category. `Both` below concerns Bombarder membership only; it must not silently disable this independent native restriction or promise stationary-building targets merely from a CanAttack bit.

## Search geometry and object buckets are not air/ground enum domains

CAEB10 initializes the query, its geometry tag and owned header fields. Its input here is one WORD0, written at CF7C22, with begin/end pointers around exactly that word. It sets bit0 in query DWORD+50 after a separate position<7 guard. Candidate object kind is read from the object's WORD+E; the seven-value object-kind mask is independent of AttackType/AttackableType and must not grow to11/10.

CF7B40 takes source owner FLOAT+40 and FLOAT+48 as the center and the caller's radius as the third scalar. It normalizes the query's shape tag at+28 to2. CF8448 is an independently read five-DWORD dispatch table whose entries all point to CF7C94; the explicit tag2 path reaches CF7CAF. The apparent bogus switch destinations in Guided Pseudo C are not native targets.

The completed query executes through CAEDE0. CAF530 sees a nonzero shape tag and immediately reaches the current session's spatial manager at TLS15A8 ->session+E8 through7B5480. This shaped-query path does not choose a different participant GUID list for ground versus air source types. Other CAF530 paths with shape0 do have participant/global GUID filtering, but are not the path selected by CF7B40's constructed circle.

7B5480 iterates the independent object-kind dimension with0xB8-byte per-kind spatial structures, applies the query's kind mask and geometry, and appends admitted candidates through its callback. The selected candidate test CAF250 first checks exclusions and its descriptor composite, rejects null, temporarily selects the candidate's session context, then dispatches geometry by shape tag. Original table CAF420 contains seven actual case RVAs; tag2 selects CAF367, loads function pointer5117B98 and calls the outside-pdata leaf **CB3900**.

CB3900 is exactly thirteen decoded instructions through RET CB3932. With the candidate stored in callback+8 and geometry RDX, it computes `(center0-candidateFLOAT40)^2 + (center1-candidateFLOAT48)^2 <= radius^2`, returning SETAE AL. Candidate+44 is not read. No target-type, Bombarder, height, LOS or projectile arc check exists in this complete leaf. Circle geometry therefore supplies no extra hidden air-only domain; final firing/terrain behavior remains the independent combat/LOS/trajectory chain.

The partial-word kind mask and seven shape cases are not new mod categories. Do not extend these bounds just because the two combat vocabularies grow. Preserve source/candidate session identity and existing query exclusion state.

## Concrete support for new Ground/Air/Both categories

Use an explicit immutable per-AttackType family policy; these are derived implementation requirements, not a new exposed SDK or an installed patch. Vanilla family preservation is:

| Source AttackType | Existing Bombarder-candidate requirement |
| --- | --- |
|Warship0|Exclude13D|
|HunterAirship1|Require13D|
|BombardierAirship2|Exclude13D|
|HarbourTower3|Exclude13D|
|Flak4|Require13D|
|Seamine5|Exclude13D|

For new ordinals6..10, a policy can deliberately map each to Exclude13D, Require13D or Both. The narrow existing producer surface is the classification between CF7CEA and descriptor creation CF7D0B, not the globally shared CB34A0 predicate or every use of property13D.

For **Both**, omit exactly this family descriptor while retaining the other AND children, regular composite construction through CB2900 and query attachment through CAF440. The query already admits existing object-kind0 candidates by horizontal circle. No new shape, object-kind or spatial layer is needed merely to accept both Bombarder/non-Bombarder families. This is a derived compatible construction path, not a tested trampoline or a claim that all other native eligibility conditions vanish.

Do not append require13D and exclude13D as two children of the existing AND; their conjunction is false. Do not switch the entire composite to OR: that would allow one successful family predicate to bypass Attackable, CanAttack, blindness or Walking requirements. Do not pass an out-of-contract Boolean flag2 as an unverified substitute for Both. The pointer vector and intrusive descriptor lists must retain their normal pooling/lifetime; do not insert one node into multiple chains without a separately audited ownership design.

The selected CanAttack row must contain the relevant new target bits in the actual mode's column. For example, an Air-family new source can admit a Bombarder candidate with new AttackableType5 only when the updated target parser/bounds and the mode0/1 mask also admit bit5. A Both-family source needs reciprocal intended masks for both target families; a target enum name alone does not add/remove its Bombarder or Walking components.

Mode2 source substitutions, influenced/respected danger layers and AI defense role classification remain separate contracts owned by the root/other packets. Automatically deriving all those roles from this one family flag would conflate distinct native behaviors.

## Per-call state, ranking, explicit targets and retained primary

Each CF7B40 invocation reads current BasicAttackType through CF7030 and constructs local query/predicate state; after collection it moves the result into the caller's output and cleans its pointer vector/query through CAED60. The family choice is not a new saved field in this inspected routine. CAF440 attaches the composite and recomputes descriptor metadata rather than directly publishing raw nodes globally. CB3390 recursively resolves descriptor class queries; preserving normal construction/attachment avoids bypassing that metadata route when the family child is omitted.

Do not confuse that per-call batch with canonical target state. Runtime Attacker stores its packed primary at18/1C/1E; CF58B0 is the diagnosed primary setter and compares old/new identity before updating associated tracking/state. CF6B80 consumes the already filtered batch and prioritizes existing primary and queue-associated identities, candidate Attacker presence and horizontal distance. It has no new type-domain classifier in the complete inspected body; enlarging candidate membership is effective before this ranker rather than by reinterpreting its identity fields.

D29F40 also has a recent-attacker shortcut that checks range and CanAttack mode3 before building CF7B40's batch. An accepted recent attacker can therefore skip the automatic family predicate. That is an existing route, not a second encoded Ground/Air mapping. A type-family policy is candidate-discovery policy, not universal attack permission.

Explicit target setter D28750 is another distinct entry: it checks source Attacker, target deletion/session, target Attackable blocking and Walking compatibility, then writes queue+40 and calls CF58B0. It does not construct the CF7B40 family descriptor or directly call CanAttack. Full source/target compatibility still meets the other order/firing/retention gates documented by the root baseline. Do not claim that enabling auto candidates alone changes every front-end order or retained target.

Retention D298D0 checks the stored target against the primary, target/state/Attackable/session, CanAttack mode5 and D29C30 reachability/range; it can clear canonically through D28750. The old projectile-target-selection chapter preserves the separate compound output-word ABI and LOS/movement contracts. Updating a family registry live does not itself call that setter or evict a saved primary. Install and freeze mappings before affected property/runtime use; runtime hot reclassification would require its own ordered invalidation/reselection design.

## Acceptance and evidence boundary

For each new type, test the intended Exclude13D/Require13D/Both policy against real candidates whose AttackableType and Bombarder membership are deliberately varied independently. Include mode0 versus1, the recent-attacker mode3 shortcut, retained mode5, both values of source Walking presence, all relevant IsBlinded combinations, stationary sources, object kind0, same/other session, excluded candidates, circle boundary and source/candidate height differences. Also test explicit orders and saved primary reload. These are future implementation acceptance requirements, not game tests performed here.

Full selected BN exports and original ranges cover the ordinary query, composite predicates and connected callers. CF7B40 and CAF250 Guided switch Pseudo C are not used as full semantic witnesses: actual original dispatch tables, admitted case instructions and CB3900's complete leaf close the chosen query shape. Failed/overrun queries are excluded in the receipt. Finite direct fronts and a concrete branch/dispatch audit are not a mathematical exclusion of arbitrary indirect/protected aliases or live game/save/MP acceptance.
