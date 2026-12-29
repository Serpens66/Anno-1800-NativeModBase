option casemap:none

EXTERN ProfileAdmitOriginal:QWORD
EXTERN ProfileFlagOriginal:QWORD
EXTERN ProfileAdvance:QWORD
EXTERN ProfileSlot:PROC

.code
; The original caller has aligned RSP and 32 bytes of outgoing argument space.
; Stock IDs retain the Human0 check. Reject the restore sentinel before insert.
ProfileAdmit PROC
    cmp r14w,169
    jb stock
    je skip
    mov rcx,rsi
    movzx edx,r14w
    xor r8d,r8d
    call ProfileSlot
    test rax,rax
    jz skip
    ; A valid extra is nonzero. The original does not consume RAX on that arm.
stock:
    jmp qword ptr [ProfileAdmitOriginal]
skip:
    jmp qword ptr [ProfileAdvance]
ProfileAdmit ENDP

; The original completed the GUID append and restored RSI. Only RBX is changed.
; Four indexed stores and the Pirate property query still run in the image.
ProfileFlag PROC
    cmp r14w,169
    jb stock
    mov rcx,rsi
    movzx edx,r14w
    mov r8d,1
    call ProfileSlot
    test rax,rax
    jz skip
    lea rbx,[rax-0fc0h]
stock:
    jmp qword ptr [ProfileFlagOriginal]
skip:
    jmp qword ptr [ProfileAdvance]
ProfileFlag ENDP

; The candidate vector still spills at 169 entries. Extend only the
; source iterator and never visit the scope restore sentinel.
IFDEF NMB_ENUM_CANDIDATES_TRIAL
EXTERN CandidatePublished:PROC
ENDIF
ADVANCE_PROFILE MACRO procName, ordinal, again, finished
    LOCAL candidateLimit, candidateMore, candidateEnd
    EXTERN again:QWORD
    EXTERN finished:QWORD
procName PROC
    cmp ordinal,169
    jne candidateLimit
    inc ordinal
candidateLimit:
    cmp ordinal,192
    jge candidateEnd
IFDEF NMB_ENUM_CANDIDATES_TRIAL
    ; A failed rebuild can leave GUIDs in the old native lists. Both
    ; loops have outgoing argument space and no live volatile registers.
    cmp ordinal,170
    jb candidateMore
    mov ecx,ordinal
    call CandidatePublished
    test al,al
    jnz candidateMore
    inc ordinal
    jmp candidateLimit
ELSE
    jmp candidateMore
ENDIF
candidateEnd:
    jmp qword ptr [finished]
candidateMore:
    jmp qword ptr [again]
procName ENDP
ENDM

ADVANCE_PROFILE CandidateNext, ebp, CandidateLoop, CandidateDone
ADVANCE_PROFILE SessionCandidateNext, r14d, SessionCandidateLoop, SessionCandidateDone
END
