#pragma once

#include "module_id.h"
#include "save_data_api.h"

#include <algorithm>
#include <array>
#include <map>
#include <span>
#include <string>
#include <vector>

namespace nmb::save_data {
inline constexpr size_t MaxEnvelopeBytes = NMB_SAVE_DATA_MAX_ENVELOPE_BYTES;
inline constexpr size_t MaxRecords = 128;
inline constexpr std::array<uint8_t, 4> EnvelopeMagic{'N', 'M', 'B', '1'};

struct Record {
    uint32_t version;
    std::vector<uint8_t> bytes;
    bool operator==(const Record&) const = default;
};
using Records = std::map<std::string, Record, std::less<>>;

inline void AppendWord(std::vector<uint8_t>& output, uint32_t word) {
    for (unsigned shift = 0; shift < 32; shift += 8) output.push_back(static_cast<uint8_t>(word >> shift));
}

inline bool ConsumeWord(std::span<const uint8_t>& input, uint32_t& word) {
    if (input.size() < 4) return false;
    word = 0;
    for (unsigned i = 0; i < 4; ++i) word |= static_cast<uint32_t>(input[i]) << (8 * i);
    input = input.subspan(4);
    return true;
}

// Include the count, record headers and IDs. A put can check the projected
// size without duplicating and serializing every other module's payload.
inline size_t EncodedSize(const Records& records, std::string_view replacing = {}, size_t length = 0) {
    if (records.size() > MaxRecords) return 0;
    size_t size = EnvelopeMagic.size() + 4;
    if (!replacing.empty()) {
        if (!ValidModuleId(replacing) || length > NMB_SAVE_DATA_MAX_MODULE_BYTES ||
            (records.size() == MaxRecords && !records.contains(replacing))) return 0;
        size += 12 + replacing.size() + length;
    }
    for (const auto& [id, record] : records) {
        if (!ValidModuleId(id) || !record.version || record.bytes.size() > NMB_SAVE_DATA_MAX_MODULE_BYTES)
            return 0;
        if (id != replacing) size += 12 + id.size() + record.bytes.size();
        if (size > MaxEnvelopeBytes) return 0;
    }
    return size;
}

/* A canonical, bounded byte attribute independent of the native FileDB
   carrier. Failure leaves the previous output intact. */
inline bool Encode(const Records& records, std::vector<uint8_t>& output) {
    const auto size = EncodedSize(records);
    if (!size) return false;
    std::vector<uint8_t> encoded;
    encoded.reserve(size);
    encoded.insert(encoded.end(), EnvelopeMagic.begin(), EnvelopeMagic.end());
    AppendWord(encoded, static_cast<uint32_t>(records.size()));
    for (const auto& [id, record] : records) {
        AppendWord(encoded, static_cast<uint32_t>(id.size()));
        AppendWord(encoded, record.version);
        AppendWord(encoded, static_cast<uint32_t>(record.bytes.size()));
        encoded.insert(encoded.end(), id.begin(), id.end());
        encoded.insert(encoded.end(), record.bytes.begin(), record.bytes.end());
    }
    output.swap(encoded);
    return true;
}

inline bool Decode(std::span<const uint8_t> input, Records& output) {
    if (input.size() < EnvelopeMagic.size() || input.size() > MaxEnvelopeBytes ||
        !std::equal(EnvelopeMagic.begin(), EnvelopeMagic.end(), input.begin())) return false;
    input = input.subspan(EnvelopeMagic.size());
    uint32_t count;
    if (!ConsumeWord(input, count) || count > MaxRecords) return false;

    Records decoded;
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t idSize, version, byteSize;
        if (!ConsumeWord(input, idSize) || !ConsumeWord(input, version) || !ConsumeWord(input, byteSize) ||
            !version || idSize > MaxModuleIdLength || byteSize > NMB_SAVE_DATA_MAX_MODULE_BYTES ||
            input.size() < idSize + byteSize) return false;
        const std::string_view id(reinterpret_cast<const char*>(input.data()), idSize);
        if (!ValidModuleId(id) || (!decoded.empty() && decoded.rbegin()->first >= id)) return false;
        const auto payload = input.subspan(idSize, byteSize);
        decoded.emplace(std::string(id), Record{version, {payload.begin(), payload.end()}});
        input = input.subspan(idSize + byteSize);
    }
    if (!input.empty()) return false;
    output.swap(decoded);
    return true;
}
}
