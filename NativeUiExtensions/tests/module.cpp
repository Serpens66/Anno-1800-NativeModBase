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
#include "match_api.h"
#include "typed_hook.h"
#include "rules.h"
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
int localOnly;
int __cdecl local() { return ++localOnly; }
int __cdecl setting(const char*, const char*) { return 1; }
int __cdecl settingData(const char*, const void*, uint32_t) { return 1; }
bool shift;
SHORT WINAPI keyState(int key) { return key == VK_SHIFT && shift ? SHORT(-32768) : SHORT(0); }
// Only the import of the tested module changes, no key is pressed in Windows.
bool replaceImport(HMODULE dll, const char* library, const char* name, void* own) {
    auto* base = reinterpret_cast<char*>(dll);
    const auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    const auto real = reinterpret_cast<uint64_t>(GetProcAddress(GetModuleHandleA(library), name));
    auto* import = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    for (; import->Name; ++import)
        for (auto* entry = reinterpret_cast<uint64_t*>(base + import->FirstThunk); *entry; ++entry) {
            if (*entry != real) continue;
            DWORD old;
            if (!VirtualProtect(entry, 8, PAGE_READWRITE, &old)) return false;
            *entry = reinterpret_cast<uint64_t>(own);
            return VirtualProtect(entry, 8, old, &old) != 0;
        }
    return false;
}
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
    // Same rules as the host: an edit without permission would be discarded.
    CHECK(!frame.skipped || (hook.permissions & NMB_SKIP));
    if (!frame.skipped) { frame.result = game(); frame.has_result = hook.layout.result != NMB_VOID; }
    frame.post = 1;
    const uint64_t before = frame.result;
    if (hook.after) hook.after(&frame, hook.user);
    CHECK(frame.result == before || (hook.permissions & NMB_EDIT_RESULT));
    return frame.result;
}
template<class T> uint64_t at(T* p) { return reinterpret_cast<uint64_t>(p); }
// Condition with a result text. Null text: the property does not exist, or the
// expression ended at an object, which the game answers with true.
bool condition(const char* expression, const wchar_t* text, int type, int operation, bool vanilla = false, bool object = false) {
    Block element{}, value{};
    const size_t n = std::strlen(expression);
    put(&element, 0x28, expression); put(&element, 0x38, n); put(&element, 0x40, std::max<size_t>(n, 16));
    put(&element, 0x48, type); put(&element, 0x4C, operation); put(&element, 0x50, uint8_t{1});
    if (text) { put(&value, 8, text); put(&value, 0x18, std::wcslen(text)); put(&value, 0x20, std::max<size_t>(std::wcslen(text), 8)); }
    return call("condition", {0, at(&element), 0, 0}, [&]() -> uint64_t {
        return text ? call("compare", {0, at(&element), at(&value)}, [&] { return uint64_t(vanilla); }) : object;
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
void rename(FakeShip& ship, const wchar_t* text) {
    put(ship.name, 0x10, text); put(ship.name, 0x20, std::wcslen(text)); put(ship.name, 0x28, std::max<size_t>(std::wcslen(text), 8));
}
void* __fastcall component(void* object, uint32_t id, uint8_t) {
    CHECK(id == 0x158);
    return static_cast<FakeShip*>(object)->name;
}
// Empty memory in place of the game image. The functions the module calls jump here.
char* image;
HMODULE WINAPI moduleHandle(LPCWSTR name) { return name ? GetModuleHandleW(name) : reinterpret_cast<HMODULE>(image); }
constexpr size_t propertyCount = std::size(ui::sites::propertyGetter);
struct FakeAsset { uint32_t guid; void* properties[propertyCount]; };
Block attackerData, itemData, containerData, properties[propertyCount];
FakeAsset ship{101, {}}, thing{102, {}}, complete{104, {}};
size_t place(ui::Property property) { return static_cast<size_t>(property); }
void* __fastcall findAsset(void*, uint32_t guid) { return guid == 101 ? &ship : guid == 102 ? &thing : guid == 104 ? &complete : nullptr; }
template<size_t I> void* __fastcall property(void* asset) { CHECK(asset); return asset ? static_cast<FakeAsset*>(asset)->properties[I] : nullptr; }
std::wstring written;
void* __fastcall append(void* text, const wchar_t* value, size_t size) { CHECK(text == &written); written.append(value, size); return text; }
void* const assetTable[4]{nullptr, nullptr, nullptr, reinterpret_cast<void*>(&findAsset)};
const void* const manager = assetTable;
void write(uint32_t rva, const void* bytes, size_t size) {
    CHECK(VirtualAlloc(image + rva, size, MEM_COMMIT, PAGE_EXECUTE_READWRITE));
    std::memcpy(image + rva, bytes, size);
}
template<class F> void jump(uint32_t rva, F* target) {
    unsigned char code[12]{0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE0}; // mov rax, target; jmp rax
    std::memcpy(code + 2, &target, 8);
    write(rva, code, sizeof code);
}
template<size_t... I> void getters(int p, std::index_sequence<I...>) { (jump(ui::sites::propertyGetter[I][p], &property<I>), ...); }
int32_t __fastcall scriptGuid();
void fakeImage(int p) {
    if (!image) image = static_cast<char*>(VirtualAlloc(nullptr, 0x6400000, MEM_RESERVE, PAGE_NOACCESS));
    const void* const* pointer = &manager;
    write(ui::sites::assetManager[p], &pointer, 8);
    jump(ui::sites::appendText[p], &append);
    getters(p, std::make_index_sequence<propertyCount>());
    jump(ui::sites::scriptAssetGuid[p], &scriptGuid);
}
// "?" when the module leaves the word to the game
std::wstring assetValue(uint32_t guid, const char* name, uint64_t arguments = 0, int index = 1) {
    Block data{}, path{}, words{}, atom{}, result{};
    put(&data, 8, guid); put(&atom, 8, ui::crc32(name));
    put(&path, 8, uint64_t{2}); put(&path, 0x10, &words);
    put(&words, 0x60, &atom); put(&words, 0x70, arguments);
    put(&result, 8, &written);
    written.clear();
    bool game = false;
    call("assetdata", {at(&data), 0, at(&path), uint64_t(uint32_t(index)), at(&result)}, [&] { game = true; return uint64_t{}; });
    int32_t tag, position;
    std::memcpy(&tag, &result[0], 4); std::memcpy(&position, &result[0x18], 4);
    CHECK(game ? !tag && !position && written.empty() : tag == 4 && position == index + 1);
    return game ? L"?" : written;
}
// Lua: the game resolves the path for Guid and forgets it.
uint32_t scriptPath;
int32_t __fastcall scriptGuid() {
    const uint32_t guid = std::exchange(scriptPath, 0);
    if (guid) CHECK(assetValue(guid, "Guid") == L"?"); // the hook leaves Guid to the game
    return int32_t(guid);
}
struct Value { int64_t bits; int32_t type; int32_t pad; };
Value script(uint32_t guid, const char* key, int keyType = 0x44) {
    Block state{}, string{};
    std::memcpy(&string[0x18], key, std::strlen(key));
    Value stack[2]{{int64_t(at(&string)), keyType, 0}, {-1, -1, -1}};
    put(&state, 0x10, &stack[1]);
    scriptPath = guid;
    bool game = false;
    const uint64_t results = call("scriptindex", {at(&state)}, [&] { game = true; return uint64_t{7}; });
    Value* top; std::memcpy(&top, &state[0x10], 8);
    CHECK(game ? results == 7 && top == &stack[1] && scriptPath == guid : results == 1 && top == &stack[2] && !scriptPath);
    return game ? Value{0, -2, 0} : stack[1];
}
bool number(Value value, double expected) { double d; std::memcpy(&d, &value.bits, 8); return value.type == 3 && d == expected; }
bool integer(Value value, int64_t expected) { return value.type == 0x13 && value.bits == expected; }
// Each word gets another value at its place, so a wrong property or offset shows.
void allWords() {
    for (size_t i = 0; i < propertyCount; ++i) complete.properties[i] = &properties[i];
    int n = 1000;
    for (const auto& word : ui::assetWords) {
        void* p = &properties[place(word.property)];
        ++n;
        if (word.type == ui::Float) put(p, word.offset, float(n));
        else if (word.type == ui::Boolean) put(p, word.offset, uint8_t(1));
        else if (word.type == ui::Integer64) put(p, word.offset, int64_t(n) << 32);
        else put(p, word.offset, n);
    }
    const char* names[]{"BaseDamage", "MaximumHitPoints", "ForwardSpeed", "Maintenance", "SocketCount", "TradePrice", "CycleTime", "NextGUID", "ResidentMax",
        "BasePrice", "InfoDescription", "ActionDuration", "CraftingTime"};
    for (const char* name : names) {
        const ui::AssetWord* word = ui::assetWord(ui::crc32(name));
        CHECK(word);
        if (!word) continue;
        const int64_t expected = (1001 + (word - ui::assetWords)) * (word->type == ui::Integer64 ? int64_t(1) << 32 : 1);
        CHECK(assetValue(104, name) == std::to_wstring(expected) && assetValue(103, name) == L"?");
        CHECK(word->type == ui::Float ? number(script(104, name), double(expected)) : integer(script(104, name), expected));
    }
    CHECK(number(script(101, "LineOfSightRange"), 12.5) && integer(script(101, "SlotCount"), 4));
    put(&containerData, 0x34, -1);
    CHECK(integer(script(101, "StackLimit"), -1));
    const Value yes = script(102, "TransferBlocked");
    CHECK(yes.type == 1 && yes.bits == 1);
    CHECK(script(102, "AttackRange").type == 0 && script(103, "AttackRange").type == 0 && script(0, "AttackRange").type == 0); // nil
    CHECK(script(101, "Text").type == -2 && script(101, "GetText").type == -2 && script(101, "AttackRange", 0x13).type == -2);
    CHECK(assetValue(101, "Guid") == L"?"); // no request left behind
}
void assetValues() {
    ship.properties[place(ui::Property::Attacker)] = &attackerData;
    ship.properties[place(ui::Property::ItemContainer)] = &containerData;
    thing.properties[place(ui::Property::Item)] = &itemData;
    put(&attackerData, 0x20, 55.f); put(&attackerData, 0x28, 12.5f);
    put(&itemData, 0x14, 5); put(&itemData, 0x38, uint8_t{1});
    put(&containerData, 0x2C, 4); put(&containerData, 0x34, 400);
    CHECK(assetValue(101, "AttackRange") == L"55" && assetValue(101, "LineOfSightRange") == L"12.5");
    CHECK(assetValue(101, "SlotCount") == L"4" && assetValue(101, "StackLimit") == L"400");
    CHECK(assetValue(102, "MaxStackSize") == L"5" && assetValue(102, "TransferBlocked") == L"true");
    CHECK(assetValue(101, "MaxStackSize") == L"?" && assetValue(102, "AttackRange") == L"?"); // property missing
    CHECK(assetValue(103, "AttackRange") == L"?");                                            // asset missing
    CHECK(assetValue(101, "Guid") == L"?" && assetValue(101, "Text") == L"?" && assetValue(101, "Icon") == L"?");
    CHECK(assetValue(101, "AttackRange", 1) == L"?" && assetValue(101, "AttackRange", 0, 2) == L"?"); // argument, end of path
    allWords();
}
void* const table[4]{nullptr, nullptr, nullptr, reinterpret_cast<void*>(&component)};
void behaviour() {
    CHECK(condition("[A] vs [B]", L"5 vs 4", 1, 5));
    CHECK(!condition("[A] vs [B]", L"4 vs 5", 1, 5, true));
    CHECK(!condition("[A] vs [B]", nullptr, 1, 5));
    CHECK(condition("[A]", L"x", 0, 1, true) && !condition("[A]", L"x", 0, 1, false)); // Vanilla untouched
    CHECK(condition("[A]", L"0", 1, 10) && !condition("[A]", nullptr, 1, 10));
    CHECK(!condition("[A]", L"0", 1, 11) && condition("[A]", nullptr, 1, 11));
    // One side is an object: no comparison, only 10 and 11 give an answer.
    for (int op = 0; op <= 5; ++op) CHECK(!condition("[A] vs [B]", nullptr, 1, op, false, true));
    CHECK(condition("[A] vs [B]", nullptr, 1, 10, false, true) && !condition("[A] vs [B]", nullptr, 1, 11, false, true));
    CHECK(condition("[A]", nullptr, 1, 0, false, true));                  // Vanilla untouched
    // A condition inside another one does not change what the outer one knows.
    Block outer{};
    const char* both = "[A] vs [B]";
    put(&outer, 0x28, both); put(&outer, 0x38, size_t{10}); put(&outer, 0x40, size_t{16});
    CHECK(!call("condition", {0, at(&outer), 0, 0}, [&]() -> uint64_t { return condition("[A]", L"1", 1, 0, true); }));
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
    CHECK(lookup(&property, nullptr, 1500000002.f) == 7);                 // rounded value: Vanilla result
    CHECK(lookup(&property, L"1500000002", 1600000000.f) == 7);           // unrelated text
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

    rename(objects[0], L"ship 10"); rename(objects[1], L"Ship 9"); rename(objects[2], L"Anna");
    const auto shiftClick = [&] { shift = true; click(0); shift = false; };
    const Row original[3]{rows[0], rows[1], rows[2]};
    const auto order = [&](uint64_t a, uint64_t b, uint64_t c) {
        std::copy(original, original + 3, rows);
        return query() == 3 && rows[0].id == a && rows[1].id == b && rows[2].id == c;
    };
    std::sort(rows, rows + 3, [](const Row& a, const Row& b) { return a.id < b.id; });
    shiftClick(); CHECK(order(2, 3, 1));                                  // by type: 10, 20, 30
    shiftClick(); CHECK(order(3, 2, 1));                                  // by name, 9 before 10
    objects[2].guid = 10;
    shiftClick(); shiftClick(); CHECK(order(3, 2, 1));                    // same type: by name
    shiftClick(); shiftClick(); CHECK(order(original[0].id, original[1].id, original[2].id)); // game order
}
// NumericBoolean and the settings for the comparison between players
void settings(const NmbModule* module, const NmbApi* api, const std::string& ini) {
    const auto start = [&](const char* key, const char* value) {
        WritePrivateProfileStringA("Features", key, value, ini.c_str());
        hooks.clear(); groups = localOnly = 0;
        CHECK(module->init(api));
    };
    DeleteFileA(ini.c_str());
    start("NumericBoolean", "1");
    CHECK(!localOnly && groups == 4);
    CHECK(condition("[A]", L"2", 0, 0) && !condition("[A]", L"0", 0, 0) && condition("[A]", L"0", 0, 1));
    CHECK(condition("[A]", L"true", 0, 0, true) && !condition("[A]", L"true", 0, 0, false)); // not a number: Vanilla
    start("ValueMaps", "0");
    CHECK(!localOnly && groups == 3 && !hooks.count("lookup"));
    start("AssetValues", "0");
    CHECK(localOnly == 1 && groups == 2 && !hooks.count("assetdata") && !hooks.count("scriptindex"));
    DeleteFileA(ini.c_str());
}
}
int main(int argc, char** argv) {
    if (argc < 2) return 2;
    HMODULE dll = LoadLibraryA(argv[1]);
    if (!dll) { std::printf("load error %lu\n", GetLastError()); return 2; }
    auto describe = reinterpret_cast<const NmbModule* (__cdecl*)()>(GetProcAddress(dll, "NativeModDescribe"));
    CHECK(describe);
    if (!describe) return 1;
    CHECK(replaceImport(dll, "user32.dll", "GetAsyncKeyState", reinterpret_cast<void*>(&keyState)));
    CHECK(replaceImport(dll, "kernel32.dll", "GetModuleHandleW", reinterpret_cast<void*>(&moduleHandle)));
    const NmbMatchApiV1 match{sizeof match, NMB_MATCH_VERSION, local, setting, settingData};
    NmbApiWithMatch full{};
    full.match = &match;
    NmbApi& api = reinterpret_cast<NmbApi&>(full);
    api.size = sizeof full; api.version = NMB_ABI_VERSION;
    api.host_info = hostInfo; api.begin_group = begin; api.submit_group = submit; api.log = log; api.add_detour = add;
    info.executable_sha256 = "unknown";
    CHECK(!describe()->init(&api));
    CHECK(hooks.empty());
    for (int p = 1; p >= 0; --p) {
        hooks.clear(); groups = 0;
        info.executable_sha256 = ui::sites::executable[p];
        // The profile is chosen once per process in the game, repeated here.
        CHECK(describe()->init(&api) && groups == 4 && hooks.size() == 14);
        CHECK(hooks["compare"].rva == ui::sites::compare.rva[p]);
        behaviour();
        fakeImage(p);
        assetValues();
    }
    const std::string path = argv[1];
    settings(describe(), &api, path.substr(0, path.find_last_of("\\/") + 1) + "NativeUiExtensions.ini");
    if (!failed) std::puts("ok");
    return failed != 0;
}
