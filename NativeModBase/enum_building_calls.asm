option casemap:none
EXTERN ProjectRow:PROC
IFDEF NMB_ENUM_REGION_TRIAL
EXTERN RegionalTradeFilter:PROC
EXTERN TradeFilterOriginal:QWORD
EXTERN TradeFilterNext:QWORD
EXTERN RegionalFilter:PROC
EXTERN SelectedFilterOriginal:QWORD
EXTERN SubfilterOriginal:QWORD
EXTERN ProductFilterOriginal:QWORD
EXTERN ItemFilterOriginal:QWORD
EXTERN SelectedFilterNext:QWORD
EXTERN FilterEmpty:QWORD
EXTERN ProductFilterNext:QWORD
EXTERN ItemFilterNext:QWORD
EXTERN IslandCandidateOriginal:QWORD
EXTERN IslandCandidateTest:QWORD
EXTERN IslandCandidateReject:QWORD
EXTERN ResourceFirstOriginal:QWORD
EXTERN ResourceFirstTest:QWORD
EXTERN ResourceFirstReject:QWORD
EXTERN ResourceSecondOriginal:QWORD
EXTERN ResourceSecondTest:QWORD
EXTERN ResourceSecondReject:QWORD
EXTERN IslandFallbackOriginal:QWORD
EXTERN IslandFallbackTest:QWORD
EXTERN IslandFallbackReject:QWORD
EXTERN ScannerPoolOriginal:QWORD
EXTERN ScannerPoolTest:QWORD
EXTERN ScannerPoolReject:QWORD
EXTERN NestedPoolOriginal:QWORD
EXTERN NestedPoolTest:QWORD
EXTERN NestedPoolReject:QWORD
EXTERN IslandOverlapOriginal:QWORD
EXTERN IslandOverlapTest:QWORD
EXTERN IslandOverlapReject:QWORD
EXTERN HarborLists:PROC
EXTERN HarborOriginal:QWORD
EXTERN HarborLimitOriginal:QWORD
EXTERN HarborExcludeOriginal:QWORD
EXTERN HarborListsNext:QWORD
EXTERN HarborEnd:QWORD
EXTERN HarborLookup:QWORD
EXTERN HarborAbort:QWORD
EXTERN RegionalPathColor:PROC
EXTERN PathColorOriginal:QWORD
EXTERN PathColorDraw:QWORD
EXTERN PathColorSkip:QWORD
EXTERN RegionalHappiness:PROC
EXTERN HappinessOriginal:QWORD
EXTERN HappinessDone:QWORD
EXTERN RegionalTransferShip:PROC
EXTERN TransferStartOriginal:QWORD
EXTERN TransferStartNext:QWORD
EXTERN TransferMissing:QWORD
EXTERN TransferRowOriginal:QWORD
EXTERN TransferRowNext:QWORD
EXTERN TransferRouteOriginal:QWORD
EXTERN TransferRouteNext:QWORD
EXTERN RegionalSetBuff:PROC
EXTERN SetListOriginal:QWORD
EXTERN SetListNext:QWORD
EXTERN SetScopeOriginal:QWORD
EXTERN SetScopeNext:QWORD
EXTERN SetLookupOriginal:QWORD
EXTERN SetLookupNext:QWORD
EXTERN SetChangeOriginal:QWORD
EXTERN SetChangeNext:QWORD
EXTERN SetPanelOriginal:QWORD
EXTERN SetPanelNext:QWORD
EXTERN CraftingFilter:PROC
EXTERN RegionalList:PROC
EXTERN IndexCraftItems:PROC
EXTERN HasCraftItem:PROC
EXTERN PopupMainOriginal:QWORD
EXTERN PopupMainNext:QWORD
EXTERN PopupLeftOriginal:QWORD
EXTERN PopupLeftNext:QWORD
EXTERN PopupRightOriginal:QWORD
EXTERN PopupRightNext:QWORD
EXTERN PopupOpenOriginal:QWORD
EXTERN PopupOpenNext:QWORD
EXTERN CraftListOriginal:QWORD
EXTERN CraftListNext:QWORD
EXTERN CraftLookupOriginal:QWORD
EXTERN CraftLookupNext:QWORD
EXTERN CraftIndexOriginal:QWORD
EXTERN CommuterFirstOriginal:QWORD
EXTERN CommuterFirstNext:QWORD
EXTERN CommuterSecondOriginal:QWORD
EXTERN CommuterSecondNext:QWORD
EXTERN RegionalColor:PROC
EXTERN ConsoleOriginal:QWORD
EXTERN BlueprintOriginal:QWORD
EXTERN QuestOriginal:QWORD
EXTERN GhostOriginal:QWORD
EXTERN BlueprintNext:QWORD
EXTERN BlueprintMissing:QWORD
EXTERN QuestNext:QWORD
EXTERN QuestMissing:QWORD
EXTERN GhostNext:QWORD
EXTERN RegionSignal:PROC
EXTERN ArticleOriginal:QWORD
EXTERN StateOriginal:QWORD
EXTERN ArticleNext:QWORD
EXTERN StateNext:QWORD
EXTERN RegisteredOverlap:PROC
EXTERN RegisteredProductRegion:PROC
EXTERN NewspaperOriginal:QWORD
EXTERN NewspaperReturn:QWORD
EXTERN ProductMaskOriginal:QWORD
EXTERN ProductionRegionOriginal:QWORD
EXTERN ProductMaskTest:QWORD
EXTERN ProductMaskReject:QWORD
EXTERN ProductionDlc:QWORD
EXTERN ProductionReject:QWORD
EXTERN WheelButtons:PROC
EXTERN WheelLocation:PROC
EXTERN WriteWheelLocation:PROC
EXTERN WriteWheelButton:PROC
EXTERN WheelButtonsOriginal:QWORD
EXTERN WheelIndexOriginal:QWORD
EXTERN WheelLoadOriginal:QWORD
EXTERN WheelStoreOriginal:QWORD
EXTERN WheelEditOriginal:QWORD
EXTERN WheelButtonsContinue:QWORD
EXTERN WheelCenter:QWORD
EXTERN WheelApplyLocation:QWORD
EXTERN WheelSkipLocation:QWORD
EXTERN WheelLocationDone:QWORD
EXTERN WheelButtonDone:QWORD
EXTERN PinRowOriginal:QWORD
EXTERN PinRowEnd:QWORD
EXTERN OrnamentsOriginal:QWORD
EXTERN OrnamentsContinue:QWORD
EXTERN ToggleOriginal:QWORD
EXTERN ToggleOn:QWORD
EXTERN ToggleOff:QWORD
EXTERN ToggleEmptyOn:QWORD
EXTERN ToggleEmptyOff:QWORD
EXTERN ToggleInvalid:QWORD
EXTERN FirstCategory:PROC
EXTERN VisibleOriginal:QWORD
EXTERN VisibleSettings:QWORD
EXTERN VisibleRelease:QWORD
EXTERN VisibleUpdateReturn:QWORD
EXTERN VisibleSceneReturn:QWORD
EXTERN VisibleList:PROC
EXTERN ChooseListOriginal:QWORD
EXTERN BuildingListContinue:QWORD
EXTERN OrnamentListContinue:QWORD
EXTERN ExtraCategoryList:PROC
EXTERN LoadCategoryOriginal:QWORD
EXTERN LoadCategoryContinue:QWORD
EXTERN StoreCategoryOriginal:QWORD
EXTERN StoreCategoryContinue:QWORD
EXTERN ResetCategoriesOriginal:QWORD
EXTERN LastCategory:PROC
EXTERN RememberCategory:PROC
EXTERN ForgetCategories:PROC
EXTERN ExtraGenerator:PROC
EXTERN ExtraObject:PROC
EXTERN ExtraDecoration:PROC
EXTERN SelectAiChild:PROC
EXTERN FinishDefenseScan:PROC
EXTERN ResolveWorkforce:PROC
EXTERN WorkforceOriginal:QWORD
EXTERN UnlockOriginal:QWORD
EXTERN UnlockContinue:QWORD
EXTERN PopulationOriginal:QWORD
EXTERN PopulationContinue:QWORD
EXTERN PopulationEmpty:QWORD
EXTERN ExtraUnlock:PROC
EXTERN ExtraPopulation:PROC
EXTERN ExtraAreaUnlocks:PROC
EXTERN AreaUnlockOriginal:QWORD
EXTERN AreaUnlockExit:QWORD
EXTERN ResolverOriginal:QWORD
EXTERN ResolverContinue:QWORD
EXTERN ResolverEmpty:QWORD
EXTERN FirstOriginal:QWORD
EXTERN FirstContinue:QWORD
EXTERN SecondOriginal:QWORD
EXTERN SecondContinue:QWORD
EXTERN ExtraMurmur:PROC
EXTERN ExtraResolver:PROC
EXTERN FestivalOriginal:QWORD
EXTERN FestivalContinue:QWORD
EXTERN AllowedFestivals:PROC
IFDEF NMB_ENUM_FESTIVAL_TRIAL
EXTERN ActiveFestivalProtection:PROC
EXTERN FestivalDecorationOriginal:QWORD
EXTERN FestivalDecorationNext:QWORD
EXTERN ActiveFestivalDecoration:PROC
EXTERN FestivalToken:PROC
EXTERN FestivalPublished:BYTE
EXTERN FestivalActionOriginal:QWORD
EXTERN FestivalConditionOriginal:QWORD
EXTERN FestivalActionNext:QWORD
EXTERN FestivalConditionNext:QWORD
EXTERN FestivalDefaultOriginal:QWORD
EXTERN FestivalReadOriginal:QWORD
EXTERN FestivalWriteOriginal:QWORD
EXTERN FestivalDefaultNext:QWORD
EXTERN FestivalReadNext:QWORD
EXTERN FestivalWriteNext:QWORD
EXTERN FindFestivalEffect:PROC
EXTERN FestivalScanOriginal:QWORD
EXTERN FestivalScanHit:QWORD
EXTERN FestivalScanMiss:QWORD
EXTERN ActiveFestivalDisplay:PROC
EXTERN FestivalPanelOriginal:QWORD
EXTERN FestivalPanelNext:QWORD
EXTERN FestivalPanelExit:QWORD
EXTERN FestivalTipOriginal:QWORD
EXTERN FestivalTipNext:QWORD
EXTERN FestivalTipExit:QWORD
EXTERN PinFestivalList:PROC
EXTERN FestivalEffectsOriginal:QWORD
EXTERN FestivalParadeOriginal:QWORD
EXTERN FestivalEffectManager:QWORD
EXTERN FestivalEffectsNext:QWORD
EXTERN FestivalEffectsExit:QWORD
EXTERN FestivalParadeNext:QWORD
EXTERN FestivalParadeExit:QWORD
EXTERN ActiveFestivalWarning:PROC
EXTERN FestivalProtectOriginal:QWORD
EXTERN FestivalProtectNext:QWORD
EXTERN FestivalAnyOriginal:QWORD
EXTERN FestivalAnyNext:QWORD
EXTERN FestivalWarningOriginal:QWORD
EXTERN FestivalWarningNext:QWORD
EXTERN FestivalWarningSkip:QWORD
EXTERN ActiveFestivalValues:PROC
EXTERN FestivalStartOriginal:QWORD
EXTERN FestivalEndOriginal:QWORD
EXTERN FestivalStartNext:QWORD
EXTERN FestivalEndNext:QWORD
EXTERN FestivalStartFailed:QWORD
EXTERN ChooseFestival:PROC
EXTERN FestivalResult:QWORD
ENDIF
ENDIF

