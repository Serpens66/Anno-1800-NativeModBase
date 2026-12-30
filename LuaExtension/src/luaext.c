/* Serp_LuaExtension: connects the game's Lua with the Python that the game already runs, and copies
   seven object events that Python itself cannot convert. It also reads the game's object lists,
   evaluates text expressions, shows notifications, changes trade routes, creates objects, sends data to all computers of a match and calls Lua during pause.
   One DLL, two entrances:
   - Lua loads it with package.loadlib (ext_* functions).
   - NativeModBase loads it (NativeModDescribe). The Lua part uses that copy.
   The game exports no Lua API. So only integers cross the border, written like the game's own
   integer push. Strings travel as 8 byte pieces, which avoids any further layout assumption. */
#include <windows.h>
#include <float.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "module_api.h"

/* ---------- Lua stack ---------- */
typedef struct Value { int64_t i; int32_t tag; int32_t pad; } Value;
typedef struct CallInfo { Value* func; } CallInfo;
typedef struct State {            /* only the fields used here */
    uint8_t head[0x10];
    Value* top;                   /* +0x10 */
    void* global;                 /* +0x18 */
    CallInfo* ci;                 /* +0x20 */
} State;
enum { TAG_INTEGER = 0x13, VERSION = 17, WORDS = 16, MAX_INPUT = 16 << 20 };

/* Unknown programs get no stack access at all. */
enum { UNKNOWN, UBISOFT, STEAM, TEST };
static int known_host(void) {
    static int cached = -1;
    if (cached < 0) {
        const uint8_t* base = (const uint8_t*)GetModuleHandleW(NULL);
        const IMAGE_NT_HEADERS64* nt =
            (const IMAGE_NT_HEADERS64*)(base + ((const IMAGE_DOS_HEADER*)base)->e_lfanew);
        const DWORD stamp = nt->FileHeader.TimeDateStamp, size = nt->OptionalHeader.SizeOfImage,
                    sum = nt->OptionalHeader.CheckSum;
        cached = stamp == 0x673210e1 && size == 0x1a057000 && sum == 0x19aee8da ? UBISOFT   /* 34203 */
               : stamp == 0x673219a2 && size == 0x1a055000 && sum == 0x19ae9c1e ? STEAM     /* 34201 */
               : stamp == 0x5c30ca47 && size == 0x1e000 ? TEST : UNKNOWN;                   /* lua53.exe 5.3.5 */
    }
    return cached;
}
static void push(State* L, int64_t v) {
    L->top->i = v;
    L->top->tag = TAG_INTEGER;
    ++L->top;
}
/* All arguments must be integers. Returns their number, or -1. */
static int arguments(State* L, const Value** first) {
    const Value* a = L->ci->func + 1;
    const int n = (int)(L->top - a);
    for (int k = 0; k < n; ++k) if (a[k].tag != TAG_INTEGER) return -1;
    *first = a;
    return n;
}

/* ---------- Python, stable C API of the already loaded python35.dll ---------- */
typedef void PyObject;
static struct {
    int (*IsInitialized)(void);
    int (*Ensure)(void);
    void (*Release)(int);
    PyObject* (*AddModule)(const char*);
    PyObject* (*GetDict)(PyObject*);
    int (*SetItemString)(PyObject*, const char*, PyObject*);
    PyObject* (*GetItemString)(PyObject*, const char*);
    PyObject* (*RunString)(const char*, int, PyObject*, PyObject*, void*);
    PyObject* (*CallFunction)(PyObject*, ...);
    PyObject* (*BytesFrom)(const char*, intptr_t);
    int (*BytesAs)(PyObject*, char**, intptr_t*);
    void (*Fetch)(PyObject**, PyObject**, PyObject**);
    void (*Restore)(PyObject*, PyObject*, PyObject*);
    void (*Clear)(void);
    PyObject* (*Str)(PyObject*);
    char* (*AsUTF8)(PyObject*, intptr_t*);
    void (*DecRef)(PyObject*);
} py;

/* Never loads or starts Python: that is the game's job. */
static int python_ready(void) {
    static int found;
    if (!found) {
        static const char* const names[] = {
            "Py_IsInitialized", "PyGILState_Ensure", "PyGILState_Release", "PyImport_AddModule",
            "PyModule_GetDict", "PyDict_SetItemString", "PyDict_GetItemString", "PyRun_StringFlags",
            "PyObject_CallFunctionObjArgs", "PyBytes_FromStringAndSize", "PyBytes_AsStringAndSize",
            "PyErr_Fetch", "PyErr_Restore", "PyErr_Clear", "PyObject_Str", "PyUnicode_AsUTF8AndSize", "Py_DecRef" };
        FARPROC all[sizeof names / sizeof *names];
        const HMODULE dll = GetModuleHandleW(L"python35.dll");
        if (!dll) return 0;
        for (size_t k = 0; k < sizeof names / sizeof *names; ++k)
            if (!(all[k] = GetProcAddress(dll, names[k]))) return 0;
        C_ASSERT(sizeof all == sizeof py);
        memcpy(&py, all, sizeof py);
        found = 1;
    }
    return py.IsInitialized();
}

static char *input, *output;
static size_t input_size, input_room, output_size;

static int set_output(const char* data, size_t size) {
    char* copy = (char*)malloc(size + 1);
    if (!copy) return 0;
    memcpy(copy, data, size);
    free(output);
    output = copy;
    output_size = size;
    return 1;
}
static int set_output_more(const void* data, size_t size) {
    char* grown = (char*)realloc(output, output_size + size + 1);
    if (!grown) return 0;
    memcpy(grown + output_size, data, size);
    output = grown;
    output_size += size;
    return 1;
}
static void error_text(void) {
    PyObject *type = 0, *value = 0, *trace = 0, *text;
    const char* s = 0;
    intptr_t n = 0;
    py.Fetch(&type, &value, &trace);
    text = value || type ? py.Str(value ? value : type) : 0;
    if (text) s = py.AsUTF8(text, &n);
    if (s) set_output(s, (size_t)n); else set_output("unknown Python error", 20);
    py.Clear();
    if (text) py.DecRef(text);
    if (type) py.DecRef(type);
    if (value) py.DecRef(value);
    if (trace) py.DecRef(trace);
}
enum { RUN_SOURCE = 1, RUN_DISPATCH = 2 };
enum { OK = 1, FAILED = 0, NO_PYTHON = -1, BAD_CALL = -2 };

static int run(int64_t kind) {
    PyObject *dict, *result = 0;
    PyObject *type = 0, *value = 0, *trace = 0;
    int status = FAILED, gil;
    const size_t size = input_size;
    input_size = 0;
    if ((kind != RUN_SOURCE && kind != RUN_DISPATCH) || !input) return BAD_CALL;
    if (!python_ready()) return NO_PYTHON;
    gil = py.Ensure();
    /* Lua may itself have been called from Python. Leave that caller's error state alone. */
    py.Fetch(&type, &value, &trace);
    dict = py.GetDict(py.AddModule("serp_luaext"));
    if (kind == RUN_SOURCE) {
        input[size] = 0;           /* room for it is always reserved */
        py.SetItemString(dict, "__builtins__", py.AddModule("builtins"));
        result = py.RunString(input, 257 /* Py_file_input */, dict, dict, NULL);
        if (result && set_output("", 0)) status = OK;
    } else {
        PyObject* function = py.GetItemString(dict, "dispatch");
        PyObject* data = function ? py.BytesFrom(input, (intptr_t)size) : 0;
        char* bytes;
        intptr_t length;
        if (!function) { set_output("bridge is not installed", 23); goto done; }
        if (data) {
            result = py.CallFunction(function, data, NULL);
            py.DecRef(data);
        }
        if (result && !py.BytesAs(result, &bytes, &length) && set_output(bytes, (size_t)length)) status = OK;
    }
    if (status != OK) error_text();
done:
    if (result) py.DecRef(result);
    py.Restore(type, value, trace);
    py.Release(gil);
    return status;
}

