#pragma once
#include "layouts/offsets.h"
#include <cstdint>
#include <cstring>
#include <span>

namespace nmb::save_data::native {
namespace off = anno1800::game;
using Lookup = uint32_t(*)(void*, const void*);
// Both native blob calls borrow the same three-pointer descriptor.
struct FileDbBuffer { const uint8_t *begin, *end, *capacity; };
static_assert(offsetof(FileDbBuffer, begin) == anno1800::game::FileDbBytes::begin.offset &&
              offsetof(FileDbBuffer, end) == anno1800::game::FileDbBytes::end.offset &&
              offsetof(FileDbBuffer, capacity) == anno1800::game::FileDbBytes::capacity.offset &&
              sizeof(FileDbBuffer) == 24);

using BlobWriter = void(*)(void*, const char*, const void*);
template<class T> T read(const void* ptr, size_t offset) noexcept {
    T value;
    std::memcpy(&value, static_cast<const uint8_t*>(ptr) + offset, sizeof value);
    return value;
}

// Audited lookup reads length +10 and capacity +18. Avoid passing a host
// STL object with build-dependent iterator debugging to a game routine.
template<size_t N>
uint32_t dictionary(Lookup lookup, void* dict, const char (&key)[N]) {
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

} // namespace nmb::save_data::native
