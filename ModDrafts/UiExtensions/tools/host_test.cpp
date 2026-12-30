// The real NativeModBase detour host installs all hooks of the module in a
// mapped, never started game image: host_test MODULE.asi EXE PROFILE
// Conditions run the original comparison, a tab click the original handler.
#include <Windows.h>
#include "api.h"
#include "shared_host.h"
#include "tests/source_identity.h"
#include "sites.h"
#include "rules.h"
#include <MinHook.h>
#include <cstdio>
#include <array>
#include <string>
#define CHECK(x) do { if (!(x)) { printf("BAD line %d: %s\n", __LINE__, #x); fflush(stdout); TerminateProcess(GetCurrentProcess(), 1); } } while (false)
static const std::vector<NmbCapability> caps{{sizeof(NmbCapability), NMB_ABI_VERSION, NMB_CAP_LOADER_PASS}};
static nmb::Policies policies(caps);
static nmb::SharedHost shared(policies);
static NmbHostInfo info{};
template<class T> void put(void* p, size_t o, T v) { memcpy(static_cast<char*>(p) + o, &v, sizeof v); }
static HMODULE image;
static HMODULE WINAPI moduleHandle(LPCWSTR name) { return name ? GetModuleHandleW(name) : image; }
// The module must take the mapped game for the running program.
static void redirect(HMODULE dll) {
    auto* b = reinterpret_cast<char*>(dll);
    const auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(b + reinterpret_cast<IMAGE_DOS_HEADER*>(b)->e_lfanew);
    const auto real = reinterpret_cast<uint64_t>(GetProcAddress(GetModuleHandleA("kernel32.dll"), "GetModuleHandleW"));
    auto* d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(b + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    int n = 0;
    for (; d->Name; ++d) for (auto* e = reinterpret_cast<uint64_t*>(b + d->FirstThunk); *e; ++e) if (*e == real) {
        DWORD o; CHECK(VirtualProtect(e, 8, PAGE_READWRITE, &o)); *e = reinterpret_cast<uint64_t>(&moduleHandle); ++n; }
    CHECK(n == 1);
}
static char* asset;
static void* __fastcall findAsset(void*, uint32_t guid) { return guid == 101 ? asset : nullptr; }
int wmain(int argc, wchar_t** argv) {
    CHECK(argc == 4);
    const int p = _wtoi(argv[3]);
    const auto hash = nmb_test::Sha256(nmb_test::ReadAll(argv[2]));
    CHECK(hash == ui::sites::executable[p]);
    info.size = sizeof info; info.abi_version = NMB_ABI_VERSION; info.executable_sha256 = hash.c_str();
    image = LoadLibraryExW(argv[2], nullptr, DONT_RESOLVE_DLL_REFERENCES);
    CHECK(image);
    auto* base = reinterpret_cast<unsigned char*>(image);
    const auto size = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew)->OptionalHeader.SizeOfImage;
    NmbApi api{};
    api.size = sizeof api; api.version = NMB_ABI_VERSION;
    api.host_info = +[]() -> const NmbHostInfo* { return &info; };
    api.log = +[](const char* t) { puts(t); };
    api.begin_group = +[](const char* id) { return shared.begin(id); };
    api.submit_group = +[](int ok) -> int { return policies.submit_group(ok != 0); };
    api.subscribe = +[](const char* id, NmbPolicy f, void* user) -> int { return policies.subscribe(id, f, user); };
    api.add_detour = +[](const NmbDetour* d) -> int { return shared.add(d); };
    const auto dll = LoadLibraryW(argv[1]);
    CHECK(dll);
    redirect(dll);
    const auto* module = reinterpret_cast<const NmbModule* (__cdecl*)()>(GetProcAddress(dll, "NativeModDescribe"))();
    CHECK(policies.begin(module->id) && policies.finish(module->init(&api) != 0));
    nmb::HookRegistry hooks;
    auto& engine = shared.detours;
    engine.validate(base, size, hash.c_str(), hooks);
    shared.describe();
    for (const auto& g : policies.groups()) if (!g->valid()) printf("%s\n", g->reason.c_str());
    CHECK(engine.require(hooks));
    printf("groups %zu hooks %zu\n", policies.groups().size(), hooks.hooks().size());
    CHECK(policies.groups().size() == 4 && hooks.hooks().size() == 14);
    for (const auto& g : policies.groups()) CHECK(g->valid());
    // Drawing the list again is replaced by a return.
    auto* click = base + ui::sites::tabClick.rva[p];
    unsigned char* redraw = click + 0x3b + 5 + *reinterpret_cast<int32_t*>(click + 0x3c);
    CHECK(click[0x3b] == 0xe9);
    DWORD old{};
    CHECK(VirtualProtect(redraw, 1, PAGE_EXECUTE_READWRITE, &old));
    *redraw = 0xc3;
    CHECK(MH_Initialize() == MH_OK);
    CHECK(hooks.create_all([](const nmb::HookSpec& s) { return MH_CreateHook(s.target, s.detour, s.original) == MH_OK && MH_QueueEnableHook(s.target) == MH_OK; }));
    CHECK(engine.verify() && MH_ApplyQueued() == MH_OK);
    policies.publish(); engine.publish(); shared.publish(true);

    static unsigned char* image_base = base;
    AddVectoredExceptionHandler(1, +[](EXCEPTION_POINTERS* e) -> LONG {
        printf("fault %lx at rva %llx, address %llx\n", e->ExceptionRecord->ExceptionCode, (unsigned long long)(e->ContextRecord->Rip - (DWORD64)image_base), (unsigned long long)e->ExceptionRecord->ExceptionInformation[1]);
        const auto* sp = reinterpret_cast<const uint64_t*>(e->ContextRecord->Rsp);
        for (int i = 0; i < 40; ++i) if (sp[i] - (uint64_t)image_base < 0x5000000) printf(" %llx", (unsigned long long)(sp[i] - (uint64_t)image_base));
        puts(""); fflush(stdout); TerminateProcess(GetCurrentProcess(), 3); return 0; });
    alignas(16) std::array<char, 0x400> element{}, value{}, scene{}, button{};
    const auto compare = [&](const char* expression, const wchar_t* text, int type, int op, int expected) {
        const size_t n = strlen(expression), w = wcslen(text);
        put(&element, 0x28, expression); put(&element, 0x38, n); put(&element, 0x40, n < 16 ? size_t(16) : n);
        put(&element, 0x48, type); put(&element, 0x4c, op); put(&element, 0x54, expected);
        put(&value, 8, text); put(&value, 0x18, w); put(&value, 0x20, w < 8 ? size_t(8) : w);
        return reinterpret_cast<uint8_t (*)(void*, void*, void*)>(base + ui::sites::compare.rva[p])(nullptr, element.data(), value.data()) != 0;
    };
    CHECK(compare("[A] vs [B]", L"5 vs 4", 1, 5, 0) && !compare("[A] vs [B]", L"4 vs 5", 1, 5, 0));
    CHECK(compare("[A]", L"0", 1, 10, 0) && compare("[A]", L"0", 1, 11, 0)); // the outer hook inverts 11
    puts("extensions ok"); fflush(stdout);
    std::vector<char> data(0x2000);
    put(&scene, 0x98, data.data()); data[0x1f79] = 1;
    const auto press = [&](int16_t tab, int16_t open) {
        put(&button, 0x334, tab); put(&scene, 0xac, open); put(&scene, 0x110, uint64_t(3));
        reinterpret_cast<void (*)(void*, void*)>(click)(scene.data(), button.data());
        int16_t now; memcpy(&now, &scene[0xac], 2); uint64_t page; memcpy(&page, &scene[0x110], 8);
        return now == tab && page == 0; // the original handler selected the tab and went to page one
    };
    CHECK(press(2, 0) && press(2, 2));
    puts("tab click ok"); fflush(stdout);
    // Original resolver, property getters and text function with a synthetic asset.
    alignas(16) static std::array<char, 0x100> props[3], object, collection;
    asset = object.data();
    const uint16_t keys[3]{0x13c, 0x2e1, 0x2e4};
    for (int i = 0; i < 3; ++i) { put(asset, 8 + i * 2, keys[i]); put(asset, 0x10 + i * 8, props[i].data()); }
    put(asset, 0x28, uint64_t(3));
    put(props[0].data(), 0x20, 55.f); put(props[0].data(), 0x28, 92.5f);
    put(props[1].data(), 0x14, 5); put(props[1].data(), 0x38, uint8_t(1));
    put(props[2].data(), 0x2c, 4); put(props[2].data(), 0x34, 400);
    static void* table[4]{nullptr, nullptr, nullptr, reinterpret_cast<void*>(&findAsset)};
    static void* manager = table;
    void* managerPointer = &manager;
    CHECK(VirtualProtect(base + ui::sites::assetManager[p], 8, PAGE_READWRITE, &old));
    put(base, ui::sites::assetManager[p], managerPointer);
    using Resolve = void (*)(void*, void*, void*, int, void*);
    const auto resolve = reinterpret_cast<Resolve>(base + ui::sites::assetData.rva[p]);
    alignas(16) std::array<char, 0x100> accessor{}, path{}, words{}, atom{}, text{}, result{};
    const auto ask = [&](uint32_t guid, const char* word, int index = 0, int tag = 0) -> std::wstring {
        put(&accessor, 8, guid); put(&atom, 8, ui::crc32(word)); put(&words, 0, &atom); put(&path, 8, uint64_t(1)); put(&path, 0x10, &words);
        text = {}; put(&text, 0x20, uint64_t(7)); result = {}; put(&result, 0, tag); put(&result, 8, &text);
        resolve(accessor.data(), nullptr, path.data(), index, result.data());
        int now, position; memcpy(&now, &result[0], 4); memcpy(&position, &result[0x18], 4);
        uint64_t n; memcpy(&n, &text[0x18], 8);
        if (now == 4) { CHECK(position == index + 1); return std::wstring(reinterpret_cast<wchar_t*>(&text[8]), n); }
        CHECK(now == tag && position == index && !n);
        return L"?";
    };
    CHECK(ask(101, "AttackRange") == L"55" && ask(101, "LineOfSightRange") == L"92.5" && ask(101, "MaxStackSize") == L"5");
    CHECK(ask(101, "TransferBlocked") == L"true" && ask(101, "SlotCount") == L"4" && ask(101, "StackLimit") == L"400");
    CHECK(ask(102, "AttackRange") == L"?" && ask(101, "Unknown") == L"?" && ask(101, "AttackRange", 1, 3) == L"?");
    put(asset, 8, uint16_t(0x13d));
    CHECK(ask(101, "AttackRange") == L"?" && ask(101, "SlotCount") == L"4");
    // Every word through the original getter of its property.
    const uint16_t ids[]{3, 0x11a, 0x123, 0x12c, 0x13b, 0x13c, 0x142, 0x168, 0x16f, 0x1fa, 0x2e1, 0x2e2, 0x2e4, 0x301, 0x302, 0x304, 0x316, 0x319};
    CHECK(std::size(ids) == std::size(ui::sites::propertyGetter));
    put(asset, 0x28, uint64_t(1)); // one property, the game expects sorted IDs
    int n = 2000;
    for (const auto& word : ui::assetWords) {
        ++n;
        props[0] = {}; put(asset, 8, ids[static_cast<size_t>(word.property)]);
        std::wstring expected = std::to_wstring(n);
        if (word.type == ui::Float) put(props[0].data(), word.offset, float(n));
        else if (word.type == ui::Boolean) { put(props[0].data(), word.offset, uint8_t(1)); expected = L"true"; }
        else if (word.type == ui::Integer64) put(props[0].data(), word.offset, int64_t(n)); // longer text needs the heap of the game
        else put(props[0].data(), word.offset, n);
        const auto byHash = [&](uint32_t hash) { const auto shown = [&] { put(&accessor, 8, 101u); put(&atom, 8, hash); put(&words, 0, &atom); put(&path, 8, uint64_t(1)); put(&path, 0x10, &words);
            text = {}; put(&text, 0x20, uint64_t(7)); result = {}; put(&result, 8, &text); resolve(accessor.data(), nullptr, path.data(), 0, result.data()); }; shown();
            uint64_t length; memcpy(&length, &text[0x18], 8); return std::wstring(reinterpret_cast<wchar_t*>(&text[8]), length < 8 ? length : 0) + (length < 8 ? L"" : L"long"); };
        const std::wstring got = byHash(word.hash);
        if (got != expected && !(expected.size() > 7 && got == L"long")) printf("word %d: %ls\n", n - 2000, got.c_str());
        CHECK(got == expected || (expected.size() > 7 && got == L"long"));
        put(asset, 8, uint16_t(0x7ff)); { const auto none = byHash(word.hash); if (!none.empty()) printf("word %d without property: %ls\n", n - 2000, none.c_str()); CHECK(none.empty()); }
    }
    puts("38 words ok"); fflush(stdout);
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f); QueryPerformanceCounter(&a);
    for (int i = 0; i < 200000; ++i) resolve(accessor.data(), nullptr, path.data(), 1, result.data());
    QueryPerformanceCounter(&b);
    printf("hooked call without a new word: %.2f us\n", double(b.QuadPart - a.QuadPart) * 1e6 / f.QuadPart / 200000);
    // Original comparison. The numeric parsers need imports that are not bound here.
    put(&element, 0x50, uint8_t(1));
    CHECK(compare("[A]", L"true", 0, 0, 0) && !compare("[A]", L"false", 0, 0, 0) && compare("[A]", L"false", 0, 1, 0));
    printf("OK %s\n", hash.substr(0, 8).c_str());
    fflush(stdout);
    TerminateProcess(GetCurrentProcess(), 0);
}
