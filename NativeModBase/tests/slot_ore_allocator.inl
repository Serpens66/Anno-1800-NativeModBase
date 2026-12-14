// The original allocator owns grouping, entitlement and processed-set
// tests, weight arithmetic, partner lookup, assignment and ledger writes.
// Supply one candidate through its actual visitor and synthetic rule data.
using VisitOne = bool(*)(void*, void*);
VisitOne visitOne{};
std::array<uint8_t, 0x300> rules{};
std::array<uint8_t, 0x180> setup{}, entitlement{}, islands{};
uint32_t enabled[] = {1900000031, 1900000032};
uint32_t weights[][6] = {
    {1900000032, 0, latest, 1, 0, 0},
    {1900000029, 1900000031, original, 3, 0, 0}
};
void* Islands() { return islands.data(); }
void* RuleSet() { return rules.data(); }
void OneCandidate(void*, uint32_t property, uint8_t* callback) {
    CHECK(property == 0x161 && Get<void*>(callback, 8) == visitor->manager);
    std::array<void*, 22> methods{};
    methods[21] = reinterpret_cast<void*>(Area);
    void* wrapped[]{methods.data(), visitor->object};
    CHECK(visitOne(callback + 8, wrapped));
}
void AllocatedPartner(void* manager, uint64_t id, uint64_t) {
    CHECK(manager == visitor->manager && id == Get<uint64_t>(visitor->object, 0x28));
    ++visitor->partners;
}
bool PrepareAllocator(const nmb_test::OfflineImage& image, bool steam) {
    const size_t address = steam ? 0x62d5b88 : 0x62d08b0;
    if (!image.Contains(address, 8) || Get<uint64_t>(image.base, address)) return false;
    Put(rules.data(), 0x298, weights + 0);
    Put(rules.data(), 0x2a0, weights + 2);
    Put(entitlement.data(), 0xe0, enabled + 0);
    Put(entitlement.data(), 0xe8, enabled + 1);
    Put(setup.data(), 0x30, entitlement.data());
    Put(setup.data(), 0x38, islands.data());
    DWORD old = 0, ignored = 0;
    if (!VirtualProtect(image.base + address, 8, PAGE_READWRITE, &old)) return false;
    Put(image.base, address, setup.data() + 8);
    if (!VirtualProtect(image.base + address, 8, old, &ignored)) return false;
    visitOne = reinterpret_cast<VisitOne>(image.base + (steam ? 0x270920 : 0x26d630));
    return InstallTestThunk(image, steam ? 0x232620 : 0x22f230, Islands) &&
        InstallTestThunk(image, steam ? 0x231c50 : 0x22e860, Islands) &&
        InstallTestThunk(image, steam ? 0x2667e0 : 0x2634f0, Islands) &&
        InstallTestThunk(image, steam ? 0x88b5e0 : 0x887c90, OneCandidate) &&
        InstallTestThunk(image, steam ? 0x2010390 : 0x200c9e0, RuleSet) &&
        InstallTestThunk(image, steam ? 0x26d0e0 : 0x269df0, AllocatedPartner) &&
        InstallTestThunk(image, steam ? 0x2b2650 : 0x2af360, None);
}
void CheckAllocation(Manager& manager) {
    CHECK(Get<uint64_t>(manager.ledgerMap(), 0x10) == 1);
    CHECK(Get<uint64_t>(manager.processed(), 0x10) == 1);
    if (failed) return;
    auto* entry = Get<void*>(Get<void*>(manager.ledgerMap(), 8), 0);
    auto* processed = Get<void*>(Get<void*>(manager.processed(), 8), 0);
    CHECK(Get<uint64_t>(entry, 0x10) == oid && Get<uint32_t>(entry, 0x18) == original);
    CHECK(Get<uint32_t>(processed, 0x10) == enabled[0]);
}
