/* Local test only: does the construction AI accept buildings that are reported to it afterwards?
   Calls four Vanilla functions on the script thread and reads the AI's own bookkeeping. No hooks, no patches.
   Ubisoft 34203 only. Addresses and layouts: Native/Documentation/reverse-engineering/island-takeover-transformation-20261230.md
   The snapshot of LuaExtension supplies find_game, find_object, component_of, enter_context and the Lua stack. */
#if __has_include("../../TakeoverReplay/out/luaext_snapshot.c")
#include "../../TakeoverReplay/out/luaext_snapshot.c"
#else  /* the snapshot of 30 December 2026 stays local, the current source builds as well */
#include "../../../LuaExtension/src/luaext.c"
#endif
#define TP __declspec(dllexport) int __cdecl
enum { AI_COMPONENT = 0x2C8, BUILDING_PART = 276, BUSY = -20, NO_AI = -21, NO_BUILDING = -22, LIMIT = 200000 };
static const uint8_t* rva(uint32_t r) { return (const uint8_t*)GetModuleHandleW(NULL) + r; }
static const struct { uint32_t at; uint8_t n, code[16]; } tp_code[] = {
    { 0xB05AA0, 16, { 0x48,0x85,0xC9,0x0F,0x84,0xC7,0x05,0,0,0x48,0x8B,0xC4,0x44,0x88,0x48,0x20 } },
    { 0xD155F0, 16, { 0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x48,0x89,0x7C,0x24,0x18,0x55 } },
    { 0x2AF7D0, 15, { 0x40,0x53,0x48,0x83,0xEC,0x20,0x65,0x48,0x8B,0x04,0x25,0x58,0,0,0 } },
    { 0x261BD0, 13, { 0x48,0x89,0x5C,0x24,0x08,0x57,0x48,0x83,0xEC,0x20,0x8B,0xFA,0x48 } },
    { 0xC19CD0, 5,  { 0x40,0x55,0x53,0x56,0x57 } } };
