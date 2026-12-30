/* Test only: writes the place of an exception that the game itself reports without leaving a file.
   crash.txt and up to three small dumps go next to this module. Changes nothing in the game. */
#include <windows.h>
#include <dbghelp.h>
#include <stdio.h>
#pragma comment(lib, "dbghelp.lib")
static wchar_t dir[MAX_PATH];
static volatile LONG lines, dumps;
static void put(HANDLE f, const char *s) { DWORD n; WriteFile(f, s, (DWORD)strlen(s), &n, NULL); }
static int where(DWORD64 a, char *out, size_t n) {
    HMODULE m; char p[MAX_PATH], *b;
    if (!GetModuleHandleExW(6, (LPCWSTR)a, &m) || !GetModuleFileNameA(m, p, MAX_PATH)) { sprintf_s(out, n, "%llx", a); return 0; }
    b = strrchr(p, '\\'); sprintf_s(out, n, "%s+%llx", b ? b + 1 : p, a - (DWORD64)m); return 1;
}
static BOOL code_at(DWORD64 a) {
    MEMORY_BASIC_INFORMATION i;
    return VirtualQuery((void *)a, &i, sizeof i) && i.State == MEM_COMMIT && (i.Protect & 0xF0) && i.Type == MEM_IMAGE;
}
static LONG CALLBACK seen(EXCEPTION_POINTERS *e) {
    DWORD c = e->ExceptionRecord->ExceptionCode; int cpp = c == 0xE06D7363;
    if ((c >> 30) != 3 || InterlockedIncrement(&lines) > 300) return EXCEPTION_CONTINUE_SEARCH;
    static __declspec(thread) int busy; if (busy) return EXCEPTION_CONTINUE_SEARCH; busy = 1;
    CONTEXT *x = e->ContextRecord; SYSTEMTIME t; char b[600], w[320]; wchar_t p[MAX_PATH]; GetLocalTime(&t);
    swprintf_s(p, MAX_PATH, L"%scrash.txt", dir);
    HANDLE f = CreateFileW(p, FILE_APPEND_DATA, 7, NULL, OPEN_ALWAYS, 0, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        where((DWORD64)e->ExceptionRecord->ExceptionAddress, w, sizeof w);
        sprintf_s(b, sizeof b, "\r\n%02d:%02d:%02d.%03d pid %lu thread %lu code %08lX at %s info %llx %llx\r\n", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds,
            GetCurrentProcessId(), GetCurrentThreadId(), c, w, e->ExceptionRecord->ExceptionInformation[0], e->ExceptionRecord->ExceptionInformation[1]); put(f, b);
        sprintf_s(b, sizeof b, " rax %llx rbx %llx rcx %llx rdx %llx rsi %llx rdi %llx r8 %llx r9 %llx r10 %llx r11 %llx r12 %llx r13 %llx r14 %llx r15 %llx\r\n",
            x->Rax, x->Rbx, x->Rcx, x->Rdx, x->Rsi, x->Rdi, x->R8, x->R9, x->R10, x->R11, x->R12, x->R13, x->R14, x->R15); put(f, b);
        /* every code address on the stack: more than the real call chain, but needs no unwind data */
        DWORD64 *s = (DWORD64 *)x->Rsp, *end = (DWORD64 *)((NT_TIB *)NtCurrentTeb())->StackBase; int n = 0;
        for (; s && s < end && n < 60; s++) if (*s > 0x10000 && code_at(*s)) { where(*s, w, sizeof w); sprintf_s(b, sizeof b, "  %s\r\n", w); put(f, b); n++; }
        CloseHandle(f);
    }
    if (!cpp) { LONG d = InterlockedIncrement(&dumps); if (d <= 3) {
        swprintf_s(p, MAX_PATH, L"%scrash%ld.dmp", dir, d); f = CreateFileW(p, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
        if (f != INVALID_HANDLE_VALUE) { MINIDUMP_EXCEPTION_INFORMATION i = { GetCurrentThreadId(), e, FALSE };
            MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), f, MiniDumpWithIndirectlyReferencedMemory | MiniDumpWithThreadInfo, &i, NULL, NULL); CloseHandle(f); } } }
    busy = 0; return EXCEPTION_CONTINUE_SEARCH;
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD r, LPVOID v) { (void)v;
    if (r == DLL_PROCESS_ATTACH) { wchar_t *s; HANDLE f; wchar_t p[MAX_PATH]; char b[80];
        GetModuleFileNameW(h, dir, MAX_PATH); s = wcsrchr(dir, L'\\'); if (s) s[1] = 0;
        swprintf_s(p, MAX_PATH, L"%scrash.txt", dir); f = CreateFileW(p, FILE_APPEND_DATA, 7, NULL, OPEN_ALWAYS, 0, NULL);
        if (f != INVALID_HANDLE_VALUE) { sprintf_s(b, sizeof b, "start pid %lu\r\n", GetCurrentProcessId()); put(f, b); CloseHandle(f); }
        AddVectoredExceptionHandler(1, seen); }
    return TRUE;
}
