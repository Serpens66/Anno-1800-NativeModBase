// The original property readers run against the game's inline container
// layout. Asset lookup and geometry are fixture services.
namespace asset_test {
using namespace nmb::slot_ore::assets;
struct Data {
    alignas(16) uint8_t asset[0x40]{}, variants[0x30]{}, slot[0x20]{}, relation[0x20]{};
    const wchar_t* name{};
    uint64_t padding{};
    void init(const wchar_t* value, int16_t type) {
        name = value;
        Put(asset, 8, uint16_t{0x159});
        Put(asset, 10, uint16_t{0x129});
        Put(asset, 12, uint16_t{0x123});
        Put(asset, 0x10, variants + 0);
        Put(asset, 0x18, slot + 0);
        Put(asset, 0x20, relation + 0);
        Put(asset, 0x28, uint64_t{3});
        Put(variants, 0x18, &name);
        Put(variants, 0x20, &name + 1);
        Put(slot, 0x12, type);
    }
};
Data sourceAsset, targetAsset;
unsigned creates{}, destroys{};
float width{}, height{};
void* resolveAsset(void*, uint32_t guid) {
    return guid == 614 ? sourceAsset.asset : guid == modOre ? targetAsset.asset : nullptr;
}
void* makeBounds(void* result, const Name* value, uint8_t mode) {
    CHECK(mode == 2);
    ++creates;
    const auto* name = value->capacity < 8 ? value->local : value->external;
    const bool target = std::wcscmp(name, targetAsset.name) == 0;
    CHECK(target || std::wcscmp(name, sourceAsset.name) == 0);
    CHECK(value->length == std::wcslen(name));
    Put(result, 0x80, -1.0f);
    Put(result, 0x84, -2.0f);
    Put(result, 0x88, target ? width : 1.0f);
    Put(result, 0x8c, target ? height : 2.0f);
    return result;
}
void dropBounds(void*) { ++destroys; }
}

void CheckOreAssets(const nmb_test::OfflineImage& image, bool steam) {
    namespace a = nmb::slot_ore::assets;
    using namespace asset_test;
    CHECK(!a::Prepare({image.base, 8}, steam));
    CHECK(!a::Prepare({image.base, image.size}, !steam));
    CHECK(a::Prepare({image.base, image.size}, steam));
    if (failed) return;
    auto api = a::services;
    void* methods[]{nullptr, nullptr, nullptr, reinterpret_cast<void*>(resolveAsset)};
    void* manager = methods;
    void* cell = &manager;
    api.managerCell = &cell;
    api.construct = makeBounds;
    api.destroy = dropBounds;
    sourceAsset.init(L"map", 1);
    targetAsset.init(L"modded-resource-name", 20);
    width = 1.9f;
    height = 2.4f;
    CHECK(!api.concrete(api.lookup(614)) && api.concrete(api.lookup(modOre)));
    CHECK(!api.compatible(614, 0) && !api.compatible(614, latest));
    CHECK(api.compatible(614, modOre));
    CHECK(creates == 2 && destroys == creates);
    // Vanilla 614, 1372, 1375, 1386 and 1387 share the first variation.
    const auto* previous = targetAsset.name;
    targetAsset.name = sourceAsset.name;
    CHECK(api.compatible(614, modOre) && creates == 2 && destroys == creates);
    targetAsset.name = previous;
    CHECK(api.compatible(modOre, modOre) && creates == 2 && destroys == creates);
    width = 2.0f;
    CHECK(!api.compatible(614, modOre));
    width = 1.0f;
    height = 3.0f;
    CHECK(!api.compatible(614, modOre));
    height = 2.0f;
    Put(targetAsset.relation, 0x10, 7u);
    CHECK(!api.compatible(614, modOre));
    Put(sourceAsset.relation, 0x10, 7u);
    CHECK(api.compatible(614, modOre));
    Put(sourceAsset.asset, 0x28, uint64_t{2});
    CHECK(!api.compatible(614, modOre));
    Put(targetAsset.asset, 0x28, uint64_t{2});
    CHECK(api.compatible(614, modOre));
    for (int16_t type : {int16_t{-1}, int16_t{0}, int16_t{1}, int16_t{21}}) {
        Put(targetAsset.slot, 0x12, type);
        CHECK(!api.compatible(614, modOre));
    }
    Put(targetAsset.slot, 0x12, int16_t{2});
    CHECK(api.compatible(614, modOre));
    Put(targetAsset.variants, 0x20, &targetAsset.name);
    CHECK(!api.compatible(614, modOre));
    Put(targetAsset.asset, 0x28, uint64_t{1});
    CHECK(!api.concrete(api.lookup(modOre)));
    CHECK(creates == 12 && destroys == creates);
}
