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

; C52A80 / C56420 +39. Only inspect the outer return address after
; matching the C52990 dispatcher with its known 48h stack frame.
EXTERN PurchaseStatsReturn:QWORD
EXTERN PurchaseStatsNext:QWORD
PurchaseStatsRole PROC
    cmp cx,170
    jb stock
    cmp cx,191
    ja stock
    mov rax,[rsp+58h]
    cmp rax,[PurchaseStatsReturn]
    jne stock
    mov rax,[rsp+0a8h]
    cmp rax,[PurchaseStatsReturn+8]
    je admit
    cmp rax,[PurchaseStatsReturn+16]
    je admit
    cmp rax,[PurchaseStatsReturn+24]
    je admit
    cmp rax,[PurchaseStatsReturn+32]
    je admit
    cmp rax,[PurchaseStatsReturn+40]
    jne stock
admit:
    mov eax,191
    jmp qword ptr [PurchaseStatsNext]
stock:
    mov eax,168
    jmp qword ptr [PurchaseStatsNext]
PurchaseStatsRole ENDP
END
