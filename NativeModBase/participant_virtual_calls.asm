option casemap:none
EXTERN ThirdPartyRoute:PROC
EXTERN IsNonSecondOwner:PROC
EXTERN VirtualOriginal:QWORD
EXTERN VirtualNext:QWORD
EXTERN IsVirtualParticipant:PROC
EXTERN SecondPartyOriginal:QWORD
EXTERN SecondPartyNext:QWORD
EXTERN IsSecondParty:PROC
EXTERN RelationAdmitOriginal:QWORD
EXTERN RelationProfileOriginal:QWORD
EXTERN RelationLookup:QWORD
EXTERN RelationCheck:QWORD
EXTERN RelationAdvance:QWORD
EXTERN PartyTagOriginal:QWORD
EXTERN PartyTagBranch:QWORD
EXTERN PartyTagLookupOriginal:QWORD
EXTERN PartyTagLookupNext:QWORD
EXTERN PartyValueOriginal:QWORD
EXTERN PartyValueLookup:QWORD
EXTERN PartyOfferOriginal:QWORD
EXTERN PartyOfferNext:QWORD
EXTERN PartyOfferReturn:QWORD
EXTERN PartyPeerOriginal:QWORD
EXTERN PartyPeerNext:QWORD
EXTERN PartyPeerReturn:QWORD
EXTERN PartyActionReturn:QWORD
EXTERN PartyTagReturn:QWORD
EXTERN ScopeStatusReturn:QWORD
EXTERN MilitaryReturn:QWORD
EXTERN ListRoleReturn:QWORD
EXTERN PartyRefreshOriginal:QWORD
EXTERN PartyRefreshLookup:QWORD
EXTERN ProgressOriginal:QWORD
EXTERN ProgressLookup:QWORD
EXTERN IncidentProgressOriginal:QWORD
EXTERN IncidentAdvance:QWORD
.code
; 10CBBF0 / 10CF590. Both WORDs are already on the stack.
; The original player switches decide whether to use the second
; lookup. Never carry a widened limit into that second comparison.
PARTY_VALUE MACRO name, idx, key
LOCAL stock
name PROC
    cmp key,170
    jb stock
    cmp key,191
    ja stock
    test rbp,rbp
    jz stock
    jmp qword ptr [PartyValueLookup + 8*idx]
stock:
    jmp qword ptr [PartyValueOriginal + 8*idx]
name ENDP
ENDM
PARTY_VALUE PartyValueTarget,0,r8w
PARTY_VALUE PartyValueSource,1,dx

; E2DA80 +260. Permit the optional peer calculation for a
; selected action only. Keep the existing option and message checks.
PartyOfferPeer PROC
    cmp r15w,170
    jb stock
    cmp r15w,191
    ja stock
    test rbx,rbx
    jz stock
    mov rax,[rsp+158h]
    cmp rax,[PartyOfferReturn]
    jne stock
    mov eax,191
    jmp qword ptr [PartyOfferNext]
stock:
    jmp qword ptr [PartyOfferOriginal]
PartyOfferPeer ENDP

; E2FCE0 +72. Only the candidate check from E2C0B0 can widen
; the peer bound. Keep both original relation searches and the masks.
PartyActionPeer PROC
    cmp dx,170
    jb stock
    cmp dx,191
    ja stock
    test rdi,rdi
    jz stock
    mov rax,[rsp+58h]
    cmp rax,[PartyPeerReturn]
    jne stock
    mov eax,191
    jmp qword ptr [PartyPeerNext]
stock:
    jmp qword ptr [PartyPeerOriginal]
PartyActionPeer ENDP

; C47420 +42B. Player IDs bypass this test. Only BX remains
; live across the predicate in addition to the nonvolatile frame.
PartyTagFilter PROC
    cmp bx,170
    jb stock
    cmp bx,191
    ja stock
    mov rcx,r13
    movzx edx,bx
    call IsSecondParty
    test al,al
    jmp qword ptr [PartyTagBranch]
stock:
    jmp qword ptr [PartyTagOriginal]
PartyTagFilter ENDP

; E2E580 +23 after the game check. Widen only the audited return
; sites below. Direct calls retain the original limit.
PartyTagLookup PROC
    cmp cx,170
    jb stock
    cmp cx,191
    ja stock
    mov rax,[rsp+28h]
    ; B147B0 / B18150 +93. Previous owner's diplomacy list.
    cmp rax,[MilitaryReturn]
    je admit
    ; DBD680 / DC1020 +15D. Owner of the current list row.
    cmp rax,[ListRoleReturn]
    je admit
    cmp rax,[ScopeStatusReturn]
    je admit
    cmp rax,[PartyTagReturn]
    je admit
    cmp rax,[PartyActionReturn]
    je admit
    cmp rax,[PartyActionReturn+8]
    je admit
    cmp rax,[PartyActionReturn+16]
    je admit
    cmp rax,[PartyActionReturn+24]
    jne stock
admit:
    mov eax,191
    jmp qword ptr [PartyTagLookupNext]
stock:
    jmp qword ptr [PartyTagLookupOriginal]
PartyTagLookup ENDP

; 10809D0 +78 and E29490 +6A. Both keys were saved on the stack.
; Admit only the fixed range with a live game. Keep 168 in the
; original limit register for subsequent iterations and filters.
PARTY_REFRESH MACRO name, idx, key, game
LOCAL stock
name PROC
    cmp key,170
    jb stock
    cmp key,191
    ja stock
    test game,game
    jz stock
    jmp qword ptr [PartyRefreshLookup + 8*idx]
stock:
    jmp qword ptr [PartyRefreshOriginal + 8*idx]
name ENDP
ENDM
PARTY_REFRESH PartyRefreshOwner,0,bp,rbx
PARTY_REFRESH PartyRefreshLink,1,cx,rbp

EXTERN PartyEventOriginal:QWORD
EXTERN PartyEventAllow:QWORD
EXTERN PartyEventSkip:QWORD
EXTERN MatchesPartyEvent:PROC
; B82D30 +E5 and 10809D0 +14B. Both paths test SecondParty,
; player and Pirate in order. Only the first needs the matching node
; and callback frame in R8 and R11 after the original player helper.
PARTY_EVENT MACRO name, idx, cache, key
LOCAL stock, skip
name PROC
    cmp key,170
    jb stock
    cmp key,191
    ja stock
    IF idx EQ 0
        sub rsp,30h
        mov [rsp+20h],r8
        mov [rsp+28h],r11
    ENDIF
    mov rcx,cache
    movzx edx,key
    call MatchesPartyEvent
    IF idx EQ 0
        mov r8,[rsp+20h]
        mov r11,[rsp+28h]
        add rsp,30h
    ENDIF
    test al,al
    jz skip
    IF idx EQ 1
        ; With no manager the removal arm forwards the incoming null R9.
        xor r9d,r9d
    ENDIF
    jmp qword ptr [PartyEventAllow + 8*idx]
skip:
    jmp qword ptr [PartyEventSkip + 8*idx]
stock:
    jmp qword ptr [PartyEventOriginal + 8*idx]
name ENDP
ENDM
PARTY_EVENT PartyEventCreate,0,r10,bx
PARTY_EVENT PartyEventUpdate,1,r13,di

EXTERN SecondGateOriginal:QWORD
EXTERN SecondGateBranch:QWORD
EXTERN ThirdOriginal:QWORD
EXTERN ThirdAllow:QWORD
EXTERN ThirdCheck:QWORD
EXTERN ThirdReject:QWORD
EXTERN PirateGateOriginal:QWORD
EXTERN PirateGateApply:QWORD
EXTERN PirateGateSkip:QWORD
EXTERN MatchesPirateProfile:PROC
; C1A920 +47. Players already returned false. Resume at the original
; JNE with ZF set only for a present non-SecondParty owner.
NonSecondOwner PROC
    cmp r8w,170
    jb stock
    cmp r8w,191
    ja stock
    mov rcx,r9
    movzx edx,r8w
    call IsNonSecondOwner
    cmp al,1
    jmp qword ptr [SecondGateBranch]
