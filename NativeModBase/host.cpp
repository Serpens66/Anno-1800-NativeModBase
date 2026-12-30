#include "api.h"
#include "module_api.h"
#include "policies.h"
#include "shared_host.h"
#include "profiles.h"
#include "blueprint_api.h"
#include "blueprint_hooks.h"
#include "combat_api.h"
#include "combat_hooks.h"
#include "notify_api.h"
#include "notify_hooks.h"
#include "module_parent_api.h"
#include "module_parent_hooks.h"
#include "save_data_api.h"
#include "session_data.h"
#include "place_context.h"
#include "match.h"
#include "slot_api.h"
#include "delivery.h"
#include "reserved_sites.h"
#include "event_scope.h"
#include "host_claim.h"
#include "hook_diagnostics.h"
#include "unique_types.h"
#include "enum_sources.h"
#include "enum_archive_live.h"
#ifdef NMB_ENUM_CACHE_TRIAL
#define NMB_ENUM_SOCKETS
#endif
#if defined(NMB_ENUM_SOCKETS) && !defined(NMB_ENUM_CACHE_TRIAL)
#define NMB_FIXED_TABLES
#include "popup_table.h"
#include "difficulty_provider.h"
#include "battle_table.h"
#include "quest_table.h"
#include "quest_archive.h"
#ifndef NMB_ENUM_TREES
#define NMB_ENUM_TREES
#endif
#ifndef NMB_ENUM_ALLOCATIONS
#define NMB_ENUM_ALLOCATIONS
#endif
constexpr bool FixedTables=true;
constexpr auto UniqueCapability=NMB_CAP_FIXED_UNIQUE_TYPES;
constexpr auto SocketCapability=NMB_CAP_FIXED_SOCKETS;
constexpr auto TreeCapability=NMB_CAP_FIXED_TREES;
#else
constexpr bool FixedTables=false;
constexpr auto UniqueCapability=NMB_CAP_UNIQUE_TYPES;
constexpr auto SocketCapability=NMB_CAP_ENUM_SOURCES;
constexpr auto TreeCapability=NMB_CAP_ENUM_ARCHIVE;
#endif
#ifdef NMB_ENUM_SOCKETS
#include "enum_cache_group.h"
#if defined(NMB_ENUM_TREES) || defined(NMB_ENUM_REWARD_TRIAL)
#define NMB_ENUM_SESSIONS
#endif
#ifdef NMB_ENUM_SESSIONS
#ifdef NMB_ENUM_TREES
#include "free_area_group.h"
#endif
#include "enum_archive_session_group.h"
#endif
#endif
#include "mod_modules.h"
#include "mod_pass.h"
#include "step_order.h"
#include "loading_pause.h"
#include "takeover.h"

#include <Windows.h>
#include <bcrypt.h>
#include <MinHook.h>
#include <Psapi.h>
#include "slot_ore_assets.h"
#include "slot_ore_world.h"
#include "slot_ore_mode.h"
#ifdef NMB_ORE_TRACE
#include "slot_trace.h"
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <format>
#include <fstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

extern "C" {
void LoaderDetour();
void AttackDetour();
void* LoaderOriginal = nullptr;
void* AttackOriginal = nullptr;
const void* AttackCallerReturn = nullptr;
}

namespace {
namespace fs = std::filesystem;
void Log(std::string_view message);
namespace ore = nmb::slot_ore;
std::vector<nmb::HookSpec> oreHooks, sessionHooks;
bool PrepareOre(const char* id, bool steam, unsigned char* base) {
    const bool deposits = std::strcmp(id,NMB_CAP_SESSION_DATA) != 0;
    auto& plan = deposits ? oreHooks : sessionHooks;
    plan.clear();
    MODULEINFO info{};
    if (!K32GetModuleInformation(GetCurrentProcess(),GetModuleHandleW(nullptr),&info,sizeof info)
        || info.lpBaseOfDll != base || info.SizeOfImage != (steam ? 0x1a055000u : 0x1a057000u)) return false;
    const std::span<unsigned char> image{base,info.SizeOfImage};
    nmb::HookRegistry registry;
    if ((deposits && !ore::assets::Prepare(image,steam)) || !ore::mode::Prepare(image,steam,registry) ||
        !ore::world::Prepare(image,steam,registry,ore::mode::active,ore::assets::Compatible,deposits)) return false;
    ore::world::departing = ore::mode::departing;
    ore::world::report = [](const char* action,uint64_t request,uint64_t value) noexcept {
        try { Log(std::format("ore {} request={} value={} mode={}\r\n",action,request,value,ore::mode::label(request))); } catch (...) {}
    };
    plan = registry.hooks();
    return true;
}
std::span<const nmb::HookSpec> OreHooks(const char* id) {
    return std::strcmp(id,NMB_CAP_SESSION_DATA) ? oreHooks : sessionHooks;
}

bool CheckOreTrampoline(const nmb::HookSpec& spec, const nmb::HookPatch& patch) {
    const size_t n = !std::strcmp(spec.id,"slot.serializer") ? 7 :
        !std::strcmp(spec.id,"slot.bind") ? 6 : !std::strcmp(spec.id,"slot.flush") ? 8 : 5;
    const auto code = static_cast<unsigned char*>(*spec.original);
    return patch.address == spec.target && patch.size == 5 && code &&
        !std::memcmp(code,spec.target,n) && code[n] == 0xff && code[n+1] == 0x25 &&
        !ore::registry::read<uint32_t>(code,n+2) &&
        ore::registry::read<void*>(code,n+6) == static_cast<unsigned char*>(spec.target)+n;
}


constexpr unsigned char LoaderBytes[] = {0x48, 0x8b, 0xc4, 0x4c, 0x89, 0x40, 0x18};
constexpr unsigned char AttackBytes[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x54, 0x24, 0x10};
constexpr unsigned char AttackCall[] = {0xe8, 0x22, 0xa5, 0x09, 0x00};

HANDLE logFile = INVALID_HANDLE_VALUE;

std::atomic<uint64_t> nextSequence{0};
std::atomic<uint32_t> activation{NMB_CAP_UNAVAILABLE};
NmbHostInfo hostInfo{sizeof(NmbHostInfo), NMB_ABI_VERSION, "0.19.1", "unsupported", "", "", 0, 0};
std::vector<NmbCapability> capabilities;
// Written during startup and published by activation's release store.
std::vector<nmb::HookPatch> installedPatches;
uintptr_t patchImageBase = 0;
nmb::Policies policies(capabilities);
nmb::HostClaim processClaim;
std::atomic<uint64_t> recursionFaults{0};
thread_local bool moduleRegistration = false;
nmb::SharedHost sharedHost(policies,true);

void Log(std::string_view message) {
    if (logFile == INVALID_HANDLE_VALUE) {
        return;
    }
    DWORD written = 0;
    WriteFile(logFile, message.data(), static_cast<DWORD>(message.size()), &written, nullptr);
}

std::string Fingerprint(const fs::path& executable) {
    std::ifstream input(executable, std::ios::binary);
    BCRYPT_HASH_HANDLE hash = nullptr;
    if (!input || BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &hash, nullptr, 0, nullptr, 0, 0) < 0) {
        return {};
    }
    std::array<unsigned char, 65536> buffer{};
    std::array<unsigned char, 32> digest{};
    bool good = true;
    while (input.read(reinterpret_cast<char*>(buffer.data()), buffer.size()) || input.gcount()) {
        if (BCryptHashData(hash, buffer.data(), static_cast<ULONG>(input.gcount()), 0) < 0) {
            good = false;
            break;
        }
    }
    good = good && input.eof() && !input.bad()
        && BCryptFinishHash(hash, digest.data(), static_cast<ULONG>(digest.size()), 0) >= 0;
    BCryptDestroyHash(hash);
    if (!good) {
        return {};
    }

    constexpr char digits[] = "0123456789abcdef";
    std::string result;
    result.reserve(digest.size() * 2);
    for (const auto byte : digest) {
        result.push_back(digits[byte >> 4]);
        result.push_back(digits[byte & 0x0f]);
    }
    return result;
}

const NmbHostInfo* __cdecl HostInfo() { return &hostInfo; }
void PolicyFault(const char* owner, const char* capability, const char* reason) noexcept {
    char line[384];
    _snprintf_s(line, sizeof line, _TRUNCATE, "policy fault owner=%s capability=%s reason=%s\r\n", owner, capability, reason);
    Log(line);
}
uint32_t __cdecl ActivationState() {
    const auto state=activation.load(std::memory_order_acquire);
    return state==NMB_CAP_ACTIVE && !nmb::delivery_active() ? uint32_t(NMB_CAP_PREPARED) : state;
}
uint32_t __cdecl CapabilityCount() { return static_cast<uint32_t>(capabilities.size()); }
const NmbCapability* __cdecl CapabilityAt(uint32_t index) {
    return index < capabilities.size() ? &capabilities[index] : nullptr;
}
const NmbCapability* __cdecl FindCapability(const char* id) { return policies.find(id); }
int __cdecl SubscribePolicy(const char* id, NmbPolicy callback, void* user) {
    if (!moduleRegistration) return 0;
    if (id) {
#if defined(NMB_FIXED_REGION_TRIAL) && defined(NMB_ENUM_REGION_TRIAL) && defined(NMB_FIXED_TABLES)
        if (!strcmp(id,NMB_CAP_FIXED_REGION_MENUS) &&
            (!policies.requested_here(NMB_CAP_FIXED_TREES) || !policies.requested_here(NMB_CAP_FIXED_ITEMS))) {
            if (auto group=policies.current_group()) group->reject("missing fixed Region prerequisites");
            return 0;
        }
#endif
        const bool extra=!strcmp(id,NMB_CAP_FIXED_TREES) || !strcmp(id,NMB_CAP_FIXED_ITEMS);
        const bool sockets=extra || !strcmp(id,NMB_CAP_FIXED_SOCKETS);
        if (((sockets || !strcmp(id,NMB_CAP_FIXED_UNIQUE_TYPES)) && !policies.requested_here(NMB_CAP_MODULE_PARENT)) ||
            (sockets && !policies.requested_here(NMB_CAP_FIXED_UNIQUE_TYPES)) ||
            (extra && !policies.requested_here(NMB_CAP_FIXED_SOCKETS))) {
            if (auto group=policies.current_group()) group->reject("missing fixed enum prerequisite in this group");
            return 0;
        }
    }
    if (id && !strcmp(id,NMB_CAP_ENUM_SOURCES) &&
        (!policies.requested_here(NMB_CAP_MODULE_PARENT) || !policies.requested_here(NMB_CAP_UNIQUE_TYPES))) {
        if(auto group=policies.current_group()) group->reject("enum sources require parent and UniqueType in this group");
        return 0;
    }
    if (id && !strcmp(id,NMB_CAP_ENUM_ARCHIVE) && !policies.requested_here(NMB_CAP_ENUM_SOURCES)) {
        if(auto group=policies.current_group()) group->reject("enum archive requires sources in this group");
        return 0;
    }
    const bool accepted = policies.subscribe(id, callback, user);
    if (!accepted && !policies.find(id))
        PolicyFault("module registration", id ? id : "<null>", "unknown capability");
    return accepted;
}
int __cdecl RegisterSaveData(NmbSaveDataLoad load, NmbSaveDataCapture capture, void* user) {
    return moduleRegistration && policies.subscribe_save_data(load, capture, user);
}
void __cdecl ModuleLog(const char* message) {
    if (message) { Log(message); Log("\r\n"); }
}
uint32_t DispatchPolicy(const char* id, const void* payload, uint32_t size) noexcept {
    if (ActivationState() != NMB_CAP_ACTIVE) return 0;
    const DWORD lastError = GetLastError();
    nmb::EventScope scope(id);
    if (!scope) {
        if (recursionFaults.fetch_add(1)<16) PolicyFault("host",id ? id : "<null>","capability recursion/depth rejected");
        SetLastError(lastError);
        return 0;
    }
    const NmbEvent event{sizeof(NmbEvent), size, id, ++nextSequence, payload};
    const auto votes = policies.dispatch(event);
    SetLastError(lastError);
    return votes;
}

