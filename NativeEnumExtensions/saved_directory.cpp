#include "saved_directory.h"
#include "save_data_api.h"
#include <Windows.h>
#include <algorithm>
#include <map>
#include <set>

namespace nee::saved {
namespace {
using registration::NameKey;
using Names = std::set<std::string>;
using Index = std::map<std::string, std::size_t>;
constexpr std::string_view Category = "UniqueType";
constexpr std::uint32_t Version = 1;
constexpr std::uint32_t InvalidId = 0xffff;

// NEE + format family, version, count, rows, CRC32. All integers are little
// endian. Each row has three byte lengths, UTF-8 bytes, id, ordinal, mask.
// The eight mask bytes are reserved for categories with an audited bit model.
constexpr std::size_t MaxBytes = 16 + MaxEntries * (3 + MaxOwnerBytes + Category.size() + 63 + 16);
static_assert(MaxBytes <= NMB_SAVE_DATA_MAX_MODULE_BYTES);

bool Base(Reserved reserved, Names& names) {
    if (reserved.size() != FirstOrdinal) return false;
    names = {"count", "invalid", "[none]"};
    for (const char* name : reserved)
        if (!name || !*name || !names.insert(NameKey(name)).second) return false;
    return names.contains("none") && names.contains("mod21") && names.contains("mod22");
}

Status Validate(const Definition& row, const Names& reserved) {
    if (row.category != Category) return Status::UnsupportedCategory;
    if (row.modId.empty() || row.modId.size() > MaxOwnerBytes ||
        std::any_of(row.modId.begin(), row.modId.end(), [](unsigned char ch) { return ch < 32 || ch == 127; }) ||
        !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, row.modId.data(),
                             static_cast<int>(row.modId.size()), nullptr, 0) ||
        !registration::Identifier(row.name) || reserved.contains(NameKey(row.name))) return Status::InvalidEntry;
    return Status::Ok;
}

struct Table {
    Directory rows;
    Index index;
    std::uint32_t nextId = FirstId;

    Status Init(const Directory& input, const Names& reserved) {
        if (input.size() > MaxEntries) return Status::Full;
        rows = input;
        std::sort(rows.begin(), rows.end(), [](const Entry& a, const Entry& b) { return a.ordinal < b.ordinal; });
        std::set<std::uint32_t> ids;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            const auto& row = rows[i];
            if (auto status = Validate(row.definition, reserved); status != Status::Ok) return status;
            if (row.mask || row.id < FirstId || row.id >= InvalidId || row.ordinal != FirstOrdinal + i)
                return Status::InvalidEntry;
            if (!ids.insert(row.id).second || !index.emplace(NameKey(row.definition.name), i).second)
                return Status::Duplicate;
            nextId = std::max(nextId, row.id + 1);
        }
        return Status::Ok;
    }

    Status Add(const std::string& key, const Definition& definition) {
        if (auto it = index.find(key); it != index.end()) {
            if (rows[it->second].definition.modId != definition.modId) return Status::OwnerConflict;
            // Keep the original spelling, including when a source changes case.
            return Status::Ok;
        }
        if (rows.size() == MaxEntries) return Status::Full;
        if (nextId == InvalidId) return Status::IdExhausted;
        index.emplace(key, rows.size());
        rows.push_back({definition, nextId++, FirstOrdinal + static_cast<std::uint32_t>(rows.size())});
        return Status::Ok;
    }
};

std::uint32_t Checksum(std::span<const std::uint8_t> bytes) {
    // Detect damaged but otherwise well-formed names and numbers.
    std::uint32_t crc = 0xffffffff;
    for (auto byte : bytes) {
        crc ^= byte;
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320u : 0u);
    }
    return ~crc;
}

void Put(Bytes& bytes, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) bytes.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
}

// Each caller first checks the remaining length of the complete fixed part.
std::uint32_t Word(std::span<const std::uint8_t> bytes) {
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) value |= static_cast<std::uint32_t>(bytes[i]) << (8 * i);
    return value;
}

std::optional<Numbers> ByOrdinal(const std::vector<Numbers>& values, std::uint32_t ordinal) {
    if (ordinal < FirstOrdinal || ordinal - FirstOrdinal >= values.size()) return std::nullopt;
    const auto value = values[ordinal - FirstOrdinal];
    if (!value.id) return std::nullopt;
    return value;
}

std::optional<Numbers> ById(const Directory& rows, const std::vector<Numbers>& values, std::uint32_t id) {
    for (const auto& row : rows) if (row.id == id) return ByOrdinal(values, row.ordinal);
    return std::nullopt;
}
}

