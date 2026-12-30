// Runs every callback on synthetic game memory, with the host's pointer projection and edit rules.
#define SCOPE_TEST
#include "../module.cpp"
#include <cstdio>
#include <functional>
static int failures;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL %d: %s\n", __LINE__, #x); ++failures; } } while (false)

namespace {
std::vector<NmbDetour> hooks;
std::vector<std::string> logs;
int refuse = -1;
NmbHostInfo info{sizeof info, NMB_ABI_VERSION, "test", "test", scope::Profiles[0].sha256, "test", 0, 0};
std::vector<std::string> settings;
NmbMatchValue liveRead;
void* liveUser;
NmbPolicy modsEvent;
const NmbMatchApiV1 matchTable{sizeof matchTable, NMB_MATCH_VERSION, []() -> int { return 0; },
    [](const char* label, const char* value) -> int { settings.push_back(std::string(label) + "=" + value); return 1; },
    [](const char*, const void*, uint32_t) -> int { return 0; },
    [](const char* label, NmbMatchValue read, void* user) -> int { liveRead = read; liveUser = user; settings.push_back(label); return 1; }};
std::string fingerprint() { char out[32]{}; return liveRead && liveRead(out, sizeof out, liveUser) ? out : ""; }
NmbApiWithMatch mock() {
    NmbApiWithMatch full{};
    full.match = &matchTable;
    auto& a = full.prefix.prefix.prefix.base;
    a.size = sizeof full;
    a.version = NMB_ABI_VERSION;
    a.host_info = []() -> const NmbHostInfo* { return &info; };
    a.log = [](const char* m) { logs.push_back(m); };
    a.activation_state = []() -> uint32_t { return NMB_CAP_PREPARED; };
    a.begin_group = [](const char*) -> uint64_t { return 1; };
    a.submit_group = [](int ok) -> int { return ok; };
    a.add_detour = [](const NmbDetour* d) -> int {
        if (int(hooks.size()) == refuse) return 0;
        hooks.push_back(*d);
        return 1;
    };
    a.subscribe = [](const char* id, NmbPolicy policy, void*) -> int {
        if (!std::strcmp(id, NMB_CAP_ACTIVE_MODS)) return modsEvent = policy, 1;
        return !std::strcmp(id, NMB_CAP_PLACE) && policy(nullptr, nullptr) == NMB_VOTE_NONE;
    };
    return full;
}
template<class T> uint64_t raw(T v) {
    uint64_t bits = 0;
    std::memcpy(&bits, &v, sizeof v);
    return bits;
}
std::vector<uint64_t> forwarded; // arguments the original receives
uint64_t run(Site at, std::vector<uint64_t> args, const std::function<uint64_t()>& original) {
    const auto& d = hooks.at(at);
    CHECK(args.size() == d.layout.count);
    const auto all = d.pointers.observe | d.pointers.read | d.pointers.write | d.pointers.replace;
    uint64_t state = 0, result = 0;
    bool skipped = false;
    const auto call = [&](NmbValueCallback cb, bool post) {
        if (!cb) return;
        NmbFrame f{};
        f.size = sizeof f;
        f.post = f.has_result = post;
        f.layout = d.layout;
        f.pointers = d.pointers;
        f.permissions = d.permissions;
        f.state = state;
        for (size_t i = 0; i < args.size(); ++i)
            f.args[i] = d.layout.args[i] == NMB_POINTER && !(all & bit(unsigned(i))) ? args[i] != 0 : args[i];
        if (post) f.result = d.layout.result == NMB_POINTER && !(all & NMB_RESULT_BIT) ? result != 0 : result;
        const auto before = f;
        cb(&f, nullptr);
        if (post && f.result != before.result && d.layout.result == NMB_POINTER) {
            CHECK(d.pointers.replace & NMB_RESULT_BIT);
            result = f.result;
            f.result = before.result;
        }
        for (size_t i = 0; i < args.size(); ++i) if (f.args[i] != before.args[i]) {
            CHECK(!post && (d.pointers.replace & bit(unsigned(i))));
            args[i] = f.args[i];
        }
        if (f.skipped) {
            CHECK(!post && (d.permissions & NMB_SKIP) && f.has_result);
            skipped = true;
        }
        if (f.result != before.result) {
            CHECK(post && (d.permissions & NMB_EDIT_RESULT));
            result = f.result;
        }
        state = f.state;
    };
    call(d.before, false);
    forwarded = args;
    if (!skipped) result = original();
    call(d.after, true);
    return result;
}

// Fake host queries. Session 100 has two islands: id 1 = "north", id 2 = "south" (label crown).
constexpr uint16_t North = 0x2000 | 1 << 6 | 1, South = 0x2000 | 2 << 6 | 1;
uint32_t session = 100;      // 0 = no session
uint16_t participant = 0, cursor = South;
bool broken = false;         // the host cannot answer
uint32_t __cdecl fake_session(NmbPlaceSession* out) {
    *out = {sizeof *out};
    if (broken) return NMB_PLACE_UNAVAILABLE;
    if (!session) return NMB_PLACE_NONE;
    out->session_guid = session;
    out->participant = participant;
    return NMB_PLACE_OK;
}
uint32_t __cdecl fake_tile(int32_t x, int32_t z, uint16_t* area) {
    *area = broken || z < 0 || z > 15 ? uint16_t(0) : x < 16 ? North : South;
    return broken ? NMB_PLACE_UNAVAILABLE : *area ? NMB_PLACE_OK : NMB_PLACE_NONE;
}
uint32_t __cdecl fake_cursor(uint16_t* area) {
    *area = broken ? uint16_t(0) : cursor;
    return broken ? NMB_PLACE_UNAVAILABLE : *area ? NMB_PLACE_OK : NMB_PLACE_NONE;
}
uint32_t __cdecl fake_island(uint16_t area, NmbPlaceIsland* out) {
    *out = {sizeof *out};
    if (broken) return NMB_PLACE_UNAVAILABLE;
    if (!session || (area != North && area != South)) return NMB_PLACE_NONE;
    out->session_guid = session;
    out->area = area;
    out->island = area == North ? 1 : 2;
    wcscpy_s(out->map_path, area == North ? L"data\\Sessions/North.a7m" : L"s\x00e4.a7m");
    out->path_length = uint32_t(wcslen(out->map_path));
    if (area == South) strcpy_s(out->label, "Crown");
    out->label_length = uint32_t(strlen(out->label));
    return NMB_PLACE_OK;
}
uint32_t __cdecl fake_planter(uint16_t type, uint32_t* guid) {
    *guid = broken || type > 1 ? 0 : type ? 50 : 1;
    return broken ? NMB_PLACE_UNAVAILABLE : *guid ? NMB_PLACE_OK : NMB_PLACE_NONE;
}
uint32_t home = 5000000;
uint32_t __cdecl fake_region(uint32_t* guid) {
    *guid = broken ? 0 : home;
    return broken ? NMB_PLACE_UNAVAILABLE : NMB_PLACE_OK;
}
const NmbPlaceApiV1 fakePlaces{sizeof fakePlaces, NMB_PLACE_VERSION, fake_session, fake_tile, fake_cursor, fake_island, fake_planter, fake_region};
template<class T> void put(uint8_t* at, size_t offset, T v) { std::memcpy(at + offset, &v, sizeof v); }
uint64_t p(const void* v) { return reinterpret_cast<uintptr_t>(v); }
void write_rules(const char* text) {
    wchar_t file[32768];
    GetModuleFileNameW(nullptr, file, DWORD(std::size(file)));
    std::ofstream(std::filesystem::path(file).replace_extension(L".rules.ini"), std::ios::binary) << text;
}
// Active mods as the host reports them
std::vector<std::pair<std::string, std::filesystem::path>> mods;
int __cdecl fake_mod(uint32_t i, char* id, uint32_t idBytes, wchar_t* root, uint32_t rootChars) {
    if (i >= mods.size()) return 0;
    strcpy_s(id, idBytes, mods[i].first.c_str());
    wcscpy_s(root, rootChars, mods[i].second.c_str());
    return 1;
}
void send_mods() {
    const NmbActiveMods list{sizeof list, uint32_t(mods.size()), fake_mod};
    const NmbEvent event{sizeof event, sizeof list, NMB_CAP_ACTIVE_MODS, 1, &list};
    CHECK(modsEvent(&event, nullptr) == NMB_VOTE_NONE);
}
bool logged(const char* text) {
    return std::any_of(logs.begin(), logs.end(), [&](auto& line) { return line.find(text) != std::string::npos; });
}
}

