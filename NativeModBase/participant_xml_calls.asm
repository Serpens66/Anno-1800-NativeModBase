option casemap:none
EXTERN ExtraProfileToken:PROC
EXTERN ProfileFallbackOriginal:QWORD
EXTERN ProfileWrite:QWORD
.code
; Enter only after the inline ParticipantID loop exhausted its stock names.
; The original reloads R14, then writes R13W at +2C.
ProfileFallback PROC
    lea rcx,[rbp-38h]
    call ExtraProfileToken
    test ax,ax
    jz stock
    movzx r13d,ax
    jmp qword ptr [ProfileWrite]
stock:
    jmp qword ptr [ProfileFallbackOriginal]
ProfileFallback ENDP

EXTERN ComputerFallbackOriginal:QWORD
EXTERN ComputerWrite:QWORD
; Computer has its own inline loop and a different inherited default.
; On success rejoin at XOR EBX,EBX before the ID and logo writes.
ComputerFallback PROC
    lea rcx,[rsp+20h]
    call ExtraProfileToken
    test ax,ax
    jz stock
    movzx r12d,ax
    jmp qword ptr [ComputerWrite]
stock:
    jmp qword ptr [ComputerFallbackOriginal]
ComputerFallback ENDP
END
