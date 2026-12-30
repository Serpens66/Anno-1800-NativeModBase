/* Offline conflict check for any set of native modules. The real host.cpp loads the modules and plans every
   hook against a mapped, never executed game image. The run ends where the host would start installing, so new
   host features are covered as soon as host.cpp reserves them. There is no second list to maintain here.
   Usage: NmbCollisionTests <Anno1800.exe> [module.dll ...] [--places N] [--probe RVA ...]. See docs/collisions.md */
#include <Windows.h>
#include <Psapi.h>
#include <MinHook.h>
#include "../profiles.h"
#include "../hook_registry.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace collision {
namespace fs = std::filesystem;
constexpr wchar_t Self[] = L"~collisions.dll";  // sorts behind all modules
unsigned char* image{};
DWORD imageSize{};
fs::path stage;
std::string hash;
std::map<std::wstring,fs::path> sources;        // staged placeholder -> module
bool planned{};
MH_STATUS stop(nmb::HookRegistry& reserved, nmb::HookRegistry& hooks);

// Only the questions about the process image are answered differently.
HMODULE moduleHandle(const wchar_t* name) { return name ? GetModuleHandleW(name) : reinterpret_cast<HMODULE>(image); }
DWORD moduleFile(HMODULE module, wchar_t* out, DWORD size) {
    return module ? GetModuleFileNameW(module,out,size)
        : static_cast<DWORD>(swprintf_s(out,size,L"%s",(stage/L"Anno1800.exe").c_str()));
}
BOOL moduleInformation(HANDLE process, HMODULE module, MODULEINFO* out, DWORD size) {
    if (module != reinterpret_cast<HMODULE>(image)) return K32GetModuleInformation(process,module,out,size);
    *out = {image,imageSize,nullptr};
    return TRUE;
}
// Modules load from their own folder, where their settings are. This program is the last module itself.
HMODULE loadLibrary(const wchar_t* path, HANDLE file, DWORD flags) {
    const auto name = fs::path(path).filename().wstring();
    if (name == Self) return GetModuleHandleW(nullptr);
    const auto found = sources.find(name);
    return LoadLibraryExW(found == sources.end() ? path : found->second.c_str(),file,flags);
}
} // namespace collision

#define GetModuleHandleW collision::moduleHandle
#define GetModuleFileNameW collision::moduleFile
#define K32GetModuleInformation collision::moduleInformation
#define LoadLibraryExW collision::loadLibrary
#define select_profile(ignored) select_profile(collision::hash.c_str())
// The names are the host's own locals. Renaming them there breaks this build instead of hiding a gap.
#define MH_Initialize() collision::stop(reserved,hooks)
#include "../host.cpp"
#undef GetModuleHandleW
#undef GetModuleFileNameW
#undef K32GetModuleInformation
#undef LoadLibraryExW
#undef select_profile
#undef MH_Initialize

