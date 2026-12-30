#include "fixes.h"
#include "match_api.h"
#include "slot_api.h"
#include <Windows.h>
#include <filesystem>
#include <utility>

#ifdef NMB_SHARED_CATALOG
#include <Anno1800Types/catalog.h>
#include <type_traits>

// The public ABI carries copies. Check only fields copied without conversion.
// Never interpret the snapshot itself as the original game object.
namespace {
using namespace anno1800::catalog;
using StateFlags = decltype(GameObject::state)::value_type;
static_assert(std::is_same_v<decltype(NmbTargetEligibility::state_flags), StateFlags>);
static_assert(std::is_same_v<decltype(NmbObjectStrength::state_flags), StateFlags>);
static_assert(std::is_same_v<decltype(NmbDangerActivation::state_flags), StateFlags>);
static_assert(std::is_same_v<decltype(NmbChainReplacement::exclusive_group),
                             decltype(CombatChainEntry::group)::value_type>);
static_assert(std::is_same_v<decltype(NmbChainReplacement::current_step),
                             decltype(CombatChainEntry::index)::value_type>);
static_assert(std::is_same_v<decltype(NmbChainReplacement::effect_guid),
                             decltype(CombatChainStep::effect)::value_type>);
using Notification = NmbMovingNotificationTarget;
static_assert(std::is_same_v<decltype(Notification::notification_guid),
                             decltype(AttackNotificationPayload::guid)::value_type>);
static_assert(std::is_same_v<decltype(Notification::object_id),
                             decltype(AttackNotificationPayload::object)::value_type>);
static_assert(std::is_same_v<decltype(Notification::recipient_id),
                             decltype(AttackNotificationPayload::recipient)::value_type>);
static_assert(std::is_same_v<decltype(Notification::session_guid),
                             decltype(NotificationJumpTarget::session)::value_type>);
}
#endif

static_assert(NMB_ABI_VERSION == 4, "NativeFixes requires the NativeModBase SDK 4 headers");
namespace {
nativefixes::Options options;
uint32_t __cdecl Decide(const NmbEvent* event, void*) { return nativefixes::evaluate(event, options); }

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
    if (!api->begin_group || !api->submit_group || api->activation_state() != NMB_CAP_PREPARED) return 0;
    const auto* host = api->host_info();
    if (!host || host->size < sizeof(NmbHostInfo) || host->abi_version != NMB_ABI_VERSION) return 0;
    const auto path = ConfigPath();
    if (path.empty()) return 0;
    options.blueprint = enabled(L"Blueprint", true, path);
    options.status_chains = enabled(L"StatusChains", true, path);
    options.line_of_sight = enabled(L"LineOfSight", nativefixes::Options{}.line_of_sight, path);
    options.flak_targeting = enabled(L"FlakTargeting", false, path);
    options.notification_identity = enabled(L"NotificationIdentity", true, path);
    options.first_mod_pass = enabled(L"FirstModPass", true, path);
    options.step_order = enabled(L"StepOrder", true, path);
    options.loading_pause = enabled(L"LoadingPause", true, path);
    options.takeover_dont_touch = enabled(L"TakeoverDontTouch", true, path);
    options.takeover_module_links = enabled(L"TakeoverModuleLinks", true, path);
    const bool slot_persistence = enabled(L"DlcSlotOrePersistence", false, path);

    // All peers of a multiplayer lobby need the same options. FirstModPass only
    // affects the start of the game. Vanilla compares the loaded mods itself.
    if (const auto* match = NmbGetMatch(api)) {
        const std::pair<const char*, bool> settings[]{{"Blueprint", options.blueprint},
            {"StatusChains", options.status_chains}, {"LineOfSight", options.line_of_sight},
            {"FlakTargeting", options.flak_targeting}, {"NotificationIdentity", options.notification_identity},
            {"StepOrder", options.step_order}, {"LoadingPause", options.loading_pause}, {"TakeoverDontTouch", options.takeover_dont_touch}, {"TakeoverModuleLinks", options.takeover_module_links},
            {"DlcSlotOrePersistence", slot_persistence}};
        for (const auto& [name, on] : settings) match->setting(name, on ? "1" : "0");
    }

