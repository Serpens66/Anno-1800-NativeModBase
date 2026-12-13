#include "fixes.h"
#include "slot_api.h"
#include <Windows.h>
#include <filesystem>

namespace {
nativefixes::Options options;
uint32_t __cdecl Decide(const NmbEvent* event, void*) { return nativefixes::evaluate(event, options); }
uint32_t __cdecl RequestSlotPersistence(const NmbEvent*, void*) { return NMB_VOTE_NONE; }

std::filesystem::path ConfigPath() {
    HMODULE module = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&Decide), &module)) return {};
    wchar_t file[32768];
    const auto size = GetModuleFileNameW(module, file, static_cast<DWORD>(std::size(file)));
    if (!size || size >= std::size(file)) return {};
    return std::filesystem::path(file).replace_extension(L"ini");
}

bool enabled(const wchar_t* name, bool fallback, const std::filesystem::path& path) {
    return GetPrivateProfileIntW(L"Fixes", name, fallback ? 1 : 0, path.c_str()) != 0;
}

int __cdecl Initialize(const NmbApi* api) {
    if (!api || api->size < sizeof(NmbApi) || api->version != NMB_ABI_VERSION) return 0;
    if (!api->host_info || !api->find_capability || !api->subscribe || !api->log || !api->activation_state) return 0;
    const auto* host = api->host_info();
    if (!host || host->size < sizeof(NmbHostInfo) || host->abi_version != NMB_ABI_VERSION) return 0;
    const auto path = ConfigPath();
    if (path.empty()) return 0;
    options.blueprint = enabled(L"Blueprint", true, path);
    options.status_chains = enabled(L"StatusChains", true, path);
    options.line_of_sight = enabled(L"LineOfSight", true, path);
    options.flak_targeting = enabled(L"FlakTargeting", false, path);
    options.notification_identity = enabled(L"NotificationIdentity", true, path);
    const bool slot_persistence = enabled(L"DlcSlotOrePersistence", false, path);
    if (slot_persistence) {
        const auto* cap = api->find_capability(NMB_CAP_DLC_SLOT_ORE_PERSISTENCE);
        if (!cap || cap->size < sizeof(NmbCapability) ||
            (cap->state != NMB_CAP_PREPARED && cap->state != NMB_CAP_ACTIVE) ||
            cap->payload_version != NMB_DLC_SLOT_ORE_PERSISTENCE_VERSION ||
            cap->allowed_votes != NMB_VOTE_NONE ||
            !api->subscribe(NMB_CAP_DLC_SLOT_ORE_PERSISTENCE, RequestSlotPersistence, nullptr)) {
            api->log("serp.nativefixes: DlcSlotOrePersistence unavailable or incompatible; rejecting whole module");
            return 0;
        }
    }
    struct Request { const char* id; bool enabled; };
    const Request requests[]{
        {NMB_CAP_TARGET_ELIGIBILITY, options.blueprint}, {NMB_CAP_OBJECT_STRENGTH, options.blueprint},
        {NMB_CAP_DANGER_ACTIVATION, options.blueprint},
        {NMB_CAP_CHAIN_REPLACEMENT, options.status_chains}, {NMB_CAP_FIRE_TARGET, options.line_of_sight},
        {NMB_CAP_ORDERED_TARGET, options.flak_targeting},
        {NMB_CAP_MOVING_NOTIFICATION_TARGET, options.notification_identity}};
    bool subscribed = slot_persistence;
    for (const auto& request : requests) {
        if (!request.enabled) continue;
        const auto* cap = api->find_capability(request.id);
        if (!cap || cap->size < sizeof(NmbCapability) || cap->state == NMB_CAP_UNAVAILABLE
            || cap->payload_version != 1 || !(cap->allowed_votes & NMB_VOTE_DENY)) {
            api->log("serp.nativefixes: enabled feature unavailable; rejecting whole module");
            return 0;
        }
        if (!api->subscribe(request.id, Decide, nullptr)) return 0;
        subscribed = true;
    }
    api->log("serp.nativefixes: registered policies; activation is owned by NativeModBase");
    if (options.flak_targeting) api->log("serp.nativefixes: provisional flak policy enabled; mortar-item trade-off applies");
    return subscribed ? 1 : 0;
}
const NmbModule module{sizeof(NmbModule), NMB_ABI_VERSION, NMB_ABI_VERSION, 0,
    "serp.nativefixes", "0.1.0", Initialize};
}

extern "C" __declspec(dllexport) const NmbModule* __cdecl NativeModDescribe() { return &module; }