stock:
    jmp qword ptr [SecondGateOriginal]
NonSecondOwner ENDP

; 244150 +4F. The original getter needs R8 after the JE. The local
; result buffer at +20h is unused until the later insertion call.
SecondPartyCollect PROC
    cmp r9w,170
    jb stock
    cmp r9w,191
    ja stock
    mov [rsp+20h],r8
    mov rcx,rdx
    movzx edx,r9w
    call IsSecondParty
    mov r8,[rsp+20h]
    test al,al
    jmp qword ptr [SecondGateBranch+8]
stock:
    jmp qword ptr [SecondGateOriginal+8]
SecondPartyCollect ENDP

EXTERN SecondPartyRoute:PROC
EXTERN SecondRouteOriginal:QWORD
EXTERN SecondRouteAllow:QWORD
EXTERN SecondRouteCheck:QWORD
EXTERN SecondRouteReject:QWORD
; 1400D50 / 1404710. Even the second-party shortcut still has to
; pass the packed field filter. Other profiles need list membership.
SecondPartyMembership PROC
    cmp r10w,170
    jb stock
    cmp r10w,191
    ja stock
    ; Original caller home slots after push rbx and sub rsp,20h.
    mov [rsp+30h],rdx
    mov [rsp+38h],r10
    mov [rsp+40h],r11
    movzx edx,r10w
    call SecondPartyRoute
    mov rdx,[rsp+30h]
    mov r10,[rsp+38h]
    mov r11,[rsp+40h]
    test eax,eax
    jz reject
    cmp eax,2
    je allow
    jmp qword ptr [SecondRouteCheck]
allow:
    jmp qword ptr [SecondRouteAllow]
reject:
    jmp qword ptr [SecondRouteReject]
stock:
    jmp qword ptr [SecondRouteOriginal]
SecondPartyMembership ENDP

; 108DA50 / 10913F0. A missing profile must not take the fallback
; predicate that is available to an existing non-second-party owner.
SecondPartyComponent PROC
    cmp ax,170
    jb stock
    cmp ax,191
    ja stock
    movzx edx,ax
    mov rcx,rbx
    call SecondPartyRoute
    test eax,eax
    jz reject
    cmp eax,2
    je allow
    jmp qword ptr [SecondRouteCheck+8]
allow:
    jmp qword ptr [SecondRouteAllow+8]
reject:
    jmp qword ptr [SecondRouteReject+8]
stock:
    jmp qword ptr [SecondRouteOriginal+8]
SecondPartyComponent ENDP
EXTERN PartyScopeOriginal:QWORD
EXTERN PartyScopeNext:QWORD
EXTERN PartyScopeStop:QWORD
EXTERN PartyScopeReturn:QWORD
; Both switches already admitted the eight players. The event also
; needs the original participant and callback object for the TLS scope.
PARTY_SCOPE MACRO name, idx
LOCAL stock, reject
name PROC
    cmp dx,170
    jb stock
    cmp dx,191
    ja stock
    IF idx EQ 0
        ; Original frame +58h already holds saved RBX.
        sub rsp,30h
        mov [rsp+20h],rdx
        mov [rsp+28h],r9
    ENDIF
    movzx edx,dx
    call IsSecondParty
    IF idx EQ 0
        mov rdx,[rsp+20h]
        mov r9,[rsp+28h]
        add rsp,30h
    ENDIF
    test al,al
    jz reject
    jmp qword ptr [PartyScopeNext+idx*8]
reject:
    jmp qword ptr [PartyScopeStop+idx*8]
stock:
    jmp qword ptr [PartyScopeOriginal+idx*8]
name ENDP
ENDM
PARTY_SCOPE PartyScopeNews, 1
PARTY_SCOPE PartyScopeEvent, 0

; 9D92B0 / 9DCC00 has one direct caller. The second lookup is
; shared with a separate enumeration and must check its return site.
PartyScopeExists PROC
    cmp ax,170
    jb stock
    cmp ax,191
    ja stock
    mov rcx,[rsp+28h]
    cmp rcx,[PartyScopeReturn]
    jne stock
    jmp qword ptr [PartyScopeNext+16]
stock:
    jmp qword ptr [PartyScopeOriginal+16]
PartyScopeExists ENDP

PartyScopeRecord PROC
    cmp r10w,170
    jb stock
    cmp r10w,191
    ja stock
    mov rax,[rsp]
    cmp rax,[PartyScopeReturn+8]
    je admit
    cmp rax,[PartyScopeReturn+16]
    jne stock
admit:
    jmp qword ptr [PartyScopeNext+24]
stock:
    mov eax,168
    jmp qword ptr [PartyScopeOriginal+24]
PartyScopeRecord ENDP

; 99B300 / 99EC50. Leave BX at 169 for the saved TLS selector.
; R8W bounds the first lookup only and is reset on the next iteration.
EXTERN PartyTotalsOriginal:QWORD
EXTERN PartyTotalsAccept:QWORD
EXTERN PartyTotalsAdvance:QWORD
EXTERN PartyTotalsCompare:QWORD
PartyTotalsFilter PROC
    cmp si,170
    jb stock
    cmp si,191
    ja skip
    movzx edx,si
    call IsSecondParty
    test al,al
    jz skip
    mov r8d,191
    jmp qword ptr [PartyTotalsAccept]
skip:
    jmp qword ptr [PartyTotalsAdvance]
stock:
    jmp qword ptr [PartyTotalsOriginal]
PartyTotalsFilter ENDP

PartyTotalsLoop PROC
    inc si
    cmp si,169
    jne compareId
    inc si
compareId:
    cmp si,192
    jmp qword ptr [PartyTotalsCompare]
PartyTotalsLoop ENDP

; The three sites load ECX just before saving the TLS key in AX.
; Enable both second searches before allowing the two existence checks.
; The separate 99B7D0 caller uses a different participant source.
EXTERN EconomyReadNext:QWORD
EXTERN EconomyReadReturn:QWORD
ECONOMY_READ MACRO name, idx
LOCAL stock, admit
name PROC
    cmp ax,170
    jb stock
    cmp ax,191
    ja stock
    IF idx EQ 0
        mov rcx,[rsp+28h]
        cmp rcx,[EconomyReadReturn]
        je admit
        cmp rcx,[EconomyReadReturn+8]
        jne stock
    ELSEIF idx EQ 1
        mov rcx,[rsp+28h]
        cmp rcx,[EconomyReadReturn+16]
        jne stock
    ENDIF
admit:
    mov ecx,191
    jmp qword ptr [EconomyReadNext+idx*8]
stock:
    mov ecx,168
    jmp qword ptr [EconomyReadNext+idx*8]
name ENDP
ENDM
ECONOMY_READ EconomyReadExists, 0
ECONOMY_READ EconomyReadValue, 1
ECONOMY_READ EconomyReadSum, 2

; 75A210 / 75DAD0 +74. The stock clamp would classify new keys
; as Neutral. Reuse the caller's first home slot until the callback
; writes its WORD there. The native frame supplies aligned call space.
EXTERN UnlockSelectorOriginal:QWORD
EXTERN UnlockSelectorBranch:QWORD
UnlockSelectorProfile PROC
    cmp r9w,170
    jb stock
    cmp r9w,191
    ja stock
    mov [rbp+67h],r9d
    mov edx,r9d
    call SecondPartyRoute
    mov r9d,[rbp+67h]
    ; Missing profile ends iteration. The game selects the group key.
    mov eax,eax
    lea rdx,UnlockSelectorBranch
    jmp qword ptr [rdx+rax*8]
stock:
    jmp qword ptr [UnlockSelectorOriginal]
UnlockSelectorProfile ENDP

