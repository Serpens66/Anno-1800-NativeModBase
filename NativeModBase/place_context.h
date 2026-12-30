#pragma once
#include "place_api.h"
#include "delivery.h"
#include "event_scope.h"
#include "layouts/offsets.h"
#include "shared_detours.h"
#include <Windows.h>
#include <bcrypt.h>
#include <intrin.h>
#include <cstring>

// No hooks. The queries call Vanilla's own getters, so they follow the same
// session state and thread checks as the game. Nothing is cached: a pointer
// from one query is never used in another.
namespace nmb::place {
namespace fields = anno1800::game;
using Object = const unsigned char*;

struct Services {
    Object (*manager)();                                       // current GameSessionManager
    Object (*islands)();                                       // current IslandManager
    uint16_t* (*tile)(Object areaMap, uint16_t* out, int32_t x, int32_t z);
    uint16_t* (*cursor)(Object areaMap, uint16_t* out);
    Object (*island)(Object islands, uint16_t id);
    uint32_t (*region)(Object manager);                        // region asset GUID of a session
    Object (*regionProperty)(Object asset);
    const Object* assets;                                      // cell of the asset manager
    uint32_t (*extraPlanter)(uint16_t,Object(*)()) noexcept{};  // optional host-only companion lookup
};
inline Services services{};

struct Span { uint32_t rva; ULONG size; const char* sha256; };
struct Sites { Span manager, islands, guidCaller, tile, island, label, cursor, region, regionProperty, planters; uint32_t assets; };
// guidCaller proves the virtual session GUID slot, label the element's string offset.
// region starts at the same entry and also proves the asset manager cell. planters is
// the tree mode's own search, it proves offset, stride and count of the table.
inline constexpr Sites Ubisoft{
    {0xe9320, 0x5d, "a7e28441efb1f061e3201ba90fef19859081bb51bc21e0fbd3876f05eaa66d07"},
    {0x22e4b0, 0x5d, "1982ff48b07000c5f75d5782ecb904879c00d9dbf97026696ce0115e84c9a356"},
    {0x890b20, 0x2b, "e7e24ba8964dd190f6dc5c0bd8bb2f2128b8835c5c2dcd6c67fdca53ec124f1a"},
    {0xafa820, 0x7a, "992ba5e3bbf9b9a1c0579648b50425e417a74a3b96f0120a7be77ceacb774c32"},
    {0x8a30c0, 0x83, "9fa4e5cf6f368ec1c9a505b43b0b18571e86d963a12cccd6b84565ce320c929d"},
    {0x11705a0, 0x16, "18b460e1c633d328ed210d7784fca619510f4b5c9e032148f0c4176fd24f9679"},
    {0xafacb0, 0x11d, "4dddcc5ff6d707a0267ac7339ac0f5085116c75f9bebbaf73cc7d767e0abc1bb"},
    {0x890b20, 0x58, "a1a27e0ad2f37f672a4ad1ebf1047b9b0ce697aa6a857a00bceab0a2e1a86af2"},
    {0x20227e0, 0xfd, "f97bb37b5c923a0d70e6cae370af511d3cf83b60b501475be66e1367e82d7545"},
    {0xb3cf80, 0x98, "fdf14c253b6542c8b4a4437ce989fb0cf7d63d31f1ebfb175231caac7cce2a3b"}, 0x62d5060};
inline constexpr Sites Steam{
    {0xea2a0, 0x5d, "c79e1e97058a4427a05df2d7b588a5806b2a3af0d6a3707ba5728fe0e12cfe44"},
    {0x2318a0, 0x5d, "aabbf8f0851f098e7e79d7ee917c31389e984ac1d77c3882e15ccda39fd5c255"},
    {0x894470, 0x2b, "e7e24ba8964dd190f6dc5c0bd8bb2f2128b8835c5c2dcd6c67fdca53ec124f1a"},
    {0xafe1c0, 0x7a, "992ba5e3bbf9b9a1c0579648b50425e417a74a3b96f0120a7be77ceacb774c32"},
    {0x8a6a10, 0x83, "9fa4e5cf6f368ec1c9a505b43b0b18571e86d963a12cccd6b84565ce320c929d"},
    {0x1173f40, 0x16, "18b460e1c633d328ed210d7784fca619510f4b5c9e032148f0c4176fd24f9679"},
    {0xafe650, 0x11d, "6337330406c1b6230ddfa454c519c40770cb04a5e3c5caeb87a01f5fc8f6ae94"},
    {0x894470, 0x58, "889b0d2c08971af1c8e45aacffc2098bf683ab1270661677b60a6db4f24369bf"},
    {0x2026190, 0xfd, "54db5d67e4da4e5c156228c5f253a7f8739947045d91c9779366d2bd52c91756"},
    {0xb40920, 0x98, "39d7a3de1301e5197e65b8ee4cbaf5f877baa5da0d3cdedaa259cc554ec97199"}, 0x62da330};

inline bool matches(BCRYPT_ALG_HANDLE alg, unsigned char* image, const Span& span) noexcept {
    unsigned char hash[32]{};
    if (BCryptHash(alg, nullptr, 0, image + span.rva, span.size, hash, sizeof hash) < 0) return false;
    constexpr char hex[] = "0123456789abcdef";
    for (size_t i = 0; i < sizeof hash; ++i)
        if (span.sha256[2*i] != hex[hash[i] >> 4] || span.sha256[2*i+1] != hex[hash[i] & 15]) return false;
    return true;
}
inline bool prepare(const char*, bool steam, unsigned char* image) {
    services = {};
    if (!image) return false;
    const auto& s = steam ? Steam : Ubisoft;
    BCRYPT_ALG_HANDLE alg{};
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) return false;
    bool valid = true;
    for (const auto* span : {&s.manager, &s.islands, &s.guidCaller, &s.tile, &s.island, &s.label, &s.cursor,
            &s.region, &s.regionProperty, &s.planters})
        valid = valid && matches(alg, image, *span);
    BCryptCloseAlgorithmProvider(alg, 0);
    if (!valid) return false;
    services = {reinterpret_cast<decltype(Services::manager)>(image + s.manager.rva),
        reinterpret_cast<decltype(Services::islands)>(image + s.islands.rva),
        reinterpret_cast<decltype(Services::tile)>(image + s.tile.rva),
        reinterpret_cast<decltype(Services::cursor)>(image + s.cursor.rva),
        reinterpret_cast<decltype(Services::island)>(image + s.island.rva),
        reinterpret_cast<decltype(Services::region)>(image + s.region.rva),
        reinterpret_cast<decltype(Services::regionProperty)>(image + s.regionProperty.rva),
        reinterpret_cast<const Object*>(image + s.assets)};
    return true;
}

