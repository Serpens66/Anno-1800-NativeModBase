option casemap:none
EXTERN VirtualOriginal:QWORD
EXTERN VirtualNext:QWORD
EXTERN IsVirtualParticipant:PROC
EXTERN SecondPartyOriginal:QWORD
EXTERN SecondPartyNext:QWORD
EXTERN IsSecondParty:PROC
EXTERN SelectionOriginal:QWORD
EXTERN SelectProfile:PROC
EXTERN RelationAdmitOriginal:QWORD
EXTERN RelationProfileOriginal:QWORD
EXTERN RelationLookup:QWORD
EXTERN RelationCheck:QWORD
EXTERN RelationAdvance:QWORD
.code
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
END