.code
; Enter via the caller's real CALL. No writes in its home area. RCX holds
; ordinal * 3 and RAX the sign-extended ordinal from the original loop.
READ_LIST MACRO nameOfReader, idx, manager
    LOCAL nativeList, invalid, finish
nameOfReader PROC FRAME
    sub rsp, 0B8h
    .allocstack 0B8h
    .endprolog
    ; Validate both inputs locally before dereferencing either array.
    cmp rax, 31
    ja invalid
    mov [rsp+50h], r11
    lea r11, [rax+rax*2]
    cmp r11, rcx
    mov r11, [rsp+50h]
    jne invalid
    cmp rax, 8
    jb nativeList
    mov [rsp+20h], rax
    mov [rsp+28h], rcx
    mov [rsp+30h], rdx
    mov [rsp+38h], r8
    mov [rsp+40h], r9
    mov [rsp+48h], r10
    movdqu [rsp+58h], xmm0
    movdqu [rsp+68h], xmm1
    movdqu [rsp+78h], xmm2
    movdqu [rsp+88h], xmm3
    movdqu [rsp+98h], xmm4
    movdqu [rsp+0A8h], xmm5
    mov edx, eax
    mov ecx, idx
    mov r8, manager
    mov r9, rdi
    call ProjectRow
    movdqu xmm0, [rsp+58h]
    movdqu xmm1, [rsp+68h]
    movdqu xmm2, [rsp+78h]
    movdqu xmm3, [rsp+88h]
    movdqu xmm4, [rsp+98h]
    movdqu xmm5, [rsp+0A8h]
    mov rcx, [rsp+28h]
    mov r10, [rsp+48h]
    mov r11, [rsp+50h]
    IF idx EQ 1
        mov rdx, [rsp+30h]
        mov r9, [rsp+40h]
        mov r8, [rax+rcx*8+8]
        mov rax, [rax+rcx*8]
    ELSE
        mov r8, [rsp+38h]
        mov rdx, [rax+rcx*8]
        mov r9, [rax+rcx*8+8]
        mov rax, [rsp+20h]
    ENDIF
    jmp finish
invalid:
    IF idx EQ 1
        xor eax, eax
        xor r8d, r8d
    ELSE
        xor edx, edx
        xor r9d, r9d
    ENDIF
    jmp finish
nativeList:
    IF idx EQ 1
        mov rax, [manager+rcx*8]
        mov r8, [manager+rcx*8+8]
    ELSE
        mov rdx, [manager+rcx*8]
        mov r9, [manager+rcx*8+8]
    ENDIF
finish:
    add rsp, 0B8h
    ret
nameOfReader ENDP
ENDM

READ_LIST List0, 0, rbx
READ_LIST List1, 1, rbx
READ_LIST List2, 2, rdi
READ_LIST List3, 3, rbx
READ_LIST List4, 4, rdi
READ_LIST List5, 5, rbx
READ_LIST List6, 6, rbx
READ_LIST List7, 7, rbx
READ_LIST List8, 8, rbx
READ_LIST List9, 9, rdi

