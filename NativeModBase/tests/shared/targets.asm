; Only leaf functions. Each starts with one RIP-relative instruction and
; has ample independent padding for the validation and relocation checks.
.data
PUBLIC counts
counts DWORD 4 DUP (0)

.code
Plus PROC
    lock inc DWORD PTR [counts]
    lea eax, [rcx + rdx]
    ret
Plus ENDP
DB 64 DUP (090h)

Minus PROC
    lock inc DWORD PTR [counts + 4]
    mov eax, ecx
    sub eax, edx
    ret
Minus ENDP
DB 64 DUP (090h)

RecordValue PROC
    lock inc DWORD PTR [counts + 8]
    mov DWORD PTR [counts + 12], ecx
    ret
RecordValue ENDP
DB 64 DUP (090h)

; Native recursion is distinct from callback re-entry.
Countdown PROC FRAME
    sub rsp, 40
    .allocstack 40
    .endprolog
    test ecx, ecx
    jz done
    dec ecx
    call Countdown
    jmp finish
done:
    mov eax, edx
finish:
    add rsp, 40
    ret
Countdown ENDP
DB 64 DUP (090h)

; Equal signatures on different RVAs must occupy independent dispatcher slots.
Spare PROC
REPEAT 65
    lea eax, [rcx + rdx]
    add eax, 1
    ret
    DB 57 DUP (090h)
ENDM
Spare ENDP

; Too short for a jump, with neither trailing nor leading hotpatch padding.
DB 1,2,3,4,5
TooShort PROC
    ret
TooShort ENDP
DB 1,2,3,4
DB 64 DUP (090h)
END
