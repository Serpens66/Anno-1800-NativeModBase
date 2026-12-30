/* Offline: registers the real serp_luaext.dll with NativeModBase's own conflict rules, together with all places
   the host and NativeEnumExtensions claim. Uses the program files as data only, the game never starts.
   Usage: collide <Anno1800.exe> <ubisoft|steam> <serp_luaext.dll>. See collide.cmd */
#define NMB_FIXED_TABLES
#define NMB_DIFFICULTY_OFFLINE
#include "api.h"
#include "module_api.h"
#include "policies.h"
#include "shared_host.h"
#include "profiles.h"
#include "reserved_sites.h"
#include "match.h"
#include "unique_types.h"
#include "enum_sources.h"
#include "enum_archive_live.h"
#include "popup_table.h"
#include "difficulty_provider.h"
#include "battle_table.h"
#include "enum_cache_group.h"
#include "free_area_group.h"
#include "enum_archive_session_group.h"
#include "mod_pass.h"
#include "tests/offline_image.h"
#include <cstdio>

static const std::vector<NmbCapability> none;
static nmb::Policies policies{none};
static nmb::SharedHost shared{policies};
static NmbHostInfo hostInfo{sizeof hostInfo, NMB_ABI_VERSION};
static unsigned detourCount;

int wmain(int argc, wchar_t** argv) {
    if (argc != 4) return 2;
    const bool steam = !wcscmp(argv[2], L"steam");
    nmb_test::OfflineImage file;
    if (!file.Load(argv[1], nmb::Profiles[steam].hash, true)) { puts("image not loaded"); return 2; }
    auto* const base = file.base;
    hostInfo.executable_sha256 = nmb::Profiles[steam].hash;

    nmb::HookRegistry hooks, reserved;
    const auto step = [&](const char* name, bool ok) {
        printf("%-28s %s  hooks %zu, ranges %zu\n", name, ok ? "ok" : "NOT STAGED", reserved.hooks().size(), reserved.reservations().size());
        return ok;
    };
    nmb::reserve_builtin_sites(reserved, base, steam);
    nmb::enum_archive::live::reserve(reserved, base, steam);
    nmb::match::reserve(reserved, base, steam);
    nmb::mod_pass::reserve(reserved, base, steam);
    for (auto offset : nmb::enum_sources::targets(steam)) reserved.reserve(base + offset);
    for (auto rva : {0xa65d5u, 0xa6b51u, 0xa3b7cu, 0xa6a85u}) reserved.reserve(base + rva, 0, 5);
    nmb::unique_types::reserve(reserved, base, nmb::unique_types::layout(steam));
    bool all = step("built in", !reserved.rejection());
    namespace cache = nmb::enum_sources::cache_group;
    static nmb::enum_archive::live::sessions::StartupGroup sessions;
    static nmb::free_area::LoaderGroup trees;
    all &= step("regions, sockets", cache::prepare(hooks, base, steam, true, true) && cache::reserve(hooks, reserved));
    all &= step("item allocation", cache::prepareAllocations(hooks, reserved, base, steam));
    all &= step("sessions", sessions.stage(hooks, reserved, base, steam, true));
    all &= step("free areas", trees.stage(hooks, reserved, base, steam, +[](const char* s) { puts(s); }));
    /* The host offers this one without the region trial, so it is checked on its own */
    nmb::HookRegistry alone, choices;
    all &= step("difficulty (alone)", nmb::difficulty::claim(base, steam, alone, &choices));
    const auto& regional = cache::regional;
    all &= step("battle", nmb::battle::claim(base, steam, hooks, &reserved, bool(regional)));
    all &= step("popups", nmb::popups::claim(base, steam, hooks, &reserved, regional ? &regional->specs[1] : nullptr));

    static NmbApi api{sizeof(NmbApi), NMB_ABI_VERSION};
    api.host_info = +[]() -> const NmbHostInfo* { return &hostInfo; };
    api.begin_group = +[](const char* id) -> uint64_t { return shared.begin(id); };
    api.submit_group = +[](int ok) -> int { return policies.submit_group(ok == 1); };
    api.group_status = +[](uint64_t token) { return shared.status(token); };
    api.add_detour = +[](const NmbDetour* d) -> int { ++detourCount; return shared.add(d); };
    const HMODULE dll = LoadLibraryW(argv[3]);
    const auto describe = dll ? reinterpret_cast<NmbDescribe>(GetProcAddress(dll, "NativeModDescribe")) : nullptr;
    if (!describe) { puts("module not loaded"); return 2; }
    const NmbModule* const module = describe();
    if (!policies.begin(module->id) || !module->init(&api) || !policies.finish(true)) { puts("module refused"); return 1; }
    /* The host accepts only a real program image. Mapping it runs nothing. The claimed ranges move along. */
    const HANDLE program = CreateFileW(argv[1], GENERIC_READ | GENERIC_EXECUTE, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    const HANDLE section = CreateFileMappingW(program, nullptr, PAGE_EXECUTE_READ | SEC_IMAGE, 0, 0, nullptr);
    auto* const image = section ? static_cast<unsigned char*>(MapViewOfFile(section, FILE_MAP_READ | FILE_MAP_EXECUTE, 0, 0, 0)) : nullptr;
    if (!image) { printf("program not mapped, error %lu\n", GetLastError()); return 2; }
    nmb::HookRegistry moved;
    size_t claimed = 0;
    const auto move = [&](uintptr_t begin, uintptr_t end) {
        moved.reserve(image + (begin - reinterpret_cast<uintptr_t>(base)), 0, end - begin);
        ++claimed;
    };
    for (const auto* from : {&reserved, &hooks, &choices}) {
        for (const auto& r : from->reservations()) move(r.begin, r.end);
        for (const auto& h : from->hooks()) { const auto r = *nmb::guarded_range(h); move(r.begin, r.end); }
    }
    /* Proof that the check can fail: the variable COLLIDE_CLASH also claims the place of one of our hooks */
    if (GetEnvironmentVariableW(L"COLLIDE_CLASH", nullptr, 0)) moved.reserve(image + (steam ? 0xC1D670 : 0xC19CD0), 0, 1);
    shared.detours.validate(image, file.size, nmb::Profiles[steam].hash, moved);
    printf("%zu claimed ranges, %s\n", claimed, moved.rejection() ? "REGISTRY REJECTED" : "registry ok");
    all &= !moved.rejection();
    unsigned bad = 0, groups = 0;
    for (const auto& g : policies.groups()) {
        ++groups;
        if (!g->valid()) { ++bad; printf("REJECTED %s: %s\n", g->id.c_str(), g->reason.c_str()); }
    }
    printf("%s: %u places in %u groups, %u groups rejected%s\n", steam ? "steam" : "ubisoft", detourCount, groups, bad, all ? "" : ", HOST INCOMPLETE");
    fflush(stdout);
    ExitProcess(bad || !all || detourCount != 35 ? 1u : 0u);   /* nothing to tidy up in a copy */
}