/* ---------- reading game memory ---------- */
static uint64_t u64(const uint8_t* p) { uint64_t v; memcpy(&v, p, 8); return v; }
static uint32_t u32(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint16_t u16(const uint8_t* p) { uint16_t v; memcpy(&v, p, 2); return v; }
static const uint8_t* ptr(const uint8_t* p) { return (const uint8_t*)(uintptr_t)u64(p); }

/* ---------- object lists ----------
   Layouts: Native/Documentation/reverse-engineering/object-enumeration.md.
   Only reads. The lists have no lock, so everything is copied in one go, without calling Lua or the
   game in between, and only while the game itself has given this thread its scripting role. */
enum { WRONG_THREAD = -3, NOT_LOADED = -4, BLOCKED = -5, INCONSISTENT = -6, NO_MEMORY = -7, NO_SETUP = -8 };
enum { SLOTS = 64, BUCKETS = 7, MAX_NODES = 4000000, MAX_AREAS = 65536 };
typedef struct Object {           /* read by serp_luaext.lua, 40 bytes */
    uint64_t oid;
    uint32_t guid, session_guid;
    uint16_t owner, kind, session_id, area;
    float position[3];
    uint32_t flags;
} Object;
C_ASSERT(sizeof(Object) == 40);
typedef struct Filter {           /* written by serp_luaext.lua, followed by the GUIDs, the owners and the properties */
    int64_t session;              /* session GUID, 0 displayed, -1 all */
    int32_t area;                 /* -1 any */
    uint32_t mask, guids, owners, properties, unused;
} Filter;
C_ASSERT(sizeof(Filter) == 32);
typedef struct Lists { uint32_t *guids, *owners, *properties; const uint8_t* asset_class; } Lists;
static Object* objects;
static size_t object_count, object_room;

static int by_place(const void* x, const void* y) {   /* the same order on every computer */
    const Object *a = (const Object*)x, *b = (const Object*)y;
    const uint32_t i = (uint32_t)a->oid, j = (uint32_t)b->oid;
    if (a->session_id != b->session_id) return a->session_id < b->session_id ? -1 : 1;
    if (a->area != b->area) return a->area < b->area ? -1 : 1;
    if (i != j) return i < j ? -1 : 1;
    return a->oid < b->oid ? -1 : a->oid > b->oid;
}
static int by_value(const void* x, const void* y) {
    const uint32_t a = *(const uint32_t*)x, b = *(const uint32_t*)y;
    return a < b ? -1 : a > b;
}
static int wanted(uint32_t v, const uint32_t* list, uint32_t n) {
    return !n || bsearch(&v, list, n, sizeof *list, by_value);
}
static int has_any(const uint8_t* asset, const uint32_t* list, uint32_t n);
static int read_list(const uint8_t* end, const Filter* f, const Lists* l, const Object* place, unsigned* steps) {
    const uint8_t* node;
    if (!end) return INCONSISTENT;
    for (node = ptr(end); node != end; node = ptr(node)) {
        const uint8_t* const o = ptr(node + 0x18);
        Object* r;
        if (++*steps > MAX_NODES) return INCONSISTENT;
        if (!o) continue;
        if (u64(o + 0x28) != u64(node + 0x10)) return INCONSISTENT;
        if (!(u32(o + 0x58) & f->mask) || !wanted(u32(o + 8), l->guids, f->guids)
            || !wanted(u16(o + 0xC), l->owners, f->owners)) continue;
        if (f->properties) {
            const uint8_t* const asset = ptr(o + 0x18);
            const int has = !asset || ptr(asset) != l->asset_class ? -1 : has_any(asset, l->properties, f->properties);
            if (has < 0) return INCONSISTENT;
            if (!has) continue;
        }
        if (object_count == object_room) {
            const size_t room = object_room ? object_room * 2 : 4096;
            Object* grown = (Object*)realloc(objects, room * sizeof *objects);
            if (!grown) return NO_MEMORY;
            objects = grown;
            object_room = room;
        }
        r = &objects[object_count++];
        *r = *place;
        r->oid = u64(o + 0x28);
        r->guid = u32(o + 8);
        r->owner = u16(o + 0xC);
        r->kind = u16(o + 0xE);
        memcpy(r->position, o + 0x40, 12);
        r->flags = u32(o + 0x58);
    }
    return OK;
}
static int read_session(const uint8_t* session, const Filter* f, const Lists* l, unsigned* steps) {
    const uint8_t* const manager = ptr(session + 0x208);
    const uint8_t *entry, *end;
    if (!manager) return NOT_LOADED;
    entry = ptr(manager + 0x58);
    end = ptr(manager + 0x60);
    if (end < entry || (end - entry) % 16 || (end - entry) / 16 > MAX_AREAS) return INCONSISTENT;
    for (; entry != end; entry += 16) {
        const uint8_t *const area = ptr(entry + 8), *lists;
        Object place = {0};
        if (!area) continue;
        if (u16(entry) != u16(area + 8)) return INCONSISTENT;
        if (f->area >= 0 && f->area != u16(entry)) continue;
        if (!(lists = ptr(area + 0xE8))) continue;
        place.session_guid = u32(session + 8);
        place.session_id = u16(session + 0xC);
        place.area = u16(entry);
        for (int k = 0; k < BUCKETS; ++k) {
            const uint8_t* const bucket = lists + 0x40 + k * 0xB8;
            int status;
            if (bucket[0xB0]) return BLOCKED;
            /* objects created during one of the game's own loops wait in the second list */
            if ((status = read_list(ptr(bucket + 0x20), f, l, &place, steps)) != OK
                || (status = read_list(ptr(bucket + 0x60), f, l, &place, steps)) != OK) return status;
        }
    }
    return OK;
}
/* Global variables and functions of the game. Usage: docs/functions.md */
typedef struct Text { uint8_t allocator[8], string[32]; } Text;   /* string: UTF-16, see eval_text */
typedef struct Result { int32_t status, pad; Text* text; uint8_t* control; int32_t index, pad2; } Result;
typedef struct Wide { const wchar_t* data; uint64_t unused, size, room; } Wide;
C_ASSERT(sizeof(Result) == 0x20 && sizeof(Wide) == 0x20);
typedef Result* (__fastcall* Eval)(void*, Result*, const Wide*);
typedef void* (__fastcall* Insert)(uint8_t*, const uint8_t*, const uint8_t*, const uint8_t*);
typedef void (__fastcall* Run)(const uint8_t*, const void*);
typedef void* (__fastcall* EnterArea)(uint64_t*, uint16_t);
typedef void (__fastcall* ChangeOwner)(const uint8_t*, uint16_t);
typedef void (__fastcall* OpenPopup)(const uint8_t*, int16_t, const void*);
typedef uint8_t* (__fastcall* FindLabel)(const uint8_t*, uint32_t, uint8_t);
typedef void* (__fastcall* Append)(uint8_t*, const wchar_t*, uint64_t);
typedef int32_t* (__fastcall* Show)(const uint8_t*, int32_t*, uint32_t, uint16_t, uint16_t);
typedef void (__fastcall* ShowPlace)(const uint8_t*);
typedef uint8_t** (__fastcall* CreateNotice)(const uint8_t*, uint8_t**, uint32_t);
typedef int32_t* (__fastcall* AcceptNotice)(const uint8_t*, int32_t*, uint8_t**, uint16_t);
typedef void (__fastcall* RemoveNotice)(const uint8_t*, int32_t, uint8_t);
enum { ASSETS, ASSET, TEMPLATE, BUFFS, QUESTS, AREA, ROUTE, GROUP, NOTICE, TYPES };
typedef struct Game {
    const uint8_t *sessions, *roles, *text, *setup, *online, *messages, *scripts;   /* objects, 0 if missing */
    const uint8_t *assets, *quests, *popups, *labels, *notices, *player, *routes;
    const uint8_t* types[TYPES];   /* class tables, to recognize objects before reading them */
    Eval eval;          /* 0 if the code is not the expected one */
    Insert insert;
    Run run;
    EnterArea enter;
    ChangeOwner own;    /* no check of its code: NativeModBase has its hook there. The build is known. */
    OpenPopup popup;
    FindLabel label;
    Append append;
    Show show;
    ShowPlace show_place;
    CreateNotice create;    /* the two halves of show */
    AcceptNotice accept;
    RemoveNotice remove;
} Game;
static const uint8_t* object_at(const uint8_t* global) { return ptr(global) ? ptr(global) - 8 : 0; }
static int find_game(Game* g) {
    /* order: sessions, roles, text, setup, online, messages, scripts, assets, quests, eval, inner eval, insert, run, enter area, change owner,
       popups, labels, open popup, find label, append to string, notifications, local player, trade routes,
       show notification, show notification with a place, remove notification */
    static const uint32_t places[2][26] = {
        { 0x62B6F80, 0x62B6F50, 0x62D14F8, 0x62D08B0, 0x62D08C8, 0x62D0980, 0x62B6FA0,
          0x62D5060, 0x62D08F8, 0x23C0850, 0x773860, 0x95320, 0x75FA40, 0x25CA40, 0xC19CD0,
          0x62D14C0, 0x62D08B8, 0x355E50, 0x4024D00, 0x4E610, 0x62D09B8, 0x62D0920, 0x62D0968, 0x3CD710, 0x96B5C0, 0x3D12E0 },
        { 0x62BC260, 0x62BC230, 0x62D67D8, 0x62D5B88, 0x62D5B98, 0x62D5C50, 0x62BC280,
          0x62DA330, 0x62D5BC8, 0x23C4200, 0x7771D0, 0x95320, 0x763300, 0x25FD30, 0xC1D670,
          0x62D67A0, 0x62D5B80, 0x359140, 0x40285E0, 0x4E610, 0x62D5C78, 0x62D5BF0, 0x62D5C38, 0x3D0A00, 0x96EF10, 0x3D45D0 } };
    static const uint32_t types[2][TYPES] = {
        { 0x52A7790, 0x52A78D0, 0x52A7840, 0x51228B8, 0x50EF0B8, 0x5103540, 0x513E470, 0x52A7800, 0x50B2F70 },
        { 0x52AC078, 0x52AC0E8, 0x52AC048, 0x5125F48, 0x50F2748, 0x5106BD0, 0x5141B00, 0x52AC008, 0x50B65F8 } };
    static const uint8_t eval_code[] = {
        0x48,0x89,0x54,0x24,0x10,0x53,0x48,0x83,0xec,0x30,0x48,0x8b,0xda,0x33,0xc0,0x89,0x44,0x24,0x20,0x48,0x8b,0x0d };
    static const uint8_t inner_code[] = {
        0x48,0x89,0x54,0x24,0x10,0x53,0x56,0x57,0x48,0x83,0xec,0x30,0x49,0x8b,0xd8,0x48,0x8b,0xfa,0x48,0x8b,0xf1,0x33,0xc9,
        0x89,0x4c,0x24,0x20,0x48,0x8b,0x86,0xb0,0,0,0,0x48,0x89,0x08,0x48,0x89,0x48,0x08,0x89,0x48,0x10,0x48,0x89,0x48,0x20 };
    static const uint8_t insert_code[] = {
        0x4c,0x89,0x44,0x24,0x18,0x48,0x89,0x54,0x24,0x10,0x48,0x89,0x4c,0x24,0x08,0x53,0x56,0x57,0x41,0x54,0x41,0x55,
        0x41,0x56,0x41,0x57,0x48,0x83,0xec,0x40,0x49,0x8b,0xf1,0x4d,0x8b,0xe0,0x48,0x8b,0xda,0x49,0x2b,0xf0 };
    static const uint8_t run_code[] = {
        0x40,0x55,0x48,0x8b,0xec,0x48,0x83,0xec,0x70,0x45,0x33,0xc0,0x44,0x89,0x45,0xb0,0x48,0x8b,0x49,0x78,0x4c,0x89,0x45,0xc8 };
    static const uint8_t enter_code[] = {
        0x48,0x89,0x5c,0x24,0x18,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x57,0x48,0x83,0xec,0x20,0x65,0x48,0x8b,0x04,0x25,
        0x58,0,0,0,0x33,0xff,0x41,0xbc,0xa8,0x15,0,0,0x0f,0xb7,0xda };
    static const uint8_t popup_code[] = {
        0x4c,0x8b,0xdc,0x49,0x89,0x5b,0x08,0x49,0x89,0x73,0x10,0x57,0x48,0x81,0xec,0x90,0,0,0,0x0f,0xb7,0xda,0x48,0x8b,0xf9,
        0x33,0xf6,0x49,0x89,0x73,0xf0,0x49,0x8b,0x48,0x38 };
    static const uint8_t label_code[] = {
        0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20,0x41,0x56,
        0x48,0x83,0xec,0x40,0x41,0x0f,0xb6,0xf8,0x8b,0xda,0x48,0x8b,0xf1,0x85,0xd2 };
    static const uint8_t append_code[] = {
        0x40,0x53,0x48,0x83,0xec,0x30,0x48,0x8b,0xd9,0x48,0x8b,0x49,0x10,0x4c,0x8b,0x4b,0x18,0x49,0x8b,0xc1,0x48,0x2b,0xc1,
        0x4c,0x3b,0xc0,0x77,0x43 };
    static const uint8_t show_code[] = {
        0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20,0x41,0x56,
        0x48,0x83,0xec,0x40,0x41,0x0f,0xb7,0xe9,0x48,0x8b,0xfa,0x4c,0x8b,0xf1,0xbe,0x70,0x15,0,0 };
    /* from byte 8 and 37 on: NativeModBase has its own hook at the first bytes */
    static const uint8_t place_code[] = { 0x48,0x8b,0xf9,0x48,0x8b,0x05 };
    static const uint8_t place_code2[] = { 0x44,0x8b,0x01,0x48,0x8d,0x54,0x24,0x70,0xe8 };
    static const uint8_t remove_code[] = {
        0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x30,0x45,0x0f,0xb6,0xd0,0x4c,0x8b,0xd9,0xbf,0x70,0x15,0,0,
        0x65,0x48,0x8b,0x04,0x25,0x58,0,0,0,0x48,0x03,0x38,0x0f,0xb6,0x1f,0x88,0x5c,0x24,0x48,0xc6,0x07,0,0x83,0xfa,0xff };
    enum { CALL_CREATE = 0x44, CALL_ACCEPT = 0x94 };   /* in show notification */
    const uint8_t *at[26], *base = (const uint8_t*)GetModuleHandleW(NULL);
    const int program = known_host();
    memset(g, 0, sizeof *g);
    if (program == UNKNOWN) return 0;
    if (program == TEST) {
        const HMODULE test = GetModuleHandleW(L"host.dll");
        if (!test || !(base = (const uint8_t*)GetProcAddress(test, "host_globals"))) return 0;
        for (int k = 0; k < 9; ++k) at[k] = base + k * 8;
        at[15] = base + 16 * 8; at[16] = base + 17 * 8;
        for (int k = 20; k < 23; ++k) at[k] = base + (k - 2) * 8;
        g->show = (Show)(void*)GetProcAddress(test, "host_show");
        g->show_place = (ShowPlace)(void*)GetProcAddress(test, "host_show_place");
        g->create = (CreateNotice)(void*)GetProcAddress(test, "host_create");
        g->accept = (AcceptNotice)(void*)GetProcAddress(test, "host_accept");
        g->remove = (RemoveNotice)(void*)GetProcAddress(test, "host_remove");
        g->popup = (OpenPopup)(void*)GetProcAddress(test, "host_popup");
        g->label = (FindLabel)(void*)GetProcAddress(test, "host_label");
        g->append = (Append)(void*)GetProcAddress(test, "host_append");
        for (int k = 0; k < TYPES; ++k) g->types[k] = base + 9 * 8 + k;   /* any distinct addresses */
        g->eval = (Eval)(void*)GetProcAddress(test, "host_eval");
        g->insert = (Insert)(void*)GetProcAddress(test, "host_insert");
        g->run = (Run)(void*)GetProcAddress(test, "host_run");
        g->enter = (EnterArea)(void*)GetProcAddress(test, "host_enter");
        g->own = (ChangeOwner)(void*)GetProcAddress(test, "host_own");
    } else {
        for (int k = 0; k < 26; ++k) at[k] = base + places[program == STEAM][k];
        for (int k = 0; k < TYPES; ++k) g->types[k] = base + types[program == STEAM][k];
        if (!memcmp(at[9], eval_code, sizeof eval_code) && !memcmp(at[10], inner_code, sizeof inner_code)
            && at[9] + 0x1a + (int32_t)u32(at[9] + 0x16) == at[2]          /* reads the expected manager */
            && at[9] + 0x2a + (int32_t)u32(at[9] + 0x26) == at[10]) g->eval = (Eval)(uintptr_t)at[9];
        if (!memcmp(at[11], insert_code, sizeof insert_code)) g->insert = (Insert)(uintptr_t)at[11];
        if (!memcmp(at[12], run_code, sizeof run_code)) g->run = (Run)(uintptr_t)at[12];
        if (!memcmp(at[13], enter_code, sizeof enter_code)) g->enter = (EnterArea)(uintptr_t)at[13];
        g->own = (ChangeOwner)(uintptr_t)at[14];
        if (!memcmp(at[17], popup_code, sizeof popup_code)) g->popup = (OpenPopup)(uintptr_t)at[17];
        if (!memcmp(at[18], label_code, sizeof label_code)) g->label = (FindLabel)(uintptr_t)at[18];
        if (!memcmp(at[19], append_code, sizeof append_code)) g->append = (Append)(uintptr_t)at[19];
        if (!memcmp(at[23], show_code, sizeof show_code)) {
            g->show = (Show)(uintptr_t)at[23];
            if (at[23][CALL_CREATE] == 0xE8 && at[23][CALL_ACCEPT] == 0xE8) {
                g->create = (CreateNotice)(uintptr_t)(at[23] + CALL_CREATE + 5 + (int32_t)u32(at[23] + CALL_CREATE + 1));
                g->accept = (AcceptNotice)(uintptr_t)(at[23] + CALL_ACCEPT + 5 + (int32_t)u32(at[23] + CALL_ACCEPT + 1));
            }
        }
        if (!memcmp(at[25], remove_code, sizeof remove_code)) g->remove = (RemoveNotice)(uintptr_t)at[25];
        if (!memcmp(at[24] + 8, place_code, sizeof place_code) && !memcmp(at[24] + 37, place_code2, sizeof place_code2)
            && at[24] + 18 + (int32_t)u32(at[24] + 14) == at[20]) g->show_place = (ShowPlace)(uintptr_t)at[24];
    }
    g->sessions = object_at(at[0]); g->roles = ptr(at[1]);     g->text = object_at(at[2]);
    g->setup = object_at(at[3]);    g->online = object_at(at[4]);
    g->messages = object_at(at[5]); g->scripts = object_at(at[6]);
    g->assets = ptr(at[7]);         g->quests = object_at(at[8]);
    g->popups = object_at(at[15]);  g->labels = object_at(at[16]);
    g->notices = object_at(at[20]); g->player = object_at(at[21]); g->routes = object_at(at[22]);
    return 1;
}
/* Everything below happens only in the thread that currently runs the game's scripts. */
static int script_thread(const Game* g) { return g->roles && u64(g->roles + 0x40) == GetCurrentThreadId(); }
static int ready(const uint8_t* session) {   /* the same two states as in the game's own loop */
    const uint32_t state = session ? u32(session + 0x20) : 0;
    return state == 4 || state == 5;
}
static int read_objects(int sessions_only) {
    const uint8_t *manager, *shown;
    Game g;
    Filter f = {0};
    Lists l = {0};
    unsigned steps = 0;
    int found = 0;
    object_count = 0;
    if (!sessions_only) {
        if (input_size < sizeof f) return BAD_CALL;
        memcpy(&f, input, sizeof f);
        if ((uint64_t)f.guids + f.owners + f.properties != (input_size - sizeof f) / 4 || input_size % 4) return BAD_CALL;
        l.guids = (uint32_t*)(input + sizeof f);
        l.owners = l.guids + f.guids;
        l.properties = l.owners + f.owners;
        qsort(l.guids, f.guids, 4, by_value);
        qsort(l.owners, f.owners, 4, by_value);
    }
    __try {
        if (!find_game(&g)) return BAD_CALL;
        if (!script_thread(&g)) return WRONG_THREAD;
        if (!(manager = g.sessions)) return NOT_LOADED;
        shown = ptr(manager + 0x248);
        l.asset_class = g.types[ASSET];
        for (int k = 0; k < SLOTS; ++k) {
            const uint8_t* const session = ptr(manager + 0x48 + k * 8);
            int status;
            if (!ready(session)) continue;
            if (sessions_only) {
                int64_t v[2];
                v[0] = u16(session + 0xC) | (session == shown ? INT64_C(1) << 32 : 0);
                v[1] = u32(session + 8);
                if (!set_output_more(v, sizeof v)) return NO_MEMORY;
                found = 1;
                continue;
            }
            if (f.session == 0 ? session != shown : f.session > 0 && f.session != u32(session + 8)) continue;
            found = 1;
            if ((status = read_session(session, &f, &l, &steps)) != OK) { object_count = 0; return status; }
        }
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER
                                                                 : EXCEPTION_CONTINUE_SEARCH) {
        object_count = 0;
        return INCONSISTENT;
    }
    if (!found) return NOT_LOADED;
    if (object_count) {
        size_t n = 1;
        qsort(objects, object_count, sizeof *objects, by_place);
        for (size_t k = 1; k < object_count; ++k)
            if (objects[k].oid != objects[n - 1].oid || objects[k].session_id != objects[n - 1].session_id)
                objects[n++] = objects[k];
        object_count = n;
    }
    return OK;
}

/* ---------- looking up single things ----------
   Layouts: Native/Documentation/reverse-engineering/lookup-foundations.md. Only reads, answers are
   lists of 64 bit integers. Every object is recognized by its class table before it is read. */
enum { MAX_LIST = 100000 };
static const uint8_t* const NO_LIST = (const uint8_t*)1;
/* begin and end of an std::vector, checked. Returns the number of entries or -1. */
static int64_t entries(const uint8_t* vector, size_t stride, const uint8_t** first) {
    const uint8_t *a = ptr(vector), *b = ptr(vector + 8);
    *first = a;
    return b < a || (size_t)(b - a) % stride || (size_t)(b - a) / stride > MAX_LIST ? -1 : (int64_t)((size_t)(b - a) / stride);
}
static int add_numbers(const int64_t* v, int n) { return set_output_more(v, (size_t)n * 8); }
/* assets by GUID at 0x70, groups by their number at 0x80. Both std::map, keys are signed */
static const uint8_t* find_in(const uint8_t* map, int32_t guid) {
    const uint8_t* const head = ptr(map);
    const uint8_t* node = head ? ptr(head + 8) : 0;
    for (int k = 0; node && !node[0x19] && k < 64; ++k) {
        const int32_t key = (int32_t)u32(node + 0x20);
        if (key == guid) return ptr(node + 0x28);
        node = ptr(node + (key < guid ? 0x10 : 0));
    }
    return 0;
}
static const uint8_t* find_asset(const Game* g, int32_t guid) { return find_in(g->assets + 0x70, guid); }
/* Settings of one property, NO_LIST if the asset does not have it. With id < 0 all ids go to the output. */
static const uint8_t* property(const uint8_t* asset, int id) {
    if (!asset[0x30]) {
        const uint32_t n = u32(asset + 0x28);
        if (n > 3) return 0;
        for (uint32_t k = 0; k < n; ++k) {
            const int64_t v = u16(asset + 8 + k * 2);
            if (id < 0) { if (!add_numbers(&v, 1)) return 0; }
            else if (v == id) return ptr(asset + 0x10 + k * 8);
        }
    } else {
        const uint8_t* e;
        const int64_t n = entries(asset + 8, 16, &e);
        if (n < 0) return 0;
        for (int64_t k = 0; k < n; ++k, e += 16) {
            const int64_t v = u16(e);
            if (id < 0) { if (!add_numbers(&v, 1)) return 0; }
            else if (v == id) return ptr(e + 8);
        }
    }
    return NO_LIST;
}
static int has_any(const uint8_t* asset, const uint32_t* list, uint32_t n) {   /* -1: unexpected data */
    for (uint32_t k = 0; k < n; ++k) {
        const uint8_t* const found = property(asset, (int)list[k]);
        if (!found) return -1;
        if (found != NO_LIST) return 1;
    }
    return 0;
}
static int is_asset(const Game* g, const uint8_t* asset, int32_t guid) {
    const uint8_t* standard;
    if (ptr(asset) != g->types[ASSET]) return 0;
    standard = property(asset, 3);
    return standard && standard != NO_LIST && u32(standard + 0x10) == (uint32_t)guid;
}
/* A pool can name a whole group of assets.xml. The game keeps for every group all assets in it and in the groups inside it.
   Like the game, a quest pool takes only quests and quest lines from it, a text pool takes everything. */
enum { IS_QUEST = 0x2B4, IS_QUEST_LINE = 0x2B6, QUEST_POOL = 0x2B9, TEXT_POOL = 5, AUDIO_TEXT_POOL = 0 };
static int add_group(const Game* g, int32_t id, int64_t weight, int quests) {
    const uint8_t *const group = find_in(g->assets + 0x80, id), *e;
    int64_t n;
    if (!group) return OK;                 /* the original game has pools with groups that do not exist */
    if (ptr(group) != g->types[GROUP] || (n = entries(group + 8, 8, &e)) < 0) return INCONSISTENT;
    for (; n > 0; --n, e += 8) {
        static const uint32_t accepted[] = { IS_QUEST, IS_QUEST_LINE };
        const uint8_t *const asset = ptr(e), *standard;
        int64_t v[3];
        if (!asset) continue;
        if (ptr(asset) != g->types[ASSET] || !(standard = property(asset, 3))) return INCONSISTENT;
        if (standard == NO_LIST) continue;
        if (quests) {
            const int fits = has_any(asset, accepted, 2);
            if (fits < 0) return INCONSISTENT;
            if (!fits) continue;
        }
        v[0] = u32(standard + 0x10); v[1] = weight; v[2] = id;
        if (v[0] && !add_numbers(v, 3)) return NO_MEMORY;
    }
    return OK;
}
/* -> GUID, weight (-1 if the pool has none) and group (0 if the pool names the asset itself). First number: 0 if it is no pool. */
static int look_pool(const Game* g, int32_t guid) {
    enum { SINGLE, ALL, ONLY_QUESTS };
    static const struct { uint16_t id; uint8_t at, stride, guid; int8_t weight; uint8_t group; } kinds[] = {
        { 0x13A, 0x10, 8, 4, 0, SINGLE }, { 0x2BD, 0x10, 0x18, 0, -1, SINGLE }, { 0x2BB, 0x10, 0xC, 0, -1, SINGLE },
        { 0x202, 0x10, 8, 0, -1, SINGLE }, { 0x2A8, 0x10, 4, 0, -1, SINGLE }, { 0x2BA, 0x10, 4, 0, -1, SINGLE }, { 0x2E6, 0x10, 4, 0, -1, SINGLE },
        { IS_QUEST_LINE, 0x10, 4, 0, -1, SINGLE },
        { QUEST_POOL, 0x18, 8, 0, 4, SINGLE }, { QUEST_POOL, 0x30, 8, 0, 4, ONLY_QUESTS }, { QUEST_POOL, 0x48, 0xC, 0, 8, SINGLE },
        { TEXT_POOL, 0x10, 8, 0, 4, SINGLE }, { TEXT_POOL, 0x28, 8, 0, 4, ALL }, { TEXT_POOL, 0x40, 8, 0, 4, SINGLE },
        { AUDIO_TEXT_POOL, 0x10, 4, 0, -1, SINGLE }, { AUDIO_TEXT_POOL, 0x28, 4, 0, -1, ALL }, { AUDIO_TEXT_POOL, 0x40, 8, 0, 4, SINGLE } };
    const uint8_t* const asset = find_asset(g, guid);
    int64_t v[3] = {0};
    int found = -1;
    if (!asset) return FAILED;
    if (!is_asset(g, asset, guid)) return INCONSISTENT;
    for (size_t k = 0; k < sizeof kinds / sizeof *kinds; ++k) {
        const uint8_t *settings, *e;
        int64_t n = 8;
        /* one property per pool, only text pools have two */
        if (found >= 0 && kinds[k].id != found && !(found == TEXT_POOL && kinds[k].id == AUDIO_TEXT_POOL)) continue;
        if (!(settings = property(asset, kinds[k].id))) return INCONSISTENT;
        if (settings == NO_LIST) continue;
        if (found < 0) {
            v[0] = 1;
            if (!add_numbers(v, 1)) return NO_MEMORY;
            found = kinds[k].id;
        }
        if (kinds[k].id == 0x2BA) e = settings + 0x10;   /* one GUID for each region */
        else if ((n = entries(settings + kinds[k].at, kinds[k].stride, &e)) < 0) return INCONSISTENT;
        for (; n > 0; --n, e += kinds[k].stride) {
            v[0] = u32(e + kinds[k].guid);
            v[1] = kinds[k].weight < 0 ? -1 : (int32_t)u32(e + kinds[k].weight);
            v[2] = 0;
            if (!v[0]) continue;
            if (kinds[k].group != SINGLE) {
                const int status = add_group(g, (int32_t)v[0], v[1], kinds[k].group == ONLY_QUESTS);
                if (status != OK) return status;
            } else if (!add_numbers(v, 3)) return NO_MEMORY;
        }
    }
    v[0] = 0;
    return found >= 0 || add_numbers(v, 1) ? OK : NO_MEMORY;
}
static int look_asset(const Game* g, int32_t guid, int names) {
    const uint8_t* asset = find_asset(g, guid);
    if (!asset) return FAILED;
    if (!is_asset(g, asset, guid)) return INCONSISTENT;
    if (!names) return property(asset, -1) ? OK : INCONSISTENT;
    for (int k = 0; asset && k < 32; ++k, asset = ptr(asset + 0x40))   /* base assets, then the template */
        if (ptr(asset) == g->types[TEMPLATE]) {
            const uint64_t size = u64(asset + 0x58), room = u64(asset + 0x60);
            if (size > 200 || room < size) return INCONSISTENT;
            return set_output((const char*)(room >= 16 ? ptr(asset + 0x48) : asset + 0x48), (size_t)size) ? OK : NO_MEMORY;
        }
    return INCONSISTENT;
}
/* status: OK, FAILED (no such object) or why that cannot be said. "Locked" must not pass for "does not exist":
   a change of owner would then be left out on this computer only. */
static const uint8_t* find_object(const Game* g, uint64_t oid, int* status) {
    const uint16_t id = (uint16_t)(oid >> 32);
    unsigned steps = 0;
    *status = OK;
    for (int k = 0; k < SLOTS; ++k) {
        const uint8_t *const session = ptr(g->sessions + 0x48 + k * 8), *manager, *e, *lists;
        int64_t n;
        if (!ready(session) || u16(session + 0xC) != (id & 0x3F) || !(manager = ptr(session + 0x208))) continue;
        for (n = entries(manager + 0x58, 16, &e); n > 0; --n, e += 16) {
            if (u16(e) != id || !ptr(e + 8) || !(lists = ptr(ptr(e + 8) + 0xE8))) continue;
            for (int b = 0; b < BUCKETS * 2; ++b) {
                const uint8_t *const bucket = lists + 0x40 + b / 2 * 0xB8, *const end = ptr(bucket + (b % 2 ? 0x60 : 0x20)), *node;
                if (bucket[0xB0]) { *status = BLOCKED; return 0; }
                for (node = ptr(end); node != end; node = ptr(node)) {
                    if (++steps > MAX_NODES) { *status = INCONSISTENT; return 0; }
                    if (u64(node + 0x10) == oid) {
                        node = ptr(node + 0x18);
                        if (!node || u64(node + 0x28) != oid) { *status = FAILED; return 0; }
                        return node;
                    }
                }
            }
        }
    }
    *status = FAILED;
    return 0;
}
/* The part of an object that belongs to a property, 0 if it has none. status: OK or INCONSISTENT */
static const uint8_t* component_of(const Game* g, const uint8_t* object, uint16_t id, int* status) {
    const uint8_t *const asset = ptr(object + 0x18), *kinds, *e, *ids, *component;
    int64_t n, total;
    *status = INCONSISTENT;
    if (!asset || ptr(asset) != g->types[ASSET] || !(kinds = ptr(asset + 0x38)) || (n = entries(kinds, 8, &e)) < 0
        || (total = entries(kinds + 0x20, 2, &ids)) < 0) return 0;
    for (; n > 0; --n, e += 8) {
        const uint32_t index = u32(e + 4);
        if (u16(e) != id) continue;
        if (index >= total) return 0;
        component = ptr(ptr(object + 0x10) + index * 8);
        if (component && ptr(component + 8) != object) return 0;
        *status = OK;
        return component;
    }
    *status = OK;
    return 0;
}
/* Trade routes do not keep the OID of a ship, which changes with the session, but a number that stays. 0 if it has none */
enum { LASTING = 0x154 };
static uint64_t ship_number(const Game* g, const uint8_t* object, int* status) {
    const uint8_t* const component = component_of(g, object, LASTING, status);
    return component ? u64(component + 0x10) : 0;
}
/* Both numbers of everything that stands on no island. A ship on its way between two sessions is missing. */
typedef struct Unit { uint64_t number, oid; } Unit;
static Unit* units;
static int unit_count, unit_room;
static int look_units(const Game* g) {
    unsigned steps = 0;
    unit_count = 0;
    for (int k = 0; k < SLOTS; ++k) {
        const uint8_t *const session = ptr(g->sessions + 0x48 + k * 8), *manager, *e, *lists;
        int64_t n;
        if (!ready(session) || !(manager = ptr(session + 0x208))) continue;
        for (n = entries(manager + 0x58, 16, &e); n > 0; --n, e += 16) {
            if (u16(e) != u16(session + 0xC) || !ptr(e + 8) || !(lists = ptr(ptr(e + 8) + 0xE8))) continue;
            for (int b = 0; b < BUCKETS * 2; ++b) {
                const uint8_t *const bucket = lists + 0x40 + b / 2 * 0xB8, *const end = ptr(bucket + (b % 2 ? 0x60 : 0x20)), *node;
                if (bucket[0xB0]) return BLOCKED;
                for (node = ptr(end); node != end; node = ptr(node)) {
                    const uint8_t* const object = ptr(node + 0x18);
                    uint64_t number;
                    int status;
                    if (++steps > MAX_NODES) return INCONSISTENT;
                    if (!object) continue;
                    number = ship_number(g, object, &status);
                    if (status != OK) return status;
                    if (!number) continue;
                    if (unit_count == unit_room) {
                        const int room = unit_room ? unit_room * 2 : 1024;
                        Unit* const grown = (Unit*)realloc(units, (size_t)room * sizeof *units);
                        if (!grown) return NO_MEMORY;
                        units = grown; unit_room = room;
                    }
                    units[unit_count].number = number;
                    units[unit_count++].oid = u64(object + 0x28);
                }
            }
        }
    }
    return OK;
}
static const Unit* unit_of(uint64_t number) {
    for (int k = 0; k < unit_count; ++k) if (units[k].number == number) return &units[k];
    return 0;
}
/* buffs: GUIDs of all buffs acting on the object. Otherwise the ids of its properties. */
static int look_object(const Game* g, uint64_t oid, int buffs) {
    int status;
    const uint8_t *const object = find_object(g, oid, &status), *asset, *e, *component;
    int64_t n;
    if (!object) return status;
    if (!(asset = ptr(object + 0x18)) || ptr(asset) != g->types[ASSET]) return INCONSISTENT;
    if (!buffs) return property(asset, -1) ? OK : INCONSISTENT;
    component = component_of(g, object, 0x34E, &status);
    if (!component) return status;
    if (ptr(component) != g->types[BUFFS] || (n = entries(component + 0x28, 4, &e)) < 0) return INCONSISTENT;
    for (; n > 0; --n, e += 4) {
        const int64_t v = u32(e);
        if (!add_numbers(&v, 1)) return NO_MEMORY;
    }
    return OK;
}
static int look_quests(const Game* g) {
    const uint8_t* e;
    int64_t n;
    if (!g->quests) return NOT_LOADED;
    if (ptr(g->quests) != g->types[QUESTS] || (n = entries(g->quests + 0x120, 8, &e)) < 0) return INCONSISTENT;
    for (; n > 0; --n, e += 8) {
        const uint8_t *const quest = ptr(e), *info, *settings;
        int64_t v[9] = {0};
        if (!quest) continue;
        info = ptr(quest + 0x1E8);
        settings = info ? ptr(info + 8) : 0;
        v[0] = u32(quest + 0x238);           v[1] = info ? u32(info) : 0;
        v[2] = u16(quest + 0x1F0);           v[3] = u16(quest + 0x1F2);
        v[4] = settings ? u32(settings + 0x148) : 0;
        v[5] = u32(quest + 0x23C);
        v[6] = (int64_t)u64(quest + 0x200);  v[7] = (int64_t)u64(quest + 0x1F8);
        v[8] = (int64_t)u64(quest + 0x208);
        if (!add_numbers(v, 9)) return NO_MEMORY;
    }
    return OK;
}
static int look_areas(const Game* g) {
    int found = 0;
    for (int k = 0; k < SLOTS; ++k) {
        const uint8_t *const session = ptr(g->sessions + 0x48 + k * 8), *manager, *head, *node;
        int n = 0;
        if (!ready(session) || !(manager = ptr(session + 0x208)) || !(head = ptr(manager + 0x128))) continue;
        found = 1;
        for (node = ptr(head); node != head; node = ptr(node)) {
            const uint8_t* const area = node + 0x18;
            int64_t v[6];
            if (++n > MAX_AREAS || ptr(area) != g->types[AREA] || u16(area + 0x4A) != u16(node + 0x10)) return INCONSISTENT;
            v[0] = u16(node + 0x10);       v[1] = (int16_t)u16(area + 0x4E);
            v[2] = (int64_t)u64(area + 0x58);
            v[3] = area[0x50] != 0;        v[4] = u16(session + 0xC);
            v[5] = u32(session + 8);
            if (!add_numbers(v, 6)) return NO_MEMORY;
        }
    }
    return found ? OK : NOT_LOADED;
}
/* Map file and label of the island an area belongs to, separated by a zero byte.
   Layout: Native/Documentation/reverse-engineering/island-identity-20261224.md */
static int look_island(const Game* g, uint16_t area) {
    for (int k = 0; k < SLOTS; ++k) {
        const uint8_t *const session = ptr(g->sessions + 0x48 + k * 8), *islands, *end, *node, *place, *label;
        int n = 0;
        if (!ready(session) || u16(session + 0xC) != (area & 0x3F)) continue;
        if (!(islands = ptr(session + 0x258)) || !(end = ptr(islands + 0x40))) return INCONSISTENT;
        for (node = ptr(end); node != end; node = ptr(node)) {
            char path[1024];
            uint64_t size;
            int bytes = 0;
            if (++n > 128) return INCONSISTENT;
            if (u16(node + 0x10) != (area >> 6 & 0x7F)) continue;
            if (!ptr(node + 0x18) || !(place = ptr(ptr(node + 0x18) + 8))) return INCONSISTENT;
            size = u64(place + 0x18 + 0x10);
            if (size > 260) return INCONSISTENT;
            if (size) bytes = WideCharToMultiByte(CP_UTF8, 0, (const wchar_t*)(u64(place + 0x18 + 0x18) >= 8 ? ptr(place + 0x18) : place + 0x18),
                                                  (int)size, path, sizeof path - 1, 0, 0);
            path[bytes] = 0;
            label = u64(place + 0x68 + 0x18) >= 16 ? ptr(place + 0x68) : place + 0x68;
            size = u64(place + 0x68 + 0x10);
            if (size > 260) return INCONSISTENT;
            return set_output(path, (size_t)bytes + 1) && set_output_more(label, (size_t)size) ? OK : NO_MEMORY;
        }
        return FAILED;
    }
    return NOT_LOADED;
}
/* The state of an object, 4 once it is completely set up. Before that, the game's functions for buffs send a
   message instead of changing the object (Ubisoft DD3A6F, Steam DD740F). */
static int look_state(const Game* g, uint64_t oid) {
    int status;
    const uint8_t* const object = find_object(g, oid, &status);
    int64_t v;
    if (!object) return status;
    v = object[0x54];
    return add_numbers(&v, 1) ? OK : NO_MEMORY;
}
/* What the mouse points at in the session shown on this computer: session id, session GUID, area or 0, OID or 0,
   x, y, z as bits. Layout: Native/Documentation/reverse-engineering/notification-cursor-traderoute-20261229.md */
static int look_mouse(const Game* g) {
    const uint8_t *const session = ptr(g->sessions + 0x248), *cursor, *manager, *selection, *cells;
    int64_t v[7] = {0};
    float x, z;
    if (!ready(session)) return NOT_LOADED;
    cursor = ptr(session + 0x430);
    manager = ptr(session + 0x208);
    selection = ptr(session + 0x3B0);
    if (!cursor || !manager || !selection) return NOT_LOADED;
    v[0] = u16(session + 0xC);
    v[1] = u32(session + 8);
    memcpy(&x, cursor + 0x40, 4);
    memcpy(&z, cursor + 0x48, 4);
    /* like the game's own lookup, but without its fallback to the area used last */
    if (x >= 0 && z >= 0 && x < (float)(int32_t)u32(manager + 0xF8) && z < (float)(int32_t)u32(manager + 0x100)
        && (cells = ptr(manager + 0x108)) != 0) {
        const int i = (int)x, j = (int)z;
        const uint8_t *const cell = cells + ((int64_t)(j / 16) * (int32_t)u32(manager + 0xFC) + i / 16) * 16, *const fine = ptr(cell + 8);
        const uint16_t area = u16(fine ? fine + (j % 16 * 16 + i % 16) * 2 : cell);
        if ((area & 0x3F) && area >= 0x2000) v[2] = area;
    }
    v[3] = (int64_t)u64(selection + (selection[0x2C0] ? 0x2B8 : 0x110));
    v[4] = u32(cursor + 0x40); v[5] = u32(cursor + 0x44); v[6] = u32(cursor + 0x48);
    return add_numbers(v, 7) ? OK : NO_MEMORY;
}
/* All trade routes. Per route 8 numbers, the ships, the stations with 5 numbers and 4 per good, then the name in UTF-8 */
static int look_routes(const Game* g) {
    const uint8_t *head, *node;
    int n = 0, status;
    if (!g->routes || !g->sessions) return NOT_LOADED;
    if (!(head = ptr(g->routes + 0x88))) return INCONSISTENT;
    if ((status = look_units(g)) != OK) return status;
    for (node = ptr(head); node != head; node = ptr(node)) {
        const uint8_t *const route = ptr(node + 0x18), *stations, *ships, *name;
        const int64_t none = 0;
        char text[1024];
        int64_t v[8], count, ship_count;
        uint64_t size;
        int bytes = 0;
        if (++n > MAX_LIST) return INCONSISTENT;
        if (!route) continue;
        if (ptr(route) != g->types[ROUTE] || u32(route + 0xC) != u32(node + 0x10)
            || (count = entries(route + 0x38, 8, &stations)) < 0 || (ship_count = entries(route + 0x50, 8, &ships)) < 0) return INCONSISTENT;
        size = u64(route + 0x18 + 0x10);
        name = u64(route + 0x18 + 0x18) >= 8 ? ptr(route + 0x18) : route + 0x18;
        if (size > sizeof text / 3) return INCONSISTENT;
        if (size) bytes = WideCharToMultiByte(CP_UTF8, 0, (const wchar_t*)name, (int)size, text, sizeof text, 0, 0);
        v[0] = u32(route + 0xC);  v[1] = (int32_t)u32(route + 0x10);
        v[2] = u16(route + 0x82); v[3] = u16(route + 8);
        v[4] = u32(route + 0x1598) & 0xFFFF;
        v[5] = 0;                 v[6] = count;
        for (int64_t k = 0; k < ship_count; ++k) if (unit_of(u64(ships + k * 8))) ++v[5];
        v[7] = bytes;
        if (!add_numbers(v, 8)) return NO_MEMORY;
        for (int64_t k = 0; k < ship_count; ++k) {
            const Unit* const unit = unit_of(u64(ships + k * 8));
            if (unit && !add_numbers((const int64_t*)&unit->oid, 1)) return NO_MEMORY;
        }
        for (int64_t k = 0; k < count; ++k) {
            const uint8_t *const station = ptr(stations + k * 8), *goods;
            int64_t s[5], good_count;
            if (!station || (good_count = entries(station + 0x18, 8, &goods)) < 0) return INCONSISTENT;
            s[0] = u32(station + 0xC); s[1] = u16(station + 0x10);
            s[2] = (station[0x4A] != 0) | (station[0x4B] != 0) << 1 | (station[0x49] != 0) << 2;
            s[3] = station[0x64] != 0; s[4] = good_count;
            if (!add_numbers(s, 5)) return NO_MEMORY;
            for (int64_t m = 0; m < good_count; ++m) {
                const uint8_t* const good = ptr(goods + m * 8);
                int64_t w[4];
                if (!good) return INCONSISTENT;
                w[0] = u32(good + 0x10); w[1] = (int32_t)u32(good + 0x18);
                w[2] = good[0x14] != 0;  w[3] = (int32_t)u32(good + 0x1C);
                if (!add_numbers(w, 4)) return NO_MEMORY;
            }
        }
        if (!set_output_more(text, (size_t)bytes) || !set_output_more(&none, (size_t)(-bytes & 7))) return NO_MEMORY;
    }
    return OK;
}
enum { LOOK_POOL = 1, LOOK_TEMPLATE, LOOK_ASSET, LOOK_PROPERTIES, LOOK_BUFFS, LOOK_QUESTS, LOOK_AREAS, LOOK_ISLAND,
       LOOK_MOUSE, LOOK_ROUTES, LOOK_STATE };
static int look(int64_t kind, int64_t value) {
    Game g;
    if (!find_game(&g)) return BAD_CALL;
    output_size = 0;
    __try {
        if (!script_thread(&g)) return WRONG_THREAD;
        if (kind >= LOOK_POOL && kind <= LOOK_ASSET) {
            if (!g.assets) return NOT_LOADED;
            if (ptr(g.assets) != g.types[ASSETS]) return INCONSISTENT;
            return kind == LOOK_POOL ? look_pool(&g, (int32_t)value) : look_asset(&g, (int32_t)value, kind == LOOK_TEMPLATE);
        }
        if (!g.sessions) return NOT_LOADED;
        switch (kind) {
        case LOOK_PROPERTIES: case LOOK_BUFFS: return look_object(&g, (uint64_t)value, kind == LOOK_BUFFS);
        case LOOK_QUESTS: return look_quests(&g);
        case LOOK_AREAS: return look_areas(&g);
        case LOOK_ISLAND: return look_island(&g, (uint16_t)value);
        case LOOK_MOUSE: return look_mouse(&g);
        case LOOK_ROUTES: return look_routes(&g);
        case LOOK_STATE: return look_state(&g, (uint64_t)value);
        default: return BAD_CALL;
        }
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER
                                                                 : EXCEPTION_CONTINUE_SEARCH) {
        return INCONSISTENT;
    }
}

/* ---------- text expressions ----------
   Calls the evaluator behind setDebugTextSource and returns its answer instead of throwing it away. */
enum { CPP_EXCEPTION = 0xE06D7363, MAX_EXPRESSION = 4096, RESOLVED_LEAF = 4 };
static int eval_text(int64_t* kind, int64_t* index) {
    static wchar_t wide[MAX_EXPRESSION + 8];
    Game g;
    Wide in = {0};
    Result r = {0};
    int n, status = OK;
    if (!find_game(&g) || !g.eval) return BAD_CALL;
    if (!input_size || input_size > MAX_EXPRESSION || memchr(input, 0, input_size)) return BAD_CALL;
    if (!script_thread(&g)) return WRONG_THREAD;
    if (!g.text) return NOT_LOADED;
    n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, input, (int)input_size, wide, MAX_EXPRESSION);
    if (n <= 0) return BAD_CALL;
    wide[n] = 0;
    in.data = wide;
    in.size = (uint64_t)n;
    in.room = MAX_EXPRESSION;     /* 8 or more: data is a pointer */
    __try { g.eval(0, &r, &in); }
    __except (GetExceptionCode() == CPP_EXCEPTION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return FAILED;            /* the game's own error, r was never handed over */
    }
    *kind = r.status;
    *index = r.index;
    if (r.status == RESOLVED_LEAF && r.text) {
        const uint8_t* const t = r.text->string;
        const uint64_t size = u64(t + 0x10);
        const wchar_t* const data = (const wchar_t*)(u64(t + 0x18) >= 8 ? ptr(t) : t);
        if (size > MAX_INPUT) status = INCONSISTENT;
        else if (size) {
            const int bytes = WideCharToMultiByte(CP_UTF8, 0, data, (int)size, 0, 0, 0, 0);
            char* grown = (char*)realloc(output, (size_t)bytes + 1);
            if (!grown) status = NO_MEMORY;
            else {
                output = grown;
                WideCharToMultiByte(CP_UTF8, 0, data, (int)size, output, bytes, 0, 0);
                output_size = (size_t)bytes;
            }
        }
    }
    if (r.control) {              /* std::shared_ptr */
        typedef void (__fastcall* Method)(void*);
        Method* const table = *(Method**)r.control;
        if (!InterlockedDecrement((volatile LONG*)(r.control + 8))) {
            table[0](r.control);
            if (!InterlockedDecrement((volatile LONG*)(r.control + 0xC))) table[1](r.control);
        }
    }
    return status;
}

