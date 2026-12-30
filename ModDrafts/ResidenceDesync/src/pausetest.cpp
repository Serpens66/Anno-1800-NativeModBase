/* Test only, Ubisoft 34203. Records every pause and speed request that reaches the pause manager, and each change of the
   state. Leaves the two senders alone, NativeModBase owns the one for menus. */
#include <windows.h>
#include <stdio.h>
#include <intrin.h>
#include <string>
typedef unsigned long long U;
static BYTE *base; static wchar_t dir[MAX_PATH];
static void (*o_request)(BYTE *, const std::string *, int, BYTE, BYTE), (*o_reset)(BYTE *), (*o_commit)(BYTE *);
static void (*o_go)(BYTE *);
static void say(const char *f, ...) {
    char b[700]; wchar_t p[MAX_PATH]; SYSTEMTIME t; va_list a; int n; DWORD w; HANDLE h;
    GetLocalTime(&t); n = sprintf_s(b, sizeof b, "%02d:%02d:%02d.%03d ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    va_start(a, f); n += vsprintf_s(b + n, sizeof b - n - 3, f, a); va_end(a); strcat_s(b, sizeof b, "\r\n");
    swprintf_s(p, MAX_PATH, L"%spause.txt", dir); h = CreateFileW(p, FILE_APPEND_DATA, 7, NULL, OPEN_ALWAYS, 0, NULL);
    if (h != INVALID_HANDLE_VALUE) { WriteFile(h, b, (DWORD)strlen(b), &w, NULL); CloseHandle(h); }
}
static bool multi() { BYTE *g = *(BYTE **)(base + 0x62D08B0); return g && g[-8 + 0x62]; }
static unsigned tick() { BYTE *g = *(BYTE **)(base + 0x62B6F68); return g ? *(unsigned *)(g + 0x80) : 0; }
struct Node { Node *left, *parent, *right; char color, nil; char pad[6]; std::string name; int state; };
static_assert(offsetof(Node, name) == 0x20 && offsetof(Node, state) == 0x40);
template<class F> static void each(Node *n, F f) { if (n->nil) return; each(n->left, f); f(n); each(n->right, f); }
static Node *root(BYTE *m) { return (*(Node **)(m + 0x40))->parent; }
static std::string votes(BYTE *m) { std::string s; each(root(m), [&](Node *n) { s += n->name + "=" + std::to_string(n->state) + " "; }); return s; }
static void state(const char *what, BYTE *m) {
    say("  %s tick %u pending %d current %d speed %d lock %d votes %s", what, tick(), *(int *)(m + 0x34), *(int *)(m + 0x38), *(int *)(m + 0x3C), m[0x58], votes(m).c_str());
}
static void request(BYTE *m, const std::string *who, int s, BYTE over, BYTE mp) {
    U from = (U)_ReturnAddress() - (U)base; std::string name = *who;
    say("REQUEST '%s' state %d override %d mp %d from %llX multi %d", name.c_str(), s, over, mp, from, multi());
    o_request(m, who, s, over, mp); state("after", m);
}
static void reset(BYTE *m) { o_reset(m); say("RESET tick %u", tick()); }
static void commit(BYTE *m) { int a = *(int *)(m + 0x38), b = *(int *)(m + 0x34); o_commit(m); if (a != b) { say("COMMIT %d -> %d tick %u", a, b, tick()); } }
static void local(const char *what, BYTE *m, void *ret) {
    void *s[8]; char b[200] = ""; int n = CaptureStackBackTrace(2, 7, s, NULL);
    for (int i = 0; i < n; i++) sprintf_s(b + strlen(b), sizeof b - strlen(b), " %llX", (U)s[i] - (U)base);
    say("LOCAL %s from %llX stack%s current %d tick %u", what, (U)ret - (U)base, b, *(int *)(m + 0x38), tick());
}
static void go(BYTE *m) { local("Continued", m, _ReturnAddress()); o_go(m); }
static bool put(U rva, void *to, void **old, int n, const char *want, int wn, int rel) {   /* rel: offset of a mov rax,[rip+x] inside the moved bytes */
    BYTE *t = base + rva, *m, *w, j[14] = { 0xFF, 0x25 }; DWORD p; U a = (U)to;
    if (memcmp(t, want, wn)) return false;
    w = m = (BYTE *)VirtualAlloc(NULL, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); if (!m) return false;
    if (rel < 0) { memcpy(w, t, n); w += n; }
    else {
        memcpy(w, t, rel); w += rel; U g = (U)(t + rel + 7) + *(int *)(t + rel + 3);
        *w++ = 0x48; *w++ = 0xB8; memcpy(w, &g, 8); w += 8; *w++ = 0x48; *w++ = 0x8B; *w++ = 0x00;
        memcpy(w, t + rel + 7, n - rel - 7); w += n - rel - 7;
    }
    memcpy(j + 6, &a, 8); a = (U)t + n; memcpy(w, "\xFF\x25\0\0\0\0", 6); memcpy(w + 6, &a, 8); *old = m;
    VirtualProtect(t, n, PAGE_EXECUTE_READWRITE, &p); memcpy(t, j, 14); VirtualProtect(t, n, p, &p); FlushInstructionCache(GetCurrentProcess(), t, n); return true;
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD r, LPVOID) {
    if (r != DLL_PROCESS_ATTACH) return TRUE;
    GetModuleFileNameW(h, dir, MAX_PATH); wchar_t *s = wcsrchr(dir, L'\\'); if (s) s[1] = 0; base = (BYTE *)GetModuleHandleW(NULL);
    int k = put(0x752A30, request, (void **)&o_request, 15, "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x48\x89\x7C\x24\x18", 15, -1)
          + put(0x753660, reset, (void **)&o_reset, 15, "\x48\x89\x5C\x24\x10\x48\x89\x6C\x24\x18\x48\x89\x74\x24\x20", 15, -1)
          + put(0x753340, commit, (void **)&o_commit, 21, "\x40\x55\x53\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8D\xAC\x24\xC8\xFE\xFF\xFF", 21, -1)
          + put(0x753060, go, (void **)&o_go, 16, "\x40\x53\x48\x83\xEC\x60\x48\x8B\x05", 9, 6);
    say("start pid %lu hooks %d of 4", GetCurrentProcessId(), k); return TRUE;
}