IFDEF NMB_ENUM_REGION_TRIAL
; Both sites feed EDX and R8D directly into the original RNG call.
; Inputs are sign-extended WORDs. Never form a native row for an extra.
GeneratorLimits PROC FRAME
    sub rsp,28h
    .allocstack 28h
    .endprolog
    cmp rsi,8
    jae extendedGenerator
    lea rdx,[rsi+rdi*8]
    lea r9,[rdx+rdx*2]
    add r9,rbx
    mov r8d,[rax+r9*8+2Ch]
    mov edx,[rax+r9*8+28h]
    jmp generatorDone
extendedGenerator:
    mov rcx,rax
    mov edx,esi
    mov r8d,edi
    mov r9d,ebx
    call ExtraGenerator
    mov edx,eax
    shr rax,32
    mov r8d,eax
generatorDone:
    add rsp,28h
    ret
GeneratorLimits ENDP

ObjectLimits PROC FRAME
    sub rsp,38h
    .allocstack 38h
    .endprolog
    ; Keep the property and both dimensions across the original virtual
    ; size query. Only its low WORD is defined on return.
    mov [rsp+20h],rax
    mov [rsp+28h],rdx
    mov [rsp+30h],rcx
    mov rax,[r15]
    mov rcx,r15
    call qword ptr [rax+18h]
    movsx r9,ax
    mov rcx,[rsp+20h]
    mov rdx,[rsp+28h]
    mov r8,[rsp+30h]
    cmp rdx,8
    jae extendedObject
    lea rdx,[rdx+r8*8]
    lea rdx,[rdx+rdx*2]
    add rdx,r9
    mov r8d,[rcx+rdx*8+34h]
    mov edx,[rcx+rdx*8+30h]
    jmp objectDone
extendedObject:
    call ExtraObject
    mov edx,eax
    shr rax,32
    mov r8d,eax
objectDone:
    add rsp,38h
    ret
ObjectLimits ENDP

DecorationCount PROC
    cmp r15,8
    jae extendedCount
    mov eax,[rax+r15*4+268h]
    ret
extendedCount:
    mov rcx,rax
    mov edx,r15d
    jmp ExtraDecoration
DecorationCount ENDP

; Six context bases are nonvolatile. One additional site holds its
; context in RAX just before the child call.
; Pass register values only. C++ checks the original return PC before
; reading a context. No extra reads from the game's frame.
AiChild PROC FRAME
    sub rsp,58h
    .allocstack 58h
    .endprolog
    mov r8,[rsp+58h]
    lea r9,[rsp+20h]
    mov [r9],rbx
    mov [r9+8],rbp
    mov [r9+10h],rsi
    mov [r9+18h],rdi
    mov [r9+20h],r13
    mov [r9+28h],r14
    mov [r9+30h],rax
    call SelectAiChild
    add rsp,58h
    ret
AiChild ENDP

; The next property lookup follows both vanilla defense loops. Pass
; nonvolatile registers as opaque values until the return PC is checked.
DefenseScan PROC FRAME
    sub rsp,28h
    .allocstack 28h
    .endprolog
    mov rdx,[rsp+28h]
    mov r8,rsi
    mov r9,rbx
    mov [rsp+20h],r14
    call FinishDefenseScan
    add rsp,28h
    ret
DefenseScan ENDP

; Interior entry with RSP already 16-byte aligned, SI is the first
; low bit or FFFF. Keep the original owner in [rbp-68h] throughout.
WorkforceScan PROC
    cmp si,8
    jb stockWorkforce
    ; A genuinely empty mask without a tier reads the scalar at +18h.
    ; Never take that route if the next instruction would read a vector.
    test r10b,r10b
    jnz checkWorkforce
    cmp dword ptr [rbx+70h],0
    je stockWorkforce
checkWorkforce:
    sub rsp,30h
    mov rcx,rbx
    mov rdx,r11
    lea r8,[rsp+20h]
    mov dword ptr [r8+8],0FFFFh
    movzx r10d,r10b
    mov [r8+0Ch],r10d
    call ResolveWorkforce
    mov esi,[rsp+28h]
    cmp esi,0FFFFh
    je workforceDone
    mov [rsp+30h+7Ch],si
    movss xmm13,dword ptr [rsp+20h]
    movss xmm6,dword ptr [rsp+24h]
    movss dword ptr [rsp+30h+78h],xmm6
workforceDone:
    add rsp,30h
    jmp rax
stockWorkforce:
    jmp qword ptr [WorkforceOriginal]
WorkforceScan ENDP

; R14 holds the scene property, AX the selected region. Never let
; the ninth column spill into the next mode or the first headline.
SelectTradeFilter PROC
    movzx r8d,word ptr [r15+8]
    cmp r8d,4
    jae missingTradeFilter
    cmp ax,8
    jb stockTradeFilter
    movzx edx,ax
    mov rcx,r14
    call RegionalTradeFilter
    mov edi,eax
    jmp qword ptr [TradeFilterNext]
missingTradeFilter:
    xor edi,edi
    jmp qword ptr [TradeFilterNext]
stockTradeFilter:
    jmp qword ptr [TradeFilterOriginal]
SelectTradeFilter ENDP

; R12 remains the selected production region for the later DLC check.
SelectRegionalFilter PROC
    cmp r12,8
    jb stockFilter
    mov rcx,rbx
    mov edx,r12d
    xor r8d,r8d
    call RegionalFilter
    test eax,eax
    jz missingFilter
    mov ebx,eax
    jmp qword ptr [SelectedFilterNext]
missingFilter:
    xor r13d,r13d
    jmp qword ptr [FilterEmpty]
stockFilter:
    jmp qword ptr [SelectedFilterOriginal]
SelectRegionalFilter ENDP

; The manager's previous selection may exceed the new list after a
; region switch. The native vector stores two DWORDs per subfilter.
CheckSubfilter PROC
    mov rax,[rdi+10h]
    test rax,rax
    jz noSubfilter
    mov rdx,[rdi+18h]
    sub rdx,rax
    jb noSubfilter
    shr rdx,3
    cmp rbx,rdx
    jae noSubfilter
    jmp qword ptr [SubfilterOriginal]
noSubfilter:
    xor r13d,r13d
    jmp qword ptr [FilterEmpty]
CheckSubfilter ENDP

; The first selector receives the session GUID, the second asks the
; session manager. Only replace their confirmed indexed loads.
SelectProductFilter PROC
    movzx edx,word ptr [rax+18h]
    cmp edx,8
    jb stockProductFilter
    mov rcx,rbx
    mov r8d,1
    call RegionalFilter
    jmp qword ptr [ProductFilterNext]
stockProductFilter:
    jmp qword ptr [ProductFilterOriginal]
SelectProductFilter ENDP

SelectItemFilter PROC
    movzx edx,ax
    cmp edx,8
    jb stockItemFilter
    mov rcx,rbx
    mov r8d,2
    call RegionalFilter
    jmp qword ptr [ItemFilterNext]
stockItemFilter:
    jmp qword ptr [ItemFilterOriginal]
