/* Offline stand-in for the game: starts the game's real python35.dll with imitated objects, and plays
   NativeModBase for the event module. Only for lua53.exe. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../NativeModBase/module_api.h"

typedef struct Value { int64_t i; int32_t tag, pad; } Value;
typedef struct State { uint8_t head[0x10]; Value* top; void* g; Value** ci; } State;
static void push(State* L, int64_t v) { L->top->i = v; L->top->tag = 0x13; ++L->top; }
static int64_t arg(State* L, int k) { return (*L->ci + 1 + k)->i; }

__declspec(dllexport) int __cdecl host_python(State* L) {
    wchar_t dll[MAX_PATH], lib[MAX_PATH];
    static char source[65536];
    FILE* f;
    HMODULE m;
    GetEnvironmentVariableW(L"ANNO_PYTHON", dll, MAX_PATH);
    GetEnvironmentVariableW(L"ANNO_LIB", lib, MAX_PATH);
    m = LoadLibraryExW(dll, 0, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!m || !(f = fopen("..\\..\\..\\LuaExtension\\test\\fake_game.py", "rb"))) { push(L, 0); return 1; }
    source[fread(source, 1, sizeof source - 1, f)] = 0;
    fclose(f);
    ((void (*)(const wchar_t*))GetProcAddress(m, "Py_SetPath"))(lib);
    ((void (*)(int))GetProcAddress(m, "Py_InitializeEx"))(0);
    ((void (*)(void))GetProcAddress(m, "PyEval_InitThreads"))();
    push(L, !((int (*)(const char*, void*))GetProcAddress(m, "PyRun_SimpleStringFlags"))(source, 0));
    ((void* (*)(void))GetProcAddress(m, "PyEval_SaveThread"))();   /* as the game does */
    return 1;
}

static NmbDetour detours[64];
static int count, accepted, active = 1;
static const char* hash;
static const NmbHostInfo* info(void) {
    static NmbHostInfo i = { sizeof i, NMB_ABI_VERSION };
    i.executable_sha256 = hash;
    return &i;
}
static uint64_t begin(const char* id) { (void)id; return 7; }
static int submit(int ok) { return accepted = ok; }
static uint32_t status(uint64_t t) { return t == 7 && accepted && active ? NMB_GROUP_ACTIVE : NMB_GROUP_DISABLED; }
static NmbDetour buy;       /* the second place of one event: moved to the end, so that all others stand at the number of their event */
static int detour(const NmbDetour* d) { *(strcmp(d->id, "luaext.share_buy") ? &detours[count++] : &buy) = *d; return 1; }

/* (build 0/1, print) -> number of detours. Prints them for the comparison with the executables. */
__declspec(dllexport) int __cdecl host_module(State* L) {
    static NmbApi api;
    const NmbModule* m;
    const HMODULE dll = GetModuleHandleW(L"serp_luaext.dll");
    const int build = (int)arg(L, 0);
    api.size = sizeof api; api.version = NMB_ABI_VERSION; api.host_info = info;
    api.begin_group = begin; api.submit_group = submit; api.group_status = status; api.add_detour = detour;
    hash = build == 0 ? "b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535"
         : build == 1 ? "c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7" : "unknown";
    m = ((NmbDescribe)(void*)GetProcAddress(dll, "NativeModDescribe"))();
    count = 0;
    buy.id = 0;
    {
        const int ok = m->init(&api);
        if (buy.id) detours[count++] = buy;
        push(L, ok ? count : 0);
    }
    for (int k = 0; k < count; ++k) {
        FILE* f = fopen("detours.txt", "a");
        fprintf(f, "%d %x %s ", build, detours[k].rva, detours[k].id);
        for (uint32_t j = 0; j < detours[k].length; ++j) fprintf(f, "%02x", detours[k].bytes[j]);
        fprintf(f, "\n");
        fclose(f);
    }
    return 1;
}
__declspec(dllexport) int __cdecl host_active(State* L) { active = (int)arg(L, 0); return 0; }

static int fire(int id, const void* payload) {
    NmbFrame f;
    memset(&f, 0, sizeof f);
    f.size = sizeof f; f.layout = detours[id - 1].layout; f.permissions = detours[id - 1].permissions;
    f.args[0] = 1; f.args[1] = (uint64_t)payload;
    detours[id - 1].before(&f, detours[id - 1].user);
    return f.skipped;
}
/* (event, number) -> skipped. Payloads carry the layouts of lua-python-gaps.md. */
__declspec(dllexport) int __cdecl host_fire(State* L) {
    const int id = (int)arg(L, 0), n = (int)arg(L, 1);
    uint8_t p[64] = {0};
    const uint64_t oid = 0x1234567800000001ull;
    const float at[3] = { 1.5f, -2.0f, 300.25f };
    static struct Node { struct Node* next; struct Node* back; uint64_t value[2]; } nodes[5001];
    void* list[2] = { 0, &nodes[0] };
    if (id == 1) { memcpy(p, &oid, 8); p[8] = 1; }
    if (id == 2) { memcpy(p, &oid, 8); *(uint32_t*)(p + 8) = 1010372; p[12] = 1; p[13] = 0xCC; }
    if (id == 3) {
        *(uint32_t*)p = 1010372; memcpy(p + 4, &oid, 8); *(uint16_t*)(p + 0x18) = 1; *(uint32_t*)(p + 0x1C) = 9;
        *(uint16_t*)(p + 0x20) = 41; *(uint16_t*)(p + 0x22) = 0xFFFF; memcpy(p + 0x24, at, 12);
    }
    if (id == 4) { *(uint32_t*)p = 11; *(uint32_t*)(p + 4) = 22; memcpy(p + 8, &oid, 8); }
    if (id == 5) { *(uint32_t*)p = 5; memcpy(p + 4, &oid, 8); *(uint32_t*)(p + 0xC) = 77; p[16] = 1; *(uint64_t*)(p + 0x14) = 99; }
    if (id == 6) { *(uint32_t*)p = 1010343; *(uint16_t*)(p + 4) = 3; }
    if (id == 7) {
        for (int k = 0; k <= n; ++k) { nodes[k].next = &nodes[k < n ? k + 1 : 0]; nodes[k].value[0] = (uint64_t)k; }
        push(L, fire(id, list));
    } else push(L, fire(id, p));
    return 1;
}
/* ---------- imitated sessions, layouts of object-enumeration.md ---------- */
__declspec(dllexport) uint64_t host_globals[21];   /* sessions, roles, text, setup, online, messages, scripts, assets, quests, class tables, ..., 16 windows, 17 labels, 18 notifications, 19 player, 20 trade routes */
enum { AREAS = 3, NODES = 40 };
typedef struct World {
    uint8_t manager[0x260], roles[0x60], session[3][0x440], gsm[3][0x140], area[3][AREAS][0xF0];
    uint8_t lists[3][AREAS][0x40 + 7 * 0xB8], ends[3][AREAS][7][2][16], node[NODES][0x20], object[NODES][0x60];
    uint64_t entries[3][AREAS][2];
    int used;
} World;
static World w;
static void put(uint8_t* at, const void* v) { const uint64_t x = (uint64_t)(uintptr_t)v; memcpy(at, &x, 8); }
static uint8_t* bucket(int s, int a, int k) { return w.lists[s][a] + 0x40 + k * 0xB8; }
static uint8_t* add(int s, int a, int k, int second, uint32_t id, uint64_t extra, uint32_t guid, int owner, uint32_t flags) {
    uint8_t *n = w.node[w.used], *o = w.object[w.used++], *end = w.ends[s][a][k][second];
    const uint16_t area = *(uint16_t*)(w.area[s][a] + 8);
    const uint64_t oid = extra | (uint64_t)area << 32 | id;
    const float at[3] = { (float)id, 0.5f, -1.25f };
    memcpy(n, end, 8); put(end, n);                       /* new first entry */
    memcpy(n + 0x10, &oid, 8); put(n + 0x18, o);
    *(uint32_t*)(o + 8) = guid; *(uint16_t*)(o + 0xC) = (uint16_t)owner; *(uint16_t*)(o + 0xE) = (uint16_t)k;
    memcpy(o + 0x28, &oid, 8); memcpy(o + 0x40, at, 12); *(uint32_t*)(o + 0x58) = flags; o[0x54] = 4;
    return n;
}
/* (fault) -> nothing. 0 is an intact world: sessions 2 (shown) and 3 are running, 18 is still loading. */
__declspec(dllexport) int __cdecl host_world(State* L) {
    static const uint16_t ids[3] = { 2, 3, 18 };
    static const uint32_t guids[3] = { 180023, 180025, 180045 };
    const int fault = (int)arg(L, 0);
    uint8_t* n;
    memset(&w, 0, sizeof w);
    host_globals[0] = (uint64_t)(uintptr_t)(w.manager + 8);
    host_globals[1] = (uint64_t)(uintptr_t)w.roles;
    *(uint64_t*)(w.roles + 0x40) = GetCurrentThreadId();
    for (int s = 0; s < 3; ++s) {
        put(w.manager + 0x48 + (s * 20) * 8, w.session[s]);
        *(uint32_t*)(w.session[s] + 8) = guids[s];
        *(uint16_t*)(w.session[s] + 0xC) = ids[s];
        *(uint32_t*)(w.session[s] + 0x20) = s == 2 ? 2 : 5 - s;
        put(w.session[s] + 0x208, w.gsm[s]);
        put(w.gsm[s] + 0x58, w.entries[s]);
        put(w.gsm[s] + 0x60, w.entries[s] + AREAS);
        for (int a = 0; a < AREAS; ++a) {                 /* water, island 24 with one and two owners */
            const uint16_t area = (uint16_t)(a ? a << 13 | 24 << 6 | ids[s] : ids[s]);
            w.entries[s][a][0] = area;
            w.entries[s][a][1] = (uint64_t)(uintptr_t)w.area[s][a];
            *(uint16_t*)(w.area[s][a] + 8) = area;
            put(w.area[s][a] + 0xE8, w.lists[s][a]);
            for (int k = 0; k < 7; ++k) for (int e = 0; e < 2; ++e) {
                put(w.ends[s][a][k][e], w.ends[s][a][k][e]);
                put(bucket(s, a, k) + (e ? 0x60 : 0x20), w.ends[s][a][k][e]);
            }
        }
    }
    put(w.manager + 0x248, w.session[0]);
    add(0, 0, 0, 0, 34, 0, 100438, 0, 1);
    add(0, 0, 0, 0, 7, 0, 100439, 17, 0x21);
    add(0, 0, 6, 1, 90, 0, 100438, 1, 1);                 /* waiting in the second list */
    add(0, 0, 6, 0, 90, 0, 100438, 1, 1);                 /* and in both */
    add(0, 1, 1, 0, 4467, 1ull << 63, 1010371, 41, 1);    /* preplaced */
    add(0, 2, 1, 0, 5, 0, 1010371, 2, 1);
    add(0, 2, 1, 0, 6, 0, 1010371, 2, 2);                 /* another state */
    n = add(1, 0, 3, 0, 11, 0, 100438, 0, 1);
    add(2, 0, 0, 0, 1, 0, 100438, 0, 1);
    if (fault == 1) *(uint64_t*)(w.roles + 0x40) = 0;
    if (fault == 2) host_globals[1] = 0;
    if (fault == 3) host_globals[0] = 0;
    if (fault == 4) bucket(0, 1, 4)[0xB0] = 1;
    if (fault == 13) bucket(0, 0, 0)[0xB0] = 1;
    if (fault == 5) ++*(uint64_t*)(n + 0x10);
    if (fault == 6) put(n, n);                            /* endless loop */
    if (fault == 7) put(n, (void*)(uintptr_t)0x1234);     /* bad pointer */
    if (fault == 8) put(n + 0x18, 0);
    if (fault == 9) *(uint64_t*)(w.gsm[1] + 0x60) += 8;
    if (fault == 10) w.entries[1][0][0] = 77;
    if (fault == 11) put(w.manager + 0x248, w.session[2]);
    if (fault == 12) put(w.session[1] + 0x208, 0);
    return 0;
}
/* (number of objects): one long list in the shown session */
__declspec(dllexport) int __cdecl host_many(State* L) {
    const int n = (int)arg(L, 0);
    uint8_t* const p = (uint8_t*)calloc((size_t)n, 0x80);
    uint8_t* const end = w.ends[0][0][0][0];
    for (int k = 0; p && k < n; ++k) {
        uint8_t *const node = p + (size_t)k * 0x80, *const o = node + 0x20;
        const uint64_t oid = 2ull << 32 | (uint32_t)(n - k + 1000);
        memcpy(node, end, 8); put(end, node);
        memcpy(node + 0x10, &oid, 8); put(node + 0x18, o);
        memcpy(o + 0x28, &oid, 8); *(uint32_t*)(o + 8) = 5; *(uint32_t*)(o + 0x58) = 1;
    }
    return 0;
}
/* ---------- imitated text evaluator ---------- */
typedef struct Wide { const wchar_t* data; uint64_t unused, size, room; } Wide;
typedef struct Control { void** table; LONG strong, weak; } Control;
typedef struct Text { uint64_t allocator; union { wchar_t near_[8]; wchar_t* large; } s; uint64_t size, room; } Text;
typedef struct Result { int32_t status, pad; Text* text; Control* control; int32_t index, pad2; } Result;
static int living;
static wchar_t last[5000];
typedef struct Block { Control c; Text t; } Block;
static void __fastcall destroy(void* p) { Text* t = &((Block*)p)->t; if (t->room >= 8) free(t->s.large); --living; }
static void __fastcall release(void* p) { free(p); --living; }
static void* methods[2] = { (void*)destroy, (void*)release };
__declspec(dllexport) Result* __fastcall host_eval(void* unused, Result* out, const Wide* in) {
    static wchar_t big[70001];
    const wchar_t* answer = 0;
    (void)unused;
    memset(out, 0, sizeof *out);
    if (in->room < 8 || wcslen(in->data) != in->size) return out;
    wcscpy(last, in->data);
    if (wcsstr(last, L"Throw")) RaiseException(0xE06D7363, 0, 0, 0);
    if (wcsstr(last, L"Missing")) { out->status = 2; out->index = 3; }
    else if (wcsstr(last, L"Branch")) { out->status = 3; out->index = 1; }
    else if (wcsstr(last, L"Short")) answer = L"\u00c4b";
    else if (wcsstr(last, L"Seven")) answer = L"1234567";
    else if (wcsstr(last, L"Eight")) answer = L"\u041f\u0440\u0438\u0432\u0435\u0442 \U0001F600";
    else if (wcsstr(last, L"Empty")) answer = L"";
    else if (wcsstr(last, L"Yes")) answer = L"true";
    else if (wcsstr(last, L"Half")) answer = L"-0.50";
    else if (wcsstr(last, L"Huge")) answer = L"18446744073709551615";
    else if (wcsstr(last, L"Big")) { for (int k = 0; k < 70000; ++k) big[k] = L'x'; answer = big; }
    else if (wcsstr(last, L"Cargo Count")) answer = L"2";
    else if (wcsstr(last, L"Cargo At(0) Guid")) answer = L"1010196";
    else if (wcsstr(last, L"Cargo At(1) Guid")) answer = L"1010197";
    else if (wcsstr(last, L"Echo")) answer = last;
    else if (wcsstr(last, L"Participant(130) Profile CompanyName")) {   /* written by the test */
        FILE* f = fopen("company.txt", "rb");
        int n = 0, c;
        while (f && n < 70000 && (c = fgetc(f)) != EOF) big[n++] = (wchar_t)c;
        if (f) fclose(f);
        big[n] = 0;
        answer = big;
    }
    if (answer) {
        Block* b = (Block*)calloc(1, sizeof *b);
        b->c.table = methods; b->c.strong = b->c.weak = 1;
        b->t.size = wcslen(answer);
        b->t.room = b->t.size < 8 ? 7 : b->t.size;
        if (b->t.size < 8) wcscpy(b->t.s.near_, answer);
        else { b->t.s.large = (wchar_t*)malloc((b->t.size + 1) * 2); wcscpy(b->t.s.large, answer); }
        living += 2;
        out->status = 4; out->text = &b->t; out->control = &b->c;
    }
    return out;
}
__declspec(dllexport) int __cdecl host_living(State* L) { push(L, living); return 1; }

