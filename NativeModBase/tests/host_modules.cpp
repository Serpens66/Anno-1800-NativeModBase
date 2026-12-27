/* Actual production loader/registry integration, without InitializeASI,
   executable patching or game code. Independent fixture DLLs execute only module registration and value-only callbacks. No particular consumer project is required. */
#include "../save_data_provider.h"
#include "../host.cpp"
#include <stdexcept>
#include <cwchar>

namespace {
int testChecks=0, testFailures=0;
uint64_t beforeMutation{}, afterMutation{};
uint32_t observedGuid{};
uint32_t __cdecl MutateLegacySnapshot(const NmbEvent* event,void*) {
    beforeMutation=event->sequence;
    *const_cast<uint32_t*>(static_cast<const uint32_t*>(event->payload))=0;
    return NMB_VOTE_DENY;
}
uint32_t __cdecl InspectLegacySnapshot(const NmbEvent* event,void*) {
    afterMutation=event->sequence;
    observedGuid=*static_cast<const uint32_t*>(event->payload);
    return NMB_VOTE_NONE;
}
void TestCheck(bool ok,const char* text) {
    ++testChecks;
    std::printf("%s %s\n",ok?"PASS":"FAIL",text);
    if (!ok) ++testFailures;
}
std::filesystem::path TestDirectory() {
    wchar_t file[32768];
    const auto length=GetModuleFileNameW(nullptr,file,static_cast<DWORD>(std::size(file)));
    if (!length || length>=std::size(file)) throw std::runtime_error("test executable path unavailable");
    auto root=std::filesystem::path(file).parent_path() /
        (L"module-fixtures-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
    if (!std::filesystem::create_directory(root)) throw std::runtime_error("fresh test directory unavailable");
    return root;
}
struct FixtureFile { const wchar_t* source; const wchar_t* staged; bool accepted; };
constexpr FixtureFile fixtures[]{
    {L"allow.dll",L"010-allow.dll",true},
    {L"deny.dll",L"020-deny.dll",true},
    {L"partial.dll",L"060-partial.dll",false},
    {L"retry.dll",L"070-retry.asi",true},
    {L"duplicate_id.dll",L"080-duplicate-id.dll",false},
    {L"duplicate_registration.dll",L"090-duplicate-registration.dll",false},
    {L"wrong_abi.dll",L"100-wrong-abi.dll",false},
    {L"missing_export.dll",L"110-missing-export.dll",false},
    {L"throw_init.dll",L"120-throw-init.dll",false},
    {L"invalid_vote.dll",L"130-invalid-vote.dll",true},
    {L"throw_policy.dll",L"140-throw-policy.dll",true},
    {L"legacy_collision.dll",L"150-legacy-collision.dll",false},
};
HMODULE FixtureHandle(const std::filesystem::path& path) { return GetModuleHandleW(path.c_str()); }
template<class Result>
Result Probe(const std::filesystem::path& path,const char* name) {
    const auto module=FixtureHandle(path);
    const auto proc=module?GetProcAddress(module,name):nullptr;
    if (!proc) throw std::runtime_error("accepted fixture probe unavailable");
    return reinterpret_cast<Result (__cdecl*)()>(proc)();
}
void CheckGroupDiagnostics(bool success) {
    std::vector<NmbCapability> caps{
        {sizeof(NmbCapability),NMB_CAP_PREPARED,"shared",1,NMB_VOTE_DENY,0,0,"fixture"},
        {sizeof(NmbCapability),NMB_CAP_PREPARED,"later",1,NMB_VOTE_DENY,0,0,"fixture"}};
    nmb::Policies p(caps);
    nmb::SharedHost host(p,true);
    TestCheck(p.begin("owner"), "begin diagnostics module");
    const auto rejected=host.begin("lost");
    TestCheck(rejected && p.subscribe("shared",InspectLegacySnapshot,nullptr) &&
        p.subscribe("later",InspectLegacySnapshot,nullptr) && p.submit_group(),
        "group initially registered on both capabilities");
    const auto valid=host.begin("kept");
    TestCheck(valid && p.subscribe("shared",InspectLegacySnapshot,nullptr) && p.submit_group() &&
        p.finish(true), "independent subscription accepted");
    caps.back().state=NMB_CAP_UNAVAILABLE;
    p.reject_unavailable();
    host.describe();
    host.describe();
    if (success) p.publish();
    host.publish(success);
    if (success) {
        TestCheck(host.count()==0 && host.status(valid)==NMB_GROUP_PENDING && !host.toggle(valid,false),
            "status and diagnostics await global delivery gate");
        nmb::deliveryEnabled.store(true);
    }
    TestCheck(host.count()==3 && host.status(rejected)==NMB_GROUP_REJECTED &&
        host.status(valid)==uint32_t(success ? NMB_GROUP_ACTIVE : NMB_GROUP_REJECTED),
        "rejected bindings remain visible, including on global failure");
    unsigned lostShared=0,lostLater=0,kept=0;
    for (uint32_t i=0;i<host.count();++i) {
        NmbHookStatus row{};
        row.size=sizeof(row);
        if (!host.at(i,&row)) continue;
        const bool shared=!std::strcmp(row.id,"shared");
        if (row.installed!=uint32_t(success && shared)) continue;
        if (!std::strcmp(row.group,"lost") && *row.reason) {
            if (shared) ++lostShared;
            if (!std::strcmp(row.id,"later")) ++lostLater;
        }
        if (!std::strcmp(row.group,"kept") && shared) ++kept;
    }
    TestCheck(lostShared==1 && lostLater==1 && kept==1, "one row per binding with independent installation status");
    nmb::deliveryEnabled.store(false);
}
void PrepareFixtureCaps() {
    capabilities.clear();
    for (const char* id:{NMB_CAP_TARGET_ELIGIBILITY,NMB_CAP_OBJECT_STRENGTH,NMB_CAP_DANGER_ACTIVATION,NMB_CAP_CHAIN_REPLACEMENT,
            NMB_CAP_FIRE_TARGET,NMB_CAP_AREA_ONLY_FIRE,NMB_CAP_ORDERED_TARGET,NMB_CAP_MOVING_NOTIFICATION_TARGET}) {
        capabilities.push_back({sizeof(NmbCapability),NMB_CAP_PREPARED,id,1,NMB_VOTE_DENY,NMB_EVIDENCE_OFFLINE,0,
            "synthetic scalar integration fixture; no native hooks"});
    }
    capabilities.push_back({sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_DLC_SLOT_ORE_PERSISTENCE,
        NMB_DLC_SLOT_ORE_PERSISTENCE_VERSION,NMB_VOTE_NONE,NMB_EVIDENCE_OFFLINE,0,"fixture operation"});
    capabilities.push_back({sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_SESSION_DATA,
        NMB_SESSION_DATA_VERSION,NMB_VOTE_NONE,NMB_EVIDENCE_OFFLINE,0,"fixture store"});
    capabilities.push_back({sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_PLACE,
        NMB_PLACE_VERSION,NMB_VOTE_NONE,NMB_EVIDENCE_OFFLINE,0,"fixture queries"});
    hostInfo.profile_id="offline-fixture";
    hostInfo.executable_sha256="not-a-game-process";
    hostInfo.executable_version="test";
    for(auto id:{NMB_CAP_LOADER_PASS,NMB_CAP_ATTACK_NOTIFICATION})
        capabilities.push_back({sizeof(NmbCapability),NMB_CAP_PREPARED,id,1,NMB_VOTE_NONE,
            NMB_EVIDENCE_OFFLINE,0,"fixture observer"});
    activation.store(NMB_CAP_PREPARED,std::memory_order_release);
}
} // namespace
int wmain(int argc,wchar_t** argv) {
    if (argc!=2) { std::fprintf(stderr,"usage: host_modules <fixture DLL directory>\n"); return 2; }
    try {
        // Test a rejected registration before loading the independent fixtures.
        for (auto id : {NMB_CAP_MODULE_PARENT,NMB_CAP_UNIQUE_TYPES,NMB_CAP_ENUM_SOURCES,NMB_CAP_ENUM_ARCHIVE})
            capabilities.push_back({sizeof(NmbCapability),NMB_CAP_PREPARED,id,1,NMB_VOTE_NONE,0,0,"fixture"});
        moduleRegistration=true;
        TestCheck(policies.begin("enum-check") && policies.begin_group("missing") &&
            !SubscribePolicy(NMB_CAP_ENUM_SOURCES,InspectLegacySnapshot,nullptr) &&
            !policies.submit_group(), "enum callback requires both dependencies");
        TestCheck(policies.begin_group("parent") && SubscribePolicy(NMB_CAP_MODULE_PARENT,InspectLegacySnapshot,nullptr)
            && policies.submit_group() && policies.begin_group("split") &&
            SubscribePolicy(NMB_CAP_UNIQUE_TYPES,InspectLegacySnapshot,nullptr) &&
            !SubscribePolicy(NMB_CAP_ENUM_SOURCES,InspectLegacySnapshot,nullptr) &&
            !policies.submit_group(), "parent in another group cannot satisfy enum source request");
        TestCheck(policies.begin_group("archive-alone") &&
            !SubscribePolicy(NMB_CAP_ENUM_ARCHIVE,InspectLegacySnapshot,nullptr) &&
            !policies.submit_group(), "enum archive requires the same source group");
        TestCheck(policies.begin_group("full") && SubscribePolicy(NMB_CAP_MODULE_PARENT,InspectLegacySnapshot,nullptr)
            && SubscribePolicy(NMB_CAP_UNIQUE_TYPES,InspectLegacySnapshot,nullptr)
            && SubscribePolicy(NMB_CAP_ENUM_SOURCES,InspectLegacySnapshot,nullptr)
            && SubscribePolicy(NMB_CAP_ENUM_ARCHIVE,InspectLegacySnapshot,nullptr) &&
            policies.submit_group() && !policies.finish(false) && !policies.size(),
            "complete enum group accepted and module rollback removes all subscriptions");
        capabilities.clear();
        for (auto id : {NMB_CAP_MODULE_PARENT,NMB_CAP_FIXED_UNIQUE_TYPES,NMB_CAP_FIXED_SOCKETS,
                        NMB_CAP_FIXED_TREES,NMB_CAP_FIXED_ITEMS})
            capabilities.push_back({sizeof(NmbCapability),NMB_CAP_PREPARED,id,1,NMB_VOTE_NONE,0,0,"fixture"});
        auto requestFixed=[](const char* id){return SubscribePolicy(id,NmbUniqueTypesNoVote,nullptr);};
        TestCheck(policies.begin("fixed-check") && policies.begin_group("no-parent") &&
            !requestFixed(NMB_CAP_FIXED_UNIQUE_TYPES) && !policies.submit_group(),
            "fixed families require a parent in their group");
        TestCheck(policies.begin_group("no-types") && requestFixed(NMB_CAP_MODULE_PARENT) &&
            !requestFixed(NMB_CAP_FIXED_SOCKETS) && !policies.submit_group(),
            "fixed sockets require the installed families");
        for (auto id : {NMB_CAP_FIXED_TREES,NMB_CAP_FIXED_ITEMS}) {
            TestCheck(policies.begin_group(id) && requestFixed(NMB_CAP_MODULE_PARENT) &&
                requestFixed(NMB_CAP_FIXED_UNIQUE_TYPES) && !requestFixed(id) && !policies.submit_group(),
                "optional tables require sockets in the same group");
        }
        TestCheck(policies.begin_group("full") && requestFixed(NMB_CAP_MODULE_PARENT) &&
            requestFixed(NMB_CAP_FIXED_UNIQUE_TYPES) && requestFixed(NMB_CAP_FIXED_SOCKETS) &&
            requestFixed(NMB_CAP_FIXED_TREES) && requestFixed(NMB_CAP_FIXED_ITEMS) && policies.submit_group() &&
            !policies.finish(false) && !policies.size(),"fixed enum group rolls back together");
        moduleRegistration=false;
        capabilities.clear();
        const auto sources=std::filesystem::absolute(argv[1]);
        const auto root=TestDirectory();
        const auto modules=root/L"modules";
        std::filesystem::create_directory(modules);
        for (const auto& fixture:fixtures)
            std::filesystem::copy_file(sources/fixture.source,modules/fixture.staged);
        const auto legacyDll=modules/L"001-observer.dll";
        std::filesystem::copy_file(sources/L"legacy_observer.dll",legacyDll);
        logFile=CreateFileW((root/L"host-fixture.log").c_str(),FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,
            nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if (logFile==INVALID_HANDLE_VALUE) throw std::runtime_error("cannot create integration log");
        unsigned char hookSpace[96]{};
        void* original = nullptr;
        nmb::HookRegistry hookPlan;
        const nmb::HookSpec existing{"fixture.first", hookSpace + 24, hookSpace + 64, &original};
        void* secondOriginal = nullptr;
        const nmb::HookSpec requested{"fixture.second", hookSpace + 32, hookSpace + 72, &secondOriginal};
        const bool rejected = hookPlan.require(existing) && !hookPlan.require(requested);
        const auto& rejection = hookPlan.rejection();
        const auto message = rejection ? HookRejectionMessage(*rejection) : std::string{};
        const auto firstRange = std::format("[{:#x}, {:#x})", reinterpret_cast<uintptr_t>(hookSpace + 19),
            reinterpret_cast<uintptr_t>(hookSpace + 40));
        const auto secondRange = std::format("[{:#x}, {:#x})", reinterpret_cast<uintptr_t>(hookSpace + 27),
            reinterpret_cast<uintptr_t>(hookSpace + 48));
        TestCheck(rejected && message.find("fixture.first") != std::string::npos && message.find("fixture.second") != std::string::npos
            && message.find(firstRange) != std::string::npos && message.find(secondRange) != std::string::npos,
            "host rejection message identifies both hooks and their guarded ranges");
        CheckGroupDiagnostics(false);
        CheckGroupDiagnostics(true);
        PrepareFixtureCaps();
        LoadModules(modules);
        TestCheck(FixtureHandle(legacyDll)!=nullptr,"observer registers through the module SDK");
        TestCheck(policies.wants(NMB_CAP_DLC_SLOT_ORE_PERSISTENCE),
            "two independent SDK consumers request the same host operation");
        TestCheck(policies.size()==11,"only complete accepted module transactions retain their subscriptions");
        TestCheck(!moduleRegistration,"registration scope cleared after rejected/throwing init");
        const auto entries=nmb::match::lines();
        const auto listed=[&](std::string_view prefix) {
            return std::ranges::count_if(entries,[&](const auto& e){return e.starts_with(prefix);});
        };
        TestCheck(listed("DLL: z.fixture.allow test (")==1 && listed("DLL: z.fixture.allow | Rule = on")==1
            && listed("DLL: z.fixture.allow | Data = ")==1 && listed("DLL: a.fixture.deny test (")==1
            && !listed("DLL: fixture.dupreg"),"accepted modules and their settings enter the multiplayer comparison");
        for (const auto& fixture:fixtures)
            TestCheck((FixtureHandle(modules/fixture.staged)!=nullptr)==fixture.accepted,
                fixture.accepted?"accepted module retained":"rejected module unloaded after provisional callbacks removed");
        TestCheck(policies.begin("fixture.dupreg") && !policies.finish(false),
            "rejected duplicate-registration module did not reserve its identity");
        TestCheck(policies.size()==11,"rejected registration retry leaves accepted registry unchanged");
        const auto allow=modules/L"010-allow.dll", deny=modules/L"020-deny.dll", retry=modules/L"070-retry.asi";
        NmbFireTarget fire{sizeof fire,1,1,0};
        TestCheck(DispatchPolicy(NMB_CAP_FIRE_TARGET,&fire,sizeof fire)==0
            && Probe<uint32_t>(allow,"FixtureCalls")==0,"no policy delivery before publication/activation");
        Observe(ANNO_HOOK_MOD_LOADER_PASS,0);
        TestCheck(Probe<uint32_t>(legacyDll,"FixtureCalls")==0,"legacy observers also remain inactive before activation");
        // The real loader must omit the optional tail when unavailable.
        const auto extra = root/L"save";
        std::filesystem::create_directory(extra);
        const auto client = extra/L"save_client.dll";
        std::filesystem::copy_file(sources/L"save_client.dll", client);
        LoadModules(extra);
        TestCheck(!FixtureHandle(client) && policies.size()==11, "no save API without provider");
        for (auto id : {NMB_CAP_SAVE_DATA, NMB_CAP_BEFORE_SAVE_JOBS})
            capabilities.push_back({sizeof(NmbCapability), NMB_CAP_PREPARED, id, 1, NMB_VOTE_NONE,
                NMB_EVIDENCE_OFFLINE, 0, "offline request provider"});
        LoadModules(extra);
        TestCheck(FixtureHandle(client) && policies.size() == 13, "typed save API and pre-job observer registered");
        TestCheck(policies.begin("fixture.mutator") && policies.subscribe(NMB_CAP_ATTACK_NOTIFICATION,MutateLegacySnapshot,nullptr)
            && policies.finish(true) && policies.begin("fixture.reader") && policies.subscribe(NMB_CAP_ATTACK_NOTIFICATION,InspectLegacySnapshot,nullptr)
            && policies.finish(true),"both read-only attack observers registered");
        sharedHost.describe();
        policies.publish();
        sharedHost.publish(true);
        activation.store(NMB_CAP_ACTIVE,std::memory_order_release);
        TestCheck(ActivationState()==NMB_CAP_PREPARED && !sharedHost.count(),"publication waits for delivery");
        nmb::deliveryEnabled.store(true);
        unsigned live=0,duplicate=0,throwing=0,missing=0;
        for (uint32_t i=0;i<sharedHost.count();++i) {
            NmbHookStatus row{};
            row.size=sizeof(row);
            if (!sharedHost.at(i,&row)) continue;
            if (row.state==NMB_GROUP_ACTIVE) ++live;
            if (row.state!=NMB_GROUP_REJECTED || !*row.reason || std::strcmp(row.group,"default")) continue;
            if (!std::strcmp(row.id,NMB_CAP_FIRE_TARGET) && row.installed) {
                if (!std::strcmp(row.owner,"fixture.dupreg")) ++duplicate;
                if (!std::strcmp(row.owner,"fixture.throwinit")) ++throwing;
            }
            if (!std::strcmp(row.id,"fixture.unavailable") && !row.installed) ++missing;
        }
        TestCheck(live==policies.size() && duplicate==1 && throwing==1 && missing==1,
            "implicit rejected bindings survive DLL unload without duplicate rows");
        nmb::save_data::Provider provider(policies, DispatchPolicy);
        const auto token = provider.accept_load();
        constexpr uint64_t tickets[]{11};
        TestCheck(provider.stage(token, nmb::save_data::FieldStatus::Missing, {}, tickets) &&
            provider.consumed(token, 11, true) && provider.commit(token), "committed world delivered to fixture DLL");
        auto request = provider.admit_save();
        const auto snapshot = provider.before_jobs(request);
        nmb::save_data::Records records;
        TestCheck(snapshot && nmb::save_data::Decode(snapshot->bytes, records) &&
            records == nmb::save_data::Records{{"fixture.data",{3,{77}}}},
            "host-assigned namespace and matching save snapshot reach the SDK DLL");
        const auto faults=policies.faults();
        SetLastError(0x123456);
        const auto vote=DispatchPolicy(NMB_CAP_FIRE_TARGET,&fire,sizeof fire);
        TestCheck(GetLastError()==0x123456,"production dispatcher restores caller last-error after DLL callbacks");
        TestCheck(vote==NMB_VOTE_DENY,"independent deny survives a later independent allow");
        TestCheck(Probe<uint32_t>(allow,"FixtureCalls")==1 && Probe<uint32_t>(deny,"FixtureCalls")==1
            && Probe<uint32_t>(retry,"FixtureCalls")==1,"all accepted subscribers execute once despite early denial");
        TestCheck(Probe<uint32_t>(allow,"FixtureSawLos")==1 && Probe<uint32_t>(deny,"FixtureSawLos")==1
            && Probe<uint32_t>(retry,"FixtureSawLos")==1 && fire.native_has_los==1,
            "independent DLLs receive unchanged original fact snapshots");
        const auto sequence=Probe<uint64_t>(allow,"FixtureSequence");
        TestCheck(sequence && Probe<uint64_t>(deny,"FixtureSequence")==sequence
            && Probe<uint64_t>(retry,"FixtureSequence")==sequence,"all modules share one event sequence");
        TestCheck(policies.faults()==faults+2,"actual throwing/invalid-vote DLL callbacks isolated and counted");
        Observe(ANNO_HOOK_MOD_LOADER_PASS,0);
        TestCheck(Probe<uint32_t>(legacyDll,"FixtureCalls")==1,"legacy observer delivers once when active");
        Observe(ANNO_HOOK_ATTACK_NOTIFICATION, 42);
        TestCheck(beforeMutation && afterMutation == beforeMutation && observedGuid == 42,
            "legacy observers get independent snapshots of the same original event");
        TestCheck(NativeModBaseCheckHooksV1() == UINT32_MAX, "integrity query has no published fixture spans");
        unsigned char patchBytes[]{0xe9, 0x01, 0x02, 0x03, 0x04};
        installedPatches.push_back({existing, patchBytes, {0xe9, 0x01, 0x02, 0x03, 0x04}, sizeof(patchBytes)});
        patchImageBase = reinterpret_cast<uintptr_t>(patchBytes);
        SetLastError(0x123456);
        TestCheck(NativeModBaseCheckHooksV1() == 0 && GetLastError() == 0x123456,
            "explicit integrity query matches published bytes and preserves caller state");
        patchBytes[3] = 0xfe;
        TestCheck(NativeModBaseCheckHooksV1() == 1 && patchBytes[3] == 0xfe,
            "explicit integrity query reports foreign bytes without restoring them");
        activation.store(NMB_CAP_UNAVAILABLE,std::memory_order_release);
        TestCheck(NativeModBaseCheckHooksV1() == UINT32_MAX, "inactive host cannot report a successful integrity check");
        TestCheck(DispatchPolicy(NMB_CAP_FIRE_TARGET,&fire,sizeof fire)==0
            && Probe<uint32_t>(allow,"FixtureCalls")==1,"failed activation gate prevents future policy calls");
        Observe(ANNO_HOOK_MOD_LOADER_PASS,0);
        TestCheck(Probe<uint32_t>(legacyDll,"FixtureCalls")==1,"failed activation gate also prevents legacy observer calls");
        CloseHandle(logFile); logFile=INVALID_HANDLE_VALUE;
        std::wprintf(L"Preserved isolated fixture/log directory: %ls\n",root.c_str());
        // Accepted DLLs intentionally remain resident until process exit, as in
        // production. Their copied fixtures are retained under the ignored build.
    } catch (const std::exception& error) { std::fprintf(stderr,"ERROR %s\n",error.what()); return 2; }
    std::printf("module integration: %d checks, %d failures; no game hooks activated\n",testChecks,testFailures);
    return testFailures?1:0;
}
