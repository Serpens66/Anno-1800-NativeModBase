# Actual object-notification producer: cached virtual method, payload and receiver

Read with the [closed construction-notification chain](ai-construction-notification-20261215.md). The [machine receipt](../reference/ai-construction-notification-20261215.json) pins this maintained chapter and its original evidence packet. Raw local research filenames mentioned below identify ignored task artifacts, not portable prerequisites.

Static exact-Ubisoft research, 2026-12-15. Anno1800.exe21.35902.2.34203 SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred image base140000000. RVAs, offsets, masks and sizes are hexadecimal; explicit ordinary counts are decimal. Fresh read-only Binary Ninja Free6.0.10905 view35/item18, original PE/Capstone5.0.7/pefile2023.2.7 and the supplied ToolOne source establish the positive contracts below. No code change, annotations, reanalysis, original native body, game/save/MP execution or maintained-file edit was performed by this support packet. Inferred decompiler widths and extra XMM arguments are not ABI declarations.

## The previously missed indirect call

D155F0 is the concrete producer. Its direct caller frontier has four sites in D13BA0, D13EB0, D13F20 and D13F50. Original D1566B calls8595A0, the actual AIConstructionManager getter. The getter reads active TLS context+58 under its existing context/availability gate. The parent holder audit independently joins this location to the real AIConstructionManager instance and primary vtable50E9150.

D15670 retains the manager inR14. D15673 reads its vtable and D15676 loads QWORD[vtable+1A0] intoR15. The native body then constructs the full notification record, preservingR14/R15 across its helper calls. At D157A3..D157AA it passes RCX=R14, RDX=address of the record and executes **CALL R15**. The audited vtable entry50E92F0 is859B30. This is a positively joined producer -> receiver edge, not another displacement-only candidate.

The earlier indexed CALL/JMP-memory-operand1A0 census could not see this sequence: its eventual transfer operand is a register, with the method-pointer load roughly seventy instructions earlier. A short MOV-followed-by-CALL window is also insufficient. A new original-memory-operand discovery found2729 QWORD1A0 operations in2609 candidate unwind parts from10000 raw displacement literals, mostly stack/ordinary fields; a short following-call filter retained27 candidates but still did not establish the producer. The decisive route was the actual typed getter's complete58-site/23-canonical-owner caller frontier, followed by original dataflow in D155F0. No broad absence conclusion follows from either census.

Binary Ninja did not expose a function at D155F0; that failed query is excluded rather than interpreted as absent code. Its actual original unwind owner is D155F0..D157D7. An independent bounded reachable original CFG covers all132 instructions, with no unresolved branch or decode issue. The one indirect CALL target is resolved separately by the manager/vtable/register chain above. No analysis mutation was needed to establish this body.

## Producer register contract, guards and event encoding

The selected incoming register contract is RCX=runtime Building-property owner, DL=Boolean removal input and R8B=special-lifecycle input. All four known callers supply normalized0/1. This is not a public nullable-object API: the owner at property+8 is dereferenced before an incidental later null branch. No meaningful Boolean producer return is asserted.

Before emitting, D155F0 requires source-object BYTE58 bit0 and bit2 to be set. It resolves optional asset Slot through20091E0 (selector129). If Slot exists and BYTE10 isfalse, it exits; if absent, that gate is skipped. The field is independently bound by XML parser20CDA40 as **Slot.SnapsToSlot** at+10. The typed Slot factory case1FEA6E4 allocates30, calls20CD890 and installs vtable52BE640, whose XML+8 entry is20CDA40. This is a real property-specific gate, not a general Blueprint/Ready4 predicate.

The event byte is calculated as follows:

| Inputs | Produced opcode BYTE0 |
| --- | --- |
| special-lifecycle=false, removal=false |0, add |
| special-lifecycle=false, removal=true |1, remove |
| special-lifecycle=true, removal=false |2, change/special add route |
| special-lifecycle=true, removal=true |Would be3, but the body exits before emission. |

For a true special input, the original byte operation adds2 to the normalized removal byte and explicitly suppresses3. For false special input, it normalizes the removal byte with SETNE. The distinction must survive future dual-family work; it is not correct to turn every Building callback into an add/remove pair.

The four original callers establish these precise argument routes, independently of any lifecycle names later joined by the order dossier:

| Callback | Relevant callback argument and producer inputs |
| --- | --- |
|D13BA0|WORD argument3 refreshes viaD15250, then callsD155F0(removal0,special1), producing opcode2. Argument5 refreshes without this notification. The callback returns1 independently of notification admission.|
|D13EB0|For a source satisfying BYTE58 bit0, WORD argument0 callsD155F0(1,0), producing remove1. Argument4 callsD155F0(1,1), whose opcode3 is suppressed. Arguments6/7 take their retained refresh-only route.|
|D13F20|WORD argument0 refreshes, then callsD155F0(0,0), producing add0.|
|D13F50|With source BYTE58 bit0 set and WORD argument6, refreshes then tailcallsD155F0(0,0), producing add0.|

