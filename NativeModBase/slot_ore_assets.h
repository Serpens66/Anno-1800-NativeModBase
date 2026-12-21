#pragma once
#include "layouts/offsets.h"

#include <cstdint>
#include <cstring>
#include <cwchar>
#include <span>
#include <emmintrin.h>

namespace nmb::slot_ore::assets {
namespace off = anno1800::game;

template<class T>
inline T read(const void* ptr, size_t offset) noexcept {
    T value;
    std::memcpy(&value, static_cast<const uint8_t*>(ptr) + offset, sizeof value);
    return value;
}

// Layout used by the game for the first variation name. The extent
// constructor copies this input synchronously into its own storage.
struct Name {
    union { wchar_t local[8]{}; const wchar_t* external; };
    size_t length{}, capacity = 7;
    explicit Name(const wchar_t* text) {
        if (!text) return;
        length = std::wcslen(text);
        if (length < 8) std::memcpy(local, text, length * sizeof(wchar_t));
        else {
            external = text;
            capacity = length;
        }
    }
};
static_assert(sizeof(Name) == 32 && offsetof(Name, local) == off::VariationName::storage.offset &&
              offsetof(Name, length) == off::VariationName::length.offset &&
              offsetof(Name, capacity) == off::VariationName::capacity.offset);
static_assert(off::VariationGeometry::lowY.offset == off::VariationGeometry::lowX.offset + sizeof(float) &&
              off::VariationGeometry::highY.offset == off::VariationGeometry::highX.offset + sizeof(float));
struct alignas(16) Geometry { uint8_t data[0x400]; };

struct Services {
    using Lookup = void*(*)(void*, uint32_t);
    using Property = void*(*)(void*);
    using Construct = void*(*)(void*, const Name*, uint8_t);
    using Destroy = void(*)(void*);
    const void* managerCell{};
    Property variants{}, slot{}, relation{};
    Construct construct{};
    Destroy destroy{};

