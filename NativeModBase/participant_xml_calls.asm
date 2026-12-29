option casemap:none
EXTERN ParticipantTextDispatch:PROC
EXTERN ParticipantSplitDispatch:PROC
.code
; Forward the four arguments of 506F0 unchanged. Only the season
; observer may interpret R13, after matching the original return.
ParticipantSplitEntry PROC FRAME
    sub rsp,38h
    .allocstack 38h
    .endprolog
    mov [rsp+20h],r13
    mov rax,[rsp+38h]
    mov [rsp+28h],rax
    call ParticipantSplitDispatch
    add rsp,38h
    ret
ParticipantSplitEntry ENDP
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
