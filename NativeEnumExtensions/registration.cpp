#include "registration.h"
#include <Windows.h>
#include <shlwapi.h>
#include <wrl/client.h>
#include <xmllite.h>
#include <algorithm>
#include <map>
#include <set>

namespace nee::registration {
std::string NameKey(std::string_view name) {
    std::string key(name);
    for (char& ch : key) if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
    return key;
}

bool Identifier(std::string_view value) {
    auto letter = [](char c) { return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || c == '_'; };
    return !value.empty() && value.size() <= 63 && letter(value.front()) &&
        std::all_of(value.begin() + 1, value.end(), [&](char c) { return letter(c) || ('0' <= c && c <= '9'); });
}

namespace {
using Microsoft::WRL::ComPtr;


std::string Utf8(const wchar_t* text) {
    if (!text || !*text) return {};
    int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text, -1, nullptr, 0, nullptr, nullptr);
    if (!n) return {};
    std::string result(n, '\0');
    if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text, -1, result.data(), n, nullptr, nullptr)) return {};
    result.pop_back();
    return result;
}

struct Row {
    std::string type, name;
    bool valid = true;
};

void Report(Result& result, const Source& source, const Row& row, const char* reason) {
    // Limit untrusted text per field and keep each diagnostic on one line.
    auto field = [](std::string s) {
        if (s.size() > 512) {
            std::size_t end = 512;
            while (end && (s[end] & 0xc0) == 0x80) --end;
            s.replace(end, std::string::npos, "...");
        }
        for (char& c : s) if (static_cast<unsigned char>(c) < 32 || c == '"') c = '?';
        return '"' + s + '"';
    };
    result.diagnostics.push_back("enums.xml ModID=" + field(source.modId) +
        " source=" + field(Utf8((source.root / L"enums.xml").c_str())) +
        " category=" + field(row.type) + " name=" + field(row.name) + " reason=" + reason);
}

bool Parse(IStream* stream, std::vector<Row>& rows) {
    ComPtr<IXmlReader> xml;
    if (FAILED(CreateXmlReader(IID_PPV_ARGS(xml.GetAddressOf()), nullptr)) ||
        FAILED(xml->SetProperty(XmlReaderProperty_DtdProcessing, DtdProcessing_Prohibit)) ||
        FAILED(xml->SetProperty(XmlReaderProperty_MaxElementDepth, 32)) ||
        FAILED(xml->SetInput(stream))) return false;

    bool root = false;
    XmlNodeType node{};
    HRESULT hr{};
    while ((hr = xml->Read(&node)) == S_OK) {
        if (node == XmlNodeType_Comment || node == XmlNodeType_XmlDeclaration ||
            node == XmlNodeType_EndElement || node == XmlNodeType_Whitespace) continue;
        UINT depth{};
        if (FAILED(xml->GetDepth(&depth))) return false;
        if (depth >= 2) {
            // Entries contain only a Name attribute. Discard just this entry.
            if (rows.empty()) return false;
            rows.back().valid = false;
            continue;
        }
        const wchar_t* tag{};
        UINT count{};
        if (node != XmlNodeType_Element || FAILED(xml->GetQualifiedName(&tag, nullptr)) ||
            FAILED(xml->GetAttributeCount(&count))) return false;
        if (depth == 0) {
            if (root || count || wcscmp(tag, L"Enums")) return false;
            root = true;
            continue;
        }
        Row row{Utf8(tag), {}, count == 1};
        if (count) {
            if (xml->MoveToAttributeByName(L"Name", nullptr) == S_OK) {
                const wchar_t* value{};
                if (FAILED(xml->GetValue(&value, nullptr))) return false;
                row.name = Utf8(value);
                if (xml->MoveToElement() != S_OK) return false;
            } else row.valid = false;
        }
        rows.push_back(std::move(row));
    }
    return root && hr == S_FALSE;
}