    // Every INI feature is a transaction. A missing dependency must not leave
    // part of Blueprint active or suppress independent fixes in this DLL.
    bool subscribed = false;
    const auto group = [&](const char* id, auto request) {
        if (!api->begin_group(id)) return false;
        const bool ok = api->submit_group(request() ? 1 : 0) != 0;
        subscribed |= ok;
        return ok;
    };
    const auto policy = [&](const char* id) {
        const auto* cap = api->find_capability(id);
        return cap && cap->size >= sizeof(NmbCapability) && cap->state == NMB_CAP_PREPARED
            && cap->id && std::strcmp(cap->id, id) == 0
            && cap->payload_version == 1 && (cap->allowed_votes & NMB_VOTE_DENY)
            && api->subscribe(id, Decide, nullptr);
    };
    if (slot_persistence && !group("dlc-slot-ore", [&] { return NmbRequestDlcSlotOrePersistence(api); }))
        api->log("serp.nativefixes: DlcSlotOrePersistence unavailable");
    if (options.blueprint && !group("blueprint", [&] {
            return policy(NMB_CAP_TARGET_ELIGIBILITY) && policy(NMB_CAP_OBJECT_STRENGTH)
                && policy(NMB_CAP_DANGER_ACTIVATION);
        })) api->log("serp.nativefixes: Blueprint unavailable");
    if (options.status_chains && !group("status-chains", [&] { return policy(NMB_CAP_CHAIN_REPLACEMENT); }))
        api->log("serp.nativefixes: StatusChains unavailable");
    if (options.line_of_sight) {
        if (group("line-of-sight", [&] { return policy(NMB_CAP_FIRE_RESERVATION); }))
            api->log("serp.nativefixes: scheduled fallback for blocked primary fire requested");
        else api->log("serp.nativefixes: LineOfSight fallback unavailable");
        if (!group("idle-winner", [&] { return policy(NMB_CAP_IDLE_WINNER); })) {
            api->log("serp.nativefixes: inland preference unavailable, requesting legacy in-range searches only");
            if (!group("idle-water-search", [&] { return policy(NMB_CAP_IDLE_WATER_SEARCH); }))
                api->log("serp.nativefixes: idle water target preference unavailable");
            if (!group("idle-search", [&] { return policy(NMB_CAP_IDLE_SEARCH); }))
                api->log("serp.nativefixes: idle stationary target preference unavailable");
        }
    }
    if (options.flak_targeting) {
        if (group("flak-targeting", [&] { return policy(NMB_CAP_AREA_ONLY_FIRE); }))
            api->log("serp.nativefixes: FlakTargeting requested at ordinary fire admission");
        else api->log("serp.nativefixes: FlakTargeting unavailable");
    }
    if (options.notification_identity && !group("notification-identity", [&] { return policy(NMB_CAP_MOVING_NOTIFICATION_TARGET); }))
        api->log("serp.nativefixes: NotificationIdentity unavailable");
    if (options.first_mod_pass && !group("first-mod-pass", [&] { return policy(NMB_CAP_FIRST_MOD_PASS); }))
        api->log("serp.nativefixes: FirstModPass unavailable");
    if (options.step_order && !group("step-order", [&] { return policy(NMB_CAP_STEP_ORDER); }))
        api->log("serp.nativefixes: StepOrder unavailable");
    if (options.loading_pause && !group("loading-pause", [&] { return policy(NMB_CAP_LOADING_PAUSE); }))
        api->log("serp.nativefixes: LoadingPause unavailable");
    if (options.takeover_dont_touch && !group("takeover-dont-touch", [&] { return policy(NMB_CAP_TAKEOVER_BUILDINGS); }))
        api->log("serp.nativefixes: TakeoverDontTouch unavailable");
    if (options.takeover_module_links && !group("takeover-module-links", [&] { return policy(NMB_CAP_TAKEOVER_MODULES); }))
        api->log("serp.nativefixes: TakeoverModuleLinks unavailable");
    if (subscribed) api->log("serp.nativefixes: registered groups; activation is owned by NativeModBase");
    return subscribed ? 1 : 0;
}
const NmbModule module{sizeof(NmbModule), NMB_ABI_VERSION, NMB_ABI_VERSION, 0,
    "serp.nativefixes", "0.12.0", Initialize};
}

extern "C" __declspec(dllexport) const NmbModule* __cdecl NativeModDescribe() { return &module; }
