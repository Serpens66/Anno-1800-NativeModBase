#include "module_parent_hooks.h"
#include "delivery.h"
#include <Windows.h>
#include <bcrypt.h>
#include <intrin.h>

namespace nmb {
namespace {
using namespace module_parent;
namespace fields = anno1800::game;
using Finder = Reference* (*)(Reference*, uint32_t, uint16_t, uint8_t*);
Finder original{};
Services services{};
uintptr_t menuReturn{};
HookSpec hook{};

template<class T> T Read(const void* ptr, size_t offset) noexcept {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(ptr) + offset, sizeof value);
    return value;
}

template<class T> std::span<const unsigned char> AssetVector(const void* ptr, size_t offset, size_t endOffset) noexcept {
    if (!ptr) return {};
    const auto begin = Read<uintptr_t>(ptr, offset);
    const auto end = Read<uintptr_t>(ptr, endOffset);
    if (!begin || end < begin || begin % alignof(T) || (end - begin) % sizeof(T)) return {};
    return {reinterpret_cast<const unsigned char*>(begin), end - begin};
}

const void* Asset(const Services& api, uint32_t guid) {
    const auto* manager = Read<const void*>(api.assetManagerCell, 0);
    if (!manager || !guid) return nullptr;
    using Lookup = const void* (*)(const void*, uint32_t);
    return Read<Lookup>(Read<const void*>(manager, fields::AssetManager::vtable.offset), fields::AssetManagerVtable::lookup.offset)(manager, guid);
}

__declspec(noinline) Reference* FindParent(Reference* out, uint32_t guid, uint16_t area, uint8_t* missing) {
    const auto caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
    auto* const result = original(out, guid, area, missing);
    if (!delivery_active() || caller != menuReturn || *missing || out->identity || out->cached) return result;

    const auto lastError = GetLastError();
    const auto* tls = reinterpret_cast<const void*>(__readgsqword(0x58));
    const auto* block = tls ? Read<const void*>(tls, 0) : nullptr;
    if (block) {
        const auto candidate = FindAreaParent(services, guid, area, Read<uint16_t>(block, fields::GameThreadBlock::participant.offset));
        if (candidate) out->identity = candidate;
    }
    SetLastError(lastError);
    return result;
}

struct CheckedSpan { size_t rva; ULONG size; const char* sha256; };
struct Sites {
    size_t menuCall, managerCell;
    CheckedSpan entry, beforeEntry, caller, handler, area, bucket, resolve, building, uniqueness, moduleOwner;
};
// Original instruction spans contain only image-relative operands. The profile
// SHA gate is separate, and these checks also reject changed loaded dependencies.
constexpr Sites Ubisoft{0x24a8cd8, 0x62d5060,
    {0xe55f10, 0x2f4, "6a5299a8608740397e610238f4bf92a3ae9b6c785fb8828e3f3e37b3a933e669"},
    {0xe55f0b, 5, "992cf51486f901aa1aa7d1f63e18c150c9156166e08e0b9e59cc3faf98177329"},
    {0x24a8c30, 0x151, "7bbd4c0dad2968bedcef507a92230a47a0813c26bd750f47101fb5f67b6bfc72"},
    {0xe55e40, 0xc7, "a2e86c29c1dd7f104e3f3b6ad732e9a871fd22c045b43a470435a983e61c1c0f"},
    {0xe54c50, 0x92, "82e7450d34cdf85692b2016d3d73112d41864d44a8cd2ffbb603b17f24eb967b"},
    {0xe62e50, 0x98, "5cd75831fe7a136aa5b48fa7a9a8b4280dfbd58c4da75e5f0329ba63739bccf0"},
    {0xade000, 0x25e, "e14ccca6a375405b0ed647cd05ba6bbcfa0841732e97412afe01aecbe871343f"},
    {0x2007ce0, 0xfd, "e39619fcebd7ceed1a90526639f447f897e80cb3ed1e660a33e97a337c27bb70"},
    {0x2007ee0, 0xfd, "cf1626da7b85cc354ec6effe9012392563c6bf981a61afee3b3cc8647dadfdca"},
    {0x2008be0, 0xfd, "747f7bd9fcc3fe785c332c39db108625a7326778dd9d84a5c5cd66d878816cc9"}};
constexpr Sites Steam{0x24ac648, 0x62da330,
    {0xe598b0, 0x2f4, "923df9b46c34a87a90a2462c400918e97c6ce56e288373cfa5d649f3a8f78fe1"},
    {0xe598ab, 5, "992cf51486f901aa1aa7d1f63e18c150c9156166e08e0b9e59cc3faf98177329"},
    {0x24ac5a0, 0x151, "bbd393b892043088e2f52925daac75d790aa9d51b8bfdcaf8acf9a1c48a8a864"},
    {0xe597e0, 0xc7, "351b7dfad94275d66926d0fd78b85511a7c806e5f617e93428f7f8a914ca9149"},
    {0xe585f0, 0x92, "82e7450d34cdf85692b2016d3d73112d41864d44a8cd2ffbb603b17f24eb967b"},
    {0xe667f0, 0x98, "5cd75831fe7a136aa5b48fa7a9a8b4280dfbd58c4da75e5f0329ba63739bccf0"},
    {0xae19a0, 0x25e, "b1fa1f00a720e1afaf3297759eb003a8e52f0f5bb1c29056b20740a7407b42d1"},
    {0x200b690, 0xfd, "0612a77eec2803dd34fa0c6c2c2ffda3d700a7f057b42e83bd7d54bc346dc812"},
    {0x200b890, 0xfd, "d8c88e399ddeafc589fa30d2e9eb6aca55cc129485c9c90e7133c05d90a6c52d"},
    {0x200c590, 0xfd, "a134a06cf5b28e0074f60a1eebed4578645369c366bf285abadf392977e32f90"}};

bool Matches(BCRYPT_ALG_HANDLE alg, unsigned char* base, const CheckedSpan& span) noexcept {
    unsigned char hash[32]{};
    if (BCryptHash(alg, nullptr, 0, base + span.rva, span.size, hash, sizeof hash) < 0) return false;
    constexpr char hex[] = "0123456789abcdef";
    for (size_t i = 0; i < sizeof hash; ++i)
        if (span.sha256[2*i] != hex[hash[i] >> 4] || span.sha256[2*i+1] != hex[hash[i] & 15]) return false;
    return true;
}
}