SelectItemFilter ENDP

BlueprintRow MACRO site, fieldId
    LOCAL stock, missing
Select&site PROC
    cmp rbx,24
    jb stock
    mov rcx,r13
    mov rdx,rbx
    mov r8d,fieldId
    sub rsp,20h
    call RegionalColor
    add rsp,20h
    bt rax,32
    jnc missing
    mov eax,eax
    jmp qword ptr [BlueprintNext]
missing:
    jmp qword ptr [BlueprintMissing]
stock:
    jmp qword ptr [site&Original]
Select&site ENDP
ENDM
BlueprintRow Console,3
BlueprintRow Blueprint,2

SelectQuest PROC
    cmp rax,8
    jb stockQuest
    mov rcx,r13
    mov rdx,rax
    mov r8d,1
    sub rsp,20h
    call RegionalColor
    add rsp,20h
    bt rax,32
    jnc skipQuest
    mov ecx,eax
    jmp qword ptr [QuestNext]
skipQuest:
    jmp qword ptr [QuestMissing]
stockQuest:
    jmp qword ptr [QuestOriginal]
SelectQuest ENDP

; The Ubisoft tail consumes ECX before overwriting it. Missing colours
; leave the incoming fallback in EDI untouched.
SelectGhost PROC
    cmp rbx,8
    jb stockGhost
    sub rsp,30h
    mov [rsp+20h],rcx
    mov rcx,rax
    mov rdx,rbx
    xor r8d,r8d
    call RegionalColor
    mov rcx,[rsp+20h]
    add rsp,30h
    bt rax,32
    cmovc edi,eax
    jmp qword ptr [GhostNext]
stockGhost:
    jmp qword ptr [GhostOriginal]
SelectGhost ENDP

; R14 is HarborPropFeature. Both loops use the same six-QWORD stride.
SelectHarbor PROC
    cmp ax,8
    jb stockHarbor
    cmp ax,32
    jae stockHarbor
    movzx edx,ax
    mov rcx,r14
    sub rsp,20h
    call HarborLists
    add rsp,20h
    test rax,rax
    jz missingHarbor
    mov r14,rax
    xor esi,esi
    jmp qword ptr [HarborListsNext]
missingHarbor:
    jmp qword ptr [HarborEnd]
stockHarbor:
    jmp qword ptr [HarborOriginal]
SelectHarbor ENDP

; The takeover path resolves its property after the ordinal check.
; Permit only that lookup until the frame has a confirmed regular list.
AllowHarbor PROC
    cmp ax,8
    jb stockLimit
    cmp ax,32
    jb extendedLookup
stockLimit:
    jmp qword ptr [HarborLimitOriginal]
extendedLookup:
    jmp qword ptr [HarborLookup]
AllowHarbor ENDP

ExcludeHarbor PROC
    movzx edx,word ptr [rbp+7fh]
    cmp edx,8
    jb originalExclude
    mov rcx,rax
    sub rsp,20h
    call HarborLists
    add rsp,20h
    test rax,rax
    jz noExclusionRow
    ; Only the exclusion loop reads this saved local after the lookup.
    mov word ptr [rbp+7fh],0
originalExclude:
    jmp qword ptr [HarborExcludeOriginal]
noExclusionRow:
    jmp qword ptr [HarborAbort]
ExcludeHarbor ENDP

; The GUID lookup has succeeded. Preserve the native path for all
; stock and out-of-range values. RDX supplies the four drawing floats.
SelectPathColor PROC
    movzx ecx,word ptr [rax+10h]
    cmp ecx,8
    jb stockPath
    cmp ecx,32
    jae stockPath
    mov edx,ecx
    mov rcx,[rsi+18h]
    sub rsp,20h
    call RegionalPathColor
    add rsp,20h
    test rax,rax
    jz missingPath
    mov ecx,eax
    mov rdx,[rsi+18h]
    jmp qword ptr [PathColorDraw]
missingPath:
    jmp qword ptr [PathColorSkip]
stockPath:
    jmp qword ptr [PathColorOriginal]
SelectPathColor ENDP

; AX would replace the Region pointer in RAX. Keep it intact for
; the stock path. The original epilogue restores RBP and R14.
SelectHappiness PROC
    movzx r8d,word ptr [rax+18h]
    cmp r8d,8
    jb stockHappiness
    cmp r8d,32
    jae stockHappiness
    mov rcx,r14
    mov rdx,rbp
    sub rsp,20h
    call RegionalHappiness
    add rsp,20h
    jmp qword ptr [HappinessDone]
stockHappiness:
    jmp qword ptr [HappinessOriginal]
SelectHappiness ENDP

; Resolve once before the feedback ship vector can shrink. Its native
; GUID slot at RSP+4Ch is unused until the two branches rejoin.
SelectTransferStart PROC
    cmp ax,8
    jb stockStart
    cmp ax,32
    jae stockStart
    movzx r14d,ax
    mov [rbp+77h],ax
    mov edx,r14d
    mov rcx,rsi
    sub rsp,20h
    call RegionalTransferShip
    add rsp,20h
    test eax,eax
    jz missingShip
    mov [rsp+4ch],eax
    jmp qword ptr [TransferStartNext]
missingShip:
    jmp qword ptr [TransferMissing]
stockStart:
    jmp qword ptr [TransferStartOriginal]
SelectTransferStart ENDP

SelectTransferRow PROC
    cmp r14w,8
    jb stockRow
    mov eax,[rsp+4ch]
    jmp qword ptr [TransferRowNext]
stockRow:
    jmp qword ptr [TransferRowOriginal]
SelectTransferRow ENDP

; The route builder tests EDX for zero before the native asset lookup.
SelectTransferRoute PROC
    cmp ax,8
    jb stockRoute
    cmp ax,32
    jae stockRoute
    movzx edx,ax
    mov rcx,rbx
    sub rsp,20h
    call RegionalTransferShip
    add rsp,20h
    mov edx,eax
    jmp qword ptr [TransferRouteNext]
stockRoute:
    jmp qword ptr [TransferRouteOriginal]
SelectTransferRoute ENDP

; The first four paths have already bypassed regional selection for
; a common SetBuff. The panel still has the region in AX before its test.
SetRow MACRO site, prop, ordinal, dest
    LOCAL stock
Select&site PROC
    IFIDNI <site>,<SetPanel>
        cmp dword ptr [r13+10h],0
        jne stock
    ENDIF
    cmp ordinal,8
    jb stock
    cmp ordinal,32
    jae stock
    sub rsp,30h
    ; The change path consumes the previous RCX at the continuation.
    mov [rsp+20h],rcx
    movzx edx,ordinal
    mov rcx,prop
    call RegionalSetBuff
    mov rcx,[rsp+20h]
    add rsp,30h
    mov dest,eax
    jmp qword ptr [site&Next]
stock:
    jmp qword ptr [site&Original]
Select&site ENDP
ENDM
SetRow SetList,rcx,r12w,edx
SetRow SetScope,r13,<word ptr [rbp-35h]>,esi
SetRow SetLookup,r14,r12w,edx
SetRow SetChange,r14,r13w,edx
SetRow SetPanel,r13,ax,edx

SelectPopup MACRO site, indexReg, outputReg
    LOCAL stock
