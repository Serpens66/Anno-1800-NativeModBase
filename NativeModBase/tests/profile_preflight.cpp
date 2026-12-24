/* Offline profile/preflight integration. Maps audited image sections but never
   executes game startup, imports, TLS initializers or a native game function.
   MinHook only creates DISABLED hooks, exercising decoding/relocation without
   modifying target instructions or suspending application threads. */
#include "../profiles.h"
#include "source_identity.h"
#include "../blueprint_hooks.h"
#include "../blueprint_api.h"
#include "../combat_api.h"
#include "../combat_hooks.h"
#include "../notify_hooks.h"
#include "../hook_diagnostics.h"
#include "../reserved_sites.h"
#include <Windows.h>
#include <bcrypt.h>
#include <MinHook.h>
#include <array>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
int checks = 0, failures = 0;
void Check(bool ok, const char* text) {
    ++checks;
    if (!ok) { ++failures; std::printf("FAIL %s\n", text); }
    else std::printf("PASS %s\n", text);
}
using nmb_test::ReadAll;
using nmb_test::Sha256;
class MappedImage {
public:
    unsigned char* base = nullptr;
    size_t size = 0;
    MappedImage(const std::vector<unsigned char>& bytes, const nmb::Profile* verified) {
        // Identity is checked before interpreting headers or allocating image memory.
        if (!verified || Sha256(bytes) != verified->hash) throw std::runtime_error("identity gate rejected fixture");
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(bytes.data());
        if (bytes.size() < sizeof(*dos) || dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 0
            || static_cast<size_t>(dos->e_lfanew) > bytes.size()-sizeof(IMAGE_NT_HEADERS64))
            throw std::runtime_error("invalid fixture DOS header");
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(bytes.data()+dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC)
            throw std::runtime_error("fixture is not PE64");
        size = nt->OptionalHeader.SizeOfImage;
        if (!size || nt->OptionalHeader.SizeOfHeaders > bytes.size() || nt->OptionalHeader.SizeOfHeaders > size)
            throw std::runtime_error("invalid fixture image size");
        base = static_cast<unsigned char*>(VirtualAlloc(nullptr,size,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
        if (!base) throw std::runtime_error("image allocation failed");
        try {
            std::memcpy(base,bytes.data(),nt->OptionalHeader.SizeOfHeaders);
            const auto* section = IMAGE_FIRST_SECTION(nt);
            const auto tableOffset = reinterpret_cast<const unsigned char*>(section)-bytes.data();
            if (static_cast<size_t>(tableOffset) > bytes.size()
                || size_t(nt->FileHeader.NumberOfSections)*sizeof(IMAGE_SECTION_HEADER) > bytes.size()-static_cast<size_t>(tableOffset))
                throw std::runtime_error("section table outside fixture");
            for (unsigned index=0; index<nt->FileHeader.NumberOfSections; ++index) {
                const auto& s = section[index];
                if (s.VirtualAddress > size || s.Misc.VirtualSize > size-s.VirtualAddress
                    || s.PointerToRawData > bytes.size() || s.SizeOfRawData > bytes.size()-s.PointerToRawData)
                    throw std::runtime_error("fixture section bounds invalid");
                const size_t count = (std::min)(s.SizeOfRawData,s.Misc.VirtualSize);
                std::memcpy(base+s.VirtualAddress,bytes.data()+s.PointerToRawData,count);
            }
            for (unsigned index=0; index<nt->FileHeader.NumberOfSections; ++index) {
                const auto& s=section[index];
                if (s.Characteristics & IMAGE_SCN_MEM_EXECUTE) {
                    DWORD old=0;
                    if (!VirtualProtect(base+s.VirtualAddress,s.Misc.VirtualSize,PAGE_EXECUTE_READ,&old))
                        throw std::runtime_error("cannot protect mapped executable section");
                }
            }
        } catch (...) { VirtualFree(base,0,MEM_RELEASE); base=nullptr; throw; }
    }
    ~MappedImage() { if (base) VirtualFree(base,0,MEM_RELEASE); }
    MappedImage(const MappedImage&)=delete;
    MappedImage& operator=(const MappedImage&)=delete;
    void ToggleByte(size_t rva) {
        if (rva>=size) throw std::runtime_error("mutation outside mapped image");
        DWORD old=0, ignored=0;
        if (!VirtualProtect(base+rva,1,PAGE_READWRITE,&old)) throw std::runtime_error("mutation protection failed");
        base[rva] ^= 0x80;
        if (!VirtualProtect(base+rva,1,old,&ignored) || !FlushInstructionCache(GetCurrentProcess(),base+rva,1))
            throw std::runtime_error("mutation protection/cache restoration failed");
    }
};
void DecoderOnly() {
    std::vector<void*> targets;
    for (auto list : {nmb::BlueprintTargets(),nmb::CombatTargets(),nmb::NotifyTargets()})
        targets.insert(targets.end(),list.begin(),list.end());
    Check(targets.size()==11,"all eleven native service targets are inventoried");
    std::vector<std::array<unsigned char,32>> original(targets.size());
    for (size_t i=0;i<targets.size();++i) std::memcpy(original[i].data(),targets[i],original[i].size());
    const auto initialized=MH_Initialize();
    Check(initialized==MH_OK,"initialize decoder-only MinHook fixture");
    if (initialized!=MH_OK) return;
    Check(nmb::CreateBlueprintHooks(),"decode/relocate all three blueprint entries, disabled");
    Check(nmb::CreateCombatHooks(),"decode/relocate all six combat entries, disabled");
    Check(nmb::CreateNotifyHooks(),"decode/relocate both notification entries, disabled");
    for (size_t i=0;i<targets.size();++i) {
        Check(std::memcmp(original[i].data(),targets[i],original[i].size())==0,"disabled hook creation preserves native target bytes");
        nmb::PatchBytes patch{};
        const void* address = nullptr;
        size_t size = 0;
        const auto* entry = static_cast<unsigned char*>(targets[i]);
        Check(NmbMinHookGetPatch(targets[i], &address, patch.data(), patch.size(), &size)
            && ((address == entry && size == 5) || (address == entry - 5 && size == 7)),
            "backend describes an exact write range for each audited target");
        const auto removed=MH_RemoveHook(targets[i]);
        Check(removed==MH_OK,"remove prepared, never-enabled native hook");
    }
    Check(MH_Uninitialize()==MH_OK,"release decoder-only hook allocator");
}
void TestProfile(const std::filesystem::path& path, size_t profileIndex) {
    const auto bytes=ReadAll(path);
    const auto hash=Sha256(bytes);
    const auto* profile=nmb::select_profile(hash.c_str());
    Check(profile==&nmb::Profiles[profileIndex],"exact source SHA-256 selects the required profile before mapping");
    if (profile!=&nmb::Profiles[profileIndex]) throw std::runtime_error("wrong or unavailable audited executable");
    std::printf("fixture %s SHA256 %s\n",profile->id,hash.c_str());
    MappedImage image(bytes,profile);
    const bool steam=profileIndex==1;
    const auto ownership = [&] {
        nmb::HookRegistry reserved;
        nmb::reserve_builtin_sites(reserved,image.base,steam);
        return reserved;
    };
    const auto contains = [](const nmb::HookRegistry& reserved, const void* target) {
        const auto address = reinterpret_cast<uintptr_t>(target);
        return std::count_if(reserved.reservations().begin(),reserved.reservations().end(),
            [address](const auto& range){ return range.begin == address-5 && range.end == address+16; }) == 1;
    };
    const auto reserved = ownership();
    Check(!reserved.rejection() && reserved.hooks().empty() && reserved.reservations().size()==26,
        "all internal sites except observers reserved before provider preparation without registering hooks");
    for (const auto& range : reserved.reservations()) {
        const auto first = reinterpret_cast<uintptr_t>(image.base);
        MEMORY_BASIC_INFORMATION memory{};
        const auto target = reinterpret_cast<const void*>(range.begin+5);
        Check(range.begin>=first && range.end<=first+image.size && contains(reserved,target)
            && VirtualQuery(target,&memory,sizeof(memory)) && memory.Protect==PAGE_EXECUTE_READ,
            "unique internal reservation in executable fixture section");
    }
    Check(nmb::PrepareModuleParent(steam,image.base) && nmb::ModuleParentHooks().size()==1 &&
        contains(reserved,nmb::ModuleParentHooks().front().target),"module-parent entry reserved");
    Check(nmb::PrepareBlueprint(steam,image.base),"correct profile validates complete blueprint spans");
    Check(nmb::PrepareCombat(steam,image.base),"correct profile validates combat entries/helpers/call contexts");
    Check(nmb::PrepareNotify(steam,image.base),"correct profile validates notification consumer/comparer/caller");
    for (auto list : {nmb::BlueprintTargets(),nmb::CombatTargets(),nmb::NotifyTargets()})
        for (auto target : list) Check(contains(reserved,target),"prepared service entry already reserved");
    DecoderOnly();
    const auto orderRva=steam ? 0xd2c0f0u : 0xd28750u;
    image.ToggleByte(orderRva);
    Check(!nmb::PrepareCombatCapability(NMB_CAP_ORDERED_TARGET,steam,image.base),"changed order hook disables its capability");
    Check(contains(ownership(),image.base+orderRva),"unavailable ordered target stays reserved");
    Check(nmb::PrepareCombatCapability(NMB_CAP_FIRE_TARGET,steam,image.base)
        && nmb::CombatHooks(NMB_CAP_FIRE_TARGET).size()==1,"unrelated fire capability remains independently usable");
    image.ToggleByte(orderRva);
    for (auto rva:{steam?0x231c50u:0x22e860u,steam?0x8cb830u:0x8c7ee0u,
                   steam?0x200b690u:0x2007ce0u,steam?0x1be4060u:0x1be06a0u,
                   steam?0x1be4120u:0x1be0760u,steam?0x1c038b0u:0x1bffef0u}) {
        image.ToggleByte(rva);
        Check(!nmb::PrepareCombatCapability(NMB_CAP_IDLE_WINNER,steam,image.base)
            && nmb::CombatHooks(NMB_CAP_IDLE_WINNER).empty(),"winner requires verified map readers");
        Check(!nmb::PrepareCombatCapability(NMB_CAP_IDLE_INLAND_SEARCH,steam,image.base)
            && nmb::CombatHooks(NMB_CAP_IDLE_INLAND_SEARCH).empty()
            && nmb::CombatHooks(NMB_CAP_IDLE_WATER_SEARCH).size()==1,"inland failure isolates existing water preference");
        image.ToggleByte(rva);
        Check(nmb::PrepareCombatCapability(NMB_CAP_IDLE_WINNER,steam,image.base)
            && nmb::CombatHooks(NMB_CAP_IDLE_WINNER).size()==1
            && nmb::CombatHooks(NMB_CAP_IDLE_WINNER).data()==nmb::CombatHooks(NMB_CAP_IDLE_SEARCH).data(),
            "winner shares the original ranker");
        Check(nmb::PrepareCombatCapability(NMB_CAP_IDLE_INLAND_SEARCH,steam,image.base)
            && nmb::CombatHooks(NMB_CAP_IDLE_INLAND_SEARCH).size()==1
            && nmb::CombatHooks(NMB_CAP_IDLE_INLAND_SEARCH).data()==nmb::CombatHooks(NMB_CAP_IDLE_SEARCH).data(),
            "inland preference shares ranker");
    }
    const auto walking=steam?0x2011190u:0x200d7e0u;
    image.ToggleByte(walking);
    Check(!nmb::PrepareCombatCapability(NMB_CAP_IDLE_WATER_SEARCH,steam,image.base)
        && nmb::CombatHooks(NMB_CAP_IDLE_WATER_SEARCH).empty()
        && nmb::CombatHooks(NMB_CAP_IDLE_SEARCH).size()==1,"water getter failure preserves stationary search");
    image.ToggleByte(walking);
    Check(nmb::PrepareCombatCapability(NMB_CAP_IDLE_WATER_SEARCH,steam,image.base)
        && nmb::CombatHooks(NMB_CAP_IDLE_WATER_SEARCH).size()==1
        && nmb::CombatHooks(NMB_CAP_IDLE_WATER_SEARCH).data()==nmb::CombatHooks(NMB_CAP_IDLE_SEARCH).data(),
        "one physical ranker for both searches");
    const size_t idleSpans[]{steam?0xcfa520u:0xcf6b80u,steam?0xd2db05u:0xd2a165u,
        steam?0xcfb4e0u:0xcf7b40u,steam?0xcfabd0u:0xcf7230u,steam?0x200de90u:0x200a4e0u,steam?0x206b170u:0x20677c0u,
        steam?0xcf6ef0u:0xcf3550u};
    for (auto rva:idleSpans) {
        image.ToggleByte(rva);
        Check(!nmb::PrepareCombatCapability(NMB_CAP_IDLE_SEARCH,steam,image.base)
            && nmb::CombatHooks(NMB_CAP_IDLE_SEARCH).empty(),"reject changed idle search dependency");
        image.ToggleByte(rva);
        Check(nmb::PrepareCombatCapability(NMB_CAP_IDLE_SEARCH,steam,image.base)
            && nmb::CombatHooks(NMB_CAP_IDLE_SEARCH).size()==1,"restore idle search");
    }
    const size_t reservationSpans[]{steam?0xd00130u:0xcfc790u,steam?0xcf9da2u:0xcf6402u,
        steam?0xcf9ad5u:0xcf6135u,steam?0xcfa11fu:0xcf677fu,steam?0x724180u:0x720ea0u,
        steam?0xcf6ef0u:0xcf3550u};
    for (auto rva:reservationSpans) {
        image.ToggleByte(rva);
        Check(!nmb::PrepareCombatCapability(NMB_CAP_FIRE_RESERVATION,steam,image.base)
            && nmb::CombatHooks(NMB_CAP_FIRE_RESERVATION).empty(),"reject changed reservation dependency");
        Check(nmb::PrepareCombatCapability(NMB_CAP_AREA_ONLY_FIRE,steam,image.base),"area check remains independent");
        image.ToggleByte(rva);
        Check(nmb::PrepareCombatCapability(NMB_CAP_FIRE_RESERVATION,steam,image.base)
            && nmb::CombatHooks(NMB_CAP_FIRE_RESERVATION).size()==1,"restore reservation capability");
    }
    const size_t fireSpans[]{steam?0x13b4e60u:0x13b14c0u,steam?0x13b50f4u:0x13b1754u,
        steam?0x13b5110u:0x13b1770u,steam?0xcf2cd0u:0xcef330u,steam?0x22c3550u:0x22bfba0u,
        steam?0x202d1a7u:0x20297f7u,steam?0x20283a7u:0x20249f7u,steam?0x202d2a7u:0x20298f7u,
        steam?0xcfa3d7u:0xcf6a37u,steam?0xcfa17eu:0xcf67deu};
    for (auto rva:fireSpans) {
        image.ToggleByte(rva);
        Check(!nmb::PrepareCombatCapability(NMB_CAP_AREA_ONLY_FIRE,steam,image.base)
            && nmb::CombatHooks(NMB_CAP_AREA_ONLY_FIRE).empty(),"reject changed fire dependency");
        Check(nmb::PrepareCombatCapability(NMB_CAP_CHAIN_REPLACEMENT,steam,image.base),
            "fire capability failure leaves unrelated chains available");
        image.ToggleByte(rva);
        Check(nmb::PrepareCombatCapability(NMB_CAP_AREA_ONLY_FIRE,steam,image.base)
            && nmb::CombatHooks(NMB_CAP_AREA_ONLY_FIRE).size()==1,"restore isolated fire capability");
    }
    const auto dangerRva=steam ? 0xcfed70u : 0xcfb3d0u;
    image.ToggleByte(dangerRva);
    Check(!nmb::PrepareBlueprintCapability(NMB_CAP_DANGER_ACTIVATION,steam,image.base),"changed danger producer disables only its capability");
    Check(nmb::PrepareBlueprintCapability(NMB_CAP_TARGET_ELIGIBILITY,steam,image.base)
        && nmb::BlueprintHooks(NMB_CAP_TARGET_ELIGIBILITY).size()==1,"unrelated eligibility remains independently usable");
    image.ToggleByte(dangerRva);
    Check(!nmb::PrepareBlueprint(!steam,image.base),"wrong blueprint profile rejected");
    Check(!nmb::PrepareCombat(!steam,image.base),"wrong combat profile rejected");
    Check(!nmb::PrepareNotify(!steam,image.base),"wrong notification profile rejected");
    const std::array<size_t,4> blueprintMutations{steam?0xcf2bd0u:0xcef230u,steam?0x10896e0u:0x1085d40u,steam?0xb20e70u:0xb1d4d0u,steam?0xcfed70u:0xcfb3d0u};
    for (const auto rva:blueprintMutations) {
        image.ToggleByte(rva); Check(!nmb::PrepareBlueprint(steam,image.base),"modified blueprint target/body/state writer rejected");
        image.ToggleByte(rva); Check(nmb::PrepareBlueprint(steam,image.base),"restored blueprint fixture accepted");
    }
    const std::array<size_t,4> combatMutations{steam?0xcf28c0u:0xceef20u,steam?0xd2c0f0u:0xd28750u,steam?0xd8f1f6u:0xd8b856u,steam?0xcf9a14u:0xcf6074u};
    for (const auto rva:combatMutations) {
        image.ToggleByte(rva); Check(!nmb::PrepareCombat(steam,image.base),"modified combat entry/call/argument context rejected");
        image.ToggleByte(rva); Check(nmb::PrepareCombat(steam,image.base),"restored combat fixture accepted");
    }
    const std::array<size_t,3> notifyMutations{steam?0x96ef10u:0x96b5c0u,steam?0xb9df10u:0xb9a570u,steam?0xba38b4u:0xb9ff14u};
    for (const auto rva:notifyMutations) {
        image.ToggleByte(rva); Check(!nmb::PrepareNotify(steam,image.base),"modified notification consumer/thunk/call context rejected");
        image.ToggleByte(rva); Check(nmb::PrepareNotify(steam,image.base),"restored notification fixture accepted");
    }
}
} // namespace
int wmain(int argc,wchar_t** argv) {
    if (argc!=3) { std::fprintf(stderr,"usage: profile_preflight <audited Ubisoft.exe> <audited Steam.exe>\n"); return 2; }
    try {
        Check(!nmb::select_profile(nullptr) && !nmb::select_profile("")
            && !nmb::select_profile("0000000000000000000000000000000000000000000000000000000000000000"),
            "unknown identities never select a supported profile");
        Check(!nmb::PrepareBlueprint(false,nullptr) && !nmb::PrepareCombat(false,nullptr) && !nmb::PrepareNotify(false,nullptr),
            "null image cannot prepare native services");
        TestProfile(argv[1],0); TestProfile(argv[2],1);
    } catch (const std::exception& error) { std::fprintf(stderr,"ERROR %s\n",error.what()); return 2; }
    std::printf("profile integration: %d checks, %d failures; no game code executed\n",checks,failures);
    return failures?1:0;
}
