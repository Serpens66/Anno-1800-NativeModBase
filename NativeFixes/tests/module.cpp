/* Consumer verification uses only exported SDK headers and a mock host C API;
   no host implementation, private adapter, MinHook or native game code links. */
#include "module_api.h"
#include "blueprint_api.h"
#include "combat_api.h"
#include "notify_api.h"
#include "mod_pass_api.h"
#include "step_order_api.h"
#include "loading_pause_api.h"
#include "takeover_api.h"
#include "slot_api.h"
#include "match_api.h"
#include <Windows.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <cstring>
#include <cstdio>
#include <cwchar>

namespace {
struct Subscription { const char* id; NmbPolicy policy; void* user; };
std::vector<Subscription> subscriptions;
bool missingDanger{}, missingFire{}, missingReservation{}, missingWinner{}, openGroup{};
size_t groupStart{};
uint64_t __cdecl BeginGroup(const char* id) {
    if (!id || !*id || openGroup) return 0;
    openGroup = true;
    groupStart = subscriptions.size();
    return 1;
}
int __cdecl SubmitGroup(int ok) {
    if (!openGroup) return 0;
    openGroup = false;
    if (!ok) subscriptions.resize(groupStart);
    return ok;
}
enum class SlotSupport { Missing, Unavailable, WrongVersion, Ready };
SlotSupport slotSupport = SlotSupport::Missing;
NmbHostInfo info{sizeof info,NMB_ABI_VERSION,"fixture","test","fixture-only","test",0,0};
const NmbHostInfo* __cdecl Host() { return &info; }
uint32_t __cdecl Count() { return 13; }
const NmbCapability* __cdecl Cap(const char* id) {
    if (missingWinner && id && !std::strcmp(id,NMB_CAP_IDLE_WINNER)) return nullptr;
    if (missingReservation && id && !std::strcmp(id,NMB_CAP_FIRE_RESERVATION)) return nullptr;
    if (missingFire && id && !std::strcmp(id,NMB_CAP_AREA_ONLY_FIRE)) return nullptr;
    if (missingDanger && id && !std::strcmp(id,NMB_CAP_DANGER_ACTIVATION)) return nullptr;
    if (id && !std::strcmp(id,NMB_CAP_DLC_SLOT_ORE_PERSISTENCE)) {
        static NmbCapability slot{sizeof(NmbCapability),NMB_CAP_PREPARED,
            NMB_CAP_DLC_SLOT_ORE_PERSISTENCE,NMB_DLC_SLOT_ORE_PERSISTENCE_VERSION,
            NMB_VOTE_NONE,0,0,"synthetic registration only"};
        switch (slotSupport) {
        case SlotSupport::Missing: return nullptr;
        case SlotSupport::Unavailable: slot.state = NMB_CAP_UNAVAILABLE; break;
        case SlotSupport::WrongVersion: slot.payload_version = 2; break;
        case SlotSupport::Ready: break;
        }
        return &slot;
    }
    static const char* ids[]{NMB_CAP_TARGET_ELIGIBILITY,NMB_CAP_OBJECT_STRENGTH,NMB_CAP_DANGER_ACTIVATION,
        NMB_CAP_CHAIN_REPLACEMENT,NMB_CAP_FIRE_RESERVATION,NMB_CAP_ORDERED_TARGET,NMB_CAP_AREA_ONLY_FIRE,NMB_CAP_MOVING_NOTIFICATION_TARGET,NMB_CAP_IDLE_SEARCH,NMB_CAP_IDLE_WATER_SEARCH,NMB_CAP_IDLE_INLAND_SEARCH,NMB_CAP_IDLE_WINNER,NMB_CAP_FIRST_MOD_PASS,NMB_CAP_STEP_ORDER,NMB_CAP_LOADING_PAUSE,NMB_CAP_TAKEOVER_BUILDINGS,NMB_CAP_TAKEOVER_MODULES};
    static NmbCapability caps[17]{};
    for(size_t i=0;i<17;++i) {
        caps[i]={sizeof(NmbCapability),NMB_CAP_PREPARED,ids[i],1,NMB_VOTE_DENY,0,0,"scalar fixture"};
        if(id && !std::strcmp(id,ids[i])) return &caps[i];
    }
    return nullptr;
}
const NmbCapability* __cdecl At(uint32_t index) {
    static const char* ids[]{NMB_CAP_TARGET_ELIGIBILITY,NMB_CAP_OBJECT_STRENGTH,NMB_CAP_DANGER_ACTIVATION,
        NMB_CAP_CHAIN_REPLACEMENT,NMB_CAP_FIRE_RESERVATION,NMB_CAP_ORDERED_TARGET,NMB_CAP_AREA_ONLY_FIRE,NMB_CAP_MOVING_NOTIFICATION_TARGET,NMB_CAP_IDLE_SEARCH,NMB_CAP_IDLE_WATER_SEARCH,NMB_CAP_IDLE_INLAND_SEARCH,NMB_CAP_IDLE_WINNER,NMB_CAP_FIRST_MOD_PASS,NMB_CAP_STEP_ORDER,NMB_CAP_LOADING_PAUSE,NMB_CAP_TAKEOVER_BUILDINGS,NMB_CAP_TAKEOVER_MODULES};
    return index<17?Cap(ids[index]):nullptr;
}
int __cdecl Subscribe(const char* id,NmbPolicy policy,void* user) { if (!openGroup) return 0; subscriptions.push_back({id,policy,user}); return 1; }
void __cdecl Log(const char*) {}
uint32_t activation = NMB_CAP_PREPARED;
uint32_t __cdecl State() { return activation; }
unsigned rawRequests{};
std::vector<std::string> settings;
int __cdecl LocalOnly() { settings.push_back("local"); return 1; }
int __cdecl Setting(const char* label,const char* value) { settings.push_back(std::string(label)+"="+value); return 1; }
int __cdecl SettingData(const char*,const void*,uint32_t) { return 0; }
int __cdecl UnexpectedDetour(const NmbDetour*) { ++rawRequests; return 0; }
}
int wmain(int argc,wchar_t**argv) {
    if (argc != 3) return 2;
    const bool shipped = !std::wcscmp(argv[2], L"shipped");
    const bool flakOn = !std::wcscmp(argv[2], L"flak_on");
    const bool losOn = !std::wcscmp(argv[2], L"los_on");
    const bool losOff = !std::wcscmp(argv[2], L"los_off");
    const bool slotRequested = !shipped && !flakOn && !losOn && !losOff && std::wcscmp(argv[2], L"default") != 0;
    const bool los = losOn || slotRequested; // Preserve the combined feature fixture.
    if (std::wcscmp(argv[2], L"ready") == 0) slotSupport = SlotSupport::Ready;
    else if (std::wcscmp(argv[2], L"wrong_version") == 0) slotSupport = SlotSupport::WrongVersion;
    else if (std::wcscmp(argv[2], L"unavailable") == 0) slotSupport = SlotSupport::Unavailable;
    else if (slotRequested && std::wcscmp(argv[2], L"missing") != 0) return 2;
    try {
        wchar_t image[32768];if(!GetModuleFileNameW(nullptr,image,32768)) return 2;
        const auto dir=std::filesystem::path(image).parent_path()/(L"consumer-sdk-"+std::to_wstring(GetCurrentProcessId()));
        std::filesystem::create_directory(dir);
        const auto dll=dir/L"Consumer.dll";
        std::filesystem::copy_file(argv[1],dll);
        if (shipped) {
            std::filesystem::copy_file(std::filesystem::path(argv[1]).replace_extension(L".ini"),dir/L"Consumer.ini");
        } else if (los || losOff || flakOn) {
            std::ofstream config(dir/L"Consumer.ini",std::ios::binary);
            config << "[Fixes]\r\n";
            config << "LineOfSight=" << int(los) << "\r\n";
            if (flakOn) config << "FlakTargeting=1\r\n";
            if (slotRequested) config << "DlcSlotOrePersistence=1\r\n";
            config.close();if(!config) return 2;
        }
        const auto library=LoadLibraryW(dll.c_str());if(!library) return 2;
        const auto describe=reinterpret_cast<NmbDescribe>(GetProcAddress(library,"NativeModDescribe"));
        const auto* module=describe?describe():nullptr;
        NmbApi api{sizeof api,NMB_ABI_VERSION,Host,Count,At,Cap,Subscribe,Log,State};
        api.begin_group = BeginGroup;
        api.submit_group = SubmitGroup;
        if (!module || module->size < sizeof(NmbModule) || !module->init) return 1;
        if (module->min_abi != 4 || module->max_abi != 4) return 1;
        // A mismatched or already-active host must not receive provisional bindings.
        const auto rejected = [&] { return !module->init(&api) && !openGroup && subscriptions.empty(); };
        api.version = 3;
        if (!rejected()) return 1;
        api.version = NMB_ABI_VERSION;
        info.abi_version = 3;
        if (!rejected()) return 1;
        info.abi_version = NMB_ABI_VERSION;
        activation = NMB_CAP_ACTIVE;
        if (!rejected()) return 1;
        activation = NMB_CAP_UNAVAILABLE;
        if (!rejected()) return 1;
        activation = NMB_CAP_PREPARED;
        // Exercise both an SDK with optional generic detours and one without them.
        api.add_detour = UnexpectedDetour;
        const int initialized = module->init(&api);
        if (rawRequests) return 1;
        api.add_detour = nullptr;
        const bool slotEnabled = slotRequested && slotSupport == SlotSupport::Ready;
        if (initialized != 1 || openGroup || subscriptions.size() != 10u + unsigned(slotEnabled) + 2u*unsigned(los) + unsigned(flakOn)) return 1;
        bool sawFire = false, sawWinner = false, sawAreaFire = false;
        for (const auto& sub : subscriptions) {
            if (!std::strcmp(sub.id,NMB_CAP_ORDERED_TARGET)) return 1;
            if (!std::strcmp(sub.id,NMB_CAP_AREA_ONLY_FIRE)) {
                if (!flakOn || sawAreaFire) return 1;
                sawAreaFire = true;
                NmbAreaOnlyFire shot{sizeof shot,NMB_ATTACK_FLAK,0,0,0,0};
                NmbEvent request{sizeof request,sizeof shot,sub.id,1,&shot};
                if (sub.policy(&request,sub.user) != NMB_VOTE_DENY) return 1;
                shot.projectile_override = 111144;
                shot.override_is_buff = 1;
                if (sub.policy(&request,sub.user) != NMB_VOTE_NONE) return 1;
            }
            if (!std::strcmp(sub.id,NMB_CAP_IDLE_WINNER)) {
                if (!los || sawWinner) return 1;
                sawWinner=true;
                NmbIdleWinner search{sizeof search,16,1,0};
                NmbEvent request{sizeof request,sizeof search,sub.id,1,&search};
                if (sub.policy(&request,sub.user)!=NMB_VOTE_DENY) return 1;
                search.sight_queries=17;
                if (sub.policy(&request,sub.user)!=NMB_VOTE_NONE) return 1;
            }
            if (std::strcmp(sub.id,NMB_CAP_FIRE_RESERVATION)) continue;
            sawFire = true;
            NmbFireReservation fire{sizeof fire,2,0,0};
            NmbEvent lookup{sizeof lookup,sizeof fire,sub.id,1,&fire};
            if (sub.policy(&lookup,sub.user) != NMB_VOTE_DENY) return 1;
            fire.native_has_los = 1;
            if (sub.policy(&lookup,sub.user) != NMB_VOTE_NONE) return 1;
        }
        if (sawWinner != los || sawFire != los || sawAreaFire != flakOn) return 1;
        if (slotEnabled) {
            const auto& slot = subscriptions.front();
            if (std::strcmp(slot.id,NMB_CAP_DLC_SLOT_ORE_PERSISTENCE) ||
                slot.policy(nullptr,slot.user) != NMB_VOTE_NONE) return 1;
        }
        NmbTargetEligibility facts{sizeof facts,1,NMB_OBJECT_STATE_BLUEPRINT,1,7,0};
        NmbEvent event{sizeof event,sizeof facts,NMB_CAP_TARGET_ELIGIBILITY,1,&facts};
        for(const auto& subscription:subscriptions) if(!std::strcmp(subscription.id,event.capability)) {
            if(subscription.policy(&event,subscription.user)!=NMB_VOTE_DENY) return 1;
            facts.state_flags=1;
            if(subscription.policy(&event,subscription.user)!=NMB_VOTE_NONE) return 1;
        }
        if (losOn) {
            subscriptions.clear();
            missingReservation = true;
            if (!module->init(&api) || openGroup || subscriptions.size()!=11u) return 1;
            for (const auto& sub : subscriptions)
                if (!std::strcmp(sub.id,NMB_CAP_FIRE_TARGET) || !std::strcmp(sub.id,NMB_CAP_FIRE_RESERVATION)) return 1;
            missingReservation = false;
            subscriptions.clear();
            missingWinner = true;
            if (!module->init(&api) || openGroup || subscriptions.size()!=13u) return 1;
            for (const auto& sub : subscriptions) {
                if (!std::strcmp(sub.id,NMB_CAP_IDLE_INLAND_SEARCH) || !std::strcmp(sub.id,NMB_CAP_IDLE_WINNER)) return 1;
                else if (!std::strcmp(sub.id,NMB_CAP_IDLE_SEARCH) || !std::strcmp(sub.id,NMB_CAP_IDLE_WATER_SEARCH)) {
                    NmbIdleSearch search{sizeof search,3,2,0};
                    NmbEvent request{sizeof request,sizeof search,sub.id,1,&search};
                    if (sub.policy(&request,sub.user)!=NMB_VOTE_DENY) return 1;
                }
            }
            missingWinner = false;
        }
        if (flakOn) {
            // An older host must never silently reactivate the order veto.
            subscriptions.clear();
            missingFire = true;
            if (!module->init(&api) || openGroup || subscriptions.size()!=10u) return 1;
            for (const auto& sub : subscriptions)
                if (!std::strcmp(sub.id,NMB_CAP_ORDERED_TARGET) || !std::strcmp(sub.id,NMB_CAP_AREA_ONLY_FIRE)) return 1;
            missingFire = false;
        }
        // Peers compare every option through hosts that offer it.
        subscriptions.clear();
        const NmbMatchApiV1 matchTable{sizeof(NmbMatchApiV1),NMB_MATCH_VERSION,LocalOnly,Setting,SettingData};
        NmbApiWithMatch extended{};
        extended.prefix.prefix.prefix.base = api;
        extended.prefix.prefix.prefix.base.size = sizeof extended;
        extended.match = &matchTable;
        const auto on = [](bool value) { return value ? "1" : "0"; };
        if (!settings.empty() || !module->init(&extended.prefix.prefix.prefix.base) || settings != std::vector<std::string>{
                "Blueprint=1","StatusChains=1",std::string("LineOfSight=")+on(los),std::string("FlakTargeting=")+on(flakOn),
                "NotificationIdentity=1","StepOrder=1","LoadingPause=1","TakeoverDontTouch=1","TakeoverModuleLinks=1",std::string("DlcSlotOrePersistence=")+on(slotRequested)}) return 1;
        // Lose the third dependency after two successful Blueprint requests.
        subscriptions.clear();
        missingDanger = true;
        if (!module->init(&api) || openGroup ||
            subscriptions.size() != 7u + unsigned(slotEnabled) + 2u*unsigned(los) + unsigned(flakOn)) return 1;
        for (const auto& sub : subscriptions)
            if (!std::strcmp(sub.id,NMB_CAP_TARGET_ELIGIBILITY) || !std::strcmp(sub.id,NMB_CAP_OBJECT_STRENGTH)
                || !std::strcmp(sub.id,NMB_CAP_DANGER_ACTIVATION)) return 1;
        std::puts("PASS real consumer DLL registers and executes through SDK-only mock host");
        return 0;
    } catch(...) {return 2;}
}
