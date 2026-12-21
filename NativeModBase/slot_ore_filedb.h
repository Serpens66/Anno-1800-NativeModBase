#pragma once
#include "layouts/offsets.h"

#include "slot_ore_session.h"
#include "save_data_filedb.h"

namespace nmb::slot_ore {

// Supply only the bytes emitted by the original named allocation writer.
// It emits one 8-byte key and one padded 4-byte value per node. In
// particular, the host need not walk a registry or even a native list.
inline std::optional<OreBySlot> WrittenLedger(std::span<const uint8_t> bytes, uint32_t group) {
    using save_data::ConsumeWord;
    if (!group || group >= 0x8000 || bytes.size() < 16 || (bytes.size() - 16) % 32 ||
        (bytes.size() - 16) / 32 > MaxRows) return std::nullopt;
    uint32_t width, id;
    if (!ConsumeWord(bytes, width) || !ConsumeWord(bytes, id) || width || id != group)
        return std::nullopt;
    OreBySlot ledger;
    while (bytes.size() > 8) {
        uint32_t lo, hi, guid, padding;
        if (!ConsumeWord(bytes, width) || !ConsumeWord(bytes, id) ||
            width != 8 || id != 0x8000 ||
            !ConsumeWord(bytes, lo) || !ConsumeWord(bytes, hi) ||
            !ConsumeWord(bytes, width) || !ConsumeWord(bytes, id) ||
            width != 4 || id != 0x8000 ||
            !ConsumeWord(bytes, guid) || !ConsumeWord(bytes, padding) || padding)
            return std::nullopt;
        const uint64_t oid = (uint64_t{hi} << 32) | lo;
        if (!oid || !guid || !ledger.emplace(oid, guid).second) return std::nullopt;
    }
    if (!ConsumeWord(bytes, width) || !ConsumeWord(bytes, id) || width || id)
        return std::nullopt;
    return ledger;
}

// Start immediately inside CSlotManager, after its opening header. On
// write the scope is still open. On read require its matching terminator.
inline std::optional<OreBySlot> FindLedger(std::span<const uint8_t> bytes,
                                           uint32_t group, bool reading) {
    std::optional<OreBySlot> found;
    size_t depth = 0;
    std::span<const uint8_t> start;
    while (!bytes.empty()) {
        auto record = bytes;
        uint32_t width, id;
        if (!save_data::ConsumeWord(bytes, width) || !save_data::ConsumeWord(bytes, id) ||
            id >= 0xffff) return std::nullopt;
        if (id >= 0x8000) {
            const auto skip = (static_cast<uint64_t>(width) + 7) & ~uint64_t{7};
            if (skip > bytes.size()) return std::nullopt;
            bytes = bytes.subspan(static_cast<size_t>(skip));
        } else if (width) return std::nullopt;
        else if (id) {
            if (!depth && id == group) start = record;
            ++depth;
        } else if (!depth) {
            if (!reading) return std::nullopt;
            return found;
        } else if (!--depth && !start.empty()) {
            if (found) return std::nullopt;
            found = WrittenLedger(start.first(start.size() - bytes.size()), group);
            if (!found) return std::nullopt;
            start = {};
        }
    }
    return reading || depth ? std::nullopt : found;
}

// Both native blob calls borrow the same three-pointer descriptor.
struct FileDbBuffer { const uint8_t *begin, *end, *capacity; };
static_assert(offsetof(FileDbBuffer, begin) == anno1800::game::FileDbBytes::begin.offset &&
              offsetof(FileDbBuffer, end) == anno1800::game::FileDbBytes::end.offset &&
              offsetof(FileDbBuffer, capacity) == anno1800::game::FileDbBytes::capacity.offset &&
              sizeof(FileDbBuffer) == 24);

using BlobWriter = void(*)(void*, const char*, const void*);
inline bool AppendChoices(BlobWriter write, void* archive, const Choices& snapshot,
                          const OreBySlot& emitted) {
    if (!archive || !write) return false;
    Choices matched;
    for (const auto& [id, choice] : snapshot) {
        const auto row = emitted.find(id);
        if (row != emitted.end() && row->second == choice.original) matched.emplace(id, choice);
    }
    if (matched.empty()) return true;
    const auto bytes = EncodeChoices(matched);
    if (!bytes) return false;
    const auto end = bytes->data() + bytes->size();
    const FileDbBuffer view{bytes->data(), end, end};
    write(archive, FieldName, &view);
    return true; // Emitted in the current group, no file commit implied.
}

inline std::optional<Choices> ReadChoices(std::span<const uint8_t> member, size_t groupOffset,
        uint32_t group, uint32_t field, const OreBySlot& ledger) {
    const auto records = save_data::CurrentFileDbRecords(member);
    if (!group || group >= 0x8000 || groupOffset % 8 || groupOffset >= records.size())
        return std::nullopt;
    auto bytes = records.subspan(groupOffset);
    if (field == UINT32_MAX) {
        uint32_t size, id;
        if (!save_data::ConsumeWord(bytes, size) || !save_data::ConsumeWord(bytes, id) ||
            size || id != group) return std::nullopt;
        return Choices{};
    }
    if (field < 0x8000 || field >= 0xffff) return std::nullopt;
    std::span<const uint8_t> payload;
    switch (save_data::ReadFileDbField(bytes, static_cast<uint16_t>(group),
                                      static_cast<uint16_t>(field), payload)) {
    case save_data::FieldStatus::Missing: return Choices{};
    case save_data::FieldStatus::Present: return DecodeChoices(payload, ledger);
    default: return std::nullopt;
    }
}
} // namespace nmb::slot_ore
