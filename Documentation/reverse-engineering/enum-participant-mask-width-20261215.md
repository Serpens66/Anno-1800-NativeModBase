# ParticipantID: physical mask expansion and owning lifetimes

This additive static specification closes the above192-entry mask-layout gap recorded in the [ParticipantID specification](enum-participant-specification-20261215.md). Keep its vocabulary,65 bindings, profile/TLS/sentinel/site ledger and general capacity requirements. The present chapter supplies the three connected mask owners, allocations, copies, cleanup and concrete archive/frame contracts; it does not replace those other requirements.

Exact input is original Ubisoft Anno1800.exe21.35902.2.34203, SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, image base140000000. Addresses, offsets and structure sizes below are hexadecimal; N/W and stated counts are decimal. Binary Ninja view21 and independently checked original PE bytes support the [receipt](../reference/enum-participant-mask-width-20261215.json). No implementation, native-body, game, save or multiplayer test was run.

## Shared mask and domain contract

Let N be the registered ParticipantID count and W=ceil(N/64). Required physical mask bytes are M=8W; the old three-QWORD mask has `0x18` bytes (24 decimal) and192 physical bits. For169<N<=192, the three owners retain their physical widths but still require new logical bounds/loops, all-valid tail handling and codecs. For N>=193, the following physical changes are additional obligations.

Bit order is QWORD[ordinal>>6], bit ordinal&63. A normalized all-valid mask has W-1 full words and last-word mask `(1<<(N mod64))-1`, or all64 bits when the remainder is0. Spare bits are zero when that route performs normalization. A zero Season mask selects no participants; a zero Sellable allowedBuyers mask grants nobody permission; neither is ItemAllocation's category-mask wildcard.

The signed WORD loads/count comparison documented in the base specification remain separate. N<=32767 is a necessary local signed-count condition for the unchanged WORD representation, not a global safe-capacity guarantee. An implementation must choose N, coordinate count/scope-sentinel changes and reject unregistered identities before indexing.

| Owner | Existing mask and next boundary | Inline expansion formula |
| --- | --- | --- |
| ToolOne Season property18D | Mask+1E8..1FF; next SeasonFluffText+200 | Delta=M-18; Effects subrecord30+Delta; property230+Delta; following fields from200 move byDelta. |
| Runtime Sellable property166 | Mask+28..3F; pool index DWORD+40 | BodyB=28+M; index=B; slotS=align8(B+4); chunk=256*S. |
| Runtime Attacker property13C | Mask+48..5F; cached coordinates+60/+62 | Delta=M-18; bodyB=98+Delta; index=B; slotS=A0+Delta; chunk=256*S. |

These are different owner/dispatch systems. Runtime vtable+40 is not ToolOne's clone slot. Management objects, pointer-vector strides, projectile records, human/peer counts and independent schema arrays do not grow merely because M changes.

## Season: embedded asset record, defaults and following readers

Season vtable52EB530 joins ctor2385510, deleting destructor23855F0->2385630, reset23856B0, XML23859D0, clone2386650->copy23866A0. Factory1FEB3C8 and clone each allocate230. SeasonEffects at+1D0 has a DWORD-GUID vector header of18 bytes followed by the18-byte mask; it is one embedded record, not a vector of masks.

The following members are SeasonFluffText DWORD200, TradeEffects headers208/210/218, TimerProgressColor DWORD220, **IsSpecialSeason BYTE224**, BackgroundColor DWORD228. A fourth mask QWORD would overwrite FluffText at200 without relayout. At N193..256, the record becomes38, property238, Fluff208, TradeEffects210/218/220, TimerColor228, SpecialBYTE22C, Background230. The earlier eight VisualEffectConfiguration rows and ten IrrigationSpreadOverride rows remain unchanged.

Common Effects default6429698 is initialized by2384FC0 and has its own guard6429690. The next default guard is already at64296C8, followed by TradeEffects default64296D0: there is no proved inplace extension space. Relocate the complete default/backing references, initializer, exit cleanup4E9FAB0 and relevant EH references coherently. DefaultContainer2385170 updates its effective GUID/mask values through2384740; an initial zero mask is not an immutable authored default.

XML23859D0 copies inherited/common Effects before optional overrides, using a GUID deep copy and independent16+8-byte mask copy. Present AffectedParticipants clears all current18 bytes before parsing; absent input preserves that inherited/default copy. Reset23856B0's null-parent branch does **not** independently reset Effects; the XML owner performs that later copy. Parent reset and clone have their own16+8 copies. Constructor, copies, parser clearing and following offsets must all use the chosen M.

