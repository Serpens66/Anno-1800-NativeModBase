#pragma once
#include "groups.h"
#include "hook_registry.h"
#include "layouts/offsets.h"
#include "match_api.h"
#include <Windows.h>
#include <bcrypt.h>
#include <atomic>
#include <cstring>
#include <format>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// Multiplayer comparison of native modules through Vanilla's own mod list.
// The host adds readable entries to the list the lobby shares. A joining peer
// sees differences in Vanilla's popup, even without NativeModBase. The data
// checksum additionally carries all entries, so Vanilla refuses "ready".
namespace nmb::match {
namespace fields = anno1800::game;

// A colon cannot occur in a folder name, so no ordinary mod has this prefix.
inline constexpr std::string_view Prefix = "DLL: ";
inline constexpr size_t MaxText = 40, MaxSettings = 32;

struct Module {
    std::string id, version, hash;
    bool local{};
    struct Setting { std::string label, value; NmbMatchValue read{}; void* user{}; };
    std::vector<Setting> settings;
};
// Written during startup only, read after activation.
inline std::vector<Module> modules;
inline std::vector<GroupPtr> groups;
inline std::string hostLine;
inline Module* registering{};
inline std::atomic<bool> enabled{false};
inline void (*report)(std::string_view) = nullptr;

inline bool valid_text(const char* text) noexcept {
    if (!text) return false;
    const auto size = strnlen(text, MaxText + 1);
    if (!size || size > MaxText || text[0] == ' ' || text[size - 1] == ' ') return false;
    // The popup may interpret markup, and '|' separates the parts of a line.
    for (size_t i = 0; i < size; ++i)
        if (text[i] < 0x20 || text[i] > 0x7E || std::strchr("<>[]&%\\\"|", text[i])) return false;
    return true;
}
inline uint64_t hash(std::string_view data, uint64_t seed = 0xcbf29ce484222325u) noexcept {
    for (const unsigned char c : data) seed = (seed ^ c) * 0x100000001b3u;
    return seed;
}

inline void begin(const char* id, const char* version, std::string fileHash) {
    fileHash.resize((std::min)(fileHash.size(), size_t{8}));
    modules.push_back({id, valid_text(version) ? version : "?", std::move(fileHash)});
    registering = &modules.back();
}
inline void finish(bool accepted) noexcept {
    if (registering && !accepted) modules.pop_back();
    registering = nullptr;
}
inline int __cdecl local_only() noexcept {
    if (!registering) return 0;
    registering->local = true;
    return 1;
}
inline int add(const char* label, const char* value, NmbMatchValue read, void* user) noexcept try {
    if (!registering || !valid_text(label) || !valid_text(value) || registering->settings.size() == MaxSettings) return 0;
    for (const auto& s : registering->settings) if (s.label == label) return 0;
    registering->settings.push_back({label, value, read, user});
    return 1;
} catch (...) { return 0; }
inline int __cdecl setting(const char* label, const char* value) noexcept { return add(label, value, nullptr, nullptr); }
inline int __cdecl setting_live(const char* label, NmbMatchValue read, void* user) noexcept {
    return read ? add(label, "?", read, user) : 0;
}
inline int __cdecl setting_data(const char* label, const void* data, uint32_t size) noexcept {
    if (size && !data) return 0;
    char value[17];
    _snprintf_s(value, sizeof value, _TRUNCATE, "%016llx",
        static_cast<unsigned long long>(hash({static_cast<const char*>(data), size})));
    return setting(label, value);
}
inline constexpr NmbMatchApiV1 table{sizeof(NmbMatchApiV1), NMB_MATCH_VERSION, local_only, setting, setting_data, setting_live};

inline bool any() noexcept {
    for (const auto& m : modules) if (!m.local) return true;
    return false;
}
// Group states are read each time, because groups can be switched at runtime.
inline std::vector<std::string> lines() {
    std::vector<std::string> out;
    if (!any()) return out;
    if (!hostLine.empty()) out.push_back(hostLine);
    for (const auto& m : modules) {
        if (m.local) continue;
        out.push_back(std::format("{}{} {} ({})", Prefix, m.id, m.version, m.hash));
        for (const auto& s : m.settings) {
            char now[MaxText + 1]{};
            const bool live = s.read && s.read(now, sizeof now, s.user) == 1 && valid_text(now);
            out.push_back(std::format("{}{} | {} = {}", Prefix, m.id, s.label, live ? now : s.value));
        }
        for (const auto& g : groups)
            if (g->owner == m.id && !g->active()) out.push_back(std::format("{}{} | {} = off", Prefix, m.id, g->id));
    }
    return out;
}
// Without entries the checksum stays exactly Vanilla's.
inline uint64_t fold(uint64_t checksum, const std::vector<std::string>& entries) noexcept {
    if (entries.empty()) return checksum;
    uint64_t h = hash({});
    for (const auto& line : entries) h = hash({"\n", 1}, hash(line, h));
    return checksum ^ (h ? h : 1);
}

// Vanilla's containers. Memory inside them belongs to Vanilla's allocator, so
// only its own functions create or release it.
struct String {
    union { char text[16]; const char* data; };
    uint64_t size, capacity;
    std::string_view view() const noexcept { return {capacity >= 16 ? data : text, static_cast<size_t>(size)}; }
};
template<class T> struct Vector { T *begin, *end, *capacity; };
using Strings = Vector<String>;
using Handles = Vector<const char*>;
static_assert(sizeof(String) == 32 && sizeof(Strings) == 24);

inline bool ours(std::string_view text) noexcept { return text.starts_with(Prefix); }
inline String borrow(const std::string& text) noexcept {
    String s{};
    s.size = s.capacity = text.size();
    if (text.size() < 16) { std::memcpy(s.text, text.data(), text.size()); s.capacity = 15; }
    else s.data = text.c_str();
    return s;
}

struct Originals {
    void* (*publish)(void* manager);
    Strings* (*own)(Strings* out);
    uint64_t (*differs)(void* mods);
    void* (*list)(void* mods);
    uint64_t (*apply)(void* mods, void* modio, const Strings* local, void* done, void* failed);
    uint64_t (*checksum)(void* online, uint16_t participant, uint64_t value);
    uint64_t (*copy)(void* manager, void** target, void** source);
};
inline Originals originals{};
struct Services {
    void (*assign)(Handles* list, const char* const* begin, const char* const* end); // copies each text
    Strings* (*duplicate)(Strings* out, const Strings* source);
    void (*destroy)(Strings* list);
};
inline Services services{};

inline void failed(const char* where) noexcept {
    try { if (report) report(std::format("match: {} failed\r\n", where)); } catch (...) {}
}
// Replaces all native entries of a setup. Vanilla's assign would read freed
// texts when given its own elements, therefore everything is copied first.
inline void rewrite(void* setup, const std::vector<std::string>& entries) {
    if (!setup) return;
    auto* list = reinterpret_cast<Handles*>(static_cast<unsigned char*>(setup) + fields::GameSetup::activeLocalMods.offset);
    std::vector<std::string> names;
    bool changed = !entries.empty();
    for (auto* p = list->begin; p != list->end; ++p) {
        const std::string_view name = *p ? *p : "";
        if (ours(name)) changed = true;
        else names.emplace_back(name);
    }
    if (!changed) return;
    names.insert(names.end(), entries.begin(), entries.end());
    std::vector<const char*> view;
    for (const auto& name : names) view.push_back(name.c_str());
    services.assign(list, view.data(), view.data() + view.size());
}
inline void* setup_at(void* manager, size_t offset) noexcept {
    void* setup;
    std::memcpy(&setup, static_cast<unsigned char*>(manager) + offset, sizeof setup);
    return setup;
}

inline thread_local unsigned comparing = 0;
struct Comparing { Comparing() { ++comparing; } ~Comparing() { --comparing; } };

// The local peer writes its active mods into the next setup.
inline void* Publish(void* manager) {
    auto* result = originals.publish(manager);
    if (enabled.load(std::memory_order_acquire)) try {
        rewrite(setup_at(manager, fields::GameSetupManager::pendingSetup.offset), lines());
    } catch (...) { failed("publishing entries"); }
    return result;
}
// Own active mods. Many users, only the lobby comparison may see our entries.
inline Strings* Own(Strings* out) {
    auto* result = originals.own(out);
    if (comparing && enabled.load(std::memory_order_acquire)) try {
        const auto entries = lines();
        if (entries.empty()) return result;
        std::vector<String> all(out->begin, out->end);
        for (const auto& line : entries) all.push_back(borrow(line));
        const Strings source{all.data(), all.data() + all.size(), all.data() + all.size()};
        Strings fresh{};
        services.duplicate(&fresh, &source);
        auto old = *out;
        *out = fresh;
        services.destroy(&old);
    } catch (...) { failed("comparing own entries"); }
    return result;
}
inline uint64_t Differs(void* mods) { Comparing scope; return originals.differs(mods); }
inline void* List(void* mods) { Comparing scope; return originals.list(mods); }
// Vanilla would look for every entry as an installable mod and then fail.
inline uint64_t Apply(void* mods, void* modio, const Strings* local, void* done, void* cancel) {
    std::vector<String> kept;
    bool changed = false;
    for (const auto* s = local->begin; s != local->end; ++s)
        if (ours(s->view())) changed = true;
        else kept.push_back(*s); // borrowed, Vanilla copies its input
    if (!changed) return originals.apply(mods, modio, local, done, cancel);
    const Strings filtered{kept.data(), kept.data() + kept.size(), kept.data() + kept.size()};
    return originals.apply(mods, modio, &filtered, done, cancel);
}
inline uint64_t Checksum(void* online, uint16_t participant, uint64_t value) {
    if (enabled.load(std::memory_order_acquire)) try { value = fold(value, lines()); }
    catch (...) { failed("checksum"); value = ~value; } // refuse rather than pretend a match
    return originals.checksum(online, participant, value);
}
// The running game's setup goes into savegames. They must not require modules.
inline uint64_t Copy(void* manager, void** target, void** source) {
    const auto result = originals.copy(manager, target, source);
    if (reinterpret_cast<unsigned char*>(target) == static_cast<unsigned char*>(manager) + fields::GameSetupManager::currentSetup.offset)
        try { rewrite(*target, {}); } catch (...) { failed("cleaning the running setup"); }
    return result;
}

struct Span { uint32_t rva; ULONG size; const char* sha256; };
struct Sites { Span publish, own, differs, list, apply, checksum, copy, assign, duplicate, destroy; };
inline constexpr Sites Ubisoft{
    {0x340810, 0xce, "2b88c9fa760aad833afd8544388a6983b343062d0bf363d71f90bda52a3506a9"},
    {0x3bbec0, 0x46, "32dfcfc2e9a081e87c8dea54abb5954786fce561a7783ed17cf395f01f0bcea5"},
    {0x3c18d0, 0x336, "6a52c373205844196f713914f4352fd1313690b09bed545d7d0a48cb3514c12b"},
    {0x3bdd50, 0x33d, "ce3e653eb3a699bf821d785f2e9d5bc574ed18804730bc1224d15125e429abc4"},
    {0x3ba430, 0xf87, "d29829fd7f0138a45253ef608109ea42dd4e2bd824dec60fd3cad83f1fff53d3"},
    {0x3e5600, 0xfc, "78f60cbf3fcd760102fc1178b792dc334b9cd0827d06d0448e838a932dd5dc83"},
    {0x352440, 0xdd, "58fd1be6e7a65413bf6a2f2477630f7c362ac57c8d10a40572eb55b3d10f2e10"},
    {0x22f0190, 0x204, "2b4897f3b8cfb81ab040defb95209250a6cb61248463ec1001e957ae6bcdbad6"},
    {0xba940, 0x9d, "89d36ff076ce4711c19984a032c15bc62a5b606bd4b9e2ef82ddc3413b5962ea"},
    {0x54310, 0x98, "468116c759fca30f7208edfa539ab910f0202d976d08ba3199bc6a07db98f961"}};
inline constexpr Sites Steam{
    {0x343b00, 0xce, "6e04debb28a80da3612619448d0ec32bc1e5435295fa4222e2f32068f50687b9"},
    {0x3bf1b0, 0x46, "efc7c8c6cedfa96a5590a3517e88471ef89f564da3105e8caa069683b789aa59"},
    {0x3c4bc0, 0x336, "2ff20e3e2bebd103964c471ef349a787d629fc6b075a5e954587866ac95b7c36"},
    {0x3c1040, 0x33d, "875df2791bb039da96900b71cda776b241e883d601e1f19f14bc1759300aa3d7"},
    {0x3bd720, 0xf87, "ff1df640c6978cf6c75a25f5edd67f55a2ba91a1a859e6d2e78d5bc5307e9718"},
    {0x3e88f0, 0xfc, "4ca41d4814725d1bb454b4710a7ad393fb4f6d54fe24a347e8ae05d673ca3ba0"},
    {0x355730, 0xdd, "51f6f4ae160a9221bc4df8db114210f3f0af8ec72a701ff159da9dcc4779414c"},
    {0x22f3b40, 0x204, "1bbd86c01e0ff6123996ddde240e1a9fb273cb1c8f3465d01001048070f4c565"},
    {0xba940, 0x9d, "89d36ff076ce4711c19984a032c15bc62a5b606bd4b9e2ef82ddc3413b5962ea"},
    {0x54310, 0x98, "d1e08d7ea3c2556be77cb2af17052d6b77d23a9c1a69f94b01c05a572c853ecd"}};

inline bool matches(BCRYPT_ALG_HANDLE alg, unsigned char* image, const Span& span) noexcept {
    unsigned char digest[32]{};
    if (BCryptHash(alg, nullptr, 0, image + span.rva, span.size, digest, sizeof digest) < 0) return false;
    constexpr char hex[] = "0123456789abcdef";
    for (size_t i = 0; i < sizeof digest; ++i)
        if (span.sha256[2*i] != hex[digest[i] >> 4] || span.sha256[2*i+1] != hex[digest[i] & 15]) return false;
    return true;
}
inline std::vector<HookSpec> plan;
inline bool prepare(const char*, bool steam, unsigned char* image) {
    services = {};
    plan.clear();
    if (!image) return false;
    const auto& s = steam ? Steam : Ubisoft;
    BCRYPT_ALG_HANDLE alg{};
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) return false;
    bool valid = true;
    for (const auto* span : {&s.publish, &s.own, &s.differs, &s.list, &s.apply, &s.checksum, &s.copy,
            &s.assign, &s.duplicate, &s.destroy})
        valid = valid && matches(alg, image, *span);
    BCryptCloseAlgorithmProvider(alg, 0);
    if (!valid) return false;
    services = {reinterpret_cast<decltype(Services::assign)>(image + s.assign.rva),
        reinterpret_cast<decltype(Services::duplicate)>(image + s.duplicate.rva),
        reinterpret_cast<decltype(Services::destroy)>(image + s.destroy.rva)};
    const auto hook = [&](const char* id, const Span& span, auto detour, auto& original) {
        plan.push_back({id, image + span.rva, reinterpret_cast<void*>(detour), reinterpret_cast<void**>(&original)});
    };
    hook("match.publish", s.publish, Publish, originals.publish);
    hook("match.own", s.own, Own, originals.own);
    hook("match.differs", s.differs, Differs, originals.differs);
    hook("match.list", s.list, List, originals.list);
    hook("match.apply", s.apply, Apply, originals.apply);
    hook("match.checksum", s.checksum, Checksum, originals.checksum);
    hook("match.copy", s.copy, Copy, originals.copy);
    return true;
}
inline std::span<const HookSpec> hooks(const char*) { return plan; }
inline void reserve(HookRegistry& reserved, unsigned char* base, bool steam) {
    const auto& s = steam ? Steam : Ubisoft;
    for (const auto* span : {&s.publish, &s.own, &s.differs, &s.list, &s.apply, &s.checksum, &s.copy})
        reserved.reserve(base + span->rva);
}
} // namespace nmb::match
