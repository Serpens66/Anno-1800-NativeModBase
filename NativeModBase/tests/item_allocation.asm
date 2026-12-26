option casemap:none
.code
; Offline PE only. No instructions in these bounded blocks use the
; enclosing frame. Exit probes return before any original helper call.
AllocationBlock PROC FRAME
    push rbx
    .pushreg rbx
    push rdi
    .pushreg rdi
    push r15
    .pushreg r15
    sub rsp,20h
    .allocstack 20h
    .endprolog
    mov rbx,rdx
    mov rdi,r8
    mov r15,r8
    mov rdx,r8
    call rcx
    add rsp,20h
    pop r15
    pop rdi
    pop rbx
    ret
AllocationBlock ENDP

; The two picker branches receive the item in RDI and RAX respectively.
AllocationPicker PROC FRAME
    push r12
    .pushreg r12
    push rdi
    .pushreg rdi
    sub rsp,28h
    .allocstack 28h
    .endprolog
    mov r12,rdx
    mov rdi,r8
    mov rax,r8
    call rcx
    add rsp,28h
    pop rdi
    pop r12
    ret
AllocationPicker ENDP

AllocationSelected PROC
    mov rax,rdx
    ret
AllocationSelected ENDP

; RAX retains the stock vector. Only the R10 text lookup uses the
; pinned columns. Entry starts after the null checks on both inputs.
AllocationIcon PROC FRAME
    push rbx
    .pushreg rbx
    push rdi
    .pushreg rdi
    sub rsp,28h
    .allocstack 28h
    .endprolog
    mov rbx,rdx
    mov rax,r8
    mov r10,r9
    xor edi,edi
    call rcx
    add rsp,28h
    pop rdi
    pop rbx
    ret
AllocationIcon ENDP

AllocationTextResult PROC
    mov eax,edi
    ret
AllocationTextResult ENDP

AllocationWeight PROC FRAME
    push r12
    .pushreg r12
    push r14
    .pushreg r14
    sub rsp,28h
    .allocstack 28h
    .endprolog
    mov r14,rdx
    xor r12d,r12d
    call rcx
    add rsp,28h
    pop r14
    pop r12
    ret
AllocationWeight ENDP

AllocationWeightResult PROC
    mov eax,ecx
    ret
AllocationWeightResult ENDP

; F69717 sees RBP=context+40h, R9=list, R14D=0. One native
; getter call inside the loop needs aligned caller shadow space.
AllocationAggregate PROC FRAME
    push rbp
    .pushreg rbp
    push rbx
    .pushreg rbx
    push rdi
    .pushreg rdi
    push r14
    .pushreg r14
    push r15
    .pushreg r15
    sub rsp,20h
    .allocstack 20h
    .endprolog
    lea rbp,[rdx+40h]
    mov r9,r8
    xor r14d,r14d
    lea r15,AggregateDone
    jmp rcx
AggregateDone:
    add rsp,20h
    pop r15
    pop r14
    pop rdi
    pop rbx
    pop rbp
    ret
AllocationAggregate ENDP

AllocationAggregateExit PROC
    jmp r15
AllocationAggregateExit ENDP

AllocationCandidate PROC FRAME
    push rdi
    .pushreg rdi
    push r12
    .pushreg r12
    sub rsp,28h
    .allocstack 28h
    .endprolog
    mov r12,rdx
    mov rax,r8
    mov edi,r9d
    call rcx
    mov eax,edi
    add rsp,28h
    pop r12
    pop rdi
    ret
AllocationCandidate ENDP
END