Select&site PROC
    cmp indexReg,8
    jb stock
    mov rcx,rax
    mov rdx,indexReg
    sub rsp,20h
    call CraftingFilter
    add rsp,20h
    mov outputReg,eax
    jmp qword ptr [site&Next]
stock:
    jmp qword ptr [site&Original]
Select&site ENDP
ENDM
SelectPopup PopupMain,rbx,eax
SelectPopup PopupLeft,rdi,edx
SelectPopup PopupRight,rbx,edx
SelectPopup PopupOpen,rdi,edi

; The next native instruction compares the returned begin/end pointers.
SelectCraftList PROC
    movzx edx,word ptr [rbx+50h]
    cmp edx,8
    jb stockList
    mov rcx,rax
    xor r8d,r8d
    sub rsp,30h
    lea r9,[rsp+20h]
    call RegionalList
    mov rsi,[rsp+20h]
    mov rbx,rax
    add rsp,30h
    jmp qword ptr [CraftListNext]
stockList:
    jmp qword ptr [CraftListOriginal]
SelectCraftList ENDP

; The property after a hit can itself be absent. Mark extras exhausted
; before rejoining the getter so a null result cannot retry forever.
SelectCraftLookup PROC
    cmp ebx,7
    jne stockLookup
    mov rcx,rbp
    mov edx,edi
    sub rsp,20h
    call HasCraftItem
    add rsp,20h
    test al,al
    jz stockLookup
    mov ebx,8
    jmp qword ptr [CraftLookupNext]
stockLookup:
    jmp qword ptr [CraftLookupOriginal]
SelectCraftLookup ENDP

SelectCraftIndex PROC
    lea rcx,[r14-0d0h]
    mov edx,esi
    mov r8d,r15d
    mov r9,[rbp+10h]
    sub rsp,20h
    call IndexCraftItems
    add rsp,20h
    jmp qword ptr [CraftIndexOriginal]
SelectCraftIndex ENDP

SelectCommuter MACRO site, isSecond
    LOCAL stock
Select&site PROC
    cmp ax,8
    jb stock
    mov rcx,r13
    movzx edx,ax
    mov r8d,1
    sub rsp,30h
    lea r9,[rsp+20h]
    call RegionalList
    mov rcx,[rsp+20h]
    add rsp,30h
    IF isSecond
        mov r13,rax
        mov rax,rcx
    ELSE
        mov [rsp+48h],rax
    ENDIF
    jmp qword ptr [site&Next]
stock:
    jmp qword ptr [site&Original]
Select&site ENDP
ENDM
SelectCommuter CommuterFirst,0
SelectCommuter CommuterSecond,1

; Only the first settlement uses this table. Repeats and other
; participants still read their own fields immediately after it.
SelectArticle PROC
    cmp rax,8
    jb stockArticle
    mov rcx,r14
    mov edx,eax
    xor r8d,r8d
    sub rsp,20h
    call RegionSignal
    add rsp,20h
    mov edx,eax
    jmp qword ptr [ArticleNext]
stockArticle:
    jmp qword ptr [ArticleOriginal]
SelectArticle ENDP

; Keep the group separate from the state and leave FFFF reset upstream.
SelectState PROC
    cmp rax,8
    jb stockState
    sub rsp,30h
    mov [rsp+20h],edx
    mov rcx,rbx
    mov edx,eax
    mov r8d,1
    call RegionSignal
    mov edx,[rsp+20h]
    add rsp,30h
    mov r8d,eax
    jmp qword ptr [StateNext]
stockState:
    jmp qword ptr [StateOriginal]
SelectState ENDP

; All six tests have an aligned caller frame. Preserve the active
; condition (R9), difficulty (R9W), zero (R10) and the original index.
WorldMask MACRO site, source
    LOCAL stock, rejected
Check&site PROC
    IFIDNI <source>,<island>
        movsx rdx,r8w
    ELSEIFIDNI <source>,<resource>
        movsx rdx,word ptr [r10+0Ch]
    ELSEIFIDNI <source>,<fallback>
        mov rdx,r11
    ELSEIFIDNI <source>,<scanner>
        movsx rdx,si
    ELSE
        mov rdx,rbp
    ENDIF
    cmp rdx,8
    jb stock
    IFIDNI <source>,<island>
        ; The next candidate reuses the region even on a failed bit test.
        sub rsp,10h
        mov [rsp],r8
    ENDIF
    sub rsp,40h
    mov [rsp+20h],rdx
    mov [rsp+28h],r9
    mov [rsp+30h],r10
    mov [rsp+38h],r11
    mov ecx,edx
    call RegisteredProductRegion
    mov rdx,[rsp+20h]
    mov r9,[rsp+28h]
    mov r10,[rsp+30h]
    mov r11,[rsp+38h]
    add rsp,40h
    IFIDNI <source>,<island>
        mov r8,[rsp]
        add rsp,10h
    ENDIF
    test al,al
    jz rejected
    IFIDNI <source>,<fallback>
        mov rcx,r11
    ENDIF
    jmp qword ptr [site&Test]
rejected:
    jmp qword ptr [site&Reject]
stock:
    jmp qword ptr [site&Original]
Check&site ENDP
ENDM
WorldMask IslandCandidate,island
WorldMask ResourceFirst,resource
WorldMask ResourceSecond,resource
WorldMask IslandFallback,fallback
WorldMask ScannerPool,scanner
WorldMask NestedPool,nested

; The stock loop already checked bits 0..7. Resume at GameTypes
; only for a published high bit common to the request and condition.
CheckIslandOverlap PROC
    cmp rdx,7
    jb stockOverlap
    mov ecx,[rbx+14h]
    and ecx,[r11+4]
    test ecx,0ffffff00h
    jz noOverlap
    sub rsp,30h
    mov [rsp+20h],r9
    mov [rsp+28h],r11
    call RegisteredOverlap
    mov r9,[rsp+20h]
    mov r11,[rsp+28h]
    add rsp,30h
    test al,al
    jz noOverlap
    jmp qword ptr [IslandOverlapTest]
noOverlap:
    jmp qword ptr [IslandOverlapReject]
stockOverlap:
    jmp qword ptr [IslandOverlapOriginal]
CheckIslandOverlap ENDP

; AX is the session's region. Consume volatile R10 before calling C++.
; The query already owns the shadow space and returns only AL.
CheckNewspaper PROC
    cmp ax,8
    jb paperStock
    cmp ax,32
    jae paperStock
    movzx ecx,ax
    bt dword ptr [r10+178h],ecx
    jnc paperNo
    call RegisteredProductRegion
    jmp qword ptr [NewspaperReturn]
paperNo:
    xor eax,eax
    jmp qword ptr [NewspaperReturn]
paperStock:
    jmp qword ptr [NewspaperOriginal]
CheckNewspaper ENDP

; The native mask predicate sign-extends the WORD to RBX. Reject
; unsupported values before its bounds error and retain the property in R8.
CheckProductMask PROC
    cmp rbx,8
    jb stockProduct
    sub rsp,30h
    mov [rsp+20h],r8
    mov ecx,ebx
    call RegisteredProductRegion
    mov r8,[rsp+20h]
    add rsp,30h
    test al,al
    jz noProduct
    mov rdx,rbx
    jmp qword ptr [ProductMaskTest]
