// Plans the real DLL with the real host against an audited executable. The file is mapped as an
// image section: no loader, imports, TLS callbacks or game code run, and no hook gets enabled.
#include "source_identity.h"
#include "shared_host.h"
#include "place_context.h"
#include "active_mods_api.h"
#include "profiles.h"
#include <MinHook.h>
#include <cstdio>
namespace {
const std::vector<NmbCapability> offered{{sizeof(NmbCapability), NMB_CAP_PREPARED, NMB_CAP_PLACE,
    NMB_PLACE_VERSION, NMB_VOTE_NONE, NMB_EVIDENCE_OFFLINE, 0, "preflight"},
    {sizeof(NmbCapability), NMB_CAP_PREPARED, NMB_CAP_ACTIVE_MODS, 1, NMB_VOTE_NONE, NMB_EVIDENCE_OFFLINE, 0, "preflight"}};
nmb::Policies policies(offered);
nmb::SharedHost shared(policies);
NmbHostInfo info{};
int failures;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL %d: %s\n", __LINE__, #x); ++failures; } } while (false)
}
int wmain(int argc, wchar_t** argv) {
    if (argc != 3 && argc != 4) return 2;
    // Entries the host keeps for itself while NativeEnumExtensions is active.
    const bool extended = argc == 4;
    const auto hash = nmb_test::Sha256(nmb_test::ReadAll(argv[2]));
    const auto file = CreateFileW(argv[2], GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    const auto section = CreateFileMappingW(file, nullptr, PAGE_READONLY | SEC_IMAGE, 0, 0, nullptr);
    const auto base = section ? static_cast<unsigned char*>(MapViewOfFile(section, FILE_MAP_READ, 0, 0, 0)) : nullptr;
    if (!base) { std::printf("map failed %lu\n", GetLastError()); return 2; }
    const auto size = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base
        + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew)->OptionalHeader.SizeOfImage;
    info = {sizeof info, NMB_ABI_VERSION, "test", "test", hash.c_str(), "test", 0, 0};
    NmbApiWithPlace full{};
    auto& api = full.prefix.prefix.base;
    api.size = sizeof full;
    full.place = &nmb::place::table;
    CHECK(nmb::place::prepare(nullptr, hash == nmb::Profiles[1].hash, base));
    api.subscribe = [](const char* id, NmbPolicy policy, void* user) -> int { return policies.subscribe(id, policy, user); };
    api.version = NMB_ABI_VERSION;
    api.host_info = []() -> const NmbHostInfo* { return &info; };
    api.log = [](const char* text) { std::puts(text); };
    api.activation_state = []() -> uint32_t { return NMB_CAP_PREPARED; };
    api.begin_group = [](const char* id) { return shared.begin(id); };
    api.submit_group = [](int ok) -> int { return policies.submit_group(ok != 0); };
    api.add_detour = [](const NmbDetour* d) -> int { return shared.add(d); };
    const auto dll = LoadLibraryW(argv[1]);
    const auto describe = dll ? reinterpret_cast<NmbDescribe>(GetProcAddress(dll, "NativeModDescribe")) : nullptr;
    if (!describe) return 2;
    CHECK(policies.begin(describe()->id));
    CHECK(policies.finish(describe()->init(&api) != 0));
    nmb::HookRegistry registry;
    const bool steam = hash == nmb::Profiles[1].hash;
    if (extended) for (auto rva : {steam ? 0x298F60u : 0x295C70u, steam ? 0x24ADCC0u : 0x24AA350u})
        registry.reserve(base + rva);
    shared.detours.validate(base, size, hash.c_str(), registry);
    CHECK(shared.detours.require(registry));
    for (const auto& g : policies.groups()) {
        std::printf("%s: %s\n", g->id.c_str(), g->valid() ? "accepted" : g->reason.c_str());
        CHECK(g->valid() == !(extended && g->id == "scope-pins"));
    }
    CHECK(registry.hooks().size() == (extended ? 26u : 27u));
    CHECK(MH_Initialize() == MH_OK);
    unsigned decoded = 0;
    for (const auto& hook : registry.hooks()) {
        void* original = nullptr;
        const auto status = MH_CreateHook(hook.target, hook.detour, &original); // stays disabled
        if (status == MH_OK) ++decoded;
        else std::printf("%llX: %s\n", static_cast<unsigned long long>(static_cast<unsigned char*>(hook.target) - base), MH_StatusToString(status));
    }
    CHECK(decoded == (extended ? 26u : 27u));
    CHECK(MH_Uninitialize() == MH_OK);
    std::printf("preflight %s: %u entries decoded, %d failures\n", hash.c_str(), decoded, failures);
    return failures != 0;
}
