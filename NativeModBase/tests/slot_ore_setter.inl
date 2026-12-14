// Private offline world. The executable's TLS slot must point inside the
// test's own reserved array before the original code can enter its scope.
__declspec(thread) unsigned char reservedTls[0x2000]{};
std::array<unsigned char, 0x120> scope{};
std::array<unsigned char, 0x600> area{};
void SelectArea(Registry* bucket) {
    activeRegistry = bucket;
    Put(scope.data(), 0xe8, bucket ? bucket->prefix.data() : area.data());
}
std::array<unsigned char, 0x60> asset{};
std::array<void*, 8> names{};
std::array<void*, 4> assetMethods{}, objectMethods{};
void* assetManager = nullptr;
uint32_t missing = 0;
bool nest = false, beforeStore = false, beforePack = false;
capture::Change changeEntry{};
unsigned events = 0;

void* Context(void* value, uint16_t) {
    Put(value, 8, uint64_t{1});
    Put(value, 0x10, uint64_t{0});
    return value;
}
void* Lookup(void*, uint32_t guid) { return guid && guid != missing ? asset.data() : nullptr; }
void* Typed(void* value) { return value; }
void* None() { return nullptr; }
void* BeforeWrite() {
    if (beforeStore) {
        beforeStore = false;
        changeEntry(visitor->object, latest, variation, 0);
    }
    return nullptr;
}
void* BeforeEventPack() {
    if (beforePack) {
        beforePack = false;
        changeEntry(visitor->object, latest, variation, 0);
    }
    return nullptr;
}
void Extents(void* result) {
    std::memset(static_cast<unsigned char*>(result) + 0x80, 0, 16);
}
void OnChange(void*, const void* payload) {
    ++events;
    CHECK(Get<uint64_t>(payload, 8) == visitor->key.oid);
    CHECK(Get<uint32_t>(payload, 4) == Get<uint32_t>(visitor->object, 8));
    if (nest) {
        nest = false;
        changeEntry(visitor->object, latest, variation, 0);
    }
}
bool InstallFixtureGlobal(const nmb_test::OfflineImage& image, size_t rva, void* value) {
    if (!image.Contains(rva, 8) || Get<uint64_t>(image.base, rva)) return false;
    DWORD old = 0, ignored = 0;
    if (!VirtualProtect(image.base + rva, 8, PAGE_READWRITE, &old)) return false;
    Put(image.base, rva, value);
    return VirtualProtect(image.base + rva, 8, old, &ignored) != FALSE;
}
alignas(16) std::array<uint8_t, 0x20> changeSubscriber{};

capture::Selection Select(void* object, capture::Origin origin, uint32_t guid,
                          uint32_t variant, uint8_t flag) noexcept {
    auto& v = *visitor;
    if (v.object != object || Get<uint16_t>(object, 0xe) != 4) return {};
    const auto id = Get<uint64_t>(object, 0x28);
    if (activeRegistry) {
        const auto key = registry::bindingFor(v.session.get(), object);
        if (!key.incarnation) return {};
        v.key = key;
    }
    if (id != v.key.oid) return {};
    if (origin == capture::Origin::Other) return {v.session, {v.key, guid}, v.verifiedEdit};
    ++v.changes;
    CHECK(origin == capture::Origin::Existing || origin == capture::Origin::First);
    CHECK(guid == v.allocation && variant == variation && flag == 0);
    const auto selected = v.session->materialize(v.key, guid, origin == capture::Origin::First,
        Get<uint32_t>(object, 8), [&](uint32_t id) { return v.available && id != missing; });
    CHECK(selected);
    if (!selected) return {};
    return {v.session, *selected};
}