/* ---------- imitated multiplayer ---------- */
static struct Match {
    uint8_t setup[0x210], online[0x200], messages[0x50], scripts[0x10], list[0x30], rows[17 * 0xB0], buffer[1 << 20];
    uint64_t vector[2];
} mp;
__declspec(dllexport) uint8_t* __fastcall host_insert(uint8_t* list, const uint8_t* at, const uint8_t* first, const uint8_t* end) {
    (void)at;
    memcpy(mp.buffer + *(uint64_t*)(list + 8) - *(uint64_t*)list, first, (size_t)(end - first));
    *(uint64_t*)(list + 8) += (uint64_t)(end - first);
    return list;
}
/* (own number, multiplayer, fault): peers 0 (host), 1, 4 (coop partner of 0) connected, 2 has left, 3 empty, 5 an AI player */
__declspec(dllexport) int __cdecl host_match(State* L) {
    static const uint16_t participants[8] = { 0, 1, 2, 3, 0, 25, 2, 3 };
    const int fault = (int)arg(L, 2);
    memset(&mp, 0, sizeof mp);
    put((uint8_t*)&host_globals[2], (uint8_t*)&mp + 8);
    put((uint8_t*)&host_globals[3], mp.setup + 8);
    put((uint8_t*)&host_globals[4], mp.online + 8);
    put((uint8_t*)&host_globals[5], mp.messages + 8);
    put((uint8_t*)&host_globals[6], mp.scripts + 8);
    w.manager[0x250] = 1;
    *(int16_t*)(mp.setup + 0x200) = (int16_t)arg(L, 0);
    mp.setup[0x62] = (uint8_t)arg(L, 1);
    memcpy(mp.setup + 0xC8, participants, 16);
    *(uint16_t*)(mp.setup + 0xE8) = 8;
    put(mp.online + 0x198, mp.vector);
    mp.vector[0] = (uint64_t)(uintptr_t)mp.rows;
    mp.vector[1] = mp.vector[0] + 6 * 0xB0;
    for (int k = 0; k < 6; ++k) {
        uint8_t* const r = mp.rows + k * 0xB0;
        *(uint16_t*)r = (uint16_t)(5 - k);
        r[0xA8] = k != 2; r[0xAA] = k == 5; r[0xAC] = k == 3;
    }
    put(mp.messages + 0x38, mp.list);
    put(mp.list, mp.buffer); put(mp.list + 8, mp.buffer); put(mp.list + 0x10, mp.buffer + sizeof mp.buffer);
    put(mp.list + 0x20, mp.list);
    mp.list[0x2C] = mp.list[0x2D] = mp.list[0x2E] = 1;
    if (fault == 1) w.manager[0x250] = 0;
    if (fault == 2) *(uint16_t*)(mp.rows) = 1;                    /* number twice */
    if (fault == 3) mp.vector[1] += 8;
    if (fault == 4) mp.vector[0] = 0x1234, mp.vector[1] = 0x1234 + 0xB0;
    if (fault == 5) host_globals[3] = 0;
    if (fault == 6) put(mp.list + 0x20, 0);
    if (fault == 7) mp.list[0x2D] = 0;
    if (fault == 8) host_globals[5] = 0;
    return 0;
}
/* Writes the waiting messages to a file, for the test to check and run. -> number of bytes */
__declspec(dllexport) int __cdecl host_frames(State* L) {
    const size_t n = (size_t)(*(uint64_t*)(mp.list + 8) - *(uint64_t*)mp.list);
    FILE* f = fopen("frames.bin", "wb");
    fwrite(mp.buffer, 1, n, f);
    fclose(f);
    put(mp.list + 8, mp.buffer);
    push(L, (int64_t)n);
    return 1;
}
/* ---------- imitated assets, quests, areas: layouts of lookup-foundations.md ---------- */
enum { ASSETS, ASSET, TEMPLATE, BUFFS, QUESTS, AREA, ROUTE, GROUP, NOTICE };
typedef struct Asset { uint8_t a[0x80], standard[0x20], pool[0x40], big[4][16]; uint32_t entries[16]; } Asset;
static struct Look {
    uint8_t assets[0x90], head[0x30], node[14][0x30], tmpl[0x70], quests[0x130], quest[2][0x250], info[2][0x10], settings[0x150];
    uint8_t area[3][0x80], list[0x18], kinds[0x30], index[24], component[0x40], lasting[24][0x18];
    uint16_t ids[3];
    uint32_t buffs[3];
    uint8_t islands[0x70], island_end[0x10], island_node[2][0x20], island[2][0x10], place[2][0x90];
    uint64_t running[3], components[24][3];
    Asset asset[14];
    /* pools with several lists: settings, entries. Two groups by their number */
    uint8_t lists[4][0x60], group_head[0x30], group_node[2][0x30], group[2][0x28];
    uint32_t e[8][6];
    const void* members[5];
    uint8_t popup[0x10 + 67 * 0x28], button[3 * 0x28];
    uint8_t holder[0x18], inner[0x80], character[0x48], basic[0x40], choice[4 * 0x28];   /* a character notification */
} k_;
/* the number that trade routes use for a ship. Must differ from the OID */
static uint64_t number_of(uint64_t oid) { return oid ^ 0x7700000000ull; }
static void type(uint8_t* at, int id) { put(at, (uint8_t*)&host_globals[9] + id); }
static void range(uint8_t* at, const void* first, size_t size) { put(at, first); put(at + 8, (const uint8_t*)first + size); }
static void dress(int n) {                                   /* asset and components of an object of the world */
    put(w.object[n] + 0x18, &k_.asset[1]); put(w.object[n] + 0x10, k_.components[n]);
    k_.components[n][2] = (uint64_t)(uintptr_t)k_.lasting[n];
    put(k_.lasting[n] + 8, w.object[n]);
    *(uint64_t*)(k_.lasting[n] + 0x10) = number_of(*(uint64_t*)(w.object[n] + 0x28));
}
/* (fault). Assets 10: pool of 20 and 30, 20: large property list, 30: pool of 10 and 40, 40: region pool, 50: plain, 60: reward pool,
   600000: quest pool, 600001: text pool, 600002: quest, 600003: quest line, 600004: text pool in the older form, 600005: quest,
   1500009968: character notification with four buttons */