void LogRejectedModule(const fs::path& path, std::string_view reason);

// Returns the number of accepted modules.
size_t LoadModules(const fs::path& directory) {
    if (!fs::is_directory(directory)) return 0;
    size_t acceptedCount = 0;
    std::vector<fs::path> paths;
    for (const auto& entry : fs::directory_iterator(directory)) {
        if (entry.is_regular_file() && nmb::mods::moduleFile(entry.path())) paths.push_back(entry.path());
    }
    std::ranges::sort(paths);
    static const NmbApi api{sizeof(NmbApi), NMB_ABI_VERSION, HostInfo, CapabilityCount,
        CapabilityAt, FindCapability, SubscribePolicy, ModuleLog, ActivationState,
        +[](const char* id) -> uint64_t { return moduleRegistration ? sharedHost.begin(id) : 0; },
        +[](int ok) -> int { return moduleRegistration && policies.submit_group(ok==1); },
        +[](uint64_t token) { return sharedHost.status(token); },
        +[](uint64_t token,int on) -> int { return sharedHost.toggle(token,on!=0); },
        +[](const NmbDetour* d) -> int { return moduleRegistration && sharedHost.add(d); },
        +[] { return sharedHost.count(); },
        +[](uint32_t i,NmbHookStatus* out) -> int { return sharedHost.at(i,out); }};
    static const NmbSaveDataApiV1 saveTable{sizeof(NmbSaveDataApiV1), NMB_SAVE_DATA_VERSION, RegisterSaveData};
    static const NmbSessionDataApiV1 sessionTable{sizeof(NmbSessionDataApiV1), NMB_SESSION_DATA_VERSION,
        nmb::session_data::get,nmb::session_data::put};
    static const auto extend = [](const NmbSaveDataApiV1* save,const NmbSessionDataApiV1* store) {
        NmbApiWithSessionData result{{api,save},store};
        result.prefix.base.size = store ? sizeof(result) : sizeof(result.prefix);
        return result;
    };
    static const auto both = extend(&saveTable,&sessionTable);
    static const auto sessions = extend(nullptr,&sessionTable);
    static const auto saves = extend(&saveTable,nullptr);
    const auto prepared = [](const char* id,uint32_t version) {
        const auto* cap = policies.find(id);
        return cap && cap->state == NMB_CAP_PREPARED && cap->payload_version == version;
    };
    const bool save = prepared(NMB_CAP_SAVE_DATA,NMB_SAVE_DATA_VERSION);
    const auto* offered = prepared(NMB_CAP_SESSION_DATA,NMB_SESSION_DATA_VERSION)
        ? &(save ? both : sessions).prefix.base : save ? &saves.prefix.base : &api;
    static NmbApiWithPlace withPlace{};
    if (prepared(NMB_CAP_PLACE,NMB_PLACE_VERSION)) {
        withPlace.prefix = extend(save ? &saveTable : nullptr,
            prepared(NMB_CAP_SESSION_DATA,NMB_SESSION_DATA_VERSION) ? &sessionTable : nullptr);
        withPlace.prefix.prefix.base.size = sizeof withPlace;
        withPlace.place = &nmb::place::table;
        offered = &withPlace.prefix.prefix.base;
    }
    // Recording comparison entries needs no hook, so every module may do it.
    // Tables of missing capabilities stay null and fail their own request.
    static NmbApiWithMatch withMatch{};
    withMatch.prefix.prefix = extend(save ? &saveTable : nullptr,
        prepared(NMB_CAP_SESSION_DATA,NMB_SESSION_DATA_VERSION) ? &sessionTable : nullptr);
    withMatch.prefix.prefix.prefix.base = api;
    withMatch.prefix.prefix.prefix.base.size = sizeof withMatch;
    withMatch.prefix.place = prepared(NMB_CAP_PLACE,NMB_PLACE_VERSION) ? &nmb::place::table : nullptr;
    withMatch.match = &nmb::match::table;
    offered = &withMatch.prefix.prefix.prefix.base;
#ifdef NMB_FIXED_TABLES
    static NmbApiWithDifficulty withDifficulty{};
    if (prepared(NMB_CAP_FIXED_DIFFICULTY,NMB_ENUM_ARCHIVE_VERSION)) {
        withDifficulty.prefix=withMatch;
        withDifficulty.prefix.prefix.prefix.prefix.base.size=sizeof withDifficulty;
        withDifficulty.difficulty=&nmb::difficulty::provider::table;
        offered=&withDifficulty.prefix.prefix.prefix.prefix.base;
    }
#endif
    for (const auto& path : paths) {
        HMODULE module = LoadLibraryExW(path.c_str(), nullptr,
            LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!module) { LogRejectedModule(path, "native LoadLibraryExW error " + std::to_string(GetLastError())); continue; }
        bool accepted = false;
        bool transaction = false;
        std::string identity;
        try {
            const auto describe = reinterpret_cast<NmbDescribe>(GetProcAddress(module, "NativeModDescribe"));
            const NmbModule* info = describe ? describe() : nullptr;
            if (info && info->size >= sizeof(NmbModule) && info->min_abi <= NMB_ABI_VERSION
                && info->max_abi >= NMB_ABI_VERSION && info->init && info->id
                && policies.begin(info->id)) {
                transaction = true;
                identity = info->id;
                nmb::match::begin(info->id, info->version, Fingerprint(path));
                moduleRegistration = true;
                const bool initialized = info->init(offered) == 1;
                moduleRegistration = false;
                accepted = policies.finish(initialized);
                transaction = false;
                nmb::match::finish(accepted);
            }
        } catch (...) {
            moduleRegistration = false;
            if (transaction) policies.finish(false);
            nmb::match::finish(false);
        }
        if (!accepted) {
            // Provisional callbacks are gone; init must not have started workers.
            FreeLibrary(module);
            LogRejectedModule(path, "native ABI, identity, capability or registration rejected");
        } else {
            ++acceptedCount;
            Log("native module accepted: " + identity + "\r\n");
        }
    }
    return acceptedCount;
}

// Requested before any module can register, so none can take the identity.
// Two groups: without the notice the list for the next start still works.
void RequestModModules() {
    if (!policies.begin("nativemodbase.mods")) return;
    bool requested = false;
    for (const auto& [group, id] : {std::pair{"list", nmb::mods::ListCap}, std::pair{"notice", nmb::mods::NoticeCap}}) {
        if (!policies.begin_group(group)) continue;
        requested |= policies.submit_group(policies.subscribe(id,NmbPlaceNoVote,nullptr));
    }
    policies.finish(requested);
}

// Installed modules load first and win against a copy inside a mod.
void LoadModModules(const fs::path& directory) {
    for (const auto& staged : nmb::mods::prepareStart(directory,Fingerprint,Log,nmb::mods::dialog)) {
        Log("native modules from mod: " + staged.mod.id + "\r\n");
        nmb::mods::known[staged.mod.id].loaded = LoadModules(staged.directory) != 0;
    }
}

// The host requests the comparison itself, so no module can forget it.
void RequestMatch() {
    if (!nmb::match::any()) return;
    const auto* cap = policies.find(NMB_CAP_MATCH);
    if (!cap || cap->state != NMB_CAP_PREPARED || !policies.begin("nativemodbase")) {
        Log("match: unavailable, compare native modules and settings by hand before multiplayer\r\n");
        return;
    }
    wchar_t file[32768];
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&RequestMatch), &self);
    const auto length = GetModuleFileNameW(self, file, static_cast<DWORD>(std::size(file)));
    const auto hash = length && length < std::size(file) ? Fingerprint(file) : std::string();
    nmb::match::hostLine = std::format("{}nativemodbase {} ({})", nmb::match::Prefix, hostInfo.host_version, hash.substr(0,8));
    policies.finish(policies.subscribe(NMB_CAP_MATCH,NmbPlaceNoVote,nullptr));
}

void LogRejectedModule(const fs::path& path, std::string_view reason) {
    const auto name = path.filename().u8string();
    auto message = std::string("native module rejected: ");
    message.append(reinterpret_cast<const char*>(name.data()), name.size());
    message.append(": ").append(reason).append("\r\n");
    Log(message);
}

std::string DescribeHook(const nmb::HookSpec& spec) {
    const char* id = spec.id && *spec.id ? spec.id : "<missing id>";
    if (const auto range = nmb::guarded_range(spec))
        return std::format("{} (guarded VA [{:#x}, {:#x}))", id, range->begin, range->end);
    return std::format("{} (invalid guarded range)", id);
}