/* ---------- windows and labels, only on this computer ----------
   The game has a fixed number of window types. The mod's assets.xml gives its unused type 2 (NotImplemented)
   our own label GUIDs and three buttons, more are not shown. */
enum { POPUP_ASSET = 500115, POPUP_PROPERTY = 625, POPUP_TYPE = 2, POPUP_ENTRY = 0x28, POPUP_BUTTON = 0x28, STACKED = 0x88,
       LABEL_HEADER = 1500009980, LABEL_TEXT, LABEL_BUTTON, MAX_BUTTONS = 3, LABEL_ROOM = 4096 };
/* How many windows are open or waiting, and whether ours is among them */
static int popup_state(const Game* g, int64_t* all, int64_t* ours) {
    const uint8_t *vector, *e;
    *all = *ours = 0;
    if (!script_thread(g)) return WRONG_THREAD;
    if (!g->popups || !(vector = ptr(g->popups + 0x38))) return NOT_LOADED;
    if ((*all = entries(vector, STACKED, &e)) < 0) return INCONSISTENT;
    for (int64_t k = 0; k < *all; ++k, e += STACKED) if (u16(e + 0x28) == POPUP_TYPE) *ours = 1;
    return OK;
}
static int open_popup(int64_t buttons) {
    const uint8_t none[0x40] = {0};         /* an empty std::function */
    const uint8_t *asset, *settings;
    uint8_t* entry;
    int64_t before, after, ours;
    uint64_t end;
    Game g;
    int status;
    if (buttons < 1 || buttons > MAX_BUTTONS || !find_game(&g) || !g.popup) return BAD_CALL;
    if ((status = popup_state(&g, &before, &ours)) != OK) return status;
    if (ours) return FAILED;
    if (!g.assets) return NOT_LOADED;
    asset = find_asset(&g, POPUP_ASSET);
    settings = asset && is_asset(&g, asset, POPUP_ASSET) ? property(asset, POPUP_PROPERTY) : 0;
    if (!settings || settings == NO_LIST) return INCONSISTENT;
    entry = (uint8_t*)settings + 0x10 + POPUP_TYPE * POPUP_ENTRY;   /* label, label, buttons (vector), flags */
    end = u64(entry + 0x10);
    if (u32(entry) != LABEL_HEADER || u32(entry + 4) != LABEL_TEXT
        || end - u64(entry + 8) != MAX_BUTTONS * POPUP_BUTTON) return NO_SETUP;
    *(uint64_t*)(entry + 0x10) = u64(entry + 8) + (uint64_t)buttons * POPUP_BUTTON;   /* the game copies this many */
    __try { g.popup(g.popups, POPUP_TYPE, none); }
    __finally { *(uint64_t*)(entry + 0x10) = end; }
    if ((status = popup_state(&g, &after, &ours)) != OK) return status;
    return ours ? OK : FAILED;              /* the game refuses windows at some moments */
}
/* The text of a GUID in the game's current language. write: replaces it with the input */
static int label(int64_t guid, int write) {
    static wchar_t wide[LABEL_ROOM + 1];
    uint8_t* s;
    wchar_t* data;
    int n = 0;
    Game g;
    if (guid <= 0 || guid > INT32_MAX || !find_game(&g) || !g.label || !g.append) return BAD_CALL;
    if (!script_thread(&g)) return WRONG_THREAD;
    if (!g.labels) return NOT_LOADED;
    if (write && input_size && (memchr(input, 0, input_size) || input_size > LABEL_ROOM * 3
        || (n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, input, (int)input_size, wide, LABEL_ROOM)) <= 0)) return BAD_CALL;
    if (!(s = g.label(g.labels + 0x30, (uint32_t)guid, 0))) return FAILED;
    if (write) {
        /* Full room once, later changes stay in the same memory. So nobody can hold a pointer to freed text. */
        if (u64(s + 0x18) < LABEL_ROOM) {
            static wchar_t blanks[LABEL_ROOM];
            for (int k = 0; k < LABEL_ROOM; ++k) blanks[k] = L' ';
            g.append(s, blanks, LABEL_ROOM);
            if (u64(s + 0x18) < LABEL_ROOM) return INCONSISTENT;
        }
        data = (wchar_t*)(uintptr_t)u64(s);
        wide[n] = 0;
        memcpy(data, wide, ((size_t)n + 1) * 2);
        *(uint64_t*)(s + 0x10) = (uint64_t)n;
        return OK;
    }
    {
        const uint64_t size = u64(s + 0x10);
        char* grown;
        int bytes;
        data = (wchar_t*)(u64(s + 0x18) >= 8 ? (uint8_t*)(uintptr_t)u64(s) : s);
        if (size > MAX_INPUT) return INCONSISTENT;
        if (!size) return OK;
        bytes = WideCharToMultiByte(CP_UTF8, 0, data, (int)size, 0, 0, 0, 0);
        if (!(grown = (char*)realloc(output, (size_t)bytes + 1))) return NO_MEMORY;
        output = grown;
        WideCharToMultiByte(CP_UTF8, 0, data, (int)size, output, bytes, 0, 0);
        output_size = (size_t)bytes;
    }
    return OK;
}

/* ---------- multiplayer ---------- */
enum { MAX_PEERS = 16, ROW = 0xB0, MAX_MESSAGE = 3800 };
typedef struct Peer { int64_t number, participant, host; } Peer;
/* Own number first, then whether this is a multiplayer match, then all connected peers. */
static int read_peers(int64_t* own, int64_t* multiplayer, Peer* peers, int* count) {
    Game g;
    int16_t self;
    unsigned seen = 0;
    *count = 0;
    if (!find_game(&g)) return BAD_CALL;
    __try {
        const uint8_t *list, *row, *end, *map;
        uint16_t mapped;
        if (!script_thread(&g)) return WRONG_THREAD;
        if (!g.setup || !g.sessions || !g.sessions[0x250]) return NOT_LOADED;
        self = (int16_t)u16(g.setup + 0x200);
        if (self < 0 || self >= MAX_PEERS) return NOT_LOADED;
        *own = self;
        *multiplayer = g.setup[0x62] != 0;
        mapped = u16(g.setup + 0xE8);
        map = mapped <= 16 ? g.setup + 0xC8 : ptr(g.setup + 0xC8);
        if (!*multiplayer) {
            peers[0].number = self; peers[0].host = 1;
            peers[0].participant = u16(map + self * 2);
            *count = 1;
            return OK;
        }
        if (!g.online || !(list = ptr(g.online + 0x198))) return NOT_LOADED;
        row = ptr(list);
        end = ptr(list + 8);
        if (end < row || (end - row) % ROW || (end - row) / ROW > MAX_PEERS) return INCONSISTENT;
        for (; row != end; row += ROW) {
            const uint16_t number = u16(row);
            if (!row[0xA8] || row[0xAC]) continue;       /* empty, or has left */
            if (number >= MAX_PEERS || number >= mapped || seen & 1u << number) return INCONSISTENT;
            seen |= 1u << number;
            peers[*count].number = number;
            peers[*count].participant = u16(map + number * 2);
            peers[(*count)++].host = row[0xAA] != 0;
        }
        return seen & 1u << self ? OK : NOT_LOADED;      /* not connected oneself: the number means nothing */
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER
                                                                 : EXCEPTION_CONTINUE_SEARCH) {
        return INCONSISTENT;
    }
}
/* Puts one message into the game's own list of commands, which every computer executes in the same
   order and tick. The game then calls ext.mp.receive on each of them. The text around the data is
   fixed here and the data cannot leave its quotes, so other computers never run foreign code.
   Computers without this extension evaluate nothing. */
