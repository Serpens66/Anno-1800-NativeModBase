#include "../save_data_codec.h"

#include <cstddef>
#include <cstdio>

namespace {
int failures = 0;

void Check(bool ok, const char* description) {
    if (!ok) {
        std::fprintf(stderr, "FAIL %s\n", description);
        ++failures;
    }
}

int __cdecl Register(NmbSaveDataLoad, NmbSaveDataCapture, void*) { return 1; }
}

int main() {
    using namespace nmb::save_data;
    const Records source{{"a.mod", {7, {0, 0x80, 0xff}}}, {"b.mod", {1, {}}}};
    std::vector<uint8_t> encoded;
    Check(Encode(source, encoded), "encode two independent module records");
    const std::vector<uint8_t> expected{'N','M','B','1',2,0,0,0,
        5,0,0,0,7,0,0,0,3,0,0,0,'a','.','m','o','d',0,0x80,0xff,
        5,0,0,0,1,0,0,0,0,0,0,0,'b','.','m','o','d'};
    Check(encoded == expected, "stable little-endian wire format");
    Records decoded;
    Check(Decode(encoded, decoded) && decoded == source, "restore opaque data including an empty record");
    std::vector<uint8_t> secondSave;
    Check(Encode(decoded, secondSave) && secondSave == encoded, "preserve opaque records without a consumer");
    for (size_t size = 0; size < encoded.size(); ++size) {
        Check(!Decode(std::span(encoded).first(size), decoded) && decoded == source,
            "truncated record leaves previous output intact");
    }

    const size_t secondId = 40;
    struct Corruption { size_t offset; uint8_t byte; };
    for (const auto& [offset, byte] : std::initializer_list<Corruption>{
        {3,'2'}, {4,129}, {8,65}, {12,0}, {18,1}, {20,'A'}, {secondId,'a'}}) {
        auto corrupted = encoded;
        corrupted[offset] = byte;
        Check(!Decode(corrupted, decoded) && decoded == source, "reject invalid header, length or namespace");
    }
    auto unordered = encoded;
    unordered[20] = 'c';
    Check(!Decode(unordered, decoded), "reject records outside canonical order");
    auto trailing = encoded;
    trailing.push_back(0);
    Check(!Decode(trailing, decoded), "reject trailing bytes");
    Check(!Decode(std::vector<uint8_t>(MaxEnvelopeBytes + 1), decoded), "reject oversized input");

    Records large{{std::string(nmb::MaxModuleIdLength, 'a'), {1, std::vector<uint8_t>(NMB_SAVE_DATA_MAX_MODULE_BYTES)}}};
    Check(Encode(large, secondSave) && Decode(secondSave, decoded) && decoded == large, "namespace and module size limits are inclusive");
    large.begin()->second.bytes.push_back(0);
    Check(!Encode(large, encoded) && encoded == expected, "oversized module leaves previous bytes intact");
    large.clear();
    for (size_t i = 0; i < MaxRecords; ++i) large.emplace(std::to_string(i), Record{1, {}});
    Check(Encode(large, secondSave) && Decode(secondSave, decoded) && decoded == large, "maximum record count");
    large.emplace("another", Record{1, {}});
    Check(!Encode(large, encoded) && encoded == expected, "reject excessive record count");
    large.clear();
    for (size_t i = 0; i < 16; ++i) large.emplace(std::to_string(i), Record{1, std::vector<uint8_t>(NMB_SAVE_DATA_MAX_MODULE_BYTES)});
    Check(!Encode(large, encoded) && encoded == expected, "record sizes share the envelope budget");
    Check(Encode({}, secondSave) && Decode(secondSave, decoded) && decoded.empty(), "valid empty envelope");

    static_assert(offsetof(NmbApiWithSaveData, base) == 0);
    static_assert(offsetof(NmbApiWithSaveData, save_data) == sizeof(NmbApi));
    NmbApi old{};
    old.size = sizeof old;
    old.version = NMB_ABI_VERSION;
    Check(!NmbGetSaveDataApi(nullptr) && !NmbGetSaveDataApi(&old), "existing ABI-v1 host needs no tail");
    NmbApiWithSaveData newHost{old, nullptr};
    newHost.base.size = sizeof newHost;
    Check(!NmbGetSaveDataApi(&newHost.base), "empty extension is unavailable");
    NmbSaveDataApiV1 extension{sizeof extension, NMB_SAVE_DATA_VERSION, Register};
    newHost.save_data = &extension;
    Check(NmbGetSaveDataApi(&newHost.base) == &extension, "negotiate supported extension");
    ++extension.version;
    Check(!NmbGetSaveDataApi(&newHost.base), "reject unsupported extension version");
    --extension.version;
    --extension.size;
    Check(!NmbGetSaveDataApi(&newHost.base), "reject short extension table");
    ++extension.size;
    extension.register_callbacks = nullptr;
    Check(!NmbGetSaveDataApi(&newHost.base), "reject missing registration function");
    return failures ? 1 : 0;
}