uint64_t module_parent::FindAreaParent(const Services& api, uint32_t module, uint16_t area, uint16_t participant) {
    if (!area || participant > 0xa8) return 0;
    const auto* asset = Asset(api, module);
    const auto* building = asset ? api.building(asset) : nullptr;
    constexpr uint16_t buildingModule = 6, mod1 = 18;
    if (!building || Read<uint16_t>(building, fields::BuildingAsset::buildingType.offset) != buildingModule) return 0;
    const auto family = Read<uint16_t>(building, fields::BuildingAsset::moduleParentType.offset);
    if (family < mod1 || family >= module_parent::typeCount.load(std::memory_order_acquire)) return 0;

    const auto* registry = api.handler(participant);
    if (!registry) return 0;
    Reference record{};
    api.lookupArea(registry, &record, family, area);
    const auto identity = record.identity;
    if (!identity || uint16_t(identity >> 32) != area || record.cached) return 0;
    if (!api.resolve(&record) || !record.cached || record.identity != identity) return 0;
    const auto* object = record.cached;
    if (Read<uint64_t>(object, fields::GameObject::identity.offset) != identity || Read<uint16_t>(object, fields::GameObject::participant.offset) != participant) return 0;

    const auto* main = Asset(api, Read<uint32_t>(object, fields::GameObject::guid.offset));
    if (!main) return 0;
    struct UniqueEntry { uint16_t type, scope; };
    static_assert(sizeof(UniqueEntry) == 4 && offsetof(UniqueEntry, type) == fields::UniqueEntry::type.offset
        && offsetof(UniqueEntry, scope) == fields::UniqueEntry::scope.offset);
    bool areaUnique = false;
    const auto unique = AssetVector<UniqueEntry>(api.uniqueness(main),
        fields::BuildingUnique::begin.offset, fields::BuildingUnique::end.offset);
    for (size_t i = 0; i < unique.size(); i += sizeof(UniqueEntry)) {
        const auto entry = Read<UniqueEntry>(unique.data(), i);
        if (entry.type == family && entry.scope == 1) { areaUnique = true; break; }
    }
    if (!areaUnique) return 0;
    // A reused Mod value alone cannot identify a building's module family.
    const auto options = AssetVector<uint32_t>(api.moduleOwner(main),
        fields::ModuleOwner::optionsBegin.offset, fields::ModuleOwner::optionsEnd.offset);
    for (size_t i = 0; i < options.size(); i += sizeof(uint32_t)) {
        if (Read<uint32_t>(options.data(), i) != module) continue;
        using ObjectProperty = const void* (*)(const void*, uint16_t, uint8_t);
        const auto fn = Read<ObjectProperty>(Read<const void*>(object, fields::GameObject::vtable.offset), fields::GameObjectVtable::property.offset);
        return fn(object, 0x123, 1) ? identity : 0;
    }
    return 0;
}

void ReserveModuleParentSites(HookRegistry& reserved, unsigned char* base, bool steam) {
    reserved.reserve(base + (steam ? Steam : Ubisoft).entry.rva);
}

bool PrepareModuleParent(bool steam, unsigned char* image) noexcept {
    hook = {};
    if (!image) return false;
    const auto& p = steam ? Steam : Ubisoft;
    BCRYPT_ALG_HANDLE alg{};
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) return false;
    const bool valid = Matches(alg, image, p.entry) && Matches(alg, image, p.beforeEntry)
        && Matches(alg, image, p.caller) && Matches(alg, image, p.handler) && Matches(alg, image, p.area)
        && Matches(alg, image, p.bucket) && Matches(alg, image, p.resolve) && Matches(alg, image, p.building)
        && Matches(alg, image, p.uniqueness) && Matches(alg, image, p.moduleOwner);
    if (BCryptCloseAlgorithmProvider(alg, 0) < 0 || !valid) return false;
    services = {image + p.managerCell, reinterpret_cast<Services::Property>(image + p.building.rva),
        reinterpret_cast<Services::Property>(image + p.uniqueness.rva),
        reinterpret_cast<Services::Property>(image + p.moduleOwner.rva),
        reinterpret_cast<decltype(Services::handler)>(image + p.handler.rva),
        reinterpret_cast<decltype(Services::lookupArea)>(image + p.area.rva),
        reinterpret_cast<decltype(Services::resolve)>(image + p.resolve.rva)};
    menuReturn = reinterpret_cast<uintptr_t>(image + p.menuCall + 5);
    hook = {"construction.module-parent", image + p.entry.rva,
        reinterpret_cast<void*>(&FindParent), reinterpret_cast<void**>(&original)};
    return true;
}

std::span<const HookSpec> ModuleParentHooks() noexcept {
    return hook.target ? std::span<const HookSpec>(&hook, 1) : std::span<const HookSpec>{};
}
}
