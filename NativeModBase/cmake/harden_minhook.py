"""Apply bounded, hash-pinned failure handling changes to a build-local copy.

Upstream sources and its license are preserved. No new trampoline/decoder is
introduced. Never silently apply these edits to a different MinHook revision.
"""
import hashlib
from pathlib import Path
import sys

raw = Path(sys.argv[1]).read_bytes()
if hashlib.sha256(raw).hexdigest() != 'edcce4c81985d7dd5b73feae96d6498c8f749b1bca4c3d2d9926ea9a17a84755':
    raise SystemExit('MinHook hook.c identity differs; review dependency before updating the patch')
s = raw.decode('utf-8-sig').replace('\r\n', '\n')
def replace(old, new):
    global s
    if s.count(old) != 1:
        raise SystemExit('MinHook patch anchor missing or ambiguous: ' + old[:80])
    s = s.replace(old, new)

replace('#include "../include/MinHook.h"', '#include <MinHook.h>')
replace('    LPDWORD pItems;         // Data heap', '    HANDLE* handles;       // Opened BEFORE suspending any thread\n    UINT suspended;\n    LPDWORD pItems;         // Data heap')
replace('static VOID ProcessThreadIPs(HANDLE hThread, UINT pos, UINT action)', 'static BOOL ProcessThreadIPs(HANDLE hThread, UINT pos, UINT action)')
replace('    if (!GetThreadContext(hThread, &c))\n        return;', '    if (!GetThreadContext(hThread, &c))\n        return FALSE;')
replace('            SetThreadContext(hThread, &c);', '            if (!SetThreadContext(hThread, &c)) return FALSE;')
replace('    }\n}\n\n//-------------------------------------------------------------------------\nstatic BOOL EnumerateThreads', '    }\n    return TRUE;\n}\n\n//-------------------------------------------------------------------------\nstatic BOOL EnumerateThreads')
start = s.index('static MH_STATUS Freeze(')
end = s.index('//-------------------------------------------------------------------------\nstatic MH_STATUS EnableHookLL', start)
s = s[:start] + '''/* NativeModBase hardening: retain handles, never allocate/open after the
   first suspension, check every thread result and resume all owned suspensions.
   This is a startup transaction over the enumerated threads, not a claim that
   Windows prevents thread creation after the snapshot. */
static BOOL Unfreeze(PFROZEN_THREADS pThreads)
{
    UINT i;
    BOOL ok = TRUE;
    for (i = 0; i < pThreads->suspended; ++i)
        if (ResumeThread(pThreads->handles[i]) == 0xFFFFFFFF) ok = FALSE;
    if (pThreads->handles != NULL)
    {
        for (i = 0; i < pThreads->size; ++i)
            if (pThreads->handles[i] != NULL) CloseHandle(pThreads->handles[i]);
        HeapFree(g_hHeap, 0, pThreads->handles);
    }
    if (pThreads->pItems != NULL) HeapFree(g_hHeap, 0, pThreads->pItems);
    pThreads->pItems = NULL;
    pThreads->handles = NULL;
    pThreads->suspended = 0;
    return ok;
}

static MH_STATUS Freeze(PFROZEN_THREADS pThreads, UINT pos, UINT action)
{
    UINT i;
    pThreads->pItems = NULL;
    pThreads->handles = NULL;
    pThreads->capacity = pThreads->size = pThreads->suspended = 0;
    if (!EnumerateThreads(pThreads)) return MH_ERROR_MEMORY_ALLOC;
    if (!pThreads->size) return MH_OK;
    pThreads->handles = (HANDLE*)HeapAlloc(g_hHeap, HEAP_ZERO_MEMORY, pThreads->size * sizeof(HANDLE));
    if (!pThreads->handles) { Unfreeze(pThreads); return MH_ERROR_MEMORY_ALLOC; }
    for (i = 0; i < pThreads->size; ++i)
    {
        pThreads->handles[i] = OpenThread(THREAD_ACCESS, FALSE, pThreads->pItems[i]);
        if (!pThreads->handles[i]) { Unfreeze(pThreads); return MH_UNKNOWN; }
    }
    for (i = 0; i < pThreads->size; ++i)
    {
        if (SuspendThread(pThreads->handles[i]) == 0xFFFFFFFF)
        { Unfreeze(pThreads); return MH_UNKNOWN; }
        ++pThreads->suspended;
    }
    /* Stop the full collected set before changing any instruction pointer. */
    for (i = 0; i < pThreads->size; ++i)
    {
        if (!ProcessThreadIPs(pThreads->handles[i], pos, action))
        { Unfreeze(pThreads); return MH_UNKNOWN; }
    }
    return MH_OK;
}

''' + s[end:]
replace('''    VirtualProtect(pPatchTarget, patchSize, oldProtect, &oldProtect);

    // Just-in-case measure.
    FlushInstructionCache(GetCurrentProcess(), pPatchTarget, patchSize);

    pHook->isEnabled   = enable;
    pHook->queueEnable = enable;

    return MH_OK;''', '''    /* The bytes changed: retain accurate ownership even if restoration fails.
       Host keeps all reachable trampolines resident on every activation error. */
    pHook->isEnabled   = enable;
    pHook->queueEnable = enable;
    {
        BOOL restored = VirtualProtect(pPatchTarget, patchSize, oldProtect, &oldProtect);
        BOOL flushed = FlushInstructionCache(GetCurrentProcess(), pPatchTarget, patchSize);
        return restored && flushed ? MH_OK : MH_ERROR_MEMORY_PROTECT;
    }''')
