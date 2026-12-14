// Run the actual FinishLoading and Init before the separate recorder
// test substitutes Init. The world enumerator supplies just one component.
constexpr uint32_t descriptorId = 180025;
uint32_t ContextId(void* sessionContext, uint8_t flag) {
    CHECK(flag == 1);
    return Get<uint32_t>(sessionContext, 8);
}
bool NoRoleTest(void*) { return false; }
constexpr LoadKey restoredEntry{{22, 23, 24}, 25, descriptorId};
PendingLoad* pendingLoad{};
unsigned enumerations = 0;
std::optional<registry::Scope> restoredScope;
#include "slot_ore_publication.inl"
#include "slot_ore_worker.inl"
void EnumerateManager(void* selected, void* closure) {
    CHECK(MatchesFront() && selected == world.data() && visitor->manager == readManager);
    if (failed) return;
    ++enumerations;
    visitor->session = pendingLoad->enter(restoredEntry);
    CHECK(visitor->session);
    if (!visitor->session) return;
    if (activeRegistry) {
        auto* storage = activeRegistry->storage.data();
        restoredScope.emplace(storage, visitor->session);
        CHECK(*restoredScope);
        std::thread worker([&] { activeRegistry->bind(storage, visitor->object); });
        worker.join();
        CHECK(activeRegistry->effective() == visitor->object);
        CHECK(!visitor->key.incarnation); // Resolved only at the setter.
    } else {
        visitor->key = visitor->session->bind(oid); // Observation-only fixture.
    }
    auto* functions = Get<void*>(closure, 0);
    using Invoke = void(*)(void*, void**);
    const auto invoke = Get<Invoke>(functions, 0x10);
    auto* component = visitor->manager;
    invoke(closure, &component);
}


void WorldHandoff(const nmb_test::OfflineImage& image, bool steam, Manager& manager,
                  PendingLoad& handoff, bool observeOnly = false) {
    const auto finish = reinterpret_cast<Close>(image.base + (steam ? 0x731270 : 0x72d9b0));
    const auto tls = *reinterpret_cast<uintptr_t*>(__readgsqword(0x58));
    const auto start = reinterpret_cast<uintptr_t>(reservedTls);
    CHECK(tls + 0x1568 >= start && tls + 0x15b0 <= start + sizeof reservedTls);
    CHECK(!Get<uint64_t>(image.base, steam ? 0x62bc230 : 0x62b6f50));
    if (failed) return;
    auto* local = reservedTls + (tls + 0x1568 - start);
    CHECK(!Get<void*>(local, 0x18) && !Get<void*>(local, 0));
    if (failed) return;
    alignas(16) static std::array<uint8_t, 0x440> meta{}, auxiliary{};
    alignas(16) static std::array<uint8_t, 0xa0> index{}, object{};
    static void* sentinel = &sentinel;
    static std::array<void*, 42> lists{};
    for (size_t i = 0; i < lists.size(); i += 2) lists[i] = &sentinel;
    static std::array<void*, 25> componentMethods{};
    componentMethods[24] = image.base + (steam ? 0x26b7a0 : 0x2684b0);
    Put(manager.data.data(), 0, componentMethods.data());
    Put(manager.data.data(), 0x48, lists.data());
    static std::array<void*, 55> worldMethods{};
    worldMethods[24] = image.base + (steam ? 0x88fe50 : 0x88c500);
    worldMethods[54] = reinterpret_cast<void*>(EnumerateManager);
    Put(world.data(), 0, worldMethods.data());
    Put(world.data(), 0x128, &sentinel);
    Put(index.data(), 0x10, descriptorId);
    Put(index.data(), 0x14, uint16_t{1});
    static void* bucket[]{index.data(), index.data()};
    Put(meta.data(), 0x408, bucket + 0);
    Put(meta.data(), 0x3f8, &sentinel);
    Put(meta.data(), 0x50, sessionContext.data());
    Put(auxiliary.data(), 0x40, &sentinel);
    CHECK(InstallFixtureGlobal(image, steam ? 0x62bc260 : 0x62b6f80, meta.data() + 8));
    CHECK(InstallFixtureGlobal(image, steam ? 0x62d5c58 : 0x62d0988, auxiliary.data() + 8));
    CHECK(InstallTestThunk(image, steam ? 0x894470 : 0x890b20, None));
    if (failed) return;
    Put(object.data(), 0, objectMethods.data());
    Put(object.data(), 8, 614u);
    Put(object.data(), 0xe, uint16_t{4});
    Put(object.data(), 0x28, oid);
    Put(object.data(), 0x38, variation);
    Put(entitlement.data(), 0xe8, enabled + 1);
    std::optional<Registry> restored;
    struct ResetRegistry {
        ~ResetRegistry() {
            restoredScope.reset();
            SelectArea(nullptr);
        }
    } resetRegistry;
    if (!observeOnly) {
        restored.emplace(image, steam, reinterpret_cast<MapInit>(image.base + 0x0d2d80),
                         reinterpret_cast<MapFree>(image.base + 0x073ac0));
        SelectArea(&*restored);
    }
    pendingLoad = &handoff;
    Visitor state{{}, {}, manager.data.data(), object.data()};
    visitor = &state;
    for (unsigned pass = 0; pass < 4; ++pass) {
        Put(loader.data(), 0x4c, 13u);
        Put(sessionContext.data(), 8, pass == 0 ? descriptorId + 1 : descriptorId);
        Put(sessionContext.data(), 0x20, pass == 1 ? 7u : 3u);
        Put(sessionContext.data(), 0x208, pass == 2 ? nullptr : world.data());
        CHECK(Guard(finish, loader.data()));
        if (failed) { std::printf("Init fault %x pass %u\n", fault, pass); return; }
        CHECK(Get<uint32_t>(loader.data(), 0x4c) == 14);
        CHECK(!Get<void*>(local, 0x18) && !Get<void*>(local, 0));
        CHECK(enumerations == (pass == 3 ? 1u : 0u));
        CHECK(Get<uint32_t>(object.data(), 8) == (pass == 3 ? (observeOnly ? original : modOre) : 614u));
        CHECK(!state.session || !state.session->freeze(restoredEntry.owner));
    }
    CHECK(state.key.incarnation);
    CHECK(state.changes == (observeOnly ? 0u : 1u) && state.partners == 1);
    CheckAllocation(manager);
    if (failed || !state.session) return;
    PublishWorld(image, steam, handoff, meta.data(), sessionContext.data(), world.data(),
                 loader.data(), descriptor.data(), entry.data());
    if (failed) return;
    CHECK(state.session->freeze(restoredEntry.owner) == (observeOnly ? Choices{} : Choices({{oid, {original, modOre}}})));
    CHECK(Guard(changeEntry, object.data(), latest, variation, uint8_t{0}));
    const auto allocate = reinterpret_cast<Close>(image.base + (steam ? 0x26ffe0 : 0x26ccf0));
    Put(entitlement.data(), 0xe8, enabled + 2);
    CHECK(Guard(allocate, manager.data.data()));
    CHECK(state.changes == (observeOnly ? 0u : 2u) && state.partners == 2);
    CHECK(Get<uint32_t>(object.data(), 8) == (observeOnly ? original : latest));
    CHECK(state.session->freeze(restoredEntry.owner) == (observeOnly ? Choices{} : Choices({{oid, {original, latest}}})));
    CheckAllocation(manager);
    state.session->retire();
    pendingLoad = nullptr;
    readManager = nullptr;
    visitor = nullptr;
    Put(manager.data.data(), 0, uintptr_t{0});
    Put(manager.data.data(), 0x48, uintptr_t{0});
}