std::string HookRejectionMessage(const nmb::HookRejection& rejection) {
    const char* reason = "invalid hook specification";
    switch (rejection.reason) {
    case nmb::HookRejectionReason::invalid_spec: break;
    case nmb::HookRejectionReason::original_slot_in_use: reason = "original trampoline slot is not empty"; break;
    case nmb::HookRejectionReason::shared_original_slot: reason = "shared original trampoline slot"; break;
    case nmb::HookRejectionReason::duplicate_id: reason = "duplicate hook ID"; break;
    case nmb::HookRejectionReason::competing_target: reason = "competing ownership at the same target"; break;
    case nmb::HookRejectionReason::overlapping_ranges: reason = "overlapping guarded ranges"; break;
    }
    auto message = std::format("physical hook registration rejected: {}; requested {}", reason,
        DescribeHook(rejection.requested));
    if (rejection.existing) message += "; existing " + DescribeHook(*rejection.existing);
    return message + "; no writes\r\n";
}

void LogCapabilityStatus(const char* id, const char* state, const char* reason) {
    Log(std::format("capability={} state={} reason={}\r\n", id, state, reason));
}

std::string PatchHex(std::span<const unsigned char> bytes) {
    std::string hex;
    for (const auto byte : bytes) hex += std::format("{:02x}", byte);
    return hex;
}

uint32_t CheckHookIntegrity(std::span<const nmb::HookPatch> patches, uintptr_t imageBase) {
    uint32_t mismatches = 0;
    for (const auto& patch : patches) {
        nmb::PatchBytes live{};
        const auto integrity = nmb::read_patch(patch, live);
        if (integrity == nmb::PatchIntegrity::matching) continue;
        ++mismatches;
        const auto rva = reinterpret_cast<uintptr_t>(patch.address) - imageBase;
        Log(std::format("hook integrity mismatch: {} write_rva={:#x} expected={} observed={}\r\n",
            patch.spec.id, rva, PatchHex(std::span(patch.expected).first(patch.size)),
            integrity == nmb::PatchIntegrity::changed ? PatchHex(std::span(live).first(patch.size)) : "unreadable"));
    }
    return mismatches;
}

void Initialize() {
    if (!processClaim.try_claim()) {
        OutputDebugStringW(L"NativeModBase: another host already owns this process");
        return;
    }
    wchar_t image[32768];
    const auto length = GetModuleFileNameW(nullptr, image, static_cast<DWORD>(std::size(image)));
    if (!length || length >= std::size(image)) {
        return;
    }
    const fs::path executable(image);
    const auto directory = executable.parent_path() / L"NativeModBase";
    fs::create_directories(directory);
    logFile = CreateFileW((directory / L"host.log").c_str(), FILE_APPEND_DATA,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (logFile == INVALID_HANDLE_VALUE) {
        OutputDebugStringW(L"NativeModBase: could not open host.log");
        return;
    }
    Log("ASI initialized; pid=" + std::to_string(GetCurrentProcessId()) + "\r\n");
    // Loaded filenames are observations, never proof of ownership of a patch.
    for (const auto name : {L"version.dll",L"dxgi.dll",L"xinput9_1_0.dll"}) {
        const auto candidate = executable.parent_path()/name;
        if (GetModuleHandleW(candidate.c_str()))
            Log("local library present: "+candidate.filename().string()+"\r\n");
    }
    const auto fingerprint = Fingerprint(executable);
    const auto* profile = nmb::select_profile(fingerprint.c_str());
    if (!profile) {
        Log("unsupported executable SHA-256\r\n");
        return;
    }

    hostInfo.profile_id = profile->id;
    hostInfo.executable_sha256 = profile->hash;
    hostInfo.executable_version = profile->version;
    Log(std::string("profile=") + profile->id + " sha256=" + profile->hash + "\r\n");
    auto* const base = reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));
    auto* const loader = base + profile->loader;
    auto* const attack = base + profile->attack_dispatch;
    const auto* const attackCall = base + profile->attack_call;
    const auto observerReady = [&](bool attackEvent) {
        return attackEvent ? nmb::matches_bytes(attack,AttackBytes) &&
            nmb::matches_bytes(attackCall,AttackCall) : nmb::matches_bytes(loader,LoaderBytes);
    };
    const bool steam=std::strcmp(profile->id,"steam-34201")==0;
    struct Provider {
        const char* id;
        bool (*prepare)(const char*,bool,unsigned char*);
        std::span<const nmb::HookSpec> (*hooks)(const char*);
        uint32_t evidence;
        const char* limitation;
        uint32_t votes = NMB_VOTE_DENY;
    };
    const auto prepareNotify=+[](const char*,bool useSteam,unsigned char* image){return nmb::PrepareNotify(useSteam,image);};
    const auto notifyHooks=+[](const char*){return nmb::NotifyHooks();};
    const Provider providers[]{
        {NMB_CAP_TARGET_ELIGIBILITY,nmb::PrepareBlueprintCapability,nmb::BlueprintHooks,NMB_EVIDENCE_STATIC,"Broad native eligibility; live gameplay pending"},
        {NMB_CAP_OBJECT_STRENGTH,nmb::PrepareBlueprintCapability,nmb::BlueprintHooks,NMB_EVIDENCE_STATIC,"Native strength; live gameplay pending"},
        {NMB_CAP_DANGER_ACTIVATION,nmb::PrepareBlueprintCapability,nmb::BlueprintHooks,NMB_EVIDENCE_STATIC,"Native danger lifecycle; live acceptance pending"},
        {NMB_CAP_CHAIN_REPLACEMENT,nmb::PrepareCombatCapability,nmb::CombatHooks,NMB_EVIDENCE_STATIC,"Bounded chain transition; live acceptance pending"},
        {NMB_CAP_FIRE_TARGET,nmb::PrepareCombatCapability,nmb::CombatHooks,NMB_EVIDENCE_STATIC,"Native primary-fire LOS; live acceptance pending"},
        {NMB_CAP_IDLE_WINNER,nmb::PrepareCombatCapability,nmb::CombatHooks,NMB_EVIDENCE_STATIC,"Bounded idle winner preference; live acceptance pending"},
        {NMB_CAP_IDLE_INLAND_SEARCH,nmb::PrepareCombatCapability,nmb::CombatHooks,NMB_EVIDENCE_STATIC,"Initial inland preference only; live acceptance pending"},
        {NMB_CAP_IDLE_WATER_SEARCH,nmb::PrepareCombatCapability,nmb::CombatHooks,NMB_EVIDENCE_STATIC,"Idle water selection; live acceptance pending"},
        {NMB_CAP_IDLE_SEARCH,nmb::PrepareCombatCapability,nmb::CombatHooks,NMB_EVIDENCE_STATIC,"Idle stationary selection; live acceptance pending"},
        {NMB_CAP_FIRE_RESERVATION,nmb::PrepareCombatCapability,nmb::CombatHooks,NMB_EVIDENCE_STATIC,"Scheduled ordinary fire reservation; live acceptance pending"},
        {NMB_CAP_AREA_ONLY_FIRE,nmb::PrepareCombatCapability,nmb::CombatHooks,NMB_EVIDENCE_STATIC,"Area-only admission at ordinary fire checks; live acceptance pending"},
        {NMB_CAP_ORDERED_TARGET,nmb::PrepareCombatCapability,nmb::CombatHooks,NMB_EVIDENCE_STATIC,"Native ordered targeting; live acceptance pending"},
        {NMB_CAP_MOVING_NOTIFICATION_TARGET,prepareNotify,notifyHooks,NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,"Native notification comparison; live outcome pending"},
        {NMB_CAP_MODULE_PARENT,+[](const char*,bool s,unsigned char* image){return nmb::PrepareModuleParent(s,image);},
         +[](const char*){return nmb::ModuleParentHooks();},NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,
         "Area-scoped published mod types build-menu selection; live acceptance pending",NMB_VOTE_NONE},
#ifdef NMB_FIXED_TABLES
        {NMB_CAP_FIXED_DIFFICULTY,nmb::difficulty::provider::preflight,nmb::difficulty::provider::hooks,
         NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,"Fixed DifficultyCategory Mod1 to Mod66. Single-player.",NMB_VOTE_NONE},
        {NMB_CAP_FIXED_BATTLE,nmb::battle::prepare,nmb::battle::hooks,NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,
         "Fixed AttackType Mod1 to Mod122 and AttackableType Mod1 to Mod27. Single-player.",NMB_VOTE_NONE},
        {NMB_CAP_FIXED_QUESTS,nmb::quests::prepare,nmb::quests::hooks,NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,
         "Fixed QuestCategory Mod1 to Mod111, QuestTrackerCategory Mod1 to Mod116 and QuestBookCategory Mod1 to Mod115. Single-player.",NMB_VOTE_NONE},
        {NMB_CAP_FIXED_POPUPS,nmb::popups::prepare,
         +[](const char*){return std::span<const nmb::HookSpec>{};},NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,
         "Fixed GenericPopup Mod1 to Mod60. Single-player.",NMB_VOTE_NONE},
#if defined(NMB_FIXED_REGION_TRIAL) && defined(NMB_ENUM_REGION_TRIAL)
#ifdef NMB_ENUM_FESTIVAL_TRIAL
        {NMB_CAP_FIXED_FESTIVALS,+[](const char*,bool,unsigned char*) {return true;},
         +[](const char*){return std::span<const nmb::HookSpec>{};},NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,
         "Fixed FestivalType Mod1 to Mod7 with the regional festival tables. Single-player.",NMB_VOTE_NONE},
#endif
        {NMB_CAP_FIXED_REGION_MENUS,+[](const char*,bool s,unsigned char* image) {
             return nmb::enum_archive::live::sessions::dependencies(image,s);
         },+[](const char*){return std::span<const nmb::HookSpec>{};},NMB_EVIDENCE_STATIC,
         "Fixed Regions Mod4 to Mod27 and per-player menus. Single-player.",NMB_VOTE_NONE},
#endif
        {TreeCapability,nmb::enum_archive::live::prepareFixed,nmb::enum_archive::live::hooks,NMB_EVIDENCE_STATIC,
         "Fixed FreeAreaType and world-bound tree replay. Single-player.",NMB_VOTE_NONE},
        {SocketCapability,nmb::enum_sources::prepare,nmb::enum_sources::hooks,NMB_EVIDENCE_STATIC,
         "Fixed socket groups and radius categories. Single-player.",NMB_VOTE_NONE},
        {UniqueCapability,nmb::unique_types::prepare,
         +[](const char*){return std::span<const nmb::HookSpec>{};},NMB_EVIDENCE_STATIC,
         "Fixed UniqueType families Mod21 to Mod109. Single-player.",NMB_VOTE_NONE},
        {NMB_CAP_FIXED_ITEMS,nmb::enum_sources::prepare,
         +[](const char*){return std::span<const nmb::HookSpec>{};},NMB_EVIDENCE_STATIC,
         "Fixed ItemAllocation up to bit 63. Single-player.",NMB_VOTE_NONE},
#else
        {NMB_CAP_ENUM_ARCHIVE,nmb::enum_archive::live::prepare,nmb::enum_archive::live::hooks,NMB_EVIDENCE_STATIC,
         "Single-player UniqueType archive only. Experimental. Ubisoft round trip, Steam offline.",NMB_VOTE_NONE},
        {NMB_CAP_ENUM_SOURCES,nmb::enum_sources::prepare,nmb::enum_sources::hooks,NMB_EVIDENCE_STATIC,
         "Accepted filesystem sources before a full ToolOne reload. Experimental single-player.",NMB_VOTE_NONE},
        {NMB_CAP_UNIQUE_TYPES,nmb::unique_types::prepare,
         +[](const char*){return std::span<const nmb::HookSpec>{};},NMB_EVIDENCE_STATIC,
         "Dynamic UniqueType mappings require the world directory. Experimental single-player.",NMB_VOTE_NONE},
#endif
        {NMB_CAP_SESSION_DATA,PrepareOre,OreHooks,NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,
         "Current session policy callbacks only. Save transfer only. No live replication.",NMB_VOTE_NONE},
        {NMB_CAP_PLACE,nmb::place::prepare,
         +[](const char*){return std::span<const nmb::HookSpec>{};},NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,
         "Read-only session, area and island queries inside callbacks. No hooks.",NMB_VOTE_NONE},
        {NMB_CAP_MATCH,nmb::match::prepare,nmb::match::hooks,NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,
         "Compares native modules and settings in the multiplayer lobby. Steam offline only.",NMB_VOTE_NONE},
        {NMB_CAP_FIRST_MOD_PASS,nmb::mod_pass::prepare,nmb::mod_pass::hooks,NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,
         "Order of Vanilla's first modloader pass and the first mod.io answer. Steam offline only."},
        {NMB_CAP_STEP_ORDER,nmb::step_order::prepare,nmb::step_order::hooks,NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,
         "Order of the jobs of a simulation step. Every multiplayer peer needs it. Steam offline only."},
        {NMB_CAP_LOADING_PAUSE,nmb::loading_pause::prepare,nmb::loading_pause::hooks,NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,
         "Pause of the loading screen in multiplayer. Every multiplayer peer needs it. Steam offline only."},
        {NMB_CAP_TAKEOVER_BUILDINGS,nmb::takeover::prepare,nmb::takeover::hooks,NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,
         "Buildings of an island conquered by a player. AI conquerors stay Vanilla. Multiplayer acceptance pending."},
        {NMB_CAP_TAKEOVER_MODULES,nmb::takeover::prepare,nmb::takeover::hooks,NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,
         "Modules of buildings that a conquest by a player rebuilds. AI conquerors stay Vanilla. Multiplayer acceptance pending."},
        {NMB_CAP_ACTIVE_MODS,nmb::mods::prepare,nmb::mods::hooks,NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,
         "Folders of the active mods after each complete modloader pass.",NMB_VOTE_NONE},
        {nmb::mods::ListCap,nmb::mods::prepare,nmb::mods::hooks,NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,
         "Host only. Active mods with native modules for the next start.",NMB_VOTE_NONE},
        {nmb::mods::NoticeCap,nmb::mods::prepare,nmb::mods::hooks,NMB_EVIDENCE_STATIC,
         "Host only. Restart notice.",NMB_VOTE_NONE},
        {NMB_CAP_DLC_SLOT_ORE_PERSISTENCE,PrepareOre,OreHooks,NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,
         "Experimental MP/coop requires identical providers, assets and synchronized edits on all peers.",NMB_VOTE_NONE}
    };
    capabilities.clear(); capabilities.reserve(std::size(providers) + 4);
    for(const auto& provider:providers) {
        const bool available=provider.prepare(provider.id,steam,base);
        capabilities.push_back({sizeof(NmbCapability),available ? uint32_t(NMB_CAP_PREPARED) : uint32_t(NMB_CAP_UNAVAILABLE),
            provider.id,1,provider.votes,provider.evidence,0,provider.limitation});
    }
    capabilities.push_back({sizeof(NmbCapability),NMB_CAP_UNAVAILABLE,
        NMB_CAP_SAVE_DATA,NMB_SAVE_DATA_VERSION,NMB_VOTE_NONE,NMB_EVIDENCE_STATIC|NMB_EVIDENCE_OFFLINE,0,
        "Native save-data capture and load publication are pending"});
    capabilities.push_back({sizeof(NmbCapability),NMB_CAP_UNAVAILABLE,
        NMB_CAP_BEFORE_SAVE_JOBS,NMB_BEFORE_SAVE_JOBS_VERSION,NMB_VOTE_NONE,NMB_EVIDENCE_STATIC,0,
        "Native save origin and world ownership are pending"});
    const auto observerStart=capabilities.size();
    for (const char* id : {NMB_CAP_LOADER_PASS,NMB_CAP_ATTACK_NOTIFICATION})
        capabilities.push_back({sizeof(NmbCapability),observerReady(capabilities.size()!=observerStart) ?
            uint32_t(NMB_CAP_PREPARED) : uint32_t(NMB_CAP_UNAVAILABLE),id,1,NMB_VOTE_NONE,
            NMB_EVIDENCE_STATIC,0,"Read-only notification"});
    nmb::SetBlueprintDispatch(DispatchPolicy);
    nmb::SetCombatDispatch(DispatchPolicy);
    nmb::SetNotifyDispatch(DispatchPolicy);
    nmb::mod_pass::dispatch = DispatchPolicy;
    nmb::mod_pass::report = Log;
    nmb::step_order::dispatch = DispatchPolicy;
    nmb::loading_pause::dispatch = DispatchPolicy;
    nmb::takeover::dispatch = DispatchPolicy;
    nmb::takeover::report = Log;
    nmb::mods::dispatch = DispatchPolicy;
    policies.set_fault_sink(PolicyFault);
    for (size_t i = 0; i < capabilities.size(); ++i) {
        const auto& cap = capabilities[i];
        if (cap.state == NMB_CAP_UNAVAILABLE)
            LogCapabilityStatus(cap.id, "unavailable",
                i < std::size(providers) ? "native_preflight_failed" : "provider_pending");
    }
    activation.store(NMB_CAP_PREPARED,std::memory_order_release);