Normal destruction releases the Effects vector at1D0 and TradeEffects at208. Concrete moved-member EH actions include4DA41B0/4D6AED0 for208; Effects actions4DA4190/4DA4240 retain1D0. Factory EH state397->4D83FB0 and clone EH4DA4260 both sized-free230; normal deleting destructor also sized-frees230. Thus two allocation sites and three sized-free sites change together. Mask words are POD and introduce no individual element destructor.

Gameplay8D5AF0 resolves the active Season asset again, loops the logical169 entries and tests Effects+18+8*(ordinal>>6); set bits drive GUID effects through2F07F0/2F0930. Independent A9 producers8D5B5F/8D5C8B and WORD termination8D5C90 require N. UI263B470 independently checks the TLS participant and reads the same mask. Actual following readers8D6E30 (Fluff),14243B0/158B0E0/8D6EA0 (Trade) and263B470 (colors/SpecialBYTE) must migrate too.

Runtime season state uses a different owner. Vtable50E6028+ A8 ->8D30F0 archives CurrentSeason+58 and NextSeason+70 through9549D0 as GUID DWORD0, IsOverwrite BYTE4, Priority DWORD8, AddedTime QWORD10. UsedSeasons+88 is a GUID queue; OverwriteSeasons+B0 holds the same18-byte GUID/flag/time records. Setter8D6F50 and transition8D4F50 carry those identities;8D5AF0 re-resolves the asset mask. These inspected payloads do not grow with M. General ToolOne property/cache routes retain the [separate common contract](enum-toolone-initialization-20261215.md).

## Sellable: body, appended pool index and ASCII persistence

Runtime vtable5123690, ID166 throughDAB480, archiveDAAC30 at+98. DAAAE0 constructs body40: object pointer+8, onSale+10, two owned pointers+18/+20, then mask+28. Pool slots48 append bookkeeping DWORD+40. A fourth mask word therefore collides with that index.

RegistryCC0500 creates a48-byte poolmanager and20-byte blockallocator (management sizes stay fixed). Manager vtable5115608+8 ->CD0260 takes a free slot, clears48 bytes, constructsDAAAE0 and writes index+40. Blockallocator510FE80+8 ->CD9B50 JMP6B6ED60 allocates100hex=256 slots, old4800 bytes/align8. Byte accounting91F1E0, address enumerationCD9BE0 and releaseCC5A90 independently use chunk/slot/index sizes. Release swap-updates a nonlast object's index and invokesCD9760 to destroy children; raw slots stay in their chunk for reuse. Standalone deleteDAAB70 sized-frees40 after child destruction.

For N=193: W=4, M=`0x20`, body/index=`0x48`, slot=`0x50`, chunk=`0x5000`. Update construction/clearing, index read/write/swap, chunk allocation/accounting/enumeration and body-sized delete together. Child allocations of `0x48` bytes, manager `0x48` and allocator `0x20` are distinct existing allocations. Constructor EH actions4CD6F90/4CF4260 free the children; CD0260 andCD9760 connect nondeletingDAABE0 through actual FH4 saved-object slots. Do not invent a ToolOne clone for this runtime property.

DAAAE0, SetOnSaleDAB560 and archiveDAAC30 create/reset all169 allowed bits with last mask1FFFFFFFFFF. SetAllowedBuyersDABE50 copies16+8 bytes without implicit tail normalization. DF3660 reads into a24-byte stack temporary and copies16+8 to the owner; DF38B0 writes169 high-first ASCII bits. DAACA0 compares the three-word all-valid value and otherwise enumerates names; DABD10 independently bounds the buyer and tests its bit before diplomacy checks. These widths/counts and their string/frame cleanup contracts are explicit change sites.

Old ASCII bit168 is first and bit0 last. The old reader decodes the **first169 characters** and only validates a longer suffix. A wider high-first output would shift old IDs when read by that old decoder. Define format/count/version and overflow/rejection policy; loading a legacy169-character input into a new representation must preserve its low ordinals deliberately. onSale=false discards loaded permissions and restores all-valid; onSale=true zero grants nobody. Setter diagnostics are not proved network messages. Selected archive/caller transport is separate from general peer acceptance.

### Complete singleton-mask producer and stack frame

The formerly fragment-only6BC432B is now joined to canonical function6BC41B0, six CHAININFO parts through6BC4436, with a complete fresh BN export and145 original instructions. Its first WORD key is signextended intoRDI, used for a dynamic key/OID record search and later as allowed-buyers bit index. It can create an object, append the key/OID record, obtain runtime166, build a singleton mask, callDABE50 thenDAB560(true), and pass the object toDBCE10. The second WORD key's domain is not invented.

