// Runs the original getters, tile, cursor and island lookups in a private PE
// mapping on synthetic objects. Camera services are redirected. No game startup.
#include "../place_context.h"
#include "../profiles.h"
#include "offline_image.h"
#include <array>
#include <cstdio>
#include <string>

int wmain(int argc, wchar_t** argv);
namespace {
using Bytes = unsigned char;
namespace place = nmb::place;
__declspec(thread) Bytes tlsSpace[0x2000]{};
unsigned failures{};
void Check(bool ok, const char* label) {
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", label);
    if (!ok) ++failures;
}
template<class T> void Put(void* ptr, size_t offset, T value) { std::memcpy(static_cast<Bytes*>(ptr) + offset, &value, sizeof value); }
bool Write(nmb_test::OfflineImage& image, size_t rva, const void* bytes, size_t length) {
    if (!image.Contains(rva, length)) return false;
    DWORD old{}, ignored{};
    auto* const dst = image.base + rva;
    if (!VirtualProtect(dst, length, PAGE_EXECUTE_READWRITE, &old)) return false;
    std::memcpy(dst, bytes, length);
    return VirtualProtect(dst, length, old, &ignored) && FlushInstructionCache(GetCurrentProcess(), dst, length);
}
template<class Fn> bool Redirect(nmb_test::OfflineImage& image, size_t rva, Fn fn) {
    Bytes code[]{0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xe0};
    Put(code, 2, reinterpret_cast<uintptr_t>(fn));
    return Write(image, rva, code, sizeof code);
}

constexpr uint16_t North = 0x2000 | 1 << 6 | 1, South = 0x2000 | 2 << 6 | 1, Unknown = 0x2000 | 9 << 6 | 1;
struct World {
    std::array<Bytes, 0x400> session{}, manager{};
    std::array<Bytes, 0x100> islands{};
    std::array<Bytes, 0x60> camera{}, tool{};
    Bytes island[2][0x10]{}, element[2][0x100]{}, node[2][0x20]{}, chunks[4][16]{};
    uint16_t mixed[256]{};
    std::array<Bytes, 0x1300> regionProperty{};
    Bytes assets[8]{}, sessionAsset[8]{}, regionAsset[8]{}, regionKey[0x20]{};
    std::array<void*, 4> assetTable{};
    std::array<void*, 0x40> managerTable{}, sessionTable{};
    uintptr_t buckets[2]{};
    std::wstring path[2]{L"data/Sessions/Islands/north_with_a_long_name.a7m", L"s.a7m"};
    std::string label = "continental_island";
} w;
uint32_t guid = 180023;
uint32_t SessionGuid(const void* self) { return self == w.manager.data() ? guid : 0; }
bool NoThreadGate(const void*) { return false; }
const void* Camera() { return w.camera.data(); }
const void* Tool() { return w.tool.data(); }
const void* NoScene() { return nullptr; }
void Look(float x, float z) { Put(w.camera.data(), 0x40, x); Put(w.camera.data(), 0x48, z); }

constexpr uint32_t Region = 5000000;
const void* Lookup(const void* self, uint32_t id) {
    return self != w.assets ? nullptr : id == 180023 ? w.sessionAsset : id == Region ? w.regionAsset : nullptr;
}
const void* RegionKey(const void* asset) { return asset == w.sessionAsset ? w.regionKey : nullptr; }
const void* RegionProperty(const void* asset) { return asset == w.regionAsset ? w.regionProperty.data() : nullptr; }

void Build(size_t shift) {
    w.assetTable[3] = reinterpret_cast<void*>(&Lookup);
    Put(w.assets, 0, w.assetTable.data());
    Put(w.regionKey, 0x10, Region);
    Put(w.regionProperty.data(), 0x1140 + 12 * 2, 1010u);
    Put(w.regionProperty.data(), 0x1140 + 12 * 19, 1020u);
    Put(w.regionProperty.data(), 0x1140 + 12 * 20, 1030u);
    auto* tls = tlsSpace + shift;
    Put(tls, 0x1574, uint16_t{3});
    Put(tls, 0x1580, w.session.data());
    w.sessionTable[3] = reinterpret_cast<void*>(&NoThreadGate);
    w.managerTable[0x1E8 / 8] = reinterpret_cast<void*>(&SessionGuid);
    Put(w.session.data(), 0, w.sessionTable.data());
    Put(w.session.data(), 0x208, w.manager.data());
    Put(w.session.data(), 0x258, w.islands.data());
    Put(w.manager.data(), 0, w.managerTable.data());
    Put(w.manager.data(), 0xF8, 32); Put(w.manager.data(), 0xFC, 2); Put(w.manager.data(), 0x100, 32);
    Put(w.manager.data(), 0x108, &w.chunks[0][0]);
    Put(w.manager.data(), 0x1A0, South);
    Put(w.chunks[0], 0, North);
    Put(w.chunks[1], 0, South);
    for (int i = 0; i < 256; ++i) w.mixed[i] = i % 16 < 8 ? North : South;
    Put(w.chunks[2], 8, &w.mixed[0]);          // chunk 3 stays water
    Put(w.islands.data(), 0x40, &w.islands[0x80]);
    Put(w.islands.data(), 0x50, &w.buckets[0]);
    w.buckets[0] = reinterpret_cast<uintptr_t>(w.node[0]);
    w.buckets[1] = reinterpret_cast<uintptr_t>(w.node[1]);
    Put(w.node[1], 8, &w.node[0][0]);
    for (int i = 0; i < 2; ++i) {
        Put(w.node[i], 0x10, uint16_t(i + 1));
        Put(w.node[i], 0x18, &w.island[i][0]);
        Put(w.island[i], 8, &w.element[i][0]);
        // The real library object is the layout reference.
        static_assert(sizeof(std::wstring) == 32 && sizeof(std::string) == 32);
        std::memcpy(w.element[i] + 0x18, &w.path[i], 32);
        const std::string empty;
        std::memcpy(w.element[i] + 0x68, i ? &w.label : &empty, 32);
    }
    Put(w.tool.data(), 0x42, uint16_t{1});
}

uint32_t Tile(int32_t x, int32_t z, uint16_t& area) { return place::table.tile_area(x, z, &area); }
void VerifyQueries() {
    uint16_t area = 77;
    NmbPlaceSession session{sizeof session};
    NmbPlaceIsland island{sizeof island};
    Check(place::table.session(&session) == NMB_PLACE_OK && session.session_guid == 180023 && session.participant == 3,
        "session GUID and participant");
    Check(Tile(3, 3, area) == NMB_PLACE_OK && area == North && Tile(20, 3, area) == NMB_PLACE_OK && area == South
        && Tile(7, 17, area) == NMB_PLACE_OK && area == North && Tile(9, 17, area) == NMB_PLACE_OK && area == South,
        "uniform and mixed chunks");
    bool outside = true;
    for (auto [x, z] : {std::pair{20, 20}, {-1, 0}, {0, -1}, {32, 0}, {0, 32}})
        outside = outside && (area = 77, Tile(x, z, area) == NMB_PLACE_NONE) && !area;
    Check(outside, "water and tiles outside the map");
    Look(3, 3);
    Check(place::table.cursor_area(&area) == NMB_PLACE_OK && area == North, "cursor over an island");
    Look(20, 20);
    Check(place::table.cursor_area(&area) == NMB_PLACE_OK && area == South, "cursor over water uses the stored area");
    Put(w.manager.data(), 0x1A0, uint16_t{0});
    Check(place::table.cursor_area(&area) == NMB_PLACE_NONE && !area, "no stored area");
    Put(w.manager.data(), 0x1A0, South);

    Check(place::table.island(North, &island) == NMB_PLACE_OK && island.session_guid == 180023 && island.area == North
        && island.island == 1 && w.path[0] == island.map_path && island.path_length == w.path[0].size()
        && !island.label_length && !*island.label, "long path without label");
    Check(place::table.island(South, &island) == NMB_PLACE_OK && island.island == 2 && w.path[1] == island.map_path
        && w.label == island.label && island.label_length == w.label.size(), "short path with label");
    Check(place::table.island(Unknown, &island) == NMB_PLACE_NONE && !island.path_length && !*island.label
        && island.size == sizeof island && place::table.island(1, &island) == NMB_PLACE_NONE, "unknown island and invalid area");

    for (const size_t size : {511u, 512u}) {
        const std::wstring path(size, L'x');
        std::memcpy(w.element[0] + 0x18, &path, 32);
        const auto result = place::table.island(North, &island);
        Check(size < 512 ? result == NMB_PLACE_OK && path == island.map_path
            : result == NMB_PLACE_UNAVAILABLE && !*island.map_path && !island.session_guid, "path buffer limit");
        std::memcpy(w.element[0] + 0x18, &w.path[0], 32);
    }
    const std::string label(128, 'x');
    std::memcpy(w.element[1] + 0x68, &label, 32);
    Check(place::table.island(South, &island) == NMB_PLACE_UNAVAILABLE && !*island.map_path && !*island.label,
        "oversized label leaves no partial result");
    std::memcpy(w.element[1] + 0x68, &w.label, 32);

    uint32_t tree = 77;
    Check(place::table.planter(2, &tree) == NMB_PLACE_OK && tree == 1010 && place::table.planter(19, &tree) == NMB_PLACE_OK
        && tree == 1020, "planter GUID of a tree type");
    Check(place::table.planter(3, &tree) == NMB_PLACE_NONE && !tree && place::table.planter(20, &tree) == NMB_PLACE_NONE
        && !tree && place::table.planter(0xFFFF, &tree) == NMB_PLACE_NONE && !place::table.planter(2, nullptr),
        "unused and invalid tree types");
    uint32_t home = 77;
    Check(place::table.region(&home) == NMB_PLACE_OK && home == Region && !place::table.region(nullptr), "region of the session");

    session.size = sizeof session - 1;
    island.size = 0;
    Check(!place::table.session(&session) && !place::table.session(nullptr) && !place::table.island(North, &island)
        && !place::table.island(North, nullptr) && !place::table.cursor_area(nullptr), "invalid outputs");
    session.size = sizeof session;
    island.size = sizeof island;
    guid = 0;
    Check(place::table.session(&session) == NMB_PLACE_NONE && place::table.island(North, &island) == NMB_PLACE_NONE
        && place::table.planter(2, &tree) == NMB_PLACE_NONE && place::table.region(&home) == NMB_PLACE_NONE && !home, "no session GUID");
    guid = 180023;
}
void VerifyNoSession(size_t shift) {
    uint16_t area = 77;
    NmbPlaceSession session{sizeof session};
    NmbPlaceIsland island{sizeof island};
    Put(tlsSpace + shift, 0x1580, nullptr);
    Check(place::table.session(&session) == NMB_PLACE_NONE && Tile(3, 3, area) == NMB_PLACE_NONE && !area
        && place::table.cursor_area(&area) == NMB_PLACE_NONE && place::table.island(North, &island) == NMB_PLACE_NONE,
        "no selected session");
    Put(tlsSpace + shift, 0x1580, w.session.data());
}

// Shared detour callbacks are the main users. The original must see no access.
uint32_t before{}, during{}, after{};
uint16_t Query() { uint16_t area{}; const auto r = Tile(3, 3, area); return uint16_t(r); }
void __cdecl Pre(NmbFrame*, void*) { before = Query(); }
void __cdecl Post(NmbFrame*, void*) { after = Query(); }
bool VerifyDetour() {
    // Planning needs an entry inside a loaded image. It is never patched here.
    auto* const image = reinterpret_cast<Bytes*>(GetModuleHandleW(nullptr));
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    const size_t size = reinterpret_cast<const IMAGE_NT_HEADERS64*>(image + dos->e_lfanew)->OptionalHeader.SizeOfImage;
    const auto* const entry = reinterpret_cast<const Bytes*>(&wmain);
    const char sha[] = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";
    std::vector<NmbCapability> caps{{sizeof(NmbCapability), NMB_CAP_PREPARED, NMB_CAP_PLACE, 1, NMB_VOTE_NONE, 0, 0, "fixture"}};
    nmb::Policies policies(caps);
    nmb::SharedDetours detours(true);
    if (!policies.begin("fixture.place") || !policies.begin_group("group")) return false;
    NmbDetour d{};
    d.size = sizeof d;
    d.rva = static_cast<uint32_t>(entry - image);
    d.signature = NMB_GENERIC;
    d.sha256 = sha;
    d.bytes = entry;
    d.length = 20;
    d.id = "fixture.entry";
    d.layout = NmbSignature{0, NMB_I32, {}};
    d.before = Pre;
    d.after = Post;
    if (!policies.external() || !detours.add(policies.current_group(), d) || !policies.submit_group() || !policies.finish(true)) return false;
    nmb::HookRegistry none, plan;
    detours.validate(image, size, sha, none);
    if (!detours.require(plan) || plan.hooks().size() != 1) return false;
    const auto& spec = plan.hooks().front();
    *spec.original = reinterpret_cast<void*>(+[]() -> int32_t { during = Query(); return 5; });
    if (!detours.verify()) return false;
    policies.publish();
    detours.publish();
    const auto result = reinterpret_cast<int32_t (*)()>(spec.detour)();
    Check(result == 5 && before == NMB_PLACE_OK && during == NMB_PLACE_UNAVAILABLE && after == NMB_PLACE_OK,
        "detour callbacks may query, the original between them may not");
    return true;
}
}