#ifndef NMB_ORE_TRACE
    RequestModModules();
    LoadModules(directory/L"modules");
    if (policies.wants(nmb::mods::ListCap)) LoadModModules(directory);
    RequestMatch();
#else
    Log("ore trace diagnostic only, observer and module loading disabled\r\n");
#endif
    // Recheck only requested dependencies after external initialization. A
    // failed dependency rejects the group requiring it.
    for(size_t i=0;i<std::size(providers);++i) if(policies.wants(providers[i].id)
        && !providers[i].prepare(providers[i].id,steam,base)) {
        capabilities[i].state=NMB_CAP_UNAVAILABLE;
        LogCapabilityStatus(providers[i].id, "unavailable", "native_preflight_failed_after_module_init");
    }
    for (size_t i=0;i<2;++i)
        if (!observerReady(i!=0)) capabilities[observerStart+i].state=NMB_CAP_UNAVAILABLE;
    policies.reject_unavailable();
#ifdef NMB_FIXED_TABLES
    const auto unavailableEnum=[&](const char* id) {
        for (auto& cap:capabilities)
            if (!strcmp(cap.id,id)) cap.state=NMB_CAP_UNAVAILABLE;
        policies.reject_unavailable();
    };
#else
    policies.require_exclusive_pair(NMB_CAP_ENUM_ARCHIVE,NMB_CAP_ENUM_SOURCES);
#endif
    const auto reportCapabilities = [&](const char* reason) {
        const auto report = [&](const char* id, bool wanted) {
            if (!wanted) LogCapabilityStatus(id, "unused", "no_accepted_subscription");
            else if (reason) LogCapabilityStatus(id, "unavailable", reason);
            else LogCapabilityStatus(id, "active", "hooks_enabled");
        };
        for (const auto& cap : capabilities)
            if (cap.state != NMB_CAP_UNAVAILABLE) report(cap.id, policies.wants(cap.id));
    };

#ifdef NMB_ENUM_SOCKETS
    // A failed startup can retain dormant reader state and trampolines.
    static nmb::HookRegistry hooks;
#else
    nmb::HookRegistry hooks;
#endif
#ifdef NMB_ORE_TRACE
    MODULEINFO info{};
    if (!K32GetModuleInformation(GetCurrentProcess(),GetModuleHandleW(nullptr),&info,sizeof info)
        || info.lpBaseOfDll != base || info.SizeOfImage != nmb::trace::expectedSize(steam)) {
        activation.store(NMB_CAP_UNAVAILABLE);
        Log("ore trace image bounds rejected\r\n");
        return;
    }
    const std::span<unsigned char> traceImage{base,info.SizeOfImage};
    if (!nmb::trace::prepare(traceImage,steam,hooks)
        || !nmb::trace::openLog(directory,profile->id,profile->hash,true)) {
        activation.store(NMB_CAP_UNAVAILABLE);
        Log("ore trace preflight or output failed\r\n");
        return;
    }