; 9BE380 / 9C1CD0 and 9BE2C0 / 9C1C10. Enable both follow-up
; lookups before the existence check and keep them through the last callback.
EXTERN UnlockQueryNext:QWORD
EXTERN UnlockQueryReturn:QWORD
UnlockQueryExists PROC
    cmp ax,170
    jb stock
    cmp ax,191
    ja stock
    mov rcx,[rsp+28h]
    cmp rcx,[UnlockQueryReturn]
    je admit
    cmp rcx,[UnlockQueryReturn+8]
    jne stock
admit:
    mov ecx,191
    jmp qword ptr [UnlockQueryNext]
stock:
    mov ecx,168
    jmp qword ptr [UnlockQueryNext]
UnlockQueryExists ENDP

UnlockQueryValue PROC
    mov eax,168
    cmp di,170
    jb resume
    cmp di,191
    ja resume
    mov eax,191
resume:
    jmp qword ptr [UnlockQueryNext+8]
UnlockQueryValue ENDP

; The change path reloads the same TLS key before the inlined lookup.
UnlockChangeValue PROC
    movzx r9d,word ptr [rcx+rdx]
    cmp r9w,170
    jb resume
    cmp r9w,191
    ja resume
    mov eax,191
resume:
    jmp qword ptr [UnlockQueryNext+16]
UnlockChangeValue ENDP

; 99A830 / 99E180. Snapshot the profile before changing TLS or inserting
; an empty owner. R15D is free until the factory choice. Keep 8 on the
; ordinary path because its cleanup flags use this exact value.
EXTERN EconomyCreateOriginal:QWORD
EXTERN EconomyCreateBranch:QWORD
EXTERN EconomyCreateCache:QWORD
EXTERN EconomyCreateDefaultsNext:QWORD
EXTERN EconomyCreateGuidNext:QWORD
EXTERN EconomyCreateGuidReturn:QWORD
EXTERN PurchaseGuidReturn:QWORD
EXTERN QuestBuyerGuidReturn:QWORD
EXTERN EconomyLoadOriginal:QWORD
EXTERN EconomyLoadBranch:QWORD
; On a missing component only. The saved WORD belongs to the manager
; frame and is the constructor argument even when no profile sets the flag.
EconomyLoadFactory PROC
    cmp dx,170
    jb stock
    cmp dx,191
    ja stock
    mov rcx,[EconomyCreateCache]
    mov rcx,[rcx]
    movzx edx,dx
    call IsSecondParty
    lea rdx,[rbp+6fh]
    test al,al
    jnz second
    jmp qword ptr [EconomyLoadBranch]
second:
    jmp qword ptr [EconomyLoadBranch+8]
stock:
    jmp qword ptr [EconomyLoadOriginal]
EconomyLoadFactory ENDP

EconomyCreateBegin PROC
    cmp r14w,170
    jb stock
    cmp r14w,191
    ja stock
    mov [rsp+20h],rcx
    mov rcx,[EconomyCreateCache]
    mov rcx,[rcx]
    movzx edx,r14w
    call SecondPartyRoute
    mov rcx,[rsp+20h]
    test eax,eax
    jz reject
    mov r15d,8
    cmp eax,2
    jne stock
    mov r15d,1
stock:
    jmp qword ptr [EconomyCreateOriginal]
reject:
    jmp qword ptr [EconomyCreateBranch]
EconomyCreateBegin ENDP

EconomyCreateFactory PROC
    cmp r14w,170
    jb stock
    cmp r14w,191
    ja stock
    lea rdx,[rbp+6fh]
    cmp r15d,1
    je second
    jmp qword ptr [EconomyCreateBranch+8]
second:
    jmp qword ptr [EconomyCreateBranch+16]
stock:
    jmp qword ptr [EconomyCreateOriginal+8]
EconomyCreateFactory ENDP

EconomyCreateDefaults PROC
    cmp r14w,170
    jb stock
    cmp r14w,191
    ja stock
    xor esi,esi
    cmp r15d,1
    sete sil
    jmp qword ptr [EconomyCreateDefaultsNext]
stock:
    jmp qword ptr [EconomyCreateOriginal+16]
EconomyCreateDefaults ENDP

; The shared GUID resolver must retain its stock bound for other callers.
EconomyCreateGuid PROC
    mov eax,168
    cmp dx,170
    jb done
    cmp dx,191
    ja done
    test rcx,rcx
    jz done
    mov rax,[rsp+28h]
    cmp rax,[EconomyCreateGuidReturn]
    je admit
    cmp rax,[PurchaseGuidReturn]
    je admit
    cmp rax,[QuestBuyerGuidReturn]
    mov eax,168
    jne done
admit:
    mov eax,191
done:
    jmp qword ptr [EconomyCreateGuidNext]
EconomyCreateGuid ENDP

; 2F4980, 2F60A0 and 2F6490 after their state-2 relationship check.
; The original GUID lookup still needs the cache and the real owner ID.
THIRD_GATE MACRO name, idx, ownerWord
LOCAL stock, reject, allow
name PROC
    cmp ownerWord,170
    jb stock
    cmp ownerWord,191
    ja stock
    sub rsp,30h
    mov [rsp+20h],rcx
    movzx edx,ownerWord
    mov [rsp+28h],edx
    call ThirdPartyRoute
    mov rcx,[rsp+20h]
    mov edx,[rsp+28h]
    add rsp,30h
    test eax,eax
    jz reject
    cmp eax,1
    je allow
    jmp qword ptr [ThirdCheck + 8*idx]
allow:
    jmp qword ptr [ThirdAllow + 8*idx]
reject:
    jmp qword ptr [ThirdReject + 8*idx]
stock:
    jmp qword ptr [ThirdOriginal + 8*idx]
name ENDP
ENDM
THIRD_GATE ThirdPartyArea,0,dx
THIRD_GATE ThirdPartyObject,1,bp
THIRD_GATE ThirdPartyNotify,2,dx

; CEE210 +1F0 and CF4AF0 +CF. Immediately after the owner getter,
; AX still holds the real ID and RBX the profile cache. Both callers
; already reserve call space and keep their live values in nonvolatiles.
PIRATE_GATE MACRO name, idx
LOCAL stock, skip
name PROC
    cmp ax,170
    jb stock
    cmp ax,191
    ja stock
    mov rcx,rbx
    movzx edx,ax
    mov r8d,idx
    call MatchesPirateProfile
    test al,al
    jz skip
    jmp qword ptr [PirateGateApply + 8*idx]
skip:
    jmp qword ptr [PirateGateSkip + 8*idx]
stock:
    jmp qword ptr [PirateGateOriginal + 8*idx]
name ENDP
ENDM
PIRATE_GATE WarFlagOrientation,0
PIRATE_GATE PirateOwnerAction,1
; The original WORD is in BX for listeners, DX for the four-step loop.
; RAX has already fallen back to 8. No volatile result survives the JNE.
VIRTUAL_CHECK MACRO name, idx, sourceWord
LOCAL stock
name PROC
    cmp sourceWord,170
    jb stock
    cmp sourceWord,191
    ja stock
    mov rcx,r8
    movzx edx,sourceWord
    call IsVirtualParticipant
    test al,al
    jmp qword ptr [VirtualNext + 8*idx]
stock:
    jmp qword ptr [VirtualOriginal + 8*idx]
name ENDP
ENDM
VIRTUAL_CHECK VirtualListener0,0,bx
VIRTUAL_CHECK VirtualListener1,1,bx
VIRTUAL_CHECK VirtualListener2,2,bx
VIRTUAL_CHECK VirtualListener3,3,bx
VIRTUAL_CHECK VirtualListener4,4,bx
VIRTUAL_CHECK VirtualLoop,5,dx

; 73C5C0 / 73FE80 +2B. Keep the frame and object across the helper
; in the two incoming argument slots above the original 28h allocation.
SecondPartyAppend PROC
    cmp r8w,170
    jb stock
    cmp r8w,191
    ja stock
    mov [rsp+30h],rcx
    mov [rsp+38h],rdx
    mov rcx,r9
    movzx edx,r8w
    call IsSecondParty
    mov rcx,[rsp+30h]
    mov rdx,[rsp+38h]
    test al,al
    jmp qword ptr [SecondPartyNext]
