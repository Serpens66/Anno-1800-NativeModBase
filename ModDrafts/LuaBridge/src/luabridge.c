/* Minimal probe for package.loadlib. Reads integers and returns integers, nothing else.
   No Lua API is linked: the game exports none. Values are written the way the game's own
   integer push does it (0x40F05E..0x40F073): qword value, tag 0x13, top += 16. */
#include <windows.h>
#include <stdint.h>

typedef struct Value { int64_t i; int32_t tag; int32_t pad; } Value;
typedef struct CallInfo { Value* func; } CallInfo;
typedef struct State {            /* only the fields used here */
    uint8_t head[0x10];
    Value* top;                   /* +0x10 */
    void* global;                 /* +0x18 */
    CallInfo* ci;                 /* +0x20 */
} State;
enum { TAG_INTEGER = 0x13, VERSION = 1 };

static volatile LONG calls;

/* Unknown programs get no stack access at all. Steam is not listed: not checked yet. */
static int known_host(void) {
    static int cached = -1;
    if (cached < 0) {
        const uint8_t* base = (const uint8_t*)GetModuleHandleW(NULL);
        const IMAGE_NT_HEADERS64* nt =
            (const IMAGE_NT_HEADERS64*)(base + ((const IMAGE_DOS_HEADER*)base)->e_lfanew);
        const DWORD stamp = nt->FileHeader.TimeDateStamp, size = nt->OptionalHeader.SizeOfImage;
        cached = (stamp == 0x673210e1 && size == 0x1a057000 &&
                  nt->OptionalHeader.CheckSum == 0x19aee8da)   /* Ubisoft 34203 */
              || (stamp == 0x5c30ca47 && size == 0x1e000);      /* lua53.exe 5.3.5, offline test */
    }
    return cached;
}
static void push(State* L, int64_t v) {
    L->top->i = v;
    L->top->tag = TAG_INTEGER;
    ++L->top;
}

/* () -> version, thread id, number of calls. Lua guarantees 20 free slots for a C call. */
__declspec(dllexport) int __cdecl bridge_info(State* L) {
    const LONG n = InterlockedIncrement(&calls);
    if (!known_host()) return 0;
    push(L, VERSION);
    push(L, GetCurrentThreadId());
    push(L, n);
    return 3;
}
/* (integer, integer) -> sum. Anything else returns nothing, because raising a Lua error is not audited. */
__declspec(dllexport) int __cdecl bridge_add(State* L) {
    Value* a;
    if (!known_host()) return 0;
    a = L->ci->func + 1;
    if (L->top - a != 2 || a[0].tag != TAG_INTEGER || a[1].tag != TAG_INTEGER) return 0;
    push(L, (int64_t)((uint64_t)a[0].i + (uint64_t)a[1].i));
    return 1;
}