The companion order audit joins the relevant runtime Building vtable slots to actual creation/destruction. In particular, ordinary registry destruction forwards reason0 toD13EB0, so that path emits remove1; the argument4 suppression is a distinct lifecycle route and must not be substituted for it.

## Exact emitted38-byte snapshot

The stack record base is RBP-40. Original operand widths, not the decompiler's inferred DWORD reads, establish:

| Record offset | Width | Producer source |
| --- | --- | --- |
|00|BYTE|Calculated opcode above. Byte01 is not promoted as a semantic field.|
|02|WORD|Source object WORD2C, physically bits32..47 of its OID QWORD28. This is a copied packed identity/session word, not an independently proved plain SessionID.|
|04|DWORD|Source object GUID DWORD8.|
|08|DWORD|Source object DWORD38 retained variant/state value.|
|0C/10|FLOAT/FLOAT|Source object coordinates40/48.|
|14|FLOAT|Source object scalar4C, the retained orientation value; no new angle-unit claim.|
|18|WORD|C19BB0(sourceObject,0) result, the native participant/ownership resolver.|
|20|QWORD|Source object's full world OID QWORD28.|
|28|QWORD|Source object pointer, paired with OID20 as the native weak reference.|
|30|BYTE|Whether the GUID-resolved asset has Bridge property113 through2007BE0. This is not a completion or ordinary-frame success bit.|

The Bridge flag join is independent: D15769 retains the source GUID inEDX; the global asset manager virtual+18 resolves it, getter2007BE0 uses selector113 and SETNE writes byte30. The current compiled property-name catalogue independently names113 Bridge and129 Slot; current original pointer/string witnesses and supplied schema hash are recorded. Reserved bytes/padding are not assigned invented meanings.

This is the actual-world object identity captured at notification production, not the independently allocated ConstructionAI virtual OID. Later expected-command matching is responsible for connecting them.

## Receiver validity, fanout and immediate preprocessing

859B30 receives the manager and the record. It callsADE000 on record+20 and additionally requires recordQWORD28!=0. It then subtracts22 from managerBYTE78, compares the resulting BYTE unsigned with1 and suppresses values22/23. No general gameplay name is assigned to that manager byte by this packet. Other values proceed to the object-manager enumeration887C90 with runtime selector2C8 and stack callback vtable50E1828.

The callback at vtable+10 is931BB0. It passes the selected runtime AI property's+50 collector and the same record to1453C70, then returns AL1 to continue enumeration. That true means enumeration continuation, not a guaranteed accepted/reconciled construction action.

1453C70 exits when the collector's participant WORD exceedsA8. For valid collectors, source participant equality and ConstructionAI configurationBYTE BF4 gate **only the immediate preprocessing**, not all record delivery. Matching owner/config invokes1450840 for opcode0,1450D60 for opcode1, or remove/preprocess then add/preprocess for opcode2. Afterwards the body appends a38-byte copy to collector90/98 even when the source owner differed or that configuration gate wasfalse. The AI fanout must therefore not be narrowed into an invented own-participant-only append rule.

The copy preserves snapshot opcode/GUID/XY/packed word/participant and the weak OID/pointer pair, plus BridgeBYTE30. The outer failure/order dossiers own later1458200 matching and148CEF0 reconciliation; a returned/queued record is not a world-commit result.

## Why initialization and destruction can both pass the weak gate

The producer explicitly supplies a nonzero cached object pointer in record28. ADE000's corresponding branch uses the stored OID's session bits to select an existing context, requires a valid object manager and compares the cached object's QWORD28 identity with the retained OID. It does **not** require source BYTE54==4 and does not perform the cold object-registry lookup for an already cached pointer. Its null-cache branch has a separate886C20(mask7F) resolution route.

Consequently, a source already holding its assigned OID can pass this weak-reference check during initialization state3 or destruction state5, provided the actual context/identity guards hold. Adding a universal Ready4 test to this notification capability would discard valid existing lifecycle messages. The UpgradeList mutation API's separate state4 guard is a different contract.

The order audit independently confirms that ordinary snapshot add0/remove1 drainage uses captured opcode/GUID/XY/OID without a newADE000 gate, allowing an emitted add followed by remove to reconcile after the physical object has already been destroyed. This paragraph references that separate positive join; it does not claim the same behavior for opcode2/Bridge branches.

## Discovery exclusions and evidence bounds

891CC0 has a genuine AI getter call, but its selected AI call is virtual1A8 (859BE0), not the object-notification slot. Its later1A0 register call is reached through8AC830, a distinct TLS+268 getter.14FAE40 and several short MOV1A0 candidates instead use8DA470/TLS+3B0. They are retained as discovery, not falsely admitted as the object producer. C5C970 is a parallel street/raster notification path with callback50E1860, separately owned by the root audit; it is not the same object-record callback50E1828.

The receipt pairs complete selected BN exports, failed-query exclusions, original all-fragment hashes, the D155F0 bounded CFG, instruction-level payload/gate witnesses, compiled property identities and schema hashes. These are positive static contracts and finite original fronts, not a mathematical whole-program absence proof, exact live thread/timing observation, save migration certificate or public rollback API. No native body was executed and no game/host/mod source was modified.