#endif
    const nmb::HookSpec loaderSite{"observer.loader",loader,reinterpret_cast<void*>(&LoaderDetour),&LoaderOriginal};
    const nmb::HookSpec attackSite{"observer.attack",attack,reinterpret_cast<void*>(&AttackDetour),&AttackOriginal};
    // Reserve built-in sites before resolving mod-supplied descriptions. Only
    // surviving subscriptions contribute to the actual installation below.
    nmb::HookRegistry reserved;
    reserved.require(loaderSite);
    reserved.require(attackSite);
    reserved.reserve(base+profile->attack_call,0,sizeof AttackCall);
    nmb::reserve_builtin_sites(reserved,base,steam);
    nmb::enum_archive::live::reserve(reserved,base,steam);
    nmb::match::reserve(reserved,base,steam);
    nmb::mod_pass::reserve(reserved,base,steam);
    nmb::step_order::reserve(reserved,base,steam);
    nmb::loading_pause::reserve(reserved,base,steam);
    nmb::takeover::reserve(reserved,base,steam);
    nmb::mods::reserve(reserved,base,steam);
    for(auto offset:nmb::enum_sources::targets(steam)) reserved.reserve(base+offset);
    for(auto rva:{0xa65d5u,0xa6b51u,0xa3b7cu,0xa6a85u})
        reserved.reserve(base+rva,0,5);
    if (policies.wants(UniqueCapability)) nmb::unique_types::reserve(reserved,base,nmb::unique_types::layout(steam));
    MODULEINFO bounds{};
    if (!K32GetModuleInformation(GetCurrentProcess(),GetModuleHandleW(nullptr),&bounds,sizeof bounds)
        || bounds.lpBaseOfDll!=base) bounds.SizeOfImage=0;
#ifdef NMB_ENUM_SOCKETS
    bool socketAvailable=true;
    const auto socketDemand=[&] {
#ifdef NMB_FIXED_TABLES
        return socketAvailable && policies.wants(SocketCapability);
#else
        return socketAvailable && policies.exclusive_pair(NMB_CAP_ENUM_ARCHIVE,NMB_CAP_ENUM_SOURCES) &&
            policies.wants(NMB_CAP_UNIQUE_TYPES) && policies.wants(NMB_CAP_MODULE_PARENT) &&
            !policies.wants(NMB_CAP_SAVE_DATA);
#endif
    };
    std::shared_ptr<nmb::enum_sources::Catalog> socketCatalog;
#ifdef NMB_ENUM_SESSIONS
#ifdef NMB_ENUM_TREES
    nmb::free_area::LoaderGroup treeGroup;
#endif
    bool sessionsAvailable=false;
    nmb::enum_archive::live::sessions::StartupGroup sessionGroup;
#endif
#ifdef NMB_FIXED_TABLES
#if defined(NMB_FIXED_REGION_TRIAL) && defined(NMB_ENUM_REGION_TRIAL)
    // A single SDK group edits this native record. Content mods do not
    // register or own individual Region slots.
    const nmb::Group* menuGroup{};
    unsigned menuCount{};
    policies.visit_bindings([&](const nmb::Group& group,const char* cap) {
        if (group.valid() && !strcmp(cap,NMB_CAP_FIXED_REGION_MENUS)) {
            ++menuCount;
            menuGroup=&group;
        }
    });
    // Stage all shared readers as a unit. The loader binds its source on
    // success, so it must be last. Nothing is installed during this pass.
    const auto stageRegions=[&] {
        if (menuCount!=1 || !socketDemand()) return false;
        auto combined=nmb::enum_sources::Catalog::makeFixed(base,steam,NMB_SOURCE_SOCKETS_TREES_ITEMS);
        if (!combined || !nmb::region::RegionTable::makeFixed(base,steam,combined->regions)) return false;
        combined->menuModule=menuGroup->owner;
        namespace cache=nmb::enum_sources::cache_group;
        auto previous=hooks,claims=reserved;
        const auto prepareReaders=[&] {
            if (!cache::prepare(hooks,base,steam,true,true)) return false;
            if (cache::reserve(hooks,reserved)) return true;
            // reserve only commits its claims on success.
            cache::discardStaged();
            hooks=previous;
            return false;
        };
#ifdef NMB_ENUM_FESTIVAL_TRIAL
        nmb::festivals::staged=policies.wants(NMB_CAP_FIXED_FESTIVALS);
#endif
        if (!prepareReaders()) {
#ifdef NMB_ENUM_FESTIVAL_TRIAL
            if (!nmb::festivals::staged) return false;
            nmb::festivals::staged=false;
            unavailableEnum(NMB_CAP_FIXED_FESTIVALS);
            if (!menuGroup->valid() || !prepareReaders()) return false;
#else
            return false;
#endif
        }
        if (!cache::prepareAllocations(hooks,reserved,base,steam) ||
            !sessionGroup.stage(hooks,reserved,base,steam,true) ||
            !treeGroup.stage(hooks,reserved,base,steam,ModuleLog)) {
            cache::discardStaged();
            hooks=std::move(previous);
            reserved=std::move(claims);
            sessionGroup={};
            return false;
        }
        socketCatalog=std::move(combined);
        sessionsAvailable=true;
        return true;
    };
    const bool regionsActive=policies.wants(NMB_CAP_FIXED_REGION_MENUS) && stageRegions();
#ifdef NMB_ENUM_FESTIVAL_TRIAL
    if (!regionsActive) {
        nmb::festivals::staged=false;
        if (policies.wants(NMB_CAP_FIXED_FESTIVALS)) unavailableEnum(NMB_CAP_FIXED_FESTIVALS);
    }
#endif
    if (!regionsActive && policies.wants(NMB_CAP_FIXED_REGION_MENUS)) {
        unavailableEnum(NMB_CAP_FIXED_REGION_MENUS);
        Log("ERROR fixed Region preflight failed, retrying independent categories\r\n");
    }
#else
    constexpr bool regionsActive=false;
#endif
    if (!regionsActive && socketDemand()) {
        socketCatalog=nmb::enum_sources::Catalog::makeFixed(base,steam,NMB_SOURCE_SOCKETS);
        if (!socketCatalog) unavailableEnum(SocketCapability);
    }
    const auto fixedDemandMatches=[&] {
#if defined(NMB_FIXED_REGION_TRIAL) && defined(NMB_ENUM_REGION_TRIAL)
#ifdef NMB_ENUM_FESTIVAL_TRIAL
        if (nmb::festivals::staged!=policies.wants(NMB_CAP_FIXED_FESTIVALS)) return false;
#endif
        if (regionsActive) return menuGroup->valid() && policies.wants(NMB_CAP_FIXED_REGION_MENUS) &&
            socketDemand() && socketCatalog && socketCatalog->regions.isFixed() &&
            sessionsAvailable && nmb::enum_sources::cache_group::allocations &&
            policies.wants(UniqueCapability) && policies.wants(TreeCapability) && policies.wants(NMB_CAP_FIXED_ITEMS);
        if (policies.wants(NMB_CAP_FIXED_REGION_MENUS)) return false;
#endif
        return !socketDemand() || (socketCatalog && sessionsAvailable==policies.wants(TreeCapability) &&
            bool(nmb::enum_sources::cache_group::allocations)==policies.wants(NMB_CAP_FIXED_ITEMS));
    };
#endif
    // A successful combined pass has already staged all five prerequisites.
    const auto needsBasePass=[&] {
#ifdef NMB_FIXED_TABLES
        if (regionsActive) return false;
#endif
        return socketDemand();
    };
    if (needsBasePass()) {
#if defined(NMB_ENUM_REWARD_TRIAL) && !defined(NMB_FIXED_TABLES)
        constexpr bool rewardTrial=true;
#else
        constexpr bool rewardTrial=false;
#endif
#if defined(NMB_ENUM_REGION_TRIAL) && !defined(NMB_FIXED_TABLES)
        constexpr bool regionFields=true;
#else
        constexpr bool regionFields=false;
#endif
        auto beforeSockets=hooks;
        const bool staged=nmb::enum_sources::cache_group::prepare(hooks,base,steam,rewardTrial,regionFields);
        if (!staged || !nmb::enum_sources::cache_group::reserve(hooks,reserved)) {
            if (staged) nmb::enum_sources::cache_group::discardStaged();
            if (rewardTrial) {
                activation.store(NMB_CAP_UNAVAILABLE);
                Log("enum socket trial preflight failed\r\n");
                return;
            }
            // No hooks created yet. reserve() publishes its copy only on
            // success. Keep the independently validated UniqueType path.
            hooks=std::move(beforeSockets);
            socketAvailable=false;
#ifdef NMB_FIXED_TABLES
            socketCatalog.reset();
            unavailableEnum(SocketCapability);
#endif
            Log("ERROR enum socket preflight failed, continuing with UniqueType only\r\n");
        }
    }
    if (needsBasePass()) {
#ifdef NMB_ENUM_SESSIONS
#ifdef NMB_ENUM_TREES
#ifdef NMB_FIXED_TABLES
        if (policies.wants(TreeCapability)) {
            socketCatalog->trees=nmb::free_area::Names::fixed(base,steam);
            if (!socketCatalog->trees) unavailableEnum(TreeCapability);
        }
        if (policies.wants(TreeCapability))
#endif
        {
            // Keep both registries at the socket boundary until the session
            // callbacks and all tree consumers have passed preflight.
            auto beforeTrees=hooks;
            auto socketClaims=reserved;
            sessionsAvailable=sessionGroup.stage(hooks,reserved,base,steam,false) &&
                treeGroup.stage(hooks,reserved,base,steam,ModuleLog);
            if (!sessionsAvailable) {
                hooks=std::move(beforeTrees);
                reserved=std::move(socketClaims);
#ifdef NMB_FIXED_TABLES
                socketCatalog->trees.reset();
                unavailableEnum(TreeCapability);
#endif
                Log("ERROR FreeAreaType preflight failed, continuing with sockets and UniqueType\r\n");
            }
        }
#else
        sessionsAvailable=sessionGroup.stage(hooks,reserved,base,steam);
        if (!sessionsAvailable) {
            activation.store(NMB_CAP_UNAVAILABLE);
            Log("enum session trial preflight failed\r\n");
            return;
        }
#endif
#endif
#ifdef NMB_FIXED_TABLES
        if (policies.wants(NMB_CAP_FIXED_ITEMS)) {
            auto items=nmb::enum_sources::Catalog::makeFixed(base,steam,NMB_SOURCE_SOCKETS_ITEMS);
            if (items && nmb::enum_sources::cache_group::prepareAllocations(hooks,reserved,base,steam)) {
                socketCatalog->items=items->items;
            } else {
                unavailableEnum(NMB_CAP_FIXED_ITEMS);
                Log("ERROR ItemAllocation preflight failed, retaining the existing enum categories\r\n");
            }
        }
#else
#ifdef NMB_ENUM_ALLOCATIONS
        if (!nmb::enum_sources::cache_group::prepareAllocations(hooks,reserved,base,steam))
            Log("ERROR ItemAllocation preflight failed, retaining the existing enum categories\r\n");
#endif
        socketCatalog=std::make_shared<nmb::enum_sources::Catalog>();
#endif
#if defined(NMB_ENUM_REWARD_TRIAL) && defined(NMB_ENUM_REGION_TRIAL) && !defined(NMB_FIXED_TABLES)
        // The controlled fixture supplies no ItemAllocation or FreeAreaType.
        socketCatalog->sourceMode=NMB_SOURCE_ALL;
#elif defined(NMB_ENUM_TREES)
        socketCatalog->sourceMode=sessionsAvailable?NMB_SOURCE_SOCKETS_TREES:NMB_SOURCE_SOCKETS;
#ifdef NMB_ENUM_ALLOCATIONS
        if (nmb::enum_sources::cache_group::allocations)
            socketCatalog->sourceMode=sessionsAvailable?NMB_SOURCE_SOCKETS_TREES_ITEMS:NMB_SOURCE_SOCKETS_ITEMS;
#endif
#else
        socketCatalog->sourceMode=NMB_SOURCE_SOCKETS;
#endif
    }