stock:
    jmp qword ptr [SecondPartyOriginal]
SecondPartyAppend ENDP

EXTERN SelectionOriginal:QWORD
EXTERN SelectProfile:PROC

; 27F3EC0 / 27F77A0 +1C5. For extra nodes choose the original
; Pirate, ThirdParty, append or advance arm from one stable row.
; The loop needs R8, R9, R10 and the signed ID in RDX across the call.
SelectionProfile PROC
    cmp dx,170
    jb stock
    cmp dx,191
    ja stock
    sub rsp,40h
    mov [rsp+20h],rdx
    mov [rsp+28h],r8
    mov [rsp+30h],r9
    mov [rsp+38h],r10
    mov rcx,r8
    call SelectProfile
    mov rdx,[rsp+20h]
    mov r8,[rsp+28h]
    mov r9,[rsp+30h]
    mov r10,[rsp+38h]
    add rsp,40h
    jmp rax
stock:
    jmp qword ptr [SelectionOriginal]
SelectionProfile ENDP

; 27F0F90 and 27F1420 +71. The first list element comes from TLS,
; before the builder groups the remaining nodes. CX is already saved.
; Both non-pirate row paths need the object in RCX. Skip missing rows
; without incrementing the output count in R13D.
EXTERN SelectionRowKind:PROC
EXTERN SelectionRowOriginal:QWORD
EXTERN SelectionRowBranch:QWORD
SELECTION_ROW MACRO name,idx
LOCAL stock
name PROC
    cmp cx,170
    jb stock
    cmp cx,191
    ja stock
    xchg rcx,rdx
    call SelectionRowKind
    mov eax,eax
    lea rdx,SelectionRowBranch+idx*32
    mov rcx,[r15]
    jmp qword ptr [rdx+rax*8]
stock:
    jmp qword ptr [SelectionRowOriginal+idx*8]
name ENDP
ENDM
SELECTION_ROW SelectionRowFirst, 0
SELECTION_ROW SelectionRowSecond, 1

; 27EE840 / 27F2120 +FE. Only the exclusion lookup groups IDs.
; The output still receives the original 40h-byte row. R11 is live
; even across the game's leaf lookup, including the skip path.
EXTERN SelectionGridOriginal:QWORD
EXTERN SelectionGridLookup:QWORD
EXTERN SelectionGridAdvance:QWORD
SelectionGridProfile PROC
    cmp cx,170
    jb stock
    cmp cx,191
    ja stock
    mov edx,ecx
    mov rcx,r13
    call SelectionRowKind
    mov r11,[rsp+88h]
    test eax,eax
    jz skip
    movzx ecx,word ptr [rsi+36h]
    cmp eax,3
    je lookup
    mov ecx,17 ; Pirate
    cmp eax,1
    je lookup
    mov ecx,16 ; ThirdParty
lookup:
    jmp qword ptr [SelectionGridLookup]
skip:
    jmp qword ptr [SelectionGridAdvance]
stock:
    jmp qword ptr [SelectionGridOriginal]
SelectionGridProfile ENDP

; 27ECD50 / 27F0630 +21F. DX is the participant, CX the independent
; key of the selected object. Keep the key for both store and compare.
EXTERN SelectionKeyOriginal:QWORD
EXTERN SelectionKeyStore:QWORD
EXTERN SelectionKeySkip:QWORD
SelectionKeyProfile PROC
    cmp dx,170
    jb stock
    cmp dx,191
    ja stock
    sub rsp,30h
    mov [rsp+20h],rcx
    mov rcx,r8
    call ThirdPartyRoute
    mov rcx,[rsp+20h]
    add rsp,30h
    cmp eax,1
    jne skip
    jmp qword ptr [SelectionKeyStore]
skip:
    jmp qword ptr [SelectionKeySkip]
stock:
    jmp qword ptr [SelectionKeyOriginal]
SelectionKeyProfile ENDP

; 27ED3C0 / 27F0CA0 +1C2. Filter the profile and set the bound
; together. R8W also controls the separate directory check at +214.
EXTERN SelectionDirectoryOriginal:QWORD
EXTERN SelectionDirectoryLookup:QWORD
EXTERN SelectionDirectorySkip:QWORD
EXTERN SelectionDirectoryGame:QWORD
SelectionDirectoryProfile PROC
    cmp si,170
    jb stock
    cmp si,191
    ja stock
    mov rcx,[rbp+70h]
    movzx edx,si
    call ThirdPartyRoute
    test eax,eax
    jz skip
    cmp eax,1
    je allow
    cmp byte ptr [rbp+678h],0
    jne skip
allow:
    ; The original +238 assumes a game whenever the second service
    ; exists. Validate the same snapshot before replacing the row count.
    mov rax,[SelectionDirectoryGame]
    mov rax,[rax]
    cmp rax,8
    jbe skip
    lea r14,[rax-8]
    xor edx,edx
    mov r8d,191
    jmp qword ptr [SelectionDirectoryLookup]
skip:
    jmp qword ptr [SelectionDirectorySkip]
stock:
    jmp qword ptr [SelectionDirectoryOriginal]
SelectionDirectoryProfile ENDP

; 6D556B4 / F72A27B. The pointer has already been appended.
; Recover the original WORD that the stock comparison clamps to zero.
EXTERN ThirdSetOriginal:QWORD
EXTERN ThirdSetInsert:QWORD
EXTERN ThirdSetDone:QWORD
ThirdSetProfile PROC
    cmp word ptr [rsp+40h],170
    jb stock
    cmp word ptr [rsp+40h],191
    ja stock
    movzx edx,word ptr [rsp+40h]
    call ThirdPartyRoute
    cmp eax,2
    je insertKey
    jmp qword ptr [ThirdSetDone]
insertKey:
    jmp qword ptr [ThirdSetInsert]
stock:
    jmp qword ptr [ThirdSetOriginal]
ThirdSetProfile ENDP

; D4D130 / D50AD0 +1CF. AX still holds the object's mode-zero
; owner. Restore RSI from the original split frame before the store.
EXTERN ThirdOwnerOriginal:QWORD
EXTERN ThirdOwnerStore:QWORD
ThirdOwnerProfile PROC
    cmp ax,170
    jb stock
    cmp ax,191
    ja stock
    movzx edx,ax
    mov rcx,rbx
    call ThirdPartyRoute
    mov rsi,[rsp+38h]
    cmp eax,2
    sete cl
    jmp qword ptr [ThirdOwnerStore]
stock:
    jmp qword ptr [ThirdOwnerOriginal]
ThirdOwnerProfile ENDP

; 243EC9A / 244264A. Only the ThirdParty arm resolves a GUID.
; Keep the exact owner returned in AX for the native profile lookup.
EXTERN ThirdActionOriginal:QWORD
EXTERN ThirdActionLookup:QWORD
EXTERN ThirdActionSkip:QWORD
ThirdActionProfile PROC
    cmp ax,170
    jb stock
    cmp ax,191
    ja stock
    sub rsp,30h
    mov [rsp+20h],ax
    movzx edx,ax
    call ThirdPartyRoute
    cmp eax,2
    movzx eax,word ptr [rsp+20h]
    lea rsp,[rsp+30h]
    je lookup
    jmp qword ptr [ThirdActionSkip]
lookup:
    jmp qword ptr [ThirdActionLookup]
stock:
    jmp qword ptr [ThirdActionOriginal]
ThirdActionProfile ENDP