__declspec(dllexport) int __cdecl host_look(State* L) {
    static const int left[14] = { -1, 0, -1, 2, -1, 4, -1, -1, -1, -1, -1, -1, -1, -1 },
        right[14] = { -1, -1, -1, 5, -1, 6, 7, 8, 9, 10, 11, 12, 13, -1 };   /* root 40 */
    const int fault = (int)arg(L, 0);
    memset(&k_, 0, sizeof k_);
    put((uint8_t*)&host_globals[7], k_.assets);
    put((uint8_t*)&host_globals[8], k_.quests + 8);
    type(k_.assets, fault == 1 ? ASSET : ASSETS);
    put(k_.assets + 0x70, k_.head);
    put(k_.head + 8, k_.node[3]); k_.head[0x19] = 1;
    type(k_.tmpl, TEMPLATE);
    memcpy(k_.tmpl + 0x48, "Test", 5); *(uint64_t*)(k_.tmpl + 0x58) = 4; *(uint64_t*)(k_.tmpl + 0x60) = 15;
    for (int n = 0; n < 14; ++n) {
        Asset* const a = &k_.asset[n];
        const uint32_t guid = n == 13 ? 1500009968u : n > 6 ? 600000u + (uint32_t)(n - 7) : n == 6 ? 500115 : 10u * (uint32_t)(n + 1);
        put(k_.node[n], left[n] < 0 ? k_.head : k_.node[n == 3 ? 1 : left[n]]);
        put(k_.node[n] + 0x10, right[n] < 0 ? k_.head : k_.node[n == 1 ? 2 : right[n]]);
        *(uint32_t*)(k_.node[n] + 0x20) = guid;
        put(k_.node[n] + 0x28, a);
        type(a->a, ASSET);
        *(uint32_t*)(a->standard + 0x10) = guid;
        *(uint16_t*)(a->a + 8) = 3; put(a->a + 0x10, a->standard); *(uint32_t*)(a->a + 0x28) = 1;
        put(a->a + 0x40, n ? (uint8_t*)&k_.asset[0] : k_.tmpl);
        put(a->a + 0x38, k_.kinds);
    }
    put(k_.node[1] + 0x10, k_.node[2]);
#define POOL(n, id, bytes) do { *(uint16_t*)(k_.asset[n].a + 0xA) = id; put(k_.asset[n].a + 0x18, k_.asset[n].pool); \
    *(uint32_t*)(k_.asset[n].a + 0x28) = 2; range(k_.asset[n].pool + 0x10, k_.asset[n].entries, bytes); } while (0)
    { static const uint32_t e[4] = { 100, 20, 7, 30 }; memcpy(k_.asset[0].entries, e, sizeof e); POOL(0, 0x13A, 16); }
    { static const uint32_t e[4] = { 1, 10, 0, 40 }; memcpy(k_.asset[2].entries, e, sizeof e); POOL(2, 0x13A, 16); }
    POOL(3, 0x2BA, 0); { static const uint32_t e[8] = { 0, 50, 0, 0, 50, 0, 0, 77 }; memcpy(k_.asset[3].pool + 0x10, e, sizeof e); }
    k_.asset[5].entries[0] = 50; k_.asset[5].entries[6] = 0; POOL(5, 0x2BD, 48);
    POOL(6, 625, 0); put(k_.asset[6].a + 0x18, k_.popup);
    *(uint32_t*)(k_.popup + 0x60) = fault == 12 ? 1 : 1500009980; *(uint32_t*)(k_.popup + 0x64) = 1500009981;
    range(k_.popup + 0x68, k_.button, sizeof k_.button);
    POOL(13, 0x212, 0); put(k_.asset[13].a + 0x18, k_.holder); put(k_.holder + 0x10, k_.inner);
    type(k_.inner, fault == 20 ? TEMPLATE : ASSET); *(uint32_t*)(k_.inner + 0x28) = 2;
    *(uint16_t*)(k_.inner + 8) = 0x20C; *(uint16_t*)(k_.inner + 0xA) = fault == 21 ? 0x20B : 0x20A;
    put(k_.inner + 0x10, k_.character); put(k_.inner + 0x18, k_.basic);
    range(k_.character + 0x18, k_.choice, sizeof k_.choice);
    for (int n = 0; n < 4; ++n) *(uint32_t*)(k_.choice + n * 0x28 + 4) = 500109;
    *(uint32_t*)(k_.character + 0x10) = 7; *(uint32_t*)(k_.character + 0x38) = 8; *(uint32_t*)(k_.character + 0x3C) = 9;
    *(uint32_t*)(k_.basic + 0x18) = 10; *(uint32_t*)(k_.basic + 0x1C) = 11;
    {   /* group -77 has a quest, a quest line and something else, 88 has two texts */
        static const uint32_t e[8][6] = { { 600002, 3, 0, 9 }, { (uint32_t)-77, 5, 999, 1 }, { 600000, 7, 2, 60, 0, 4 },   /* quests, groups, pools */
            { 600005, 50 }, { 20, 6 }, { 88 }, { 600004, 2 }, { 50, 0, 20 } };                       /* quest line, text pool, older one */
        memcpy(k_.e, e, sizeof e);
        POOL(7, 0x2B9, 0); put(k_.asset[7].a + 0x18, k_.lists[0]);
        range(k_.lists[0] + 0x18, k_.e[0], 16); range(k_.lists[0] + 0x30, k_.e[1], 16); range(k_.lists[0] + 0x48, k_.e[2], 24);
        POOL(9, 0x2B4, 0); POOL(12, 0x2B4, 0);
        POOL(10, 0x2B6, 0); put(k_.asset[10].a + 0x18, k_.lists[1]); range(k_.lists[1] + 0x10, k_.e[3], 8);
        /* both properties, number 0 is a real one */
        POOL(8, 5, 0); put(k_.asset[8].a + 0x18, k_.lists[2]); range(k_.lists[2] + 0x10, k_.e[4], 8);
        *(uint16_t*)(k_.asset[8].a + 0xC) = 0; put(k_.asset[8].a + 0x20, k_.lists[3]); *(uint32_t*)(k_.asset[8].a + 0x28) = 3;
        range(k_.lists[3] + 0x28, k_.e[5], 4); range(k_.lists[3] + 0x40, k_.e[6], 8);
        POOL(11, 0, 12); memcpy(k_.asset[11].entries, e[7], 12);
        put(k_.assets + 0x80, k_.group_head); k_.group_head[0x19] = 1; put(k_.group_head + 8, k_.group_node[0]);
        for (int n = 0; n < 2; ++n) {
            put(k_.group_node[n], k_.group_head); put(k_.group_node[n] + 0x10, n ? k_.group_head : k_.group_node[1]);
            *(int32_t*)(k_.group_node[n] + 0x20) = n ? 88 : -77; put(k_.group_node[n] + 0x28, k_.group[n]);
            type(k_.group[n], GROUP);
        }
        k_.members[0] = &k_.asset[9]; k_.members[1] = &k_.asset[10]; k_.members[2] = &k_.asset[4];
        k_.members[3] = &k_.asset[4]; k_.members[4] = &k_.asset[9];
        range(k_.group[0] + 8, k_.members, 24); range(k_.group[1] + 8, k_.members + 3, 16);
        if (fault == 13) type(k_.group[0], ASSET);
        if (fault == 14) *(uint64_t*)(k_.group[0] + 0x10) += 4;
        if (fault == 15) type(k_.asset[4].a, TEMPLATE);
        if (fault == 16) *(uint64_t*)(k_.lists[0] + 0x50) -= 4;
    }
    k_.asset[1].a[0x30] = 1;
    range(k_.asset[1].a + 8, k_.asset[1].big, sizeof k_.asset[1].big);
    for (int n = 0; n < 4; ++n) { *(uint16_t*)k_.asset[1].big[n] = (uint16_t)(n == 3 ? 367 : 3 + n * 100); put(k_.asset[1].big[n] + 8, k_.asset[1].standard); }
    if (fault == 2) type(k_.asset[0].a, TEMPLATE);
    if (fault == 3) *(uint64_t*)(k_.asset[0].pool + 0x18) += 3;
    if (fault == 4) put(k_.node[3], (void*)(uintptr_t)0x10);

    /* first object of the world has buffs, the others none */
    for (int n = 0; n < w.used; ++n) dress(n);
    if (fault == 17) { put(w.object[1] + 0x18, &k_.asset[4]); put(w.object[4] + 0x18, &k_.asset[5]); }   /* properties 3, and 3 with 701 */
    if (fault == 18) type(k_.asset[1].a, TEMPLATE);
    if (fault == 19) put(w.object[1] + 0x18, 0);
    *(uint16_t*)(k_.index + 16) = 0x154; *(uint32_t*)(k_.index + 20) = 2;
    *(uint16_t*)k_.index = 5; *(uint16_t*)(k_.index + 8) = 0x34E; *(uint32_t*)(k_.index + 12) = 1;
    range(k_.kinds, k_.index, 24); range(k_.kinds + 0x20, k_.ids, 6);
    k_.components[0][1] = (uint64_t)(uintptr_t)k_.component;
    type(k_.component, BUFFS); put(k_.component + 8, w.object[0]);
    k_.buffs[0] = 900; k_.buffs[1] = 800; k_.buffs[2] = 900;
    range(k_.component + 0x28, k_.buffs, 12);
    if (fault == 5) put(k_.component + 8, w.object[1]);
    if (fault == 6) *(uint32_t*)(k_.index + 12) = 9;

    type(k_.quests, QUESTS);
    range(k_.quests + 0x120, k_.running, 16);
    for (int n = 0; n < 2; ++n) {
        uint8_t* const q = k_.quest[n];
        k_.running[n] = (uint64_t)(uintptr_t)q;
        *(uint32_t*)(q + 0x238) = 9u - (uint32_t)n; *(uint16_t*)(q + 0x1F0) = (uint16_t)(1 + n * 8); *(uint16_t*)(q + 0x1F2) = (uint16_t)n;
        *(uint32_t*)(q + 0x23C) = 180023; *(uint64_t*)(q + 0x200) = 1000; *(uint64_t*)(q + 0x1F8) = 5000;
    }
    *(uint32_t*)k_.info[0] = 150000; put(k_.info[0] + 8, k_.settings); *(uint32_t*)(k_.settings + 0x148) = 75;
    put(k_.quest[0] + 0x1E8, k_.info[0]);
    if (fault == 7) *(uint64_t*)(k_.quests + 0x128) -= 32;

    put(k_.list, k_.area[0]); put(w.gsm[0] + 0x128, k_.list);
    for (int n = 0; n < 3; ++n) {
        uint8_t* const a = k_.area[n];
        put(a, n < 2 ? k_.area[n + 1] : k_.list);
        *(uint16_t*)(a + 0x10) = (uint16_t)(n << 13 | 24 << 6 | 2); type(a + 0x18, AREA);
        *(uint16_t*)(a + 0x18 + 0x4A) = *(uint16_t*)(a + 0x10); *(int16_t*)(a + 0x18 + 0x4E) = (int16_t)(n - 1);
        *(uint64_t*)(a + 0x18 + 0x58) = n == 2 ? 77 : 0; a[0x18 + 0x50] = n == 2;
    }
    if (fault == 8) ++*(uint16_t*)(k_.area[1] + 0x10);
    {   /* islands 23 (long path, label) and 24 (no label) of session 2 */
        static const wchar_t path[] = L"data/sessions/islands/x\u00e4.a7m";
        put(w.session[0] + 0x258, k_.islands); put(k_.islands + 0x40, k_.island_end);
        put(k_.island_end, k_.island_node[0]); put(k_.island_node[0], k_.island_node[1]); put(k_.island_node[1], k_.island_end);
        for (int n = 0; n < 2; ++n) {
            uint8_t* const p = k_.place[n];
            *(uint16_t*)(k_.island_node[n] + 0x10) = (uint16_t)(23 + n);
            put(k_.island_node[n] + 0x18, k_.island[n]); put(k_.island[n] + 8, p);
            *(uint64_t*)(p + 0x30) = 7; *(uint64_t*)(p + 0x80) = 15;
        }
        put(k_.place[0] + 0x18, path); *(uint64_t*)(k_.place[0] + 0x28) = wcslen(path); *(uint64_t*)(k_.place[0] + 0x30) = 40;
        memcpy(k_.place[0] + 0x68, "crown", 6); *(uint64_t*)(k_.place[0] + 0x78) = 5;
        memcpy(k_.place[1] + 0x18, L"b.a7m", 12); *(uint64_t*)(k_.place[1] + 0x28) = 5;
        if (fault == 10) *(uint64_t*)(k_.place[0] + 0x28) = 1u << 20;
        if (fault == 11) put(k_.island_node[1], k_.island_node[0]);
    }
    if (fault == 9) put(k_.area[2], k_.area[0]);
    return 0;
}
/* ---------- imitated notifications, mouse, trade routes ---------- */
extern __declspec(dllexport) uint8_t host_thread[0x1600];
static struct {
    uint8_t notices[0x3B0], player[0x78], cursor[0x50], selection[0x2C8], routes[0xA0], end[0x20], node[2][0x20], route[2][0x15B0];
    uint8_t station[2][0x70], good[2][0x20], fine[512], cells[6][16];
    uint64_t stations[2], goods[2], ships[2];
    int64_t seen[9];
    char long_error[64];
} n_;
static int notice(uint32_t guid) {                        /* 100: shown, 101: refused with a reason, others: silent */
    if (guid == 100) { ++*(uint32_t*)(n_.notices + 0x30); return 1; }
    if (guid == 101) { strcpy(n_.long_error, "AddNotification - Not allowed yet"); *(uint64_t*)(n_.notices + 0x398) = 33; }
    return 0;
}
__declspec(dllexport) int32_t* __fastcall host_show(const uint8_t* manager, int32_t* id, uint32_t guid, uint16_t participant, uint16_t peer) {
    if (manager != n_.notices || peer != 0xFFFF) abort();
    n_.seen[0] = guid; n_.seen[1] = participant; n_.seen[2] = 0;
    host_thread[0x1570] = 0;                               /* the real one puts it back only without an error */
    if (guid == 102) *(volatile int*)16 = 0;
    host_thread[0x1570] = 7;
    *id = notice(guid) ? 5 : -1;
    return id;
}
__declspec(dllexport) void __fastcall host_show_place(const uint8_t* request) {
    const uint64_t session = *(uint64_t*)(host_thread + 0x1580);
    n_.seen[0] = *(const uint32_t*)request; n_.seen[1] = *(const uint16_t*)(request + 0xC);
    memcpy(&n_.seen[2], request + 4, 8);
    for (int k = 0; k < 3; ++k) n_.seen[3 + k] = *(const uint32_t*)(request + 0x10 + k * 4);
    n_.seen[6] = session ? *(uint32_t*)(uintptr_t)(session + 8) : 0;
    n_.seen[7] = host_thread[0x1570]; n_.seen[8] = *(int64_t*)(host_thread + 0x1568) == *(int64_t*)(uintptr_t)(session + 0x18);
    if (*(const uint32_t*)request == 102) *(volatile int*)16 = 0;
    notice(*(const uint32_t*)request);
}
/* (n) -> what the last notification was called with */
__declspec(dllexport) int __cdecl host_seen(State* L) { push(L, n_.seen[arg(L, 0)]); return 1; }
/* (fault), after host_world */
__declspec(dllexport) int __cdecl host_notices(State* L) {
    const int fault = (int)arg(L, 0);
    const float at[3] = { 18.5f, 2.0f, 33.25f };            /* cell 1, 2, inside at 2, 1 */
    uint8_t* const gsm = w.gsm[0];
    memset(&n_, 0, sizeof n_);
    put((uint8_t*)&host_globals[18], n_.notices + 8); put((uint8_t*)&host_globals[19], n_.player + 8); put((uint8_t*)&host_globals[20], n_.routes + 8);
    *(uint16_t*)(n_.player + 0x72) = 1;
    put(n_.notices + 0x388, n_.long_error); *(uint64_t*)(n_.notices + 0x3A0) = 63;
    strcpy(n_.long_error, "old"); *(uint64_t*)(n_.notices + 0x398) = 3;
    host_thread[0x1570] = 7;
    put(w.session[0] + 0x430, n_.cursor); put(w.session[0] + 0x3B0, n_.selection);
    memcpy(n_.cursor + 0x40, at, 12);
    *(uint32_t*)(gsm + 0xF8) = 32; *(uint32_t*)(gsm + 0xFC) = 2; *(uint32_t*)(gsm + 0x100) = 48;
    put(gsm + 0x108, n_.cells);                             /* two columns, three rows */
    *(uint16_t*)n_.cells[5] = 9;
    put(n_.cells[5] + 8, n_.fine); *(uint16_t*)(n_.fine + (1 * 16 + 2) * 2) = 9730;
    *(uint64_t*)(n_.selection + 0x110) = 0x260200000005ull; *(uint64_t*)(n_.selection + 0x2B8) = 0x260200000006ull;
    if (fault == 1) put(n_.cells[5] + 8, 0);
    if (fault == 2) *(float*)(n_.cursor + 0x40) = -1.0f;
    if (fault == 3) { n_.selection[0x2C0] = 1; *(float*)(n_.cursor + 0x48) = 48.0f; }
    if (fault == 4) *(uint64_t*)(n_.selection + 0x110) = 0;
    if (fault == 5) put(w.session[0] + 0x430, 0);
    if (fault == 6) *(uint32_t*)(n_.cursor + 0x40) = 0x7FC00000;      /* not a number */
    put(n_.routes + 0x88, n_.end);
    put(n_.end, n_.node[0]); put(n_.node[0], n_.node[1]); put(n_.node[1], fault == 11 ? n_.node[0] : n_.end);
    for (int k = 0; k < 2; ++k) {
        uint8_t* const r = n_.route[k];
        *(uint32_t*)(n_.node[k] + 0x10) = 9u - (uint32_t)k * 4; put(n_.node[k] + 0x18, r);
        type(r, ROUTE);
        *(uint32_t*)(r + 0xC) = 9u - (uint32_t)k * 4; *(int32_t*)(r + 0x10) = k ? 3 : -1;
        *(uint16_t*)(r + 0x82) = (uint16_t)k; *(uint16_t*)(r + 8) = (uint16_t)k; *(uint64_t*)(r + 0x30) = 7;
    }
    {
        static const wchar_t name[] = L"\u00c4 long name";
        uint8_t* const r = n_.route[0];
        put(r + 0x18, name); *(uint64_t*)(r + 0x28) = wcslen(name); *(uint64_t*)(r + 0x30) = 15;
        *(uint32_t*)(r + 0x1598) = 1u << 11 | 1u << 13;
        for (int k = 0; k < 2; ++k) {                        /* two more ships in the water of session 2 */
            add(0, 0, 0, 0, 71u + (uint32_t)k, 0, 100438, 0, 1); dress(w.used - 1);
            n_.ships[k] = number_of(*(uint64_t*)(w.object[w.used - 1] + 0x28));
        }
        if (fault == 20) n_.ships[0] = 5;                    /* between two sessions */
        range(r + 0x50, n_.ships, 16);
        for (int k = 0; k < 2; ++k) {
            uint8_t *const s = n_.station[k], *const g = n_.good[k];
            put((uint8_t*)&n_.stations[k], s); put((uint8_t*)&n_.goods[k], g);
            *(uint32_t*)(s + 0xC) = (uint32_t)k + 1; *(uint16_t*)(s + 0x10) = (uint16_t)(9730 + k); s[0x4A + k] = 1; s[0x64] = (uint8_t)k;
            *(uint32_t*)(g + 0x10) = 1010200u + (uint32_t)k; *(uint32_t*)(g + 0x18) = 50; g[0x14] = (uint8_t)k; *(uint32_t*)(g + 0x1C) = (uint32_t)k;
        }
        range(n_.station[1] + 0x18, n_.goods, 16);
        range(r + 0x38, n_.stations, 16);
        if (fault == 12) type(r, AREA);
        if (fault == 13) *(uint64_t*)(r + 0x28) = 1u << 20;
        if (fault == 14) *(uint64_t*)(n_.station[1] + 0x20) -= 24;
        if (fault == 15) n_.stations[1] = 0;
        if (fault == 16) ++*(uint32_t*)(r + 0xC);
        if (fault == 17) host_globals[20] = 0;
        if (fault == 18) put(n_.end, n_.end);
        if (fault == 19) n_.goods[0] = 16;
    }
    return 0;
}
/* ---------- imitated changes of trade routes. abort() where the DLL would break a rule of the game ---------- */
static struct { uint8_t limits[4][0x68], settings[4 * 0x98]; uint32_t oil, mail[3], excluded[2]; int alive, freed, ship_no, check_calls; uint32_t next; } c_;
static uint16_t context_owner(void) { return *(uint16_t*)(host_thread + 0x1574); }
static void grow(uint8_t* vector, uint64_t v) {
    const uint8_t* const old = *(uint8_t**)vector;
    const size_t size = (size_t)(*(uint64_t*)(vector + 8) - *(uint64_t*)vector);
    uint8_t* const room = malloc(size + 8);                /* always moves, like a full vector */
    if (size) memcpy(room, old, size);
    memcpy(room + size, &v, 8);
    range(vector, room, size + 8);
}
static int64_t count8(const uint8_t* vector) { return (int64_t)(*(uint64_t*)(vector + 8) - *(uint64_t*)vector) / 8; }
static uint64_t* at8(const uint8_t* vector) { return *(uint64_t**)vector; }
static void cut(uint8_t* vector, int64_t k) {
    memmove(at8(vector) + k, at8(vector) + k + 1, (size_t)(count8(vector) - k - 1) * 8);
    *(uint64_t*)(vector + 8) -= 8;
}
static uint8_t* node_of(uint32_t id) {
    for (uint8_t* n = *(uint8_t**)n_.end; n != n_.end; n = *(uint8_t**)n) if (*(uint32_t*)(n + 0x10) == id) return n;
    return 0;
}
static int live(const uint8_t* route) { const uint8_t* const n = node_of(*(const uint32_t*)(route + 0xC)); return n && *(uint8_t**)(n + 0x18) == route; }
static void* __fastcall r_new(size_t size) { if (size != 0x15B0) abort(); ++c_.alive; return malloc(size); }
static void* __fastcall r_delete(void* route, uint32_t flag) { if (flag != 1 || live(route)) abort(); --c_.alive; return route; }
static uint8_t* __fastcall r_create(const uint8_t* manager, uint16_t kind, uint16_t owner, uint32_t owner_type) {
    uint8_t *const r = calloc(1, 0x15B0), *const n = calloc(1, 0x20);
    if (manager != n_.routes || owner_type || context_owner() != owner || kind == 1) abort();
    ++c_.alive;
    type(r, ROUTE);
    *(uint32_t*)(r + 0xC) = *(uint32_t*)(n + 0x10) = c_.next++;
    *(int32_t*)(r + 0x10) = -1; *(uint16_t*)(r + 8) = kind; *(uint16_t*)(r + 0x82) = owner; *(uint64_t*)(r + 0x30) = 7;
    put(n + 0x18, r); put(n, *(uint8_t**)n_.end); put(n_.end, n);
    return r;
}
static uint8_t* __fastcall r_copy(uint8_t* to, const uint8_t* from) {
    memcpy(to, from, 0x15B0);
    memset(to + 0x38, 0, 0x30);
    for (int64_t k = 0; k < count8(from + 0x50); ++k) grow(to + 0x50, at8(from + 0x50)[k]);
    for (int64_t k = 0; k < count8(from + 0x38); ++k) {
        uint8_t* const s = malloc(0x70);
        const uint8_t* const old = (const uint8_t*)(uintptr_t)at8(from + 0x38)[k];
        memcpy(s, old, 0x70); memset(s + 0x18, 0, 0x18);
        for (int64_t g = 0; g < count8(old + 0x18); ++g) {
            uint8_t* const ware = malloc(0x20);
            memcpy(ware, (const uint8_t*)(uintptr_t)at8(old + 0x18)[g], 0x20);
            grow(s + 0x18, (uint64_t)(uintptr_t)ware);
        }
        grow(to + 0x38, (uint64_t)(uintptr_t)s);
    }
    return to;
}
static uint8_t* __fastcall r_add_station(uint8_t* r, uint16_t area) {
    uint8_t* const s = calloc(1, 0x70);
    uint32_t id = 1;
    if (live(r) || area < 0x2000) abort();
    for (int64_t k = 0; k < count8(r + 0x38); ++k) if (*(uint32_t*)(uintptr_t)(at8(r + 0x38)[k] + 0xC) == id) { ++id; k = -1; }   /* the first free one */
    *(uint32_t*)(s + 0xC) = id; *(uint16_t*)(s + 0x10) = area; *(uint16_t*)(s + 0x4C) = *(uint16_t*)(r + 8); put(s + 0x50, &c_);
    grow(r + 0x38, (uint64_t)(uintptr_t)s);
    return s;
}
static void __fastcall r_drop_station(uint8_t* r, uint32_t id) {
    if (live(r)) abort();
    for (int64_t k = 0; k < count8(r + 0x38); ++k) if (*(uint32_t*)(uintptr_t)(at8(r + 0x38)[k] + 0xC) == id) { cut(r + 0x38, k); return; }
    abort();
}
static uint8_t* __fastcall r_add_good(uint8_t* s, uint32_t guid, uint8_t loading, uint32_t slot) {
    uint8_t* const ware = calloc(1, 0x20);
    *(uint32_t*)(ware + 8) = 77; *(uint32_t*)(ware + 0x10) = guid; ware[0x14] = loading; *(uint32_t*)(ware + 0x1C) = slot;
    *(uint32_t*)(ware + 0x18) = *(uint32_t*)(c_.limits[*(uint16_t*)(s + 0x4C)] + 0x10);
    grow(s + 0x18, (uint64_t)(uintptr_t)ware);
    return ware;
}
static void __fastcall r_clear(uint8_t* vector) { *(uint64_t*)(vector + 8) = *(uint64_t*)vector; }
static void __fastcall r_free_id(const uint8_t* ids, uint32_t id) { (void)ids; (void)id; ++c_.freed; }
static void __fastcall r_replace(const uint8_t* manager, uint32_t id, uint8_t* r, uint8_t restart) {
    uint8_t* const n = node_of(id);
    if (manager != n_.routes || !n || restart || *(uint32_t*)(r + 0xC) != id || context_owner() != *(uint16_t*)(r + 0x82) || !count8(r + 0x38)) abort();
    put(n + 0x18, r); --c_.alive;
}
static void __fastcall r_remove(const uint8_t* manager, uint32_t id) {
    uint8_t *const n = node_of(id), *before = n_.end;
    if (manager != n_.routes || !n || context_owner() != *(uint16_t*)(*(uint8_t**)(n + 0x18) + 0x82)) abort();
    while (*(uint8_t**)before != n) before = *(uint8_t**)before;
    put(before, *(uint8_t**)n); --c_.alive;
}
static uint8_t __fastcall r_rename(uint8_t* r, uint8_t* text) {
    memcpy(r + 0x18, text, 0x20); r[0x14] = *(uint64_t*)(text + 0x10) == 0;
    memset(text, 0, 0x20); *(uint64_t*)(text + 0x18) = 7;
    return 1;
}
static void __fastcall r_add_ship(uint8_t* r, uint64_t oid) {
    if (!live(r) || context_owner() != *(uint16_t*)(r + 0x82) || !(oid & 0x7000000000ull)) abort();   /* the game ignores an OID */
    for (uint8_t* n = *(uint8_t**)n_.end; n != n_.end; n = *(uint8_t**)n)       /* a ship has one route only */
        for (int64_t k = 0; k < count8(*(uint8_t**)(n + 0x18) + 0x50); ++k) if (at8(*(uint8_t**)(n + 0x18) + 0x50)[k] == oid) abort();
    grow(r + 0x50, oid);
}
static void __fastcall r_drop_ship(uint8_t* r, uint64_t oid) {
    if (!live(r)) abort();
    for (int64_t k = 0; k < count8(r + 0x50); ++k) if (at8(r + 0x50)[k] == oid) { cut(r + 0x50, k); return; }
    abort();
}
static void* __fastcall r_check(const uint8_t* manager, uint8_t* no, const uint8_t* object, uint16_t kind, uint8_t cliff) {
    (void)object;
    if (manager != n_.routes || kind > 3 || cliff != 1) abort();
    ++c_.check_calls;
    if (c_.ship_no) no[c_.ship_no] = 1;
    return no;
}
static uint8_t __fastcall r_cliff(const uint8_t* r) { return count8(r + 0x38) > 0; }
__declspec(dllexport) const void* host_route_calls[15] = { r_create, r_copy, r_add_station, r_drop_station, r_add_good, r_clear, r_free_id,
    r_replace, r_remove, r_rename, r_add_ship, r_drop_ship, r_check, r_cliff, r_new };
