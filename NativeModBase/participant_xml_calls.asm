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
EXTERN QuestBuyerFallbackOriginal:QWORD
EXTERN QuestBuyerWrite:QWORD
; Both exhausted loops keep the token at RSP+20h and select R12W.
; Resume separately at XOR EBX,EBX (Computer) or XOR ESI,ESI (quest).
INLINE_ID MACRO name, original, resume
LOCAL stock
name PROC
    lea rcx,[rsp+20h]
    call ExtraProfileToken
    test ax,ax
    jz stock
    movzx r12d,ax
    jmp qword ptr [resume]
stock:
    jmp qword ptr [original]
name ENDP
ENDM
INLINE_ID ComputerFallback, ComputerFallbackOriginal, ComputerWrite
INLINE_ID QuestBuyerFallback, QuestBuyerFallbackOriginal, QuestBuyerWrite
END