#endif
    // The socket cache owns the entire reload sequence, including this call.
#ifdef NMB_ENUM_SOCKETS
    if (!socketCatalog)
#endif
        reserved.reserve(base+(steam ? 0xa67effu : 0xa645afu),0,5);
#ifdef NMB_FIXED_TABLES
    // Only the accepted callback group may interpret its own module record.
    namespace choices=nmb::difficulty::provider;
    const nmb::Group* difficultyGroup{};
    if (policies.wants(NMB_CAP_FIXED_DIFFICULTY)) {
        unsigned receivers{};
        policies.visit_bindings([&](const nmb::Group& group,const char* cap) {
            if (group.valid() && !strcmp(cap,NMB_CAP_FIXED_DIFFICULTY)) {
                ++receivers;
                difficultyGroup=&group;
            }
        });
        unsigned dependencies{};
        policies.visit_bindings([&](const nmb::Group& group,const char* cap) {
            if (&group==difficultyGroup && (!strcmp(cap,NMB_CAP_MODULE_PARENT) ||
                !strcmp(cap,UniqueCapability) || !strcmp(cap,SocketCapability) ||
                !strcmp(cap,TreeCapability) || !strcmp(cap,NMB_CAP_FIXED_ITEMS))) ++dependencies;
        });
        auto claims=reserved;
        bool ok=receivers==1 && dependencies==5 && sessionsAvailable && socketCatalog &&
            (socketCatalog->menuModule.empty() || socketCatalog->menuModule==difficultyGroup->owner) &&
            nmb::difficulty::claim(base,steam,hooks,&claims);
        if (ok) {
            for (const auto& spec:choices::hooks(nullptr).subspan(nmb::difficulty::Entries::total))
                claims.require(spec);
            ok=!claims.rejection();
        }
        if (ok) reserved=std::move(claims);
        else unavailableEnum(NMB_CAP_FIXED_DIFFICULTY);
    }
    const auto& regional=nmb::enum_sources::cache_group::regional;
    const auto* associated=regional?&regional->specs[1]:nullptr;
    if (policies.wants(NMB_CAP_FIXED_BATTLE)) {
        auto claims=reserved;
        if (nmb::battle::claim(base,steam,hooks,&claims,bool(regional))) reserved=std::move(claims);
        else {
            Log("AttackType and AttackableType unavailable; conflicting host reservation\r\n");
            unavailableEnum(NMB_CAP_FIXED_BATTLE);
        }
    }
    if (policies.wants(NMB_CAP_FIXED_QUESTS)) {
        auto claims=reserved;
        if (nmb::quests::claim(base,steam,hooks,&claims,bool(regional),policies.wants(NMB_CAP_FIXED_BATTLE)))
            reserved=std::move(claims);
        else {
            Log("QuestCategory, QuestTrackerCategory and QuestBookCategory unavailable; conflicting host reservation\r\n");
            unavailableEnum(NMB_CAP_FIXED_QUESTS);
        }
    }
    if (policies.wants(NMB_CAP_FIXED_POPUPS)) {
        auto claims=reserved;
        if (nmb::popups::claim(base,steam,hooks,&claims,associated)) reserved=std::move(claims);
        else unavailableEnum(NMB_CAP_FIXED_POPUPS);
    }
#endif
    sharedHost.detours.validate(base,bounds.SizeOfImage,profile->hash,reserved);
    sharedHost.describe();
    policies.prune();
    struct Completion {
        ~Completion() {
            if (activation.load()!=NMB_CAP_ACTIVE) {
                activation.store(NMB_CAP_UNAVAILABLE);
                sharedHost.publish(false);
            }
        }
    } completion;
#ifdef NMB_FIXED_TABLES
    if (!fixedDemandMatches()) {
        reportCapabilities("fixed_enum_dependency_withdrawn");
        return;
    }
#endif
    for (const auto& g:policies.groups()) if (!g->valid())
        PolicyFault(g->owner.c_str(),g->id.c_str(),g->reason.c_str());
    if (policies.wants(NMB_CAP_LOADER_PASS)) hooks.require(loaderSite);
    if (policies.wants(NMB_CAP_ATTACK_NOTIFICATION)) {
        AttackCallerReturn=attackCall+sizeof AttackCall;
        hooks.require(attackSite);
    }

    for(const auto& provider:providers) if(policies.wants(provider.id))
        for(const auto& hook:provider.hooks(provider.id)) hooks.require(hook);
    const bool bound=sharedHost.detours.require(hooks);
    if (const auto& rejection = hooks.rejection()) {
        activation.store(NMB_CAP_UNAVAILABLE);
        Log(HookRejectionMessage(*rejection));
        reportCapabilities("hook_ownership_rejected");
        return;
    }
    if (!bound) {
        Log("shared detour binding failed\r\n");
        return;
    }
#ifdef NMB_FIXED_TABLES
    if (policies.wants(NMB_CAP_FIXED_DIFFICULTY) &&
        !nmb::difficulty::claim(base,steam,hooks,nullptr,choices::owned())) {
        reportCapabilities("difficulty_ownership_rejected");
        return;
    }
    if (policies.wants(NMB_CAP_FIXED_BATTLE) && !nmb::battle::claim(base,steam,hooks,nullptr,bool(regional))) {
        reportCapabilities("battle_ownership_rejected");
        return;
    }
    if (policies.wants(NMB_CAP_FIXED_QUESTS) &&
        !nmb::quests::claim(base,steam,hooks,nullptr,bool(regional),policies.wants(NMB_CAP_FIXED_BATTLE))) {
        reportCapabilities("quests_ownership_rejected");
        return;
    }
    if (policies.wants(NMB_CAP_FIXED_POPUPS) && !nmb::popups::claim(base,steam,hooks,nullptr,associated)) {
        reportCapabilities("popup_ownership_rejected");
        return;
    }
#endif
    const auto startupRequested=[&] {
#ifdef NMB_FIXED_TABLES
        if (policies.wants(NMB_CAP_FIXED_POPUPS)) return true;
#endif
        return policies.wants(UniqueCapability);
    };
    if (hooks.hooks().empty() && !startupRequested()) {
        reportCapabilities("no_physical_hook_requested");
        return;
    }

    // A group may span several sites. Recompute demand after each rejection
    // and again before queueing previously prepared hooks.
    policies.prune();
    const auto needed=[&](const nmb::HookSpec& spec) {
#ifdef NMB_ORE_TRACE
        (void)spec;
        return true;
#else
#ifdef NMB_ENUM_SOCKETS
#ifdef NMB_ENUM_SESSIONS
#ifdef NMB_ENUM_TREES
        if (sessionsAvailable && treeGroup.owns(spec.target)) return socketDemand();
#endif
        if (sessionsAvailable && sessionGroup.owns(spec.target)) return socketDemand();
#endif
        if (socketCatalog && nmb::enum_sources::cache_group::owns(spec.target)) return socketDemand();
#endif
        if (!std::strncmp(spec.id,"shared.",7)) return sharedHost.detours.needed(spec.target);
        if (spec.target==loader) return policies.wants(NMB_CAP_LOADER_PASS);
        if (spec.target==attack) return policies.wants(NMB_CAP_ATTACK_NOTIFICATION);
        for (const auto& p:providers) if (policies.wants(p.id))
            for (const auto& h:p.hooks(p.id)) if (h.target==spec.target) return true;
        return false;
#endif
    };
    const auto imageBase = reinterpret_cast<uintptr_t>(base);
    const auto rejectLocal=[&](const nmb::HookSpec& spec,const char* why) {
#ifdef NMB_ENUM_SOCKETS
#ifdef NMB_ENUM_SESSIONS
#ifdef NMB_ENUM_TREES
        if (sessionsAvailable && treeGroup.owns(spec.target)) return false;
#endif
        if (sessionsAvailable && sessionGroup.owns(spec.target)) return false;
#endif
        if (socketCatalog && nmb::enum_sources::cache_group::owns(spec.target)) return false;
#endif
#ifdef NMB_FIXED_TABLES
        // Once the tree readers are staged, losing one of their world
        // hooks would leave a partially installed category.
        if (sessionsAvailable)
            for (const auto& entry:nmb::enum_archive::live::hooks(nullptr))
                if (entry.target==spec.target) return false;
#endif
        bool local=sharedHost.detours.reject_site(spec.target,why);
#ifndef NMB_ORE_TRACE
        if (!local) {
            const auto unavailable=[&](size_t i) {
                capabilities[i].state=NMB_CAP_UNAVAILABLE;
                LogCapabilityStatus(capabilities[i].id,"unavailable",why);
                local=true;
            };
            if (spec.target==loader) unavailable(observerStart);
            if (spec.target==attack) unavailable(observerStart+1);
            for (size_t i=0;i<std::size(providers);++i) if (policies.wants(providers[i].id))
                for (const auto& h:providers[i].hooks(providers[i].id))
                    if (h.target==spec.target) { unavailable(i); break; }
        }
#endif
        if (local) {
            policies.reject_unavailable();
            Log(std::format("hook={} rejected locally: {}\r\n",spec.id,why));
        }
        return local;
    };
    std::vector<nmb::HookPatch> patches;
    patches.reserve(hooks.hooks().size());
    const char* phase = "backend_initialization_failed";
    auto status = MH_Initialize();
    if (status == MH_OK && !hooks.create_all([&](const nmb::HookSpec& spec) {
        if (!needed(spec)) return true;
        phase = "backend_hook_creation_failed";
        status = MH_CreateHook(spec.target, spec.detour, spec.original);
        if ((status==MH_ERROR_UNSUPPORTED_FUNCTION || status==MH_ERROR_NOT_EXECUTABLE)
            && rejectLocal(spec,MH_StatusToString(status))) {
            status=MH_OK;
            return true;
        }
        if (status != MH_OK) return false;

        phase = "backend_patch_metadata_rejected";
        nmb::HookPatch patch{spec};
        if (!NmbMinHookGetPatch(spec.target, &patch.address, patch.expected.data(), patch.expected.size(), &patch.size))
            return false;
        const auto guard = *nmb::guarded_range(spec);
        const auto start = reinterpret_cast<uintptr_t>(patch.address);
        if (guard.begin < imageBase || start < guard.begin || start >= guard.end
            || !patch.size || patch.size > guard.end - start)
            return rejectLocal(spec,"patch outside reserved range");
#ifdef NMB_ORE_TRACE
        if (patch.address != spec.target || patch.size != 5 || !nmb::trace::trampoline(spec)) return false;
#endif
        if ((!std::strncmp(spec.id,"slot.",5) || !std::strncmp(spec.id,"enum.archive.",13)) && !CheckOreTrampoline(spec,patch)) return false;
        patches.push_back(patch);
        return true;
    })) {
        if (status == MH_OK) status = MH_UNKNOWN;
    }