static int send_message(void) {
    static const char head[] = "g_LuaExt_Serp and g_LuaExt_Serp.mp and g_LuaExt_Serp.mp.receive('", tail[] = "')";
    static uint8_t frame[32 + sizeof head + MAX_MESSAGE + sizeof tail];
    Peer peers[MAX_PEERS];
    Game g;
    int64_t own, multiplayer;
    int count, status;
    const uint32_t text = (uint32_t)(sizeof head - 1 + input_size + sizeof tail - 1);
    uint8_t *list, *p = frame;
    if (!input_size || input_size > MAX_MESSAGE) return BAD_CALL;
    for (size_t k = 0; k < input_size; ++k) {
        const char c = input[k];
        if (!(c >= '0' && c <= '9') && !(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z') && !memchr("%_.;-", c, 5))
            return BAD_CALL;
    }
    if ((status = read_peers(&own, &multiplayer, peers, &count)) != OK) return status;
    if (!find_game(&g) || !g.insert) return BAD_CALL;
    if (!g.online || !g.scripts || !g.messages || !(list = (uint8_t*)(uintptr_t)ptr(g.messages + 0x38))) return NOT_LOADED;
    if (ptr(list + 0x20) != list || list[0x2C] != 1 || list[0x2D] != 1 || list[0x2E] != 1
        || u64(list) > u64(list + 8) || u64(list + 8) > u64(list + 0x10)) return INCONSISTENT;
#define PUT(type, value) do { const type v_ = (type)(value); memcpy(p, &v_, sizeof v_); p += sizeof v_; } while (0)
    PUT(uint32_t, 24 + text); PUT(uint32_t, 0xFC1F15C6); PUT(uint32_t, 0xFEF36A5F);   /* script manager: run text */
    PUT(uint16_t, 0); PUT(uint32_t, 0); PUT(uint16_t, 0); PUT(uint32_t, text);
#undef PUT
    memcpy(p, head, sizeof head - 1); p += sizeof head - 1;
    memcpy(p, input, input_size);     p += input_size;
    memcpy(p, tail, sizeof tail - 1); p += sizeof tail - 1;
    __try { g.insert(list, ptr(list + 8), frame, p); }
    __except (GetExceptionCode() == CPP_EXCEPTION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { return NO_MEMORY; }
    return OK;
}

/* The game's thread-local data. The program file always has index 0. */
static uint8_t* thread_data(void) {
    return known_host() == TEST ? (uint8_t*)GetProcAddress(GetModuleHandleW(L"host.dll"), "host_thread")
                                : *(uint8_t**)__readgsqword(0x58);
}
/* ---------- working in another session or for another participant ----------
   The game runs every script with the session shown on this computer and the local participant. Both differ
   between computers, so a script that all of them run in the same tick has to say which ones it means. */
enum { CONTEXTS = 8, PARTICIPANTS = 0xA9, CURRENT_PARTICIPANT = 0x1574, CURRENT_SESSION = 0x1580 };
static const unsigned context_slots[3] = { 0x1568, 0x1580, 0x15A8 };   /* session data, session, area */
static struct Context { uint64_t slots[3]; uint16_t participant; } contexts[CONTEXTS];
static int context_count;
static void leave_context(void) {
    uint8_t* const t = thread_data();
    const struct Context* const c = &contexts[--context_count];
    for (int k = 0; k < 3; ++k) *(uint64_t*)(t + context_slots[k]) = c->slots[k];
    *(uint16_t*)(t + CURRENT_PARTICIPANT) = c->participant;
}
/* participant, area: -1 keeps the current one. An area word is bits 32 to 47 of an OID. */
static int enter_context(int64_t participant, int64_t area) {
    uint8_t* const t = thread_data();
    struct Context* const c = &contexts[context_count];
    const uint8_t* now;
    uint64_t unused[4] = {0};
    Game g;
    int found = 0;
    if (participant < -1 || participant >= PARTICIPANTS || area < -1 || area > 0xFFFF || context_count == CONTEXTS) return BAD_CALL;
    if (!find_game(&g) || !g.enter) return BAD_CALL;
    if (!script_thread(&g)) return WRONG_THREAD;
    if (area >= 0) {
        if (!g.sessions) return NOT_LOADED;
        for (int k = 0; k < SLOTS; ++k) {
            const uint8_t* const session = ptr(g.sessions + 0x48 + k * 8);
            if (ready(session) && u16(session + 0xC) == (area & 0x3F)) found = 1;
        }
        if (!found) return NOT_LOADED;
    }
    for (int k = 0; k < 3; ++k) c->slots[k] = *(uint64_t*)(t + context_slots[k]);
    c->participant = *(uint16_t*)(t + CURRENT_PARTICIPANT);
    ++context_count;
    if (area >= 0) {
        int entered = 0;
        __try { g.enter(unused, (uint16_t)area); entered = 1; }   /* falls back to the session before if there is no such area */
        __finally { if (!entered) leave_context(); }              /* an error of the game must not leave a half entered context */
        now = ptr(t + 0x15A8);
        if (!now || u16(now + 8) != area) { leave_context(); return FAILED; }
    }
    if (participant >= 0) *(uint16_t*)(t + CURRENT_PARTICIPANT) = (uint16_t)participant;
    return OK;
}
/* A side notification on this computer only. Lua's own showNotification also writes into the record that the game
   compares between computers, so there it must run on all of them. These two functions do not.
   place: session GUID (0: the one of the OID), OID or 0, x, y, z as bits, flag whether the position was given.
   Without a place the button of the notification has no target. The game's reason for a refusal goes to the output. */
typedef struct Place { int64_t session, oid, x, y, z, given; } Place;
enum { NOTICE_COUNT = 0x30, NOTICE_ERROR = 0x388, NO_TRACE = 0x1570, ANY_PEER = 0xFFFF };
static void clear_reason(const Game* g) {
    uint8_t* const error = (uint8_t*)(uintptr_t)(g->notices + NOTICE_ERROR);
    *(u64(error + 0x18) >= 16 ? (uint8_t*)(uintptr_t)u64(error) : error) = 0;
    *(uint64_t*)(error + 0x10) = 0;
}
static int refused(const Game* g) {
    const uint8_t* const error = g->notices + NOTICE_ERROR;
    const uint64_t size = u64(error + 0x10);
    return size && size < 1024 && !set_output(u64(error + 0x18) >= 16 ? (const char*)ptr(error) : (const char*)error, (size_t)size) ? NO_MEMORY : FAILED;
}
static int notify(int64_t guid, const Place* place) {
    uint8_t *const t = thread_data();
    uint8_t request[28] = {0}, trace;
    const uint8_t* session = 0;
    uint16_t participant;
    uint32_t before;
    Game g;
    output_size = 0;
    if (guid <= 0 || guid > INT32_MAX || !find_game(&g) || !g.show || !g.show_place) return BAD_CALL;
    if (!script_thread(&g)) return WRONG_THREAD;
    if (!g.notices || !g.player || !g.sessions || !g.assets) return NOT_LOADED;
    participant = u16(g.player + 0x72);
    if (place) {
        const uint32_t numbers[3] = { (uint32_t)place->x, (uint32_t)place->y, (uint32_t)place->z };
        const uint32_t guid32 = (uint32_t)guid;
        for (int k = 0; k < SLOTS; ++k) {
            const uint8_t* const s = ptr(g.sessions + 0x48 + k * 8);
            if (ready(s) && (place->session ? u32(s + 8) == place->session : u16(s + 0xC) == (place->oid >> 32 & 0x3F))) session = s;
        }
        if (!session) return NOT_LOADED;
        memcpy(request, &guid32, 4);
        memcpy(request + 4, &place->oid, 8);
        memcpy(request + 0xC, &participant, 2);
        memcpy(request + 0x10, numbers, 12);
        if (place->oid) {
            int status;
            const uint8_t* const object = find_object(&g, (uint64_t)place->oid, &status);
            if (!object) return status == FAILED ? NO_SETUP : status;     /* told apart from a refusal */
            if (!place->given) memcpy(request + 0x10, object + 0x40, 12);
        }
        if (context_count == CONTEXTS) return BAD_CALL;
    }
    /* Only the count tells whether it was accepted. The text must not be one from before. */
    before = u32(g.notices + NOTICE_COUNT);
    clear_reason(&g);
    if (!place) {
        int32_t id = -1;
        trace = t[NO_TRACE];                               /* the function clears it, an error on the way must not leave it so */
        __try { g.show(g.notices, &id, (uint32_t)guid, participant, ANY_PEER); }
        __finally { t[NO_TRACE] = trace; }
    } else {
        struct Context* const c = &contexts[context_count];
        for (int k = 0; k < 3; ++k) c->slots[k] = *(uint64_t*)(t + context_slots[k]);
        c->participant = *(uint16_t*)(t + CURRENT_PARTICIPANT);
        ++context_count;
        trace = t[NO_TRACE];
        __try {
            *(uint64_t*)(t + CURRENT_SESSION) = (uint64_t)(uintptr_t)session;      /* the notification takes its session from here */
            *(uint64_t*)(t + context_slots[0]) = u64(session + 0x18);
            t[NO_TRACE] = 0;                                                       /* as the other function does itself */
            g.show_place(request);
        } __finally { t[NO_TRACE] = trace; leave_context(); }
    }
    return u32(g.notices + NOTICE_COUNT) != before ? OK : refused(&g);
}

/* ---------- character notifications with own text and buttons ----------
   Layouts: Native/Documentation/reverse-engineering/notification-cursor-traderoute-20261229.md.
   The game copies text, portrait and buttons from the asset into every notification it creates, so they are changed in the
   asset only for this moment. What a button does is a text. Ours means nothing to the game, before_command recognizes it. */
enum { NOTICE_PROPERTY = 0x212, BASE_PROPERTY = 0x20A, CHARACTER_PROPERTY = 0x20C, SETTING_BUTTON = 0x28, NOTICE_BUTTON = 0x78, NOTICE_BUTTONS = 3,
       NOTICE_LIST = 0x68, NOTICE_ENTRY = 0x10, NOTICE_USED = 0x268, NOTICE_PEER = 0xD4, NOTICE_TEXT = 0x150, CLICKS = 32,
       OWN_TEXT = 1500009960, OWN_TEXTS = 8 };         /* as in assets.xml */
#define NOTICE_WORD L"g_LuaExt_Serp Button("
typedef struct Click { int64_t key, button; } Click;
static Click clicks[CLICKS];                    /* guarded by ring_lock */
static unsigned click_first, click_count;
static uint32_t own_number(void) {              /* a notification can outlive its script in a savegame. Such buttons do nothing. */
    static uint32_t n;
    if (!n) n = (uint32_t)(GetTickCount64() * 2654435761u ^ GetCurrentProcessId()) | 1;
    return n;
}
static void set_wide(const Game* g, uint8_t* s, const wchar_t* text) {
    *(wchar_t*)(u64(s + 0x18) >= 8 ? (uint8_t*)(uintptr_t)u64(s) : s) = 0;
    *(uint64_t*)(s + 0x10) = 0;
    g->append(s, text, wcslen(text));
}
/* Its entry in the list of waiting and shown notifications, 0: gone. Loading a game creates saved ones again with the same
   id. Those are not ours any more, so the object has to be the same too. */
static uint8_t* find_notice(const Game* g, int64_t id, int64_t object, int* status) {
    const uint8_t* e;
    const int64_t n = entries(g->notices + NOTICE_LIST, NOTICE_ENTRY, &e);
    *status = n < 0 ? INCONSISTENT : OK;
    for (int64_t k = 0; k < n; ++k, e += NOTICE_ENTRY) if (ptr(e) && (int64_t)u64(e) == object && (int32_t)u32(ptr(e) + 8) == id) return (uint8_t*)(uintptr_t)u64(e);
    return 0;
}
/* The k-th notification with one of our texts or buttons, from 0. Also those from a savegame, which nobody looks after */
static int own_notice(int64_t k, int64_t* id, int64_t* object) {
    static const size_t word = sizeof NOTICE_WORD / 2 - 1;
    const uint8_t *e, *b;
    int64_t n;
    Game g;
    if (k < 0 || !find_game(&g)) return BAD_CALL;
    if (!script_thread(&g)) return WRONG_THREAD;
    if (!g.notices) return NOT_LOADED;
    if ((n = entries(g.notices + NOTICE_LIST, NOTICE_ENTRY, &e)) < 0) return INCONSISTENT;
    for (; n > 0; --n, e += NOTICE_ENTRY) {
        const uint8_t* const notice = ptr(e);
        int ours;
        if (!notice || ptr(notice) != g.types[NOTICE]) continue;
        ours = u32(notice + NOTICE_TEXT) - OWN_TEXT < OWN_TEXTS;
        if (!ours && entries(notice + 0x1D8, NOTICE_BUTTON, &b) > 0 && u64(b + 0x28) > word)
            ours = !wmemcmp((const wchar_t*)(u64(b + 0x30) >= 8 ? ptr(b + 0x18) : b + 0x18), NOTICE_WORD, word);
        if (!ours || k--) continue;
        *id = (int32_t)u32(notice + 8);
        *object = (int64_t)u64(e);
        return OK;
    }
    return FAILED;
}
/* a: GUID, text GUID or 0, profile or 0, own key, number of buttons or -1 for those of the asset, then icon, infotip and
   "stays open" of each button */
static int show_notice(const Value* a, int n, int64_t* answer, int64_t* shown) {
    const int64_t guid = a[0].i, text = a[1].i, profile = a[2].i, count = a[4].i;
    const uint8_t *asset, *holder, *e;
    uint8_t *own, *base, *object = 0, *const t = thread_data(), trace;
    uint32_t old[5];
    uint64_t end;
    int64_t have;
    int32_t id = -1;
    int status = OK;
    Game g;
    if (guid <= 0 || guid > INT32_MAX || text < 0 || text > INT32_MAX || profile < 0 || profile > INT32_MAX || count < -1
        || count > NOTICE_BUTTONS || n != 5 + (count > 0 ? (int)count * 3 : 0)) return BAD_CALL;
    if (!find_game(&g) || !g.create || !g.accept || !g.append) return BAD_CALL;
    if (!script_thread(&g)) return WRONG_THREAD;
    if (!g.notices || !g.player || !g.assets) return NOT_LOADED;
    asset = find_asset(&g, (int32_t)guid);
    if (!asset || !is_asset(&g, asset, (int32_t)guid)) return NO_SETUP;
    holder = property(asset, NOTICE_PROPERTY);
    if (!holder || holder == NO_LIST || !(asset = ptr(holder + 0x10)) || ptr(asset) != g.types[ASSET]) return NO_SETUP;
    own = (uint8_t*)(uintptr_t)property(asset, CHARACTER_PROPERTY);
    base = (uint8_t*)(uintptr_t)property(asset, BASE_PROPERTY);
    if (!own || own == NO_LIST || !base || base == NO_LIST) return NO_SETUP;
    if ((have = entries(own + 0x18, SETTING_BUTTON, &e)) < 0) return INCONSISTENT;
    if (count > have) return NO_SETUP;
    end = u64(own + 0x20);
    old[0] = u32(base + 0x18); old[1] = u32(base + 0x1C); old[2] = u32(own + 0x10); old[3] = u32(own + 0x38); old[4] = u32(own + 0x3C);
    __try {
        if (count >= 0) *(uint64_t*)(own + 0x20) = u64(own + 0x18) + (uint64_t)count * SETTING_BUTTON;
        if (profile) *(uint32_t*)(own + 0x10) = (uint32_t)profile;
        if (text) {                                        /* text and text group, each also for female speakers */
            *(uint32_t*)(base + 0x18) = *(uint32_t*)(own + 0x3C) = (uint32_t)text;
            *(uint32_t*)(base + 0x1C) = *(uint32_t*)(own + 0x38) = 0;
        }
        g.create(g.notices, &object, (uint32_t)guid);
    } __finally {
        *(uint64_t*)(own + 0x20) = end;
        *(uint32_t*)(base + 0x18) = old[0]; *(uint32_t*)(base + 0x1C) = old[1];
        *(uint32_t*)(own + 0x10) = old[2]; *(uint32_t*)(own + 0x38) = old[3]; *(uint32_t*)(own + 0x3C) = old[4];
    }
    if (!object) return FAILED;
    if (ptr(object) != g.types[NOTICE] || entries(object + 0x1D8, NOTICE_BUTTON, &e) != (count < 0 ? have : count)) status = INCONSISTENT;
    for (int64_t k = 0; status == OK && k < count; ++k) {
        uint8_t* const b = (uint8_t*)(uintptr_t)e + k * NOTICE_BUTTON;
        const Value* const v = a + 5 + k * 3;
        wchar_t command[96];
        swprintf_s(command, 96, NOTICE_WORD L"%u|%lld|%lld)", own_number(), a[3].i, k + 1);
        b[0] = !v[2].i;                                    /* closes the notification */
        *(uint32_t*)(b + 4) = (uint32_t)v[0].i;
        *(uint32_t*)(b + 0xC) = (uint32_t)v[1].i;
        set_wide(&g, b + 0x18, command);
        set_wide(&g, b + 0x38, L"");                       /* conditions of the template */
        set_wide(&g, b + 0x58, L"");
    }
    if (status != OK) {
        typedef void (__fastcall* Destroy)(void*, uint32_t);
        if (ptr(object) == g.types[NOTICE]) (*(Destroy**)object)[1](object, 1);   /* an unknown class rather stays in memory */
        return status;
    }
    *(uint16_t*)(object + NOTICE_PEER) = ANY_PEER;
    *shown = (int64_t)(uintptr_t)object;
    clear_reason(&g);
    trace = t[NO_TRACE];
    t[NO_TRACE] = 0;
    __try { g.accept(g.notices, &id, &object, u16(g.player + 0x72)); }     /* takes the object in every case */
    __finally { t[NO_TRACE] = trace; }
    if (id == -1) return refused(&g);
    *answer = id;
    return OK;
}
/* leave: removes it. Its asset's own command for "no answer" does not run then. -> 1 as long as it is there */
static int notice_state(int64_t id, int64_t object, int leave, int64_t* open) {
    uint8_t *notice, *const t = thread_data(), trace;
    int status;
    Game g;
    if (id < 0 || id > INT32_MAX || !find_game(&g) || !g.remove) return BAD_CALL;
    if (!script_thread(&g)) return WRONG_THREAD;
    if (!g.notices) return NOT_LOADED;
    notice = find_notice(&g, id, object, &status);
    if (notice && leave) {
        if (ptr(notice) != g.types[NOTICE]) return INCONSISTENT;
        notice[NOTICE_USED] = 1;
        trace = t[NO_TRACE];
        __try { g.remove(g.notices, (int32_t)id, 1); }
        __finally { t[NO_TRACE] = trace; }
        notice = find_notice(&g, id, object, &status);
    }
    *open = notice != 0;
    return status;
}
/* Ships and everything else that stands on no island: the owner of a building and of its island would no longer
   agree. Same call as the game's receiver for its own "change owner" message, in the same phase of the tick. */
static int change_owner(uint64_t oid, int64_t owner) {
    const uint8_t* object;
    int status;
    Game g;
    if (owner < 0 || owner >= PARTICIPANTS || (oid >> 38 & 0x3FF)) return BAD_CALL;
    if (!find_game(&g) || !g.own) return BAD_CALL;
    if (!script_thread(&g)) return WRONG_THREAD;
    if (!g.sessions) return NOT_LOADED;
    __try { object = find_object(&g, oid, &status); }
    __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { return INCONSISTENT; }
    if (!object) return status;
    if ((status = enter_context(u16(object + 0xC) < PARTICIPANTS ? u16(object + 0xC) : -1, (int64_t)(oid >> 32 & 0xFFFF))) != OK) return status;
    __try { g.own(object, (uint16_t)owner); }
    __finally { leave_context(); }
    return OK;
}

/* ---------- object events ---------- */
enum { SELECTED = 1, BUILT, DESTROYED, GUID_CHANGED, COLLECTED, UNLOCKED, SELECTION, PYTHON_EVENTS,
       OWNER = PYTHON_EVENTS, AREA_OWNER, LOADED, ITEM, TRADE, KEY, FRAME,
       QUEST, DIPLOMACY, REPUTATION, DAMAGE, EQUIPPED, UNEQUIPPED, SOLD, TRANSFER, EXPEDITION, INCIDENT, INCIDENT_END,
       PAUSED, LOCKED, SHARE, WAR, WAR_END, NEWSPAPER, RESEARCH, ISLAND, COMMAND, SCRIPT, EVENTS };
enum { RING = 4096, FIELDS = 9 };
typedef struct Record { uint8_t id, count, more; int64_t v[FIELDS]; } Record;
static Record ring[RING];
static unsigned ring_first, ring_count;
static int64_t dropped;
static SRWLOCK ring_lock = SRWLOCK_INIT;   /* the game may raise events outside the Lua thread */
static volatile LONG watched[EVENTS];
static const NmbApi* host;
static uint64_t groups[EVENTS];

static Record* slot(uint8_t id) {
    Record* r = &ring[(ring_first + ring_count++) % RING];
    memset(r, 0, sizeof *r);
    r->id = id;
    return r;
}
static void add(Record* r, uint64_t v) { r->v[r->count++] = (int64_t)v; }

/* The selection is a linked list: sentinel at payload+8, next at node+0, OID at node+0x10. */
static void selection(const uint8_t* p) {
    const uint8_t* const end = (const uint8_t*)u64(p + 8);
    const uint8_t* node;
    unsigned n = 0, records;
    Record* r;
    for (node = (const uint8_t*)u64(end); node != end; node = (const uint8_t*)u64(node))
        if (++n > RING) break;
    records = n ? (n + FIELDS - 1) / FIELDS : 1;
    if (n > RING || records > RING - ring_count) { ++dropped; return; }   /* all or nothing */
    r = slot(SELECTION);
    for (node = (const uint8_t*)u64(end); node != end; node = (const uint8_t*)u64(node)) {
        if (r->count == FIELDS) { r->more = 1; r = slot(SELECTION); }
        add(r, u64(node + 0x10));
    }
}
/* Layouts: Native/Documentation/reverse-engineering/lua-python-gaps.md. Copies scalars only. */
static void copy_event(int id, const uint8_t* p) {
    Record* r;
    unsigned count;
    AcquireSRWLockExclusive(&ring_lock);
    count = ring_count;
    __try {
        if (id == SELECTION) selection(p);
        else if (ring_count == RING) ++dropped;
        else {
            r = slot((uint8_t)id);
            switch (id) {
            case SELECTED:     add(r, u64(p)); add(r, p[8]); break;
            case BUILT:        add(r, u64(p)); add(r, u32(p + 8)); add(r, p[0xC]); break;
            case DESTROYED:    add(r, u64(p + 4)); add(r, u32(p)); add(r, u16(p + 0x18)); add(r, u32(p + 0x1C));
                               add(r, u16(p + 0x20)); add(r, u16(p + 0x22));
                               add(r, u32(p + 0x24)); add(r, u32(p + 0x28)); add(r, u32(p + 0x2C)); break;
            case GUID_CHANGED: add(r, u64(p + 8)); add(r, u32(p)); add(r, u32(p + 4)); break;
            case COLLECTED:    add(r, u64(p + 4)); add(r, u32(p + 0xC)); add(r, u32(p)); add(r, u64(p + 0x14)); break;
            case UNLOCKED:     add(r, u32(p)); add(r, u16(p + 4)); break;
            }
        }
    } __finally {
        if (AbnormalTermination()) ring_count = count;      /* no half event, and never keep the lock */
        ReleaseSRWLockExclusive(&ring_lock);
    }
}
static void lose_event(void) {
    AcquireSRWLockExclusive(&ring_lock);
    ++dropped;
    ReleaseSRWLockExclusive(&ring_lock);
}
/* A value that does not fit must never cost the game: such an event is left out and counted as lost. */
#define GUARDED(name) static void __cdecl name(NmbFrame* f, void* user) { \
    __try { name##_inside(f, user); } \
    __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { lose_event(); } }
/* Entry of the game's Python invoker for one event: (wrapper, payload).
   The original would try to convert the payload. Its type is not known to Python, so for watched
   events the copy replaces that attempt. Skipping also keeps the empty Python list subscribed. */
static void __cdecl before_inside(NmbFrame* f, void* user) {
    const int id = (int)(intptr_t)user;
    if (f->skipped || !watched[id] || !f->args[1]) return;
    copy_event(id, (const uint8_t*)f->args[1]);
    f->skipped = 1;
}
GUARDED(before)

/* ---------- events at the game's own functions ---------- */
static void record(uint8_t id, int n, const uint64_t* v) {
    AcquireSRWLockExclusive(&ring_lock);
    if (ring_count == RING) ++dropped;
    else { Record* r = slot(id); for (int k = 0; k < n; ++k) add(r, v[k]); }
    ReleaseSRWLockExclusive(&ring_lock);
}
/* Runs whichever thread the game uses, so it only copies. Lua hears of it in the next tick. */
static void __cdecl before_change_inside(NmbFrame* f, void* user) {
    const int id = (int)(intptr_t)user;
    const uint8_t* const p = (const uint8_t*)f->args[0];
    uint64_t v[4] = {0};
    if (f->skipped || !watched[id] || !p) return;
    v[2] = (uint16_t)f->args[1];
    if (id == OWNER) { v[0] = u64(p + 0x28); v[1] = u16(p + 0xC); v[3] = u32(p + 8); }
    else             { v[0] = u16(p + 0x4A); v[1] = u16(p + 0x4E); }
    if (v[1] != v[2]) record((uint8_t)id, 4, v);
}
GUARDED(before_change)
/* The game's loader, in every pass of the main loop: (loader, flag). Byte 8 marks a match that is still loading.
   It is cleared right before the game reports MetaGameLoaded. Byte 9: new game. NativeModBase uses the report itself. */
static void __cdecl before_loaded_inside(NmbFrame* f, void* user) {
    const uint8_t* const p = (const uint8_t*)f->args[0];
    (void)user;
    f->state = 0;
    f->state = !f->skipped && p && p[8] ? 1u + (p[9] != 0) : 0;
}
GUARDED(before_loaded)
static volatile LONG games;                     /* times 2, plus 1 if the last one is new. Counts even if nobody listens */
static void __cdecl after_loaded_inside(NmbFrame* f, void* user) {
    uint64_t v[1];
    (void)user;
    if (!f->state || ((const uint8_t*)f->args[0])[8]) return;
    v[0] = f->state - 1;
    games = ((games >> 1) + 1) << 1 | (LONG)v[0];  /* only this thread writes */
    if (watched[LOADED]) record(LOADED, 1, v);
}
GUARDED(after_loaded)
/* End of every item action: (command, user object or 0, target object or 0). Its participant is the current one of the thread.
   A cancelled command also ends here, but never reached state 2. */
static void __cdecl before_item_inside(NmbFrame* f, void* user) {
    const uint8_t *const item = (const uint8_t*)f->args[0], *const object = (const uint8_t*)f->args[1], *const target = (const uint8_t*)f->args[2];
    uint64_t v[6] = {0};
    (void)user;
    if (f->skipped || !watched[ITEM] || !item || u32(item + 0x68) != 2) return;
    v[0] = u32(item + 0xA0); v[1] = u16(thread_data() + CURRENT_PARTICIPANT);
    if (target) { v[2] = u64(target + 0x28); v[3] = u32(target + 8); }
    if (object) { v[4] = u64(object + 0x28); v[5] = u32(object + 8); }
    record(ITEM, 6, v);
}
GUARDED(before_item)
/* A key goes down that neither the open window nor a key binding has used: (receiver, key) */
static void __cdecl before_key_inside(NmbFrame* f, void* user) {
    const uint8_t* const p = (const uint8_t*)f->args[1];
    uint64_t v[1];
    (void)user;
    if (f->skipped || !watched[KEY] || !p || u32(p + 0x10)) return;
    v[0] = p[0x14];
    record(KEY, 1, v);
}
GUARDED(before_key)
/* A finished trade: (description, position, number). The game empties the description afterwards.
   Goods are a list, so they follow in further records, like the selection. */
static void __cdecl before_trade_inside(NmbFrame* f, void* user) {
    const uint8_t *const t = (const uint8_t*)f->args[0], *end, *node;
    unsigned goods = 0, left, steps = 0, count;
    Record* r;
    (void)user;
    if (f->skipped || !watched[TRADE] || !t || u16(t + 0x48) == u16(t + 0x4A) || !(end = ptr(t + 0x10))) return;
    for (node = ptr(end); node != end; node = ptr(node)) {
        if (u32(node + 0x1C)) ++goods;
        if (++steps > 1000) return;
    }
    if (!goods && !u32(t + 0x70) && !u32(t + 0x78)) return;
    left = goods;
    AcquireSRWLockExclusive(&ring_lock);
    count = ring_count;
    __try {
        if (1 + (goods + 2) / 3 > RING - ring_count) ++dropped;
        else {
            r = slot(TRADE);
            add(r, u16(t + 0x48)); add(r, u16(t + 0x4A)); add(r, u16(t + 0x4C)); add(r, u64(t + 0x50));
            add(r, (uint64_t)(int64_t)(int32_t)u32(t + 0x70)); add(r, (uint64_t)(int64_t)(int32_t)u32(t + 0x78));
            for (node = ptr(end); left && node != end; node = ptr(node)) {
                if (!u32(node + 0x1C)) continue;
                if (r->count >= 6) { r->more = 1; r = slot(TRADE); }     /* the first record holds no goods */
                add(r, u32(node + 0x10)); add(r, (uint64_t)(int64_t)(int32_t)u32(node + 0x1C));
                --left;
            }
        }
    } __finally {
        if (AbnormalTermination()) ring_count = count;
        ReleaseSRWLockExclusive(&ring_lock);
    }
}
GUARDED(before_trade)
/* Memory for short-lived strings. The game installs such a block for every job (Ubisoft E593A), but not here
   in the main loop. Many text functions read it without a check and would crash, past Lua's pcall.
   If something does not fit, the game takes normal memory and frees it again. */
typedef struct Scratch { uint8_t *start, *at; uint64_t size, align, overflow; uint8_t ready, active, unused[6]; void* owner; } Scratch;
static void run_with_scratch(const Game* g, const void* text) {
    static __declspec(align(16)) uint8_t memory[65536];
    Scratch scratch = { memory, memory, sizeof memory, 8, 0, 1, 1 };
    Scratch** const current = (Scratch**)(thread_data() + 0x1578);
    const int missing = !*current;
    if (missing) *current = &scratch;
    __try { g->run(g->scripts, text); }
    __finally { if (missing) *current = 0; }
}
/* The game runs a command in text form, for example that of a notification's button: (manager, result, text) */
static void __cdecl before_command_inside(NmbFrame* f, void* user) {
    static const size_t word = sizeof NOTICE_WORD / 2 - 1;
    const uint8_t* const s = (const uint8_t*)f->args[2];
    const uint64_t size = s ? u64(s + 0x10) : 0;
    const wchar_t* text;
    wchar_t copy[96], *at;
    Click c;
    (void)user;
    if (f->skipped || size <= word || size >= 96) return;
    text = (const wchar_t*)(u64(s + 0x18) >= 8 ? ptr(s) : s);
    if (wmemcmp(text, NOTICE_WORD, word)) return;
    wmemcpy(copy, text, (size_t)size);
    copy[size] = 0;
    if (wcstoul(copy + word, &at, 10) != own_number() || *at != L'|') return;
    c.key = _wcstoi64(at + 1, &at, 10);
    if (*at != L'|') return;
    c.button = _wcstoi64(at + 1, &at, 10);
    AcquireSRWLockExclusive(&ring_lock);
    if (click_count < CLICKS) clicks[(click_first + click_count++) % CLICKS] = c;
    ReleaseSRWLockExclusive(&ring_lock);
}
GUARDED(before_command)
/* The action ActionExecuteScript of triggers and quests: (action). It runs the script at once, so until the call ends or
   the script yields, these are the values of the running script. */
enum { SCRIPTS = 8 };
static int64_t script_values[SCRIPTS][3];       /* participant, GUID, quest */
static unsigned script_depth;                   /* only used in the thread of the scripts */
static void __cdecl before_script_inside(NmbFrame* f, void* user) {
    const uint8_t* const p = (const uint8_t*)f->args[0];
    int64_t v[3];
    Game g;
    (void)user;
    f->state = 0;
    if (f->skipped || !p || !find_game(&g) || !script_thread(&g)) return;
    v[0] = u16(p + 0x2A); v[1] = u32(p + 0x30); v[2] = u32(p + 0x2C);
    if (script_depth < SCRIPTS) memcpy(script_values[script_depth], v, sizeof v);
    f->state = ++script_depth;
}
GUARDED(before_script)
static void __cdecl after_script(NmbFrame* f, void* user) {
    (void)user;
    if (f->state) script_depth = (unsigned)f->state - 1;      /* also right if an inner one ended with an error */
}
/* UpdateGameSpeed: once in every pass of the main loop, during pause as well. The loop holds the
   scripting role there, so Lua may run exactly as in the normal tick. At most 20 times a second. */
static void __cdecl before_frame(NmbFrame* f, void* user) {
    /* An expression on purpose: after an error the game runs a script again as a statement, and that must not succeed. */
    static const char code[] = "g_LuaExt_Serp and g_LuaExt_Serp.frame and g_LuaExt_Serp.frame()";
    static ULONGLONG last;
    const ULONGLONG now = GetTickCount64();
    struct { const char* data; uint64_t unused, size, room; } text = { code, 0, sizeof code - 1, sizeof code - 1 };   /* std::string */
    Game g;
    (void)user;
    script_depth = 0;                                          /* the loop runs no script here, one could have ended with an error */
    if (f->skipped || !watched[FRAME] || now - last < 50) return;
    last = now;
    if (!find_game(&g) || !g.run || !g.scripts || !g.sessions || !g.sessions[0x250] || !script_thread(&g)) return;
    __try { run_with_scratch(&g, &text); }
    __except (GetExceptionCode() == CPP_EXCEPTION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        watched[FRAME] = 0;
    }
}

/* ---------- more events at the game's own functions ----------
   Each function checks its request itself. "before" repeats those checks where they are simple,
   the others are recorded after the call, once the result is known. */
static uint64_t object_id(const uint8_t* o) { return o ? u64(o + 0x28) : 0; }
static uint32_t object_guid(const uint8_t* o) { return o ? u32(o + 8) : 0; }
static int listed(const uint8_t* vector, uint16_t value) {      /* index in a list of 16-bit numbers, or -1 */
    const uint8_t *const from = ptr(vector), *const to = ptr(vector + 8);
    for (const uint8_t* p = from; p < to; p += 2) if (u16(p) == value) return (int)((p - from) / 2);
    return -1;
}
/* CUnlockData: hash map GUID -> state. The game does nothing for a GUID with 0 or less. One without an entry it does lock. */
static int relocks(const uint8_t* data, uint32_t guid) {
    const uint8_t *const end = ptr(data + 8), *entry, *last;
    uint64_t hash = 0xcbf29ce484222325;
    for (int k = 0; k < 32; k += 8) hash = (hash ^ (guid >> k & 0xFF)) * 0x100000001b3;
    entry = ptr(data + 0x18) + (hash & u64(data + 0x30)) * 16;
    last = ptr(entry);
    entry = ptr(entry + 8);
    if (entry == end) return 1;
    while (u32(entry + 0x10) != guid) {
        if (entry == last) return 1;
        entry = ptr(entry + 8);
    }
    return (int32_t)u32(entry + 0x14) > 0;
}
/* The item in a slot of a CItemSocketContainer, 0 if there is none or the container is not in use yet */
static const uint8_t* item_slot(const uint8_t* container, int32_t n) {
    const uint8_t* const slots = ptr(container);
    if (!container[0x41] || n < 0 || n >= (int64_t)(ptr(container + 8) - slots) / 0x38) return 0;
    return u64(slots + n * 0x38 + 0x10) ? slots + n * 0x38 : 0;
}
static int change(int id, NmbFrame* f, uint64_t* v) {           /* -> number of values, 0: nothing to tell */
    const uint8_t *const p = (const uint8_t*)f->args[0], *q;
    const uint16_t word = (uint16_t)f->args[1];
    int k;
    switch (id) {
    case QUEST:        /* (quest, state); states 3 to 6 are final */
        k = u16(p + 0x1F0);
        if ((k >= 3 && k <= 6) || k == word || !(q = ptr(p + 0x1E8))) return 0;
        v[0] = u32(q); v[1] = u32(p + 0x238); v[2] = u16(p + 0x1F2); v[3] = (uint64_t)k; v[4] = word;
        return 5;
    case DIPLOMACY:    /* (relation, added, removed, three flags) */
        v[0] = u16(p + 0x48); v[1] = u16(p + 0x4A); v[2] = word; v[3] = (uint16_t)f->args[2];
        return 4;
    case REPUTATION:   /* (diplomacy of a participant, other participant, value) */
        q = ptr(p + 8);
        v[0] = q ? u16(q + 0xA8) : 0xFFFF; v[1] = word; v[2] = (uint64_t)(int64_t)(int32_t)f->args[2];
        return 3;
    case DAMAGE:       /* (attackable, damage as float, position, attacker, source, -, -) */
        if (!(q = ptr(p + 8))) return 0;
        v[0] = object_id(q); v[1] = object_guid(q); v[2] = u16(q + 0xC); v[3] = (uint16_t)f->args[3];
        v[4] = (uint32_t)f->args[1]; v[5] = u16(p + 0x3E); v[6] = u16(p + 0x40);
        return 7;
    case UNEQUIPPED:   /* (container, slot, flag) */
        if (!(q = item_slot(p, (int32_t)f->args[1]))) return 0;
        v[0] = u64(p + 0x34); v[1] = u32(p + 0x3C); v[2] = u32(q + 8); v[3] = (uint32_t)f->args[1];
        return 4;
    case SOLD:         /* (description of the sale) */
        v[0] = u64(p + 4); v[1] = u32(p + 0xC); v[2] = u16(p);
        return 3;
    case TRANSFER:     /* (manager, transfer, object or 0) */
        if (!(q = (const uint8_t*)f->args[1])) return 0;
        v[2] = u32(q); v[3] = u32(q + 0x3C);
        q = (const uint8_t*)f->args[2];
        v[0] = object_id(q); v[1] = object_guid(q);
        return 4;
    case EXPEDITION:   /* (expedition), with the new status */
        v[0] = u32(p + 8); v[1] = u16(p + 0xC); v[2] = u16(p + 0x10);
        return 3;
    case INCIDENT_END: /* (incident) */
        v[0] = u32(p + 0x2C); v[1] = u16(p + 0x32); v[2] = u16(p + 0x30);
        return 3;
    case PAUSED:       /* (pausable, reason, paused): one bit for each reason */
        k = (int32_t)f->args[1];
        if (k < 0 || k >= 19 || !(q = ptr(p + 8)) || (u32(p + 0x10) >> k & 1) == (uint8_t)f->args[2]) return 0;
        v[0] = object_id(q); v[1] = object_guid(q); v[2] = (uint64_t)k; v[3] = (uint8_t)f->args[2];
        return 4;
    case LOCKED:       /* (unlock data, GUID, participant or selector as with OnGUIDUnlocked) */
        if (!relocks(p, (uint32_t)f->args[1])) return 0;
        v[0] = (uint32_t)f->args[1]; v[1] = (uint16_t)f->args[2];
        return 2;
    case WAR_END:      /* (takeover, area) */
        if (!p[0x20]) return 0;
        v[0] = word;
        return 1;
    case NEWSPAPER:    /* (newspaper, flag) */
        if (u16(p + 0x6E) == 0xFFFF) return 0;
        v[0] = u16(p + 0x6E);
        return 1;
    case RESEARCH:     /* (crafting), 2: running */
        if (u32(p + 8) != 2) return 0;
        v[0] = u32(p + 0x28); v[1] = u16(thread_data() + CURRENT_PARTICIPANT);
        return 2;
    case ISLAND:       /* (discovery, participant, island, position): one list of known islands per participant */
        if ((k = listed(p + 0x180, word)) < 0 || k >= 8 || listed(p + (4 + k) * 24, (uint16_t)f->args[2]) >= 0) return 0;
        if (!(q = ptr(thread_data() + CURRENT_SESSION))) return 0;
        v[0] = word; v[1] = (uint16_t)f->args[2]; v[2] = u16(q + 0xC);
        return 3;
    }
    return 0;
}
static int changed(int id, NmbFrame* f, uint64_t* v) {          /* the same after the call */
    const uint8_t *const p = (const uint8_t*)f->args[0], *q;
    switch (id) {
    case EQUIPPED:     /* (container, slot, item, flag) -> done */
        if (!(uint8_t)f->result || !(q = item_slot(p, (int32_t)f->args[1]))) return 0;
        v[0] = u64(p + 0x34); v[1] = u32(p + 0x3C); v[2] = u32(q + 8); v[3] = (uint32_t)f->args[1];
        return 4;
    case INCIDENT:     /* (manager, area, object, type, parameters) -> number or -1 */
        if ((int32_t)f->result < 0) return 0;
        q = (const uint8_t*)f->args[2];
        v[0] = (uint32_t)f->result; v[1] = (uint16_t)f->args[3]; v[2] = (uint16_t)f->args[1];
        v[3] = object_id(q); v[4] = object_guid(q);
        return 5;
    case SHARE:        /* (island, share, buyer, flag); 12 bytes per share, the holder first */
        q = ptr(p + 0x18) + (int32_t)f->args[1] * 12;
        if (f->state == u16(q) + 1u) return 0;
        v[0] = u16(p + 0x4A); v[1] = u16(p + 0x4E); v[2] = (uint32_t)f->args[1]; v[3] = f->state - 1; v[4] = u16(q);
        return 5;
    case WAR:          /* (takeover, island, attacker) -> started */
        if (!(uint8_t)f->result || !(q = (const uint8_t*)f->args[1])) return 0;
        v[0] = u16(q + 0x4A); v[1] = u16(q + 0x4E); v[2] = (uint16_t)f->args[2];
        return 3;
    }
    return 0;
}
static void tell(NmbFrame* f, int id, int (*read)(int, NmbFrame*, uint64_t*)) {
    uint64_t v[FIELDS] = {0};
    int n;
    if (f->skipped || !watched[id] || !f->args[0]) return;
    __try { n = read(id, f, v); }
    __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        n = 0;
        lose_event();
    }
    if (n) record((uint8_t)id, n, v);
}
static void __cdecl before_more(NmbFrame* f, void* user) { tell(f, (int)(intptr_t)user, change); }
static void __cdecl after_more(NmbFrame* f, void* user) {
    if ((int)(intptr_t)user != SHARE || f->state) tell(f, (int)(intptr_t)user, changed);
}
static void __cdecl before_share_inside(NmbFrame* f, void* user) {     /* remembers the holder, 0: nothing */
    const uint8_t* const p = (const uint8_t*)f->args[0];
    (void)user;
    f->state = 0;
    if (!f->skipped && watched[SHARE] && p && (int32_t)f->args[1] >= 0) f->state = u16(ptr(p + 0x18) + (int32_t)f->args[1] * 12) + 1u;
}
GUARDED(before_share)

typedef struct Site { const char* name; uint32_t rva; uint32_t call; } Site;   /* call: bytes 0x21..0x24 */
static const Site sites[PYTHON_EVENTS] = { {0},
    {"luaext.object_selected", 0x1609400, 0x038bde0b}, {"luaext.object_built", 0x1609200, 0x038be00b},
    {"luaext.object_destroyed", 0x1609000, 0x038be20b}, {"luaext.object_guid_changed", 0x1608E00, 0x038be40b},
    {"luaext.quest_object_collected", 0x1609600, 0x038bdc0b}, {"luaext.guid_unlocked", 0x1608C00, 0x038be60b},
    {"luaext.change_selection", 0x1608550, 0x038becbb} };
/* Both builds have the same functions. Steam: entries +0x39C0, call displacement -0x9B0. */
typedef struct Build { const char* sha256; uint32_t shift; int32_t call; } Build;
static const Build builds[] = {
    {"b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535", 0, 0},
    {"c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7", 0x39C0, -0x9B0} };
static uint8_t expected[PYTHON_EVENTS][37];

/* Functions of the game itself, same first bytes in both builds.
   types: result, then every argument. v void, b bool, u uint8, w uint16, i int32, q uint64, f float,
   P pointer this file reads, p any other pointer */
typedef struct Hook { const char *group, *name; uint32_t rva[2]; const char* types; NmbValueCallback before, after; uint8_t bytes[32]; } Hook;
#define SAVE_ALL 0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0xac,0x24
static const Hook hooks[] = {
    { "owner-events", "luaext.owner", { 0xC19CD0, 0xC1D670 }, "vPw", before_change, 0, { SAVE_ALL,0xf8,0xfd,0xff,0xff,0x48,0x81,0xec,0x08,0x03,0,0,0x44,0x0f,0xb7,0xe2 } },
    { "area-events", "luaext.area_owner", { 0xB0A8D0, 0xB0E270 }, "vPw", before_change, 0, { SAVE_ALL,0xa8,0xf9,0xff,0xff,0x48,0x81,0xec,0x58,0x07,0,0,0x44,0x0f,0xb7,0xea } },
    { "loaded-event", "luaext.game_loaded", { 0xA85A60, 0xA89400 }, "vPu", before_loaded, after_loaded, { 0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,
        0x48,0x83,0xec,0x40,0x0f,0xb6,0xf2,0x48,0x8b,0xe9,0xbf,0x70,0x15,0,0,0x65,0x48,0x8b,0x04,0x25,0x58,0,0,0 } },
    { "item-events", "luaext.item_action", { 0x13BE420, 0x13C1DC0 }, "vPPP", before_item, 0, { 0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,
        0x48,0x8d,0xac,0x24,0x10,0xff,0xff,0xff,0x48,0x81,0xec,0xf0,0x01,0,0,0x49 } },
    { "trade-events", "luaext.trade", { 0x1420190, 0x1423B50 }, "vPpw", before_trade, 0, { 0x66,0x44,0x89,0x44,0x24,0x18,0x48,0x89,0x54,0x24,0x10,
        0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0xac,0x24,0x08,0xfe,0xff,0xff,0x48 } },
    { "key-event", "luaext.key", { 0x7619C0, 0x765280 }, "vpP", before_key, 0, { 0x83,0x7a,0x10,0,0x4c,0x8b,0xc1,0x0f,0x85,0x3e,0x01,0,0,0x0f,0xb6,0x42,0x14,
        0x83,0xc0,0xf1,0x83,0xf8,0x12,0x0f,0x87,0x2e,0x01,0,0,0x48,0x98,0x4c } },
    { "frame", "luaext.frame", { 0x753340, 0x756C00 }, "vp", before_frame, 0, { SAVE_ALL,0xc8,0xfe,0xff,0xff,0x48,0x81,0xec,0x38,0x02,0,0,0x48,0x8b,0xd9,0xc7 } },
    { "quest-event", "luaext.quest", { 0xDEA1C0, 0xDEDB60 }, "vPw", before_more, 0, { 0x48,0x89,0x5c,0x24,0x10,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0xac,0x24,
        0x60,0xfb,0xff,0xff,0x48,0x81,0xec,0xa0,0x05,0,0,0x44 } },
    { "diplomacy-event", "luaext.diplomacy", { 0x10D3550, 0x10D6EF0 }, "vPwwuuu", before_more, 0, { 0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20,0x55,0x41,0x56,0x41,0x57,
        0x48,0x8d,0xac,0x24,0x40,0xfd,0xff,0xff,0x48,0x81,0xec,0xc0 } },
    { "reputation-event", "luaext.reputation", { 0xE30B30, 0xE344D0 }, "vPwi", before_more, 0, { 0x48,0x89,0x5c,0x24,0x08,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0xac,0x24,
        0xd0,0xfe,0xff,0xff,0x48,0x81,0xec,0x30,0x02,0,0,0x45 } },
    { "damage-event", "luaext.damage", { 0xCE8690, 0xCEC030 }, "vPfpwpqu", before_more, 0, { 0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x70,0x18,0x48,0x89,0x78,0x20,0x55,0x41,0x54,0x41,0x55,
        0x41,0x56,0x41,0x57,0x48,0x8d,0xa8,0x98,0xfc,0xff,0xff,0x48 } },
    { "equip-event", "luaext.equip", { 0x2E9090, 0x2EC380 }, "bPipu", 0, after_more, { 0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x48,0x89,0x7c,0x24,0x20,0x55,0x41,0x54,0x41,0x55,
        0x41,0x56,0x41,0x57,0x48,0x8d,0xac,0x24,0x80,0xfb,0xff,0xff } },
    { "unequip-event", "luaext.unequip", { 0x2E9770, 0x2ECA60 }, "vPiu", before_more, 0, { 0x85,0xd2,0x0f,0x88,0x8d,0x03,0,0,0x48,0x89,0x5c,0x24,0x08,0x44,0x88,0x44,0x24,0x18,0x55,0x56,
        0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0xac } },
    { "sold-event", "luaext.sold", { 0xDAC980, 0xDB0320 }, "vP", before_more, 0, { 0x48,0x89,0x5c,0x24,0x08,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0xac,0x24,
        0x60,0xf3,0xff,0xff,0x48,0x81,0xec,0xa0,0x0d,0,0,0x4c } },
    { "transfer-event", "luaext.transfer", { 0x843EE0, 0x847830 }, "vpPP", before_more, 0, { 0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x4c,0x24,0x08,0x55,0x56,0x57,0x41,0x56,0x41,0x57,0x48,0x8d,0xac,
        0x24,0x40,0xfd,0xff,0xff,0x48,0x81,0xec,0xc0,0x03,0,0 } },
    { "expedition-event", "luaext.expedition", { 0xE93A30, 0xE973D0 }, "vP", before_more, 0, { 0x40,0x55,0x53,0x56,0x57,0x41,0x56,0x41,0x57,0x48,0x8d,0xac,0x24,0x48,0xfd,0xff,0xff,0x48,0x81,0xec,
        0xb8,0x03,0,0,0x45,0x33,0xff,0x44,0x89,0x7c,0x24,0x40 } },
    { "incident-event", "luaext.incident", { 0x89F9F0, 0x8A3340 }, "ipwPwp", 0, after_more, { 0x48,0x89,0x5c,0x24,0x10,0x66,0x44,0x89,0x4c,0x24,0x20,0x48,0x89,0x4c,0x24,0x08,0x55,0x56,0x57,0x41,
        0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0xac,0x24,0x20 } },
    { "incident-end-event", "luaext.incident_end", { 0xAB5EF0, 0xAB9890 }, "vP", before_more, 0, { SAVE_ALL,0xa8,0xfb,0xff,0xff,0x48,0x81,0xec,0x58,0x05,0,0,0x48,0x8b,0xf1,0x45 } },
    { "paused-event", "luaext.paused", { 0x10A2220, 0x10A5BC0 }, "vPiu", before_more, 0, { 0x44,0x88,0x44,0x24,0x18,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0xac,
        0x24,0x08,0xfe,0xff,0xff,0x48,0x81,0xec,0xf8,0x02,0,0 } },
    { "locked-event", "luaext.locked", { 0xFFF010, 0x10029B0 }, "vPiw", before_more, 0, { 0x48,0x89,0x5c,0x24,0x18,0x89,0x54,0x24,0x10,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,
        0x48,0x8d,0xac,0x24,0x90,0xfb,0xff,0xff,0x48,0x81,0xec,0x70 } },
    { "share-event", "luaext.share", { 0xB02FF0, 0xB06990 }, "vPiwu", before_share, after_more, { 0x44,0x88,0x4c,0x24,0x20,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0xac,
        0x24,0xb8,0xf8,0xff,0xff,0x48,0x81,0xec,0x48,0x08,0,0 } },
    { "war-event", "luaext.war", { 0xB12C60, 0xB16600 }, "bpPw", 0, after_more, { 0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0xac,0x24,
        0x30,0xfd,0xff,0xff,0x48,0x81,0xec,0xd0,0x03,0,0,0x0f } },
    { "war-end-event", "luaext.war_end", { 0xB132D0, 0xB16C70 }, "vPw", before_more, 0, { 0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x56,0x41,0x57,0x48,0x8d,0xac,0x24,0x60,0xfd,0xff,0xff,0x48,
        0x81,0xec,0xa0,0x03,0,0,0x0f,0xb7,0xda,0x48,0x8b,0xf9 } },
    { "newspaper-event", "luaext.newspaper", { 0xE5BBF0, 0xE5F590 }, "vPu", before_more, 0, { 0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x48,0x08,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,
        0x41,0x57,0x48,0x8d,0xa8,0xc8,0xfa,0xff,0xff,0x48,0x81,0xec } },
    { "research-event", "luaext.research", { 0xF5E1F0, 0xF61B90 }, "vP", before_more, 0, { SAVE_ALL,0xb8,0xfc,0xff,0xff,0x48,0x81,0xec,0x48,0x04,0,0,0x0f,0x29,0xb4,0x24 } },
    { "island-event", "luaext.island", { 0x87D4F0, 0x880E40 }, "vPwwp", before_more, 0, { 0x4c,0x89,0x4c,0x24,0x20,0x66,0x44,0x89,0x44,0x24,0x18,0x66,0x89,0x54,0x24,0x10,0x55,0x53,0x56,0x57,
        0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0xac,0x24 } },
    { "notification-buttons", "luaext.command", { 0x773790, 0x777100 }, "pppP", before_command, 0, { 0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x18,
        0x48,0x89,0x54,0x24,0x10,0x57,0x48,0x83,0xec,0x50,0x48,0x8b,0xda,0x33,0xff,0x89,0x7c,0x24,0x20,0x48,0x8d,0x54 } },
    { "trigger-script", "luaext.script", { 0xA9C8C0, 0xAA0260 }, "vP", before_script, after_script, { 0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x56,
        0x41,0x57,0x48,0x8d,0xac,0x24,0x10,0xfe,0xff,0xff,0x48,0x81,0xec,0xf0,0x02,0,0,0x48,0x8b,0xf1,0x45,0x33,0xe4 } } };

static void fingerprint(int id, const Build* b) {
    static const uint8_t common[33] = {
        0x48,0x89,0x4c,0x24,0x08,0x53,0x56,0x57,0x41,0x56,0x41,0x57,0x48,0x81,0xec,0xa0,0,0,0,
        0x48,0x8b,0xfa,0x4c,0x8b,0xf1,0x33,0xdb,0x89,0x5c,0x24,0x40,0xff,0x15 };
    const uint32_t call = sites[id].call + (uint32_t)b->call;
    memcpy(expected[id], common, sizeof common);
    if (id == SELECTION) { expected[id][15] = 0x90; expected[id][30] = 0x30; }   /* smaller frame */
    memcpy(expected[id] + 33, &call, 4);
}
static uint32_t type_of(char c) {
    return c == 'v' ? NMB_VOID : c == 'b' ? NMB_BOOL : c == 'u' ? NMB_U8 : c == 'w' ? NMB_U16 : c == 'i' ? NMB_I32
         : c == 'q' ? NMB_U64 : c == 'f' ? NMB_F32 : NMB_POINTER;
}
/* The game sells a share in one function (in the table above) and buys it in this one, with the same arguments.
   It belongs to the group of the sale, both are there or none */
static const uint32_t buy_share[2] = { 0xB041D0, 0xB07B70 };
static const uint8_t buy_share_bytes[32] = { 0x85,0xd2,0x0f,0x88,0xe9,0x0b,0,0,0x48,0x89,0x5c,0x24,0x08,0x66,0x44,0x89,0x44,0x24,0x18,0x55,0x56,
    0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d };
static int __cdecl init(const NmbApi* api) {
    const NmbHostInfo* info;
    const Build* b = 0;
    int ok = 1;
    if (!api || api->version != NMB_ABI_VERSION || api->size < sizeof(NmbApi)) return 0;
    info = api->host_info();
    for (size_t k = 0; info && k < sizeof builds / sizeof *builds; ++k)
        if (!strcmp(info->executable_sha256, builds[k].sha256)) b = &builds[k];
    if (!b || !(groups[0] = api->begin_group("object-events"))) return 0;
    for (int id = SELECTED; ok && id < PYTHON_EVENTS; ++id) {
        NmbDetour d;
        fingerprint(id, b);
        memset(&d, 0, sizeof d);
        d.size = sizeof d;
        d.rva = sites[id].rva + b->shift;
        d.signature = NMB_GENERIC;
        d.permissions = NMB_SKIP;
        d.sha256 = b->sha256;
        d.bytes = expected[id];
        d.length = sizeof expected[id];
        d.id = sites[id].name;
        d.user = (void*)(intptr_t)id;
        d.layout.count = 2;
        d.layout.result = NMB_VOID;
        d.layout.args[0] = d.layout.args[1] = NMB_POINTER;
        d.before = before;
        d.pointers.read = UINT64_C(1) << 1;
        ok = api->add_detour(&d);
    }
    ok = api->submit_group(ok);
    for (int id = SELECTED; id < PYTHON_EVENTS; ++id) groups[id] = groups[0];
    /* One group each: if another module needs the same place, only that event is missing */
    for (int k = 0; k < (int)(sizeof hooks / sizeof *hooks); ++k) {
        const Hook* const h = &hooks[k];
        const int id = PYTHON_EVENTS + k;
        NmbDetour d;
        if (!(groups[id] = api->begin_group(h->group))) continue;
        memset(&d, 0, sizeof d);
        d.size = sizeof d;
        d.rva = h->rva[b != builds];
        d.signature = NMB_GENERIC;
        d.sha256 = b->sha256;
        d.bytes = h->bytes;
        d.length = sizeof h->bytes;
        d.id = h->name;
        d.user = (void*)(intptr_t)id;
        d.layout.result = type_of(h->types[0]);
        for (const char* t = h->types + 1; *t; ++t) {
            if (*t == 'P') d.pointers.read |= UINT64_C(1) << d.layout.count;
            d.layout.args[d.layout.count++] = type_of(*t);
        }
        d.before = h->before;
        d.after = h->after;
        int added = api->add_detour(&d);
        if (added && id == SHARE) {      /* both places tell the same event */
            d.rva = buy_share[b != builds];
            d.bytes = buy_share_bytes;
            d.id = "luaext.share_buy";
            added = api->add_detour(&d);
        }
        if (api->submit_group(added)) ok = 1;
        else groups[id] = 0;
    }
    if (ok) host = api;
    return ok;
}
__declspec(dllexport) const NmbModule* __cdecl NativeModDescribe(void) {
    static const NmbModule module = { sizeof(NmbModule), NMB_ABI_VERSION, NMB_ABI_VERSION, 0,
                                      "serp.luaext", "0.17.1", init };
    return &module;
}
static int active(int id) { return host && groups[id] && host->group_status(groups[id]) == NMB_GROUP_ACTIVE; }

/* ---------- changing trade routes ----------
   Layouts and contracts: Native/Documentation/reverse-engineering/notification-cursor-traderoute-20261229.md.
   The same steps as in the game's own code for its traders: copy the route, change the copy, let it replace the
   original. All computers do this in the same tick, so nothing here may depend on the own player or screen.
   The game checks neither owner nor amounts at this level. Everything is checked before the first change. */
enum { ROUTE_CREATE, ROUTE_COPY, ROUTE_ADD_STATION, ROUTE_DROP_STATION, ROUTE_ADD_GOOD, ROUTE_CLEAR_GOODS, ROUTE_FREE_ID,
       ROUTE_REPLACE, ROUTE_REMOVE, ROUTE_RENAME, ROUTE_ADD_SHIP, ROUTE_DROP_SHIP, ROUTE_CHECK_SHIP, ROUTE_CLIFF, ROUTE_NEW, ROUTE_CALLS };
typedef uint8_t* (__fastcall* RouteCreate)(const uint8_t*, uint16_t, uint16_t, uint32_t);
typedef uint8_t* (__fastcall* RouteCopy)(void*, const uint8_t*);
typedef uint8_t* (__fastcall* RouteAddStation)(uint8_t*, uint16_t);
typedef uint8_t* (__fastcall* RouteAddGood)(uint8_t*, uint32_t, uint8_t, uint32_t);
typedef void (__fastcall* RouteNumber)(const uint8_t*, uint32_t);      /* drop station, free number, remove route */
typedef void (__fastcall* RouteClear)(uint8_t*);
typedef void (__fastcall* RouteReplace)(const uint8_t*, uint32_t, uint8_t*, uint8_t);
typedef uint8_t (__fastcall* RouteRename)(uint8_t*, uint8_t*);
typedef void (__fastcall* RouteShip)(uint8_t*, uint64_t);
typedef void* (__fastcall* RouteCheckShip)(const uint8_t*, uint8_t*, const uint8_t*, uint16_t, uint8_t);
typedef uint8_t (__fastcall* RouteCliff)(const uint8_t*);
typedef void* (__fastcall* GameNew)(size_t);
typedef void* (__fastcall* Delete)(void*, uint32_t);

/* Why a request is refused, told to Lua as a number. Keep in step with ROUTE_REASONS in serp_luaext.lua */
enum { NO_ROUTE = 1, NOT_A_PLAYERS, NO_TYPE, NO_STATION, OTHER_ISLAND, NO_ISLAND, NO_GOOD, GOOD_NOT_ALLOWED, WRONG_AMOUNT, WRONG_SLOT,
       SLOT_TWICE, NO_SHIP, NOT_THE_OWNERS, SHIP_NOT_ALLOWED, SHIP_BUSY, STATION_TWICE };
enum { DO_SET = 1, DO_CREATE, DO_REMOVE, ONLY_CHECK = 4, HAS_STATIONS = 1, HAS_SHIPS = 2, HAS_NAME = 4, KEEP = 2, MAX_STATIONS = 64, MAX_SHIPS = 256,
       MAX_NAME = 64, ROUTE_SIZE = 0x15B0, CHARTER = 1, PRODUCT = 790, VEHICLE = 364, ROUTE_SETTINGS = 443, SETTINGS_ASSET = 140011 };
typedef struct RouteGood { int64_t guid, amount, loading, slot; } RouteGood;               /* amount -1: the usual one */
typedef struct RouteStation { int64_t id, area, full, empty, overboard, goods; } RouteStation;   /* id -1: new, flags 2 and goods -1: as before */
typedef struct RouteRequest { int64_t action, id, type, owner, has, stations, ships, name; } RouteRequest;

static int route_calls(const uint8_t* const** calls) {
    static const uint32_t places[2][ROUTE_CALLS] = {
        { 0x84AB40, 0xFEBBD0, 0xFECC00, 0xFECDB0, 0xFF2870, 0xE61970, 0x96390, 0x84B240, 0x84BEE0, 0xFEE800,
          0xFED000, 0xFED350, 0x84E060, 0xFF08B0, 0x43D2088 },
        { 0x84E490, 0xFEF570, 0xFF05A0, 0xFF0750, 0xFF6210, 0xE65310, 0x96390, 0x84EB90, 0x84F830, 0xFF21A0,
          0xFF09A0, 0xFF0CF0, 0x8519B0, 0xFF4250, 0x43D5968 } };
    static const uint8_t* at[ROUTE_CALLS];
    const int program = known_host();
    if (program == UNKNOWN) return 0;
    if (program == TEST) {
        *calls = (const uint8_t* const*)(void*)GetProcAddress(GetModuleHandleW(L"host.dll"), "host_route_calls");
        return *calls != 0;
    }
    /* no check of their code: the build is known, and hooks of other modules must keep working */
    for (int k = 0; k < ROUTE_CALLS; ++k) at[k] = (const uint8_t*)GetModuleHandleW(NULL) + places[program == STEAM][k];
    *calls = at;
    return 1;
}
#define ROUTE_CALL(type, id) ((type)(uintptr_t)calls[id])

/* The route with this number, or with id < 0 the one that has the ship. status as in find_object */
static uint8_t* find_route(const Game* g, int64_t id, uint64_t ship, int* status) {
    const uint8_t *const head = ptr(g->routes + 0x88), *node;
    int n = 0;
    *status = INCONSISTENT;
    if (!head) return 0;
    for (node = ptr(head); node != head; node = ptr(node)) {
        const uint8_t *const route = ptr(node + 0x18), *ships;
        int64_t count;
        if (++n > MAX_LIST) return 0;
        if (!route) continue;
        if (ptr(route) != g->types[ROUTE] || (count = entries(route + 0x50, 8, &ships)) < 0) return 0;
        if (id >= 0) { if (u32(route + 0xC) == (uint64_t)id) { *status = OK; return (uint8_t*)(uintptr_t)route; } }
        else for (int64_t k = 0; k < count; ++k) if (u64(ships + k * 8) == ship) { *status = OK; return (uint8_t*)(uintptr_t)route; }
    }
    *status = FAILED;
    return 0;
}
static int is_island(const Game* g, int64_t area) {
    if (area < 0x2000 || area > 0xFFFF) return 0;
    for (int k = 0; k < SLOTS; ++k) {
        const uint8_t *const session = ptr(g->sessions + 0x48 + k * 8), *manager, *e;
        int64_t n;
        if (!ready(session) || u16(session + 0xC) != (area & 0x3F) || !(manager = ptr(session + 0x208))) continue;
        for (n = entries(manager + 0x58, 16, &e); n > 0; --n, e += 16) if (u16(e) == area && ptr(e + 8)) return 1;
    }
    return 0;
}
static int listed_guid(const uint8_t* vector, uint32_t guid) {     /* 1 or 0, -1: the list is empty */
    const uint8_t* e;
    const int64_t n = entries(vector, 4, &e);
    for (int64_t k = 0; k < n; ++k) if (u32(e + k * 4) == guid) return 1;
    return n > 0 ? 0 : -1;
}
/* The game's limits for one kind of route: 0x68 bytes, kind, +8 smallest, +0xC largest, +0x10 usual amount, +0x14 slots, +0x20 only these goods */
static const uint8_t* route_limits(const Game* g, uint16_t type) {
    const uint8_t* e;
    for (int64_t n = entries(g->routes + 0x60, 0x68, &e); n > 0; --n, e += 0x68) if (u16(e) == type) return e;
    return 0;
}
static int good_allowed(const Game* g, uint16_t type, uint32_t guid) {
    const uint8_t *const own = route_limits(g, type), *const settings_asset = find_asset(g, SETTINGS_ASSET), *settings;
    const int found = listed_guid(own + 0x20, guid);
    if (found >= 0) return found;
    for (uint16_t other = 0; other < 4; ++other) {                 /* oil and mail have routes of their own */
        const uint8_t* const limits = other != type ? route_limits(g, other) : 0;
        if (limits && listed_guid(limits + 0x20, guid) == 1) return 0;
    }
    settings = settings_asset ? property(settings_asset, ROUTE_SETTINGS) : 0;
    return settings && settings != NO_LIST && listed_guid(settings + type * 0x98 + 0x38, guid) != 1;
}
static uint8_t* station_of(const uint8_t* route, int64_t id) {
    const uint8_t* e;
    for (int64_t n = entries(route + 0x38, 8, &e); n > 0; --n, e += 8) if (ptr(e) && u32(ptr(e) + 0xC) == (uint64_t)id) return (uint8_t*)(uintptr_t)ptr(e);
    return 0;
}
/* 0, or why these stations are refused */
static int check_stations(const Game* g, const uint8_t* route, uint16_t type, const uint8_t* p, int64_t count) {
    const uint8_t* const limits = route_limits(g, type);
    int64_t ids[MAX_STATIONS];
    for (int64_t k = 0; k < count; ++k) {
        RouteStation s;
        const uint8_t* first;
        memcpy(&s, p, sizeof s); p += sizeof s;
        ids[k] = s.id;
        if (s.id >= 0) {
            const uint8_t* const old = route ? station_of(route, s.id) : 0;
            if (!old) return NO_STATION;
            if (s.area >= 0 && s.area != u16(old + 0x10)) return OTHER_ISLAND;
            for (int64_t m = 0; m < k; ++m) if (ids[m] == s.id) return STATION_TWICE;
        } else if (!is_island(g, s.area)) return NO_ISLAND;
        first = p;
        for (int64_t m = 0; m < s.goods; ++m) {
            RouteGood w;
            const uint8_t* asset;
            memcpy(&w, p, sizeof w); p += sizeof w;
            if (!(asset = find_asset(g, (int32_t)w.guid)) || !is_asset(g, asset, (int32_t)w.guid) || !property(asset, PRODUCT)
                || property(asset, PRODUCT) == NO_LIST) return NO_GOOD;
            if (!good_allowed(g, type, (uint32_t)w.guid)) return GOOD_NOT_ALLOWED;
            if (w.amount != -1 && (w.amount < (int32_t)u32(limits + 8) || w.amount > (int32_t)u32(limits + 0xC))) return WRONG_AMOUNT;
            if (w.slot < 0 || w.slot >= (int32_t)u32(limits + 0x14)) return WRONG_SLOT;
            for (int64_t q = 0; q < m; ++q) {
                RouteGood b;
                memcpy(&b, first + q * sizeof b, sizeof b);
                if (b.slot == w.slot && b.loading == w.loading) return SLOT_TWICE;
            }
        }
    }
    return 0;
}
static void set_flag(uint8_t* at, int64_t v) { if (v != KEEP) *at = v != 0; }
static void put_goods(const uint8_t* const* calls, uint8_t* station, const uint8_t* p, int64_t count) {
    const uint8_t* e;
    const int64_t old = entries(station + 0x18, 8, &e);
    int same = old == count;
    RouteGood w;
    for (int64_t k = 0; same && k < count; ++k) {
        const uint8_t* const good = ptr(e + k * 8);
        memcpy(&w, p + k * sizeof w, sizeof w);
        same = u32(good + 0x10) == (uint32_t)w.guid && (good[0x14] != 0) == (w.loading != 0) && u32(good + 0x1C) == (uint32_t)w.slot && w.amount != -1;
    }
    if (!same) {
        for (int64_t k = 0; k < old; ++k) ROUTE_CALL(RouteNumber, ROUTE_FREE_ID)(ptr(station + 0x50), u32(ptr(e + k * 8) + 8));
        ROUTE_CALL(RouteClear, ROUTE_CLEAR_GOODS)(station + 0x18);
    }
    for (int64_t k = 0; k < count; ++k) {
        const uint8_t* good;
        uint32_t amount;
        memcpy(&w, p + k * sizeof w, sizeof w);
        if (same) good = ptr(ptr(station + 0x18) + k * 8);     /* only the amounts differ, as after the slider of the menu */
        else good = ROUTE_CALL(RouteAddGood, ROUTE_ADD_GOOD)(station, (uint32_t)w.guid, w.loading != 0, (uint32_t)w.slot);
        amount = (uint32_t)w.amount;
        if (w.amount != -1) memcpy((uint8_t*)(uintptr_t)good + 0x18, &amount, 4);
    }
}
static void put_stations(const uint8_t* const* calls, uint8_t* route, const uint8_t* p, int64_t count) {
    uint8_t* order[MAX_STATIONS];
    const uint8_t *e, *q = p;
    int64_t n = entries(route + 0x38, 8, &e);
    RouteStation s;
    for (int64_t k = n - 1; k >= 0; --k) {                     /* stations that are not wanted any more */
        const uint32_t id = u32(ptr(ptr(route + 0x38) + k * 8) + 0xC);
        int kept = 0;
        q = p;
        for (int64_t m = 0; m < count; ++m) {
            memcpy(&s, q, sizeof s);
            if (s.id == id) kept = 1;
            q += sizeof s + (s.goods > 0 ? s.goods : 0) * sizeof(RouteGood);
        }
        if (!kept) ROUTE_CALL(RouteNumber, ROUTE_DROP_STATION)(route, id);
    }
    /* a kept station must be looked up before new ones are added: these may get a number that has just become free */
    q = p;
    for (int64_t k = 0; k < count; ++k) {
        memcpy(&s, q, sizeof s);
        order[k] = s.id >= 0 ? station_of(route, s.id) : 0;
        q += sizeof s + (s.goods > 0 ? s.goods : 0) * sizeof(RouteGood);
    }
    q = p;
    for (int64_t k = 0; k < count; ++k) {
        memcpy(&s, q, sizeof s); q += sizeof s;
        if (!order[k]) order[k] = ROUTE_CALL(RouteAddStation, ROUTE_ADD_STATION)(route, (uint16_t)s.area);
        set_flag(order[k] + 0x4A, s.full); set_flag(order[k] + 0x4B, s.empty); set_flag(order[k] + 0x49, s.overboard);
        if (s.goods >= 0) { put_goods(calls, order[k], q, s.goods); q += s.goods * sizeof(RouteGood); }
    }
    n = entries(route + 0x38, 8, &e);
    if (n == count) memcpy((uint8_t*)(uintptr_t)e, order, (size_t)count * 8);     /* the same pointers in the wanted order */
}
static int has_ship(const uint8_t* route, uint64_t number) {
    const uint8_t* e;
    for (int64_t n = entries(route + 0x50, 8, &e); n > 0; --n, e += 8) if (u64(e) == number) return 1;
    return 0;
}
/* 0, or why the ship is refused. number: the lasting one. other: the route it is on now, 0 if none.
   object: 0 if it is on this route already and nothing is to do */
static int check_ship(const Game* g, uint64_t oid, uint16_t owner, const uint8_t* route, uint64_t* number, uint8_t** other,
                      const uint8_t** object, int* status) {
    *other = 0;
    if (!(*object = find_object(g, oid, status))) {
        if (*status != FAILED) return 0;
        *status = OK;
        return NO_SHIP;
    }
    *number = ship_number(g, *object, status);
    if (*status != OK) return 0;
    if (!*number) return NO_SHIP;
    if (route && has_ship(route, *number)) { *object = 0; return 0; }
    if (u16(*object + 0xC) != owner) return NOT_THE_OWNERS;
    *other = find_route(g, -1, *number, status);
    if (*status == FAILED) *status = OK;
    if (*other && (u32(*other + 0x84) || u16(*other + 8) == CHARTER)) return SHIP_BUSY;
    return 0;
}
/* The request lies in input. answer: number of the route, or with FAILED the reason */
static int change_route(int64_t* answer) {
    const uint8_t *p = (const uint8_t*)input, *const end = p + input_size, *stations, *ships, *e;
    const uint8_t* const* calls;
    const uint8_t* objects_of[MAX_SHIPS];
    uint8_t *route = 0, *copy = 0, *others[MAX_SHIPS];
    uint64_t wanted_ships[MAX_SHIPS], numbers[MAX_SHIPS], old_ships[MAX_SHIPS];
    wchar_t name[MAX_NAME];
    int name_size = 0, status, reason = 0, only_check;
    int64_t old_count = 0, area = -1;
    uint16_t owner, type;
    RouteRequest q;
    Game g;
    *answer = 0;
    if ((size_t)(end - p) < sizeof q) return BAD_CALL;
    memcpy(&q, p, sizeof q); p += sizeof q;
    only_check = q.action > ONLY_CHECK;                /* the caller wants to know at once what is wrong */
    if (only_check) q.action -= ONLY_CHECK;
    if (q.action < DO_SET || q.action > DO_REMOVE || q.stations < 0 || q.stations > MAX_STATIONS || q.ships < 0 || q.ships > MAX_SHIPS
        || q.name < 0 || q.name > MAX_NAME * 3 || ((q.has & HAS_STATIONS) != 0) != (q.stations > 0)) return BAD_CALL;
    stations = p;
    for (int64_t k = 0; k < q.stations; ++k) {
        RouteStation s;
        if ((size_t)(end - p) < sizeof s) return BAD_CALL;
        memcpy(&s, p, sizeof s); p += sizeof s;
        if (s.goods < -1 || s.goods > (int64_t)((size_t)(end - p) / sizeof(RouteGood))) return BAD_CALL;
        if (s.goods > 0) p += s.goods * sizeof(RouteGood);
    }
    ships = p;
    if ((size_t)(end - p) != (size_t)(q.ships * 8 + q.name)) return BAD_CALL;
    memcpy(wanted_ships, ships, (size_t)q.ships * 8);
    if (q.name && !(name_size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char*)ships + q.ships * 8, (int)q.name, name, MAX_NAME))) return BAD_CALL;
    if (!find_game(&g) || !g.append || !route_calls(&calls)) return BAD_CALL;
    if (!script_thread(&g)) return WRONG_THREAD;
    if (!g.sessions || !g.routes || !g.assets) return NOT_LOADED;
    if (ptr(g.assets) != g.types[ASSETS]) return INCONSISTENT;

    /* 1. checks */
    if (q.action != DO_CREATE) {
        if (q.id < 0 || q.id > INT32_MAX) return BAD_CALL;
        route = find_route(&g, q.id, 0, &status);
        if (!route) { *answer = NO_ROUTE; return status; }
        owner = u16(route + 0x82); type = u16(route + 8);
        /* others belong to quests, traders or charter routes, whose owner keeps their number */
        if (u32(route + 0x84) || type == CHARTER) { *answer = NOT_A_PLAYERS; return FAILED; }
        if ((old_count = entries(route + 0x50, 8, &e)) < 0 || old_count > MAX_SHIPS || entries(route + 0x38, 8, &e) > MAX_STATIONS) return INCONSISTENT;
        memcpy(old_ships, ptr(route + 0x50), (size_t)old_count * 8);
        if (entries(route + 0x38, 8, &e) > 0) area = u16(ptr(e) + 0x10);
    } else {
        if (q.owner < 0 || q.owner >= PARTICIPANTS || q.type < 0 || q.type > 3 || q.type == CHARTER || !q.stations) return BAD_CALL;
        owner = (uint16_t)q.owner; type = (uint16_t)q.type;
    }
    if (q.action != DO_REMOVE) {
        const uint8_t* const limits = route_limits(&g, type);
        if (!limits) { *answer = NO_TYPE; return FAILED; }
        if ((reason = check_stations(&g, route, type, stations, q.stations)) != 0) { *answer = reason; return FAILED; }
        for (int64_t k = 0; k < q.ships; ++k) {
            status = OK;
            others[k] = 0; objects_of[k] = 0;
            for (int64_t m = 0; m < k; ++m) if (wanted_ships[m] == wanted_ships[k]) return BAD_CALL;
            reason = check_ship(&g, wanted_ships[k], owner, route, &numbers[k], &others[k], &objects_of[k], &status);
            if (status != OK) return status;
            if (reason) { *answer = reason; return FAILED; }
        }
        if ((q.has & HAS_SHIPS) && (status = look_units(&g)) != OK) return status;
        if (area < 0) { RouteStation s; memcpy(&s, stations, sizeof s); area = q.stations ? s.area : -1; }
    }
    if (only_check) return OK;
    /* The game reads the session of the running script in some places. It must be the same one everywhere. */
    if ((status = enter_context(owner, is_island(&g, area) ? area : -1)) != OK) return status;
    __try {
        if (q.action == DO_REMOVE) { ROUTE_CALL(RouteNumber, ROUTE_REMOVE)(g.routes, (uint32_t)q.id); *answer = q.id; return OK; }

        /* 2. the new stations, in a copy */
        if (q.action == DO_CREATE) {
            route = ROUTE_CALL(RouteCreate, ROUTE_CREATE)(g.routes, type, owner, 0);
            if (!route) return INCONSISTENT;
            q.id = u32(route + 0xC);
        }
        if (q.stations) {
            void* const memory = ROUTE_CALL(GameNew, ROUTE_NEW)(ROUTE_SIZE);
            if (!memory) return NO_MEMORY;
            copy = ROUTE_CALL(RouteCopy, ROUTE_COPY)(memory, route);
            put_stations(calls, copy, stations, q.stations);
        }
        /* 3. ships: the same questions as in the menu. They depend on the stations, so they come only now. */
        for (int64_t k = 0; k < q.ships && !reason; ++k) {
            uint8_t no[8] = {0};
            if (!objects_of[k]) continue;
            ROUTE_CALL(RouteCheckShip, ROUTE_CHECK_SHIP)(g.routes, no, objects_of[k], type, ROUTE_CALL(RouteCliff, ROUTE_CLIFF)(copy ? copy : route));
            if (no[5] || no[7]) reason = SHIP_NOT_ALLOWED;
            else if (no[1] || no[2]) reason = SHIP_BUSY;
        }
        if (reason) {                                          /* as if nothing had happened */
            if (copy) ((Delete)(uintptr_t)ptr(ptr(copy) + 8))(copy, 1);
            if (q.action == DO_CREATE) ROUTE_CALL(RouteNumber, ROUTE_REMOVE)(g.routes, (uint32_t)q.id);
            *answer = reason;
            return FAILED;
        }
        if (q.has & HAS_NAME) {
            uint8_t text[32] = {0};                            /* an empty string of the game, which frees it as well */
            const uint64_t room = 7;
            memcpy(text + 0x18, &room, 8);
            if (name_size) g.append(text, name, (uint64_t)name_size);
            ROUTE_CALL(RouteRename, ROUTE_RENAME)(copy ? copy : route, text);
        }
        /* 4. in the game */
        if (copy) {
            ROUTE_CALL(RouteReplace, ROUTE_REPLACE)(g.routes, (uint32_t)q.id, copy, 0);     /* takes the copy, frees the old route */
            route = copy;
        }
        if (q.has & HAS_SHIPS) {
            for (int64_t k = 0; k < old_count; ++k) {
                int kept = !unit_of(old_ships[k]);             /* on its way between two sessions: the caller could not name it */
                for (int64_t m = 0; m < q.ships; ++m) kept |= numbers[m] == old_ships[k];
                if (!kept) ROUTE_CALL(RouteShip, ROUTE_DROP_SHIP)(route, old_ships[k]);
            }
            for (int64_t k = 0; k < q.ships; ++k) {
                if (!objects_of[k]) continue;
                if (others[k]) ROUTE_CALL(RouteShip, ROUTE_DROP_SHIP)(others[k], numbers[k]);
                ROUTE_CALL(RouteShip, ROUTE_ADD_SHIP)(route, numbers[k]);
            }
        }
        *answer = q.id;
        return OK;
    } __finally { leave_context(); }
}