static int checked(void) {
    if (known_host() != UBISOFT) return 0;
    for (int k = 0; k < 5; ++k) if (memcmp(rva(tp_code[k].at), tp_code[k].code, tp_code[k].n)) return 0;
    return 1;
}
static const uint8_t* find_area(const Game* g, int64_t id) {
    for (int k = 0; k < SLOTS; ++k) {
        const uint8_t *const session = ptr(g->sessions + 0x48 + k * 8), *manager, *head, *node;
        int n = 0;
        if (!ready(session) || !(manager = ptr(session + 0x208)) || !(head = ptr(manager + 0x128))) continue;
        for (node = ptr(head); node != head && ++n < MAX_AREAS; node = ptr(node))
            if (ptr(node + 0x18) == g->types[AREA] && u16(node + 0x18 + 0x4A) == id) return node + 0x18;
    }
    return 0;
}
/* The AI component of a participant in the session of the current context. */
static const uint8_t* ai_component(int64_t participant) {
    const uint8_t* const world = ((const uint8_t* (__fastcall*)(void))(uintptr_t)rva(0x2AF7D0))();
    const uint8_t* const o = world ? ((const uint8_t* (__fastcall*)(const uint8_t*, int))(uintptr_t)rva(0x261BD0))(world, (int)participant) : 0;
    return o ? ((const uint8_t* (__fastcall*)(const uint8_t*, int, uint8_t))(uintptr_t)u64(ptr(o) + 0x18))(o, AI_COMPONENT, 1) : 0;
}
/* The AI's data. While its job runs on another thread the handler does not own it: BUSY, try again later. */
static const uint8_t* ai_data(const uint8_t* component, int* status) {
    const uint8_t *handler, *ai;
    *status = NO_AI;
    if (!component || !(handler = ptr(component + 0x30)) || !ptr(handler + 0x120)) return 0;
    *status = BUSY;
    if (!ptr(handler + 0x120)[8] || !(ai = ptr(handler + 0x118)) || ptr(ai + 0xC8)) return 0;
    *status = OK;
    return ai;
}
static const uint8_t* model_of(const uint8_t* ai, int64_t area, int* total) {
    const uint8_t *const m = ptr(ai + 0x50), *list;
    const int n = m ? (int)u32(m + 0xF8) : 0;
    *total = n;
    if (n < 0 || n > 1000) return 0;
    list = n > 10 ? ptr(m + 0xA8) : m + 0xA8;
    for (int k = 0; k < n; ++k) if (u16(ptr(list + k * 8) + 0x38) == area) return ptr(list + k * 8);
    return 0;
}
typedef struct Call { Game g; const uint8_t *component, *ai; int entered; } Call;
static int begin(Call* c, int64_t participant, int64_t area, int need_ai) {
    int status;
    memset(c, 0, sizeof *c);
    if (!checked() || !find_game(&c->g)) return BAD_CALL;
    if (!script_thread(&c->g)) return WRONG_THREAD;
    if (!c->g.sessions) return NOT_LOADED;
    if ((status = enter_context(participant, area)) != OK) return status;
    c->entered = 1;
    if (need_ai) { c->component = ai_component(participant); c->ai = ai_data(c->component, &status); }
    return status;
}
static void end(Call* c) { if (c->entered) leave_context(); }
/* (participant, area) -> status, records waiting, world map size, models, model here?, objects in it, islands queued to settle, islands queued to drop */
TP tp_ai(State* L) {
    const Value* a; Call c; int status, models = 0; int64_t v[7] = {0};
    if (!known_host() || arguments(L, &a) != 2) return 0;
    status = begin(&c, a[0].i, a[1].i, 1);
    if (c.component) {
        const uint8_t* const q = ptr(c.component + 0x50);
        v[0] = (int64_t)(u64(q + 0x98) - u64(q + 0x90)) / 56;
        v[5] = (int64_t)(u64(q + 0xF8) - u64(q + 0xF0)) / 12;
        v[6] = (int64_t)(u64(q + 0xE0) - u64(q + 0xD8)) / 4;
    }
    if (c.ai) {
        const uint8_t* const m = model_of(c.ai, a[1].i, &models);
        v[1] = (int64_t)u64(c.ai + 0x2D8); v[2] = models; v[3] = m != 0;
        v[4] = m ? (int64_t)u64(ptr(m + 0x10) + 0x60) : -1;
    }
    end(&c);
    push(L, status); for (int k = 0; k < 7; ++k) push(L, v[k]);
    return 8;
}
/* (participant, area, GUID) -> status, how many of them the model counts. -1: no model */
TP tp_guid(State* L) {
    const Value* a; Call c; int status, models, steps = 0; int64_t n = -1;
    if (!known_host() || arguments(L, &a) != 3) return 0;
    status = begin(&c, a[0].i, a[1].i, 1);
    if (c.ai) {
        const uint8_t* const m = model_of(c.ai, a[1].i, &models);
        if (m) {
            const uint8_t *const head = ptr(ptr(m + 0x10) + 0x18), *node;
            n = 0;
            for (node = ptr(head); node != head && ++steps < LIMIT; node = ptr(node)) if (u32(node + 0x10) == (uint32_t)a[2].i) n = u32(node + 0x108);
        }
    }
    end(&c);
    push(L, status); push(L, n);
    return 2;
}
/* (participant, OID) -> status, AI number of the object or -1, listed in the model of its island? */
TP tp_known(State* L) {
    const Value* a; Call c; int status, models, steps = 0; int64_t number = -1, listed_here = 0;
    if (!known_host() || arguments(L, &a) != 2) return 0;
    status = begin(&c, a[0].i, a[1].i >> 32 & 0xFFFF, 1);
    if (c.ai) {
        const uint8_t *head = ptr(c.ai + 0x2D0), *node, *m;
        for (node = ptr(head); node != head && ++steps < LIMIT; node = ptr(node)) if (u64(node + 0x10) == (uint64_t)a[1].i) { number = (int64_t)u64(node + 0x18); break; }
        if (number >= 0 && (m = model_of(c.ai, a[1].i >> 32 & 0xFFFF, &models)) != 0)
            for (head = ptr(ptr(m + 0x10) + 0x58), node = ptr(head); node != head && ++steps < LIMIT; node = ptr(node)) if (u64(node + 0x10) == (uint64_t)number) { listed_here = 1; break; }
    }
    end(&c);
    push(L, status); push(L, number); push(L, listed_here);
    return 3;
}
/* (OID, 0 add or 1 remove) -> status. Sends the same record as building or destroying. */
TP tp_report(State* L) {
    const Value* a; Call c; int status;
    if (!known_host() || arguments(L, &a) != 2) return 0;
    status = begin(&c, -1, a[0].i >> 32 & 0xFFFF, 0);
    if (status == OK) {
        const uint8_t* const o = find_object(&c.g, (uint64_t)a[0].i, &status);
        const uint8_t* const b = o ? component_of(&c.g, o, BUILDING_PART, &status) : 0;
        if (o && (!b || ptr(b) != rva(0x51203C0))) status = NO_BUILDING;
        else if (b) ((void (__fastcall*)(const uint8_t*, uint8_t, uint8_t))(uintptr_t)rva(0xD155F0))(b, a[1].i != 0, 0);
    }
    end(&c);
    push(L, status);
    return 1;
}
/* (OID, participant) -> status. ChangeOwner for a building, which sends no record. */
TP tp_owner(State* L) {
    const Value* a; Call c; int status;
    if (!known_host() || arguments(L, &a) != 2 || a[1].i < 0 || a[1].i >= PARTICIPANTS) return 0;
    status = begin(&c, -1, a[0].i >> 32 & 0xFFFF, 0);
    if (status == OK) {
        const uint8_t* const o = find_object(&c.g, (uint64_t)a[0].i, &status);
        if (o) c.g.own(o, (uint16_t)a[1].i);
    }
    end(&c);
    push(L, status);
    return 1;
}
/* (area, participant) -> status. Vanilla's takeover, same arguments as the AI's own call at 0xE212D9. */
TP tp_takeover(State* L) {
    const Value* a; Call c; int status;
    if (!known_host() || arguments(L, &a) != 2 || a[1].i < 0 || a[1].i >= PARTICIPANTS) return 0;
    status = begin(&c, -1, a[0].i, 0);
    if (status == OK) {
        const uint8_t* const area = find_area(&c.g, a[0].i);
        if (area) ((void (__fastcall*)(const uint8_t*, uint16_t, uint8_t, uint8_t))(uintptr_t)rva(0xB05AA0))(area, (uint16_t)a[1].i, 1, 0);
        else status = FAILED;
    }
    end(&c);
    push(L, status);
    return 1;
}
/* (OID of a module) -> status, OID of its main building */
TP tp_parent(State* L) {
    const Value* a; Call c; int status; int64_t parent = 0;
    if (!known_host() || arguments(L, &a) != 1) return 0;
    status = begin(&c, -1, a[0].i >> 32 & 0xFFFF, 0);
    if (status == OK) {
        const uint8_t* const o = find_object(&c.g, (uint64_t)a[0].i, &status);
        const uint8_t* const m = o ? component_of(&c.g, o, 277, &status) : 0;
        if (m) parent = (int64_t)u64(m + 0x10);
    }
    end(&c);
    push(L, status); push(L, parent);
    return 2;
}
/* ruin(oid, repair): state of the Attackable component (1 ruin, 0 intact, -1 none), Vanilla's own repair on request.
   ActivateFromRuinState 0xCED530, third argument 1 skips the cost check, as a script or quest would. */
TP tp_ruin(State* L) {
    static const uint8_t code[10] = { 0x48,0x89,0x5C,0x24,0x18,0x66,0x89,0x54,0x24,0x10 };
    const Value* a; Call c; int status; int64_t ruin = -1;
    if (!checked() || arguments(L, &a) != 2) return 0;
    status = begin(&c, -1, a[0].i >> 32 & 0xFFFF, 0);
    if (status == OK) {
        const uint8_t* const o = find_object(&c.g, (uint64_t)a[0].i, &status);
        const uint8_t* const m = o ? component_of(&c.g, o, 315, &status) : 0;
        if (m) {
            if (a[1].i == 1 && !memcmp(rva(0xCED530), code, sizeof code)) ((void (__fastcall*)(const uint8_t*, uint16_t, uint8_t))(uintptr_t)rva(0xCED530))(m, 0, 1);
            ruin = m[0x3C] >> 2 & 1;
        }
    }
    end(&c);
    push(L, status); push(L, ruin);
    return 2;
}