#ifdef NMB_ENUM_SOCKETS
#ifdef NMB_FIXED_TABLES
    if (status==MH_OK && !fixedDemandMatches()) {
        phase="fixed_enum_dependency_withdrawn";
        status=MH_UNKNOWN;
    }
#endif
    if (status==MH_OK && socketCatalog && socketDemand() && !nmb::enum_sources::cache_group::prepared(hooks)) {
        phase="enum_socket_hooks_incomplete";
        status=MH_UNKNOWN;
    }
#endif
    if (status == MH_OK) {
        phase = "backend_hook_queue_failed";
        std::erase_if(patches,[&](const auto& p){return !needed(p.spec);});
        if (patches.empty() && !startupRequested()) {
            reportCapabilities("no_remaining_hook");
            return;
        }
        if (policies.wants(NMB_CAP_SESSION_DATA) || policies.wants(NMB_CAP_DLC_SLOT_ORE_PERSISTENCE))
            nmb::session_data::enable();
        for (const auto& patch : patches) {
            status = MH_QueueEnableHook(patch.spec.target);
            if (status != MH_OK) break;
        }
    }
#ifdef NMB_ORE_TRACE
    if (status == MH_OK && !nmb::trace::verified(traceImage,steam)) {
        phase = "ore_trace_preflight_changed";
        status = MH_UNKNOWN;
    }
#endif
#ifdef NMB_ENUM_SESSIONS
#ifdef NMB_ENUM_TREES
    if (status==MH_OK && sessionsAvailable && socketDemand() && !treeGroup.verify(hooks,false)) {
        phase="enum_tree_reader_verification_failed";
        status=MH_UNKNOWN;
    }
#endif
    if (status==MH_OK && sessionsAvailable && socketDemand() && !sessionGroup.verify(hooks,false)) {
        phase="enum_session_trial_trampolines_failed";
        status=MH_UNKNOWN;
    }
#endif
#ifdef NMB_ENUM_ALLOCATIONS
    if (status==MH_OK && socketDemand() && nmb::enum_sources::cache_group::allocations) {
        phase="enum_allocation_reward_adjustment_failed";
        status=nmb::enum_sources::cache_group::allocations->adjust(hooks);
    }
#endif
    if (status == MH_OK) {
        phase = "backend_activation_failed";
        if (policies.wants(SocketCapability) && !nmb::enum_sources::prepare(nullptr,steam,base)) {
            phase = "enum_loader_target_changed";
            status = MH_UNKNOWN;
        } else if (policies.wants(TreeCapability) && !nmb::enum_archive::live::verified(base,steam)) {
            phase = "enum_archive_target_changed";
            status = MH_UNKNOWN;
        } else if (!sharedHost.detours.verify()) {
            phase = "shared_target_changed";
            status = MH_UNKNOWN;
        } else status = MH_ApplyQueued();
    }
    if (status == MH_OK && CheckHookIntegrity(patches, imageBase)) {
        phase = "published_patch_mismatch";
        status = MH_UNKNOWN;
    }
#ifdef NMB_ENUM_SESSIONS
#ifdef NMB_ENUM_TREES
    if (status==MH_OK && sessionsAvailable && socketDemand() && !treeGroup.verify(hooks,true)) {
        phase="enum_tree_reader_verification_failed";
        status=MH_UNKNOWN;
    }
#endif
    if (status==MH_OK && sessionsAvailable && socketDemand() && !sessionGroup.verify(hooks,true)) {
        phase="enum_session_trial_activation_failed";
        status=MH_UNKNOWN;
    }
#endif
    if (status==MH_OK && policies.wants(UniqueCapability)) {
        auto& plan=nmb::enum_sources::installed.emplace(base,nmb::unique_types::layout(steam));
        phase="unique_type_startup_failed";
        const bool built=FixedTables ? plan.buildFixed(NMB_FIXED_UNIQUE_COUNT) : plan.buildBase();
        status=built ? NmbStartupEdit(plan.apply,&plan) : MH_ERROR_MEMORY_ALLOC;
        if (status==MH_OK && plan.matches()) {
            nmb::module_parent::typeCount.store(plan.count,std::memory_order_release);
            Log(std::format("UniqueType installed before ToolOne registry publication; 14 sites verified; {} entries ready\r\n",plan.count));
        } else if (!plan.written && plan.restored && status!=MH_UNKNOWN) {
            for (auto& cap:capabilities)
                if (!strcmp(cap.id,UniqueCapability)) cap.state=NMB_CAP_UNAVAILABLE;
            policies.reject_unavailable();
            Log("UniqueType unavailable; startup edit rejected\r\n");
            status=MH_OK;
        } else status=MH_UNKNOWN;
    }
#if defined(NMB_FIXED_REGION_TRIAL) && defined(NMB_ENUM_REGION_TRIAL) && defined(NMB_FIXED_TABLES)
    if (status==MH_OK && !fixedDemandMatches()) {
        phase="fixed_region_dependency_withdrawn";
        status=MH_UNKNOWN;
    }
#endif
#ifdef NMB_ENUM_SOCKETS
    if (status==MH_OK && socketDemand() && nmb::enum_sources::cache_group::walks) {
        phase="enum_reward_walk_activation_failed";
        status=nmb::enum_sources::cache_group::installWalks(hooks);
    }
#ifdef NMB_ENUM_TREES
    if (status==MH_OK && sessionsAvailable && socketDemand()) {
        phase="enum_tree_cell_activation_failed";
        status=treeGroup.install(hooks);
    }
#endif
#ifdef NMB_ENUM_ALLOCATIONS
    if (status==MH_OK && socketDemand() && nmb::enum_sources::cache_group::allocations) {
        phase="enum_allocation_display_failed";
        status=nmb::enum_sources::cache_group::allocations->install(hooks);
    }
#endif
    if (status==MH_OK && socketDemand() && (!socketCatalog || !nmb::enum_sources::cache_group::publish(hooks))) {
        phase="enum_socket_publication_failed";
        status=MH_UNKNOWN;
    }
#ifdef NMB_FIXED_TABLES
    if (status==MH_OK && socketDemand()) {
        namespace src=nmb::enum_sources;
        src::logLine=ModuleLog;
        src::catalog.store(socketCatalog);
        if (!src::publishFixed(src::pass.claimRestore(),socketCatalog,0)) {
            phase="fixed_enum_publication_failed";
            status=MH_UNKNOWN;
        }
    }