/* ---------- creating buildings and units ----------
   The game's own functions, called on every computer in the same tick. Addresses, flags and the switches of the
   placement check: Native/Documentation/reverse-engineering/object-spawning-20261230.md */
enum { UNIT_PLACE, UNIT_CREATE, BUILD, PLACE_CHECK, LOOK_FILE, FOOTPRINT, PLACE_DEFAULTS, TO_GRID, UNIQUE_CHECK, MODULE_CHECK, SLOT_NEAR, HEIGHT_AT,
       FOOTPRINTS, SPAWN_CALLS };
typedef struct Around { float x, z, least, most; uint32_t unused[2]; const void *condition, *toward; uint32_t index, count; } Around;
typedef uint8_t (__fastcall* UnitPlace)(uint32_t, uint32_t, uint16_t, const Around*, float*);
typedef uint8_t* (__fastcall* UnitCreate)(uint32_t, uint32_t, uint16_t, const Around*, uint8_t);
typedef uint8_t* (__fastcall* BuildObject)(const uint8_t*, uint32_t, const uint32_t*, uint16_t, const float*, float, uint64_t, uint32_t, uint16_t,
                                           uint64_t, uint64_t);
typedef int (__fastcall* PlaceCheck)(uint8_t*, float*, float*);                    /* 0: it fits */
typedef void* (__fastcall* LookFile)(void*, uint32_t, uint64_t);
typedef const uint8_t* (__fastcall* Footprint)(const uint8_t*, const void*);
typedef void (__fastcall* PlaceDefaults)(uint8_t*, const uint8_t*, const uint8_t*);
typedef void (__fastcall* ToGrid)(float*, float, const uint8_t*);
typedef uint8_t (__fastcall* UniqueCheck)(uint32_t, uint16_t, uint64_t);           /* reads the participant of the thread */
typedef int (__fastcall* ModuleCheck)(const void*, uint32_t, uint8_t);
typedef const uint8_t* (__fastcall* SlotNear)(const uint8_t*, const float*, uint32_t, uint64_t, uint64_t, uint16_t);   /* the fourth is not used, the fifth is the building on the slot */
typedef float (__fastcall* HeightAt)(const uint8_t*, float, float);
typedef void* (__fastcall* Component)(const uint8_t*, uint32_t, uint8_t);          /* fourth entry of an object's class table */

