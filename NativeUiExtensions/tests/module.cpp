// Loads the built module with a mock host. Runs the callbacks on synthetic
// objects with the audited field offsets. No game code is involved.
#include <windows.h>
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "module_api.h"
#include "typed_hook.h"
#include "sites.h"
static int failed;
#define CHECK(x) do { if (!(x)) { ++failed; std::printf("line %d: %s\n", __LINE__, #x); } } while (0)
namespace {
std::map<std::string, NmbDetour> hooks;
int groups;
NmbHostInfo info{sizeof info, NMB_ABI_VERSION, "test", "test", "", "test", 0, 0};
const NmbHostInfo* __cdecl hostInfo() { return &info; }
uint64_t __cdecl begin(const char*) { return 1; }
int __cdecl submit(int ok) { groups += ok != 0; return ok; }
void __cdecl log(const char* text) { std::puts(text); }
int __cdecl add(const NmbDetour* d) { hooks[d->id] = *d; return 1; }
template<class T> void put(void* p, size_t o, T v) { std::memcpy(static_cast<char*>(p) + o, &v, sizeof v); }
using Block = std::array<char, 0x400>;
// One original call. The game part runs only when no callback replaced it.
template<class F> uint64_t call(const char* id, std::initializer_list<uint64_t> args, F game) {
    const NmbDetour& hook = hooks.at(id);
    NmbFrame frame{};
    frame.size = sizeof frame; frame.layout = hook.layout; frame.pointers = hook.pointers; frame.permissions = hook.permissions;
    size_t i = 0;
    for (uint64_t value : args) frame.args[i++] = value;
    if (hook.before) hook.before(&frame, hook.user);
    if (!frame.skipped) { frame.result = game(); frame.has_result = hook.layout.result != NMB_VOID; }
    frame.post = 1;
    if (hook.after) hook.after(&frame, hook.user);
    return frame.result;
}
template<class T> uint64_t at(T* p) { return reinterpret_cast<uint64_t>(p); }
// Condition with a result text. Null text: the property does not exist.
bool condition(const char* expression, const wchar_t* text, int type, int operation, bool vanilla = false) {
    Block element{}, value{};
    const size_t n = std::strlen(expression);
    put(&element, 0x28, expression); put(&element, 0x38, n); put(&element, 0x40, std::max<size_t>(n, 16));
    put(&element, 0x48, type); put(&element, 0x4C, operation); put(&element, 0x50, uint8_t{1});
    if (text) { put(&value, 8, text); put(&value, 0x18, std::wcslen(text)); put(&value, 0x20, std::max<size_t>(std::wcslen(text), 8)); }
    return call("condition", {0, at(&element), 0, 0}, [&]() -> uint64_t {
        return text ? call("compare", {0, at(&element), at(&value)}, [&] { return uint64_t(vanilla); }) : 0;
    }) != 0;
}
struct Node { void* pad; const char* name; const char* value; int32_t kind; Node* child; Node* next; };
static_assert(offsetof(Node, child) == 0x20);
// Loads two entries, "from" is the inherited map or null
void load(void* property, void* reader, void* from) {
    call("mapload", {at(property), at(reader)}, [&]() -> uint64_t {
        if (from) call("mapproperty", {0}, [&] { return at(from); });
        return 1;
    });
}
uint32_t lookup(void* property, const wchar_t* text, float value) {
    Block out{};
    put(&out, 8, 7u);
    if (text) call("argument", {0, at(text)}, [] { return uint64_t{}; });
    uint32_t bits; std::memcpy(&bits, &value, 4);
    call("lookup", {at(&out), 1, bits}, [&] { call("mapproperty", {0}, [&] { return at(property); }); return at(&out); });
    std::memcpy(&bits, &out[8], 4);
    return bits;
}
struct Entry { float from; uint32_t asset; };
struct Row { uint64_t id; void* object; uint16_t task, armed, a, b; };
struct FakeShip { void* const* table; uint32_t guid; char name[0x40]; };
void* __fastcall component(void* object, uint32_t id, uint8_t) {
    CHECK(id == 0x158);
    return static_cast<FakeShip*>(object)->name;
}
void* const table[4]{nullptr, nullptr, nullptr, reinterpret_cast<void*>(&component)};
void behaviour() {
    CHECK(condition("[A] vs [B]", L"5 vs 4", 1, 5));
    CHECK(!condition("[A] vs [B]", L"4 vs 5", 1, 5, true));
    CHECK(!condition("[A] vs [B]", nullptr, 1, 5));
    CHECK(condition("[A]", L"x", 0, 1, true) && !condition("[A]", L"x", 0, 1, false)); // Vanilla untouched
    CHECK(condition("[A]", L"0", 1, 10) && !condition("[A]", nullptr, 1, 10));
    CHECK(!condition("[A]", L"0", 1, 11) && condition("[A]", nullptr, 1, 11));
    int state = 2;
    call("objectpath", {0, 0, 0, 0, at(&state), 0}, [] { return uint64_t{}; });
    CHECK(state == 2);                                                    // outside a condition
    Block element{};
    call("condition", {0, at(&element), 0, 0}, [&]() -> uint64_t {
        call("objectpath", {0, 0, 0, 0, at(&state), 0}, [] { return uint64_t{}; }); return 0; });
    CHECK(state == 3);

    Entry entries[2]{{1500000000.f, 11}, {1500000000.f, 12}};
    // New addresses for each profile, the module keeps its table.
    Block &property = *new Block{}, &childProperty = *new Block{}, reader{};
    for (auto* p : {&property, &childProperty}) { put(p, 0x10, &entries[0]); put(p, 0x18, &entries[2]); }
    Node v2{0, "ValidFrom", "1500000002", -1, 0, 0}, v1{0, "ValidFrom", "1500000001", -1, 0, 0};
    Node i2{0, "Item", "", -1, &v2, 0}, i1{0, "Item", "", -1, &v1, &i2}, list{0, "ValueAssetMap", "", -1, &i1, 0}, top{0, "", "", -1, &list, 0};
    put(&reader, 0x91, uint8_t{1}); put(&reader, 0x20, &top);
    load(&property, &reader, nullptr);
    CHECK(lookup(&property, L"1500000001", 1500000001.f) == 11);
    CHECK(lookup(&property, L"1500000002", 1500000002.f) == 12);
    CHECK(lookup(&childProperty, L"1500000002", 1500000002.f) == 7);      // unknown map stays Vanilla
    // A child without own list, and one that changes only the second entry
    Node empty{0, "", "", -1, 0, 0};
    put(&reader, 0x20, &empty);
    load(&childProperty, &reader, &property);
    CHECK(lookup(&childProperty, L"1500000001", 1500000001.f) == 11);
    Node index{0, "InheritedIndex", "0", -1, 0, 0}, vector{0, "VectorElement", "", -1, &index, 0};
    i1.child = &vector; v2.value = "1500000003"; put(&reader, 0x20, &top);
    load(&childProperty, &reader, &property);
    CHECK(lookup(&childProperty, L"1500000002", 1500000002.f) == 11 && lookup(&childProperty, L"1500000003", 1500000003.f) == 12);
    CHECK(lookup(&property, nullptr, 5.f) == 11);
    entries[1].from = 9;                                                  // memory reused by another map
    CHECK(lookup(&property, L"1500000002", 1500000002.f) == 7);

    // Ship list
    Block scene{}, button{}, config{};
    std::vector<char> data(0x2000);
    put(&scene, 0x98, data.data());
    auto click = [&](int16_t tab) { put(&button, 0x334, tab); call("tabclick", {at(&scene), at(&button)}, [] { return uint64_t{}; });
        int16_t now; std::memcpy(&now, &scene[0xAC], 2); put(&scene, 0xAC, int16_t{0}); return now; };
    CHECK(click(0) == 0);                                                 // construction menu
    data[0x1F79] = 1;
    CHECK(click(1) == 0 && click(0) == -2);                               // now: trade ships
    FakeShip objects[3]{{table, 30, {}}, {table, 10, {}}, {table, 20, {}}};
    Row rows[3]{{1, &objects[0], 0, 0, 0, 0}, {2, &objects[1], 0, 1, 0, 0}, {3, &objects[2], 0, 0, 0, 0}};
    auto query = [&] {
        put(&scene, 0xE0, &rows[0]); put(&scene, 0xE8, &rows[3]);
        call("refresh", {at(&scene)}, [&]() -> uint64_t { call("query", {0, at(&scene[0xE0]), 0}, [] { return uint64_t{}; }); return 0; });
        Row* end; std::memcpy(&end, &scene[0xE8], 8); return end - rows;
    };
    CHECK(query() == 2 && rows[0].id == 1 && rows[1].id == 3);
    put(&config, 0x10, 55u);
    call("tabs", {at(&scene)}, [&]() -> uint64_t {
        call("config", {0}, [&] { return at(&config); });
        uint32_t text; std::memcpy(&text, &config[0x10], 4); CHECK(text == 24938); return 0; });
    uint32_t text; std::memcpy(&text, &config[0x10], 4); CHECK(text == 55);
    click(0); CHECK(query() == 1);
    click(0); CHECK(query() == 3);
}
}
int main(int argc, char** argv) {
    if (argc < 2) return 2;
    HMODULE dll = LoadLibraryA(argv[1]);
    if (!dll) { std::printf("load error %lu\n", GetLastError()); return 2; }
    auto describe = reinterpret_cast<const NmbModule* (__cdecl*)()>(GetProcAddress(dll, "NativeModDescribe"));
    CHECK(describe);
    if (!describe) return 1;
    NmbApi api{};
    api.size = sizeof api; api.version = NMB_ABI_VERSION;
    api.host_info = hostInfo; api.begin_group = begin; api.submit_group = submit; api.log = log; api.add_detour = add;
    info.executable_sha256 = "unknown";
    CHECK(!describe()->init(&api));
    CHECK(hooks.empty());
    for (int p = 1; p >= 0; --p) {
        hooks.clear(); groups = 0;
        info.executable_sha256 = ui::sites::executable[p];
        // The profile is chosen once per process in the game, repeated here.
        CHECK(describe()->init(&api) && groups == 3 && hooks.size() == 12);
        CHECK(hooks["compare"].rva == ui::sites::compare.rva[p]);
        behaviour();
    }
    if (!failed) std::puts("ok");
    return failed != 0;
}
