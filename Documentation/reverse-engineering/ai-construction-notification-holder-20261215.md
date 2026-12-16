# AIConstructionManager: factory, context holder and actual getter identity

Read with the [closed construction-notification chain](ai-construction-notification-20261215.md). The [machine receipt](../reference/ai-construction-notification-20261215.json) pins this maintained chapter and its original evidence packet. Raw local research filenames mentioned below identify ignored task artifacts, not portable prerequisites.

Static exact-Ubisoft research, 2026-12-15. Anno1800.exe21.35902.2.34203 SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred image base140000000. RVAs, offsets, sizes and literal flags are hexadecimal; stated ordinary counts are decimal. Fresh read-only Binary Ninja Free6.0.10905 view35/item18, original PE/Capstone5.0.7/pefile2023.2.7 and original MSVC RTTI records are paired in the receipt. No original-body/game/save/MP execution, patches, annotations or reanalysis occurred. The root's event/order packets own the actual notification producer and late-failure ordering; this packet proves the receiver's factory/holder/getter identity rather than assuming it from a virtual displacement.

## The constructor's15 is a name length, not a manager ID

8592E0 installs the name pointer at object+8, QWORD15 at+10 and finally primary vtable50E9150. The value15 hex is21 decimal, exactly the length of `AIConstructionManager`. This field must not be used as its factory/registry index.

The original generic name constructor88A8C0 independently proves the domain: it stores its incoming name pointer at+8, counts bytes to the terminator at88A8F0..88A8F7, and stores the resulting QWORD length at+10 at88A8F9. This also explains adjacent manager constructors whose matching constants appeared to form an enum. A constant near a name is not an enum declaration.

## Actual factory index4 and108-byte owner

The global factory pointer62D09C8 is installed by0E0880 with primary vtable5070C30. Its relevant slots are0=2A1A50, +8=2A1A90 and+10=2A4E00. The selected original2A1A90 front sign-extends incoming DX, rejects an unsigned value above99, and dispatches through154 DWORD RVAs at2A4B8C. **Entry4** is2A1DD4. That branch allocates108 bytes through43D2088, passes the new pointer to8592E0 at2A1DE8 and returns it. This is the actual admitted factory case; the21-byte name length is unrelated.

The manager's primary vtable+120 contains2ADC10, whose entire relevant leaf is `B8 04 00 00 00 C3`: return4. Its primary+160 contains2AD3E0, `48 89 51 30 C3`: store incoming parent pointer in manager+30 and return. The primary+1A0 is859B30. Those three slots must not be mixed with similarly numbered methods in unrelated manager/UI tables.

2A1A90's complete Pseudo C was unavailable from this BN view. The selected original switch instructions, exact table and admitted allocation/constructor case provide the proof; no failed placeholder or arbitrary nearby code is promoted to a complete decompiled body.

## RTTI chooses the correct context-container family

The original complete-object locator for50E9150 is55B63A8 and its class hierarchy descriptor is55B2ED0. The recorded hierarchy names are the actual obfuscated identities RHK ->RHF ->CBJ ->CBK, plus the RHE base at displacement8. CBJ and CBK are at displacement0. This is the exact current MSVC RTTI contract, not invented source-class names. The RHE base record alone does not establish a secondary vptr; the constructor's+8 is name data.

This hierarchy matters because the generic creators use distinct dynamic-cast targets:

| Creator | Runtime cast | Relevant registry arithmetic |
| --- | --- | --- |
|0E9240|CBK ->CBJ, matching AIConstructionManager's actual hierarchy.|parent+38+8*returnedIndex.|
|7C2AE0 /2A1930|CBK ->CJN, not a base present in this manager's complete hierarchy.|Their parent+18 arithmetic must not be used to identify the AI slot.|

The latter creators initially looked attractive because they call the same factory and use the same virtual+120. Their branch is not the admitted AIConstructionManager holder path. Treating every generic factory caller as this manager would incorrectly predict a+38 getter and falsely identify unrelated TLS managers.

## Creation and lookup join at context+58

0E9240 preserves the low WORD factory selector inDX until its factory+8 call at0E925C. On the index4 route the factory produces the manager described above. Its CBK ->CBJ runtime cast uses the same original type identities as the manager's RTTI; a failed cast invokes factory destruction and returns0.

For a successful cast, it loads the parent context from creator+40. If that parent is present and parentDWORD20 is not7, original0E92C9 invokes manager+120, sign-extends returnedAX, and0E92D3 writes the manager pointer at:

    parentContext + 38 + 8*4 = parentContext + 58

It also appends the manager to creator's QWORD ownership vector28/30/38, preserving its growth path.0E9306 calls manager+160 with the same parent; the exact2AD3E0 leaf then establishes manager+30=parentContext. The parent-state7 exception and absent-parent branch are retained; this is not an unconditional write in every context.

8595A0 is the actual manager getter. It reads the active TLS context at TLS slot1580. A missing context returns0. If that context's virtual+18 returnsfalse it returns QWORD[context+58] directly; if that virtual returns true it first requires the existing0D22B0 availability check using the packed Boolean/codeD input. A failed gate returns0. Exact8595E8 reads QWORD[RBX+58]. The getter field therefore matches the admitted creator/RTTI/index calculation, not merely a nearby manager name.

No additional semantic name is imposed on the parent context's DWORD20, virtual+18 or the packed availability input. The root producer packet establishes the actual context selected by its caller. This packet proves the same slot and actual instance class; it does not assume every caller runs in a particular OS thread or that a stale context is safe.

## Normal retirement and pointer lifetime

0E9190 is the corresponding generic retirement path. With a present parent whose DWORD20 is not7, it scans that parent's154 QWORD slots38..507, clears the matching manager pointer, then removes the same pointer from the creator's ownership vector. It finally calls the factory+10 destroy operation. The exact2A4E00 leaf checks for a null manager pointer; for a nonnull pointer it loads its primary vtable, passes delete flag1 inEDX and tail-jumps to virtual slot0.

For this manager, slot0 is859440. That body destroys its retained strings/state and pointer storage, restores its base vtables, and when its low delete flag is set passes the original108-byte size to43D2080 at8594E2. Constructor allocation and ordinary deleting-destructor size therefore agree. These are native normal lifetime edges, not a host hot-unload, pending-job cancellation or callback-quiescence certificate.

An extension must acquire the manager through the correct active context/getter or another equally proved owner. It must not cache the raw pointer across context replacement or retirement, derive its index from the debug-name length, use the rejected CJN container family, or call any unrelated virtual1A0 merely because its displacement matches. The root's typed host ownership requirements remain separate from these internal original-code contracts.

## Evidence scope

The receipt pairs selected complete BN renderings with original unwind fragments, twelve instruction-aligned witness spans, the factory/virtual tables and forty original RTTI spans. Complete rendering does not certify opaque/warning-marked unrelated branches. Unavailable factory/deletion/leaf queries and unadmitted generic/UI/context candidates are preserved only as excluded discovery. The original factory table, leaves and field stores take precedence over inferred Pseudo C widths and extra arguments. Earlier maintained chapters and receipts remain unchanged.