/* (answer of the game about a ship, fault), after host_notices. Assets: 100 is no product, 140011 holds the settings, the others are products */
__declspec(dllexport) int __cdecl host_routes(State* L) {
    static const uint32_t guids[7] = { 100, 535, 120021, 140011, 1010200, 1010201, 1010566 };
    static const uint32_t numbers[4][4] = { { 1, 50, 50, 8 }, { 1, 40, 40, 1 }, { 1, 400, 400, 1 }, { 1, 50, 50, 8 } };
    const int fault = (int)arg(L, 1);
    const uint64_t deleter = (uint64_t)(uintptr_t)r_delete;
    memset(&c_, 0, sizeof c_);
    c_.alive = 2; c_.next = 20; c_.ship_no = (int)arg(L, 0);
    memcpy((uint8_t*)&host_globals[9] + ROUTE + 8, &deleter, 8);      /* second entry of the class table */
    c_.oil = 1010566; c_.mail[0] = 535; c_.mail[1] = 4267; c_.mail[2] = 4268; c_.excluded[0] = 120021; c_.excluded[1] = 1010566;
    for (int k = 0; k < 4; ++k) { *(uint16_t*)c_.limits[k] = (uint16_t)k; memcpy(c_.limits[k] + 8, numbers[k], 16); }
    range(c_.limits[2] + 0x20, &c_.oil, 4); range(c_.limits[3] + 0x20, c_.mail, 12);
    range(c_.settings + 0x38, c_.excluded, 8);
    range(n_.routes + 0x60, c_.limits, fault == 1 ? 0 : sizeof c_.limits);
    put(k_.head + 8, k_.node[0]);
    for (int k = 0; k < 7; ++k) {
        Asset* const a = &k_.asset[k];
        put(k_.node[k], k_.head); put(k_.node[k] + 0x10, k < 6 ? k_.node[k + 1] : k_.head);
        *(uint32_t*)(k_.node[k] + 0x20) = *(uint32_t*)(a->standard + 0x10) = guids[k];
        a->a[0x30] = 0; *(uint16_t*)(a->a + 8) = 3; put(a->a + 0x10, a->standard);
        *(uint16_t*)(a->a + 0xA) = guids[k] == 140011 ? 443 : guids[k] == 100 ? 5 : 790;
        put(a->a + 0x18, guids[k] == 140011 ? c_.settings : a->pool); *(uint32_t*)(a->a + 0x28) = 2;
    }
    for (int k = 0; k < 2; ++k) { put(n_.station[k] + 0x50, &c_); *(uint32_t*)(n_.good[k] + 8) = (uint32_t)k; }
    if (fault == 2) *(uint32_t*)(n_.route[0] + 0x84) = 1;                /* not an ordinary route */
    if (fault == 3) *(uint16_t*)(n_.route[0] + 8) = 3;                   /* mail */
    return 0;
}
/* () -> route objects alive, numbers of goods given back, questions about ships */
__declspec(dllexport) int __cdecl host_route_count(State* L) { push(L, c_.alive); push(L, c_.freed); push(L, c_.check_calls); return 3; }
/* (route) -> ships in the game's own list */
__declspec(dllexport) int __cdecl host_route_ships(State* L) {
    push(L, count8(*(uint8_t**)(node_of((uint32_t)arg(L, 0)) + 0x18) + 0x50)); return 1;
}
/* ---------- imitated windows and labels ---------- */
static struct { uint8_t manager[0x48]; uint64_t vector[3]; uint8_t stack[4][0x88]; int refuse, buttons; } ui;
static uint8_t label_manager[0x40], label_text[17][32];
static wchar_t label_room[17][5000];
/* (windows, 0 or 1 type of ours, refuse) */
__declspec(dllexport) int __cdecl host_windows(State* L) {
    const int n = (int)arg(L, 0);
    memset(&ui, 0, sizeof ui);
    ui.refuse = (int)arg(L, 2);
    put((uint8_t*)&host_globals[16], ui.manager + 8); put((uint8_t*)&host_globals[17], label_manager + 8);
    put(ui.manager + 0x38, ui.vector);
    ui.vector[0] = (uint64_t)(uintptr_t)ui.stack; ui.vector[1] = ui.vector[0] + (uint64_t)n * 0x88;
    if (n) *(uint16_t*)(ui.stack[n - 1] + 0x28) = arg(L, 1) ? 2 : 9;
    return 0;
}
__declspec(dllexport) void __fastcall host_popup(const uint8_t* manager, int16_t kind, const uint8_t* function) {
    const uint8_t* const e = k_.popup + 0x10 + kind * 0x28;
    if (ui.refuse || manager != ui.manager || *(const uint64_t*)(function + 0x38)) return;
    ui.buttons = (int)((*(const uint64_t*)(e + 0x10) - *(const uint64_t*)(e + 8)) / 0x28);
    *(int16_t*)((uint8_t*)(uintptr_t)ui.vector[1] + 0x28) = kind;
    ui.vector[1] += 0x88;
}
/* () -> windows, buttons of the last one, buttons in the asset afterwards */
__declspec(dllexport) int __cdecl host_shown(State* L) {
    push(L, (int64_t)(ui.vector[1] - ui.vector[0]) / 0x88); push(L, ui.buttons);
    push(L, (int64_t)(*(uint64_t*)(k_.popup + 0x70) - *(uint64_t*)(k_.popup + 0x68)) / 0x28);
    return 3;
}
/* Texts 1500009980 to ..87, 1500009960 to ..67 and 7: near ones as in the game until something is appended */
__declspec(dllexport) uint8_t* __fastcall host_label(const uint8_t* store, uint32_t guid, uint8_t create) {
    const int n = guid == 7 ? 8 : guid >= 1500009960 && guid < 1500009968 ? (int)guid - 1500009960 + 9 : guid < 1500009980 ? -1 : (int)guid - 1500009980;
    if (store != label_manager + 0x30 || create || n < 0 || n > 16 || (guid > 1500009987)) return 0;
    if (!*(uint64_t*)(label_text[n] + 0x18)) {
        memcpy(label_text[n], L"\u00c4b", 6); *(uint64_t*)(label_text[n] + 0x10) = 2; *(uint64_t*)(label_text[n] + 0x18) = 7;
    }
    return label_text[n];
}
__declspec(dllexport) void* __fastcall host_append(uint8_t* s, const wchar_t* data, uint64_t size) {
    const int label = s >= label_text[0] && s < label_text[0] + sizeof label_text;
    wchar_t* const room = label ? label_room[(s - label_text[0]) / 32] : calloc(5000, 2);
    const uint64_t old = *(uint64_t*)(s + 0x10);
    if (*(uint64_t*)(s + 0x18) >= 8) abort();             /* only needed once */
    memcpy(room, s, (size_t)old * 2); memcpy(room + old, data, (size_t)size * 2);
    put(s, room); *(uint64_t*)(s + 0x10) = old + size; *(uint64_t*)(s + 0x18) = 4999;
    return s;
}
/* ---------- imitated character notifications ---------- */
enum { CARDS = 12 };
static struct { uint8_t card[CARDS][0x270], button[CARDS][4][0x78]; uint64_t list[CARDS][2]; int fault, made, gone, open; } m_;
static void cards(void) { range(n_.notices + 0x68, m_.list, (size_t)m_.open * 16); }
static void __fastcall destroy_card(void* object, uint32_t release) { if (release != 1 || !object) abort(); ++m_.gone; }
static void drop(int k) {
    for (; k < m_.open - 1; ++k) memcpy(m_.list[k], m_.list[k + 1], 16);
    --m_.open; ++m_.gone; cards();
}
/* (fault), after host_notices. 1: not created, 2: other class, 3: button missing, 4: refused with a reason, 5: crash while taking it, 6: refused silently */
__declspec(dllexport) int __cdecl host_cards(State* L) {
    memset(&m_, 0, sizeof m_); m_.fault = (int)arg(L, 0); cards();
    host_globals[11] = (uint64_t)(uintptr_t)destroy_card;  /* second entry of the class table */
    return 0;
}
/* Loading a game: the same notifications as new objects */
__declspec(dllexport) int __cdecl host_reload(State* L) {
    (void)L;
    for (int k = 0; k < m_.open; ++k) {
        const uint8_t* const old = (const uint8_t*)(uintptr_t)m_.list[k][0];
        const uint64_t from = *(const uint64_t*)(old + 0x1D8), size = *(const uint64_t*)(old + 0x1E0) - from;
        uint8_t* const c = m_.card[m_.made];
        if (m_.made >= CARDS) abort();
        memcpy(c, old, sizeof m_.card[0]); memcpy(m_.button[m_.made], (const void*)(uintptr_t)from, (size_t)size);
        range(c + 0x1D8, m_.button[m_.made++], (size_t)size);
        m_.list[k][0] = (uint64_t)(uintptr_t)c;
    }
    return 0;
}
__declspec(dllexport) uint8_t** __fastcall host_create(const uint8_t* manager, uint8_t** object, uint32_t guid) {
    const int64_t n = (int64_t)(*(uint64_t*)(k_.character + 0x20) - *(uint64_t*)(k_.character + 0x18)) / 0x28 - (m_.fault == 3);
    uint8_t* const c = m_.card[m_.made];
    if (manager != n_.notices || guid != 1500009968 || *object) abort();
    if (m_.fault == 1) return object;
    type(c, m_.fault == 2 ? AREA : NOTICE);
    *(uint32_t*)(c + 0x150) = *(uint32_t*)(k_.basic + 0x18); *(uint32_t*)(c + 0x158) = *(uint32_t*)(k_.character + 0x3C);
    *(uint32_t*)(c + 0x15C) = *(uint32_t*)(k_.basic + 0x1C); *(uint32_t*)(c + 0x160) = *(uint32_t*)(k_.character + 0x38);
    *(uint32_t*)(c + 0x164) = *(uint32_t*)(k_.character + 0x10);
    range(c + 0x1D8, m_.button[m_.made], (size_t)n * 0x78);
    for (int64_t k = 0; k < n; ++k) for (int s = 0x18; s < 0x78; s += 0x20) *(uint64_t*)(m_.button[m_.made][k] + s + 0x18) = 7;
    ++m_.made;
    *object = c;
    return object;
}
__declspec(dllexport) int32_t* __fastcall host_accept(const uint8_t* manager, int32_t* id, uint8_t** object, uint16_t participant) {
    uint8_t* const c = *object;
    if (manager != n_.notices || participant != 1 || *(uint16_t*)(c + 0xD4) != 0xFFFF || host_thread[0x1570]) abort();
    *object = 0; *id = -1;
    if (m_.fault == 5) *(volatile int*)16 = 0;
    if (m_.fault == 4 || m_.fault == 6) { ++m_.gone; if (m_.fault == 4) notice(101); return id; }
    *id = *(int32_t*)(c + 8) = 100 + m_.made;
    m_.list[m_.open++][0] = (uint64_t)(uintptr_t)c; cards();
    return id;
}
__declspec(dllexport) void __fastcall host_remove(const uint8_t* manager, int32_t id, uint8_t keep) {
    if (manager != n_.notices || keep != 1) abort();
    for (int k = 0; k < m_.open; ++k) {
        const uint8_t* const c = (const uint8_t*)(uintptr_t)m_.list[k][0];
        if (*(const int32_t*)(c + 8) == id) { if (!c[0x268]) abort(); drop(k); return; }
    }
}
/* () -> open, destroyed. (notification, offset) -> number in it. (notification, button, offset) -> number in the button.
   Notifications count from 0 in the order of the list */
