/* Test only, Ubisoft 34203. Watches the job that closes a game step (E7110) and counts how often it starts while a
   region still computes. race.ini next to this module: delay1 delay2 fix slow [milliseconds milliseconds 0/1 milliseconds], read again while running.
   delay1: pause after the first region of a step was started (E61F3). delay2: pause after the group was started (E4491).
   fix:    mark every region as unfinished before the first one starts.
   slow:   pause at the start of the last region's step, as a slow computer or a large region would need. */
#include <windows.h>
#include <stdio.h>
#include <intrin.h>
typedef unsigned long long U;
static BYTE *base; static wchar_t dir[MAX_PATH];
static void *(*o_prepare)(BYTE *), *(*o_close)(BYTE *), *(*o_tick)(BYTE *), *(*o_queue)(void *, unsigned, void *, void *, U);
static BYTE *region[32]; static volatile LONG done[32], running[32]; static int count, active, first;
static volatile LONG steps, early, overlap, lines; static int delay1, delay2, fix, slow;
static void say(const char *f, ...) {
    char b[400]; wchar_t p[MAX_PATH]; SYSTEMTIME t; va_list a; int n; DWORD w; HANDLE h;
    GetLocalTime(&t); n = sprintf_s(b, sizeof b, "%02d:%02d:%02d.%03d ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    va_start(a, f); n += vsprintf_s(b + n, sizeof b - n, f, a); va_end(a); strcat_s(b, sizeof b, "\r\n");
    swprintf_s(p, MAX_PATH, L"%srace.txt", dir); h = CreateFileW(p, FILE_APPEND_DATA, 7, NULL, OPEN_ALWAYS, 0, NULL);
    if (h != INVALID_HANDLE_VALUE) { WriteFile(h, b, (DWORD)strlen(b), &w, NULL); CloseHandle(h); }
}
static void config(void) {
    wchar_t p[MAX_PATH]; char b[80] = ""; DWORD n = 0; int x = 0, y = 0, z = 0, w = 0; HANDLE h;
    swprintf_s(p, MAX_PATH, L"%srace.ini", dir); h = CreateFileW(p, GENERIC_READ, 7, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return;
    ReadFile(h, b, 70, &n, NULL); CloseHandle(h);
    if (sscanf_s(b, "%d %d %d %d", &x, &y, &z, &w) >= 3 && (x != delay1 || y != delay2 || z != fix || w != slow)) { delay1 = x; delay2 = y; fix = z; slow = w; say("config delay1 %d delay2 %d fix %d slow %d", x, y, z, w); }
}
/* dispatcher, once per step before any region starts: the participants are final here */
static void *prepare(BYTE *g) {
    void *r = o_prepare(g); BYTE **p = *(BYTE ***)(g + 0x10), **e = *(BYTE ***)(g + 0x18); int n = 0; LONG s = InterlockedIncrement(&steps);
    active = -1; first = 1;
    for (; p < e && n < 32; p++) if (*p) {
        if (region[n] == *p && running[n]) { InterlockedIncrement(&overlap); if (InterlockedIncrement(&lines) < 300) say("OVERLAP step %ld region %d still computes", s, n); }
        else running[n] = 0;
        region[n] = *p; done[n] = 0; if (*p == *(BYTE **)(g + 0x30)) active = n;
        if (fix) _InterlockedExchange8((char *)*p + 8, 0);
        n++;
    }
    count = n;
    if (s % 20 == 1) config();
    if (s % 200 == 1) say("step %ld regions %d shown %d early %ld overlap %ld", s, n, active, early, overlap);
    return r;
}
static void *tick(BYTE *s) {
    int i; void *r;
    for (i = 0; i < count && region[i] != s; i++);
    if (i < count) InterlockedIncrement(&running[i]);
    if (slow && i == count - 1) Sleep(slow);
    r = o_tick(s);
    if (i < 32 && region[i] == s) { InterlockedDecrement(&running[i]); InterlockedExchange(&done[i], 1); }
    return r;
}
static void *closing(BYTE *c) {
    int i, open = 0, which = -1;
    for (i = 0; i < count; i++) if (!done[i]) { open++; which = i; }
    if (open) { InterlockedIncrement(&early); if (InterlockedIncrement(&lines) < 300) say("EARLY step %ld open %d of %d, region %d", steps, open, count, which); }
    return o_close(c);
}
static void *queue(void *a, unsigned b, void *c, void *d, U e) {
    U from = (U)_ReturnAddress() - (U)base; void *r = o_queue(a, b, c, d, e);
    if (from == 0xE61F8 && first) { first = 0; if (delay1) Sleep(delay1); }
    if (from == 0xE4496 && delay2) Sleep(delay2);
    return r;
}
static int hook(U rva, void *to, void **old, int n, const char *want) {
    BYTE *t = base + rva, *m, j[14] = { 0xFF, 0x25 }; DWORD p; U a = (U)to;
    if (memcmp(t, want, n)) return 0;
    m = VirtualAlloc(NULL, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); if (!m) return 0;
    memcpy(m, t, n); memcpy(j + 6, &a, 8); a = (U)t + n; memcpy(m + n, "\xFF\x25\0\0\0\0", 6); memcpy(m + n + 6, &a, 8); *old = m;
    VirtualProtect(t, n, PAGE_EXECUTE_READWRITE, &p); memcpy(t, j, 14); VirtualProtect(t, n, p, &p); FlushInstructionCache(GetCurrentProcess(), t, n); return 1;
}
#define SAVES "\x40\x55\x53\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57"
BOOL WINAPI DllMain(HINSTANCE h, DWORD r, LPVOID v) {
    wchar_t *s; int k; (void)v;
    if (r != DLL_PROCESS_ATTACH) return TRUE;
    GetModuleFileNameW(h, dir, MAX_PATH); s = wcsrchr(dir, L'\\'); if (s) s[1] = 0; base = (BYTE *)GetModuleHandleW(NULL);
    /* runs before the game starts its threads, so nobody executes these bytes yet */
    k = hook(0xE6230, prepare, (void **)&o_prepare, 18, SAVES "\x48\x8d\x6c\x24\xe1") + hook(0xE7110, closing, (void **)&o_close, 18, SAVES "\x48\x8d\x6c\x24\xe1")
      + hook(0xE8340, tick, (void **)&o_tick, 21, SAVES "\x48\x8d\xac\x24\x48\xfe\xff\xff") + hook(0xCA070, queue, (void **)&o_queue, 16, "\x48\x89\x5c\x24\x20\x56\x57\x41\x54\x48\x83\xec\x20\x49\x8b\x00");
    config(); say("start pid %lu hooks %d of 4", GetCurrentProcessId(), k); return TRUE;
}