; 2EE807B / 2EEB95B. Same-owner rows already bypassed both
; predicates. SelectionRowKind returns 2 only for non-pirate ThirdParty.
EXTERN ThirdAreaOriginal:QWORD
EXTERN ThirdAreaLookup:QWORD
EXTERN ThirdAreaSkip:QWORD
ThirdAreaProfile PROC
    cmp dx,170
    jb stock
    cmp dx,191
    ja stock
    sub rsp,30h
    mov [rsp+20h],rcx
    mov [rsp+28h],edx
    call SelectionRowKind
    mov rcx,[rsp+20h]
    mov edx,[rsp+28h]
    add rsp,30h
    cmp eax,2
    je lookup
    jmp qword ptr [ThirdAreaSkip]
lookup:
    jmp qword ptr [ThirdAreaLookup]
stock:
    jmp qword ptr [ThirdAreaOriginal]
ThirdAreaProfile ENDP

; CAF530 / CB2ED0 +130. Players already took the original shortcut.
; EDI keeps the full ID across the two profile tests and both callbacks.
EXTERN PartyDispatchOriginal:QWORD
EXTERN PartyDispatchAccept:QWORD
EXTERN PartyDispatchNext:QWORD
PartyDispatchProfile PROC
    cmp di,170
    jb stock
    cmp di,191
    ja stock
    mov rcx,r14
    mov edx,edi
    call MatchesPartyEvent
    test al,al
    jnz accept
    jmp qword ptr [PartyDispatchNext]
accept:
    jmp qword ptr [PartyDispatchAccept]
stock:
    jmp qword ptr [PartyDispatchOriginal]
PartyDispatchProfile ENDP

; 8B81A0 / 8BBAF0 +30A. Both party roles use the player maximum.
; Keep R14W for the individual lookup. The next hash reloads both bytes.
EXTERN StageRoleOriginal:QWORD
EXTERN StageRolePlayers:QWORD
EXTERN StageRoleIndividual:QWORD
StageRoleProfile PROC
    cmp r14w,170
    jb stock
    cmp r14w,191
    ja stock
    movzx edx,r14w
    call SelectionRowKind
    dec eax
    cmp eax,1
    jbe players
    jmp qword ptr [StageRoleIndividual]
players:
    jmp qword ptr [StageRolePlayers]
stock:
    jmp qword ptr [StageRoleOriginal]
StageRoleProfile ENDP
; 8B7310 / 8BAC60. Replace every use of the temporary presence bytes
; together. The original zero fill covers three QWORDs at RSP+40h.
; RAX and R15 are sign extended. Unsigned bounds also exclude negatives.
EXTERN FightPresenceNext:QWORD
FightMark PROC
    cmp rax,191
    ja skip
    cmp eax,169
    je skip
    bts qword ptr [rsp+40h],rax
skip:
    jmp qword ptr [FightPresenceNext]
FightMark ENDP

FightRead PROC
    xor ebp,ebp
    cmp r15,191
    ja done
    bt qword ptr [r13],r15
    setc bpl
done:
    jmp qword ptr [FightPresenceNext+8]
FightRead ENDP

; +243. Only marked keys enter the lookup. The leaf at +24E preserves
; ECX for the owner comparison at +253. Bit 169 is never set.
FightCandidate PROC
    mov ecx,191
    bt qword ptr [rsp+40h],rax
    setc dl
    test dl,dl
    jmp qword ptr [FightPresenceNext+16]
FightCandidate ENDP

FightLimit PROC
    cmp ebp,192
    jmp qword ptr [FightPresenceNext+24]
FightLimit ENDP

; Both exits require a successful FightRead on this unchanged R15.
FightClear PROC
    btr qword ptr [r13],r15
    jmp qword ptr [FightPresenceNext+32]
FightClear ENDP

FightRetain PROC
    xor ebp,ebp
    bt qword ptr [r13],r15
    setc bpl
    jmp qword ptr [FightPresenceNext+40]
FightRetain ENDP

; 261150 / 264440. Additional senders cannot be players. The loop
; keeps the two sender flags in its existing frame across recipients.
EXTERN SessionRoleOriginal:QWORD
EXTERN SessionRoleNext:QWORD
SessionRoleSender PROC
    cmp r13w,170
    jb stock
    cmp r13w,191
    ja stock
    mov edx,r13d
    call IsSecondParty
    movzx r9d,al
    xor r8d,r8d
    xor r10d,r10d
    jmp qword ptr [SessionRoleNext]
stock:
    jmp qword ptr [SessionRoleOriginal]
SessionRoleSender ENDP

SessionRoleRecipient PROC
    cmp r15w,170
    jb stock
    cmp r15w,191
    ja stock
    mov edx,r15d
    call IsSecondParty
    xor r10d,r10d
    mov r11,-1
    movzx r9d,byte ptr [rbp+4a8h]
    movzx r8d,byte ptr [rbp+4a0h]
    test al,al
    jmp qword ptr [SessionRoleNext+8]
stock:
    jmp qword ptr [SessionRoleOriginal+8]
SessionRoleRecipient ENDP

; 11834C0 / 1186E60. Mode 4 includes only pirates. Missing profiles
; cannot qualify by negation in other modes.
EXTERN PirateListOriginal:QWORD
EXTERN PirateListCopy:QWORD
EXTERN PirateListSkip:QWORD
PirateListOnly PROC
    cmp cx,170
    jb stock
    cmp cx,191
    ja stock
    mov r8d,1
    jmp PirateListTest
stock:
    jmp qword ptr [PirateListOriginal]
PirateListOnly ENDP

PirateListOther PROC
    cmp cx,170
    jb stock
    cmp cx,191
    ja stock
    xor r8d,r8d
    jmp PirateListTest
stock:
    jmp qword ptr [PirateListOriginal+8]
PirateListOther ENDP

PirateListTest PROC
    mov edx,ecx
    mov rcx,rdi
    call MatchesPirateProfile
    test al,al
    jz skip
    jmp qword ptr [PirateListCopy]
skip:
    jmp qword ptr [PirateListSkip]
PirateListTest ENDP
EXTERN ConditionRoleOriginal:QWORD
EXTERN ConditionRoleNext:QWORD
; 990AF0 / 994440 +81. R8 still carries the asset. The first
; outgoing stack argument is unused until after the property call.
ConditionAssetRole PROC
    cmp r14w,170
    jb stock
    cmp r14w,191
    ja stock
    mov [rsp+20h],r8
    mov edx,r14d
    call IsSecondParty
    movzx ebx,al
    mov r8,[rsp+20h]
    xor edx,edx
    jmp qword ptr [ConditionRoleNext]
stock:
    jmp qword ptr [ConditionRoleOriginal]
ConditionAssetRole ENDP

; 9967B0 / 99A100 +A5. Continue only on a known non-SecondParty.
ConditionScopeRole PROC
    cmp cx,170
    jb stock
    cmp cx,191
    ja stock
    xchg rcx,rdx
    call IsNonSecondOwner
    cmp al,1
    jmp qword ptr [ConditionRoleNext+8]
stock:
    jmp qword ptr [ConditionRoleOriginal+8]
ConditionScopeRole ENDP

; 9AD070 / 9B09C0 +DE. The skip path needs both constants on
; the next iteration. The WORD and value are already saved.
ConditionTreeRole PROC
    cmp dx,170
    jb stock
    cmp dx,191
    ja stock
    call IsSecondParty
    mov r8d,168
    mov r9d,8
    test al,al
    jmp qword ptr [ConditionRoleNext+16]
stock:
    jmp qword ptr [ConditionRoleOriginal+16]
ConditionTreeRole ENDP

; 27D6870 / 27DA150 +A6. An explicit extra filter must constrain
; stock rows too. Preserve the prior group check in AL on stock rows.
EXTERN ScopeListOriginal:QWORD
EXTERN ScopeListNext:QWORD
EXTERN ScopeListSkip:QWORD
ScopeListProfile PROC
    cmp word ptr [rsi+2ah],170
    jb owner
    cmp word ptr [rsi+2ah],191
    ja owner
    cmp di,word ptr [rsi+2ah]
    jne skip
