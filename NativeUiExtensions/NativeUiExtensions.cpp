// UI additions for Anno 1800: conditions, large ValidFrom values, asset values, ship list.
// All hooks belong to NativeModBase. This module never patches the game.
#include <windows.h>
#include <atomic>
#include <map>
#include <mutex>
#include <shared_mutex>
#include <utility>
#include "match_api.h"
#include "typed_hook.h"
#include "rules.h"
#include "sites.h"

namespace {
const NmbApi* host{};
int profile = -1;
bool numericBoolean{};

template<class T> T& field(void* object, size_t offset) { return *reinterpret_cast<T*>(static_cast<char*>(object) + offset); }
template<class T> const T& field(const void* object, size_t offset) { return *reinterpret_cast<const T*>(static_cast<const char*>(object) + offset); }
constexpr uint64_t slot(uint32_t index) { return UINT64_C(1) << index; }

// MSVC std::basic_string: buffer or pointer, size +0x10, capacity +0x18
template<class C> std::basic_string_view<C> stringAt(const void* text) {
    const size_t size = field<size_t>(text, 0x10), capacity = field<size_t>(text, 0x18);
    if (size > capacity || size > 0x10000) return {};
    return {capacity >= 16 / sizeof(C) ? field<const C*>(text, 0) : static_cast<const C*>(text), size};
}

// ---------------------------------------------------------------- conditions
thread_local int conditionDepth{};
thread_local bool compared{}; // the text comparison ran for the current condition

int operation(const void* element) { return field<int32_t>(element, 0x4C); }

void __cdecl conditionBefore(NmbFrame* frame, void*) {
    ++conditionDepth;
    frame->state = compared; // of an outer condition
    compared = false;
}
void __cdecl conditionAfter(NmbFrame* frame, void*) {
    if (conditionDepth) --conditionDepth;
    const bool reached = compared;
    compared = frame->state != 0;
    const void* element = nmb::object<void>(*frame, 1);
    if (!element) return;
    const int op = operation(element);
    // The game answers "no" for a missing property without reading the operator.
    if (op == ui::Missing) nmb::set_result<uint8_t>(*frame, nmb::result<uint8_t>(*frame) ? 0 : 1);
    // It answers "yes" for an object, also if only one side of " vs " is one.
    else if (!reached && op != ui::Exists && ui::comparesTwo(stringAt<char>(static_cast<const char*>(element) + 0x28)))
        nmb::set_result<uint8_t>(*frame, 0);
}
// Only reached when the expression returned a text.
void __cdecl compareBefore(NmbFrame* frame, void*) {
    compared = true;
    const void* element = nmb::object<void>(*frame, 1);
    const void* value = nmb::object<void>(*frame, 2);
    if (!element || !value) return;
    const std::wstring_view text = stringAt<wchar_t>(static_cast<const char*>(value) + 8);
    const int type = field<int32_t>(element, 0x48), op = operation(element);
    if (op == ui::Exists || op == ui::Missing) nmb::skip<uint8_t>(*frame, !text.empty());
    else if (ui::comparesTwo(stringAt<char>(static_cast<const char*>(element) + 0x28)))
        nmb::skip<uint8_t>(*frame, ui::compareTwo(text, type, op));
    else if (numericBoolean && type == ui::Boolean) {
        if (const auto number = ui::number(text))
            nmb::skip<uint8_t>(*frame, ui::compare<int>(op, *number != 0, field<uint8_t>(element, 0x50) != 0));
    }
}
// SessionGameObject marks the object it found as "missing" (2) before it asks
// the object for the rest of the path. Selection leaves "object" (3) there.
void __cdecl objectPathBefore(NmbFrame* frame, void*) {
    if (!conditionDepth) return;
    if (auto* state = nmb::mutable_object<int32_t>(*frame, 4); state && *state == 2) *state = 3;
}

// ---------------------------------------------------------------- value maps
std::shared_mutex mapMutex;
std::map<const void*, std::vector<double>> exactMaps; // only maps with large numbers
thread_local double argument{};          // 0: the last function argument was no large integer
thread_local const void* lastProperty{}; // last ValueAssetMap property the game looked up

size_t entryCount(const void* property, const ui::MapEntry*& entries) {
    entries = field<const ui::MapEntry*>(property, 0x10);
    const auto* end = field<const ui::MapEntry*>(property, 0x18);
    return entries && end > entries ? static_cast<size_t>(end - entries) : 0;
}
// XML node: name +8, value +0x10, value kind +0x18, first child +0x20, next +0x28
const void* child(const void* node, const char* name) {
    const size_t length = std::strlen(name);
    for (node = field<const void*>(node, 0x20); node; node = field<const void*>(node, 0x28)) {
        const char* own = field<const char*>(node, 8);
        // The game also accepts one trailing space.
        if (own && !std::strncmp(own, name, length) && (!own[length] || (own[length] == ' ' && !own[length + 1]))) return node;
    }
    return nullptr;
}
const char* nodeText(const void* node) {
    return node && field<int32_t>(node, 0x18) == -1 ? field<const char*>(node, 0x10) : nullptr;
}
bool isItem(const void* node) {
    const char* name = field<const char*>(node, 8);
    return name && (!_stricmp(name, "Item") || !_stricmp(name, "Item "));
}

void __cdecl mapLoadBefore(NmbFrame*, void*) { lastProperty = nullptr; }
void __cdecl mapLoadAfter(NmbFrame* frame, void*) {
    const void* property = nmb::object<void>(*frame, 0);
    const void* reader = nmb::object<void>(*frame, 1);
    if (!property || !reader) return;
    // The last lookup inside this function asked for the inherited map.
    const void* base = lastProperty == property ? nullptr : lastProperty;
    const ui::MapEntry* entries{};
    const size_t count = entryCount(property, entries);
    std::vector<double> inherited, exact;
    {
        std::shared_lock lock(mapMutex);
        if (const auto found = exactMaps.find(base); found != exactMaps.end()) inherited = found->second;
    }
    const ui::MapEntry* baseEntries{};
    if (base && inherited.empty())
        for (size_t i = 0, n = entryCount(base, baseEntries); i < n; ++i) inherited.push_back(baseEntries[i].validFrom);

    const bool reading = field<uint8_t>(reader, 0x91) != 0;
    const void* node = reading ? field<const void*>(reader, 0x20) : nullptr;
    const void* list = node ? child(node, "ValueAssetMap") : nullptr;
    if (list) {
        for (const void* item = field<const void*>(list, 0x20); item; item = field<const void*>(item, 0x28)) {
            if (!isItem(item)) continue;
            const size_t index = exact.size();
            double value = index < count ? entries[index].validFrom : 0;
            if (const char* text = nodeText(child(item, "ValidFrom"))) value = std::strtod(text, nullptr);
            else if (const void* vector = child(item, "VectorElement")) {
                const char* from = nodeText(child(vector, "InheritedIndex"));
                const long source = from ? std::strtol(from, nullptr, 10) : -1;
                if (source >= 0 && static_cast<size_t>(source) < inherited.size()) value = inherited[source];
            }
            exact.push_back(value);
        }
    } else exact = std::move(inherited);

    const bool large = std::any_of(exact.begin(), exact.end(), [](double v) { return std::fabs(v) >= ui::FloatLimit; });
    std::unique_lock lock(mapMutex);
    // A map that does not match what the game stored stays with Vanilla.
    if (large && ui::describes(exact, entries, count)) exactMaps[property] = std::move(exact);
    else exactMaps.erase(property);
}
void __cdecl mapPropertyAfter(NmbFrame* frame, void*) { lastProperty = nmb::object<void>(*frame, NMB_RESULT_SLOT); }
void __cdecl argumentBefore(NmbFrame* frame, void*) {
    argument = 0;
    const auto* text = nmb::object<wchar_t>(*frame, 1);
    if (!text) return;
    if (const auto value = ui::largeInteger({text, wcsnlen(text, 64)})) argument = *value;
}
void __cdecl lookupBefore(NmbFrame* frame, void*) {
    lastProperty = nullptr;
    // Other callers pass a float of their own, then the last text is unrelated.
    const float value = nmb::argument<float>(*frame, 2);
    frame->state = argument && static_cast<float>(argument) == value ? nmb::typed_detail::pack(argument) : 0;
    argument = 0;
}
void __cdecl lookupAfter(NmbFrame* frame, void*) {
    void* result = nmb::mutable_object<void>(*frame, 0);
    if (!result || !lastProperty) return;
    const double value = frame->state ? nmb::typed_detail::unpack<double>(frame->state)
        : static_cast<double>(nmb::argument<float>(*frame, 2));
    // A large float is already rounded. Only the rounded keys of the game fit to it.
    if (!frame->state && std::fabs(value) >= ui::FloatLimit) return;
    std::shared_lock lock(mapMutex);
    const auto found = exactMaps.find(lastProperty);
    if (found == exactMaps.end()) return;
    const ui::MapEntry* entries{};
    const size_t count = entryCount(lastProperty, entries);
    if (ui::describes(found->second, entries, count)) field<uint32_t>(result, 8) = ui::findAsset(found->second, entries, value);
}

// -------------------------------------------------------------- asset values
template<class T> T* gameAddress(const uint32_t (&rva)[2]) {
    return reinterpret_cast<T*>(reinterpret_cast<char*>(GetModuleHandleW(nullptr)) + rva[profile]);
}
// Same steps as the game: asset by GUID, then its property. Null if one is missing.
const void* assetField(uint32_t guid, const ui::AssetWord& word) {
    using Find = void* (__fastcall*)(void*, uint32_t);
    using Get = void* __fastcall(void*);
    void* manager = *gameAddress<void*>(ui::sites::assetManager);
    void* asset = manager ? field<Find*>(manager, 0)[3](manager, guid) : nullptr;
    if (!asset) return nullptr; // the getters do not check this
    const void* property = gameAddress<Get>(ui::sites::propertyGetter[static_cast<size_t>(word.property)])(asset);
    return property ? static_cast<const char*>(property) + word.offset : nullptr;
}
// Lua asks for the Guid of the asset instead of the wanted word, see scriptIndexBefore.
struct ScriptRequest { const ui::AssetWord* word; const void* value; };
thread_local ScriptRequest* scriptRequest{};
// The game knows only Guid, Text and Icon here. Objects that build on AssetData
// ask this function last, so their own words keep priority.
void __cdecl assetDataBefore(NmbFrame* frame, void*) {
    if (frame->skipped) return; // another module already wrote the text
    const void* data = nmb::object<void>(*frame, 0);
    const void* path = nmb::object<void>(*frame, 2);
    void* result = nmb::mutable_object<void>(*frame, 4);
    const int32_t index = nmb::argument<int32_t>(*frame, 3);
    if (!data || !path || !result || index < 0 || static_cast<size_t>(index) >= field<size_t>(path, 8)) return;
    const char* word = field<const char*>(path, 0x10) + size_t(index) * 0x60;
    const void* name = field<const void*>(word, 0);
    const ui::AssetWord* known = name ? ui::assetWord(field<uint32_t>(name, 8)) : nullptr;
    void* text = field<void*>(result, 8);
    if (scriptRequest && name && field<uint32_t>(name, 8) == ui::crc32("Guid")) {
        scriptRequest->value = assetField(field<uint32_t>(data, 8), *scriptRequest->word);
        return; // the game continues with the Guid
    }
    if (!known || field<size_t>(word, 0x10) || !text) return; // none of them has arguments
    const void* value = assetField(field<uint32_t>(data, 8), *known);
    if (!value) return; // Vanilla then reports an unknown word, so the value is missing
    const std::wstring shown = ui::fieldText(value, known->type);
    gameAddress<void* __fastcall(void*, const wchar_t*, size_t)>(ui::sites::appendText)(text, shown.c_str(), shown.size());
    field<int32_t>(result, 0) = 4;
    field<int32_t>(result, 0x18) = index + 1;
    nmb::skip(*frame);
}

// Lua: ts.GetAssetData(guid).AttackRange. The object holds no GUID, the game keeps
// the path in a global list. Its own reader for Guid resolves that path, and
// assetDataBefore then picks the wanted value. Lua 5.3 stack: 16 bytes per value.
void __cdecl scriptIndexBefore(NmbFrame* frame, void*) {
    if (frame->skipped) return;
    void* state = nmb::mutable_object<void>(*frame, 0);
    char* top = state ? field<char*>(state, 0x10) : nullptr;
    if (!top || (field<int32_t>(top - 0x10, 8) & 0xF) != 4) return; // key is no string
    const ui::AssetWord* word = ui::assetWord(ui::crc32(field<const char*>(top - 0x10, 0) + 0x18));
    if (!word) return;
    ScriptRequest request{word, nullptr};
    ScriptRequest* outer = std::exchange(scriptRequest, &request);
    gameAddress<int32_t __fastcall()>(ui::sites::scriptAssetGuid)();
    scriptRequest = outer;
    int32_t type = 0; // nil: the asset or its property is missing
    field<uint64_t>(top, 0) = 0;
    if (const void* value = request.value) {
        if (word->type == ui::Float) type = 3, field<double>(top, 0) = field<float>(value, 0);
        else if (word->type == ui::Boolean) type = 1, field<int32_t>(top, 0) = field<uint8_t>(value, 0) != 0;
        else type = 0x13, field<int64_t>(top, 0) = word->type == ui::Integer ? field<int32_t>(value, 0) : field<int64_t>(value, 0);
    }
    field<int32_t>(top, 8) = type;
    field<char*>(state, 0x10) = top + 0x10;
    nmb::skip(*frame, int32_t{1}); // one result
}

// ----------------------------------------------------------------- ship list
// The list belongs to the construction bar. Click and drawing are separate calls
// and can run on different threads, so each of them works with one copy.
std::atomic<ui::View> currentView;
thread_local void* refreshing{};
thread_local bool drawingTabs{};
thread_local uint32_t* changedLabel{};
thread_local uint32_t nativeLabel{};
thread_local int16_t selectedTab{};
thread_local uint32_t selectedLabel{};

bool shipListOpen(const void* scene) {
    const void* data = field<const void*>(scene, 0x98);
    return data && field<uint8_t>(data, 0x1F79);
}
void __cdecl tabClickBefore(NmbFrame* frame, void*) {
    void* scene = nmb::mutable_object<void>(*frame, 0);
    const void* button = nmb::object<void>(*frame, 1);
    if (!scene || !button || !shipListOpen(scene)) return;
    int16_t& current = field<int16_t>(scene, 0xAC);
    if (field<int16_t>(button, 0x334) != current) return;
    // Clicks arrive on changing threads, where GetKeyState misses the key.
    // The game reads its modifier keys with the same call as here.
    ui::View view = currentView;
    view.next(GetAsyncKeyState(VK_SHIFT) < 0);
    currentView = view;
    // The game ignores a click on the open tab. With another number here it
    // selects the tab again and returns to page one. The next update draws it.
    current = -2;
}
void __cdecl refreshBefore(NmbFrame* frame, void*) { refreshing = nmb::mutable_object<void>(*frame, 0); }
void __cdecl refreshAfter(NmbFrame*, void*) { refreshing = nullptr; }

// Same call as the game's own name reader C1BE70: component 0x158 (Nameable).
std::wstring shipName(void* object) {
    using Component = void* (__fastcall*)(void*, uint32_t, uint8_t);
    void* nameable = field<Component*>(object, 0)[3](object, 0x158, 1);
    return nameable ? std::wstring(stringAt<wchar_t>(static_cast<char*>(nameable) + 0x10)) : std::wstring();
}
// The list is sorted again on every update, and keys are faster than comparing names.
std::string sortKey(const std::wstring& name) {
    constexpr DWORD flags = LCMAP_SORTKEY | LINGUISTIC_IGNORECASE | SORT_DIGITSASNUMBERS;
    const auto map = [&](std::string& key) {
        return LCMapStringEx(LOCALE_NAME_USER_DEFAULT, flags, name.c_str(), -1, reinterpret_cast<wchar_t*>(key.data()),
            static_cast<int>(key.size()), nullptr, nullptr, 0);
    };
    std::string key;
    key.resize(static_cast<size_t>(std::max(map(key), 0)));
    return !key.empty() && map(key) ? key : std::string();
}
void sortShips(ui::Ship* ships, size_t count, int order) {
    struct Row { ui::Ship ship; uint32_t type; std::string name; };
    std::vector<Row> rows;
    rows.reserve(count);
    for (size_t i = 0; i < count; ++i)
        rows.push_back({ships[i], ships[i].object ? field<uint32_t>(ships[i].object, 8) : 0,
            ships[i].object ? sortKey(shipName(ships[i].object)) : std::string()});
    std::stable_sort(rows.begin(), rows.end(), [order](const Row& a, const Row& b) {
        if (order == 1 && a.type != b.type) return a.type < b.type;
        return a.name < b.name;
    });
    for (size_t i = 0; i < count; ++i) ships[i] = rows[i].ship;
}
void __cdecl queryAfter(NmbFrame* frame, void*) {
    void* list = nmb::mutable_object<void>(*frame, 1);
    const ui::View view = currentView;
    // The console menu uses the same query with a list of its own.
    if (!list || !refreshing || list != static_cast<char*>(refreshing) + 0xE0 || view.standard()) return;
    auto*& begin = field<ui::Ship*>(list, 0);
    auto*& end = field<ui::Ship*>(list, 8);
    if (!begin || end <= begin) return;
    const size_t kept = ui::keepArmed(begin, static_cast<size_t>(end - begin), view.filter);
    // Entries are plain references without ownership. The game empties the
    // list in the same way.
    end = begin + kept;
    if (view.order && kept > 1) sortShips(begin, kept, view.order);
}
void restoreLabel() {
    if (changedLabel) *changedLabel = nativeLabel;
    changedLabel = nullptr;
}
void __cdecl tabsBefore(NmbFrame* frame, void*) {
    const void* scene = nmb::object<void>(*frame, 0);
    const ui::View view = currentView;
    drawingTabs = scene && !view.standard() && shipListOpen(scene);
    selectedLabel = view.label();
    if (drawingTabs) selectedTab = field<int16_t>(scene, 0xAC);
}
void __cdecl tabsAfter(NmbFrame*, void*) {
    restoreLabel();
    drawingTabs = false;
}
// While the tabs are drawn, the open one gets the name of the current view.
void __cdecl configAfter(NmbFrame* frame, void*) {
    void* config = nmb::mutable_object<void>(*frame, NMB_RESULT_SLOT);
    if (!drawingTabs || !config || selectedTab < 0 || selectedTab > 5) return;
    restoreLabel();
    changedLabel = &field<uint32_t>(config, 0x10 + size_t(selectedTab) * 8);
    nativeLabel = *changedLabel;
    *changedLabel = selectedLabel;
}

// -------------------------------------------------------------- registration
template<class F> bool hook(const ui::sites::Site& site, NmbValueCallback before, NmbValueCallback after,
                            NmbPointerAccess pointers = {}, uint32_t permissions = 0) {
    NmbDetour detour{};
    detour.size = sizeof detour;
    detour.rva = site.rva[profile];
    detour.sha256 = ui::sites::executable[profile];
    detour.bytes = site.bytes[profile];
    detour.length = sizeof site.bytes[profile];
    detour.id = site.id;
    detour.signature = NMB_GENERIC;
    detour.layout = nmb::signature<F>();
    detour.before = before;
    detour.after = after;
    detour.pointers = pointers;
    detour.permissions = permissions;
    return host->add_detour(&detour) != 0;
}
NmbPointerAccess access(uint64_t read, uint64_t write = 0) { return {0, read, write, 0}; }

bool conditions() {
    return hook<uint8_t(void*, void*, void*, void*)>(ui::sites::condition, conditionBefore, conditionAfter, access(slot(1)), NMB_EDIT_RESULT)
        && hook<uint8_t(void*, void*, void*)>(ui::sites::compare, compareBefore, nullptr, access(slot(1) | slot(2)), NMB_SKIP)
        && hook<void(void*, void*, void*, int32_t, void*, void*)>(ui::sites::objectPath, objectPathBefore, nullptr, access(0, slot(4)));
}
bool valueMaps() {
    return hook<uint8_t(void*, void*)>(ui::sites::mapLoad, mapLoadBefore, mapLoadAfter, access(slot(0) | slot(1)))
        && hook<void*(void*)>(ui::sites::mapProperty, nullptr, mapPropertyAfter, access(NMB_RESULT_BIT))
        && hook<void*(void*, void*)>(ui::sites::argument, argumentBefore, nullptr, access(slot(1)))
        && hook<void*(void*, uint32_t, float)>(ui::sites::lookup, lookupBefore, lookupAfter, access(0, slot(0)));
}
bool assetValues() {
    return hook<void(void*, void*, void*, int32_t, void*)>(ui::sites::assetData, assetDataBefore, nullptr,
        access(slot(0) | slot(2), slot(4)), NMB_SKIP);
}
bool scriptValues() {
    return hook<int32_t(void*)>(ui::sites::scriptIndex, scriptIndexBefore, nullptr, access(0, slot(0)), NMB_SKIP);
}
bool shipList() {
    return hook<void(void*, void*)>(ui::sites::tabClick, tabClickBefore, nullptr, access(slot(1), slot(0)))
        && hook<void(void*)>(ui::sites::refresh, refreshBefore, refreshAfter, access(0, slot(0)))
        && hook<void(uint16_t, void*, uint8_t)>(ui::sites::query, nullptr, queryAfter, access(0, slot(1)))
        && hook<void(void*)>(ui::sites::tabs, tabsBefore, tabsAfter, access(slot(0)))
        && hook<void*(void*)>(ui::sites::config, nullptr, configAfter, access(0, NMB_RESULT_BIT));
}
std::wstring iniPath() {
    HMODULE self{};
    wchar_t path[MAX_PATH]{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&iniPath), &self)) return {};
    const DWORD length = GetModuleFileNameW(self, path, MAX_PATH);
    if (!length || length >= MAX_PATH) return {};
    std::wstring file(path, length);
    return file.substr(0, file.find_last_of(L"\\/") + 1) + L"NativeUiExtensions.ini";
}
int __cdecl initialize(const NmbApi* api) {
    if (!api || api->size < sizeof(NmbApi) || api->version != NMB_ABI_VERSION) return 0;
    host = api;
    const NmbHostInfo* info = api->host_info();
    for (int i = 0; info && info->executable_sha256 && i < 2; ++i)
        if (!std::strcmp(info->executable_sha256, ui::sites::executable[i])) profile = i;
    if (profile < 0) return 0;
    const std::wstring ini = iniPath();
    const auto enabled = [&](const wchar_t* key, int standard) {
        return GetPrivateProfileIntW(L"Features", key, standard, ini.c_str()) != 0;
    };
    numericBoolean = enabled(L"NumericBoolean", 0);
    int accepted = 0;
    const auto group = [&](const char* id, bool wanted, bool (*add)()) {
        if (!wanted || !api->begin_group(id)) return;
        const bool complete = add();
        if (api->submit_group(complete) && complete) ++accepted;
        else api->log("serp.nativeuiextensions: a feature is not available on this game version");
    };
    const bool maps = enabled(L"ValueMaps", 1), values = enabled(L"AssetValues", 1);
    group("conditions", enabled(L"Conditions", 1), conditions);
    group("value-maps", maps, valueMaps);
    // One group: a value in Lua is read through the hook for infotips.
    group("asset-values", values, [] { return assetValues() && scriptValues(); });
    group("ship-list", enabled(L"ShipList", 1), shipList);
    // Infotips and the ship list never reach the simulation. AssetForValue and
    // AssetData can also be part of a gameplay condition, so they must be equal.
    if (const NmbMatchApiV1* match = NmbGetMatch(api); match && accepted && !maps && !values) match->local_only();
    return accepted != 0;
}
const NmbModule module{sizeof(NmbModule), NMB_ABI_VERSION, NMB_ABI_VERSION, 0,
    "serp.nativeuiextensions", UI_EXTENSIONS_VERSION, initialize};
} // namespace

extern "C" __declspec(dllexport) const NmbModule* __cdecl NativeModDescribe() { return &module; }
