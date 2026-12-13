/* Exercise the exact build-local dependency with injected OS failures.
   No game process or real thread is suspended by this executable. */
#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdint.h>

static int failSnapshot, failOpen, failSuspend, failContext, failSet, failResume;
static int protectCall, failProtect, failFlush, active, resumed, opened, illegal;
static int item, failures;
static DWORD64 instructionPointers[2];
static HANDLE WINAPI TestSnapshot(DWORD flags, DWORD pid) {
    (void)flags; (void)pid; item = 0;
    return failSnapshot ? INVALID_HANDLE_VALUE : (HANDLE)(uintptr_t)1;
}
static BOOL WINAPI TestFirst(HANDLE snapshot, LPTHREADENTRY32 te) {
    (void)snapshot; item = 1; te->th32OwnerProcessID = GetCurrentProcessId();
    te->th32ThreadID = 0xFEED0001; return TRUE;
}
static BOOL WINAPI TestNext(HANDLE snapshot, LPTHREADENTRY32 te) {
    (void)snapshot;
    if (item++ == 1) { te->th32ThreadID = 0xFEED0002; return TRUE; }
    SetLastError(ERROR_NO_MORE_FILES); return FALSE;
}
static HANDLE WINAPI TestOpen(DWORD access, BOOL inherit, DWORD id) {
    (void)access; (void)inherit;
    if (active) ++illegal;
    if (++opened == failOpen) return NULL;
    return (HANDLE)(uintptr_t)id;
}
static DWORD WINAPI TestSuspend(HANDLE thread) {
    if ((int)((uintptr_t)thread & 0xFFFF) == failSuspend) return 0xFFFFFFFF;
    ++active; return 0;
}
static DWORD WINAPI TestResume(HANDLE thread) {
    if ((int)((uintptr_t)thread & 0xFFFF) == failResume) return 0xFFFFFFFF;
    --active; ++resumed; return 1;
}
static BOOL WINAPI TestGetContext(HANDLE thread, LPCONTEXT context) {
    if ((int)((uintptr_t)thread & 0xFFFF) == failContext) return FALSE;
    context->Rip = instructionPointers[((uintptr_t)thread & 0xFFFF) - 1]; return TRUE;
}
static BOOL WINAPI TestSetContext(HANDLE thread, const CONTEXT* context) {
    if (active != 2) ++illegal;
    if ((int)((uintptr_t)thread & 0xFFFF) == failSet) return FALSE;
    instructionPointers[((uintptr_t)thread & 0xFFFF) - 1] = context->Rip;
    return TRUE;
}
static BOOL WINAPI TestClose(HANDLE handle) { (void)handle; return TRUE; }
static LPVOID WINAPI TestAlloc(HANDLE heap, DWORD flags, SIZE_T size) {
    if (active) ++illegal;
    return HeapAlloc(heap, flags, size);
}
static BOOL WINAPI TestProtect(LPVOID address, SIZE_T size, DWORD protection, PDWORD old) {
    (void)address; (void)size; (void)protection;
    *old = PAGE_EXECUTE_READ;
    return ++protectCall != failProtect;
}
static BOOL WINAPI TestFlush(HANDLE process, LPCVOID address, SIZE_T size) {
    (void)process; (void)address; (void)size; return !failFlush;
}
#define CreateToolhelp32Snapshot TestSnapshot
#define Thread32First TestFirst
#define Thread32Next TestNext
#define OpenThread TestOpen
#define SuspendThread TestSuspend
#define ResumeThread TestResume
#define GetThreadContext TestGetContext
#define SetThreadContext TestSetContext
#define CloseHandle TestClose
#define HeapAlloc TestAlloc
#define VirtualProtect TestProtect
#define FlushInstructionCache TestFlush
#include NMB_HOOK_SOURCE

