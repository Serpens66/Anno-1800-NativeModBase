option casemap:none
EXTERN HostileOriginal:QWORD
EXTERN HostileNext:QWORD
EXTERN HostileProfile:PROC
.code
; The loop increments BX before this limit. Skip the scope sentinel.
HostileLoop PROC
    cmp bx,169
    jb stock
    jne upper
    inc bx
upper:
    mov eax,192
    jmp qword ptr [HostileNext]
stock:
    jmp qword ptr [HostileOriginal]
HostileLoop ENDP
; Original membership deliberately preserves EDX. The diplomacy predicate
; needs the same ID even when no pirate exclusion was requested.
HostileFilter PROC
    cmp bx,170
    jb stock
    mov rcx,r11
    movzx edx,bx
    movzx r8d,r14b
    call HostileProfile
    movzx edx,bx
    test al,al
    jz skip
    jmp qword ptr [HostileNext+8]
skip:
    ; Resume at +206, before R11 reload from [rbp-60h].
    jmp qword ptr [HostileNext+16]
stock:
    jmp qword ptr [HostileOriginal+8]
HostileFilter ENDP
HostileObject PROC
    cmp bx,170
    jb stock
    mov eax,191
    jmp qword ptr [HostileNext+24]
stock:
    jmp qword ptr [HostileOriginal+16]
HostileObject ENDP
END
