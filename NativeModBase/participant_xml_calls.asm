option casemap:none
EXTERN ParticipantTextDispatch:PROC
.code
; 77B40 has three arguments. Keep all three and pass the live field bases
; plus the *original* caller as a fourth argument to the shared observer.
; InlineFrame lives only until dispatch returns. No per-field detours.
ParticipantTextEntry PROC FRAME
    sub rsp,58h
    .allocstack 58h
    .endprolog
    mov [rsp+20h],rbx
    mov [rsp+28h],rsi
    mov [rsp+30h],rdi
    mov [rsp+38h],r12
    mov [rsp+40h],r13
    mov [rsp+48h],r14
    mov rax,[rsp+58h]
    mov [rsp+50h],rax
    lea r9,[rsp+20h]
    call ParticipantTextDispatch
    add rsp,58h
    ret
ParticipantTextEntry ENDP
END
