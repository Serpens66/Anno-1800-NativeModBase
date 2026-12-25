option casemap:none
EXTERN GateOriginal:QWORD
EXTERN GateAccepted:QWORD
EXTERN ProjectRow:PROC

.code
; Isolated-image test only. Enter after Region resolution at CMP reg,7.
; RSP is aligned at all ten sites. CMP overwrites the incoming flags.
GATE MACRO labelName, idx, ordinal, manager
    LOCAL vanilla
labelName PROC
    cmp ordinal, 8
    jb vanilla
    cmp ordinal, 31
    ja vanilla
    sub rsp, 0C0h
    mov [rsp+20h], rax
    mov [rsp+28h], rcx
    mov [rsp+30h], rdx
    mov [rsp+38h], r8
    mov [rsp+40h], r9
    mov [rsp+48h], r10
    mov [rsp+50h], r11
    movdqu [rsp+60h], xmm0
    movdqu [rsp+70h], xmm1
    movdqu [rsp+80h], xmm2
    movdqu [rsp+90h], xmm3
    movdqu [rsp+0A0h], xmm4
    movdqu [rsp+0B0h], xmm5
    movzx edx, ordinal
    mov ecx, idx
    mov r8, manager
    mov r9, rdi
    call ProjectRow
    mov manager, rax
    movdqu xmm0, [rsp+60h]
    movdqu xmm1, [rsp+70h]
    movdqu xmm2, [rsp+80h]
    movdqu xmm3, [rsp+90h]
    movdqu xmm4, [rsp+0A0h]
    movdqu xmm5, [rsp+0B0h]
    mov rax, [rsp+20h]
    mov rcx, [rsp+28h]
    mov rdx, [rsp+30h]
    mov r8, [rsp+38h]
    mov r9, [rsp+40h]
    mov r10, [rsp+48h]
    mov r11, [rsp+50h]
    add rsp, 0C0h
    cmp ordinal, 31
    jmp QWORD PTR [GateAccepted+8*idx]
vanilla:
    jmp QWORD PTR [GateOriginal+8*idx]
labelName ENDP
ENDM

GATE Gate0, 0, ax, rbx
GATE Gate1, 1, ax, rbx
GATE Gate2, 2, cx, rdi
GATE Gate3, 3, ax, rbx
GATE Gate4, 4, cx, rdi
GATE Gate5, 5, ax, rbx
GATE Gate6, 6, ax, rbx
GATE Gate7, 7, ax, rbx
GATE Gate8, 8, ax, rbx
GATE Gate9, 9, r15w, rdi
END