__declspec(dllexport) int __cdecl host_card(State* L) {
    const int n = (int)(L->top - *L->ci) - 1;
    const uint8_t* c;
    if (!n) { push(L, m_.open); push(L, m_.gone); return 2; }
    c = (const uint8_t*)(uintptr_t)m_.list[arg(L, 0)][0];
    if (n == 3) c = *(const uint8_t* const*)(c + 0x1D8) + arg(L, 1) * 0x78;
    push(L, *(const uint32_t*)(c + arg(L, n - 1)));
    return 1;
}
/* () -> 1 if the asset is as before */
__declspec(dllexport) int __cdecl host_template(State* L) {
    push(L, *(uint32_t*)(k_.character + 0x10) == 7 && *(uint32_t*)(k_.character + 0x38) == 8 && *(uint32_t*)(k_.character + 0x3C) == 9
        && *(uint32_t*)(k_.basic + 0x18) == 10 && *(uint32_t*)(k_.basic + 0x1C) == 11
        && *(uint64_t*)(k_.character + 0x20) - *(uint64_t*)(k_.character + 0x18) == sizeof k_.choice);
    return 1;
}
/* (notification, button, kind) as when it is clicked. 1: text of another start of the game, 2: other text, 3: unreadable */
__declspec(dllexport) int __cdecl host_click(State* L) {
    const int n = (int)arg(L, 0), kind = (int)arg(L, 2);
    const uint8_t* const b = *(const uint8_t* const*)(uintptr_t)(m_.list[n][0] + 0x1D8) + arg(L, 1) * 0x78;
    wchar_t text[100];
    uint8_t s[32];
    NmbFrame f;
    memset(&f, 0, sizeof f); memcpy(s, b + 0x18, 32);
    wcscpy(text, *(const wchar_t* const*)s); put(s, text);
    if (*(uint64_t*)(s + 0x10) != wcslen(text) || *(uint64_t*)(b + 0x48) || *(uint64_t*)(b + 0x68)) abort();
    if (kind == 1) text[21] = text[21] == L'9' ? L'8' : (wchar_t)(text[21] + 1);
    if (kind == 2) { wcscpy(text, L"[Participants Participant(1) Counters]"); *(uint64_t*)(s + 0x10) = wcslen(text); }
    if (kind == 3) put(s, (void*)(uintptr_t)16);
    f.size = sizeof f; f.args[2] = (uint64_t)(uintptr_t)s;
    detours[33].before(&f, detours[33].user);
    if (f.skipped) abort();
    if (b[0]) drop(n);                                     /* the window closes it */
    return 0;
}
/* (participant, GUID, quest): a trigger starts a script. (): it ends */
__declspec(dllexport) int __cdecl host_script(State* L) {
    static NmbFrame f[16];
    static uint8_t action[0x40];
    static int depth;
    if (L->top - *L->ci > 1) {
        *(uint16_t*)(action + 0x2A) = (uint16_t)arg(L, 0); *(uint32_t*)(action + 0x30) = (uint32_t)arg(L, 1); *(uint32_t*)(action + 0x2C) = (uint32_t)arg(L, 2);
        memset(&f[depth], 0, sizeof *f);
        f[depth].size = sizeof *f; f[depth].args[0] = (uint64_t)(uintptr_t)action;
        detours[34].before(&f[depth], detours[34].user); ++depth;
    } else { --depth; detours[34].after(&f[depth], detours[34].user); }
    return 0;
}
/* a pass of the main loop */
__declspec(dllexport) int __cdecl host_pass(State* L) {
    NmbFrame f;
    (void)L;
    memset(&f, 0, sizeof f); f.size = sizeof f; f.args[0] = 1;
    detours[13].before(&f, detours[13].user);
    return 0;
}
/* (state, key) */
__declspec(dllexport) int __cdecl host_key(State* L) {
    uint8_t p[0x20] = {0};
    NmbFrame f;
    memset(&f, 0, sizeof f);
    *(uint32_t*)(p + 0x10) = (uint32_t)arg(L, 0); p[0x14] = (uint8_t)arg(L, 1);
    f.size = sizeof f; f.args[1] = (uint64_t)(uintptr_t)p;
    detours[12].before(&f, detours[12].user);
    return 0;
}
/* ---------- imitated game functions with observers ---------- */
static int ran;
__declspec(dllexport) uint8_t host_thread[0x1600];
__declspec(dllexport) void __fastcall host_run(const uint8_t* manager, const void* text) {
    if (manager == mp.scripts && !strncmp(*(const char* const*)text, "g_LuaExt_Serp and", 17)
        && ((const uint64_t*)text)[2] == strlen(*(const char* const*)text) && ((const uint64_t*)text)[3] >= 16) {
        const uint64_t* const scratch = *(const uint64_t* const*)(host_thread + 0x1578);   /* start, position, size, alignment */
        if (scratch && scratch[0] && scratch[0] == scratch[1] && scratch[2] >= 4096 && scratch[3] == 8 && !scratch[4]) ++ran;
    }
}
/* the area word 0x3F02 does not exist: like the game, keeps the session before */
__declspec(dllexport) void* __fastcall host_enter(uint64_t* saver, uint16_t area) {
    static uint8_t now[16];
    (void)saver;
    *(uint16_t*)(now + 8) = area;
    if (area == 0x3F02) return 0;
    *(uint64_t*)(host_thread + 0x15A8) = (uint64_t)(uintptr_t)now;
    *(uint64_t*)(host_thread + 0x1580) = 5; *(uint64_t*)(host_thread + 0x1568) = 6;
    return 0;
}
static int64_t own_seen;
__declspec(dllexport) void __fastcall host_own(uint8_t* object, uint16_t owner) {
    own_seen = *(uint16_t*)(host_thread + 0x1574) << 8 | (*(uint64_t*)(host_thread + 0x15A8) != 0);
    *(uint16_t*)(object + 0xC) = owner;
}
/* (state) of all objects */
__declspec(dllexport) int __cdecl host_state(State* L) {
    for (int n = 0; n < w.used; ++n) w.object[n][0x54] = (uint8_t)arg(L, 0);
    return 0;
}
/* () or (value) -> the game's mark for what all computers run together */
__declspec(dllexport) int __cdecl host_mark(State* L) {
    if (L->top - *L->ci > 1) host_thread[0x1570] = (uint8_t)arg(L, 0);
    push(L, host_thread[0x1570]);
    return 1;
}
/* () -> participant, session, area of the thread; context during the last owner change */
__declspec(dllexport) int __cdecl host_context(State* L) {
    const uint8_t* const area = *(const uint8_t* const*)(host_thread + 0x15A8);
    push(L, *(uint16_t*)(host_thread + 0x1574)); push(L, *(int64_t*)(host_thread + 0x1580));
    push(L, area ? *(uint16_t*)(area + 8) : 0); push(L, own_seen);
    return 4;
}
/* ---------- imitated creation of objects ----------
   Assets: 10 building, 20 ship, 30 building for a slot, 40 module, 50 nothing of this, 60 street.
   Map of session 2, 64 x 64: x below 16 water, below 32 island 9730 of participant 0, below 48 island 17922 of participant 1,
   from 48 on 9730 with water in the second half of each block. Slot of participant 0 at 20, 3, 20. */