int wmain(int argc, wchar_t** argv) {
    if (argc != 3) return 2;
    const bool steam = !std::wcscmp(argv[2], L"steam");
    if (!steam && std::wcscmp(argv[2], L"ubisoft")) return 2;
    const auto& s = steam ? place::Steam : place::Ubisoft;
    nmb_test::OfflineImage image;
    if (!image.Load(argv[1], nmb::Profiles[steam ? 1 : 0].hash)) return 2;
    Check(!place::prepare(nullptr, !steam, image.base) && !place::prepare(nullptr, steam, nullptr), "opposite image is rejected");
    for (const auto* span : {&s.manager, &s.islands, &s.guidCaller, &s.tile, &s.island, &s.label, &s.cursor,
            &s.region, &s.regionProperty, &s.planters}) {
        const size_t last = span->rva + span->size - 1;
        const Bytes prior = image.base[last], changed = prior ^ 0x80;
        if (!Write(image, last, &changed, 1)) return 2;
        Check(!place::prepare(nullptr, steam, image.base) && !place::services.manager, "changed dependency makes the provider unavailable");
        if (!Write(image, last, &prior, 1)) return 2;
    }
    if (!place::prepare(nullptr, steam, image.base)) return 2;

    const auto tls = *reinterpret_cast<const uintptr_t*>(__readgsqword(0x58));
    const auto start = reinterpret_cast<uintptr_t>(tlsSpace);
    if (tls + 0x1574 < start || tls + 0x1588 > start + sizeof tlsSpace) return 2;
    const size_t shift = tls - start;
    Build(shift);
    // Calls of the cursor function in order: tool, scene, scene check, camera.
    const auto callee = [&](size_t at) { return s.cursor.rva + at + 5 + place::read<int32_t>(image.base + s.cursor.rva, at + 1); };
    if (!Redirect(image, callee(0x1A), Tool) || !Redirect(image, callee(0x22), NoScene) || !Redirect(image, callee(0x51), Camera)) return 2;

    // The two property getters need a parsed asset. The region getter itself stays original.
    const size_t key = s.region.rva + 0x46;
    const auto* assets = &w.assets[0];
    if (!Redirect(image, key + 5 + place::read<int32_t>(image.base + key, 1), RegionKey)
        || !Redirect(image, s.regionProperty.rva, RegionProperty) || !Write(image, s.assets, &assets, sizeof assets)) return 2;

    uint16_t area = 77;
    Check(!Tile(3, 3, area) && !area, "unavailable before activation");
    nmb::deliveryEnabled.store(true);
    Check(!Tile(3, 3, area), "unavailable outside a callback");
    {
        nmb::EventScope scope("fixture");
        VerifyQueries();
        VerifyNoSession(shift);
    }
    Check(!Tile(3, 3, area), "unavailable after the callback");
    if (!VerifyDetour()) return 2;
    std::printf("place %s: %u failures\n", steam ? "steam" : "ubisoft", failures);
    return failures ? 1 : 0;
}
