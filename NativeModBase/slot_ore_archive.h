#pragma once
#include "layouts/offsets.h"

#include "slot_ore_filedb.h"
#include "hook_registry.h"
#include "delivery.h"
#include <Windows.h>

namespace nmb::slot_ore::archive {
namespace off = anno1800::game;
using Component = void(*)(void*, void*, void*);
using Lookup = uint32_t(*)(void*, const void*);
inline Component original{};
inline BlobWriter blob{};
inline Lookup lookup{};

// Internal host callbacks only. The caller must qualify the worker and
// manager lifetime. A null result is failure or rejection, never an empty save.
using Store = std::optional<save_data::Records>;
using Snapshot = std::optional<Choices>(*)(void* manager, Store*) noexcept;
using Restore = void(*)(void* manager, std::optional<Choices> rows, Store) noexcept;
inline Snapshot snapshot{};
inline Restore restore{};
inline bool storesEnabled{};
inline constexpr char StoreField[] = "NmbSessionDataV1";


template<class T> T read(const void* ptr, size_t offset) noexcept {
    T value;
    std::memcpy(&value, static_cast<const uint8_t*>(ptr) + offset, sizeof value);
    return value;
}

// Audited lookup reads length +10 and capacity +18. Avoid passing a host
// STL object with build-dependent iterator debugging to a game routine.
template<size_t N>
uint32_t dictionary(void* dict, const char (&key)[N]) {
    struct Key { char data[16]{}; size_t length = N - 1, capacity = 15; } name;
    static_assert(sizeof(Key) == 32 && offsetof(Key, data) == off::FileDbKey::storage.offset &&
                  offsetof(Key, length) == off::FileDbKey::length.offset &&
                  offsetof(Key, capacity) == off::FileDbKey::capacity.offset);
    if constexpr (N <= 16) std::memcpy(name.data, key, N);
    else {
        const auto* ptr = key;
        std::memcpy(name.data, &ptr, sizeof ptr);
        name.capacity = N - 1;
    }
    return lookup(dict, &name);
}

// In the current parser, 98930 links the first atom of the input as
// root->firstChild->atom. The legacy branch at 992C1 can instead rebuild
// atoms in +68 with a different extent. Never combine those with +70.
inline std::span<const uint8_t> CurrentMember(const void* db) noexcept {
    if (!db || read<uint8_t>(db, off::FileDb::reading.offset) != 1 || read<uint8_t>(db, off::FileDb::current.offset) != 1 ||
        read<void*>(db, off::FileDb::legacy.offset)) return {};
    const auto length = read<uint32_t>(db, off::FileDb::length.offset);
    const auto root = read<void*>(db, off::FileDb::root.offset);
    const auto first = read<uintptr_t>(db, off::FileDb::stackBegin.offset), end = read<uintptr_t>(db, off::FileDb::stackEnd.offset);
    if (!root || length < 24 || !first || end < first || end - first < 32 ||
        (end - first) % 16 || end > read<uintptr_t>(db, off::FileDb::stackCapacity.offset) ||
        read<void*>(reinterpret_cast<void*>(first), off::FileDbFrame::parent.offset) != root) return {};
    const auto child = read<void*>(root, off::FileDbNode::firstChild.offset);
    if (!child) return {};
    const auto base = read<uintptr_t>(child, off::FileDbNode::atom.offset);
    if (!base || base > UINTPTR_MAX - length) return {};
    return {reinterpret_cast<const uint8_t*>(base), length};
}

// One synchronous worker invocation only. The owner must have joined the
// request, session and archive before installing this scope. Load bytes
// must remain valid until the original component call has returned.
class Scope;
inline thread_local Scope* current{};
class Scope {
    Scope* prior_ = current;
public:
    void* const manager;
    void* const archive;
    const Choices* const frozen;
    const std::span<const uint8_t> member;
    bool seen = false, ok = false, repeated = false;
    std::optional<Choices> loaded;
    Store records;
    std::vector<uint8_t> encoded;
    Scope(void* m, void* db, const Choices& save)
        : manager(m), archive(db), frozen(&save) { current = this; }
    Scope(void* m, void* db, std::span<const uint8_t> input)
        : manager(m), archive(db), frozen(nullptr), member(input) { current = this; }
    Scope(void*, void*, Choices&&) = delete;
    ~Scope() { current = prior_; }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;