static struct {
    uint8_t big[6][6][16], building[0x40], looks[0x30], limits[0x20], slot[0x20], cells[16][16], fine[512], shape[0x100], heights[0x10], slot_object[0x60], made[4][0x60];
    uint8_t footprints[0x50]; uint64_t looks_list[2]; uint16_t limit_list[2][2]; uint64_t footprint_global; void* methods[4];
    int busy, limit, module_no, refuse, searches, count, no_place, heights_off, type;
    int64_t seen[12];
} s_;
static float number(int64_t bits) { float v; memcpy(&v, &bits, 4); return v; }
static int64_t bits_of(float v) { int64_t b = 0; memcpy(&b, &v, 4); return b; }
static int64_t inside(void) { const uint8_t* const area = *(const uint8_t* const*)(host_thread + 0x15A8); return area ? *(const uint16_t*)(area + 8) : -1; }
static uint8_t* make(uint32_t guid, uint16_t owner, float x, float y, float z, float rotation, uint16_t area) {
    uint8_t* const o = s_.made[s_.count & 3];
    const uint64_t oid = (uint64_t)area << 32 | (uint32_t)(900 + s_.count++);
    if (owner != context_owner() || inside() != 2) abort();       /* always the session's own area, on every computer */
    memcpy(o + 0x28, &oid, 8);
    s_.seen[0] = guid; s_.seen[1] = owner; s_.seen[2] = bits_of(x); s_.seen[3] = bits_of(y); s_.seen[4] = bits_of(z); s_.seen[5] = bits_of(rotation);
    return o;
}
typedef struct Around { float x, z, least, most; uint64_t unused, condition, toward; uint32_t index, count; } Around;
static uint8_t __fastcall p_unit_place(uint32_t guid, uint32_t unused, uint16_t owner, const Around* a, float* found) {
    if (guid != 20 || unused || owner != context_owner() || a->least || a->unused || a->condition || a->toward || a->index || a->count != 1) abort();
    ++s_.searches;
    if (s_.no_place || (a->x >= 16 && !a->most)) return 0;
    found[0] = a->most ? 5.0f : a->x; found[1] = a->z;
    return 1;
}
static uint8_t* __fastcall p_unit(uint32_t guid, uint32_t unused, uint16_t owner, const Around* a, uint8_t turned) {
    if (unused || turned || a->most || a->count != 1) abort();
    return s_.refuse ? 0 : make(guid, owner, a->x, 0, a->z, 0, 2);
}
static uint8_t* __fastcall p_build(const uint8_t* manager, uint32_t guid, const uint32_t* look, uint16_t owner, const float* at, float rotation, uint64_t main,
                                   uint32_t flags, uint16_t peer, uint64_t none, uint64_t none2) {
    if (manager != s_.heights + 1 || look[0] || peer != 0xFFFF || none || none2) abort();
    s_.seen[6] = look[1]; s_.seen[7] = (int64_t)main; s_.seen[8] = flags;
    if (s_.refuse == 2) *(volatile int*)16 = 0;
    return s_.refuse ? 0 : make(guid, owner, at[0], at[1], at[2], rotation, 9730);
}
static int __fastcall p_check(uint8_t* b, float* at, float* rotation) {
    float x, radius;
    memcpy(&x, b + 0x30, 4); memcpy(&radius, b + 0x38, 4);
    if (*(uint8_t**)(b + 8) != s_.shape || (uint8_t*)rotation != b || b[0x14] != 1 || b[0x3E] != 1 || b[0x46] || *(uint64_t*)(b + 0x48) || *(uint64_t*)(b + 0x50)
        || *(uint32_t*)(b + 0x58) != 4 || context_owner() == 0xFFFF) abort();
    s_.seen[9] = b[0x3C] | b[0x3D] << 1 | b[0x3F] << 2 | b[0x40] << 3 | b[0x41] << 4 | b[0x44] << 5 | b[0x45] << 6;
    s_.seen[10] = bits_of(radius);
    if (s_.busy && radius < 5) return 1;
    at[0] = x + (radius >= 5 ? 1.5f : 0.5f); memcpy(&at[1], b + 0x34, 4);
    return 0;
}
static void* __fastcall p_look(uint64_t* view, uint32_t guid, uint64_t look) {
    if ((uint32_t)look) abort();
    view[0] = guid; view[1] = guid == 10 && s_.type == 9 ? 0 : 5;
    return view;
}
static const uint8_t* __fastcall p_footprint(const uint8_t* store, const uint64_t* view) { if (store != s_.footprints || view[1] != 5) abort(); return s_.shape; }
static void __fastcall p_defaults(uint8_t* b, const uint8_t* asset, const uint8_t* shape) {
    const float radius = 7;
    if (asset < (const uint8_t*)k_.asset || shape != s_.shape || *(float*)(b + 0x20) < 1e38f) abort();
    memcpy(b + 0x38, &radius, 4);
    b[0x3F] = b[0x40] = 1; *(uint32_t*)(b + 0x58) = 4;
    b[0x44] = b[0x45] = s_.type != 7;
}
static void __fastcall p_grid(float* at, float rotation, const uint8_t* size) { if (size != s_.shape + 0x80 || rotation < 0) abort(); at[0] = (float)(int)at[0]; at[1] = (float)(int)at[1]; }
static uint8_t __fastcall p_unique(uint32_t guid, uint16_t area, uint64_t none) { (void)guid; if (none || area == 2) abort(); s_.seen[11] = area; return !s_.limit; }
static int __fastcall p_module(const void* modules, uint32_t guid, uint8_t option) { if (modules != &s_ || guid != 40 || option) abort(); return !s_.module_no; }
static const uint8_t* __fastcall p_slot(const uint8_t* slots, const float* at, uint32_t guid, uint64_t unused, uint64_t none, uint16_t owner) {
    const float x = at[0] - 20, y = at[1] - 3, z = at[2] - 20;
    if (slots != s_.heights + 2 || guid != 30 || unused || none) abort();
    return owner == 0 && x * x + y * y + z * z <= 25 ? s_.slot_object : 0;
}
static float __fastcall p_height(const uint8_t* heights, float x, float z) { if (heights != s_.heights || x >= 64 || z >= 64) abort(); return x < 16 ? -4.0f : 2.0f; }
static void* __fastcall p_component(const uint8_t* object, uint32_t id, uint8_t option) { if (object != w.object[4] || id != 291 || option != 1) abort(); return &s_; }
__declspec(dllexport) const void* host_spawn_calls[13] = { p_unit_place, p_unit, p_build, p_check, p_look, p_footprint, p_defaults, p_grid, p_unique, p_module, p_slot,
    p_height, &s_.footprint_global };