namespace collision {
constexpr char Owner[] = "nmb.collisions";
std::vector<uint32_t> probes;
long places = -1;
int failures{};
void fail(const std::string& text) { ++failures; std::printf("FAIL %s\n",text.c_str()); }

uint32_t __cdecl noVote(const NmbEvent*, void*) { return NMB_VOTE_NONE; }
void __cdecl noChange(NmbFrame*, void*) {}

// One group requests every capability no module asked for, so that all host hooks take part in the plan.
void requestRest(const NmbApi* api) {
    // Declared order: later ones require the earlier ones in the same group.
    constexpr const char* base[]{NMB_CAP_MODULE_PARENT,NMB_CAP_FIXED_UNIQUE_TYPES,NMB_CAP_FIXED_SOCKETS,
        NMB_CAP_FIXED_TREES,NMB_CAP_FIXED_ITEMS};
    std::vector<std::string> rest;
    for (uint32_t i=0;i<api->capability_count();++i) {
        const auto* cap=api->capability_at(i);
        if (cap->state==NMB_CAP_UNAVAILABLE || policies.wants(cap->id)) continue;
        if (std::none_of(std::begin(base),std::end(base),[&](const char* id){return !strcmp(id,cap->id);}))
            rest.push_back(cap->id);
    }
    api->begin_group("all-capabilities");
    bool ok=true;
    for (const char* id:base) ok=api->subscribe(id,noVote,nullptr) && ok;
    for (const auto& id:rest) if (!api->subscribe(id.c_str(),noVote,nullptr)) { ok=false; fail("not requested: "+id); }
    api->submit_group(ok);
}
void probe(const NmbApi* api, const std::string& name, uint32_t rva) {
    NmbDetour d{};
    d.size=sizeof d; d.rva=rva; d.signature=NMB_GENERIC;
    d.sha256=api->host_info()->executable_sha256;
    d.bytes=image+rva; d.length=20;
    d.id=name.c_str();
    d.layout={1,NMB_VOID,{NMB_POINTER}};
    d.before=noChange;
    api->begin_group(name.c_str());
    api->submit_group(api->add_detour(&d));
}
int __cdecl registerSelf(const NmbApi* api) {
    requestRest(api);
    probe(api,"control",static_cast<uint32_t>(nmb::select_profile(hash.c_str())->attack_dispatch));
    for (auto rva:probes) probe(api,std::format("probe-{:x}",rva),rva);
    return 1;
}

// Everything is planned, nothing is written yet.
MH_STATUS stop(nmb::HookRegistry& reserved, nmb::HookRegistry& hooks) {
    planned=true;
    std::printf("host: %zu hooks planned, %zu reserved ranges\n",hooks.hooks().size(),reserved.reservations().size());
    if (reserved.rejection()) fail("host reservations conflict with each other");
    // Without a reservation a module at the same place would stop the whole host instead of losing its group.
    for (const auto& hook:hooks.hooks()) {
        if (!strncmp(hook.id,"shared.",7)) continue;
        const auto at=reinterpret_cast<uintptr_t>(hook.target);
        bool known=false;
        for (const auto& r:reserved.reservations()) known=known || (r.begin<=at && at<r.end);
        for (const auto& h:reserved.hooks()) known=known || h.target==hook.target;
        if (!known) fail(std::format("host hook {} at {:#x} is not reserved",hook.id,at-reinterpret_cast<uintptr_t>(image)));
    }
    // Not implemented in the host yet, reported as such from the start.
    for (const auto& cap:capabilities) if (cap.state==NMB_CAP_UNAVAILABLE &&
        strcmp(cap.id,NMB_CAP_SAVE_DATA) && strcmp(cap.id,NMB_CAP_BEFORE_SAVE_JOBS))
        fail(std::string("host capability not covered: ")+cap.id);
    std::map<std::string,unsigned> count;
    std::map<const nmb::Group*,std::vector<uint32_t>> sites;
    sharedHost.detours.visit([&](const nmb::Group& group,const char*,int32_t,uint32_t rva,uint32_t,NmbPointerAccess) {
        ++count[group.owner];
        sites[&group].push_back(rva);
    });
    std::map<std::string,std::pair<unsigned,unsigned>> groups;
    bool control=false;
    for (const auto& g:policies.groups()) {
        const bool own=g->owner==Owner;
        if (own && g->id=="control") { control=!g->valid(); continue; }
        ++groups[g->owner].first;
        std::string at;
        for (auto rva:sites[g.get()]) at+=std::format(" {:#x}",rva);
        if (own && g->id.starts_with("probe-")) {
            std::printf("%s %s\n",g->id.c_str(),g->valid() ? "free" : ("taken: "+g->reason).c_str());
            continue;
        }
        if (g->valid()) continue;
        ++groups[g->owner].second;
        fail(g->owner+" "+g->id+": "+g->reason+(at.empty() ? "" : ", places"+at));
    }
    if (!control) fail("control: a request for a host hook was not rejected");
    long total=0;
    for (const auto& [owner,n]:groups) if (owner!=Owner) {
        std::printf("%-28s %u groups, %u rejected, %u own places\n",owner.c_str(),n.first,n.second,count[owner]);
        total+=count[owner];
    }
    if (places>=0 && total!=places) fail(std::format("{} own places, expected {}",total,places));
    return MH_ERROR_NOT_INITIALIZED;
}

bool map(const wchar_t* path) {
    // SEC_IMAGE maps and relocates like the loader, but resolves no imports and runs nothing.
    const HANDLE file=CreateFileW(path,GENERIC_READ|GENERIC_EXECUTE,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    const HANDLE section=CreateFileMappingW(file,nullptr,PAGE_EXECUTE_READ|SEC_IMAGE,0,0,nullptr);
    image=section ? static_cast<unsigned char*>(MapViewOfFile(section,FILE_MAP_READ|FILE_MAP_EXECUTE,0,0,0)) : nullptr;
    if (!image) { std::printf("program not mapped, error %lu\n",GetLastError()); return false; }
    const auto* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    imageSize=reinterpret_cast<const IMAGE_NT_HEADERS64*>(image+dos->e_lfanew)->OptionalHeader.SizeOfImage;
    return true;
}
} // namespace collision

extern "C" __declspec(dllexport) const NmbModule* __cdecl NativeModDescribe() {
    static const NmbModule module{sizeof module,NMB_ABI_VERSION,NMB_ABI_VERSION,0,collision::Owner,"1",collision::registerSelf};
    return &module;
}

int wmain(int argc,wchar_t** argv) {
    using namespace collision;
    std::vector<fs::path> modules;
    for (int i=2;i<argc;++i) {
        const std::wstring_view arg=argv[i];
        if (arg==L"--places" && i+1<argc) places=wcstol(argv[++i],nullptr,10);
        else if (arg==L"--probe" && i+1<argc) probes.push_back(wcstoul(argv[++i],nullptr,16));
        else modules.push_back(fs::absolute(arg));
    }
    if (argc<2) { std::puts("usage: NmbCollisionTests <Anno1800.exe> [module.dll ...] [--places N] [--probe RVA ...]"); return 2; }
    setvbuf(stdout,nullptr,_IONBF,0);
    hash=Fingerprint(argv[1]);
    const auto* profile=nmb::select_profile(hash.c_str());
    if (!profile) { std::puts("not an audited game executable"); return 2; }
    std::printf("%s\n",profile->id);
    if (!map(argv[1])) return 2;

    wchar_t self[32768];
    GetModuleFileNameW(nullptr,self,static_cast<DWORD>(std::size(self)));
    stage=fs::path(self).parent_path()/(L"collisions-"+std::to_wstring(GetCurrentProcessId()));
    const auto folder=stage/L"NativeModBase"/L"modules";
    fs::create_directories(folder);
    const auto place=[&](const std::wstring& name) { std::ofstream(folder/name) << '.'; };
    place(Self);
    for (const auto& module:modules) {
        if (!fs::is_regular_file(module)) fail("module missing: "+module.string());
        const auto name=std::format(L"{:03}-{}",sources.size(),module.filename().wstring());
        sources[name]=module;
        place(name);
    }
    Initialize();
    CloseHandle(logFile);
    logFile=INVALID_HANDLE_VALUE;
    if (!planned) fail("the host stopped before the plan was complete");
    std::ifstream log(stage/L"NativeModBase"/L"host.log");
    for (std::string line;std::getline(log,line);)
        if (line.starts_with("native module rejected")) fail(line);
        else if (failures && !line.starts_with("capability=")) std::printf("  host.log: %s\n",line.c_str());
    log.close();
    std::error_code ignored;
    fs::remove_all(stage,ignored);
    std::printf("%s\n",failures ? "FAILED" : "ok");
    std::fflush(stdout);
    // Prepared readers and module workers must not be torn down like in a finished game.
    ExitProcess(failures ? 1 : 0);
}
