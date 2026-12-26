option casemap:none
.code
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

; Isolated image only. Execute the manager's owner load and real CALL.
; The return site is redirected to SessionExit before entering the window.
SessionCall PROC FRAME
    push rbp
    .pushreg rbp
    sub rsp,20h
    .allocstack 20h
    .endprolog
    lea rbp,[rdx-1F0h]
    jmp rcx
SessionCall ENDP
SessionExit PROC
    add rsp,20h
    pop rbp
    ret
SessionExit ENDP

; The request and context are caller-owned objects outside this window.
; Preserve RDI, R12 and RBP used by the direct and virtual write sites.
SessionOuter PROC FRAME
    push rbp
    .pushreg rbp
    push rdi
    .pushreg rdi
    push r12
    .pushreg r12
    sub rsp,20h
    .allocstack 20h
    .endprolog
    mov rdi,rdx
    mov r12,r9
    lea rbp,[r8+40h]
    test r9,r9
    jz enterWindow
    lea rbp,[r8-40h]
enterWindow:
    jmp rcx
SessionOuter ENDP
SessionOuterExit PROC
    add rsp,20h
    pop r12
    pop rdi
    pop rbp
    ret
SessionOuterExit ENDP

; Exercise the actual ConstructionAI Region call without touching
; unrelated manager fields. Exit before closing the caller's group.
SessionRegion PROC FRAME
    push rdi
    .pushreg rdi
    push r15
    .pushreg r15
    sub rsp,28h
    .allocstack 28h
    .endprolog
    mov rdi,rdx
    lea r15,[r8-0C0h]
    jmp rcx
SessionRegion ENDP
SessionRegionExit PROC
    add rsp,28h
    pop r15
    pop rdi
    ret
SessionRegionExit ENDP

; Restored front or second parse. R9 selects the former and supplies
; its live job. The second site uses the retained pair returned in RAX.
SessionLoad PROC FRAME
    push rbp
    .pushreg rbp
    push r13
    .pushreg r13
    sub rsp,28h
    .allocstack 28h
    .endprolog
    mov r13,r9
    mov rax,rdx
    lea rbp,[r8-298h]
    test r9,r9
    jz loadWindow
    lea rbp,[r8+18h]
loadWindow:
    jmp rcx
SessionLoad ENDP
; Alternate reader copies the pair at RSP+20h and writes its version
; at RBP+138h. Keep both out of the callee's home area.
SessionLoadPath PROC FRAME
    push rbp
    .pushreg rbp
    push r13
    .pushreg r13
    sub rsp,38h
    .allocstack 38h
    .endprolog
    movups xmm0,xmmword ptr [rdx]
    movups xmmword ptr [rsp+20h],xmm0
    lea rbp,[r8-138h]
    jmp rcx
SessionLoadPath ENDP
SessionLoadPathExit PROC
    add rsp,38h
    pop r13
    pop rbp
    ret
SessionLoadPathExit ENDP
SessionLoadExit PROC
    add rsp,28h
    pop r13
    pop rbp
    ret
SessionLoadExit ENDP
END