/* (fault), after host_world, host_look and host_match */
__declspec(dllexport) int __cdecl host_spawn(State* L) {
    static const uint16_t ids[6][5] = { { 3, 276, 345, 278 }, { 3, 367 }, { 3, 276, 345, 297 }, { 3, 276, 345, 277 }, { 3, 345 }, { 3, 276, 345, 363 } };
    const int fault = (int)arg(L, 0);
    const float slot_at[4] = { 20, 3, 20, 1.57079637f };
    uint8_t* const gsm = w.gsm[0];
    memset(&s_, 0, sizeof s_);
    for (int n = 0; n < 6; ++n) {
        int size = 0;
        for (; size < 5 && ids[n][size]; ++size) {
            const uint16_t id = ids[n][size];
            *(uint16_t*)s_.big[n][size] = id;
            put(s_.big[n][size] + 8, id == 3 ? k_.asset[n].standard : id == 345 ? s_.looks : id == 297 ? s_.slot : id == 278 ? s_.limits : s_.building);
        }
        k_.asset[n].a[0x30] = 1;
        range(k_.asset[n].a + 8, s_.big[n], (size_t)size * 16);
    }
    put(s_.looks + 0x18, s_.looks_list); put(s_.looks + 0x20, s_.looks_list + 2);          /* two variations */
    s_.limit_list[1][0] = 1; s_.limit_list[1][1] = fault == 15 ? 0 : 1;
    put(s_.limits + 0x10, s_.limit_list); put(s_.limits + 0x18, s_.limit_list + 2);
    if (fault >= 13 && fault <= 15) *(uint32_t*)(w.object[4] + 8) = 10;                    /* the same building on 9730, of another participant */
    if (fault == 14 || fault == 16) *(uint32_t*)(w.object[4] + 0x58) = 4;                  /* only a rest of it */
    s_.slot[0x10] = 1;
    memcpy(s_.slot_object + 0x40, slot_at, 16);
    put((uint8_t*)&s_.footprint_global, s_.footprints + 0x48);
    s_.methods[3] = (void*)p_component; put(w.object[4], s_.methods); put(w.object[4] + 0x18, &k_.asset[4]);
    *(uint16_t*)s_.big[4][1] = 291;                                                        /* the object 4467 owns modules */
    *(uint32_t*)(gsm + 0xF8) = 64; *(uint32_t*)(gsm + 0xFC) = 4; *(uint32_t*)(gsm + 0x100) = 64;
    put(gsm + 0x108, s_.cells);
    for (int k = 0; k < 16; ++k) *(uint16_t*)s_.cells[k] = (uint16_t)(k % 4 == 0 ? 2 : k % 4 == 1 ? 9730 : 17922);
    for (int k = 0; k < 256; ++k) *(uint16_t*)(s_.fine + k * 2) = (uint16_t)(k / 16 < 8 ? 9730 : 2);
    for (int k = 3; k < 16; k += 4) put(s_.cells[k] + 8, s_.fine);
    *(uint32_t*)s_.heights = 128; *(uint32_t*)(s_.heights + 8) = 128;
    { static uint8_t terrain[0x80]; put(terrain + 0x78, fault == 2 ? 0 : s_.heights); put(w.session[0] + 0x430, terrain); }
    put(w.session[0] + 0x2F0, s_.heights + 1); put(w.session[0] + 0x408, s_.heights + 2);
    if (fault == 1) put(gsm + 0x108, 0);
    if (fault == 3) s_.footprint_global = 0;
    if (fault == 4) s_.busy = 1;
    if (fault == 5) s_.limit = 1;
    if (fault == 6) s_.module_no = 1;
    if (fault == 7) s_.type = 7;
    if (fault == 8) s_.refuse = 1;
    if (fault == 9) s_.type = 9;
    if (fault == 10) s_.refuse = 2;
    if (fault == 11) s_.no_place = 1;
    if (fault == 12) *(uint64_t*)(gsm + 0x108) = 16;
    return 0;
}
/* (n) -> what the last creation was called with. () -> objects created, searches for a place */
__declspec(dllexport) int __cdecl host_made(State* L) {
    if (L->top - *L->ci > 1) { push(L, s_.seen[arg(L, 0)]); return 1; }
    push(L, s_.count); push(L, s_.searches);
    return 2;
}
/* (event 11 or 12, goods, with target) */
__declspec(dllexport) int __cdecl host_done(State* L) {
    const int id = (int)arg(L, 0), n = (int)arg(L, 1);
    uint8_t p[0xB0] = {0}, target[0x40] = {0}, user[0x40] = {0};
    static struct Good { struct Good *next, *back; uint32_t guid, unused[2]; int32_t amount; } goods[300];
    NmbFrame f;
    memset(&f, 0, sizeof f);
    f.size = sizeof f; f.args[0] = (uint64_t)(uintptr_t)p;
    *(uint16_t*)(host_thread + 0x1574) = 3;
    if (id == 11) {
        *(uint32_t*)(p + 0xA0) = 191146; *(uint64_t*)(target + 0x28) = 77; *(uint32_t*)(target + 8) = 88;
        *(uint64_t*)(user + 0x28) = 66; *(uint32_t*)(user + 8) = 99; f.args[1] = (uint64_t)(uintptr_t)user;
        *(uint32_t*)(p + 0x68) = n ? 1 : 2;   /* 1: cancelled on the way */
        if (arg(L, 2)) f.args[2] = (uint64_t)(uintptr_t)target;
    } else {
        put(p + 0x10, &goods[0]); *(uint16_t*)(p + 0x48) = 1; *(uint16_t*)(p + 0x4A) = (uint16_t)arg(L, 2);
        *(uint16_t*)(p + 0x4C) = 9730; *(uint64_t*)(p + 0x50) = 55; *(int32_t*)(p + 0x70) = n ? -500 : 0;
        for (int k = 0; k <= n; ++k) { goods[k].next = &goods[k < n ? k + 1 : 0]; goods[k].guid = 1000u + (uint32_t)k; goods[k].amount = k == 2 ? 0 : -k; }
    }
    detours[id - 1].before(&f, detours[id - 1].user);
    *(uint16_t*)(host_thread + 0x1574) = 0;
    return 0;
}
/* a piece of memory for the test: (offset) -> address; (offset, bytes, value) writes */
static uint8_t room[0x1000];
__declspec(dllexport) int __cdecl host_room(State* L) { push(L, (int64_t)(uintptr_t)(room + arg(L, 0))); return 1; }
__declspec(dllexport) int __cdecl host_poke(State* L) {
    const int64_t v = arg(L, 2);
    memcpy(room + arg(L, 0), &v, (size_t)arg(L, 1));
    return 0;
}
/* (event, result, seven arguments): before, then after. Offset 0xF00 (8 bytes) is written to 0xF08 in between. */
__declspec(dllexport) int __cdecl host_hook(State* L) {
    const NmbDetour* const d = &detours[arg(L, 0) - 1];
    NmbFrame f;
    memset(&f, 0, sizeof f);
    f.size = sizeof f; f.layout = d->layout;
    for (int k = 0; k < 7; ++k) f.args[k] = (uint64_t)arg(L, 2 + k);
    *(uint64_t*)(host_thread + 0x1580) = *(uint64_t*)(room + 0xF10);           /* the current session */
    if (d->before) d->before(&f, d->user);
    if (*(uint64_t*)(room + 0xF00)) *(uint16_t*)(uintptr_t)*(uint64_t*)(room + 0xF00) = *(uint16_t*)(room + 0xF08);
    f.post = f.has_result = 1; f.result = (uint64_t)arg(L, 1); *(uint64_t*)(host_thread + 0x1580) = 0;
    if (d->after) d->after(&f, d->user);
    push(L, (int64_t)d->layout.count);
    return 1;
}
/* (event 8..10, 14, old, new) -> calls of host_run so far */
__declspec(dllexport) int __cdecl host_change(State* L) {
    const int id = (int)arg(L, 0);
    uint8_t p[0x60] = {0};
    NmbFrame f;
    *(uint64_t*)(p + 0x28) = 0x1234567800000001ull; *(uint32_t*)(p + 8) = 1010372; *(uint16_t*)(p + 0xC) = (uint16_t)arg(L, 1);
    if (id == 9) { *(uint16_t*)(p + 0x4A) = 9730; *(uint16_t*)(p + 0x4E) = (uint16_t)arg(L, 1); }
    if (id == 10) { p[9] = (uint8_t)arg(L, 1); p[8] = 1; }
    memset(&f, 0, sizeof f);
    f.size = sizeof f; f.args[0] = (uint64_t)(uintptr_t)p; f.args[1] = (uint64_t)arg(L, 2);
    detours[id - 1].before(&f, detours[id - 1].user);
    if (id == 10) {
        detours[9].after(&f, detours[9].user);   /* still loading */
        p[8] = p[9] = 0;
        detours[9].after(&f, detours[9].user);
    }
    push(L, *(uint64_t*)(host_thread + 0x1578) ? -1 : ran);   /* removed again */
    return 1;
}
static DWORD WINAPI worker(void* p) {
    uint8_t data[16] = {0};
    for (int k = 0; k < 1000; ++k) { *(uint32_t*)data = (uint32_t)k; fire(6, data); }
    (void)p;
    return 0;
}
/* Events from two other threads while Lua works */
static HANDLE threads[2];
__declspec(dllexport) int __cdecl host_threads(State* L) {
    if (arg(L, 0)) for (int k = 0; k < 2; ++k) threads[k] = CreateThread(0, 0, worker, 0, 0, 0);
    else WaitForMultipleObjects(2, threads, TRUE, INFINITE);
    return 0;
}