template<class T> T read(Object object, size_t offset) noexcept {
    T value;
    std::memcpy(&value, object + offset, sizeof value);
    return value;
}
// Outside a callback the thread may have no session, or a different one.
inline bool ready() noexcept {
    return delivery_active() && services.manager && (SharedDetours::in_callback() || EventScope::active());
}
inline bool valid_area(uint16_t area) noexcept { return (area & 0x3F) && area >= 0x2000; }

inline uint32_t session_guid(Object manager) {
    using Guid = uint32_t (*)(Object);
    return read<Guid>(read<Object>(manager, fields::GameSessionManager::vtable.offset),
        fields::GameSessionManagerVtable::sessionGuid.offset)(manager);
}
// MSVC basic_string: small buffer or pointer, then size and capacity. No partial copies.
template<class Char, size_t N> bool copy_string(Object text, Char (&out)[N], uint32_t& length) noexcept {
    const auto size = read<uint64_t>(text, 0x10), capacity = read<uint64_t>(text, 0x18);
    if (size > capacity || size >= N) return false;
    const auto* data = capacity >= 16 / sizeof(Char) ? read<Object>(text, 0) : text;
    if (size && !data) return false;
    std::memcpy(out, data, static_cast<size_t>(size) * sizeof(Char));
    out[size] = 0;
    length = static_cast<uint32_t>(size);
    return true;
}