owner:
    cmp di,170
    jb stock
    cmp di,191
    ja stock
    test al,al
    jz skip
    mov rcx,rdx
    movzx edx,di
    call ThirdPartyRoute
    cmp eax,1
    jne skip
    xor r8d,r8d
    mov r9d,168
    jmp qword ptr [ScopeListNext]
skip:
    jmp qword ptr [ScopeListSkip]
stock:
    jmp qword ptr [ScopeListOriginal]
ScopeListProfile ENDP

; 84E1E0 / 851B30 +12E. Preserve the same cache and owner for
; the first GUID lookup. The previous call's fifth argument is dead.
EXTERN ScopeStatusOriginal:QWORD
EXTERN ScopeStatusNext:QWORD
ScopeStatusProfile PROC
    cmp dx,170
    jb stock
    cmp dx,191
    ja stock
    mov [rsp+20h],rcx
    call ThirdPartyRoute
    mov rcx,[rsp+20h]
    movzx edx,word ptr [rdi]
    cmp eax,2
    sete al
    test al,al
    jmp qword ptr [ScopeStatusNext]
stock:
    jmp qword ptr [ScopeStatusOriginal]
ScopeStatusProfile ENDP

; 258DB60 / 25914D0 +DE4. AX already contains the fallback index.
; Recover the original owner from the saved row, then rebuild the setter target.
EXTERN ScopeDisplayOriginal:QWORD
EXTERN ScopeDisplayNext:QWORD
ScopeDisplayProfile PROC
    mov rdx,[rsp+68h]
    movzx edx,word ptr [rdx+4eh]
    cmp dx,170
    jb stock
    cmp dx,191
    ja stock
    mov rcx,r8
    call ThirdPartyRoute
    xor edx,edx
    cmp eax,2
    sete dl
    mov rcx,[r13+98h]
    add rcx,1528h
    jmp qword ptr [ScopeDisplayNext]
stock:
    jmp qword ptr [ScopeDisplayOriginal]
ScopeDisplayProfile ENDP

; The original branches test SecondParty. Preserve their polarity and
; separate player checks. These paths continue with nonvolatile inputs.
EXTERN TakeoverOriginal:QWORD
EXTERN TakeoverNext:QWORD
TAKEOVER_GATE MACRO name, idx, key, cache
LOCAL stock
name PROC
    cmp key,170
    jb stock
    cmp key,191
    ja stock
    mov rcx,cache
    movzx edx,key
    call IsSecondParty
    test al,al
    jmp qword ptr [TakeoverNext+8*idx]
stock:
    jmp qword ptr [TakeoverOriginal+8*idx]
name ENDP
ENDM

TAKEOVER_GATE ShareOwnerRole,0,r8w,rcx
TAKEOVER_GATE TakeoverOwnerRole,1,bx,rcx
TAKEOVER_GATE ChangedOwnerRole,2,<word ptr [rdi+4eh]>,rdx
TAKEOVER_GATE PriorOwnerRole,3,r14w,rsi
TAKEOVER_GATE DamageSourceRole,4,di,r8
TAKEOVER_GATE MilitaryShareRole,5,r14w,rcx
; 783760 +A3 follows the player shortcut. 7A8520 +18D still
; requires a player as the other party after the role check.
TAKEOVER_GATE AttractivenessOwnerRole,6,bx,rcx
TAKEOVER_GATE PreviousOwnerRole,7,r15w,r14
; 1459D70 +373. DI already differs from the current owner.
TAKEOVER_GATE OtherOwnerRole,8,di,r14

; 853210 / 856B60 +5B. The callback still needs the participant
; object and the high key byte for the two-byte hash lookup.
EXTERN CallbackRoleOriginal:QWORD
EXTERN CallbackRoleNext:QWORD
ParticipantCallbackRole PROC
    cmp bx,170
    jb stock
    cmp bx,191
    ja stock
    sub rsp,30h
    mov [rsp+20h],r8
    movzx edx,bx
    call IsSecondParty
    mov r8,[rsp+20h]
    add rsp,30h
    movzx r9d,bx
    shr r9w,8
    test al,al
    jmp qword ptr [CallbackRoleNext]
stock:
    jmp qword ptr [CallbackRoleOriginal]
ParticipantCallbackRole ENDP

; 8563B0 / 859D00 +F9. Only a present non-SecondParty row
; may reach the state-3 test. The tree search reuses the key address.
EXTERN StateRowOriginal:QWORD
EXTERN StateRowNext:QWORD
StateRowRole PROC
    cmp word ptr [rdx],170
    jb stock
    cmp word ptr [rdx],191
    ja stock
    mov rcx,r14
    movzx edx,word ptr [rdx]
    call IsNonSecondOwner
    lea rdx,[rbx+10h]
    cmp al,1
    jmp qword ptr [StateRowNext]
stock:
    jmp qword ptr [StateRowOriginal]
StateRowRole ENDP

; 88C630 / 88FF80 +1D0. Both the skip and the dispatch path need
; the row loop state. CL is false for every extra participant.
EXTERN IteratedRoleOriginal:QWORD
EXTERN IteratedRoleNext:QWORD
IteratedPartyRole PROC
    cmp dx,170
    jb stock
    cmp dx,191
    ja stock
    sub rsp,40h
    mov [rsp+20h],r8
    mov [rsp+28h],r9
    mov [rsp+30h],r10
    mov [rsp+38h],r11
    mov rcx,r10
    call IsSecondParty
    movzx r12d,al
    mov r8,[rsp+20h]
    mov r9,[rsp+28h]
    mov r10,[rsp+30h]
    mov r11,[rsp+38h]
    add rsp,40h
    movsx rdx,word ptr [r13]
    xor ecx,ecx
    jmp qword ptr [IteratedRoleNext]
stock:
    jmp qword ptr [IteratedRoleOriginal]
IteratedPartyRole ENDP

; D8BD60 / D8F700 +143. The stack key is the area owner.
; RAX already points at the fallback index for extra participants.
EXTERN DropAreaOriginal:QWORD
EXTERN DropAreaNext:QWORD
DropAreaRole PROC
    cmp word ptr [rsp+40h],170
    jb stock
    cmp word ptr [rsp+40h],191
    ja stock
    mov rcx,rdi
    movzx edx,word ptr [rsp+40h]
    call IsSecondParty
    movzx r14d,al
    jmp qword ptr [DropAreaNext]
stock:
    jmp qword ptr [DropAreaOriginal]
DropAreaRole ENDP

; D8E960 / D92300 +5C checks the source, not the area owner.
; DX and R9W are inputs to the following validation.
EXTERN DropSourceOriginal:QWORD
EXTERN DropSourceNext:QWORD
DropSourceRole PROC
    cmp cx,170
    jb stock
    cmp cx,191
    ja stock
    sub rsp,30h
    mov [rsp+20h],rdx
    mov [rsp+28h],r9
    movzx edx,cx
    mov rcx,r8
    call IsSecondParty
    mov rdx,[rsp+20h]
    mov r9,[rsp+28h]
    add rsp,30h
    test al,al
    jmp qword ptr [DropSourceNext]
stock:
    jmp qword ptr [DropSourceOriginal]
DropSourceRole ENDP

; DB0E30 / DB47D0 +51. Missing profiles take the same reset exit
; as SecondParty owners. Only a known inverse match continues.
EXTERN ObjectRoleOriginal:QWORD
EXTERN ObjectRoleNext:QWORD
ObjectOwnerRole PROC
    cmp word ptr [rbx+14h],170
    jb stock
    cmp word ptr [rbx+14h],191
    ja stock
    mov rcx,rdx
    movzx edx,word ptr [rbx+14h]
    call IsNonSecondOwner
    cmp al,1
    jmp qword ptr [ObjectRoleNext]
stock:
    jmp qword ptr [ObjectRoleOriginal]
ObjectOwnerRole ENDP

