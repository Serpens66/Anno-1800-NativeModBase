#pragma once

#include "slot_ore_filedb.h"
#include "hook_registry.h"
#include "delivery.h"
#include <Windows.h>

namespace nmb::slot_ore::archive {
using Component = void(*)(void*, void*, void*);
using Lookup = uint32_t(*)(void*, const void*);
inline Component original{};
inline BlobWriter blob{};
inline Lookup lookup{};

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
    static_assert(sizeof(Key) == 32);
    if constexpr (N <= 16) std::memcpy(name.data, key, N);
    else {
        const auto* ptr = key;
        std::memcpy(name.data, &ptr, sizeof ptr);
        name.capacity = N - 1;
    }
    return lookup(dict, &name);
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
    Scope(void* m, void* db, const Choices& save)
        : manager(m), archive(db), frozen(&save) { current = this; }
    Scope(void* m, void* db, std::span<const uint8_t> input)
        : manager(m), archive(db), frozen(nullptr), member(input) { current = this; }
    Scope(void*, void*, Choices&&) = delete;
    ~Scope() { current = prior_; }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;

    bool transfer(uint32_t start) {
        const auto groups = read<void*>(archive, 0x48);
        const auto fields = read<void*>(archive, 0x50);
        if (!groups || !fields) return false;
        const auto group = dictionary(groups, "CSlotManager");
        const auto ledger = dictionary(groups, "ReplacedDLCSlots");
        if (!group || group >= 0x8000 || !ledger || ledger >= 0x8000) return false;
        const auto length = read<uint32_t>(archive, 0x70);
        if (frozen) {
            const auto buffer = read<void*>(archive, 0x58);
            if (!buffer || start < 8 || start > length || start % 8 ||
                length > UINT32_MAX - save_data::MaxEnvelopeBytes - 16) return false;
            const auto begin = read<uintptr_t>(buffer, 0), end = read<uintptr_t>(buffer, 8);
            if (!begin || end < begin || end - begin < length) return false;
            const auto data = reinterpret_cast<const uint8_t*>(begin);
            if (read<uint64_t>(data, start - 8) != (uint64_t{group} << 32)) return false;
            const auto map = FindLedger({data + start, length - start}, ledger, false);
            return map && AppendChoices(blob, archive, *frozen, *map);
        }
        if (length != member.size()) return false;
        const auto first = read<uintptr_t>(archive, 0x88), end = read<uintptr_t>(archive, 0x90);
        if (!first || end < first || end - first < 16 || (end - first) % 16 ||
            end > read<uintptr_t>(archive, 0x98)) return false;
        const auto parent = read<void*>(reinterpret_cast<void*>(end - 16), 0);
        if (!parent) return false;
        const auto atom = read<uintptr_t>(parent, 0x10);
        const auto base = reinterpret_cast<uintptr_t>(member.data());
        const auto bytes = save_data::CurrentFileDbRecords(member);
        if (atom < base || atom - base > bytes.size() || bytes.size() - (atom - base) < 8)
            return false;
        const auto offset = atom - base;
        const auto map = FindLedger(bytes.subspan(offset + 8), ledger, true);
        if (!map) return false;
        loaded = ReadChoices(member, offset, group, dictionary(fields, FieldName), *map);
        return loaded.has_value();
    }
};

inline void Hook(void* manager, void* db, void* context) {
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
    const auto reading = read<uint8_t>(db, 0x40);
    const auto mode = read<uint32_t>(context, 0x10);
    if (reading != (job->frozen ? 0 : 1) || mode != (reading ? 7u : 11u))
        return original(manager, db, context);
    const auto start = read<uint32_t>(db, 0x70);
    original(manager, db, context);
    const auto error = GetLastError();
    try { job->ok = !job->repeated && job->transfer(start) && !job->repeated; }
    catch (...) { job->ok = false; }
    if (!job->ok) job->loaded.reset();
    SetLastError(error);
}

inline bool Prepare(std::span<unsigned char> image, bool steam, HookRegistry& hooks) {
    const size_t component = steam ? 0x26ab60 : 0x267870;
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
    blob = reinterpret_cast<BlobWriter>(base + 0xb1840);
    lookup = reinterpret_cast<Lookup>(base + 0xb1f40);
    return hooks.require({"slot.serializer", base + component, reinterpret_cast<void*>(Hook),
                          reinterpret_cast<void**>(&original)});
}
} // namespace nmb::slot_ore::archive