int main() {
    auto full = mock();
    auto& api = full.prefix.prefix.prefix.base;
    // Rejections must leave nothing registered.
    write_rules("[Session 100]\noops");
    info.executable_sha256 = scope::Profiles[1].sha256;
    full.prefix.place = &fakePlaces;
    CHECK(Initialize(&api) == 1 && hooks.size() == SiteCount && logged("own rules ignored, line 2") && rules().own.empty());
    write_rules("# empty");                                              // rules can still come from mods
    hooks.clear();
    CHECK(Initialize(&api) == 1 && hooks.size() == SiteCount);
    hooks.clear();
    settings.clear();
    // 1 is denied in the session but allowed on north. 2 is exclusive to crown. 3 is denied on north.
    write_rules("[Session 100]\ndeny=1,4,5\n[Session 100 path=north]\nallow=1\ndeny=3\n[Session 100 id=2]\ndeny=1010136\n[Session 100 id=1]\ndeny=119035\n[Session 100 label=crown]\nexclusive=2\nallow=4\n");
    info.executable_sha256 = "unknown";
    CHECK(!Initialize(&api) && hooks.empty());
    info.executable_sha256 = scope::Profiles[1].sha256;
    full.prefix.place = nullptr;
    CHECK(!Initialize(&api) && hooks.empty());                           // host without place queries
    api.size = sizeof(NmbApi);
    full.prefix.place = &fakePlaces;
    CHECK(settings.empty());
    CHECK(!Initialize(&api) && hooks.empty());                           // older host
    api.size = sizeof full;
    refuse = 4;
    CHECK(!Initialize(&api));
    // Without the icon filter the rules stay, and keep their place queries.
    hooks.clear();
    refuse = RegionCheck;                                                // and everything after it
    CHECK(Initialize(&api) == 1 && scope::places == &fakePlaces && hooks.size() == RegionCheck);
    refuse = -1;
    hooks.clear();
    full.match = nullptr;
    CHECK(Initialize(&api) == 1 && logs.back().find("cannot compare") != std::string::npos);
    full.match = &matchTable;
    hooks.clear();
    settings.clear();
    CHECK(Initialize(&api) == 1 && hooks.size() == SiteCount);
    CHECK(settings == std::vector<std::string>{"Rules"} && fingerprint().size() == 16);
    for (unsigned i = 0; i < hooks.size(); ++i) { // registration order decides nothing, but run() indexes by site
        for (unsigned k = i; k < hooks.size(); ++k) if (!std::strcmp(hooks[k].id, targets[i].id)) std::swap(hooks[i], hooks[k]);
        CHECK(!std::strcmp(hooks[i].id, targets[i].id) && hooks[i].rva == scope::Profiles[1].entries[i].rva);
    }

    auto where = scope::place(North);
    CHECK(where.session == 100 && where.island.known && where.island.id == 1 && where.island.path == "data/sessions/north.a7m" && where.island.label.empty());
    where = scope::place(South);
    CHECK(where.island.path == "s?.a7m" && where.island.label == "crown");
    where = scope::place(0x2000 | 9 << 6 | 1);
    CHECK(where.session == 100 && !where.island.known);
    session = 0;
    CHECK(!scope::place(North).session && scope::current().participant == 0xFFFF);
    session = 100;

    // Menu
    uint8_t cache[0x100]{}, entry[0x20]{};
    const auto menu = [&](uint32_t guid, uint8_t* e) {
        e[0x18] = e[0x19] = 1;
        CHECK(run(MenuLeaf, {p(cache), p(cache), guid}, [&] { return p(e); }) == p(e) && e[0x18] == 1);
        return e[0x19] == 1;
    };
    CHECK(!menu(1, entry) && menu(2, entry) && menu(3, entry));          // stored area: south
    cursor = North;
    CHECK(menu(1, entry) && !menu(2, entry) && !menu(3, entry) && menu(50, entry));
    CHECK(menu(3, cache + 0x88));                                        // shared default entry stays untouched
    cursor = 0;
    CHECK(!menu(1, entry) && menu(2, entry));                             // no island: session rules only

    CHECK(std::count(logs.begin(), logs.end(), "scope: session 100 path=data/sessions/north.a7m id=1") == 1);
    CHECK(std::count(logs.begin(), logs.end(), "scope: session 100 path=s?.a7m label=crown id=2") == 1);

    // Placement preview and its text
    uint8_t mode[0xC8]{}, params[0x40]{};
    const auto place_flags = [&](uint32_t guid, uint16_t where, uint16_t who, uint32_t vanilla) {
        uint32_t flags = 0;
        put(mode, 8, guid); put(params, 0x10, who); put(params, 0x12, where);
        run(PlacementCheck, {p(mode), p(&flags), p(params)}, [&] { flags = vanilla; return p(&flags); });
        return flags;
    };
    const auto text = [&](uint32_t flags, uint8_t valid) {
        uint32_t out[2]{7, valid};
        run(ErrorText, {p(mode), p(out), flags, 0, 0}, [&] { return p(out); });
        return out[1] ? out[0] : 0;
    };
    CHECK(place_flags(1, South, 0, 0) == 0x100 && text(0x100, 0) == BlockedText && text(0x200, 0) == 0 && text(0x120, 1) == 7);
    CHECK(place_flags(1, North, 0, 0) == 0 && text(0x100, 0) == 0);      // Vanilla's own region flag keeps no text
    CHECK(place_flags(1, South, 7, 0x20) == 0x120 && place_flags(1, South, 25, 0) == 0);

    put(mode, 0xC0, uint64_t{8});                                        // one object picked up: moving
    cursor = South;
    {
        uint32_t flags = 0;
        put(mode, 8, 1u); put(params, 0x10, uint16_t{0}); put(params, 0x12, South);
        run(PlacementCheck, {p(mode), p(&flags), p(params)}, [&] {
            CHECK(run(RegionCheck, {1}, [] { return 1; }));
            return p(&flags); });
        CHECK(!flags && text(0x100, 0) == 0 && !run(RegionCheck, {1}, [] { return 1; }));
    }
    put(mode, 0xC0, uint64_t{0});

    // Unique limit only inside a build or a list check, only for humans
    const auto limit = [&](uint32_t guid, uint16_t where, bool vanilla) {
        return run(UniqueLimit, {guid, where, 0}, [&] { return raw(vanilla); }) != 0;
    };
    const auto build = [&](uint16_t who, const std::function<uint64_t()>& body) {
        return run(BuildObject, {1, 1, p(params), who, p(params), raw(1.0f), 0, 0, 0, 0, 0}, body);
    };
    const auto list = [&](const std::function<uint64_t()>& body) { return run(ListCheck, {1, 1, 1, 1, 1, 0}, body); };
    CHECK(limit(1, South, true));
    build(0, [&] { CHECK(!limit(1, South, true) && limit(1, North, true) && !limit(50, South, false));
        build(25, [&] { CHECK(limit(1, South, true)); return 0; });
        CHECK(!limit(1, South, true)); return 0; });
    CHECK(limit(1, South, true));
    CHECK(list([&] { CHECK(!limit(1, South, true)); return 77; }) == 77);
    list([&] { CHECK(run(UniqueLimit, {1, South, uint64_t{5} << 32}, [] { return 1; })); return 0; }); // moved
    participant = 25;
    list([&] { CHECK(limit(1, South, true)); return 0; });
    participant = 0;

    // Streets
    int32_t pos[2]{20, 3};
    {
        const auto s = StreetTile;
        CHECK(!run(s, {1, p(pos), 1}, [] { return 1; }) && run(s, {1, p(pos), 50}, [] { return 1; }) && !run(s, {1, p(pos), 50}, [] { return 0; }));
        int32_t north[2]{3, 3}, water[2]{20, 20};
        CHECK(run(s, {1, p(north), 1}, [] { return 1; }) && !run(s, {1, p(north), 3}, [] { return 1; }) && !run(s, {1, p(water), 1}, [] { return 1; }));
    }
    const auto streets = [&](std::vector<uint32_t> v) {
        uintptr_t vec[3]{p(v.data()), p(v.data() + v.size()), p(v.data() + v.size())};
        const auto capacity = vec[2];
        run(BuildStreets, {1, p(vec), 1, 0}, [] { return 0; });
        CHECK(vec[0] == p(v.data()) && vec[2] == capacity);
        v.resize((vec[1] - vec[0]) / 4);
        return v;
    };
    const uint32_t n = 3 | 3 << 16, s = 20 | 3 << 16;
    CHECK((streets({n, 1, s, 1, s, 0, s, 50, n, 3}) == std::vector<uint32_t>{n, 1, s, 0, s, 50}));
    CHECK(streets({s, 4}).size() == 2 && streets({n, 4}).empty()); // x and z must not be swapped
    CHECK(streets({s, 1}).empty() && streets({}).empty());
    participant = 25;
    CHECK(streets({s, 1}).size() == 2);
    participant = 0;

    // Rails: path search and command. South denies the usual rails, north the African ones.
    const auto rail_path = [&](uint32_t guid, std::vector<int32_t> from, std::vector<int32_t> to, uint8_t vanilla) {
        uint8_t found[0x38]{};
        found[1] = 9;
        put(mode, 8, guid);
        CHECK(run(RailPath, {p(mode), p(found), p(from.data()), p(to.data()), 0}, [&] { found[0] = vanilla; return p(found); }) == p(found) && found[1] == 9);
        return found[0] != 0;
    };
    CHECK(!rail_path(1010136, {20, 3}, {25, 3}, 1) && rail_path(1010136, {3, 3}, {5, 3}, 1) && rail_path(50, {20, 3}, {25, 3}, 1));
    CHECK(!rail_path(1010136, {3, 3}, {20, 3}, 1) && !rail_path(1010136, {20, 3}, {3, 3}, 1) && !rail_path(1010136, {3, 3}, {5, 3}, 0));
    const auto rails = [&](uint16_t where) {
        uint8_t area[0x10]{}, manager[0x40]{};
        put(area, 8, where); put(manager, 0x30, p(area));
        bool built = false;
        run(BuildRails, {p(manager), 1, 1, 1}, [&] { built = true; return 0; });
        return built;
    };
    CHECK(!rails(South) && rails(North));
    home = 114327;
    CHECK(rails(South) && !rails(North));
    home = 5000000;
    participant = 25;
    CHECK(rails(South));
    participant = 0;
    broken = true;
    CHECK(rails(South) && rail_path(1010136, {20, 3}, {25, 3}, 1));
    broken = false;

    // Upgrades use the next GUID, blueprints their own
    uint8_t upgradable[0x10]{}, object[0x80]{}, asset[8]{}, other[8]{}, property[0x20]{};
    put(upgradable, 8, &object[0]); put(object, 0x18, &asset[0]);
    const auto upgrade = [&](uint32_t own, uint32_t next, uint16_t where, bool blueprint, uint16_t who, const void* asked) {
        put(object, 8, own); put(object, 0xC, who); put(object, 0x2C, where);
        put(object, 0x58, blueprint ? 0x20u : 0u); put(property, 0x10, next);
        return run(UpgradeCheck, {p(upgradable), 0, 0, 1}, [&] {
            run(UpgradeProperty, {p(asked)}, [&] { return p(property); });
            return 1; }) != 0;
    };
    CHECK(!upgrade(50, 1, South, false, 0, asset) && upgrade(50, 1, North, false, 0, asset) && upgrade(50, 1, South, false, 25, asset));
    CHECK(upgrade(1, 50, South, false, 0, asset) && !upgrade(1, 50, South, true, 0, asset));
    const auto offer = [&](uint16_t where) {
        put(object, 8, 50u); put(object, 0x2C, where); put(object, 0x58, 0u); put(property, 0x10, 1u);
        return run(UpgradeOffer, {p(upgradable)}, [&] { run(UpgradeProperty, {p(asset)}, [&] { return p(property); }); return 1; }) != 0;
    };
    CHECK(!offer(South) && offer(North));

    // Construct button of a blueprint
    const auto ready = [&](uint32_t guid, uint16_t where, uint16_t who, bool blueprint) {
        put(object, 8, guid); put(object, 0xC, who); put(object, 0x2C, where); put(object, 0x58, blueprint ? 0x20u : 1u);
        return run(BlueprintReady, {p(object), 0}, [] { return 1; }) != 0;
    };
    CHECK(!ready(1, South, 0, true) && ready(1, North, 0, true) && ready(1, South, 0, false) && ready(1, South, 25, true) && ready(50, South, 0, true));
    CHECK(!run(BlueprintReady, {p(object), 0}, [] { return 0; }));

    // Skyscrapers and downgrades get the object itself and find their target inside the check
    const auto change = [&](Site at, uint32_t target, uint16_t where, uint16_t who, bool related) {
        put(object, 8, 60u); put(object, 0xC, who); put(object, 0x2C, where); put(object, 0x58, 1u);
        uint8_t floors[0x80]{};
        put(floors, 0x78, target);
        auto args = std::vector<uint64_t>{p(object), 0};
        args.resize(at == SkyscraperOffer ? 1 : 2);
        return run(at, args, [&] {
            if (at != DowngradeCheck) run(SkyscraperProperty, {p(related ? asset : other)}, [&] { return p(floors); });
            else run(DowngradeTarget, {1, related ? 60u : 61u}, [&] { return target; });
            return 1; }) != 0;
    };
    for (auto at : {SkyscraperCheck, SkyscraperOffer, DowngradeCheck}) {
        CHECK(!change(at, 1, South, 0, true) && change(at, 1, North, 0, true) && change(at, 50, South, 0, true));
        CHECK(change(at, 1, South, 25, true) && change(at, 1, South, 0, false) && change(at, 0, South, 0, true));
        if (at != SkyscraperOffer) CHECK(!run(at, {p(object), 0}, [] { return 0; }));
    }
    // Windows see no next tier, the way back and skyscrapers have their own checks
    const auto no_next = [&](uint32_t target, uint16_t where, uint16_t who, int32_t kind) {
        put(object, 0xC, who); put(object, 0x2C, where);
        uint8_t state[0x194]{};
        put(state, 0x190, target);
        run(UpgradeState, {p(object), 0, uint64_t(kind)}, [&] { return p(state); });
        return state[0x14] != 0;
    };
    CHECK(no_next(1, South, 0, 0) && !no_next(1, North, 0, 0) && !no_next(50, South, 0, 0) && !no_next(0, South, 0, 0));
    CHECK(!no_next(1, South, 25, 0) && !no_next(1, South, 0, 1) && !no_next(1, South, 0, 2));
    CHECK(!run(UpgradeState, {p(object), 0, 0}, [] { return 0; }));

    uint8_t loose[0x80]{}; // outside a check nothing is remembered
    put(loose, 0x78, 1u);
    run(SkyscraperProperty, {p(asset)}, [&] { return p(loose); });
    run(DowngradeTarget, {1, 60}, [] { return 1; });
    CHECK(!local.skyscraperTarget && !local.downgradeTarget);

    // Trees: type 0 is building 1, type 1 is building 50
    int32_t rect[4]{1, 1, 5, 5};
    const auto manager = [&] { return run(TreeManager, {}, [&] { return p(rect); }) == p(rect); };
    int header = 7; // optional fields present in the message, one bit each
    const auto trees = [&](uint16_t type, uint16_t where) {
        uint8_t bytes[64], stream[0x20]{};
        std::memset(bytes, 0xCC, sizeof bytes);
        const int32_t start = 5;
        size_t to = start + (header & 1 ? 2 : 0) + (header & 2 ? 4 : 0) + (header & 4 ? 2 : 0);
        put(bytes, to, type); put(bytes, to + 2, 9); put(bytes, to + 6, where);
        put(stream, 0, p(bytes)); put(stream, 8, start);
        for (int i = 0; i < 3; ++i) stream[0x18 + i] = header >> i & 1;
        const uint64_t message = p(stream);
        bool planted = false, later = false;
        run(TreeCommand, {p(&message)}, [&] { planted = manager(); later = manager(); return 0; });
        CHECK(read<int32_t>(p(stream), 8) == start && later);
        return planted;
    };
    for (header = 0; header < 8; ++header) CHECK(!trees(0, South) && trees(0, North));
    header = 5;
    run(TreeCommand, {0}, [&] { CHECK(manager()); return 0; });
    CHECK(manager()); // outside a command
    {   // a command that ends before it asks for the manager leaves nothing behind
        uint8_t bytes[16]{}, stream[0x20]{};
        put(bytes, 6, South);
        put(stream, 0, p(bytes));
        const uint64_t message = p(stream);
        run(TreeCommand, {p(&message)}, [&] { CHECK(local.treeType == 0); return 0; });
        CHECK(manager());
    }
    uint8_t treeMode[0x10]{};
    const auto tree_tiles = [&](uint32_t guid) { // two islands in one preview, then blocked ground
        put(treeMode, 8, guid);
        unsigned free = 0;
        run(TreePreview, {p(treeMode), 0, 0, 0}, [&] {
            unsigned at = 0;
            for (auto where : {South, South, North, South})
                free |= unsigned(run(TreeTile, {1, 2, 3, where, p(rect)}, [] { return 1; }) != 0) << at++;
            CHECK(!run(TreeTile, {1, 2, 3, North, p(rect)}, [] { return 0; }));
            return 0; });
        return free;
    };
    CHECK(tree_tiles(1) == 4 && tree_tiles(50) == 15 && tree_tiles(1) == 4);
    CHECK(run(TreeTile, {1, 2, 3, South, p(rect)}, [] { return 1; }));     // execution asks without a preview
    CHECK(!trees(0, South) && trees(0, North) && trees(1, South) && trees(2, South));
    participant = 25;
    CHECK(trees(0, South));
    participant = 0;

    // Chain nodes follow the cursor's island, the quick access bar only the session
    const auto region = [&](uint32_t guid, bool vanilla) { return run(RegionCheck, {guid}, [&] { return raw(vanilla); }) != 0; };
    // A tooltip asks the same region question, but would name a region
    run(TooltipData, {0, 0, 0, 0, 0, 0}, [&] { CHECK(region(1, true)); run(TooltipData, {0, 0, 0, 0, 0, 0}, [] { return 0; }); CHECK(region(1, true)); return 0; });
    CHECK(!region(1, true));
    cursor = South;
    CHECK(!region(1, true) && region(2, true) && region(50, true) && !region(50, false));
    using site::Pin;
    const std::vector<Pin> saved{{1, 0}, {50, 1}, {0, 0}, {5, 0}};
    auto live = saved;
    uintptr_t list3[3]{p(live.data()), p(live.data() + live.size()), p(live.data() + live.size())};
    const auto pins = [&] {
        std::vector<uint32_t> shown;
        run(PinBar, {7, 1, p(list3), 7}, [&] {
            const auto* v = reinterpret_cast<const uintptr_t*>(forwarded[2]);
            for (auto* at = reinterpret_cast<const Pin*>(v[0]); at != reinterpret_cast<const Pin*>(v[1]); ++at) shown.push_back(at->guid | at->group << 16);
            return 0; });
        CHECK(!std::memcmp(live.data(), saved.data(), saved.size() * sizeof(Pin)));
        return shown;
    };
    for (auto at : {South, North, uint16_t(0)}) {                         // 1 is allowed on north, 5 nowhere
        cursor = at;
        CHECK((pins() == std::vector<uint32_t>{1, 50 | 1 << 16, 0, 0}) && forwarded[2] != p(list3));
    }
    cursor = North;
    CHECK(region(1, true));
    session = 101;
    CHECK(pins().size() == 4 && forwarded[2] == p(list3));
    session = 100;
    list3[1] = list3[0];
    CHECK(pins().empty() && forwarded[2] == p(list3));
    list3[1] = list3[2];
    cursor = 0;

    CHECK(upgrade(50, 1, South, false, 0, other));                       // property of an unrelated asset
    run(UpgradeProperty, {p(asset)}, [&] { return p(property); });
    CHECK(!local.upgradeTarget);

    // Without an answer or with a bad pointer Vanilla decides
    broken = true;
    CHECK(menu(1, entry) && limit(1, South, true) && place_flags(1, South, 0, 0) == 0 && streets({s, 1}).size() == 2
        && trees(0, South) && tree_tiles(1) == 15 && change(SkyscraperCheck, 1, South, 0, true) && change(DowngradeCheck, 1, South, 0, true) && region(1, true) && pins().size() == 4 && forwarded[2] == p(list3));
    list([&] { CHECK(limit(1, South, true)); return 0; });
    broken = false;
    CHECK(!faults.load());
    CHECK(run(StreetTile, {1, 0x10, 1}, [] { return 1; }) && faults.load() == 1);

    // Rules from active mods, below the own file: 60 only in mods, 1 allowed on north by the own file.
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    const auto root = std::filesystem::path(temp) / (L"scope-mods-" + std::to_wstring(GetCurrentProcessId()));
    const auto mod = [&](const wchar_t* folder, const char* id, const char* text) {
        std::filesystem::create_directories(root / folder);
        if (text) std::ofstream(root / folder / L"SessionBuildMenu.rules.ini", std::ios::binary) << text;
        mods.emplace_back(id, root / folder);
    };
    faults = 0;
    const auto ownOnly = fingerprint();
    mod(L"\u00c4 one", "One", "[Session 100 path=north]\nexclusive=60\ndeny=1\n[Session 100]\nallow=61");
    mod(L"two", "Two", "[Session 100]\ndeny=61");
    mod(L"broken", "Broken", "[Session 100]\ndeny=62\noops");
    mod(L"index", "Index", "[Session 100 id=1]\ndeny=62");
    mod(L"none", "None", nullptr);
    CHECK(!denied(60, South) && !denied(61, South));
    send_mods();
    CHECK(denied(60, South) && !denied(60, North) && denied(61, North) && !denied(62, North));
    CHECK(!denied(1, North) && denied(1, South));           // own file first
    CHECK(logged("rules of mod Broken ignored, line 3") && logged("rules of mod Index ignored, line 1") && !logged("None")
        && logged("mod One allows and mod Two denies 61 in [Session 100], denied") && logged("rules from 2 mods") && logged(": One Two"));
    const auto merged = fingerprint();
    CHECK(merged != ownOnly);
    std::reverse(mods.begin(), mods.end());
    send_mods();
    CHECK(fingerprint() == merged);
    mods.clear();
    send_mods();
    CHECK(fingerprint() == ownOnly && !denied(60, South) && denied(1, South));
    std::error_code gone;
    std::filesystem::remove_all(root, gone);
    std::printf("callbacks: %d failures\n", failures);
    return failures != 0;
}
