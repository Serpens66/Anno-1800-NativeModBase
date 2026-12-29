option casemap:none
EXTERN SaleOriginal:QWORD
EXTERN SaleNext:QWORD
.code
; Full permissions on construction and after disabling a sale, except bit 169.
ALLBUYERS MACRO procName,idx
procName PROC
    mov rax,0fffffdffffffffffh
    jmp qword ptr [SaleNext+idx*8]
procName ENDP
ENDM
ALLBUYERS SaleInitial,0
ALLBUYERS SaleReset,1
SaleIndex PROC
    cmp rbp,192
    jmp qword ptr [SaleNext+16]
SaleIndex ENDP
; DI is reused by the native seller check. Recompute it independently.
SaleSeller PROC
    mov edi,168
    cmp ax,170
    jb stock
    mov edi,191
stock:
    jmp qword ptr [SaleOriginal+24]
SaleSeller ENDP
SaleBuyer PROC
    cmp bp,170
    jb stock
    mov edi,191
    jmp qword ptr [SaleNext+32]
stock:
    jmp qword ptr [SaleOriginal+32]
SaleBuyer ENDP

; DAC980 / DB0320 +A5. Permission and a seller relation do not
; guarantee a live buyer. Install before widening the permission test.
EXTERN PurchaseOriginal:QWORD
EXTERN PurchaseReject:QWORD
PurchaseBuyer PROC
    cmp word ptr [r14],170
    jb stock
    cmp word ptr [r14],191
    ja stock
    test rax,rax
    jz reject
    mov rcx,[rax+8]
    test rcx,rcx
    jz reject
    cmp qword ptr [rcx+8],0
    je reject
stock:
    jmp qword ptr [PurchaseOriginal]
reject:
    jmp qword ptr [PurchaseReject]
PurchaseBuyer ENDP
END
