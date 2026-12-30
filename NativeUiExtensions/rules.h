#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Decisions without any access to the game, so that tests can cover them.
namespace ui {
// New CompareOperator values. Vanilla only knows 0 to 5.
enum { Exists = 10, Missing = 11 };
enum { Boolean = 0, Integer = 1, Float = 2, Integer64 = 3 }; // the last one only for asset fields, there it holds a time
inline constexpr double FloatLimit = 16777216.0; // 2^24, integers above lose digits in a float

template<class C> std::basic_string_view<C> trim(std::basic_string_view<C> text) {
    auto space = [](C c) { return c == ' ' || (c >= '\t' && c <= '\r'); };
    while (!text.empty() && space(text.front())) text.remove_prefix(1);
    while (!text.empty() && space(text.back())) text.remove_suffix(1);
    return text;
}

// Position of " vs " outside of all [ ] of a condition.
inline bool comparesTwo(std::string_view condition) {
    int depth = 0;
    for (size_t i = 0; i < condition.size(); ++i) {
        if (condition[i] == '[') ++depth;
        else if (condition[i] == ']') --depth;
        else if (!depth && condition.compare(i, 4, " vs ") == 0) return true;
    }
    return false;
}

template<class T> bool compare(int operation, T left, T right) {
    switch (operation) {
    case 0: return left == right;
    case 1: return left != right;
    case 2: return left < right;
    case 3: return left <= right;
    case 4: return left >= right;
    case 5: return left > right;
    }
    return false;
}

// The whole text must be a number. Vanilla accepts a numeric prefix.
inline std::optional<double> number(std::wstring_view text) {
    text = trim(text);
    if (text.empty() || text.size() > 63 || text.find_first_not_of(L"0123456789+-.eE") != text.npos) return {};
    wchar_t buffer[64];
    std::copy(text.begin(), text.end(), buffer);
    buffer[text.size()] = 0;
    wchar_t* end{};
    const double value = std::wcstod(buffer, &end);
    if (end != buffer + text.size() || !std::isfinite(value)) return {};
    return value;
}

inline std::optional<bool> truth(std::wstring_view text) {
    text = trim(text);
    if (text == L"true" || text == L"True") return true;
    if (text == L"false" || text == L"False") return false;
    if (const auto value = number(text)) return *value != 0;
    return {};
}

// "<left> vs <right>" as already evaluated by the game. No result means: do
// not show the element, like an unusable value in Vanilla.
inline bool compareTwo(std::wstring_view text, int resultType, int operation) {
    const auto split = text.find(L" vs ");
    // An empty value on one side leaves no usable separator or an empty part.
    if (split == text.npos) return false;
    const auto left = text.substr(0, split), right = text.substr(split + 4);
    if (resultType == Boolean) {
        const auto a = truth(left), b = truth(right);
        return a && b && compare<int>(operation, *a, *b);
    }
    const auto a = number(left), b = number(right);
    if (!a || !b) return false;
    if (resultType == Integer) return compare(operation, std::trunc(*a), std::trunc(*b));
    // Same precision as the game, otherwise 0.1 from two sources can differ.
    if (resultType == Float) return compare(operation, static_cast<float>(*a), static_cast<float>(*b));
    return false;
}

// Exact value of an argument that a float cannot hold.
inline std::optional<double> largeInteger(std::wstring_view text) {
    if (text.size() < 8) return {};
    const auto value = number(text);
    if (!value || std::trunc(*value) != *value || std::fabs(*value) < FloatLimit || std::fabs(*value) > 9007199254740992.0) return {};
    return value;
}

struct MapEntry { float validFrom; uint32_t asset; };
static_assert(sizeof(MapEntry) == 8);

// The table must still describe exactly these entries.
inline bool describes(const std::vector<double>& exact, const MapEntry* entries, size_t count) {
    if (exact.size() != count) return false;
    for (size_t i = 0; i < count; ++i) if (static_cast<float>(exact[i]) != entries[i].validFrom) return false;
    return true;
}
// Vanilla order: the first entry always matches, a later one ends the search
// as soon as its ValidFrom is above the value.
inline uint32_t findAsset(const std::vector<double>& exact, const MapEntry* entries, double value) {
    uint32_t asset = 0;
    for (size_t i = 0; i < exact.size() && (i == 0 || value >= exact[i]); ++i) asset = entries[i].asset;
    return asset;
}

// New words behind [AssetData(guid) ...], with the field each one reads.
// Same order as propertyGetter in sites.h
enum class Property {
    Standard, Culture, ModuleOwner, Upgradable, Attackable, Attacker, Craftable, ShipMaintenance, Walking,
    Cost, Item, ItemAction, ItemContainer, Factory7, FactoryBase, FreeAreaProductivity, Product, Residence7 };
struct AssetWord { uint32_t hash; Property property; uint32_t offset; int type; };
constexpr uint32_t crc32(std::string_view text) {
    uint32_t crc = ~0u;
    for (const char c : text) {
        crc ^= static_cast<uint8_t>(c);
        for (int i = 0; i < 8; ++i) crc = (crc >> 1) ^ (crc & 1 ? 0xEDB88320u : 0);
    }
    return ~crc;
}
static_assert(crc32("Guid") == 0x8B5D608C); // the game compares this value
inline constexpr AssetWord assetWords[]{
    {crc32("AttackRange"), Property::Attacker, 0x20, Float},
    {crc32("LineOfSightRange"), Property::Attacker, 0x28, Float},
    {crc32("BaseDamage"), Property::Attacker, 0x14, Integer},
    {crc32("ReloadTime"), Property::Attacker, 0x18, Integer},
    {crc32("AccuracyBase"), Property::Attacker, 0x7C, Float},
    {crc32("MaximumHitPoints"), Property::Attackable, 0x14, Integer},
    {crc32("MoralePower"), Property::Attackable, 0x48, Integer},
    {crc32("SelfHealPerHealTick"), Property::Attackable, 0xA0, Float},
    {crc32("ForwardSpeed"), Property::Walking, 0x60, Float},
    {crc32("Maintenance"), Property::ShipMaintenance, 0x10, Integer},
    {crc32("SlotCount"), Property::ItemContainer, 0x2C, Integer},
    {crc32("StackLimit"), Property::ItemContainer, 0x34, Integer},
    {crc32("SocketCount"), Property::ItemContainer, 0x10, Integer},
    {crc32("MaxStackSize"), Property::Item, 0x14, Integer},
    {crc32("TransferBlocked"), Property::Item, 0x38, Boolean},
    {crc32("ItemSet"), Property::Item, 0x20, Integer},
    {crc32("TradePrice"), Property::Item, 0x24, Integer},
    {crc32("ItemFilterCategory"), Property::Item, 0x4C, Integer},
    {crc32("ActionDistance"), Property::ItemAction, 0x1C, Float},
    {crc32("ActionCooldown"), Property::ItemAction, 0x30, Integer64},
    {crc32("Charges"), Property::ItemAction, 0x3C, Integer},
    {crc32("ActionDuration"), Property::ItemAction, 0x40, Integer64},
    {crc32("ActiveBuff"), Property::ItemAction, 0x48, Integer},
    {crc32("CycleTime"), Property::FactoryBase, 0x40, Integer},
    {crc32("NeededFertility"), Property::Factory7, 0x10, Integer},
    {crc32("InfluenceRadius"), Property::FreeAreaProductivity, 0x10, Float},
    {crc32("MaxWorkerAmount"), Property::FreeAreaProductivity, 0x28, Integer},
    {crc32("ModuleBuildRadius"), Property::ModuleOwner, 0x80, Integer},
    {crc32("Attractiveness"), Property::Culture, 0x10, Integer},
    {crc32("InfluenceCostPoints"), Property::Cost, 0x30, Integer},
    {crc32("NextGUID"), Property::Upgradable, 0x10, Integer},
    {crc32("ResidentMax"), Property::Residence7, 0x18, Integer},
    {crc32("PopulationLevel7"), Property::Residence7, 0x14, Integer},
    {crc32("BasePrice"), Property::Product, 0x20, Integer},
    {crc32("CivLevel"), Property::Product, 0x24, Integer},
    {crc32("ProductCategory"), Property::Product, 0x18, Integer},
    {crc32("CraftingTime"), Property::Craftable, 0x10, Integer64},
    {crc32("InfoDescription"), Property::Standard, 0x30, Integer}};
inline const AssetWord* assetWord(uint32_t hash) {
    for (const AssetWord& word : assetWords) if (word.hash == hash) return &word;
    return nullptr;
}
// Text of the value. The game would write a float as 55.000000.
inline std::wstring fieldText(const void* value, int type) {
    if (type == Boolean) return *static_cast<const uint8_t*>(value) ? L"true" : L"false";
    wchar_t text[32];
    if (type == Integer64) std::swprintf(text, 32, L"%lld", static_cast<long long>(*static_cast<const int64_t*>(value)));
    else if (type == Integer) std::swprintf(text, 32, L"%d", *static_cast<const int32_t*>(value));
    else std::swprintf(text, 32, L"%.7g", static_cast<double>(*static_cast<const float*>(value)));
    return text;
}

struct Ship { uint64_t id; void* object; uint16_t task, armed, extra, unused; };
static_assert(sizeof(Ship) == 24);
struct View {
    int filter = 0; // all, trade ships, military ships
    int order = 0;  // game order, ship type, name
    void next(bool changeOrder) { int& value = changeOrder ? order : filter; value = (value + 1) % 3; }
    bool standard() const { return !filter && !order; }
    // Text shown on the selected tab. Two vanilla texts, the others are in the mod.
    uint32_t label() const {
        static constexpr uint32_t text[3][3]{{0, 1500006160, 1500006161}, {24938, 1500006162, 1500006163}, {24937, 1500006164, 1500006165}};
        return text[filter][order];
    }
};
// Number of ships that stay. Their order does not change.
inline size_t keepArmed(Ship* ships, size_t count, int filter) {
    if (!filter) return count;
    return static_cast<size_t>(std::stable_partition(ships, ships + count,
        [=](const Ship& ship) { return ship.armed == filter - 1; }) - ships);
}
}