inline uint32_t __cdecl session(NmbPlaceSession* out) noexcept {
    if (!out || out->size < sizeof *out) return NMB_PLACE_UNAVAILABLE;
    *out = {sizeof *out};
    if (!ready()) return NMB_PLACE_UNAVAILABLE;
    // The main executable always owns TLS index 0.
    const auto* tls = reinterpret_cast<const Object*>(__readgsqword(0x58));
    const auto* block = tls ? *tls : nullptr;
    if (!block) return NMB_PLACE_UNAVAILABLE;
    const auto* manager = services.manager();
    const auto guid = manager ? session_guid(manager) : 0;
    if (!guid) return NMB_PLACE_NONE;
    out->session_guid = guid;
    out->participant = read<uint16_t>(block, fields::GameThreadBlock::participant.offset);
    return NMB_PLACE_OK;
}
template<class Lookup> uint32_t area(uint16_t* out, Lookup lookup) noexcept {
    if (!out) return NMB_PLACE_UNAVAILABLE;
    *out = 0;
    if (!ready()) return NMB_PLACE_UNAVAILABLE;
    const auto* manager = services.manager();
    if (!manager) return NMB_PLACE_NONE;
    uint16_t found = 0;
    lookup(manager + fields::GameSessionManager::areaMap.offset, &found);
    if (!valid_area(found)) return NMB_PLACE_NONE;
    *out = found;
    return NMB_PLACE_OK;
}
inline uint32_t __cdecl tile_area(int32_t x, int32_t z, uint16_t* out) noexcept {
    return area(out, [=](Object map, uint16_t* found) { services.tile(map, found, x, z); });
}
inline uint32_t __cdecl cursor_area(uint16_t* out) noexcept {
    return area(out, [](Object map, uint16_t* found) { services.cursor(map, found); });
}
inline uint32_t __cdecl island(uint16_t area, NmbPlaceIsland* out) noexcept {
    if (!out || out->size < sizeof *out) return NMB_PLACE_UNAVAILABLE;
    *out = {sizeof *out};
    if (!ready()) return NMB_PLACE_UNAVAILABLE;
    if (!valid_area(area)) return NMB_PLACE_NONE;
    const auto* manager = services.manager();
    const auto* islands = manager ? services.islands() : nullptr;
    const uint16_t id = (area >> 6) & 0x7F;
    const auto* found = islands ? services.island(islands, id) : nullptr;
    const auto* element = found ? read<Object>(found, fields::Island::element.offset) : nullptr;
    const auto guid = element ? session_guid(manager) : 0;
    if (!guid) return NMB_PLACE_NONE;
    if (!copy_string(element + fields::IslandTemplateElement::mapFilePath.offset, out->map_path, out->path_length)
        || !copy_string(element + fields::IslandTemplateElement::islandLabel.offset, out->label, out->label_length)) {
        *out = {sizeof *out};
        return NMB_PLACE_UNAVAILABLE;
    }
    out->session_guid = guid;
    out->area = area;
    out->island = id;
    return NMB_PLACE_OK;
}
// Same path as the tree mode: session, region asset, table entry.
inline Object currentRegionProperty() {
    const auto* manager = services.manager();
    const auto* assets = *services.assets;
    if (!manager || !assets || !session_guid(manager)) return nullptr;
    using Lookup = Object (*)(Object, uint32_t);
    const auto lookup = read<Lookup>(read<Object>(assets, fields::AssetManager::vtable.offset), fields::AssetManagerVtable::lookup.offset);
    const auto* region = lookup(assets, services.region(manager));
    return region ? services.regionProperty(region) : nullptr;
}
inline uint32_t __cdecl planter(uint16_t type, uint32_t* out) noexcept {
    if (!out) return NMB_PLACE_UNAVAILABLE;
    *out = 0;
    if (!ready()) return NMB_PLACE_UNAVAILABLE;
    uint32_t guid{};
    if (type < 20) {
        const auto* property = currentRegionProperty();
        if (property) guid = read<uint32_t>(property, fields::RegionProperty::planters.offset + 12 * type);
    } else if (services.extraPlanter) {
        // The vector following the stock rows is never a tree entry.
        guid = services.extraPlanter(type,currentRegionProperty);
    }
    if (!guid) return NMB_PLACE_NONE;
    *out = guid;
    return NMB_PLACE_OK;
}
inline uint32_t __cdecl region(uint32_t* out) noexcept {
    if (!out) return NMB_PLACE_UNAVAILABLE;
    *out = 0;
    if (!ready()) return NMB_PLACE_UNAVAILABLE;
    const auto* manager = services.manager();
    if (!manager || !*services.assets || !session_guid(manager)) return NMB_PLACE_NONE;
    *out = services.region(manager);
    return *out ? NMB_PLACE_OK : NMB_PLACE_NONE;
}
inline constexpr NmbPlaceApiV1 table{sizeof(NmbPlaceApiV1), NMB_PLACE_VERSION, session, tile_area, cursor_area, island, planter, region};
} // namespace nmb::place