/* Keep these in step with SPAWN_REASONS and CHECKS in serp_luaext.lua */
enum { NOT_PLACEABLE = 1, OFF_MAP, NO_FREE_PLACE, NOT_ON_ISLAND, FOREIGN_ISLAND, NO_ROOM, NO_SLOT, AT_LIMIT, NEEDS_MAIN, WRONG_MAIN, NOT_A_MODULE,
       NO_VARIATION, REFUSED, ONLY_BUILDINGS };
enum { CHECK_ISLAND = 1, CHECK_OWNER = 2, CHECK_GROUND = 4, CHECK_UNIQUE = 8, CHECK_MODULE = 16, CHECK_OBJECTS = 32, CHECK_ALL = 63 };
enum { BUILDING = 276, MODULE = 277, OWNS_MODULES = 291, BRIDGE = 275, STREET = 363, SLOT = 297, LOOKS = 345, WALKING = 367, LIMITS = 278,
       STANDS = 0x21,                    /* states of an object that count as standing there, as in the game */
       FORCED = 4, FREE_OF_COST = 8 };
typedef struct SpawnRequest { int64_t only_check, guid, session, x, z, owner, radius, quarter, variation, main, checks; } SpawnRequest;   /* x, z, radius: bits */

static int spawn_calls(const uint8_t* const** calls) {
    static const uint32_t places[2][SPAWN_CALLS] = {
        { 0xCB57B0, 0xCB53F0, 0x8C04E0, 0xB18680, 0xCA2740, 0xCA2470, 0xB1D560, 0xB198C0, 0xE54FB0, 0x108AA60, 0x269BE0, 0x116A400, 0x62D1C18 },
        { 0xCB9150, 0xCB8D90, 0x8C3E30, 0xB1C020, 0xCA60E0, 0xCA5E10, 0xB20F00, 0xB1D260, 0xE58950, 0x108E400, 0x26CED0, 0x116DDA0, 0x62D6EF8 } };
    static const uint8_t* at[SPAWN_CALLS];
    const int program = known_host();
    if (program == UNKNOWN) return 0;
    if (program == TEST) {
        *calls = (const uint8_t* const*)(void*)GetProcAddress(GetModuleHandleW(L"host.dll"), "host_spawn_calls");
        return *calls != 0;
    }
    /* as in route_calls: no check of their code */
    for (int k = 0; k < SPAWN_CALLS; ++k) at[k] = (const uint8_t*)GetModuleHandleW(NULL) + places[program == STEAM][k];
    *calls = at;
    return 1;
}
#define SPAWN_CALL(type, id) ((type)(uintptr_t)calls[id])