; DBD680 / DC1020 +122. The selected owner becomes the
; diplomacy lookup key at +155. The player shortcut stays intact.
EXTERN ListRoleOriginal:QWORD
EXTERN ListRoleNext:QWORD
ListOwnerRole PROC
    cmp dx,170
    jb stock
    cmp dx,191
    ja stock
    call IsSecondParty
    movsx rdx,word ptr [rdi+66h]
    test al,al
    jmp qword ptr [ListRoleNext]
stock:
    jmp qword ptr [ListRoleOriginal]
ListOwnerRole ENDP

; CF0AA0 +28E. AX still holds the owner before the original
; sign extension replaces it with the fallback index.
EXTERN EventRoleOriginal:QWORD
EXTERN EventRoleNext:QWORD
EventFlagRole PROC
    cmp ax,170
    jb stock
    cmp ax,191
    ja stock
    mov rcx,rdi
    movzx edx,ax
    call IsSecondParty
    movzx r14d,r14b
    test al,al
    jmp qword ptr [EventRoleNext]
stock:
    jmp qword ptr [EventRoleOriginal]
EventFlagRole ENDP

; E406D0 +8E. Rebuild the zero and original amount for the absolute
; difference check. The other participant is still restricted to players.
EventAmountRole PROC
    cmp cx,170
    jb stock
    cmp cx,191
    ja stock
    sub rsp,30h
    mov [rsp+20h],r8
    xchg rcx,rdx
    call IsSecondParty
    mov r8,[rsp+20h]
    add rsp,30h
    xorps xmm0,xmm0
    movaps xmm3,xmm6
    test al,al
    jmp qword ptr [EventRoleNext+8]
stock:
    jmp qword ptr [EventRoleOriginal+8]
EventAmountRole ENDP

; E549D0 +AD. The fallback constant is also stored at RSP+84h.
EventRecordRole PROC
    cmp bp,170
    jb stock
    cmp bp,191
    ja stock
    movzx edx,bp
    call IsSecondParty
    mov r8d,8
    test al,al
    jmp qword ptr [EventRoleNext+16]
stock:
    jmp qword ptr [EventRoleOriginal+16]
EventRecordRole ENDP

; 2416870 / 241A220 +174. Keep the game and area owner for
; the asset path. Missing profiles use the original default code.
EXTERN AreaCodeOriginal:QWORD
EXTERN AreaCodeNext:QWORD
EXTERN AreaCodeDefault:QWORD
AreaCodeRole PROC
    cmp r9w,170
    jb stock
    cmp r9w,191
    ja stock
    sub rsp,30h
    mov [rsp+20h],r9
    mov [rsp+28h],r10
    mov rcx,rbx
    movzx edx,r9w
    call SecondPartyRoute
    mov r9,[rsp+20h]
    mov r10,[rsp+28h]
    add rsp,30h
    test eax,eax
    jz unknown
    cmp eax,1
    jmp qword ptr [AreaCodeNext]
unknown:
    jmp qword ptr [AreaCodeDefault]
stock:
    jmp qword ptr [AreaCodeOriginal]
AreaCodeRole ENDP

; The pirate owner takes a separate exit before the share checks.
EXTERN MilitaryPirateOriginal:QWORD
EXTERN MilitaryPirateNext:QWORD
MilitaryPirateRole PROC
    cmp di,170
    jb stock
    cmp di,191
    ja stock
    movzx edx,di
    mov r8d,1
    call MatchesPirateProfile
    test al,al
    jmp qword ptr [MilitaryPirateNext]
stock:
    jmp qword ptr [MilitaryPirateOriginal]
MilitaryPirateRole ENDP

; 1178D50 / 117C6F0 +466. Keep the template and its key for
; both the allowed path and the explicit participant set lookup.
EXTERN IslandRoleOriginal:QWORD
EXTERN IslandRoleNext:QWORD
IslandTemplateRole PROC
    cmp dx,170
    jb stock
    cmp dx,191
    ja stock
    mov [rsp+20h],r10
    call IsSecondParty
    mov r10,[rsp+20h]
    movzx edx,word ptr [rbp+798h]
    xor r9d,r9d ; high byte of every extra ID
    test al,al
    jmp qword ptr [IslandRoleNext]
stock:
    jmp qword ptr [IslandRoleOriginal]
IslandTemplateRole ENDP

; F67600 / F6AFA0 +690. The player test still consumes ECX
; when the current viewer is not a SecondParty.
EXTERN RewardRoleOriginal:QWORD
EXTERN RewardRoleNext:QWORD
RewardViewerRole PROC
    cmp cx,170
    jb stock
    cmp cx,191
    ja stock
    xchg rcx,rdx
    call IsSecondParty
    movzx ecx,word ptr [r12+r13]
    test al,al
    jmp qword ptr [RewardRoleNext]
stock:
    jmp qword ptr [RewardRoleOriginal]
RewardViewerRole ENDP

; E31B90 / E35530. Install the +185 flag gate before widening
; the +79 check. Remove in reverse order after all lists have drained.
RelationAdmit PROC
    cmp di,170
    jb stock
    cmp di,191
    ja stock
    jmp qword ptr [RelationLookup]
stock:
    jmp qword ptr [RelationAdmitOriginal]
RelationAdmit ENDP

; The original flag access uses RDI directly, without a second limit.
; The original frame already has shadow space. RDI, RSI and RBX survive.
RelationProfile PROC
    cmp di,170
    jb stock
    cmp di,191
    ja skip
    mov rcx,rax
    movzx edx,di
    call IsSecondParty
    test al,al
    jz skip
    jmp qword ptr [RelationCheck]
skip:
    jmp qword ptr [RelationAdvance]
stock:
    jmp qword ptr [RelationProfileOriginal]
RelationProfile ENDP

EXTERN RosterOriginal:QWORD
EXTERN RosterBranch:QWORD
; 9B75D0 / 9BAF20 +D9. DX is the original key, RAX the stock
; fallback. Preserve the loop's cache, image base, bound and Neutral.
RosterProfile PROC
    cmp dx,169
    jb stock
    je skip
    cmp dx,191
    ja skip
    sub rsp,40h
    mov [rsp+20h],r8
    mov [rsp+28h],r9
    mov [rsp+30h],r10
    mov [rsp+38h],r11
    mov rcx,r8
    call IsSecondParty
    mov r8,[rsp+20h]
    mov r9,[rsp+28h]
    mov r10,[rsp+30h]
    mov r11,[rsp+38h]
    add rsp,40h
    test al,al
    jmp qword ptr [RosterBranch]
skip:
    xor eax,eax
    jmp qword ptr [RosterBranch]
stock:
    jmp qword ptr [RosterOriginal]
RosterProfile ENDP
; 9B7240 / 9BAB90 +28. The key is already saved on the stack.
; Both the sorted owner and directory must exist for the lookup.
ProgressParticipant PROC
    cmp cx,170
    jb stock
    cmp cx,191
    ja stock
    test rbx,rbx
    jz stock
    jmp qword ptr [ProgressLookup]
stock:
    jmp qword ptr [ProgressOriginal]
ProgressParticipant ENDP

; 9A82E0 / 9ABC30 +C6. Missing components return FFFF. Never use
; an invalid extra level as a signed index into the six incident rows.
IncidentProgress PROC
    cmp bx,170
    jb stock
    cmp bx,191
    ja stock
    cmp ax,6
    jb stock
    jmp qword ptr [IncidentAdvance]
stock:
    jmp qword ptr [IncidentProgressOriginal]
IncidentProgress ENDP

; SeasonEffects +197h replaces INC R14W / MOV EAX,169. The first
; iteration always starts at zero. Skip the reserved bit even if set.
EXTERN SeasonCompare:QWORD
SeasonNext PROC
    inc r14w
    cmp r14w,169
    jne seasonLimit
    inc r14w
seasonLimit:
    mov eax,192
    jmp qword ptr [SeasonCompare]
SeasonNext ENDP