Original frame: five GPR pushes, SUB RSP,C0, saved XMM6 atB0..BF; source mask70..87 and argument mask90..A7; key/OID temporary60..6B; delayed GPR/home references F8/100/108 and routing temporariesF0/F4. For W4,32-byte buffers[70,90) and[90,B0) fit the existing gaps, but both clears/copies still must widen. W>=5 overlaps them and requires replanned storage. One candidate layout is source70, argument=align16(70+8W), XMMspill=align16(argument+8W), deltaFrame=spill-B0, allocation=C0+deltaFrame, with every affected saved/home address and all six unwind records migrated. Large frames need valid stack probing; separately owned temporary storage is another design requiring complete live-argument/cleanup preservation. No installed hook is asserted.

The original>=A9 guard occurs after creation/cache insertion. Exposing a new parsed identity before updating this caller can fail after earlier side effects. Preserve ordering, all native gates and complete mask construction; a widened callee must never read beyond a caller's old24-byte argument.

## Attacker: registration transitions, pool and derived persistence

Runtime vtable5120708 is positively typed by nameCF4AA0 and ID leafCF4AE0=13C. ConstructorCF4580 zeros mask+48 and initializes coordinatesE3D0E3D0 plus following vectors68/80. Factory/poolfrontendCB8100 uses poolmanager51171A8 and allocator5111E20. CC6390 clears A0-byte slots, constructs and writes DWORD index98; CDA300 JMP6B735B0 allocates256*A0=A000, CDA380 accounts bytes, CDA3A0 enumerates addresses, CC6490 swap-updates index98 andCD88A0->CF4700 destroys. CF46C0 separately sized-deletes body98.

At N=193: mask=`0x20`, coordinates=`+0x68/+0x6A`, vector headers=`+0x70/+0x88`, body/index=`0xA0`, slot=`0xA8`, chunk=`0xA800`. Header contents/element strides stay independent. CF4700 unregisters two callbacks and releases original headers68/80; constructor/destructor EH actions4D06380/90/C0/D0 explicitly address those headers from saved-owner frames. New member bases must agree in normal and exceptional destruction. Management `0x48/0x20` allocations do not grow with the mask.

CFB3D0 scans exactly three words both for inactive early exit and coordinate retention. Both scans need W; otherwise registrations only in new high words become invisible. Selectors<=A8 useCFBA30 directly; larger selectors obtain candidate IDs throughE2D010, so FFFF is not an indexed mask participant. CFBA30 reads the selected word, compares old bit with requested active, applies danger+10/-10 only on a transition, then callsD65010. That helper independently rejects>=A9 and already computes word/bit indices. Storage, selector bound, candidate production and logical N must agree; preserve idempotence, force/context gates and native grid effects.

Following readers includeCFC420 and CF4DA0->D6E9E0/D6EB70 for ProjectileLaunchinformation+68 (A8-byte elements), CF9C60 andCF54A0 for a separate16-byte-record vector+80. Their headers move; A8 and10 element strides stay fixed. OriginalCF53D6 passes+68 inR8 to both archive directions even where PseudoC omits it. The complete inspected CF4DA0 archive names ordinary attacker fields and that projectile vector; it does not emit the registration mask or cached coordinates. Construction initializes those derived values and the danger producer rebuilds accounting. This does not claim that every hypothetical generic raw transport is absent.

The direct original transfer front covers21 transfers to constructor/destructor/producer/registrar/setter, including two explicit outside-pdata cleanup forwarders. The bounded method-group field front records28 owners/209 matching instructions and distinguishes object/serializer/projectile fields from mask aliases. These finite fronts and exact original byte checks support the contracts; they are not a mathematical whole-program indirect/protected consumer proof.

## Coordinated implementation boundary

The three owner formulas, effective defaults, full-word copies, tail rules, pool bookkeeping, caller temporaries, normal/EH cleanup, actual readers and specific archive representations now have explicit static contracts. Keep every base-specification count/TLS/profile/key/codec requirement and the [combined installation order](enum-extension-specification-20261215.md). A final implementation must select one representation and N, provide a complete host-owned site/layout manifest, and test old/new values,192/193/256/257 word boundaries, all-valid/zero/singleton masks, pool reuse/nonlast release, failure cleanup, inheritance/clones, save migration and deterministic peers. Those are future acceptance checks, not tests performed by this documentation task.