/* The area word below a position. Blocks of 16 x 16 tiles, either all the same or with a list of their own. */
static uint16_t area_at(const uint8_t* map, int32_t x, int32_t z) {
    const uint8_t* const block = ptr(map + 0x108) + ((int64_t)(z >> 4) * (int32_t)u32(map + 0xFC) + (x >> 4)) * 16;
    const uint8_t* const own = ptr(block + 8);
    return own ? u16(own + ((z & 15) * 16 + (x & 15)) * 2) : u16(block);
}
static int owner_of(const uint8_t* map, uint16_t area) {          /* -1: nobody or no such area */
    const uint8_t *const head = ptr(map + 0x128), *node;
    int n = 0;
    if (head) for (node = ptr(head); node != head && ++n <= MAX_AREAS; node = ptr(node))
        if (u16(node + 0x10) == area) return (int16_t)u16(node + 0x18 + 0x4E);
    return -1;
}
static int has(const uint8_t* asset, int id) { const uint8_t* const p = property(asset, id); return p && p != NO_LIST; }

/* For buildings with a limit the game also looks for the same building on the island, whoever owns it.
   1: there is one, 0: none, below 0: why that cannot be said */
static int same_on_island(const uint8_t* session, uint16_t area, const uint8_t* asset, uint32_t guid) {
    const uint8_t *const limits = property(asset, LIMITS), *e;
    const Filter f = { 0, area, STANDS, 1, 0, 0, 0 };
    const Lists l = { &guid, 0, 0, 0 };
    unsigned steps = 0;
    int limited = 0, status, found;
    if (!limits || limits == NO_LIST) return 0;
    for (int64_t n = entries(limits + 0x10, 4, &e); n > 0; --n, e += 4) if (u16(e) && u16(e + 2)) limited = 1;
    if (!limited) return 0;
    object_count = 0;
    status = read_session(session, &f, &l, &steps);
    found = object_count != 0;
    object_count = 0;
    return status == OK ? found : status;
}
/* Runs in the context of the owner. Finds out where the building goes. 0, a reason or a status below 0. at: x, height, z */
static int place_building(const Game* g, const uint8_t* const* calls, const SpawnRequest* q, const uint8_t* session, const uint8_t* asset,
                          float* at, float* rotation) {
    static const float quarters[4] = { 0.0f, 1.57079637f, 3.14159274f, 4.71238899f };      /* the game's own numbers */
    const uint8_t *const map = ptr(session + 0x208), *const slot = property(asset, SLOT), *const looks = property(asset, LOOKS), *shape, *heights, *e;
    const uint8_t* const store = ptr(calls[FOOTPRINTS]);
    const uint32_t guid = (uint32_t)q->guid;
    uint64_t file[2] = {0};
    __declspec(align(16)) uint8_t block[0x60] = {0};
    const float far_away = FLT_MAX;
    const uint32_t one = 1;
    float flat[2], radius;
    uint16_t area;
    if (!store || !looks || looks == NO_LIST || q->variation >= entries(looks + 0x18, 8, &e)) return NO_VARIATION;
    SPAWN_CALL(LookFile, LOOK_FILE)(file, guid, (uint64_t)q->variation << 32);
    if (!file[1]) return NO_VARIATION;
    shape = SPAWN_CALL(Footprint, FOOTPRINT)(store - 0x48, file);
    if (!shape) return NO_VARIATION;
    flat[0] = at[0]; flat[1] = at[2];
    *rotation = quarters[q->quarter];
    memcpy(&radius, &q->radius, 4);

    /* the same block as in the game's BuildGameObject, then the switches */
    memcpy(block, rotation, 4); memcpy(block + 8, &shape, 8);
    block[0x14] = 1; memcpy(block + 0x20, &far_away, 4); memcpy(block + 0x30, flat, 8);
    block[0x3C] = block[0x3D] = block[0x3E] = 1; block[0x41] = block[0x44] = block[0x45] = 1; memcpy(block + 0x58, &one, 4);
    SPAWN_CALL(PlaceDefaults, PLACE_DEFAULTS)(block, asset, shape);
    memcpy(block + 0x38, &radius, 4);
    if (!(q->checks & CHECK_ISLAND)) block[0x41] = block[0x44] = block[0x45] = 0;
    if (!(q->checks & CHECK_OWNER)) block[0x44] = block[0x45] = 0;
    if (!(q->checks & CHECK_GROUND)) block[0x3C] = block[0x3D] = block[0x3F] = 0;

    area = area_at(map, (int32_t)flat[0], (int32_t)flat[1]);
    if (radius == 0.0f || (slot != NO_LIST && slot && slot[0x10])) {       /* only to name the reason, or because slots are not asked below */
        if (block[0x41] && (area < 0x2000 || !(area & 0x3F))) return NOT_ON_ISLAND;
        if (block[0x45] && owner_of(map, area) != q->owner) return FOREIGN_ISLAND;
    }
    heights = ptr(session + 0x430) ? ptr(ptr(session + 0x430) + 0x78) : 0;
#define SET_HEIGHT() do { at[0] = flat[0]; at[2] = flat[1]; at[1] = 0.0f; \
        if (heights && flat[0] < (float)((int32_t)u32(heights) / 2) && flat[1] < (float)((int32_t)u32(heights + 8) / 2)) \
            at[1] = SPAWN_CALL(HeightAt, HEIGHT_AT)(heights, flat[0], flat[1]); \
        if (!(at[1] > 0.0f)) at[1] = 0.0f; } while (0)
    SET_HEIGHT();
    if (slot && slot != NO_LIST && slot[0x10] && (q->checks & CHECK_GROUND)) {
        /* mines and the like: the free slot within 5 tiles gives place and direction, as in the game */
        const int island_owner = owner_of(map, area);
        const uint8_t* const found = SPAWN_CALL(SlotNear, SLOT_NEAR)(ptr(session + 0x408), at, guid, 0, 0, (uint16_t)(int16_t)island_owner);
        if (!found) return NO_SLOT;
        memcpy(at, found + 0x40, 12);
        memcpy(rotation, found + 0x4C, 4);
        flat[0] = at[0]; flat[1] = at[2];
    } else {
        if (!(q->checks & CHECK_OBJECTS)) SPAWN_CALL(ToGrid, TO_GRID)(flat, *rotation, shape + 0x80);
        else {
            if (SPAWN_CALL(PlaceCheck, PLACE_CHECK)(block, flat, (float*)(void*)block)) return NO_ROOM;
            memcpy(rotation, block, 4);
        }
        if (!(flat[0] >= 0.0f && flat[1] >= 0.0f && flat[0] < (float)(int32_t)u32(map + 0xF8) && flat[1] < (float)(int32_t)u32(map + 0x100))) return OFF_MAP;
        SET_HEIGHT();
    }
