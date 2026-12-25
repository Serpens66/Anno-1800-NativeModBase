// Runs only the original menu, finder, missing predicate, lookup and manual
// entry in a private PE mapping. Every exit into game services is redirected
// to a bounded fixture. No game startup, imports or saves are involved.
#include "../delivery.h"
#include "../hook_diagnostics.h"
#include "../module_parent_api.h"
#include "../module_parent_hooks.h"
#include "../policies.h"
#include "../profiles.h"
#include "offline_image.h"
#include <MinHook.h>
#include <intrin.h>
#include <array>
#include <cstdio>

namespace {
using nmb::module_parent::Reference;
using Bytes = unsigned char;
constexpr uint32_t Module = 601460, Main = 601470, OtherModule = 24770;
constexpr uint16_t Area = 0x2061, OtherArea = 0x20a1, Owner = 17;
constexpr uint64_t Identity = (uint64_t{Area} << 32) | 0x1234;
constexpr uint64_t Rebuilt = (uint64_t{Area} << 32) | 0x104321;
__declspec(thread) Bytes tlsSpace[0x2000]{};

struct Sites {
    size_t menu, finder, missing, manual, menuManager, assetManager;
    size_t building, unique, moduleOwner, handler, resolve;
    size_t admitFirst, admitSecond, tool, world, area, missingNotice, prepareSelection;
    size_t buildFirst, buildSecond, readSelection, manualOption;
};
constexpr Sites Ubisoft{0x24a8c30,0xe55f10,0xe56210,0x15f35a0,0x62d08e8,0x62d5060,
    0x2007ce0,0x2007ee0,0x2008be0,0xe55e40,0xade000,
    0x75aaa0,0x780140,0x8da470,0xe9320,0xafacb0,0xb49550,0x8dda50,
    0xb243b0,0xb24470,0x8dab90,0xa69680};
constexpr Sites Steam{0x24ac5a0,0xe598b0,0xe59bb0,0x15f6f60,0x62d5bb8,0x62da330,
    0x200b690,0x200b890,0x200c590,0xe597e0,0xae19a0,
    0x75e360,0x783ab0,0x8dddc0,0xea2a0,0xafe650,0xb4cef0,0x8e13a0,
    0xb27d50,0xb27e10,0x8de4e0,0xa6d020};

template<class T> void Put(void* ptr, size_t offset, T value) {
    std::memcpy(static_cast<Bytes*>(ptr)+offset,&value,sizeof value);
}
struct Fixture {
    std::array<Bytes,0x70> registry{}, ownerAsset{}, world{};
    std::array<Bytes,0x48> areaBucket{};
    std::array<Bytes,0x20> node{}, sentinel{}, component{}, instanceData{};
    std::array<Bytes,0x20> uniqueAsset{};
    std::array<Bytes,0x14> gameEntry{};
    std::array<Bytes,0x160> building{};
    std::array<Bytes,0x30> object{};
    std::array<void*,4> objectTable{}, assetTable{};
    std::array<void*,0x1a0/8+1> toolTable{};
    void** toolValue = toolTable.data();
    void** assetValue = assetTable.data();
    uint32_t mainAsset{}, moduleAsset{};
    uint16_t area = Area, registryOwner = Owner;
    uint16_t unique[2]{26,1};
    uint32_t options[2]{OtherModule, Module};
    uint64_t objectId = Identity;
    bool resolvable = true, runtimeOwner = true;
    const void* selected{};
    unsigned selections{}, builds{}, missingNotices{}, handlerCalls{}, startedWithParent{};
    uint32_t builtGuid{};
    void Reset(uint16_t family, uint16_t scope = 1);
} f;

const void* Asset(const void*,uint32_t guid) { return guid == Module ? &f.moduleAsset : guid == Main ? &f.mainAsset : nullptr; }
const void* BuildProperty(const void* asset) { return asset == &f.moduleAsset ? f.building.data() : nullptr; }
const void* UniqueProperty(const void* asset) { return asset == &f.mainAsset ? f.uniqueAsset.data() : nullptr; }
const void* OwnerProperty(const void* asset) { return asset == &f.mainAsset ? f.ownerAsset.data() : nullptr; }
const void* ObjectProperty(const void*,uint16_t type,uint8_t mode) {
    return f.runtimeOwner && type == 0x123 && mode == 1 ? f.component.data() : nullptr;
}
const void* Handler(uint16_t owner) { ++f.handlerCalls; return owner == f.registryOwner ? f.registry.data() : nullptr; }
bool Resolve(Reference* ref) {
    if (!f.resolvable || !ref->identity || ref->identity != f.objectId) return false;
    ref->cached = f.object.data();
    return true;
}
bool Admit(const void*,uint32_t guid) { return guid == Module; }
const void* Tool() { return &f.toolValue; }
const void* World() { return f.world.data(); }
uint16_t* AreaKey(const void*,uint16_t* out) { *out = f.area; return out; }
void MissingNotice() { ++f.missingNotices; }
void PrepareSelection(const void*) {}
void Select(const void*,const void* object,uint8_t) { ++f.selections; f.selected = object; }
void Build(uint32_t guid,uint8_t hasParent) { ++f.builds; f.builtGuid = guid; f.startedWithParent = hasParent; }
const void* ReadSelection(const void*) { return f.selected; }
uint32_t ManualOption(const void*,uint32_t guid) { return guid; }

void Fixture::Reset(uint16_t family,uint16_t scope) {
    area = Area; registryOwner = Owner; objectId = Identity; resolvable = runtimeOwner = true;
    selections = builds = missingNotices = handlerCalls = startedWithParent = builtGuid = 0;
    selected = nullptr;
    unique[0] = family; unique[1] = scope;
    options[0] = OtherModule; options[1] = Module;
    Put(registry.data(),0x18,areaBucket.data());
    Put(registry.data(),0x20,areaBucket.data()+areaBucket.size());
    Put(areaBucket.data(),0,Area);
    Put(areaBucket.data(),0x10,sentinel.data());
    Put(sentinel.data(),0,node.data());
    Put(node.data(),0,sentinel.data());
    Put(node.data(),0x14,family);
    Put(node.data(),0x18,objectId);
    Put(registry.data(),0x58,gameEntry.data());
    Put(registry.data(),0x60,gameEntry.data()+gameEntry.size());
    Put(gameEntry.data(),4,family);
    Put(gameEntry.data(),8,objectId);
    Put(uniqueAsset.data(),0x10,unique);
    Put(uniqueAsset.data(),0x18,unique+2);
    Put(ownerAsset.data(),0x58,options);
    Put(ownerAsset.data(),0x60,options+2);
    Put(building.data(),0x10,uint16_t{6});
    Put(building.data(),0x150,family);
    Put(object.data(),0,objectTable.data());
    Put(object.data(),8,Main);
    Put(object.data(),0xc,Owner);
    Put(object.data(),0x28,objectId);
    Put(component.data(),8,instanceData.data());
    Put(instanceData.data(),0x18,&mainAsset);
    objectTable[3] = reinterpret_cast<void*>(&ObjectProperty);
    assetTable[3] = reinterpret_cast<void*>(&Asset);
    toolTable.back() = reinterpret_cast<void*>(&Select);
}

bool Write(nmb_test::OfflineImage& image,size_t rva,const void* bytes,size_t length) {
    if (!image.Contains(rva,length)) return false;
    DWORD old{}, ignored{};
    auto* const dst = image.base+rva;
    if (!VirtualProtect(dst,length,PAGE_EXECUTE_READWRITE,&old)) return false;
    std::memcpy(dst,bytes,length);
    return VirtualProtect(dst,length,old,&ignored) && FlushInstructionCache(GetCurrentProcess(),dst,length);
}
template<class Fn> bool Redirect(nmb_test::OfflineImage& image,size_t rva,Fn fn) {
    Bytes code[]{0x48,0xb8,0,0,0,0,0,0,0,0,0xff,0xe0}; // mov rax, address; jmp rax
    Put(code,2,reinterpret_cast<uintptr_t>(fn));
    return Write(image,rva,code,sizeof code);
}

bool SubstituteServices(nmb_test::OfflineImage& image,const Sites& s) {
    const void* assetManager = &f.assetValue;
    const void* menuManager = f.world.data()+8;
    return Write(image,s.assetManager,&assetManager,sizeof assetManager) && Write(image,s.menuManager,&menuManager,sizeof menuManager)
        && Redirect(image,s.building,BuildProperty) && Redirect(image,s.unique,UniqueProperty) && Redirect(image,s.moduleOwner,OwnerProperty)
        && Redirect(image,s.handler,Handler) && Redirect(image,s.resolve,Resolve)
        && Redirect(image,s.admitFirst,Admit) && Redirect(image,s.admitSecond,Admit)
        && Redirect(image,s.tool,Tool) && Redirect(image,s.world,World) && Redirect(image,s.area,AreaKey)
        && Redirect(image,s.missingNotice,MissingNotice) && Redirect(image,s.prepareSelection,PrepareSelection)
        && Redirect(image,s.buildFirst,Build) && Redirect(image,s.buildSecond,Build)
        && Redirect(image,s.readSelection,ReadSelection) && Redirect(image,s.manualOption,ManualOption);
}

unsigned failures{};
void Check(bool ok,const char* label) {
    std::printf("%s %s\n",ok ? "PASS" : "FAIL",label);
    if (!ok) ++failures;
}

nmb::Policies* registration{};
const NmbCapability* __cdecl FindCap(const char* id) { return registration->find(id); }
int __cdecl Subscribe(const char* id,NmbPolicy policy,void* context) { return registration->subscribe(id,policy,context); }
void CheckComposition(const nmb::HookSpec& spec, bool reverse) {
    std::vector<NmbCapability> caps{{sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_MODULE_PARENT,
        NMB_MODULE_PARENT_VERSION,NMB_VOTE_NONE,NMB_EVIDENCE_OFFLINE,0,"fixture"},
        {sizeof(NmbCapability),NMB_CAP_PREPARED,"fixture.extra",1,NMB_VOTE_NONE,0,0,"fixture"}};
    nmb::Policies policies(caps);
    registration = &policies;
    const NmbApi api{sizeof(NmbApi),NMB_ABI_VERSION,nullptr,nullptr,nullptr,FindCap,Subscribe,nullptr,nullptr};
    const char* names[]{"fixture.first","fixture.second"};
    Check(!policies.wants(NMB_CAP_MODULE_PARENT),"unused feature requires zero hooks");
    for (const size_t index : {size_t(reverse),size_t(!reverse)}) {
        const bool begun = policies.begin(names[index]);
        const bool requested = begun && NmbRequestModuleParent(&api);
        Check(policies.finish(requested),"independent consumer requests the public operation");
    }
    nmb::HookRegistry plan;
    Check(policies.size() == 2 && policies.wants(NMB_CAP_MODULE_PARENT) && plan.require(spec)
        && plan.hooks().size() == 1,"two registrations select a single physical hook in either order");
    Check(policies.begin("fixture.unrelated") && policies.subscribe("fixture.extra",NmbModuleParentNoVote,nullptr)
        && policies.finish(true),"unrelated dependency registers independently");
    caps[0].state = NMB_CAP_UNAVAILABLE;
    policies.reject_unavailable();
    Check(policies.size() == 1 && policies.wants("fixture.extra") && !policies.wants(NMB_CAP_MODULE_PARENT),
        "provider rejection preserves the unrelated module");
    registration = nullptr;
}

void VerifyBehavior(nmb_test::OfflineImage& image,const Sites& s) {
    const auto menu = reinterpret_cast<void(*)(uint32_t,uint8_t)>(image.base+s.menu);
    const auto missing = reinterpret_cast<uint8_t(*)(uint32_t)>(image.base+s.missing);
    const auto manual = reinterpret_cast<void(*)()>(image.base+s.manual);
    const auto find = reinterpret_cast<Reference*(*)(Reference*,uint32_t,uint16_t,uint8_t*)>(image.base+s.finder);
    const auto chosen = [] { return f.selections == 1 && f.selected == f.object.data()
        && f.builds == 1 && f.builtGuid == Module && f.startedWithParent == 1 && !f.missingNotices; };
    const auto untouched = [] { return !f.selections && f.builds == 1 && f.builtGuid == Module
        && !f.startedWithParent && !f.missingNotices; };

    f.Reset(26); menu(Module,0); Check(untouched() && !f.handlerCalls,"inactive host preserves original Mod9 behavior");
    nmb::deliveryEnabled.store(true,std::memory_order_release);
    for (const uint16_t family : {uint16_t{7},uint16_t{10},uint16_t{13},uint16_t{14}}) {
        f.Reset(family);
        if (family == 7) Put(f.sentinel.data(),0,f.sentinel.data());
        else Put(f.registry.data(),0x60,f.gameEntry.data());
        menu(Module,0); Check(chosen() && f.handlerCalls == 1,"Palace uses Game; other vanilla types use Area");
        f.Reset(family); f.resolvable = false; menu(Module,0);
        Check(f.missingNotices == 1 && !f.selections && !f.builds,"vanilla missing result takes original notice route");
    }
    f.Reset(7); f.area = OtherArea; menu(Module,0);
    Check(f.missingNotices == 1 && !f.selections && !f.builds,"Palace Game result still requires the current island");
    for (const uint16_t family : {uint16_t{18},uint16_t{26},uint16_t{32},uint16_t{37}}) {
        f.Reset(family); menu(Module,1); Check(chosen() && f.handlerCalls == 1,"Mod parent selects once through original menu and build entry");
    }
    for (const uint16_t family : {uint16_t{0},uint16_t{17},uint16_t{38},uint16_t{53},uint16_t{0xffff}}) {
        f.Reset(family); menu(Module,0); Check(untouched() && !f.handlerCalls,"None, non-Mod, out of range and XML ID bypass Area lookup");
    }
    nmb::module_parent::typeCount.store(40);
    for (const uint16_t family : {uint16_t{38},uint16_t{39}}) {
        f.Reset(family); menu(Module,1); Check(chosen() && f.handlerCalls == 1,"published extension selects its Area parent");
    }
    for (const uint16_t family : {uint16_t{40},uint16_t{65},uint16_t{66},uint16_t{0xffff}}) {
        f.Reset(family); menu(Module,0); Check(untouched() && !f.handlerCalls,"count, persistent IDs and invalid rejected");
    }
    // Every newly published ordinal must become eligible immediately.
    // The following unused slot must remain unavailable on the same pass.
    for (uint16_t family=40;family<127;++family) {
        const auto count=static_cast<uint16_t>(family+1);
        nmb::module_parent::typeCount.store(count);
        f.Reset(family); menu(Module,1);
        Check(chosen() && f.handlerCalls==1,"dynamic Area parent through original menu");
        f.Reset(count); menu(Module,0);
        Check(untouched() && !f.handlerCalls,"unpublished dynamic family bypasses lookup");
        f.Reset(family,2); menu(Module,0); Check(untouched(),"dynamic Session cannot stand in for Area");
        f.Reset(family,3); menu(Module,0); Check(untouched(),"dynamic Game cannot stand in for Area");
        f.Reset(family); f.area=OtherArea; menu(Module,0); Check(untouched(),"dynamic parent on another island");
        f.Reset(family); f.runtimeOwner=false; menu(Module,0); Check(untouched(),"missing dynamic owner");
    }
    nmb::module_parent::typeCount.store(40);
    f.Reset(26); Put(f.building.data(),0x10,uint16_t{2}); menu(Module,0);
    Check(untouched() && !f.handlerCalls,"BuildingType is a separate gate");
    f.Reset(26); f.area = OtherArea; menu(Module,0); Check(untouched(),"wrong island");
    f.Reset(26); f.registryOwner = Owner+1; menu(Module,0); Check(untouched(),"foreign participant registry");
    f.Reset(26); Put(f.object.data(),0xc,uint16_t{Owner+1}); menu(Module,0); Check(untouched(),"foreign owner in stale registry");
    f.Reset(26); Put(f.node.data(),0x14,uint16_t{27}); menu(Module,0); Check(untouched(),"different Mod family");
    f.Reset(26); f.options[1] = OtherModule; menu(Module,0); Check(untouched(),"same Mod family with incompatible module GUID");
    f.Reset(26,3); menu(Module,0); Check(untouched(),"Game-scope definition cannot satisfy Area request");
    f.Reset(26,2); menu(Module,0); Check(untouched(),"Session-scope definition cannot satisfy Area request");
    f.Reset(26); f.runtimeOwner = false; menu(Module,0); Check(untouched(),"object without a live ModuleOwner");
    f.Reset(26); Put(f.sentinel.data(),0,f.sentinel.data()); menu(Module,0); Check(untouched(),"main absent from registry");
    f.Reset(26); f.resolvable = false; menu(Module,0); Check(untouched(),"demolished main with stale identity");
    f.Reset(26); Put(f.object.data(),0x28,Rebuilt); menu(Module,0); Check(untouched(),"reused address with different full identity");
    f.Reset(26); f.objectId = Rebuilt; Put(f.node.data(),0x18,Rebuilt); Put(f.object.data(),0x28,Rebuilt);
    menu(Module,0); Check(chosen(),"replacement main resolves on the next call without cached identity");
    f.Reset(26); Check(missing(Module) == 0 && !f.handlerCalls,"Mod missing predicate bypasses menu adjustment");
    Reference direct{}; uint8_t priorMissing = 1;
    Check(find(&direct,Module,Area,&priorMissing) == &direct && !direct.identity && !direct.cached && priorMissing == 1,
        "other callers keep the original out byte and native return ABI");
    f.Reset(26); f.selected = f.object.data(); f.options[0] = Module;
    manual(); Check(!f.handlerCalls && !f.selections && f.builtGuid == Module && f.startedWithParent == 1,
        "original selected-parent entry bypasses automatic lookup");
}
}