noProduct:
    jmp qword ptr [ProductMaskReject]
stockProduct:
    jmp qword ptr [ProductMaskOriginal]
CheckProductMask ENDP

; The production predicate has its own independent gate. Continue into
; the original DLC intersection and RegionType scan with RAX unchanged.
CheckProductionRegion PROC
    cmp di,8
    jb stockProduction
    sub rsp,30h
    mov [rsp+20h],rax
    movzx ecx,di
    call RegisteredProductRegion
    test al,al
    mov rax,[rsp+20h]
    lea rsp,[rsp+30h]
    jz noProduction
    jmp qword ptr [ProductionDlc]
noProduction:
    jmp qword ptr [ProductionReject]
stockProduction:
    jmp qword ptr [ProductionRegionOriginal]
CheckProductionRegion ENDP

; RAX holds the selected profile, BX the stock fallback. An extra
; wheel borrows its nine copied buttons for the whole painter call.
SelectWheelButtons PROC
    sub rsp,30h
    mov [rsp+20h],rax
    call WheelButtons
    mov r14,rax
    mov rax,[rsp+20h]
    add rsp,30h
    test r14,r14
    jz stockWheelButtons
    jmp qword ptr [WheelButtonsContinue]
stockWheelButtons:
    jmp qword ptr [WheelButtonsOriginal]
SelectWheelButtons ENDP

; The movie count is queried again after every callback. The ninth
; button always belongs to the separate center widget.
CheckWheelIndex PROC
    cmp ebx,8
    jae centerButton
    jmp qword ptr [WheelIndexOriginal]
centerButton:
    jmp qword ptr [WheelCenter]
CheckWheelIndex ENDP

LoadWheelLocation PROC
    sub rsp,40h
    mov [rsp+20h],rcx
    mov [rsp+28h],rdx
    movzx ecx,r14w
    lea rdx,[rsp+30h]
    call WheelLocation
    test al,al
    jz stockLocation
    cmp al,1
    jne skipLocation
    mov edx,[rsp+30h]
    mov r8d,[rsp+34h]
    add rsp,40h
    jmp qword ptr [WheelApplyLocation]
skipLocation:
    add rsp,40h
    jmp qword ptr [WheelSkipLocation]
stockLocation:
    mov rcx,[rsp+20h]
    mov rdx,[rsp+28h]
    add rsp,40h
    jmp qword ptr [WheelLoadOriginal]
LoadWheelLocation ENDP

StoreWheelLocation PROC
    mov rcx,[rsp+0a0h]
    call WriteWheelLocation
    test al,al
    jnz stockStore
    jmp qword ptr [WheelLocationDone]
stockStore:
    jmp qword ptr [WheelStoreOriginal]
StoreWheelLocation ENDP

StoreWheelButton PROC
    sub rsp,30h
    mov [rsp+20h],rcx
    mov [rsp+28h],rdx
    mov ecx,ebx
    lea r9,[rdi+334h]
    mov edx,[r9]
    mov r8d,ebp
    call WriteWheelButton
    mov rcx,[rsp+20h]
    mov rdx,[rsp+28h]
    add rsp,30h
    test al,al
    jnz stockWheelEdit
    jmp qword ptr [WheelButtonDone]
stockWheelEdit:
    jmp qword ptr [WheelEditOriginal]
StoreWheelButton ENDP

; The movie can report a larger count after resize. R12 still borrows
; the input range. RBX is assigned by the displaced LEA or restored on exit.
CheckPinRow PROC
    mov rbx,[r12+8]
    sub rbx,[r12]
    jb endPinRows
    shr rbx,3
    cmp rsi,rbx
    jae endPinRows
    jmp qword ptr [PinRowOriginal]
endPinRows:
    jmp qword ptr [PinRowEnd]
CheckPinRow ENDP

; Only zero/nonzero is live at TEST RCX,RCX. The game resets mode 1
; on an empty list and sends the availability bit to the movie.
CheckOrnaments PROC
    cmp ax,8
    jb stockOrnaments
    movzx edx,ax
    movzx r8d,word ptr [rbx+4d2h]
    add r8d,2
    mov rcx,rbp
    call FirstCategory
    mov rcx,rax
    jmp qword ptr [OrnamentsContinue]
stockOrnaments:
    jmp qword ptr [OrnamentsOriginal]
CheckOrnaments ENDP

; The toggle uses the ornament setting for every nonzero widget mode.
; Retain the native property update, selection calls and movie notification.
ToggleCategories PROC
    cmp ax,8
    jb stockToggle
    movzx edx,ax
    xor r8d,r8d
    cmp dword ptr [rbx+13ch],0
    setne r8b
    add r8d,r8d
    movzx ecx,word ptr [rdi+r8+4d0h]
    test ecx,ecx
    jnz toggleBack
    mov word ptr [rdi+r8+4d0h],1
    inc r8d
    mov rcx,rsi
    call FirstCategory
    test rax,rax
    jz emptyOn
    mov edx,eax
    jmp qword ptr [ToggleOn]
toggleBack:
    mov word ptr [rdi+r8+4d0h],0
    cmp ecx,1
    jne invalidToggle
    mov rcx,rsi
    call FirstCategory
    test rax,rax
    jz emptyOff
    mov edx,eax
    jmp qword ptr [ToggleOff]
emptyOn:
    jmp qword ptr [ToggleEmptyOn]
emptyOff:
    jmp qword ptr [ToggleEmptyOff]
invalidToggle:
    jmp qword ptr [ToggleInvalid]
stockToggle:
    jmp qword ptr [ToggleOriginal]
ToggleCategories ENDP

; Native selector has already pinned the profile at +28h. Return via
; its reference release, with RDI pointing to the caller-owned range.
SelectVisibleList PROC
    cmp word ptr [rax+18h],8
    jb visibleStock
    cmp word ptr [rax+18h],32
    jae visibleStock
    cmp esi,1
    ja visibleStock
    mov rcx,[rsp+48h]
    cmp rcx,[VisibleUpdateReturn]
    je visibleExtra
    cmp rcx,[VisibleSceneReturn]
    jne visibleStock
visibleExtra:
    movzx ebx,word ptr [rax+18h]
    mov rcx,[rsp+28h]
    call qword ptr [VisibleSettings]
    movzx edx,word ptr [rax+rsi*2+4d0h]
    cmp edx,2
    jae visibleEmpty
    lea edx,[rdx+rsi*2]
    mov ecx,ebx
    call VisibleList
    test rax,rax
    jz visibleEmpty
    mov rdi,rax
    jmp qword ptr [VisibleRelease]
visibleEmpty:
    add rdi,0a8h
    jmp qword ptr [VisibleRelease]
visibleStock:
    jmp qword ptr [VisibleOriginal]
SelectVisibleList ENDP

; R8 holds the signed region, RCX its row index. Native loops retain
; the header on the stack and read only begin/end. The caller has
; shadow space and reloads the ordinal before consulting the cache.
ChooseCategoryList PROC
    cmp r8,8
    jb stockCategoryList
    mov edx,r8d
    mov rcx,rsi
    cmp dword ptr [rbx+13ch],1
    je ornamentList
    movzx r8d,word ptr [rdi+4d0h]
    cmp r8d,2
    jb buildingColumn
    mov r8d,4
