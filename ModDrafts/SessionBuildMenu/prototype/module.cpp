// Prototype: buildings per session and island, without touching unlock state or AssociatedRegions.
// The module only removes permissions that Vanilla has already granted.
#include "context.h"
#include "profiles.h"
#include "match_api.h"
#include "active_mods_api.h"
#include "module_api.h"
#include "typed_hook.h"
#include <Windows.h>
#include <atomic>
#include <cstring>
#include <filesystem>
#include <functional>
#include <fstream>
#include <iterator>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

static_assert(NMB_ABI_VERSION == 4, "Requires the NativeModBase SDK 4 headers");
namespace {
// Only for objects the host lent to this callback, and objects they own.
template<class T> T read(uintptr_t base, size_t offset) {
    T value;
    std::memcpy(&value, reinterpret_cast<const void*>(base + offset), sizeof value);
    return value;
}
// Replaced as a whole when the active mods change. Callbacks may still read the previous rules,
// so these are kept until the game ends. That happens in the menu only and is rare.
std::atomic<const scope::Ruleset*> active{};
std::vector<std::unique_ptr<const scope::Ruleset>> kept;
std::mutex publishing;
const scope::Ruleset& rules() noexcept { return *active.load(std::memory_order_acquire); }
const NmbApi* host{};
std::atomic<uint32_t> faults{};

// A failed read must leave Vanilla's answer alone.
template<class F> void guarded(F body) noexcept {
    __try { body(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        if (faults.fetch_add(1) == 0 && host) host->log("scope: a guarded callback failed, Vanilla result kept");
    }
}
constexpr uint32_t RegionFlag = 0x100;
constexpr uint32_t BlockedText = 163101; // Vanilla text for blocked ground
constexpr uint16_t NoHuman = 0xFFFF;
bool human(uint16_t participant) { return participant < 8; } // Human0 to Human7

// Names each island once in the host log, so rules can be written without other tools.
void report(const scope::Place& place) {
    static std::atomic<uint64_t> seen[256];
    if (!place.island.known) return;
    const auto key = std::hash<std::string>{}(place.island.path + '|' + std::to_string(place.session)) | 1;
    for (auto& slot : seen) {
        uint64_t old = 0;
        if (slot.compare_exchange_strong(old, key)) {
            host->log(("scope: session " + std::to_string(place.session) + " path=" + place.island.path
                + (place.island.label.empty() ? "" : " label=" + place.island.label) + " id=" + std::to_string(place.island.id)).c_str());
            return;
        }
        if (old == key) return;
    }
}
bool denied(uint32_t guid, uint16_t area) {
    if (!rules().mentions(guid)) return false;
    const auto place = scope::place(area);
    report(place);
    return rules().denied(guid, place);
}

struct Local {
    uint16_t admission = NoHuman;       // participant while a build or list check runs
    uintptr_t blockedMode{};            // build mode whose preview this module blocked
    uintptr_t upgradeAsset{};
    uint32_t upgradeTarget{};
    uintptr_t skyscraperAsset{};
    uint32_t skyscraperTarget{};
    uint32_t downgradeFrom{}, downgradeTarget{};
    int treeType = -1, treeCommandArea{}; // tree command being executed, until it is decided
    uint32_t tree{};                    // planter while its preview runs
    uint16_t treeArea{};                // last island checked in this preview
    bool treeDenied{};
    int tooltips{};                     // building data being read for a tooltip
    bool moving{};                      // preview of an existing building that is being moved
};
thread_local Local local;

namespace site {
void MenuLeaf_after(NmbFrame* f, void*) {
    guarded([&] {
        const auto guid = nmb::argument<uint32_t>(*f, 2);
        if (!rules().mentions(guid)) return;
        auto* entry = nmb::mutable_object<uint8_t>(*f, NMB_RESULT_SLOT);
        // Unknown GUIDs share one default entry inside the cache.
        if (!entry || reinterpret_cast<uintptr_t>(entry) == nmb::identity(*f, 0) + 0x88 || !entry[0x19]) return;
        if (denied(guid, scope::cursor_area())) entry[0x19] = 0;
    });
}
// Tooltips keep Vanilla's answer. They would name a region, which is wrong for a denied island.
void TooltipData_before(NmbFrame*, void*) { ++local.tooltips; }
void TooltipData_after(NmbFrame*, void*) { --local.tooltips; }
// Vanilla's test for "buildable in this region". It has UI callers only: chain nodes, menu
// buttons, the preview and an infotip. A denied chain node looks like one of another region.
void RegionCheck_after(NmbFrame* f, void*) {
    if (local.tooltips || local.moving) return;
    guarded([&] {
        const auto guid = nmb::argument<uint32_t>(*f, 0);
        if (nmb::result<bool>(*f) && rules().mentions(guid) && denied(guid, scope::cursor_area())) nmb::set_result(*f, false);
    });
}
// The quick access bar draws the player's saved list. It gets a copy with empty slots,
// so the saved list stays complete. Vanilla redraws the bar when a session is entered, not
// when the island changes. A building that any island allows must therefore stay visible.
struct Pin { uint32_t guid; uint8_t group, unused[3]; };
static_assert(sizeof(Pin) == 8);
void PinBar_before(NmbFrame* f, void*) {
    guarded([&] {
        const auto* list = nmb::object<uint8_t>(*f, 2); // std::vector<Pin>: begin, end, capacity
        if (!list) return;
        const auto at = reinterpret_cast<uintptr_t>(list);
        const auto begin = read<uintptr_t>(at, 0), end = read<uintptr_t>(at, 8);
        if (!begin || end <= begin || (end - begin) % sizeof(Pin)) return;
        thread_local std::vector<Pin> pins;
        thread_local uintptr_t copy[3];
        pins.assign(reinterpret_cast<const Pin*>(begin), reinterpret_cast<const Pin*>(end));
        bool changed = false;
        const auto session = scope::current().session_guid;
        for (auto& pin : pins) if (rules().denied_everywhere(pin.guid, session)) {
            pin = {};
            changed = true;
        }
        if (!changed) return;
        copy[0] = reinterpret_cast<uintptr_t>(pins.data());
        copy[1] = copy[2] = copy[0] + pins.size() * sizeof(Pin);
        nmb::replace_pointer(*f, 2, copy);
    });
}
// Moving keeps Vanilla's rules, a denied building may stay and change its place.
void PlacementCheck_before(NmbFrame* f, void*) {
    guarded([&] {
        const auto mode = nmb::identity(*f, 0);
        local.moving = mode && read<uintptr_t>(mode, 0xB8) != read<uintptr_t>(mode, 0xC0); // objects picked up
    });
}
void PlacementCheck_after(NmbFrame* f, void*) {
    const bool moving = local.moving;
    local.moving = false;
    guarded([&] {
        const auto mode = nmb::identity(*f, 0);
        if (local.blockedMode == mode) local.blockedMode = 0;
        if (moving) return;
        auto* flags = nmb::mutable_object<uint32_t>(*f, 1);
        const auto* params = nmb::object<uint8_t>(*f, 2);
        if (!mode || !flags || !params) return;
        const auto at = reinterpret_cast<uintptr_t>(params);
        if (!human(read<uint16_t>(at, 0x10)) || !denied(read<uint32_t>(mode, 8), read<uint16_t>(at, 0x12))) return;
        *flags |= RegionFlag;
        local.blockedMode = mode;
    });
}
void ErrorText_after(NmbFrame* f, void*) {
    guarded([&] {
        if (!local.blockedMode || local.blockedMode != nmb::identity(*f, 0)) return;
        // Vanilla reports the highest flag and has no text for this one.
        if ((nmb::argument<uint32_t>(*f, 2) & 0xFFF) >> 8 != 1) return;
        auto* out = nmb::mutable_object<uint8_t>(*f, 1);
        if (!out || out[4]) return;
        std::memcpy(out, &BlockedText, sizeof BlockedText);
        out[4] = 1;
    });
}
// Upgrade state of a house for windows, portraits and tooltips. Vanilla recomputes it on every call.
void UpgradeState_after(NmbFrame* f, void*) {
    guarded([&] {
        const auto* object = nmb::object<uint8_t>(*f, 0);
        if (!object || nmb::argument<int32_t>(*f, 2)) return; // 0 = next tier, 1 = previous tier, 2 = skyscraper
        auto* state = nmb::mutable_object<uint8_t>(*f, NMB_RESULT_SLOT);
        const auto target = state ? read<uint32_t>(reinterpret_cast<uintptr_t>(state), 0x190) : 0;
        const auto at = reinterpret_cast<uintptr_t>(object);
        if (target && human(read<uint16_t>(at, 0xC)) && denied(target, read<uint16_t>(at, 0x2C)))
            state[0x14] = 1; // "there is no next tier"
    });
}
void tile(NmbFrame* f) {
    guarded([&] {
        const auto guid = nmb::argument<uint32_t>(*f, 2);
        const auto* pos = nmb::object<int32_t>(*f, 1);
        if (!pos || !nmb::result<bool>(*f) || !rules().mentions(guid)) return;
        if (denied(guid, scope::tile_area(pos[0], pos[1]))) nmb::set_result(*f, false);
    });
}
void StreetTile_after(NmbFrame* f, void*) { tile(f); }
// Rails search their own path between two points. Without a path the mode shows and builds nothing.
void RailPath_after(NmbFrame* f, void*) {
    guarded([&] {
        const auto mode = nmb::identity(*f, 0);
        auto* path = nmb::mutable_object<uint8_t>(*f, 1); // starts with "found"
        if (!mode || !path || !path[0]) return;
        const auto guid = read<uint32_t>(mode, 8);
        if (!rules().mentions(guid)) return;
        for (unsigned end : {2u, 3u}) {
            const auto* pos = nmb::object<int32_t>(*f, end);
            if (pos && denied(guid, scope::tile_area(pos[0], pos[1]))) path[0] = 0;
        }
    });
}
// The rail command names an island and its new edges, but no GUID.
void BuildRails_before(NmbFrame* f, void*) {
    guarded([&] {
        const auto* rails = nmb::object<uint8_t>(*f, 0); // railway manager of one island
        const auto area = rails ? read<uintptr_t>(reinterpret_cast<uintptr_t>(rails), 0x30) : 0;
        if (!area || !human(scope::current().participant)) return;
        const auto guid = scope::rail();
        if (guid && denied(guid, read<uint16_t>(area, 8))) nmb::skip<uint64_t>(*f, 0); // before cost and building
    });
}

// E54FB0 also answers text queries. Only these two callers may be filtered, and only for new
// buildings: a moved one is passed as third argument.
void enter(NmbFrame* f, uint16_t participant) {
    f->state = local.admission;
    local.admission = participant;
}
void ListCheck_before(NmbFrame* f, void*) { enter(f, scope::current().participant); }
void ListCheck_after(NmbFrame* f, void*) { local.admission = uint16_t(f->state); }
void BuildObject_before(NmbFrame* f, void*) { enter(f, nmb::argument<uint16_t>(*f, 3)); }
void BuildObject_after(NmbFrame* f, void*) { local.admission = uint16_t(f->state); }
void UniqueLimit_after(NmbFrame* f, void*) {
    guarded([&] {
        if (human(local.admission) && nmb::result<bool>(*f) && !nmb::argument<uint64_t>(*f, 2)
            && denied(nmb::argument<uint32_t>(*f, 0), nmb::argument<uint16_t>(*f, 1)))
            nmb::set_result(*f, false);
    });
}
void BuildStreets_before(NmbFrame* f, void*) {
    guarded([&] {
        auto* tiles = nmb::mutable_object<uintptr_t>(*f, 1); // std::vector<int32_t>: begin, end, capacity
        if (!tiles || !human(scope::current().participant) || tiles[1] < tiles[0] || (tiles[1] - tiles[0]) % 8) return;
        auto* to = reinterpret_cast<uint32_t*>(tiles[0]);
        for (auto* from = to; from != reinterpret_cast<uint32_t*>(tiles[1]); from += 2) {
            const uint32_t pos = from[0], guid = from[1];
            // GUID 0 demolishes and stays possible everywhere.
            if (guid && rules().mentions(guid) && denied(guid, scope::tile_area(pos & 0xFFFF, pos >> 16))) continue;
            to[0] = pos;
            to[1] = guid;
            to += 2;
        }
        tiles[1] = reinterpret_cast<uintptr_t>(to);
    });
}
// The host needs the entry of BuildTrees itself for additional tree types. The type is
// therefore read from the message before its receiver consumes it, without moving the stream.
void TreeCommand_before(NmbFrame* f, void*) {
    guarded([&] {
        local.treeType = -1;
        const auto* message = nmb::object<uint8_t>(*f, 0);
        const auto stream = message ? read<uintptr_t>(reinterpret_cast<uintptr_t>(message), 0) : 0;
        if (!stream) return;
        // Participant, session and area are optional, a flag tells whether each is present.
        const auto skip = (read<uint8_t>(stream, 0x18) ? 2 : 0) + (read<uint8_t>(stream, 0x19) ? 4 : 0)
            + (read<uint8_t>(stream, 0x1A) ? 2 : 0);
        const auto at = read<uintptr_t>(stream, 0) + read<int32_t>(stream, 8) + skip;
        const auto type = read<uint16_t>(at, 0);
        local.treeCommandArea = read<uint16_t>(at, 6); // behind the 32-bit tree count
        local.treeType = type;
    });
}
void TreeCommand_after(NmbFrame*, void*) { local.treeType = -1; }
// First call of BuildTrees. Without a tree manager it returns before cost and planting.
// The receiver has selected participant and session by then, so every peer decides alike.
void TreeManager_after(NmbFrame* f, void*) {
    if (local.treeType < 0) return;
    const auto type = uint16_t(local.treeType);
    local.treeType = -1; // later calls belong to a command that is allowed
    guarded([&] {
        if (!human(scope::current().participant)) return;
        const auto guid = scope::planter(type);
        if (guid && denied(guid, uint16_t(local.treeCommandArea))) nmb::replace_pointer(*f, NMB_RESULT_SLOT, nullptr);
    });
}
// Preview only. The planter is a field of the build mode, the tile check does not receive it.
void TreePreview_before(NmbFrame* f, void*) {
    guarded([&] {
        local.tree = 0;
        local.treeArea = 0;
        local.treeDenied = false;
        const auto* mode = nmb::object<uint8_t>(*f, 0);
        const auto guid = mode ? read<uint32_t>(reinterpret_cast<uintptr_t>(mode), 8) : 0;
        if (rules().mentions(guid)) local.tree = guid;
    });
}
void TreePreview_after(NmbFrame*, void*) { local.tree = 0; }
void TreeTile_after(NmbFrame* f, void*) {
    guarded([&] {
        if (!local.tree || !nmb::result<bool>(*f)) return;
        // One preview asks for many tiles of the same island.
        const auto area = nmb::argument<uint16_t>(*f, 3);
        if (area != local.treeArea) {
            local.treeDenied = denied(local.tree, area);
            local.treeArea = area;
        }
        if (local.treeDenied) nmb::set_result(*f, false);
    });
}
// Also used for the question whether an upgrade exists at all.
void UpgradeCheck_before(NmbFrame* f, void*) {
    guarded([&] {
        local.upgradeAsset = 0;
        local.upgradeTarget = 0;
        const auto* upgradable = nmb::object<uint8_t>(*f, 0);
        const auto object = upgradable ? read<uintptr_t>(reinterpret_cast<uintptr_t>(upgradable), 8) : 0;
        if (object) local.upgradeAsset = read<uintptr_t>(object, 0x18);
    });
}
// Vanilla resolves the Upgradable property itself during the check. Observing it avoids a second lookup.
void UpgradeProperty_after(NmbFrame* f, void*) {
    guarded([&] {
        const auto* property = nmb::object<uint8_t>(*f, NMB_RESULT_SLOT);
        if (property && local.upgradeAsset && nmb::identity(*f, 0) == local.upgradeAsset)
            local.upgradeTarget = read<uint32_t>(reinterpret_cast<uintptr_t>(property), 0x10);
    });
}
void UpgradeCheck_after(NmbFrame* f, void*) {
    guarded([&] {
        const auto next = local.upgradeTarget;
        local.upgradeAsset = 0;
        local.upgradeTarget = 0;
        const auto* upgradable = nmb::object<uint8_t>(*f, 0);
        const auto object = upgradable ? read<uintptr_t>(reinterpret_cast<uintptr_t>(upgradable), 8) : 0;
        if (!object || !nmb::result<bool>(*f) || !human(read<uint16_t>(object, 0xC))) return;
        const bool blueprint = read<uint32_t>(object, 0x58) & 0x20;
        if (denied(blueprint ? read<uint32_t>(object, 8) : next, read<uint16_t>(object, 0x2C))) nmb::set_result(*f, false);
    });
}
// Vanilla's "can be built now" for a blueprint. Only windows ask, for the construct button.
void BlueprintReady_after(NmbFrame* f, void*) {
    guarded([&] {
        const auto* object = nmb::object<uint8_t>(*f, 0);
        if (!object || !nmb::result<bool>(*f)) return;
        const auto at = reinterpret_cast<uintptr_t>(object);
        if (read<uint32_t>(at, 0x58) & 0x20 && human(read<uint16_t>(at, 0xC))
            && denied(read<uint32_t>(at, 8), read<uint16_t>(at, 0x2C))) nmb::set_result(*f, false);
    });
}
void deny_change(NmbFrame* f, uint32_t target) {
    const auto* object = nmb::object<uint8_t>(*f, 0);
    if (!object || !target || !nmb::result<bool>(*f)) return;
    const auto at = reinterpret_cast<uintptr_t>(object);
    if (human(read<uint16_t>(at, 0xC)) && denied(target, read<uint16_t>(at, 0x2C))) nmb::set_result(*f, false);
}
// Skyscraper floors are upgrades with their own check and their own target property.
// The check receives the game object itself. Display and execution share it.
// SkyscraperOffer only asks whether a next floor exists, the building window needs it for its button.
void SkyscraperCheck_before(NmbFrame* f, void*) {
    guarded([&] {
        local.skyscraperTarget = 0;
        const auto* object = nmb::object<uint8_t>(*f, 0);
        local.skyscraperAsset = object ? read<uintptr_t>(reinterpret_cast<uintptr_t>(object), 0x18) : 0;
    });
}
void SkyscraperProperty_after(NmbFrame* f, void*) {
    guarded([&] {
        const auto* property = nmb::object<uint8_t>(*f, NMB_RESULT_SLOT);
        if (property && local.skyscraperAsset && nmb::identity(*f, 0) == local.skyscraperAsset)
            local.skyscraperTarget = read<uint32_t>(reinterpret_cast<uintptr_t>(property), 0x78);
    });
}
void SkyscraperCheck_after(NmbFrame* f, void*) {
    guarded([&] {
        const auto target = local.skyscraperTarget;
        local.skyscraperAsset = 0;
        local.skyscraperTarget = 0;
        deny_change(f, target);
    });
}
// Residences and skyscrapers can step back to the building before them.
void DowngradeCheck_before(NmbFrame* f, void*) {
    guarded([&] {
        local.downgradeTarget = 0;
        const auto* object = nmb::object<uint8_t>(*f, 0);
        local.downgradeFrom = object ? read<uint32_t>(reinterpret_cast<uintptr_t>(object), 8) : 0;
    });
}
void DowngradeTarget_after(NmbFrame* f, void*) {
    if (local.downgradeFrom && nmb::argument<uint32_t>(*f, 1) == local.downgradeFrom)
        local.downgradeTarget = nmb::result<uint32_t>(*f);
}
void DowngradeCheck_after(NmbFrame* f, void*) {
    guarded([&] {
        const auto target = local.downgradeTarget;
        local.downgradeFrom = 0;
        local.downgradeTarget = 0;
        deny_change(f, target);
    });
}
}

enum Site : unsigned {
#define SITE(name, id, ...) name,
#include "sites.def"
#undef SITE
    SiteCount
};
static_assert(SiteCount == std::size(scope::Profiles[0].entries));
struct Target { const char* id; NmbSignature layout; };
constexpr Target targets[] = {
#define SITE(name, id, ...) {id, nmb::signature<__VA_ARGS__>()},
#include "sites.def"
#undef SITE
};
constexpr uint64_t bit(unsigned slot) { return uint64_t{1} << slot; }

#ifdef SCOPE_COUNT
// Measuring build only: calls and time per entry, written to the host log every ten seconds.
struct Counter {
    NmbValueCallback before, after;
    std::atomic<uint64_t> calls, ticks;
} counters[SiteCount];
template<bool After> void __cdecl counted(NmbFrame* f, void* user) {
    auto& c = *static_cast<Counter*>(user);
    LARGE_INTEGER from, to, second;
    QueryPerformanceCounter(&from);
    if (const auto body = After ? c.after : c.before) body(f, nullptr);
    QueryPerformanceCounter(&to);
    c.ticks += to.QuadPart - from.QuadPart;
    if (!After) return;
    ++c.calls;
    static std::atomic<int64_t> last;
    auto old = last.load();
    QueryPerformanceFrequency(&second);
    if (to.QuadPart - old < 10 * second.QuadPart || !last.compare_exchange_strong(old, to.QuadPart)) return;
    std::string line = "count:";
    for (unsigned i = 0; i < SiteCount; ++i) if (const auto n = counters[i].calls.exchange(0))
        line += std::string(" ") + targets[i].id + "=" + std::to_string(n) + "/" + std::to_string(counters[i].ticks.exchange(0) * 1000000 / second.QuadPart) + "us";
    host->log(line.c_str());
}
#endif
bool add(const scope::Profile& profile, Site at, NmbValueCallback before, NmbValueCallback after,
         NmbPointerAccess pointers = {}, uint32_t permissions = 0) {
    NmbDetour d{};
    d.size = sizeof d;
    d.rva = profile.entries[at].rva;
    d.signature = NMB_GENERIC;
    d.permissions = permissions;
    d.sha256 = profile.sha256;
    d.bytes = profile.entries[at].bytes;
    d.length = scope::EntryBytes;
    d.id = targets[at].id;
    d.layout = targets[at].layout;
    d.before = before;
    d.after = after;
    d.pointers = pointers;
#ifdef SCOPE_COUNT
    counters[at].before = before;
    counters[at].after = after;
    d.user = &counters[at];
    d.before = counted<false>;
    d.after = counted<true>;
#endif
    return host->add_detour(&d) != 0;
}

void publish(scope::Ruleset next) {
    std::lock_guard guard(publishing);
    kept.push_back(std::make_unique<const scope::Ruleset>(std::move(next)));
    active.store(kept.back().get(), std::memory_order_release);
}
void format_fingerprint(char* out, size_t size) {
    sprintf_s(out, size, "%016llx", static_cast<unsigned long long>(rules().fingerprint()));
}
int __cdecl match_value(char* out, uint32_t size, void*) {
    if (size < 17) return 0;
    format_fingerprint(out, size);
    return 1;
}
// False only if the file exists and is unusable.
bool read_rules(const std::filesystem::path& file, scope::Rules& out, bool shipped, std::string& error) {
    std::error_code failed;
    if (!std::filesystem::exists(file, failed) && !failed) return true;
    std::ifstream in(file, std::ios::binary);
    const std::string text{std::istreambuf_iterator<char>(in), {}};
    if (!in.is_open() || in.bad()) return error = "file unreadable", false;
    return out.parse(text, error, shipped);
}
// The file beside this module. The host has already laid the player's copy over it.
bool own_rules(scope::Rules& out, std::string& error) {
    HMODULE self = nullptr;
    wchar_t file[32768];
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&own_rules), &self)) return error = "module path", false;
    const auto size = GetModuleFileNameW(self, file, DWORD(std::size(file)));
    if (!size || size >= std::size(file)) return error = "module path", false;
    return read_rules(std::filesystem::path(file).replace_extension(L".rules.ini"), out, false, error);
}
// Every active mod can bring SessionBuildMenu.rules.ini in its main folder.
uint32_t __cdecl on_mods(const NmbEvent* event, void*) try {
    if (!event || event->payload_size < sizeof(NmbActiveMods)) return NMB_VOTE_NONE;
    const auto& mods = *static_cast<const NmbActiveMods*>(event->payload);
    std::map<std::string, scope::Rules> files; // by ModID, so the log does not depend on the load order
    std::vector<wchar_t> root(32768);
    for (uint32_t i = 0; i < mods.mods; ++i) {
        char id[256];
        if (!mods.mod(i, id, sizeof id, root.data(), uint32_t(root.size()))) continue;
        scope::Rules one;
        std::string error;
        if (!read_rules(std::filesystem::path(root.data()) / L"SessionBuildMenu.rules.ini", one, true, error))
            host->log(("scope: rules of mod " + std::string(id) + " ignored, " + error).c_str());
        else if (!one.empty()) files[id] = std::move(one);
    }
    scope::Ruleset next{{}, rules().own};
    std::string names;
    for (const auto& [id, one] : files) {
        for (const auto& [other, two] : files) for (const auto& what : one.conflicts(two))
            host->log(("scope: mod " + id + " allows and mod " + other + " denies " + what + ", denied").c_str());
        next.mods.merge(one);
        names += " " + id;
    }
    publish(std::move(next));
    char print[17];
    format_fingerprint(print, sizeof print);
    host->log(("scope: rules from " + std::to_string(files.size()) + " mods, fingerprint " + print + (names.empty() ? "" : ":") + names).c_str());
    return NMB_VOTE_NONE;
} catch (...) { return NMB_VOTE_NONE; }