static void check(int ok, const char* text) {
    printf("%s %s\n", ok ? "PASS" : "FAIL", text); if (!ok) ++failures;
}
static void reset(void) {
    failSnapshot = failOpen = failSuspend = failContext = failSet = failResume = 0;
    protectCall = failProtect = failFlush = active = resumed = opened = illegal = 0;
    instructionPointers[0] = instructionPointers[1] = 0x1000;
}
int main(void) {
    FROZEN_THREADS threads;
    HOOK_ENTRY hook = {0};
    unsigned char target[16] = {0x90};
    MH_STATUS status;
    hook.pTarget = (void*)(uintptr_t)0x1000;
    hook.pTrampoline = (void*)(uintptr_t)0x2000;
    hook.nIP = 1;
    g_hooks.pItems = &hook; g_hooks.size = 1; g_hHeap = GetProcessHeap();
    reset(); failSnapshot = 1;
    check(Freeze(&threads, 0, ACTION_ENABLE) != MH_OK && !active, "snapshot failure prevents activation");
    reset(); failOpen = 2;
    check(Freeze(&threads, 0, ACTION_ENABLE) != MH_OK && !active && !resumed, "open all handles before any suspension");
    reset(); failSuspend = 2;
    check(Freeze(&threads, 0, ACTION_ENABLE) != MH_OK && !active && resumed == 1, "suspend failure resumes owned earlier suspension");
    reset(); failContext = 2;
    check(Freeze(&threads, 0, ACTION_ENABLE) != MH_OK && !active && resumed == 2, "context failure resumes every stopped thread");
    check(instructionPointers[0] == 0x2000 && instructionPointers[1] == 0x1000 && !hook.isEnabled && !illegal,
        "failed activation may leave equivalent original trampoline reachable; retain it");
    reset(); failSet = 2;
    check(Freeze(&threads, 0, ACTION_ENABLE) != MH_OK && !active && resumed == 2, "IP adjustment failure is not ignored");
    reset(); status = Freeze(&threads, 0, ACTION_ENABLE);
    check(status == MH_OK && active == 2 && !illegal, "freeze has no allocation or handle opening while stopped");
    check(Unfreeze(&threads) && !active && resumed == 2, "successful transaction resumes retained handles");
    reset(); status = Freeze(&threads, 0, ACTION_ENABLE); failResume = 2;
    check(status == MH_OK && !Unfreeze(&threads), "resume failure is reported rather than successful cleanup");
    reset(); hook.pTarget = target; hook.pDetour = target + 8;
    failProtect = 1;
    check(EnableHookLL(0, TRUE) != MH_OK && target[0] == 0x90, "initial protection failure prevents write");
    reset(); failProtect = 2;
    check(EnableHookLL(0, TRUE) != MH_OK && hook.isEnabled, "restore failure reports failure and retains changed-byte ownership");
    reset(); failFlush = 1;
    check(EnableHookLL(0, TRUE) != MH_OK, "cache flush failure is reported");
    {
        const void* start = NULL;
        unsigned char expected[7];
        SIZE_T size = 0;
        reset();
        memset(target, 0x90, sizeof(target));
        hook.pTarget = target + 5;
        hook.pDetour = target + 13;
        hook.patchAbove = FALSE;
        check(NmbMinHookGetPatch(hook.pTarget, &start, expected, sizeof(expected), &size)
            && start == target + 5 && size == 5 && target[5] == 0x90,
            "backend describes ordinary write without changing target");
        check(EnableHookLL(0, TRUE) == MH_OK && !memcmp(start, expected, size),
            "ordinary described bytes match the backend write");

        hook.patchAbove = TRUE;
        check(NmbMinHookGetPatch(hook.pTarget, &start, expected, sizeof(expected), &size)
            && start == target && size == 7 && target[0] == 0x90,
            "patch-above includes the separate short jump at the entry");
        check(EnableHookLL(0, TRUE) == MH_OK && !memcmp(start, expected, size),
            "patch-above described bytes match the backend write");
        check(!NmbMinHookGetPatch(hook.pTarget, &start, expected, 5, &size)
            && !NmbMinHookGetPatch(target + 1, &start, expected, sizeof(expected), &size),
            "undersized buffer and unknown target reject the metadata query");
    }
    printf("%d failure(s)\n", failures);
    return failures ? 1 : 0;
}