; The UI uses a sign-extended TLS WORD. Keep the original unsigned JAE
; and its error path for the reserved value, negatives and overflow.
EXTERN SeasonBranch:QWORD
SeasonUiLimit PROC
    cmp rdx,169
    je seasonChecked
    cmp rdx,192
seasonChecked:
    jmp qword ptr [SeasonBranch]
SeasonUiLimit ENDP
; After 169 stock vectors RSI points to Region+1108h. A failed
; property lookup reaches the same instruction with RSI zero.
EXTERN CollectCityNames:PROC
EXTERN CityNextRegion:QWORD
CityCollect PROC
    test rsi,rsi
    jz cityAdvance
    lea rdx,[rsi-1108h]
    mov rcx,rbp
    call CollectCityNames
cityAdvance:
    jmp qword ptr [CityNextRegion]
CityCollect ENDP

; The stock loop ends at 169. Reuse its body for nonempty additional
; rows, including the original shuffle and counter initialization.
EXTERN NextCityAssignment:PROC
EXTERN CityAssignStock:QWORD
EXTERN CityAssignRow:QWORD
CityAssign PROC
    cmp esi,169
    jb cityStock
    mov rcx,r15
    mov edx,esi
    call NextCityAssignment
    test rax,rax
    jz cityStock
    movzx esi,word ptr [rax+10h]
    mov [rbp+77h],si
    ; The original body reads only [RDI+130h] and [RDI+138h].
    lea rdi,[rax-130h]
    jmp qword ptr [CityAssignRow]
cityStock:
    jmp qword ptr [CityAssignStock]
CityAssign ENDP

; Mode 3 already reserves the outgoing shadow space for the sound call.
EXTERN MusicNext:QWORD
EXTERN MusicChoice:PROC
MusicRead PROC
    cmp rax,169
    jb vanilla
    mov rcx,rbx
    movzx edx,ax
    call MusicChoice
    mov edx,[rbx+33ch]
    mov r8d,eax
    jmp qword ptr [MusicNext]
vanilla:
    mov r8d,[rbx+rax*4+98h]
    jmp qword ptr [MusicNext]
MusicRead ENDP

; After the stock loop RDI points to property+33Ch and EBX is 169.
; Keep one snapshot in the now unused nonvolatile RDI. Reuse the
; original insert call and its stack/unwind context for every extra key.
EXTERN MusicMapNext:QWORD
EXTERN MusicMapInsert:QWORD
EXTERN MusicBits:PROC
MusicExtend PROC
    cmp ebx,169
    jne musicPending
    lea rcx,[rdi-33ch]
    call MusicBits
    mov edi,eax
musicPending:
    bsf ebx,edi
    jz musicDone
    btr edi,ebx
    add ebx,170
    sub rdi,4 ; original loop increments RDI before testing EBX
    lea r8,[rsp+48h]
    jmp qword ptr [MusicMapInsert]
musicDone:
    mov rbx,[rsp+40h]
    jmp qword ptr [MusicMapNext]
MusicExtend ENDP

; The two lookups each require a game, a directory and an active participant.
; Leave the subsequent unsigned comparisons in place, including the hole at 169.
EXTERN ReputationActorNext:QWORD
EXTERN ReputationTargetNext:QWORD
EXTERN ReputationActionReturn:QWORD
ReputationActor PROC
    mov eax,168
    test rbx,rbx
    jz actorDone
    cmp r14w,170
    jb actorDone
    mov eax,191
actorDone:
    jmp qword ptr [ReputationActorNext]
ReputationActor ENDP

; Only the XML action is audited. Seven pushes and 230h local bytes.
ReputationTarget PROC
    mov eax,168
    test rbx,rbx
    jz targetDone
    cmp si,170
    jb targetDone
    mov rax,[rsp+268h]
    cmp rax,[ReputationActionReturn]
    mov eax,168
    jne targetDone
    mov eax,191
targetDone:
    jmp qword ptr [ReputationTargetNext]
ReputationTarget ENDP

; Accept only the nested calls from the same action. Check each immediate
; return before reading a parent frame. The original CMP AX,CX follows.
EXTERN ReputationCoreNext:QWORD
EXTERN ReputationCoreReturn:QWORD
REP_OWNER MACRO name, idx, game, parentOffset
LOCAL done, stock
name PROC
IF idx EQ 0
    mov word ptr [rsp+50h],ax
ELSEIF idx EQ 1
    mov ecx,168
ELSE
    mov word ptr [rsp+68h],ax
ENDIF
    cmp ax,170
    jb done
    test game,game
    jz done
IF idx NE 0
    mov rcx,[rsp+parentOffset-8]
    cmp rcx,[ReputationCoreReturn+8*idx]
    jne stock
ENDIF
    mov rcx,[rsp+parentOffset+48h]
    cmp rcx,[ReputationCoreReturn]
    jne stock
    mov rcx,[rsp+parentOffset+2b8h]
    cmp rcx,[ReputationActionReturn]
    jne stock
    mov ecx,191
    jmp done
stock:
    mov ecx,168
done:
    jmp qword ptr [ReputationCoreNext+8*idx]
name ENDP
ENDM
REP_OWNER ReputationWrite,0,rsi,0
REP_OWNER ReputationClock,1,rdi,40h
REP_OWNER ReputationDelta,2,rbx,50h

EXTERN DiplomaticNext:QWORD
EXTERN DiplomaticFind:QWORD
; Both unsigned bounds use R14W. The target hole is checked below
; after the native source lookup, before logging or any action.
DiplomaticRoles PROC
    mov r14d,168
    cmp di,169
    je rolesDone
    mov r14d,191
rolesDone:
    jmp qword ptr [DiplomaticNext]
DiplomaticRoles ENDP

; The original mode-1 eligibility check can dereference a missing
; relationship. For a new participant require the forward key first.
DiplomaticRelation PROC
    mov r15,[rax+10h]
    test r15,r15
    jz relationDone
    cmp si,169
    je relationAbsent
    ja requireRelation
    cmp di,170
    jb relationReady
requireRelation:
    cmp qword ptr [r15+18h],0
    je relationAbsent
    mov rcx,r15
    movzx edx,si
    call qword ptr [DiplomaticFind]
    test rax,rax
    jnz relationReady
relationAbsent:
    xor r15d,r15d
relationReady:
    test r15,r15
relationDone:
    jmp qword ptr [DiplomaticNext+8]
DiplomaticRelation ENDP

EXTERN DiplomaticDecisionNext:QWORD
; Both lookups compare against R12W. Keep the original bound if
; either WORD is the reserved role, even for an extra counterpart.
DiplomaticDecision PROC
    mov r12d,168
    cmp ax,169
    je decisionReady
    cmp word ptr [r14+2],169
    je decisionReady
    mov r12d,191
decisionReady:
    jmp qword ptr [DiplomaticDecisionNext]
DiplomaticDecision ENDP

EXTERN DiplomaticPeerNext:QWORD
; ExecuteNegotiation resolves the same peer again for a new counteroffer.
; Preserve the separate native failure paths and the reserved WORD.
DIPLOMATIC_PEER MACRO name,idx,role,limitReg
LOCAL ready
name PROC
    mov limitReg,168
    cmp role,169
    je ready
    mov limitReg,191
ready:
    jmp qword ptr [DiplomaticPeerNext+8*idx]
name ENDP
ENDM
DIPLOMATIC_PEER DiplomaticExecutePeer,0,dx,eax
DIPLOMATIC_PEER DiplomaticCounterPeer,1,ax,ecx
EXTERN SessionViewNext:QWORD
; Only stock IDs have a checkbox in the create list. The session row
; still needs the full sign-extended key. TEST R14,R14 replaces flags.
SessionViewMark PROC
    cmp r15,168
    ja viewRow
    mov byte ptr [rbp+r15+1F0h],1
viewRow:
    jmp qword ptr [SessionViewNext]
SessionViewMark ENDP
END