int __cdecl Initialize(const NmbApi* api) try {
    if (!api || api->size < sizeof(NmbApi) || api->version != NMB_ABI_VERSION || !api->host_info || !api->log
        || !api->begin_group || !api->submit_group || !api->add_detour || !api->activation_state
        || api->activation_state() != NMB_CAP_PREPARED) return 0;
    const auto* info = api->host_info();
    if (!info || info->size < sizeof(NmbHostInfo) || !info->executable_sha256) return 0;
    host = api;
    const scope::Profile* profile = nullptr;
    for (const auto& p : scope::Profiles) if (!std::strcmp(p.sha256, info->executable_sha256)) profile = &p;
    if (!profile) return api->log("scope: executable not audited, disabled"), 0;
    // One broken file must not disable the rules of other mods. The comparison shows differences.
    scope::Ruleset first;
    std::string error;
    if (!own_rules(first.own, error)) api->log(("scope: own rules ignored, " + error).c_str());
    publish(std::move(first));

    // One group: a missing entry must not leave a menu filter without enforcement, or the reverse.
    if (!api->begin_group("scope-rules")) return 0;
    constexpr auto result = NMB_RESULT_BIT;
    const bool ready =
        (scope::places = NmbRequestPlace(api)) != nullptr
        && add(*profile, MenuLeaf, nullptr, site::MenuLeaf_after, {bit(0), 0, result, 0})
        && add(*profile, PlacementCheck, site::PlacementCheck_before, site::PlacementCheck_after, {bit(0), bit(2), bit(1), 0})
        && add(*profile, StreetTile, nullptr, site::StreetTile_after, {0, bit(1), 0, 0}, NMB_EDIT_RESULT)
        && add(*profile, RailPath, nullptr, site::RailPath_after, {bit(0), bit(2) | bit(3), bit(1), 0})
        && add(*profile, BuildRails, site::BuildRails_before, nullptr, {0, bit(0), 0, 0}, NMB_SKIP)
        && add(*profile, ListCheck, site::ListCheck_before, site::ListCheck_after)
        && add(*profile, BuildObject, site::BuildObject_before, site::BuildObject_after)
        && add(*profile, UniqueLimit, nullptr, site::UniqueLimit_after, {}, NMB_EDIT_RESULT)
        && add(*profile, BuildStreets, site::BuildStreets_before, nullptr, {0, 0, bit(1), 0})
        && add(*profile, UpgradeCheck, site::UpgradeCheck_before, site::UpgradeCheck_after, {0, bit(0), 0, 0}, NMB_EDIT_RESULT)
        && add(*profile, UpgradeOffer, site::UpgradeCheck_before, site::UpgradeCheck_after, {0, bit(0), 0, 0}, NMB_EDIT_RESULT)
        && add(*profile, TreeCommand, site::TreeCommand_before, site::TreeCommand_after, {0, bit(0), 0, 0})
        && add(*profile, TreeManager, nullptr, site::TreeManager_after, {0, 0, 0, result})
        && add(*profile, UpgradeProperty, nullptr, site::UpgradeProperty_after, {bit(0), result, 0, 0})
        && add(*profile, SkyscraperCheck, site::SkyscraperCheck_before, site::SkyscraperCheck_after, {0, bit(0), 0, 0}, NMB_EDIT_RESULT)
        && add(*profile, SkyscraperOffer, site::SkyscraperCheck_before, site::SkyscraperCheck_after, {0, bit(0), 0, 0}, NMB_EDIT_RESULT)
        && add(*profile, SkyscraperProperty, nullptr, site::SkyscraperProperty_after, {bit(0), result, 0, 0})
        && add(*profile, DowngradeCheck, site::DowngradeCheck_before, site::DowngradeCheck_after, {0, bit(0), 0, 0}, NMB_EDIT_RESULT)
        && add(*profile, DowngradeTarget, nullptr, site::DowngradeTarget_after);
    if (!api->submit_group(ready)) return api->log("scope: rules unavailable"), 0;

    // Local display only. Losing it must not disable the rules, and cannot separate two peers.
    if (api->begin_group("scope-icons")
        && !api->submit_group(NmbRequestPlace(api) != nullptr
            && add(*profile, RegionCheck, nullptr, site::RegionCheck_after, {}, NMB_EDIT_RESULT)))
        api->log("scope: chain filter unavailable");
    // The host owns this entry while additional regions are active.
    if (api->begin_group("scope-pins")
        && !api->submit_group(NmbRequestPlace(api) != nullptr
            && add(*profile, PinBar, site::PinBar_before, nullptr, {0, bit(2), 0, bit(2)})))
        api->log("scope: quick access bar filter unavailable");
    if (api->begin_group("scope-trees")
        && !api->submit_group(NmbRequestPlace(api) != nullptr
            && add(*profile, TreePreview, site::TreePreview_before, site::TreePreview_after, {0, bit(0), 0, 0})
            && add(*profile, TreeTile, nullptr, site::TreeTile_after, {}, NMB_EDIT_RESULT)))
        api->log("scope: tree preview filter unavailable");
    if (api->begin_group("scope-text")
        && !api->submit_group(add(*profile, ErrorText, nullptr, site::ErrorText_after, {bit(0), 0, bit(1), 0})))
        api->log("scope: error text unavailable");
    if (api->begin_group("scope-window")
        && !api->submit_group(add(*profile, UpgradeState, nullptr, site::UpgradeState_after, {0, bit(0), result, 0})))
        api->log("scope: upgrade button filter unavailable");
    if (api->begin_group("scope-tooltip")
        && !api->submit_group(add(*profile, TooltipData, site::TooltipData_before, site::TooltipData_after)))
        api->log("scope: denied buildings show a region warning in tooltips");
    if (api->begin_group("scope-blueprint")
        && !api->submit_group(NmbRequestPlace(api) != nullptr
            && add(*profile, BlueprintReady, nullptr, site::BlueprintReady_after, {0, bit(0), 0, 0}, NMB_EDIT_RESULT)))
        api->log("scope: blueprint button filter unavailable");
    if (api->begin_group("scope-mods") && !api->submit_group(api->subscribe(NMB_CAP_ACTIVE_MODS, on_mods, nullptr)))
        api->log("scope: host too old for rules from other mods");
    char fingerprint[17], line[96];
    format_fingerprint(fingerprint, sizeof fingerprint);
    sprintf_s(line, "scope: ready, fingerprint of own rules %s", fingerprint);
    api->log(line);
    // The host compares this between all peers of a multiplayer lobby.
    if (!NmbMatchLive(NmbGetMatch(api), "Rules", match_value, nullptr)) api->log("scope: host cannot compare rules in multiplayer");
    return 1;
} catch (...) { return 0; }

const NmbModule module{sizeof(NmbModule), NMB_ABI_VERSION, NMB_ABI_VERSION, 0,
    "serp.sessionbuildmenu", "0.7.0-prototype", Initialize};
}
#ifdef SCOPE_TEST
// Same linkage unit as the tests, which call the callbacks through the recorded descriptors.
#else
extern "C" __declspec(dllexport) const NmbModule* __cdecl NativeModDescribe() { return &module; }
#endif