#endif
#endif
#ifdef NMB_FIXED_TABLES
    if (status==MH_OK && policies.wants(NMB_CAP_FIXED_DIFFICULTY)) {
        phase="fixed_difficulty_startup_failed";
        nmb::difficulty::Entries entries;
        nmb::difficulty::Plan plan(base,steam,entries);
        status=entries.bind(base,steam,choices::owned()) && plan.build()
            ? NmbStartupEdit(plan.apply,&plan) : MH_ERROR_MEMORY_ALLOC;
        if (status==MH_OK && nmb::difficulty::owner::activate(base,steam,plan)) {
            Log("DifficultyCategory installed before registry publication; 99 entries ready\r\n");
        } else if (!plan.written_ && plan.restored_ && status!=MH_UNKNOWN) {
            unavailableEnum(NMB_CAP_FIXED_DIFFICULTY);
            Log("DifficultyCategory unavailable; startup edit rejected\r\n");
            status=fixedDemandMatches()?MH_OK:MH_UNKNOWN;
        } else status=MH_UNKNOWN;
    }
    if (status==MH_OK && policies.wants(NMB_CAP_FIXED_BATTLE)) {
        phase="fixed_battle_startup_failed";
        nmb::battle::Plan plan(base,steam,patches);
        status=plan.build()?NmbStartupEdit(plan.apply,&plan):MH_ERROR_MEMORY_ALLOC;
        if (status==MH_OK && plan.matches()) {
            Log("AttackType and AttackableType installed before registry publication; 128 and 32 entries ready\r\n");
        } else if (!plan.written_ && plan.restored_ && status!=MH_UNKNOWN) {
            unavailableEnum(NMB_CAP_FIXED_BATTLE);
            Log("AttackType and AttackableType unavailable; startup edit rejected\r\n");
            status=fixedDemandMatches()?MH_OK:MH_UNKNOWN;
        } else status=MH_UNKNOWN;
    }
    if (status==MH_OK && policies.wants(NMB_CAP_FIXED_QUESTS)) {
        phase="fixed_quests_startup_failed";
#if defined(NMB_FIXED_REGION_TRIAL) && defined(NMB_ENUM_REGION_TRIAL)
        if (regionsActive) {
            namespace tracker=nmb::quests::settings;
            namespace world=nmb::enum_archive::live;
            namespace player=nmb::region::property_hooks::selection;
            tracker::load=[](uint8_t* bits) noexcept {
                const auto view=world::currentArchive();
                if (!bits || !player::soloMenuWorld(view)) return false;
                const auto peer=player::menuPeer();
                return peer && world::trackerState(view,*peer,bits);
            };
            tracker::save=[](unsigned slot,bool minimized) noexcept {
                const auto view=world::currentArchive();
                if (!player::soloMenuWorld(view)) return false;
                const auto peer=player::menuPeer();
                const bool saved=peer && world::trackerState(view,*peer,nullptr,slot,minimized);
                if (!saved) world::log("quest tracker change not stored, keeping previous record");
                return saved;
            };
        } else Log("Quest tracker persistence unavailable without fixed Region menus\r\n");
#endif
        nmb::quests::Plan plan(base,steam,patches);
        status=plan.build()?NmbStartupEdit(plan.apply,&plan):MH_ERROR_MEMORY_ALLOC;
        if (status==MH_OK && plan.matches()) {
            Log("QuestCategory, QuestTrackerCategory and QuestBookCategory installed before registry publication; 127, 127 and 126 entries ready\r\n");
        } else if (!plan.written_ && plan.restored_ && status!=MH_UNKNOWN) {
            unavailableEnum(NMB_CAP_FIXED_QUESTS);
            Log("QuestCategory, QuestTrackerCategory and QuestBookCategory unavailable; startup edit rejected\r\n");
            status=fixedDemandMatches()?MH_OK:MH_UNKNOWN;
        } else status=MH_UNKNOWN;
    }
    if (status==MH_OK && policies.wants(NMB_CAP_FIXED_POPUPS)) {
        phase="fixed_popup_startup_failed";
        nmb::popups::Plan popup{base,steam};
        status=popup.build()?NmbStartupEdit(popup.apply,&popup):MH_ERROR_MEMORY_ALLOC;
        if (status==MH_OK && popup.matches()) {
            Log("GenericPopup installed before registry publication; 61 sites verified; 127 entries ready\r\n");
        } else if (!popup.written_ && popup.restored_ && status!=MH_UNKNOWN) {
            unavailableEnum(NMB_CAP_FIXED_POPUPS);
            Log("GenericPopup unavailable; startup edit rejected\r\n");
            status=fixedDemandMatches()?MH_OK:MH_UNKNOWN;
        } else status=MH_UNKNOWN;
    }
#endif
    if (status != MH_OK) {
        activation.store(NMB_CAP_UNAVAILABLE, std::memory_order_release);
        Log(std::format("hook setup failed: {} ({})\r\n", phase, MH_StatusToString(status)));
        reportCapabilities(phase);
        Log("activation incomplete; policy delivery disabled; reachable code retained; restart required\r\n");
        return;
    }
    for (const auto& patch : patches) {
        const auto guard = *nmb::guarded_range(patch.spec);
        const auto start = reinterpret_cast<uintptr_t>(patch.address) - imageBase;
        Log(std::format("installed hook={} owner=NativeModBase image=main-executable target_rva={:#x} "
            "guard_rva=[{:#x},{:#x}) write_rva=[{:#x},{:#x}) expected={}\r\n", patch.spec.id,
            reinterpret_cast<uintptr_t>(patch.spec.target) - imageBase, guard.begin - imageBase, guard.end - imageBase,
            start, start + patch.size, PatchHex(std::span(patch.expected).first(patch.size))));
    }
    installedPatches = std::move(patches);
    patchImageBase = imageBase;
    nmb::SetIdleSearchDelivery(policies.wants(NMB_CAP_IDLE_SEARCH),policies.wants(NMB_CAP_IDLE_WATER_SEARCH),
        policies.wants(NMB_CAP_IDLE_INLAND_SEARCH),policies.wants(NMB_CAP_IDLE_WINNER));
    policies.publish();
    sharedHost.publish(true);
    sharedHost.detours.publish();
    if (policies.wants(NMB_CAP_MATCH)) {
        nmb::match::report = Log;
        nmb::match::groups = policies.groups();
        for (const auto& line : nmb::match::lines()) Log("match: " + line + "\r\n");
        nmb::match::enabled.store(true, std::memory_order_release);
    }
    activation.store(NMB_CAP_ACTIVE, std::memory_order_release);
    if (policies.wants(NMB_CAP_PLACE) && policies.wants(SocketCapability))
        nmb::place::services.extraPlanter=nmb::enum_sources::extraPlanter;
#ifdef NMB_FIXED_TABLES
    if (difficultyGroup && difficultyGroup->active() && policies.wants(NMB_CAP_FIXED_DIFFICULTY)) {
        choices::receiver=difficultyGroup;
        nmb::enum_archive::live::stageChoices=choices::stage;
    }
#endif
    nmb::deliveryEnabled.store(true, std::memory_order_release);
#ifdef NMB_FIXED_TABLES
    if (socketDemand()) {
#if defined(NMB_FIXED_REGION_TRIAL) && defined(NMB_ENUM_REGION_TRIAL)
        if (regionsActive) nmb::enum_archive::live::stageMenus=nmb::region::property_hooks::selection::restoreMenus;
#endif
        if (regionsActive || choices::receiver) nmb::enum_sources::dispatch=[](const char* id,const void* payload,uint32_t size) noexcept -> uint64_t {
            if (!id || ActivationState()!=NMB_CAP_ACTIVE) return 0;
            if (strcmp(id,NMB_CAP_FIXED_REGION_MENUS) &&
                (strcmp(id,NMB_CAP_FIXED_DIFFICULTY) || !choices::receiver || !choices::receiver->active())) return 0;
            nmb::EventScope scope(id);
            if (!scope) return 0;
            bool clean=false;
            const auto sequence=++nextSequence;
            policies.dispatch({sizeof(NmbEvent),size,id,sequence,payload},&clean);
            return clean ? sequence : 0;
        };
        nmb::enum_sources::enabled.store(true,std::memory_order_release);
#ifdef NMB_ENUM_FESTIVAL_TRIAL
        if (nmb::festivals::staged)
            nmb::festivals::FestivalPublished.store(1,std::memory_order_release);
#endif
        Log("fixed enum tables ready before ToolOne\r\n");
    }
#else
    if (auto pair=policies.exclusive_pair(NMB_CAP_ENUM_ARCHIVE,NMB_CAP_ENUM_SOURCES);
        pair && pair->active() && policies.wants(NMB_CAP_UNIQUE_TYPES) && policies.wants(NMB_CAP_MODULE_PARENT)
        && !policies.wants(NMB_CAP_SAVE_DATA)) {
        nmb::enum_archive::live::owner=&pair->owner;
        nmb::enum_sources::logLine=ModuleLog;
        nmb::enum_sources::dispatch=[](const char* id,const void* payload,uint32_t size) noexcept -> uint64_t {
            nmb::EventScope scope(id);
            if (!scope || ActivationState()!=NMB_CAP_ACTIVE) return 0;
            bool clean=false;
            const auto sequence=++nextSequence;
            policies.dispatch({sizeof(NmbEvent),size,id,sequence,payload},&clean);
            return clean ? sequence : 0;
        };
#ifdef NMB_ENUM_SOCKETS
        if (socketCatalog) {
            nmb::enum_sources::catalog.store(std::move(socketCatalog));
            Log(nmb::enum_sources::cache_group::allocations
                ? "enum sockets ready for loader selection, ItemAllocation capacity 64\r\n"
                : "enum sockets ready for loader selection, allocation search unchanged\r\n");
        }
#endif
        nmb::enum_sources::enabled.store(true,std::memory_order_release);
    }
#endif
    if (policies.wants(nmb::mods::ListCap) || policies.wants(NMB_CAP_ACTIVE_MODS)) nmb::enum_sources::observer.store(nmb::mods::observe);
#ifdef NMB_ORE_TRACE
    nmb::trace::Probe{}.emit("active",{installedPatches.size()});
#endif
    for (uint32_t i=0;i<sharedHost.count();++i) {
        NmbHookStatus row{};
        row.size=sizeof row;
        if (!sharedHost.at(i,&row) || !nmb::exposed(row.pointers)) continue;
        Log(std::format("pointer access owner={} group={} id={} rva={:#x} state={} observe={:#x} read={:#x} "
            "write={:#x} replace={:#x} potential_writer_overlap={:#x}\r\n",
            row.owner,row.group,row.id,row.rva,row.state,row.pointers.observe,row.pointers.read,
            row.pointers.write,row.pointers.replace,row.overlapping_writers));
    }
    reportCapabilities(nullptr);
    Log(std::format("groups={} registrations={} shared_faults={}\r\n",
        policies.groups().size(),sharedHost.count(),sharedHost.detours.faults()));
    Log("requested physical hooks enabled="+std::to_string(installedPatches.size())+"\r\n");
}
} // namespace

extern "C" __declspec(dllexport) uint32_t __cdecl NativeModBaseCheckHooksV1() noexcept {
    const DWORD lastError = GetLastError();
    uint32_t result = UINT32_MAX;
    if (ActivationState() == NMB_CAP_ACTIVE && !installedPatches.empty()) {
        try {
            result = CheckHookIntegrity(installedPatches, patchImageBase);
        } catch (...) {
            Log("hook integrity check could not complete\r\n");
        }
    }
    SetLastError(lastError);
    return result;
}

extern "C" void Observe(uint32_t hook, uint32_t guid) noexcept {
    if (hook!=ANNO_HOOK_MOD_LOADER_PASS && hook!=ANNO_HOOK_ATTACK_NOTIFICATION) return;
    DispatchPolicy(hook==ANNO_HOOK_MOD_LOADER_PASS ? NMB_CAP_LOADER_PASS : NMB_CAP_ATTACK_NOTIFICATION,
                   &guid,sizeof guid);
}

extern "C" __declspec(dllexport) void InitializeASI() noexcept {
    // The in-game mod browser runs Chromium helper processes from this same
    // executable. They contain no game, so nothing belongs in there.
    if (wcsstr(GetCommandLineW(),L" --type=")) return;
    static std::atomic_flag initialized{};
    if (!initialized.test_and_set()) {
        try {
            Initialize();
        } catch (...) {
            Log("host initialization threw\r\n");
        }
    }
}
