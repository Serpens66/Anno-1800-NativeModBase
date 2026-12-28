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
END
