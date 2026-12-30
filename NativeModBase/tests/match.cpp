#include "../profiles.h"
#include "../match.h"
#include "offline_image.h"
#include <MinHook.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>

// Runs Vanilla's own publishing, comparison and mod switch code from both
// executables on synthetic objects, with the real hooks installed.
namespace {
using Bytes = unsigned char;
using Names = std::vector<std::string>;
namespace match = nmb::match;
unsigned failures{};
void Check(bool ok, const char* label) {
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", label);
    if (!ok) ++failures;
}
template<class T> void Put(void* ptr, size_t offset, T value) { std::memcpy(static_cast<Bytes*>(ptr) + offset, &value, sizeof value); }
bool Write(nmb_test::OfflineImage& image, size_t rva, const void* bytes, size_t length) {
    if (!image.Contains(rva, length)) return false;
    DWORD old{}, ignored{};
    auto* const dst = image.base + rva;
    if (!VirtualProtect(dst, length, PAGE_EXECUTE_READWRITE, &old)) return false;
    std::memcpy(dst, bytes, length);
    return VirtualProtect(dst, length, old, &ignored) && FlushInstructionCache(GetCurrentProcess(), dst, length);
}
template<class Fn> bool Redirect(nmb_test::OfflineImage& image, size_t rva, Fn fn) {
    Bytes code[]{0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xe0};
    Put(code, 2, reinterpret_cast<uintptr_t>(fn));
    return Write(image, rva, code, sizeof code);
}

struct Rvas {
    size_t allocate, allocateArray, release, ownIds, ownHandles, lobbyIds, activeMods, widen, displayCell;
    size_t setupCell, loaderCell, accountCell;
};
constexpr Rvas UbisoftRvas{0x43d2088, 0x43d2844, 0x43d2080, 0x3ba2b0, 0x3bbfc0, 0x3ba260, 0xe59920, 0x57310,
    0x62d1520, 0x62d08b0, 0x6409fb8, 0x62d5050};
constexpr Rvas SteamRvas{0x43d5968, 0x43d6124, 0x43d5960, 0x3bd5a0, 0x3bf2b0, 0x3bd550, 0xe5d2c0, 0x57310,
    0x62d6800, 0x62d5b88, 0x640f1e8, 0x62da320};

size_t live{};
void* Allocate(size_t size) { ++live; return std::malloc(size ? size : 1); }
void Release(void* ptr) { if (ptr) { --live; std::free(ptr); } }
void* NoIds(void* out) { std::memset(out, 0, 24); return out; }
void* Widen(void* out, const char*) { return out; }
Names installed;                       // active ordinary mods of the local peer
match::Handles* OwnHandles(match::Handles* out) {
    const auto n = installed.size();
    auto** data = static_cast<const char**>(Allocate(n * sizeof(char*)));
    for (size_t i = 0; i < n; ++i) {
        auto* copy = static_cast<char*>(Allocate(installed[i].size() + 1));
        std::memcpy(copy, installed[i].c_str(), installed[i].size() + 1);
        data[i] = copy;
    }
    *out = {data, data + n, data + n};
    return out;
}
match::Strings* ActiveMods(void*, match::Strings* out) {
    std::vector<match::String> all;
    for (const auto& name : installed) all.push_back(match::borrow(name));
    const match::Strings source{all.data(), all.data() + all.size(), all.data() + all.size()};
    return match::services.duplicate(out, &source);
}

struct Peer {
    alignas(8) Bytes manager[0x300]{}, current[0x140]{}, pending[0x140]{}, mods[0x300]{}, account[0x1700]{}, data[0x200]{};
    Bytes mapHead[0x40]{};
} p;
match::Handles& Shared(Bytes* setup) { return *reinterpret_cast<match::Handles*>(setup + 0x120); }
Names Read(const match::Handles& list) {
    Names out;
    for (auto* h = list.begin; h != list.end; ++h) out.emplace_back(*h ? *h : "");
    return out;
}
// A display entry has 0x60 bytes and keeps the original text at 0x30.
Names Category(size_t offset) {
    Names out;
    const auto& list = *reinterpret_cast<match::Vector<Bytes>*>(p.mods + offset);
    for (auto* e = list.begin; e != list.end; e += 0x60) out.emplace_back(reinterpret_cast<match::String*>(e + 0x30)->view());
    return out;
}
Names Matched() { return Category(0xF8); }
Names Extra() { return Category(0xE0); }
Names Missing() { return Category(0x110); }

void Modules(const char* rule, bool secondModule = false) {
    match::modules.clear();
    match::hostLine = "DLL: nativemodbase 1 (host)";
    match::begin("mod.rules", "1.2", "0123456789abcdef");
    match::setting("Rules", rule);
    match::finish(true);
    match::begin("mod.display", "3", "ffffffffff");
    match::local_only();
    match::finish(true);
    if (secondModule) { match::begin("mod.second", "1", "aaaabbbb"); match::finish(true); }
}
void VerifyEntries() {
    match::modules.clear();
    match::hostLine = "DLL: host";
    Check(match::lines().empty() && match::fold(42, match::lines()) == 42, "without modules nothing changes");
    Check(!match::setting("A", "1") && !match::local_only(), "no entries outside module init");
    match::begin("a", "1.0", "0123456789");
    Check(match::setting("Some rule", "on") && !match::setting("Some rule", "off") && match::setting_data("File", "abc", 3)
        && match::setting_data("Empty", nullptr, 0) && !match::setting_data("Null", nullptr, 1), "settings of a module");
    Check(!match::setting("", "1") && !match::setting("x", "") && !match::setting(" x", "1") && !match::setting("x", "1 ")
        && !match::setting("a|b", "1") && !match::setting("a", "<b>") && !match::setting("a\n", "1") && !match::setting("\xC3\xA4", "1")
        && !match::setting(nullptr, "1") && !match::setting(std::string(41, 'x').c_str(), "1")
        && match::setting(std::string(40, 'x').c_str(), "1"), "text limits");
    for (int i = 0; i < 64; ++i) match::setting(std::format("n{}", i).c_str(), "1");
    Check(match::registering->settings.size() == match::MaxSettings, "settings are bounded");
    match::registering->settings.resize(1);
    match::finish(true);
    {   // a value that changes after init, and a failing or invalid one
        static const char* now = "one";
        const auto read = [](char* out, uint32_t size, void* user) -> int {
            return user && !strcpy_s(out, size, *static_cast<const char**>(user)); };
        match::begin("live", "1", "00");
        Check(NmbMatchLive(&match::table, "Rules", read, &now) && !match::setting("Rules", "x") && match::setting_live("Bad", read, nullptr)
            && !match::setting_live("None", nullptr, nullptr), "live settings");
        match::finish(true);
        const auto last = [] { const auto all = match::lines(); return Names(all.end() - 2, all.end()); };
        Check(last() == Names{"DLL: live | Rules = one", "DLL: live | Bad = ?"}, "live value");
        now = "two";
        Check(last()[0] == "DLL: live | Rules = two", "changed live value");
        now = "<b>";
        Check(last()[0] == "DLL: live | Rules = ?", "invalid live value");
        auto old = match::table;
        old.size = offsetof(NmbMatchApiV1, setting_live);
        Check(!NmbMatchLive(&old, "Rules", read, &now), "older host");
        match::modules.pop_back();
    }
    match::begin("rejected", "1", "00"); match::setting("A", "1"); match::finish(false);
    match::begin("shown", "1", "00"); match::local_only(); match::finish(true);
    auto off = std::make_shared<nmb::Group>("a", "extra"), on = std::make_shared<nmb::Group>("a", "main");
    on->state = NMB_GROUP_ACTIVE;
    off->state = NMB_GROUP_DISABLED;
    match::groups = {on, off};
    Check(match::lines() == Names{"DLL: host", "DLL: a 1.0 (01234567)", "DLL: a | Some rule = on", "DLL: a | extra = off"},
        "readable lines, rejected and local modules are left out");
    const auto before = match::fold(42, match::lines());
    off->state = NMB_GROUP_ACTIVE;
    Check(before != 42 && match::fold(42, match::lines()) != before && match::fold(43, match::lines()) != match::fold(42, match::lines()),
        "checksum follows entries and group switches");
    match::groups.clear();
    match::modules.pop_back();
    Check(match::any(), "module compared by default");
    match::modules.clear();
}

using Publish = void* (*)(void*);
using Differs = uint8_t (*)(void*);
using List = match::Vector<Bytes>* (*)(void*);
using Own = match::Strings* (*)(match::Strings*);
using Apply = void (*)(void*, void*, const match::Strings*, void*, void*);

void VerifyLobby(nmb_test::OfflineImage& image, const match::Sites& s) {
    const auto publish = reinterpret_cast<Publish>(image.base + s.publish.rva);
    const auto differs = [&] { return reinterpret_cast<Differs>(image.base + s.differs.rva)(p.mods) != 0; };
    const auto own = [&] {
        match::Strings list{};
        reinterpret_cast<Own>(image.base + s.own.rva)(&list);
        Names out;
        for (auto* e = list.begin; e != list.end; ++e) out.emplace_back(e->view());
        match::services.destroy(&list);
        return out;
    };
    const Names ordinary{"A", "A much longer ordinary mod name", "[DLL] folder"};
    const Names native{"DLL: nativemodbase 1 (host)", "DLL: mod.rules 1.2 (01234567)", "DLL: mod.rules | Rules = one"};
    Names all = ordinary;
    all.insert(all.end(), native.begin(), native.end());
    installed = ordinary;
    Modules("one");

    publish(p.manager);
    Check(Read(Shared(p.pending)) == ordinary, "inactive host shares Vanilla's list only");
    match::enabled = true;
    publish(p.manager);
    Check(Read(Shared(p.pending)) == all, "host shares ordinary mods and native entries");
    publish(p.manager);
    match::rewrite(p.pending, match::lines());
    Check(Read(Shared(p.pending)) == all, "repeated publishing adds no duplicate");

    Check(!differs() && Matched().size() == all.size() && Extra().empty() && Missing().empty(), "equal peers have no difference");
    const auto blocks = live;
    differs();
    publish(p.manager);
    Check(live == blocks, "repeated comparison and publishing leak nothing");
    Check(own() == ordinary, "other users of the own mod list see no native entry");
    Modules("two");
    Check(differs() && Extra() == Names{"DLL: mod.rules | Rules = two"} && Missing() == Names{"DLL: mod.rules | Rules = one"}
        && Matched().size() == all.size() - 1, "changed setting names both values");
    Modules("one", true);
    Check(differs() && Extra() == Names{"DLL: mod.second 1 (aaaabbbb)"} && Missing().empty(), "additional native module of the client");
    match::enabled = false;
    Check(differs() && Missing().size() == native.size() && Extra().empty(), "client without NativeModBase sees what is missing");
    match::enabled = true;
    Modules("one");
    installed = {"A", "[DLL] folder"};
    Check(differs() && Missing() == Names{ordinary[1]}, "ordinary differences stay as they are");
    installed = ordinary;

    Modules("one", true);
    reinterpret_cast<List>(image.base + s.list.rva)(p.mods);
    auto shown = Category(0x98);
    std::ranges::sort(shown);
    auto expected = all;
    expected.push_back("DLL: mod.second 1 (aaaabbbb)");
    std::ranges::sort(expected);
    Check(shown == expected && own() == ordinary, "popup list contains the entries of both peers once");
    Modules("one");

    // Vanilla starts a mod reload when the wanted list differs from the own one.
    std::vector<match::String> wanted;
    for (const auto& name : all) wanted.push_back(match::borrow(name));
    const match::Strings lobby{wanted.data(), wanted.data() + wanted.size(), wanted.data() + wanted.size()};
    void* noIds[3]{};
    Bytes done[0x40]{}, cancel[0x40]{};
    reinterpret_cast<Apply>(image.base + s.apply.rva)(p.mods, noIds, &lobby, done, cancel);
    uint32_t state{};
    std::memcpy(&state, p.mods + 0x1A8, sizeof state);
    Check(state == 3 && wanted.size() == all.size(), "native entries never start a mod reload");
}

uint64_t sent{};
uint64_t Send(void*, uint16_t, uint64_t value) { sent = value; return 7; }
uint64_t CopySetup(void*, void**, void**) { return 9; }
void VerifyCommit() {
    const auto saved = match::originals;
    match::originals.checksum = Send;
    match::originals.copy = CopySetup;
    Modules("one");
    const auto entries = match::lines();
    Check(match::Checksum(nullptr, 0, 42) == 7 && sent == match::fold(42, entries), "checksum carries the entries");
    match::enabled = false;
    match::Checksum(nullptr, 0, 42);
    Check(sent == 42, "inactive host sends Vanilla's checksum");
    match::enabled = true;

    match::rewrite(p.current, entries);
    const auto copy = [](size_t offset) { return match::Copy(p.manager, reinterpret_cast<void**>(p.manager + offset), nullptr); };
    Check(copy(0x50) == 9 && Read(Shared(p.current)) == entries && Read(Shared(p.pending)).size() == installed.size() + entries.size(),
        "lobby setup keeps the entries");
    Check(copy(0x30) == 9 && Read(Shared(p.current)).empty(), "running game and savegames contain no entry");
    match::services.assign(&Shared(p.current), nullptr, nullptr);
    match::originals = saved;
}
}