int wmain(int argc,wchar_t** argv) {
    if (argc != 3) return 2;
    const bool steam = !std::wcscmp(argv[2],L"steam");
    if (!steam && std::wcscmp(argv[2],L"ubisoft")) return 2;
    const auto& s = steam ? Steam : Ubisoft;
    nmb_test::OfflineImage image;
    if (!image.Load(argv[1],nmb::Profiles[steam ? 1 : 0].hash)) return 2;
    Check(!nmb::PrepareModuleParent(!steam,image.base),"opposite storefront offsets are rejected");
    for (const auto rva : {s.finder-5,s.finder,s.menu,s.unique,s.moduleOwner,s.resolve}) {
        const Bytes prior = image.base[rva], changed = prior ^ 0x80;
        if (!Write(image,rva,&changed,1)) return 2;
        Check(!nmb::PrepareModuleParent(steam,image.base) && nmb::ModuleParentHooks().empty(),
            "changed loaded dependency makes only its provider unavailable");
        if (!Write(image,rva,&prior,1)) return 2;
    }
    if (!nmb::PrepareModuleParent(steam,image.base)) return 2;
    const auto spec = nmb::ModuleParentHooks().front();
    CheckComposition(spec,false);
    CheckComposition(spec,true);
    const auto tls = *reinterpret_cast<const uintptr_t*>(__readgsqword(0x58));
    const auto start = reinterpret_cast<uintptr_t>(tlsSpace);
    if (tls+0x1574 < start || tls+0x1576 > start+sizeof tlsSpace) return 2;
    Put(tlsSpace,tls+0x1574-start,Owner);
    if (!SubstituteServices(image,s) || MH_Initialize() != MH_OK) return 2;
    if (MH_CreateHook(spec.target,spec.detour,spec.original) != MH_OK) return 2;
    nmb::PatchBytes patch{};
    const void* address{};
    size_t length{};
    if (!NmbMinHookGetPatch(spec.target,&address,patch.data(),patch.size(),&length) || address != image.base+s.finder || length != 5) return 2;
    if (MH_EnableHook(spec.target) != MH_OK) return 2;
    VerifyBehavior(image,s);
    nmb::deliveryEnabled.store(false,std::memory_order_release);
    if (MH_DisableHook(spec.target) != MH_OK || MH_Uninitialize() != MH_OK) return 2;
    std::printf("module parent %s: %u failures (original menu/finder and registry code in an isolated fixture)\n",
        steam ? "steam" : "ubisoft",failures);
    return failures ? 1 : 0;
}