if s.count('Unfreeze(&threads);') != 4:
    raise SystemExit('Unexpected number of thread cleanup call sites')
s = s.replace('Unfreeze(&threads);', 'if (!Unfreeze(&threads)) status = MH_UNKNOWN;')
# Describe the same bytes EnableHookLL writes using its internal relay and
# patchAbove flag. Never use live bytes as the expected post-activation image.
s += '''
/* Only after ApplyQueued. Reuse its checked suspension/cleanup path. */
MH_STATUS WINAPI NmbStartupEdit(BOOL (WINAPI *edit)(void*), void* context)
{
    MH_STATUS status = MH_ERROR_NOT_INITIALIZED;
    EnterSpinLock();
    if (g_hHeap != NULL)
    {
        FROZEN_THREADS threads;
        status = Freeze(&threads, ALL_HOOKS_POS, ACTION_APPLY_QUEUED);
        if (status == MH_OK)
        {
            if (!edit(context)) status = MH_ERROR_MEMORY_PROTECT;
            if (!Unfreeze(&threads)) status = MH_UNKNOWN;
        }
    }
    LeaveSpinLock();
    return status;
}

/* Private host helper. The backend still owns all code writes. */
BOOL WINAPI NmbMinHookGetPatch(LPVOID target, LPCVOID* address, LPBYTE expected,
    SIZE_T capacity, SIZE_T* size)
{
    BOOL ok = FALSE;
    EnterSpinLock();
    if (g_hHeap != NULL)
    {
        UINT pos = FindHookEntry(target);
        if (pos != INVALID_HOOK_POS)
        {
            PHOOK_ENTRY hook = &g_hooks.pItems[pos];
            SIZE_T length = sizeof(JMP_REL) + (hook->patchAbove ? sizeof(JMP_REL_SHORT) : 0);
            if (capacity >= length)
            {
                const BYTE* start = (const BYTE*)hook->pTarget - (hook->patchAbove ? sizeof(JMP_REL) : 0);
                JMP_REL jump = {0xE9, (UINT32)((ULONG_PTR)hook->pDetour - ((ULONG_PTR)start + sizeof(JMP_REL)))};
                memcpy(expected, &jump, sizeof(jump));
                if (hook->patchAbove)
                {
                    JMP_REL_SHORT entry = {0xEB, (UINT8)(0 - (sizeof(JMP_REL_SHORT) + sizeof(JMP_REL)))};
                    memcpy(expected + sizeof(jump), &entry, sizeof(entry));
                }
                *address = start;
                *size = length;
                ok = TRUE;
            }
        }
    }
    LeaveSpinLock();
    return ok;
}
'''
Path(sys.argv[2]).write_bytes(s.replace('\n', '\r\n').encode('utf-8'))
