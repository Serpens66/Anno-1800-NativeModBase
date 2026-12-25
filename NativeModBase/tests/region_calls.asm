option casemap:none
EXTERN ProjectRow:PROC

.code
; Enter via the caller's real CALL. No writes in its home area. RCX holds
; ordinal * 3 and RAX the sign-extended ordinal from the original loop.
READ_LIST MACRO nameOfReader, idx, manager
    LOCAL nativeList, invalid, finish
nameOfReader PROC FRAME
    sub rsp, 0B8h
    .allocstack 0B8h
    .endprolog
    ; Validate both inputs locally before dereferencing either array.
    cmp rax, 31
    ja invalid
    mov [rsp+50h], r11
    lea r11, [rax+rax*2]
    cmp r11, rcx
    mov r11, [rsp+50h]
    jne invalid
    cmp rax, 8
    jb nativeList
    mov [rsp+20h], rax
    mov [rsp+28h], rcx
    mov [rsp+30h], rdx
    mov [rsp+38h], r8
    mov [rsp+40h], r9
    mov [rsp+48h], r10
    movdqu [rsp+58h], xmm0
    movdqu [rsp+68h], xmm1
    movdqu [rsp+78h], xmm2
    movdqu [rsp+88h], xmm3
    movdqu [rsp+98h], xmm4
    movdqu [rsp+0A8h], xmm5
    mov edx, eax
    mov ecx, idx
    mov r8, manager
    mov r9, rdi
    call ProjectRow
    movdqu xmm0, [rsp+58h]
    movdqu xmm1, [rsp+68h]
    movdqu xmm2, [rsp+78h]
    movdqu xmm3, [rsp+88h]
    movdqu xmm4, [rsp+98h]
    movdqu xmm5, [rsp+0A8h]
    mov rcx, [rsp+28h]
    mov r10, [rsp+48h]
    mov r11, [rsp+50h]
    IF idx EQ 1
        mov rdx, [rsp+30h]
        mov r9, [rsp+40h]
        mov r8, [rax+rcx*8+8]
        mov rax, [rax+rcx*8]
    ELSE
        mov r8, [rsp+38h]
        mov rdx, [rax+rcx*8]
        mov r9, [rax+rcx*8+8]
        mov rax, [rsp+20h]
    ENDIF
    jmp finish
invalid:
    IF idx EQ 1
        xor eax, eax
        xor r8d, r8d
    ELSE
        xor edx, edx
        xor r9d, r9d
    ENDIF
    jmp finish
nativeList:
    IF idx EQ 1
        mov rax, [manager+rcx*8]
        mov r8, [manager+rcx*8+8]
    ELSE
        mov rdx, [manager+rcx*8]
        mov r9, [manager+rcx*8+8]
    ENDIF
finish:
    add rsp, 0B8h
    ret
nameOfReader ENDP
ENDM

READ_LIST List0, 0, rbx
READ_LIST List1, 1, rbx
READ_LIST List2, 2, rdi
READ_LIST List3, 3, rbx
READ_LIST List4, 4, rdi
READ_LIST List5, 5, rbx
READ_LIST List6, 6, rbx
READ_LIST List7, 7, rbx
READ_LIST List8, 8, rbx
READ_LIST List9, 9, rdi

; Invoke the private helpers with deliberately inconsistent inputs.
; No registry is available. Both output registers must be null and the
; original caller's home area must survive even on the failure path.
TestInvalidList PROC FRAME
    push rbx
    .pushreg rbx
    push rdi
    .pushreg rdi
    sub rsp, 28h
    .allocstack 28h
    .endprolog
    xor ebx, ebx
    xor edi, edi
    mov [rsp+20h], r9d
    mov r11, rcx
    mov rax, rdx
    mov rcx, r8
    mov rdx, -1
    mov r8, -1
    mov r9, -1
    mov qword ptr [rsp], 111h
    mov qword ptr [rsp+8], 222h
    mov qword ptr [rsp+10h], 333h
    mov qword ptr [rsp+18h], 444h
    call r11
    cmp dword ptr [rsp+20h], 1
    jne bothNormal
    or rax, r8
    jmp checkResult
bothNormal:
    mov rax, rdx
    or rax, r9
checkResult:
    jne invalidOutput
    cmp qword ptr [rsp], 111h
    jne invalidOutput
    cmp qword ptr [rsp+8], 222h
    jne invalidOutput
    cmp qword ptr [rsp+10h], 333h
    jne invalidOutput
    cmp qword ptr [rsp+18h], 444h
    jne invalidOutput
    mov eax, 1
    jmp testFinish
invalidOutput:
    xor eax, eax
testFinish:
    add rsp, 28h
    pop rdi
    pop rbx
    ret
TestInvalidList ENDP
END
