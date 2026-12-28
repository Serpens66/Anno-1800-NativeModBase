option casemap:none
EXTERN VirtualOriginal:QWORD
EXTERN VirtualNext:QWORD
EXTERN IsVirtualParticipant:PROC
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
END