    void* lookup(uint32_t guid) const {
        if (!managerCell || !guid) return nullptr;
        auto* manager = read<void*>(managerCell, 0);
        if (!manager) return nullptr;
        auto* table = read<void*>(manager, off::AssetManager::vtable.offset);
        const auto fn = table ? read<Lookup>(table, off::AssetManagerVtable::lookup.offset) : nullptr;
        return fn ? fn(manager, guid) : nullptr;
    }
    bool concrete(void* asset) const {
        auto* prop = asset ? slot(asset) : nullptr;
        if (!prop) return false;
        // The native list has 21 cells. XML IDs are not list indices.
        const auto type = read<int16_t>(prop, off::SlotProperty::type.offset);
        return type > 1 && type < 21;
    }
    const wchar_t* first(void* asset) const {
        auto* prop = variants(asset);
        if (!prop) return nullptr;
        const auto begin = read<uintptr_t>(prop, off::SlotVariants::begin.offset), end = read<uintptr_t>(prop, off::SlotVariants::end.offset);
        if (!begin || end <= begin || (end - begin) % 8) return nullptr;
        return read<const wchar_t*>(reinterpret_cast<void*>(begin), 0);
    }
    struct Bounds {
        Geometry geometry;
        Destroy destroy;
        Bounds(const Services& api, const wchar_t* name) : destroy(api.destroy) {
            Name input(name);
            api.construct(&geometry, &input, 2);
        }
        Bounds(const Bounds&) = delete;
        ~Bounds() { destroy(&geometry); }
        int size(size_t axis) const {
            auto hi = _mm_set_ss(read<float>(&geometry, off::VariationGeometry::highX.offset + axis));
            auto lo = _mm_set_ss(read<float>(&geometry, off::VariationGeometry::lowX.offset + axis));
            return _mm_cvttss_si32(_mm_sub_ss(hi, lo));
        }
    };
    bool compatible(uint32_t observed, uint32_t candidate) const {
        auto* from = lookup(observed);
        auto* to = lookup(candidate);
        if (!from || !concrete(to)) return false;
        if (observed == candidate) return true;
        const auto* oldName = first(from);
        const auto* newName = first(to);
        if (!oldName || !newName) return false;
        const auto* a = relation(from);
        const auto* b = relation(to);
        if (!!a != !!b || (a && read<uint32_t>(a, off::SlotRelation::value.offset) != read<uint32_t>(b, off::SlotRelation::value.offset))) return false;
        if (std::wcscmp(oldName, newName) == 0) return true;
        const Bounds oldBounds(*this, oldName), newBounds(*this, newName);
        return oldBounds.size(0) == newBounds.size(0) && oldBounds.size(4) == newBounds.size(4);
    }
};

inline Services services{};
// The host must supply a stable game-thread asset lifetime at replay.
// No asset pointers or geometry data are persisted across operations.
inline bool Compatible(uint32_t observed, uint32_t candidate) noexcept {
    try { return services.compatible(observed, candidate); }
    catch (...) { return false; }
}
inline bool Concrete(uint32_t guid) noexcept {
    try { return services.concrete(services.lookup(guid)); }
    catch (...) { return false; }
}

// Exact executable identity is required before preparing any helpers.
inline bool Prepare(std::span<unsigned char> image, bool steam) noexcept {
    const size_t setter = steam ? 0xc19cb0 : 0xc16310;
    const size_t manager = steam ? 0x62da330 : 0x62d5060;
    const size_t variants = steam ? 0x200fb90 : 0x200c1e0;
    const size_t slot = steam ? 0x200cb90 : 0x20091e0;
    const size_t relation = steam ? 0x200c590 : 0x2008be0;
    const size_t wrapper = steam ? 0x22ca190 : 0x22c67e0;
    const size_t construct = steam ? 0xca6af0 : 0xca3150;
    const size_t destroy = steam ? 0xca6fc0 : 0xca3620;
    if (image.size() < manager + 8) return false;
    auto* base = image.data();
    const auto relative = [&](size_t at, size_t target, uint8_t opcode = 0xe8) {
        return base[at] == opcode && static_cast<int64_t>(at + 5) +
            read<int32_t>(base, at + 1) == static_cast<int64_t>(target);
    };
    const auto property = [&](size_t address, uint32_t id) {
        constexpr unsigned char head[]{0x4c,0x8b,0xdc,0x49,0x89,0x5b,0x10,0x57,0x48,0x81,0xec,
            0x90,0,0,0,0x48,0x8d,0x59,0x08,0x48,0x8b,0xf9,0xb8};
        return !std::memcmp(base + address, head, sizeof head) &&
            read<uint32_t>(base, address + sizeof head) == id;
    };
    constexpr unsigned char make[]{0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,
        0x24,0x18,0x48,0x89,0x4c,0x24,0x08,0x55};
    constexpr unsigned char drop[]{0x48,0x89,0x4c,0x24,0x08,0x53,0x55,0x56,
        0x57,0x48,0x83,0xec,0x58,0x48,0x8b,0xf9};
    constexpr unsigned char dispatch[]{0x48,0x8b,0x01,0xff,0x50,0x18};
    if (!property(variants, 0x159) || !property(slot, 0x129) || !property(relation, 0x123) ||
        !relative(setter + 0x478, manager, 0x0d) ||
        std::memcmp(base + setter + 0x47d, dispatch, sizeof dispatch) ||
        !relative(setter + 0x48f, variants) || !relative(setter + 0x4d1, variants) ||
        !relative(setter + 0x7e2, slot) || !relative(setter + 0xc9c, slot) ||
        !relative(setter + 0x6fb, wrapper) || !relative(setter + 0x70a, wrapper) ||
        !relative(wrapper + 0x1f, relation, 0xe9) ||
        !relative(setter + 0x558, construct) || !relative(setter + 0x618, construct) ||
        !relative(setter + 0x6df, destroy) || !relative(setter + 0x6ec, destroy) ||
        std::memcmp(base + construct, make, sizeof make) ||
        std::memcmp(base + destroy, drop, sizeof drop)) return false;
    services = {base + manager, reinterpret_cast<Services::Property>(base + variants),
        reinterpret_cast<Services::Property>(base + slot),
        reinterpret_cast<Services::Property>(base + relation),
        reinterpret_cast<Services::Construct>(base + construct),
        reinterpret_cast<Services::Destroy>(base + destroy)};
    return true;
}

} // namespace nmb::slot_ore::assets
