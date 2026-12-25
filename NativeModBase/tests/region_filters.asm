option casemap:none
.code
; Only called in a private PE with all three branch exits redirected
; to leaf functions. No frame belonging to the full builder is emulated.
RunFilter PROC FRAME
    push r12
    .pushreg r12
    sub rsp,20h
    .allocstack 20h
    .endprolog
    movsx r12,r8w
    mov rax,rdx
    call rcx
    add rsp,20h
    pop r12
    ret
RunFilter ENDP

; RCX = start at mask scan, RDX = building, R8 = owner, R9D = tier
; (zero skips the Tiers branch). Exit stubs return to this frame.
RunWorkforce PROC FRAME
    push rbx
    .pushreg rbx
    push rsi
    .pushreg rsi
    push rbp
    .pushreg rbp
    sub rsp,0C0h
    .allocstack 0C0h
    movaps [rsp+90h],xmm6
    .savexmm128 xmm6,90h
    movaps [rsp+0A0h],xmm7
    .savexmm128 xmm7,0A0h
    movaps [rsp+0B0h],xmm13
    .savexmm128 xmm13,0B0h
    .endprolog
    lea rbp,[rsp+90h]
    mov [rbp-70h],rdx
    mov r11,r8
    test r9d,r9d
    setnz r10b
    xorps xmm6,xmm6
    xorps xmm7,xmm7
    mov esi,0FFFFh
    ; CALL pushes 8 bytes, hence native [rsp+7C] is [rsp+74].
    mov word ptr [rsp+74h],si
    call rcx
    mov rdx,[rsp+100h]
    movss dword ptr [rdx],xmm13
    movss dword ptr [rdx+4],xmm6
    mov [rdx+8],si
    movzx ecx,word ptr [rsp+74h]
    mov [rdx+10],cx
    movaps xmm6,[rsp+90h]
    movaps xmm7,[rsp+0A0h]
    movaps xmm13,[rsp+0B0h]
    add rsp,0C0h
    pop rbp
    pop rsi
    pop rbx
    ret
RunWorkforce ENDP

; Private PE only. Two independent entry points, each with a leaf exit.
; RCX = entry, RDX = record, R8 = config, R9 = optional type property.
RunDefense PROC FRAME
    push rbx
    .pushreg rbx
    push rsi
    .pushreg rsi
    push rbp
    .pushreg rbp
    push r14
    .pushreg r14
    sub rsp,0C8h
    .allocstack 0C8h
    .endprolog
    lea rbp,[rsp+21h]
    mov rsi,rdx
    mov rbx,r8
    mov [rbp+5Fh],rbx
    mov eax,[rsp+110h]
    mov [rbp+8Fh],eax
    mov rax,r9
    call rcx
    add rsp,0C8h
    pop r14
    pop rbp
    pop rsi
    pop rbx
    ret
RunDefense ENDP

; Private final scoring loop only. RCX entry, RDX synthetic owner,
; R8 begin, R9 end, followed by mask owner, match flag and GUID output.
RunPriority PROC FRAME
    push rbx
    .pushreg rbx
    push rbp
    .pushreg rbp
    push rdi
    .pushreg rdi
    push rsi
    .pushreg rsi
    push r12
    .pushreg r12
    push r13
    .pushreg r13
    push r14
    .pushreg r14
    push r15
    .pushreg r15
    sub rsp,28h
    .allocstack 28h
    .endprolog
    mov r13,rdx
    mov r10,r9
    mov rbp,[rsp+90h]
    mov r12d,[rsp+98h]
    mov r15,[rsp+0A0h]
    xor r14d,r14d
    mov r11d,80000000h
    mov [r15],r14d
    call rcx
    add rsp,28h
    pop r15
    pop r14
    pop r13
    pop r12
    pop rsi
    pop rdi
    pop rbp
    pop rbx
    ret
RunPriority ENDP

; RCX first, RDX last, R8 count, R9 owner, fifth argument start of
; MOV R9,RBX / CALL sort. The original continuation is a leaf exit.
RunPrioritySort PROC FRAME
    push rbx
    .pushreg rbx
    sub rsp,20h
    .allocstack 20h
    .endprolog
    mov rbx,r9
    mov r11,[rsp+50h]
    call EnterSessionRange
    add rsp,20h
    pop rbx
    ret
RunPrioritySort ENDP

; Reserve the original range's complete scratch space including shadow
; space for nested calls. Their home slots must never cover our return.
EnterSessionRange PROC FRAME
    sub rsp,0D8h
    .allocstack 0D8h
    .endprolog
    jmp r11
EnterSessionRange ENDP