std::vector<Row> Read(Result& result, const Source& source) {
    const auto path = source.root / L"enums.xml";
    ComPtr<IStream> stream;
    const HRESULT hr = SHCreateStreamOnFileEx(path.c_str(), STGM_READ | STGM_SHARE_DENY_WRITE,
        FILE_ATTRIBUTE_NORMAL, FALSE, nullptr, stream.GetAddressOf());
    if (hr == STG_E_FILENOTFOUND || hr == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND)) return {};
    if (FAILED(hr)) {
        Report(result, source, {}, "cannot open file");
        return {};
    }
    STATSTG stat{};
    if (FAILED(stream->Stat(&stat, STATFLAG_NONAME)) || stat.cbSize.QuadPart > 1024 * 1024) {
        Report(result, source, {}, "file size unavailable or exceeds 1 MiB");
        return {};
    }
    // Never submit an otherwise valid prefix from a broken document.
    std::vector<Row> rows;
    if (!Parse(stream.Get(), rows)) {
        Report(result, source, {}, "invalid XML or Enums document");
        return {};
    }
    return rows;
}
}

Result Collect(std::span<const Source> sources, std::span<const char* const> reservedUniqueTypes,
               std::span<const Definition> saved, std::size_t freeUniqueTypes) {
    const Category live[]{{"UniqueType", reservedUniqueTypes, freeUniqueTypes}};
    return CollectCategories(sources, live, saved);
}

Result CollectCategories(std::span<const Source> sources, std::span<const Category> categories,
                         std::span<const Definition> saved) {
    Result result;
    struct Table {
        std::set<std::string> reserved{"count", "invalid", "[none]"};
        std::size_t free{};
    };
    std::map<std::string, Table, std::less<>> tables;
    for (const auto& category : categories) {
        auto [it, inserted] = tables.try_emplace(std::string(category.name));
        if (!inserted || !Identifier(category.name)) {
            result.diagnostics.emplace_back("invalid or duplicate enum category configuration");
            return result;
        }
        it->second.free = category.free;
        for (auto name : category.reserved) {
            if (!name || !*name || !it->second.reserved.insert(NameKey(name)).second) {
                result.diagnostics.emplace_back("invalid or duplicate reserved enum name");
                return result;
            }
        }
    }

    using Key = std::pair<std::string, std::string>;
    std::map<Key, const Definition*> owners;
    for (const auto& entry : saved) {
        if (!tables.contains(entry.category)) continue;
        const Key key{entry.category, NameKey(entry.name)};
        // An ambiguous old identity must never be awarded to a new claimant.
        auto [it, inserted] = owners.emplace(key, &entry);
        if (!inserted || entry.modId.empty()) it->second = nullptr;
    }

    struct Claim { const Source* source; Row row; };
    std::map<Key, std::vector<Claim>> claims;
    for (const auto& source : sources) {
        if (source.modId.empty() || !source.root.is_absolute()) {
            Report(result, source, {}, "missing owner or absolute mod root");
            continue;
        }
        for (auto& row : Read(result, source)) {
            const Key key{row.type, NameKey(row.name)};
            const auto table = tables.find(row.type);
            const auto owner = owners.find(key);
            if (table == tables.end()) Report(result, source, row, "unsupported category");
            else if (!row.valid) Report(result, source, row, "expected only Name attribute and no content");
            else if (table->second.reserved.contains(key.second)) Report(result, source, row, "reserved name");
            else if (!Identifier(row.name)) Report(result, source, row, "expected ASCII identifier of 1 to 63 bytes");
            else if (owner != owners.end() && (!owner->second || owner->second->modId != source.modId))
                Report(result, source, row, "saved name unavailable to this owner");
            else claims[key].push_back({&source, std::move(row)});
        }
    }

    // Decide after reading every source. Map order is independent of loader order.
    for (auto& [key, group] : claims) {
        if (group.size() != 1) {
            for (const auto& claim : group)
                Report(result, *claim.source, claim.row, "duplicate registration");
            continue;
        }
        const auto& claim = group.front();
        auto& remaining = tables.at(key.first).free;
        if (auto owner = owners.find(key); owner != owners.end()) {
            result.active.push_back(*owner->second);
        } else if (remaining) {
            result.active.push_back({claim.source->modId, key.first, claim.row.name});
            --remaining;
        } else Report(result, *claim.source, claim.row, "table full (ERROR)");
    }
    return result;
}
}
