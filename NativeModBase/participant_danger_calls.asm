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
END