; Scan one Region request, with the original missing-link sentinel.
; The three test-only exits run before dispatch, advancing or rejection.
RunRequest PROC FRAME
    push rbx
    .pushreg rbx
    push rbp
    .pushreg rbp
    push rsi
    .pushreg rsi
    push rdi
    .pushreg rdi
    push r13
    .pushreg r13
    push r14
    .pushreg r14
    sub rsp,28h
    .allocstack 28h
    .endprolog
    mov r11,rcx
    mov r14,rdx
    mov rsi,r8
    mov r13d,8
    call EnterSessionRange
    add rsp,28h
    pop r14
    pop r13
    pop rdi
    pop rsi
    pop rbp
    pop rbx
    ret
RunRequest ENDP

RequestMask PROC
    mov eax,dword ptr [rsp+0A8h]
    add rsp,0D8h
    ret
RequestMask ENDP
RequestCovered PROC
    xor eax,eax
    add rsp,0D8h
    ret
RequestCovered ENDP
RequestRejected PROC
    mov eax,-1
    add rsp,0D8h
    ret
RequestRejected ENDP

PrioritySortExit PROC
    mov eax,64
    add rsp,0D8h
    ret
PrioritySortExit ENDP

; Same alignment as RunPrioritySort. The private code writes Session GUID
; and Region, then stops before the AI owner allocation.
RunSessionCache PROC FRAME
    push rsi
    .pushreg rsi
    sub rsp,20h
    .allocstack 20h
    .endprolog
    mov rsi,rcx
    mov eax,edx
    mov r11,r8
    call EnterSessionRange
    add rsp,20h
    pop rsi
    ret
RunSessionCache ENDP

; Original factory loop with private allocation and ctor probes.
RunChildFactory PROC FRAME
    push rbx
    .pushreg rbx
    push r12
    .pushreg r12
    push r14
    .pushreg r14
    push r15
    .pushreg r15
    push rsi
    .pushreg rsi
    push rbp
    .pushreg rbp
    push rdi
    .pushreg rdi
    sub rsp,20h
    .allocstack 20h
    .endprolog
    mov rsi,rdx
    xor r14d,r14d
    mov r11,rcx
    call EnterSessionRange
    add rsp,20h
    pop rdi
    pop rbp
    pop rsi
    pop r15
    pop r14
    pop r12
    pop rbx
    ret
RunChildFactory ENDP

; Run only the three identity stores and native GUID lookup.
RunChildIdentity PROC FRAME
    push rsi
    .pushreg rsi
    push rbp
    .pushreg rbp
    push rdi
    .pushreg rdi
    sub rsp,20h
    .allocstack 20h
    .endprolog
    mov rdi,rcx
    mov rbp,rdx
    movzx esi,r8w
    mov r11,r9
    call EnterSessionRange
    add rsp,20h
    pop rdi
    pop rbp
    pop rsi
    ret
RunChildIdentity ENDP

; The private fixture supplies an initialized empty set. Start after
; clear and stop before the next consumer. RBP+68 and RSP+40 are scratch.
RunChildSet PROC FRAME
    push rbx
    .pushreg rbx
    push rbp
    .pushreg rbp
    push rdi
    .pushreg rdi
    push r15
    .pushreg r15
    sub rsp,98h
    .allocstack 98h
    .endprolog
    mov r15,rdx
    mov rbp,rsp
    mov r11,rcx
    call EnterSessionRange
    add rsp,98h
    pop r15
    pop rdi
    pop rbp
    pop rbx
    ret
RunChildSet ENDP

; R12 points to the current child slot. Keep [rbp-69h..rbp+86h]
; inside this wrapper, above the nested calls' shadow space.
RunChildRows PROC FRAME
    push rbx
    .pushreg rbx
    push rbp
    .pushreg rbp
    push rdi
    .pushreg rdi
    push rsi
    .pushreg rsi
    push r12
    .pushreg r12
    push r13
    .pushreg r13
    push r14
    .pushreg r14
    push r15
    .pushreg r15
    sub rsp,128h
    .allocstack 128h
    .endprolog
    lea rbp,[rsp+80h]
    mov r12,rdx
    mov r11,rcx
    call EnterSessionRange
    add rsp,128h
    pop r15
    pop r14
    pop r13
    pop r12
    pop rsi
    pop rdi
    pop rbp
    pop rbx
    ret
RunChildRows ENDP

; Private fresh-settings branch. Entry expects the requested GUID at
; [rbp+228h], descriptor in rdi, constant one in r12 and zero in r15.
RunMapSettings PROC FRAME
    push rbx
    .pushreg rbx
    push rbp
    .pushreg rbp
    push rdi
    .pushreg rdi
    push rsi
    .pushreg rsi
    push r12
    .pushreg r12
    push r15
    .pushreg r15
    sub rsp,28h
    .allocstack 28h
    .endprolog
    lea rbp,[rsp-208h]
    mov [rsp+20h],r8d
    mov rdi,rdx
    mov r12d,1
    xor r15d,r15d
    mov r11,rcx
    call EnterSessionRange
    add rsp,28h
    pop r15
    pop r12
    pop rsi
    pop rdi
    pop rbp
    pop rbx
    ret
RunMapSettings ENDP
END
