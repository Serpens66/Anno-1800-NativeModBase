option casemap:none
EXTERN ExtraIncidentPermission:PROC
EXTERN PermissionOriginal:QWORD
EXTERN PermissionNext:QWORD
.code

; All eight instructions follow the native property getter. Signed indices
; outside the stock range must never reach the inline permission array.
PERMISSION MACRO procName, idx, sourceWord
LOCAL stock, denied
procName PROC
    cmp sourceWord,169
    jb stock
    je denied
    cmp sourceWord,191
    ja denied
    sub rsp,40h
    mov [rsp+20h],rax
    mov [rsp+28h],rcx
    mov [rsp+30h],rdx
    movzx edx,sourceWord
    mov rcx,rax
    call ExtraIncidentPermission
    test al,al
IF idx EQ 7
    movzx eax,al
ELSE
    mov rax,[rsp+20h]
ENDIF
    mov rcx,[rsp+28h]
    mov rdx,[rsp+30h]
    lea rsp,[rsp+40h]
    jmp qword ptr [PermissionNext+idx*8]
denied:
IF idx EQ 7
    xor eax,eax
ELSE
    cmp sourceWord,sourceWord
ENDIF
    jmp qword ptr [PermissionNext+idx*8]
stock:
    jmp qword ptr [PermissionOriginal+idx*8]
procName ENDP
ENDM

PERMISSION IncidentObject,0,dx
PERMISSION IncidentArea,1,cx
PERMISSION IncidentCondition,2,cx
PERMISSION IncidentParticipant,3,bx
PERMISSION IncidentAction,4,di
PERMISSION IncidentTarget,5,bx
PERMISSION IncidentCandidate,6,si
; The final leaf consumes AL directly. The other seven consume ZF.
PERMISSION IncidentAllowed,7,bx
END