bool SetupSetterEnvironment(const nmb_test::OfflineImage& image, bool steam, void* object) {
    const auto tls = *reinterpret_cast<uintptr_t*>(__readgsqword(0x58));
    const auto start = reinterpret_cast<uintptr_t>(reservedTls);
    if (tls + 0x1570 < start || tls + 0x15b0 > start + sizeof reservedTls) return false;
    Put(reservedTls, tls + 0x15a8 - start, scope.data());
    Put(scope.data(), 0xe8, area.data());
    Put(asset.data(), 0x18, names.data());
    Put(asset.data(), 0x20, names.data() + names.size());
    objectMethods[3] = reinterpret_cast<void*>(None);
    Put(object, 0, objectMethods.data());
    assetMethods[3] = reinterpret_cast<void*>(Lookup);
    assetManager = assetMethods.data();
    const auto address = steam ? 0x62da330 : 0x62d5060;
    if (!image.Contains(address, 8) || Get<uint64_t>(image.base, address) ||
        Get<uint64_t>(image.base, steam ? 0x62d5bd8 : 0x62d0908) ||
        Get<uint8_t>(image.base, steam ? 0x62bc2b0 : 0x62b6fc8)) return false;
    DWORD old = 0, ignored = 0;
    if (!VirtualProtect(image.base + address, 8, PAGE_READWRITE, &old)) return false;
    Put(image.base, address, &assetManager);
    if (!VirtualProtect(image.base + address, 8, old, &ignored)) return false;
    // Substitute world/asset services only. Both native function bodies,
    // the store, rejection paths, event packing and dispatch remain intact.
    constexpr size_t noWorld[][2]{
        {0xc19bb0,0xc1d550}, {0xca3620,0xca6fc0}, {0x22c67e0,0x22ca190},
        {0x20091e0,0x200cb90}, {0xc0bd60,0xc0f700}, {0xc08cf0,0xc0c690},
        {0xe549d0,0xe58370},
        // Run the real bucket locator. Downstream property indexes are
        // still fixture services and receive the selected bucket.
        {0xc21080,0xc24a20}, {0xc20e00,0xc247a0},
        {0xc0bed0,0xc0f870}, {0xc08c20,0xc0c5c0},
        {0x1279f0,0x128970}
    };
    for (auto& site : noWorld)
        if (!InstallTestThunk(image, site[steam], None)) return false;
    if (!InstallTestThunk(image, steam ? 0x25fd30 : 0x25ca40, Context) ||
        !InstallTestThunk(image, steam ? 0x200fb90 : 0x200c1e0, Typed) ||
        !InstallTestThunk(image, steam ? 0xca6af0 : 0xca3150, Extents) ||
        !InstallTestThunk(image, steam ? 0xc1ddb0 : 0xc1a410, BeforeWrite) ||
        !InstallTestThunk(image, steam ? 0xc18810 : 0xc14e70, BeforeEventPack) ||
        !image.Contains(steam ? 0x62c2a48 : 0x62bd778, 16)) return false;
    // Keep the shared descriptor copy intact. Different native events
    // use different input vectors and incompatible callback signatures.
    Put(changeSubscriber.data(), 0x18, &OnChange);
    const size_t list = steam ? 0x62c2a48 : 0x62bd778;
    if (!InstallFixtureGlobal(image, list, changeSubscriber.data()) ||
        !InstallFixtureGlobal(image, list + 8, changeSubscriber.data() + changeSubscriber.size())) return false;
    return true;
}

uint64_t testEpoch{};
bool SetupSetter(const nmb_test::OfflineImage& image, bool steam, void* object) {
    if (!SetupSetterEnvironment(image, steam, object)) return false;
    nmb::HookRegistry registry;
    const auto sites = steam ? capture::Steam : capture::Ubisoft;
    nmb::HookRegistry shortImage;
    CHECK(!capture::Prepare({image.base, sites.store + 19}, steam, Select, shortImage));
    CHECK(!archive::Prepare({image.base, 0x100}, steam, shortImage));
    CHECK(!registry::Prepare({image.base, 0x100}, steam, shortImage));
    CHECK(!registry::Prepare({image.base, image.size}, !steam, shortImage));
    CHECK(shortImage.hooks().empty());
    nmb::HookRegistry stores;
    CHECK(nmb::slot_ore::world::Prepare({image.base,image.size},steam,stores,
        +[] { return testEpoch; }, nullptr, false));
    CHECK(stores.hooks().size() == 3);
    changeEntry = reinterpret_cast<capture::Change>(image.base + sites.change);
    if (!nmb::slot_ore::world::Prepare({image.base,image.size},steam,registry,
        +[] { return testEpoch; }, +[](uint32_t, uint32_t guid) { return guid && guid != missing; })) return false;
    capture::resolve = Select;
    archive::snapshot = nullptr;
    archive::restore = nullptr;
    if (registry.hooks().size() != 10 || MH_Initialize() != MH_OK ||
        !registry.create_all([](const nmb::HookSpec& spec) {
            if (MH_CreateHook(spec.target, spec.detour, spec.original) != MH_OK) return false;
            const auto code = static_cast<unsigned char*>(*spec.original);
            const size_t n = !std::strcmp(spec.id, "slot.serializer") ? 7 :
                !std::strcmp(spec.id, "slot.bind") ? 6 : !std::strcmp(spec.id, "slot.flush") ? 8 : 5;
            return !std::memcmp(code, spec.target, n) && code[n] == 0xff && code[n + 1] == 0x25 &&
                Get<void*>(code, n + 6) == static_cast<unsigned char*>(spec.target) + n;
        })) return false;
    for (const auto& hook : registry.hooks())
        if (MH_QueueEnableHook(hook.target) != MH_OK) return false;
    if (MH_ApplyQueued() != MH_OK) return false;
    for (const auto& hook : registry.hooks()) {
        nmb::HookPatch patch{hook};
        nmb::PatchBytes live{};
        CHECK(NmbMinHookGetPatch(hook.target, &patch.address, patch.expected.data(),
            patch.expected.size(), &patch.size));
        CHECK(patch.address == hook.target && patch.size == 5);
        CHECK(nmb::read_patch(patch, live) == nmb::PatchIntegrity::matching);
    }
    if (failed) return false;
    nmb::deliveryEnabled.store(true);
    return true;
}