Status Encode(const Directory& saved, Reserved reserved, Bytes& output) {
    Names names;
    if (!Base(reserved, names)) return Status::InvalidBase;
    Table table;
    if (auto s = table.Init(saved, names); s != Status::Ok) return s;
    Bytes bytes{'N','E','E',0};
    Put(bytes, Version);
    Put(bytes, static_cast<std::uint32_t>(table.rows.size()));
    for (const auto& row : table.rows) {
        const auto& d = row.definition;
        for (const auto* field : {&d.modId, &d.category, &d.name})
            bytes.push_back(static_cast<std::uint8_t>(field->size()));
        for (const auto* field : {&d.modId, &d.category, &d.name})
            bytes.insert(bytes.end(), field->begin(), field->end());
        Put(bytes, row.id);
        Put(bytes, row.ordinal);
        Put(bytes, static_cast<std::uint32_t>(row.mask));
        Put(bytes, static_cast<std::uint32_t>(row.mask >> 32));
    }
    Put(bytes, Checksum(bytes));
    output.swap(bytes);
    return Status::Ok;
}

Status Decode(std::span<const std::uint8_t> bytes, Reserved reserved, Directory& output) {
    if (bytes.size() < 8 || Word(bytes) != 0x0045454e) return Status::Malformed;
    if (Word(bytes.subspan(4)) != Version) return Status::UnsupportedVersion;
    if (bytes.size() < 16 || bytes.size() > MaxBytes ||
        Checksum(bytes.first(bytes.size()-4)) != Word(bytes.last(4))) return Status::Malformed;
    const auto count = Word(bytes.subspan(8));
    if (count > MaxEntries) return Status::Full;
    bytes = bytes.subspan(12, bytes.size()-16);
    Directory rows;
    for (std::uint32_t i = 0; i < count; ++i) {
        if (bytes.size() < 3) return Status::Malformed;
        const auto owner = bytes[0], category = bytes[1], name = bytes[2];
        bytes = bytes.subspan(3);
        if (bytes.size() < owner + category + name + 16u) return Status::Malformed;
        auto get = [&](std::size_t length) {
            std::string value(reinterpret_cast<const char*>(bytes.data()), length);
            bytes = bytes.subspan(length);
            return value;
        };
        Definition definition{get(owner), get(category), get(name)};
        const auto ordinal = Word(bytes.subspan(4));
        if (ordinal != FirstOrdinal + i) return Status::InvalidEntry;
        rows.push_back({std::move(definition), Word(bytes), ordinal,
                        Word(bytes.subspan(8)) | (static_cast<std::uint64_t>(Word(bytes.subspan(12))) << 32)});
        bytes = bytes.subspan(16);
    }
    if (!bytes.empty()) return Status::Malformed;
    Names names;
    if (!Base(reserved, names)) return Status::InvalidBase;
    Table table;
    if (auto s = table.Init(rows, names); s != Status::Ok) return s;
    output.swap(table.rows);
    return Status::Ok;
}

Status Reconcile(const Directory& saved, const Directory& process,
                 std::span<const Definition> active, Reserved reserved, Mapping& output) {
    Names names;
    if (!Base(reserved, names)) return Status::InvalidBase;
    if (active.size() > MaxEntries) return Status::Full;
    Table archive, runtime;
    if (auto s = archive.Init(saved, names); s != Status::Ok) return s;
    if (auto s = runtime.Init(process, names); s != Status::Ok) return s;
    std::map<std::string, const Definition*> claims;
    for (const auto& definition : active) {
        if (auto s = Validate(definition, names); s != Status::Ok) return s;
        if (!claims.emplace(NameKey(definition.name), &definition).second) return Status::Duplicate;
    }
    for (const auto& [key, claim] : claims)
        if (auto s = archive.Add(key, *claim); s != Status::Ok) return s;

    Mapping next;
    for (const auto& row : archive.rows) {
        const auto key = NameKey(row.definition.name);
        if (auto s = runtime.Add(key, row.definition); s != Status::Ok) return s;
        const auto& current = runtime.rows[runtime.index.at(key)];
        next.toProcess_.push_back({current.id, current.ordinal});
        next.toSaved_.resize(runtime.rows.size());
        next.toSaved_[current.ordinal - FirstOrdinal] = {row.id, row.ordinal};
    }
    next.saved_ = std::move(archive.rows);
    next.process_ = std::move(runtime.rows);
    output = std::move(next);
    return Status::Ok;
}

std::optional<Numbers> Mapping::FromSavedId(std::uint32_t id) const { return ById(saved_, toProcess_, id); }
std::optional<Numbers> Mapping::FromSavedOrdinal(std::uint32_t ord) const { return ByOrdinal(toProcess_, ord); }
std::optional<Numbers> Mapping::FromProcessId(std::uint32_t id) const { return ById(process_, toSaved_, id); }
std::optional<Numbers> Mapping::FromProcessOrdinal(std::uint32_t ord) const { return ByOrdinal(toSaved_, ord); }
}