buildingColumn:
    call ExtraCategoryList
    jmp qword ptr [BuildingListContinue]
ornamentList:
    movzx r8d,word ptr [rdi+4d2h]
    add r8d,2
    call ExtraCategoryList
    mov rcx,rax
    jmp qword ptr [OrnamentListContinue]
stockCategoryList:
    jmp qword ptr [ChooseListOriginal]
ChooseCategoryList ENDP

; The three callers already provide aligned shadow space. Reject mode
; and region independently before forming a native array index.
LoadCategory PROC
    mov eax,[rbx+13ch]
    cmp eax,4
    jae categoryNone
    cmp r8,8
    jb categoryReadStock
    cmp r8,32
    jae categoryNone
    sub rsp,30h
    mov [rsp+20h],rdx
    mov edx,r8d
    mov r8d,eax
    mov rcx,rbx
    call LastCategory
    mov rdx,[rsp+20h]
    add rsp,30h
    jmp qword ptr [LoadCategoryContinue]
categoryNone:
    xor eax,eax
    jmp qword ptr [LoadCategoryContinue]
categoryReadStock:
    jmp qword ptr [LoadCategoryOriginal]
LoadCategory ENDP

StoreCategory PROC
    cmp eax,4
    jae categorySkip
    cmp cx,8
    jb categoryWriteStock
    movzx edx,cx
    mov rcx,rbx
    mov r8d,eax
    mov r9d,edi
    call RememberCategory
categorySkip:
    jmp qword ptr [StoreCategoryContinue]
categoryWriteStock:
    jmp qword ptr [StoreCategoryOriginal]
StoreCategory ENDP

ResetCategories PROC
    mov rcx,rsi
    call ForgetCategories
    jmp qword ptr [ResetCategoriesOriginal]
ResetCategories ENDP

; The caller already has an aligned shadow area. Its area scope uses
; +20h..+37h. Store one mask at +38h for both native weight passes.
FestivalMask PROC
IFDEF NMB_ENUM_FESTIVAL_TRIAL
    mov rcx,r12
    mov edx,r14d
    mov r8,r13
    mov r9,[rsp+80h]
    call ChooseFestival
    cmp eax,-2
    je originalChoice
    ; Resume at the original DI validity test and area-scope cleanup.
    mov edi,eax
    xor esi,esi
    mov r14,[rsp+88h]
    jmp qword ptr [FestivalResult]
originalChoice:
ENDIF
    cmp r14,8
    jb stockMask
    mov rcx,r12
    mov edx,r14d
    call AllowedFestivals
    mov [rsp+38h],eax
    lea r14,[rsp+38h]
    jmp qword ptr [FestivalContinue]
stockMask:
    jmp qword ptr [FestivalOriginal]
FestivalMask ENDP

IFDEF NMB_ENUM_FESTIVAL_TRIAL
; Both functions finish reading these scalars before constructing the log
; message in the same frame. Keep no borrowed row across the intervening calls.
FestivalStartRow PROC
    cmp word ptr [rdi+72h],25
    jb useStockStart
    mov rcx,r12
    movzx edx,word ptr [rdi+72h]
    lea r8,[rsp+138h]
    call ActiveFestivalValues
    test al,al
    jz startUnavailable
    lea r14,[rsp+100h]
    xor r12d,r12d
    jmp qword ptr [FestivalStartNext]
startUnavailable:
    ; The original has just set isActive and the start time, before any bonus.
    mov byte ptr [rdi+74h],0
    mov qword ptr [rdi+78h],0
    mov word ptr [rdi+72h],0ffffh
    jmp qword ptr [FestivalStartFailed]
useStockStart:
    jmp qword ptr [FestivalStartOriginal]
FestivalStartRow ENDP

FestivalEndRow PROC
    cmp word ptr [rdi+72h],25
    jb useStockEnd
    mov rcx,rbx
    movzx edx,word ptr [rdi+72h]
    lea r8,[rsp+138h]
    call ActiveFestivalValues
    ; A missing row still requires reversing the manager's stored bonus.
    lea r14,[rsp+100h]
    jmp qword ptr [FestivalEndNext]
useStockEnd:
    jmp qword ptr [FestivalEndOriginal]
FestivalEndRow ENDP

; The seven appended IDs 58..64 mirror ordinals 25..31 with a delta of 33.
; Keep the original table for every stock entry, including its ID gaps.
FestivalDefault PROC
    cmp byte ptr [FestivalPublished],0
    je stockDefault
    cmp si,25
    jb stockDefault
    cmp si,31
    ja stockDefault
    xor edi,edi
    mov [rbp-59h],edi
    lea r12d,[rsi+33]
    jmp qword ptr [FestivalDefaultNext]
stockDefault:
    jmp qword ptr [FestivalDefaultOriginal]
FestivalDefault ENDP

FestivalRead PROC
    cmp byte ptr [FestivalPublished],0
    je stockRead
    cmp r12w,58
    jb stockRead
    cmp r12w,64
    ja stockRead
    lea edi,[r12-33]
    jmp qword ptr [FestivalReadNext]
stockRead:
    jmp qword ptr [FestivalReadOriginal]
FestivalRead ENDP

FestivalWrite PROC
    cmp byte ptr [FestivalPublished],0
    je stockWrite
    movzx eax,word ptr [r8]
    cmp eax,25
    jb stockWrite
    cmp eax,31
    ja stockWrite
    add eax,33
    jmp qword ptr [FestivalWriteNext]
stockWrite:
    jmp qword ptr [FestivalWriteOriginal]
FestivalWrite ENDP

; A stock name and [NONE] already bypass both miss sites. Only a
; four-byte name can match. Follow the reader's small-string layout.
FestivalAction PROC
    cmp byte ptr [FestivalPublished],0
    je stockAction
    cmp qword ptr [rsp+30h],4
    jne stockAction
    lea rcx,[rsp+20h]
    cmp qword ptr [rsp+38h],10h
    cmovae rcx,[rsp+20h]
    call FestivalToken
    test eax,eax
    jz stockAction
    mov r12d,eax
    jmp qword ptr [FestivalActionNext]
stockAction:
    jmp qword ptr [FestivalActionOriginal]
FestivalAction ENDP

FestivalCondition PROC
    cmp byte ptr [FestivalPublished],0
    je stockCondition
    cmp qword ptr [rsp+30h],4
    jne stockCondition
    lea rcx,[rsp+20h]
    cmp qword ptr [rsp+38h],10h
    cmovae rcx,[rsp+20h]
    call FestivalToken
    test eax,eax
    jz stockCondition
    mov r12d,eax
    jmp qword ptr [FestivalConditionNext]
stockCondition:
    jmp qword ptr [FestivalConditionOriginal]
FestivalCondition ENDP

FestivalScan PROC
    cmp si,24
    jne stockScan
    mov rcx,r12
    mov edx,edi
    call FindFestivalEffect
    cmp eax,32
    jae scanMiss
    mov esi,eax
    jmp qword ptr [FestivalScanHit]
scanMiss:
    mov esi,25
    jmp qword ptr [FestivalScanMiss]
stockScan:
    jmp qword ptr [FestivalScanOriginal]
FestivalScan ENDP

