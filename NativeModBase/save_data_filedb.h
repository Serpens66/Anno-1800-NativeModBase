#pragma once

#include "save_data_codec.h"

namespace nmb::save_data {
enum class FieldStatus { Missing, Present, Unreadable };

// Current streams store the offsets of the two dictionaries in a 24-byte
// footer. Legacy readers may reconstruct atoms in separate parser storage.
inline std::span<const uint8_t> CurrentFileDbRecords(std::span<const uint8_t> member) {
    constexpr size_t FooterSize = 24;
    if (member.size() < FooterSize) return {};
    auto footer = member.last(FooterSize);
    uint32_t zero, atomsPlusOne, groups, fields, width, version;
    if (!ConsumeWord(footer, zero) || !ConsumeWord(footer, atomsPlusOne) ||
        !ConsumeWord(footer, groups) || !ConsumeWord(footer, fields) ||
        !ConsumeWord(footer, width) || !ConsumeWord(footer, version)) return {};
    const size_t dictionaryEnd = member.size() - FooterSize;
    if (zero || !atomsPlusOne || width != 8 || version != 0xfffffffdu ||
        !groups || groups % 8 || groups > fields || fields - groups < 4 ||
        fields > dictionaryEnd || dictionaryEnd - fields < 4)
        return {};
    return member.first(groups);
}

// Supply the record bytes starting at the selected group's opening record
// and the IDs from this FileDB's dictionaries. The result borrows from bytes.
inline FieldStatus ReadFileDbField(std::span<const uint8_t> bytes, uint16_t groupId,
    uint16_t fieldId, std::span<const uint8_t>& payload) {
    payload = {};
    if (!groupId || groupId >= 0x8000 || fieldId < 0x8000 || fieldId == 0xffff)
        return FieldStatus::Unreadable;
    uint32_t size, id;
    if (!ConsumeWord(bytes, size) || !ConsumeWord(bytes, id) || size || id != groupId)
        return FieldStatus::Unreadable;

    size_t depth = 1;
    bool found = false;
    std::span<const uint8_t> candidate;
    while (ConsumeWord(bytes, size) && ConsumeWord(bytes, id)) {
        if (id < 0x8000) {
            if (size) return FieldStatus::Unreadable;
            if (id) {
                ++depth;
            } else if (--depth == 0) {
                payload = candidate;
                return found ? FieldStatus::Present : FieldStatus::Missing;
            }
            continue;
        }

        const auto padded = (static_cast<uint64_t>(size) + 7) & ~uint64_t{7};
        if (id >= 0xffff || padded > bytes.size()) return FieldStatus::Unreadable;
        if (depth == 1 && id == fieldId) {
            if (found || size > MaxEnvelopeBytes) return FieldStatus::Unreadable;
            candidate = bytes.first(size);
            found = true;
        }
        bytes = bytes.subspan(static_cast<size_t>(padded));
    }
    return FieldStatus::Unreadable;
}
}