    bool transfer(uint32_t start) {
        const auto groups = read<void*>(archive, off::FileDb::groups.offset);
        const auto fields = read<void*>(archive, off::FileDb::fields.offset);
        if (!groups || !fields) return false;
        const auto group = dictionary(groups, "CSlotManager");
        const auto ledger = dictionary(groups, "ReplacedDLCSlots");
        if (!group || group >= 0x8000) return false;
        const auto length = read<uint32_t>(archive, off::FileDb::length.offset);
        if (frozen) {
            const auto buffer = read<void*>(archive, off::FileDb::buffer.offset);
            if (!buffer || start < 8 || start > length || start % 8 ||
                length > UINT32_MAX - save_data::MaxEnvelopeBytes - MaxOreBytes - 32) return false;
            const auto begin = read<uintptr_t>(buffer, off::FileDbBytes::begin.offset), end = read<uintptr_t>(buffer, off::FileDbBytes::end.offset);
            if (!begin || end < begin || end - begin < length) return false;
            const auto data = reinterpret_cast<const uint8_t*>(begin);
            if (read<uint64_t>(data, start - 8) != (uint64_t{group} << 32)) return false;
            const auto map = !frozen->empty() && ledger && ledger < 0x8000
                ? FindLedger({data + start, length - start},ledger,false) : std::nullopt;
            // Append independent attributes. The writer may relocate its buffer.
            if (!encoded.empty()) {
                const auto endBytes = encoded.data() + encoded.size();
                const FileDbBuffer view{encoded.data(),endBytes,endBytes};
                blob(archive,StoreField,&view);
            }
            if (frozen->empty()) return true;
            return map && AppendChoices(blob, archive, *frozen, *map);
        }
        const auto active = CurrentMember(archive);
        if (member.empty() || active.data() != member.data() || active.size() != member.size() ||
            length != member.size()) return false;
        const auto first = read<uintptr_t>(archive, off::FileDb::stackBegin.offset), end = read<uintptr_t>(archive, off::FileDb::stackEnd.offset);
        if (!first || end < first || end - first < 16 || (end - first) % 16 ||
            end > read<uintptr_t>(archive, off::FileDb::stackCapacity.offset)) return false;
        const auto parent = read<void*>(reinterpret_cast<void*>(end - 16), off::FileDbFrame::parent.offset);
        if (!parent) return false;
        const auto atom = read<uintptr_t>(parent, off::FileDbNode::atom.offset);
        const auto base = reinterpret_cast<uintptr_t>(member.data());
        const auto bytes = save_data::CurrentFileDbRecords(member);
        if (atom < base || atom - base > bytes.size() || bytes.size() - (atom - base) < 8)
            return false;
        const auto offset = atom - base;
        if (storesEnabled && read<uint64_t>(member.data(),offset) == (uint64_t{group} << 32)) {
            const auto key = dictionary(fields,StoreField);
            if (key == UINT32_MAX) records.emplace();
            else if (key >= 0x8000 && key < 0xffff) {
                std::span<const uint8_t> payload;
                const auto status = save_data::ReadFileDbField(bytes.subspan(offset),
                    static_cast<uint16_t>(group),static_cast<uint16_t>(key),payload);
                save_data::Records decoded;
                if (status == save_data::FieldStatus::Missing ||
                    (status == save_data::FieldStatus::Present && save_data::Decode(payload,decoded)))
                    records = std::move(decoded);
            }
        }
        if (!ledger || ledger >= 0x8000) return false;
        const auto map = FindLedger(bytes.subspan(offset + 8), ledger, true);
        if (!map) return false;
        loaded = ReadChoices(member, offset, group, dictionary(fields, FieldName), *map);
        return loaded.has_value();
    }
};

inline void Transfer(void* manager, void* db, void* context) {
    auto* job = current;
    if (!job || !delivery_active() || job->manager != manager || job->archive != db)
        return original(manager, db, context);
    if (job->seen) {
        job->repeated = true;
        job->ok = false;
        job->loaded.reset();
        return original(manager, db, context);
    }
    job->seen = true;
    const auto reading = read<uint8_t>(db, off::FileDb::reading.offset);
    const auto mode = read<uint32_t>(context, off::SaveContext::mode.offset);
    if (reading != (job->frozen ? 0 : 1) || mode != (reading ? 7u : 11u))
        return original(manager, db, context);
    const auto start = read<uint32_t>(db, off::FileDb::length.offset);
    original(manager, db, context);
    const auto error = GetLastError();
    try { job->ok = !job->repeated && job->transfer(start) && !job->repeated; }
    catch (...) { job->ok = false; }
    if (!job->ok) job->loaded.reset();
    SetLastError(error);
}

inline void Hook(void* manager, void* db, void* context) {
    if (current) return Transfer(manager, db, context);
    if (!delivery_active() || !snapshot || !restore || !manager || !db || !context)
        return original(manager, db, context);
    const auto reading = read<uint8_t>(db, off::FileDb::reading.offset);
    const auto mode = read<uint32_t>(context, off::SaveContext::mode.offset);
    if (reading == 1 && mode == 7) {
        const auto member = CurrentMember(db);
        Scope job(manager, db, member);
        Transfer(manager, db, context);
        const auto error = GetLastError();
        restore(manager, std::move(job.loaded),job.repeated ? Store{} : std::move(job.records));
        SetLastError(error);
        return;
    }
    if (reading == 0 && mode == 11) {
        const auto before = GetLastError();
        Store values;
        auto rows = snapshot(manager,storesEnabled ? &values : nullptr);
        std::vector<uint8_t> encoded;
        try {
            if (values && !values->empty()) save_data::Encode(*values,encoded);
        } catch (...) { encoded.clear(); }
        SetLastError(before);
        if ((!rows || rows->empty()) && encoded.empty()) return original(manager, db, context);
        const Choices empty;
        Scope job(manager, db, rows ? *rows : empty);
        job.encoded = std::move(encoded);
        Transfer(manager, db, context);
        return;
    }
    original(manager, db, context);
}

inline constexpr size_t component_rva(bool steam) { return steam ? 0x26ab60 : 0x267870; }

inline bool Prepare(std::span<unsigned char> image, bool steam, HookRegistry& hooks,
                    Snapshot save = nullptr, Restore load = nullptr) {
    if ((!save) != (!load)) return false;
    const size_t component = component_rva(steam);
    constexpr unsigned char entry[]{0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x4c,0x89,0x40,0x18};
    constexpr unsigned char mode[]{0x41,0x8b,0x46,0x10,0x83,0xc0,0xf9,0xa9,0xfb,0xff,0xff,0xff,0x75,0x47};
    constexpr unsigned char writer[]{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10};
    constexpr unsigned char find[]{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10};
    auto* base = image.data();
    if (image.size() < component + 0x400 ||
        std::memcmp(base + component, entry, sizeof entry) ||
        std::memcmp(base + component + 0x395, mode, sizeof mode) ||
        std::memcmp(base + 0xb1840, writer, sizeof writer) ||
        std::memcmp(base + 0xb1f40, find, sizeof find)) return false;
    if (!hooks.require({"slot.serializer", base + component, reinterpret_cast<void*>(Hook),
                        reinterpret_cast<void**>(&original)})) return false;
    snapshot = save;
    restore = load;
    blob = reinterpret_cast<BlobWriter>(base + 0xb1840);
    lookup = reinterpret_cast<Lookup>(base + 0xb1f40);
    return true;
}
} // namespace nmb::slot_ore::archive