FestivalPanel PROC
    cmp word ptr [rdi+72h],25
    jb stockPanel
    movzx r13d,word ptr [rdi+72h]
    mov ecx,r13d
    ; Reuse the consumed area ID temporary. The original adds the
    ; ordinal stride to RSI once, then loads the pair at +7Ch/+80h.
    lea rdx,[rbp+148h]
    call ActiveFestivalDisplay
    test al,al
    jz noPanel
    mov rax,r13
    shl rax,7
    lea rsi,[rbp+0cch]
    sub rsi,rax
    jmp qword ptr [FestivalPanelNext]
noPanel:
    jmp qword ptr [FestivalPanelExit]
stockPanel:
    jmp qword ptr [FestivalPanelOriginal]
FestivalPanel ENDP

FestivalTip PROC
    cmp word ptr [rbx+72h],25
    jb stockTip
    movzx ecx,word ptr [rbx+72h]
    ; The two string helpers use at most four home slots until both
    ; IDs have been consumed. The first local string starts at RSP+28h.
    lea rdx,[rsp+20h]
    call ActiveFestivalDisplay
    test al,al
    jz noTip
    lea rdi,[rsp-5ch]
    jmp qword ptr [FestivalTipNext]
noTip:
    jmp qword ptr [FestivalTipExit]
stockTip:
    jmp qword ptr [FestivalTipOriginal]
FestivalTip ENDP

FestivalEffects PROC
    cmp word ptr [r13+72h],25
    jb stockEffects
    cmp word ptr [r13+72h],32
    jae noEffects
    call qword ptr [FestivalEffectManager]
    mov rbx,rax
    test rax,rax
    jz noEffects
    movzx ecx,word ptr [r13+72h]
    call PinFestivalList
    test rax,rax
    jz noEffects
    mov rsi,[rax+28h]
    mov rax,[rax+30h]
    jmp qword ptr [FestivalEffectsNext]
noEffects:
    jmp qword ptr [FestivalEffectsExit]
stockEffects:
    jmp qword ptr [FestivalEffectsOriginal]
FestivalEffects ENDP

FestivalParade PROC
    cmp word ptr [r13+72h],25
    jb stockParade
    movzx ecx,word ptr [r13+72h]
    call PinFestivalList
    test rax,rax
    jz noParade
    ; The original reads the wagon span at +88h and +90h relative
    ; to the scaled property, including the 38h property header.
    lea r12,[rax-38h]
    jmp qword ptr [FestivalParadeNext]
noParade:
    jmp qword ptr [FestivalParadeExit]
stockParade:
    jmp qword ptr [FestivalParadeOriginal]
FestivalParade ENDP

FestivalDecoration PROC
    cmp word ptr [rbx+72h],25
    jb stockDecoration
    movzx ecx,word ptr [rbx+72h]
    call ActiveFestivalDecoration
    mov esi,eax
    jmp qword ptr [FestivalDecorationNext]
stockDecoration:
    jmp qword ptr [FestivalDecorationOriginal]
FestivalDecoration ENDP

FestivalProtect PROC
    cmp word ptr [rbx+72h],25
    jb stockProtect
    mov rcx,rax
    movzx edx,word ptr [rbx+72h]
    mov r8d,edi
    call ActiveFestivalProtection
    jmp qword ptr [FestivalProtectNext]
stockProtect:
    jmp qword ptr [FestivalProtectOriginal]
FestivalProtect ENDP

FestivalAny PROC
    cmp word ptr [rsi+72h],25
    jb stockAny
    mov rcx,rax
    movzx edx,word ptr [rsi+72h]
    mov r8d,ebx
    call ActiveFestivalProtection
    jmp qword ptr [FestivalAnyNext]
stockAny:
    jmp qword ptr [FestivalAnyOriginal]
FestivalAny ENDP

FestivalWarning PROC
    cmp word ptr [rdi+72h],25
    jb stockWarning
    mov rcx,rbx
    movzx edx,word ptr [rdi+72h]
    lea r8,[rsp+20h]
    call ActiveFestivalWarning
    test al,al
    jz noWarning
    ; The time helper uses only its four home slots. The two original
    ; reads at RBX+RSI+40h/48h use the saved ID and threshold above them.
    lea rbx,[rsp+20h]
    mov rsi,-40h
    jmp qword ptr [FestivalWarningNext]
noWarning:
    jmp qword ptr [FestivalWarningSkip]
stockWarning:
    jmp qword ptr [FestivalWarningOriginal]
FestivalWarning ENDP
ENDIF

UnlockRow PROC
    cmp rdi,5
    jae unlockMissing
    cmp ax,8
    jb unlockStock
    mov rcx,rbx
    movzx edx,ax
    mov r8d,edi
    call ExtraUnlock
    jmp qword ptr [UnlockContinue]
unlockMissing:
    xor eax,eax
    jmp qword ptr [UnlockContinue]
unlockStock:
    jmp qword ptr [UnlockOriginal]
UnlockRow ENDP

AreaUnlockRow PROC
    cmp cx,8
    jb areaStock
    movzx edx,cx
    mov rcx,rbx
    call ExtraAreaUnlocks
    test rax,rax
    jz areaMissing
    ; The original loop forms both bounds from RBX+270h+A0h*CX.
    lea rbx,[rax-270h]
    xor ecx,ecx
areaStock:
    jmp qword ptr [AreaUnlockOriginal]
areaMissing:
    jmp qword ptr [AreaUnlockExit]
AreaUnlockRow ENDP

PopulationRow PROC
    cmp r15w,7
    jbe populationStock
    mov rcx,rbp
    mov rdx,r12
    movzx r8d,r15w
    call ExtraPopulation
    test rax,rax
    jz populationMissing
    ; Only the two vector loads use r12, both relative to 270h.
    lea r12,[rax-270h]
    xor r15d,r15d
    jmp qword ptr [PopulationContinue]
populationMissing:
    jmp qword ptr [PopulationEmpty]
populationStock:
    jmp qword ptr [PopulationOriginal]
PopulationRow ENDP

; The original callers have aligned shadow space at these three sites.
; Signed, invalid region values land outside the unsigned stock range.
ResolverRow PROC
    cmp r13,200h
    jb resolverStock
    mov rcx,rbx
    mov rdx,r13
    sar rdx,6
    call ExtraResolver
    test rax,rax
    jz resolverMissing
    mov r13,rax
    jmp qword ptr [ResolverContinue]
resolverMissing:
    jmp qword ptr [ResolverEmpty]
resolverStock:
    jmp qword ptr [ResolverOriginal]
ResolverRow ENDP

FirstMurmur PROC
    test rcx,rcx
    jz firstExtra
    cmp rax,8
    jb firstStock
firstExtra:
    mov edx,eax
    call ExtraMurmur
    mov esi,eax
    jmp qword ptr [FirstContinue]
firstStock:
    jmp qword ptr [FirstOriginal]
FirstMurmur ENDP

SecondMurmur PROC
    test rax,rax
    jz secondExtra
    cmp rcx,8
    jb secondStock
secondExtra:
    mov edx,ecx
    mov rcx,rax
    call ExtraMurmur
    mov edi,eax
    jmp qword ptr [SecondContinue]
secondStock:
    jmp qword ptr [SecondOriginal]
SecondMurmur ENDP
ENDIF

END