#undef SET_HEIGHT
    area = area_at(map, (int32_t)flat[0], (int32_t)flat[1]);
    if (q->checks & CHECK_UNIQUE) {
        const int same = same_on_island(session, area, asset, guid);
        if (same < 0) return same;
        if (same || !SPAWN_CALL(UniqueCheck, UNIQUE_CHECK)(guid, area, 0)) return AT_LIMIT;
    }
    if (q->main) {
        int status;
        const uint8_t* const main = find_object(g, (uint64_t)q->main, &status);
        const void* modules;
        if (!has(asset, MODULE)) return NOT_A_MODULE;
        if (!main && status != FAILED) return status;                      /* "locked" is not "does not exist" */
        if (!main || !(u32(main + 0x58) & STANDS) || !ptr(main + 0x18) || !has(ptr(main + 0x18), OWNS_MODULES) || (uint16_t)((uint64_t)q->main >> 32) != area) return WRONG_MAIN;
        modules = ((Component)(uintptr_t)ptr(ptr(main) + 0x18))(main, OWNS_MODULES, 1);
        if (!modules) return WRONG_MAIN;
        if ((q->checks & CHECK_MODULE) && !SPAWN_CALL(ModuleCheck, MODULE_CHECK)(modules, guid, 0)) return WRONG_MAIN;
    } else if ((q->checks & CHECK_MODULE) && has(asset, MODULE)) return NEEDS_MAIN;
    return 0;
}
/* The request was sent with ext_write. answer: the OID, or the reason if the status is FAILED */
static int spawn(int64_t* answer) {
    const uint8_t *session = 0, *map, *asset, *object;
    const uint8_t* const* calls;
    float at[3] = {0}, rotation = 0, radius;
    int building, reason, status;
    SpawnRequest q;
    Game g;
    *answer = 0;
    if (input_size != sizeof q) return BAD_CALL;
    memcpy(&q, input, sizeof q);
    memcpy(&at[0], &q.x, 4); memcpy(&at[2], &q.z, 4); memcpy(&radius, &q.radius, 4);
    if (q.only_check < 0 || q.only_check > 1 || q.guid <= 0 || q.guid > INT32_MAX || q.owner < 0 || q.owner >= PARTICIPANTS || !(radius >= 0.0f && radius <= 100.0f)
        || q.quarter < 0 || q.quarter > 3 || q.variation < 0 || q.variation > 0xFFFF || q.checks < 0 || q.checks > CHECK_ALL) return BAD_CALL;
    if (!find_game(&g) || !spawn_calls(&calls)) return BAD_CALL;
    if (!script_thread(&g)) return WRONG_THREAD;
    if (!g.sessions || !g.assets) return NOT_LOADED;
    if (ptr(g.assets) != g.types[ASSETS]) return INCONSISTENT;
    for (int k = 0; k < SLOTS; ++k) {
        const uint8_t* const s = ptr(g.sessions + 0x48 + k * 8);
        if (ready(s) && u32(s + 8) == q.session) session = s;
    }
    if (!session) return NOT_LOADED;
    if (!(map = ptr(session + 0x208)) || !ptr(map + 0x108)) return INCONSISTENT;
    asset = find_asset(&g, (int32_t)q.guid);
    if (asset && !is_asset(&g, asset, (int32_t)q.guid)) return INCONSISTENT;
    building = asset && has(asset, BUILDING);
    if (!asset || (building ? has(asset, STREET) || has(asset, BRIDGE) : !has(asset, WALKING))) { *answer = NOT_PLACEABLE; return FAILED; }
    if (!(at[0] >= 0.0f && at[2] >= 0.0f && at[0] < (float)(int32_t)u32(map + 0xF8) && at[2] < (float)(int32_t)u32(map + 0x100))) {
        *answer = OFF_MAP;
        return FAILED;
    }
    /* The search for a unit's place draws from the random numbers all computers share, so never on one of them alone. */
    if (!building && (q.quarter || q.variation || q.main || q.checks != CHECK_ALL)) { *answer = ONLY_BUILDINGS; return FAILED; }
    if (!building && q.only_check) return OK;
    if ((status = enter_context(q.owner, u16(session + 0xC))) != OK) return status;
    __try {
        if (building) {
            const uint32_t look[2] = { 0, (uint32_t)q.variation };
            reason = place_building(&g, calls, &q, session, asset, at, &rotation);
            if (reason < 0) return reason;
            if (reason) { *answer = reason; return FAILED; }
            if (q.only_check) return OK;
            /* With every check wanted the game does them once more itself, and some only it knows. */
            object = SPAWN_CALL(BuildObject, BUILD)(ptr(session + 0x2F0), (uint32_t)q.guid, look, (uint16_t)q.owner, at, rotation, (uint64_t)q.main,
                                                    q.checks == CHECK_ALL ? FREE_OF_COST : FORCED | FREE_OF_COST, ANY_PEER, 0, 0);
        } else {
            Around around = {0};
            float found[2] = { at[0], at[2] };
            around.x = at[0]; around.z = at[2]; around.most = radius; around.count = 1;
            /* The creating function ignores a failed search and would put a ship on land. So search first, then ask for exactly this place.
               At a harbour the search agrees, but the new ship then moves itself to free water, up to 16 fields away. Seen in the game. */
            if (!SPAWN_CALL(UnitPlace, UNIT_PLACE)((uint32_t)q.guid, 0, (uint16_t)q.owner, &around, found)) { *answer = NO_FREE_PLACE; return FAILED; }
            around.x = found[0]; around.z = found[1]; around.most = 0.0f;
            object = SPAWN_CALL(UnitCreate, UNIT_CREATE)((uint32_t)q.guid, 0, (uint16_t)q.owner, &around, 0);
        }
        if (!object) { *answer = REFUSED; return FAILED; }
        *answer = (int64_t)u64(object + 0x28);
        return OK;
    } __finally { leave_context(); }
}

/* ---------- functions for Lua ---------- */
/* () -> version, Python running, object events active, events lost */
__declspec(dllexport) int __cdecl ext_info(State* L) {
    if (!known_host()) return 0;
    push(L, VERSION);
    push(L, python_ready() != 0);
    push(L, active(SELECTED));
    push(L, dropped);
    return 4;
}
/* () -> games loaded or started since the start of the program, 1 if the last one is new. Nothing without the hook */
__declspec(dllexport) int __cdecl ext_game(State* L) {
    const LONG n = games;
    if (!known_host() || !active(LOADED)) return 0;
    push(L, n >> 1);
    push(L, n & 1);
    return 2;
}
/* (bytes, up to 16 integers) -> total size. Appends to the next request. (0) starts over. */
__declspec(dllexport) int __cdecl ext_write(State* L) {
    const Value* a;
    int n;
    if (!known_host() || (n = arguments(L, &a)) < 1) return 0;
    if (n == 1 && a[0].i == 0) input_size = 0;
    else {
        if (a[0].i <= 0 || a[0].i > (int64_t)(n - 1) * 8 || n - 1 > WORDS || input_size > MAX_INPUT) return 0;
        if (input_room < input_size + WORDS * 8 + 1) {
            const size_t room = input_room ? input_room * 2 : 4096;
            char* grown = (char*)realloc(input, room);
            if (!grown) return 0;
            input = grown;
            input_room = room;
        }
        for (int k = 1; k < n; ++k) memcpy(input + input_size + (k - 1) * 8, &a[k].i, 8);
        input_size += (size_t)a[0].i;
    }
    push(L, (int64_t)input_size);
    return 1;
}
/* (kind) -> status, size of the answer */
__declspec(dllexport) int __cdecl ext_call(State* L) {
    const Value* a;
    int status;
    if (!known_host() || arguments(L, &a) != 1) return 0;
    output_size = 0;
    /* Lua can run again inside this call. The stack is written only afterwards. */
    status = run(a[0].i);
    push(L, status);
    push(L, (int64_t)output_size);
    return 2;
}
/* (0 objects, 1 sessions) -> status, size of the answer. The filter was sent with ext_write. */
__declspec(dllexport) int __cdecl ext_objects(State* L) {
    const Value* a;
    int status;
    if (!known_host() || arguments(L, &a) != 1) return 0;
    output_size = 0;
    status = read_objects(a[0].i != 0);
    input_size = 0;
    if (status == OK && !a[0].i && !set_output((const char*)objects, object_count * sizeof *objects)) status = NO_MEMORY;
    if (object_room > 65536) { free(objects); objects = 0; object_room = 0; }   /* large lists are rare */
    object_count = 0;
    push(L, status);
    push(L, status == OK ? (int64_t)output_size : 0);
    return 2;
}
/* (kind, GUID or OID or 0) -> status, size of the answer. Status 0: does not exist. */
__declspec(dllexport) int __cdecl ext_look(State* L) {
    const Value* a;
    int status;
    if (!known_host() || arguments(L, &a) != 2) return 0;
    status = look(a[0].i, a[1].i);
    push(L, status);
    push(L, status == OK ? (int64_t)output_size : 0);
    return 2;
}
/* (participant, area) -> status, () leaves again. See enter_context */
__declspec(dllexport) int __cdecl ext_context(State* L) {
    const Value* a = 0;
    const int n = known_host() ? arguments(L, &a) : -1;
    if (n == 2) push(L, enter_context(a[0].i, a[1].i));
    else if (n == 0 && context_count) { leave_context(); push(L, OK); }
    else return 0;
    return 1;
}
/* (value) -> status, value before. The game's own mark for this thread: 1 while it runs what all computers run together,
   0 for what happens on this computer only. Events announced meanwhile then stay out of the record compared between
   computers. The game's notification functions clear it in the same way. */
__declspec(dllexport) int __cdecl ext_quiet(State* L) {
    const Value* a;
    uint8_t before, *mark;
    Game g;
    if (!known_host() || arguments(L, &a) != 1 || a[0].i < 0 || a[0].i > 255 || !find_game(&g)) return 0;
    if (!script_thread(&g)) { push(L, WRONG_THREAD); push(L, 0); return 2; }
    mark = thread_data() + NO_TRACE;
    before = *mark;
    *mark = (uint8_t)a[0].i;
    push(L, OK);
    push(L, before);
    return 2;
}
/* (OID, participant) -> status */
__declspec(dllexport) int __cdecl ext_owner(State* L) {
    const Value* a;
    if (!known_host() || arguments(L, &a) != 2) return 0;
    push(L, change_owner((uint64_t)a[0].i, a[1].i));
    return 1;
}
/* (GUID) or (GUID, session GUID, OID, x, y, z, position given) -> status, size of the reason. See notify */
__declspec(dllexport) int __cdecl ext_notify(State* L) {
    const Value* a = 0;
    const int n = known_host() ? arguments(L, &a) : -1;
    Place place;
    int status;
    if (n != 1 && n != 7) return 0;
    if (n == 7) { place.session = a[1].i; place.oid = a[2].i; place.x = a[3].i; place.y = a[4].i; place.z = a[5].i; place.given = a[6].i; }
    __try { status = notify(a[0].i, n == 7 ? &place : 0); }
    __except (GetExceptionCode() == CPP_EXCEPTION || GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION
              ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { status = INCONSISTENT; output_size = 0; }
    push(L, status);
    push(L, (int64_t)output_size);
    return 2;
}
/* () -> nothing, or key and button of the next click.
   (k) -> status, id, object. See own_notice.
   (id, object) or (id, object, 1 to close it) -> status, 1 while it is there.
   (GUID, text GUID, profile, key, buttons, icon, infotip, stays open, ...) -> status, id, size of the reason, object. See show_notice */
__declspec(dllexport) int __cdecl ext_notice(State* L) {
    const Value* a = 0;
    const int n = known_host() ? arguments(L, &a) : -1;
    int64_t answer = 0, object = 0;
    int status;
    if (n == 0) {
        Click c = {0};
        AcquireSRWLockExclusive(&ring_lock);
        if (click_count) { c = clicks[click_first]; click_first = (click_first + 1) % CLICKS; --click_count; }
        ReleaseSRWLockExclusive(&ring_lock);
        if (!c.button) return 0;
        push(L, c.key);
        push(L, c.button);
        return 2;
    }
    if (n < 1 || n == 4) return 0;
    output_size = 0;
    __try { status = n == 1 ? own_notice(a[0].i, &answer, &object)
                   : n < 5 ? notice_state(a[0].i, a[1].i, n == 3 && a[2].i == 1, &answer) : show_notice(a, n, &answer, &object); }
    __except (GetExceptionCode() == CPP_EXCEPTION || GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION
              ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { status = INCONSISTENT; output_size = 0; }
    push(L, status);
    push(L, answer);
    if (n > 4) push(L, (int64_t)output_size);
    if (n == 1 || n > 4) push(L, object);
    return n == 1 ? 3 : n < 5 ? 2 : 4;
}
/* () -> status, participant, GUID of the trigger, quest. Status 0: no script of an action runs. See before_script */
__declspec(dllexport) int __cdecl ext_trigger(State* L) {
    const Value* a;
    Game g;
    if (!known_host() || arguments(L, &a) != 0 || !find_game(&g)) return 0;
    if (!active(SCRIPT)) { push(L, NO_SETUP); return 1; }
    if (!script_thread(&g)) { push(L, WRONG_THREAD); return 1; }
    if (!script_depth || script_depth > SCRIPTS) { push(L, FAILED); return 1; }
    push(L, OK);
    for (int k = 0; k < 3; ++k) push(L, script_values[script_depth - 1][k]);
    return 4;
}
/* () -> status, number of the route or reason. The request was sent with ext_write. See change_route */
__declspec(dllexport) int __cdecl ext_route(State* L) {
    const Value* a;
    int64_t answer = 0;
    int status;
    if (!known_host() || arguments(L, &a) != 0) return 0;
    __try { status = change_route(&answer); }
    __except (GetExceptionCode() == CPP_EXCEPTION || GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION
              ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { status = INCONSISTENT; }
    input_size = 0;
    push(L, status);
    push(L, answer);
    return 2;
}
/* () -> status, OID or reason. The request was sent with ext_write. See spawn */
__declspec(dllexport) int __cdecl ext_spawn(State* L) {
    const Value* a;
    int64_t answer = 0;
    int status;
    if (!known_host() || arguments(L, &a) != 0) return 0;
    __try { status = spawn(&answer); }
    __except (GetExceptionCode() == CPP_EXCEPTION || GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION
              ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { status = INCONSISTENT; }
    input_size = 0;
    push(L, status);
    push(L, answer);
    return 2;
}
/* () -> status, windows open, ours open. (number of buttons) opens it -> status */
__declspec(dllexport) int __cdecl ext_popup(State* L) {
    const Value* a = 0;
    const int n = known_host() ? arguments(L, &a) : -1;
    int64_t all = 0, ours = 0;
    Game g;
    if (n != 0 && n != 1) return 0;
    __try {
        if (n) { push(L, open_popup(a[0].i)); return 1; }
        push(L, find_game(&g) ? popup_state(&g, &all, &ours) : BAD_CALL);
    } __except (GetExceptionCode() == CPP_EXCEPTION || GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION
                ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { push(L, INCONSISTENT); if (n) return 1; }
    push(L, all);
    push(L, ours);
    return 3;
}
/* (GUID, 1 to write the input) -> status, size of the answer */
__declspec(dllexport) int __cdecl ext_label(State* L) {
    const Value* a;
    int status;
    if (!known_host() || arguments(L, &a) != 2) return 0;
    output_size = 0;
    __try { status = label(a[0].i, a[1].i == 1); }
    __except (GetExceptionCode() == CPP_EXCEPTION || GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION
              ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { status = INCONSISTENT; output_size = 0; }
    input_size = 0;
    push(L, status);
    push(L, (int64_t)output_size);
    return 2;
}
/* () -> status, size of the answer, kind of result, failing part. The expression was sent with ext_write. */
__declspec(dllexport) int __cdecl ext_text(State* L) {
    int64_t kind = 0, index = 0;
    int status;
    if (!known_host()) return 0;
    output_size = 0;
    status = eval_text(&kind, &index);
    input_size = 0;
    push(L, status);
    push(L, (int64_t)output_size);
    push(L, kind);
    push(L, index);
    return 4;
}
/* () -> status, own number, multiplayer, size of the answer (3 integers per connected peer) */
__declspec(dllexport) int __cdecl ext_peers(State* L) {
    Peer peers[MAX_PEERS] = {0};
    int64_t own = 0, multiplayer = 0;
    int count, status;
    if (!known_host()) return 0;
    output_size = 0;
    status = read_peers(&own, &multiplayer, peers, &count);
    if (status == OK && !set_output((const char*)peers, (size_t)count * sizeof *peers)) status = NO_MEMORY;
    push(L, status);
    push(L, own);
    push(L, multiplayer);
    push(L, (int64_t)output_size);
    return 4;
}
/* () -> status. The data was sent with ext_write. */
__declspec(dllexport) int __cdecl ext_send(State* L) {
    int status;
    if (!known_host()) return 0;
    status = send_message();
    input_size = 0;
    push(L, status);
    return 1;
}
/* (offset) -> up to 16 integers, the last one filled up with zero bytes */
__declspec(dllexport) int __cdecl ext_read(State* L) {
    const Value* a;
    int64_t at;
    int n = 0;
    if (!known_host() || arguments(L, &a) != 1) return 0;
    for (at = a[0].i; n < WORDS && at >= 0 && at < (int64_t)output_size; at += 8, ++n) {
        const size_t left = output_size - (size_t)at;
        int64_t v = 0;
        memcpy(&v, output + at, left < 8 ? left : 8);
        push(L, v);
    }
    return n;
}
/* (event, 0 or 1) -> 1 if the event can be delivered */
__declspec(dllexport) int __cdecl ext_watch(State* L) {
    const Value* a;
    if (!known_host() || arguments(L, &a) != 2 || a[0].i < SELECTED || a[0].i >= EVENTS) return 0;
    if (!active((int)a[0].i)) { push(L, 0); return 1; }
    InterlockedExchange(&watched[a[0].i], a[1].i != 0);
    push(L, 1);
    return 1;
}
/* () -> nothing, or event, continued, values */
__declspec(dllexport) int __cdecl ext_event(State* L) {
    Record r = {0};
    if (!known_host()) return 0;
    AcquireSRWLockExclusive(&ring_lock);
    if (ring_count) { r = ring[ring_first]; ring_first = (ring_first + 1) % RING; --ring_count; }
    ReleaseSRWLockExclusive(&ring_lock);
    if (!r.id) return 0;
    push(L, r.id);
    push(L, r.more);
    for (int k = 0; k < r.count; ++k) push(L, r.v[k]);
    return 2 + r.count;
}