int wmain(int argc, wchar_t** argv) {
    if (argc != 3) return 2;
    const bool steam = !std::wcscmp(argv[2], L"steam");
    if (!steam && std::wcscmp(argv[2], L"ubisoft")) return 2;
    const auto& s = steam ? match::Steam : match::Ubisoft;
    const auto& r = steam ? SteamRvas : UbisoftRvas;
    VerifyEntries();
    nmb_test::OfflineImage image;
    if (!image.Load(argv[1], nmb::Profiles[steam ? 1 : 0].hash)) return 2;
    Check(!match::prepare(nullptr, !steam, image.base) && !match::prepare(nullptr, steam, nullptr), "opposite image is rejected");
    for (const auto* span : {&s.publish, &s.own, &s.differs, &s.list, &s.apply, &s.checksum, &s.copy, &s.assign, &s.duplicate, &s.destroy}) {
        const size_t last = span->rva + span->size - 1;
        const Bytes prior = image.base[last], changed = prior ^ 0x80;
        if (!Write(image, last, &changed, 1)) return 2;
        Check(!match::prepare(nullptr, steam, image.base) && match::plan.empty(), "changed dependency makes the provider unavailable");
        if (!Write(image, last, &prior, 1)) return 2;
    }
    if (!match::prepare(nullptr, steam, image.base)) return 2;
    nmb::HookRegistry reserved;
    match::reserve(reserved, image.base, steam);
    Check(reserved.reservations().size() == match::plan.size() && !reserved.rejection(), "every hook target is reserved");

    // Vanilla's delete is a jump directly in front of its new.
    int32_t distance{};
    std::memcpy(&distance, image.base + r.release + 1, sizeof distance);
    if (image.base[r.release] != 0xE9) return 2;
    if (!Redirect(image, r.allocate, Allocate) || !Redirect(image, r.allocateArray, Allocate) || !Redirect(image, r.release + 5 + distance, Release)
        || !Redirect(image, r.ownIds, NoIds) || !Redirect(image, r.lobbyIds, NoIds) || !Redirect(image, r.ownHandles, OwnHandles)
        || !Redirect(image, r.activeMods, ActiveMods) || !Redirect(image, r.widen, Widen)) return 2;
    const auto cell = [&](size_t rva, void* value) { return Write(image, rva, &value, sizeof value); };
    // The game keeps pointers to the second base of both managers.
    if (!cell(r.setupCell, p.manager + 8) || !cell(r.displayCell, p.mods + 8) || !cell(r.loaderCell, p.data) || !cell(r.accountCell, p.account)) return 2;
    Put(p.manager, 0x30, &p.current[0]);
    Put(p.manager, 0x50, &p.pending[0]);
    Put(p.account, 0x15F8, &p.data[0]);
    Put(p.data, 0x121, uint8_t{1});
    for (size_t i : {0, 8, 16}) Put(p.mapHead, i, &p.mapHead[0]);
    Put(p.mapHead, 0x18, uint16_t{0x101});
    Put(p.mods, 0x168, &p.mapHead[0]);

    nmb::HookRegistry registry;
    for (const auto& hook : match::hooks(nullptr)) registry.require(hook);
    if (MH_Initialize() != MH_OK) return 2;
    bool created = registry.create_all([](const nmb::HookSpec& h) { return MH_CreateHook(h.target, h.detour, h.original) == MH_OK; });
    Check(created && registry.hooks().size() == 7 && MH_EnableHook(MH_ALL_HOOKS) == MH_OK, "all seven hooks install");
    if (failures) return 1;
    VerifyLobby(image, s);
    VerifyCommit();
    MH_DisableHook(MH_ALL_HOOKS);
    MH_Uninitialize();
    std::printf("%u failure(s)\n", failures);
    return failures ? 1 : 0;
}
