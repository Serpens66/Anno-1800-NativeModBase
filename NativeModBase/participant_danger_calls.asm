option casemap:none
EXTERN DangerOriginal:QWORD
EXTERN DangerNext:QWORD
EXTERN DangerReturn:QWORD
.code
; Only the two participant-keyed layers. The shared fallback key is separate.
DangerLayer PROC
    cmp bx,170
    jb stock
    cmp bx,191
    ja stock
    mov eax,191
    jmp qword ptr [DangerNext]
stock:
    jmp qword ptr [DangerOriginal]
DangerLayer ENDP
DangerRead PROC
    cmp rbx,170
    jb stock
    cmp rbx,192
    jmp qword ptr [DangerNext+8]
stock:
    jmp qword ptr [DangerOriginal+8]
DangerRead ENDP
; At +0B the only stack adjustment is sub rsp,28h.
DangerWrite PROC
    cmp rdx,170
    jb stock
    mov rax,[rsp+28h]
    cmp rax,[DangerReturn]
    jne stock
    cmp rdx,192
    jmp qword ptr [DangerNext+16]
stock:
    jmp qword ptr [DangerOriginal+16]
DangerWrite ENDP

; 106B8D0 / 106F270 +8A. DI holds the resolved owner for both layers.
EXTERN GridOriginal:QWORD
EXTERN GridNext:QWORD
GridLayer PROC
    cmp di,170
    jb stock
    cmp di,191
    ja stock
    mov r14d,191
    jmp qword ptr [GridNext]
stock:
    jmp qword ptr [GridOriginal]
GridLayer ENDP

; CFB3D0 / CFED70 direct selector, group budget and scoped source lookup.
EXTERN ThreatOriginal:QWORD
EXTERN ThreatNext:QWORD
EXTERN ThreatReturn:QWORD
EXTERN PartyRemovalReturn:QWORD
EXTERN PartyValueReturn:QWORD
EXTERN MilitaryReturn:QWORD
EXTERN DiplomaticSourceReturn:QWORD
EXTERN AreaOwnerReturn:QWORD
EXTERN AreaCodeReturn:QWORD
EXTERN PurchaseReturn:QWORD
EXTERN NegotiationReturns:QWORD
EXTERN NegotiationOriginal:QWORD
EXTERN NegotiationLookup:QWORD
ThreatSelector PROC
    movzx eax,word ptr [rsp+0f0h]
    cmp ax,169
    jb stock
    je invalid
    cmp ax,0ffffh
    je stock
    cmp ax,191
    ja invalid
    mov ecx,191
    jmp qword ptr [ThreatNext]
invalid:
    jmp qword ptr [ThreatNext+8]
stock:
    jmp qword ptr [ThreatOriginal]
ThreatSelector ENDP
ThreatCount PROC
    mov dword ptr [rsp+20h],191
    jmp qword ptr [ThreatNext+16]
ThreatCount ENDP
ThreatSource PROC
    cmp dx,170
    jb stock
    cmp dx,191
    ja stock
    mov rax,[rsp+48h]
    cmp rax,[ThreatReturn]
    je admit
    ; 1080BD1 / 1084571 checks whether the existing relationship
    ; vetoes removal. Do not widen unrelated callers or a null game.
    cmp rax,[PartyRemovalReturn]
    je requireGame
    ; E3094D / E342ED reads the action 15 source's timed peer rows.
    cmp rax,[PartyValueReturn]
    je requireGame
    ; B147B0 / B18150. Positive share component and area key.
    cmp rax,[MilitaryReturn+8]
    je requireGame
    cmp rax,[MilitaryReturn+16]
    je requireGame
    ; 2416870 / 241A220 +18D. Resolve the area owner for its asset.
    cmp rax,[AreaCodeReturn]
    je requireGame
    ; ActionExecuteDiplomaticAction checks the component and the relation.
    cmp rax,[DiplomaticSourceReturn]
    je requireGame
    ; Current area panel, portrait and profile label. All accept a
    ; missing owner. Other requests still use the original bound.
    cmp rax,[AreaOwnerReturn]
    je requireGame
    cmp rax,[AreaOwnerReturn+8]
    je requireGame
    cmp rax,[AreaOwnerReturn+16]
    je requireGame
    cmp rax,[AreaOwnerReturn+24]
    je requireGame
    ; DAC980 / DB0320 +A5 checks the returned buyer before use.
    cmp rax,[PurchaseReturn]
    je requireGame
    cmp rax,[NegotiationReturns]
    je requireGame
    cmp rax,[NegotiationReturns+8]
    jne stock
requireGame:
    test rcx,rcx
    jz stock
admit:
    mov eax,191
    jmp qword ptr [ThreatNext+24]
stock:
    jmp qword ptr [ThreatOriginal+16]
ThreatSource ENDP

; 10CC050 / 10CF9F0. The entry may have different IDs from the
; message header. Preserve both key slots and the stock lookup order.
NegotiationSource PROC
    cmp ax,170
    jb stock
    cmp ax,191
    ja stock
    test rbx,rbx
    jz stock
    jmp qword ptr [NegotiationLookup]
stock:
    jmp qword ptr [NegotiationOriginal]
NegotiationSource ENDP

NegotiationTarget PROC
    cmp r15w,170
    jb stock
    cmp r15w,191
    ja stock
    test rsi,rsi
    jz stock
    jmp qword ptr [NegotiationLookup+8]
stock:
    jmp qword ptr [NegotiationOriginal+8]
NegotiationTarget ENDP

; 10D28F0 / 10D6290 walks the owner's links and resolves the reverse
; relationship on each peer. Keep R12W at 168 throughout the loop.
EXTERN NegotiationRefreshNext:QWORD
EXTERN NegotiationRefreshOriginal:QWORD
NegotiationRefreshOwner PROC
    cmp dx,170
    jb stock
    cmp dx,191
    ja stock
    test rbx,rbx
    jz stock
    jmp qword ptr [NegotiationRefreshNext]
stock:
    jmp qword ptr [NegotiationRefreshOriginal]
NegotiationRefreshOwner ENDP

NegotiationRefreshPeer PROC
    cmp r9w,170
    jb stock
    cmp r9w,191
    ja stock
    test rax,rax
    jz stock
    jmp qword ptr [NegotiationRefreshNext+8]
stock:
    jmp qword ptr [NegotiationRefreshOriginal+8]
NegotiationRefreshPeer ENDP
END
