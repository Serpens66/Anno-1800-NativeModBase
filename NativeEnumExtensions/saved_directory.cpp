#include "saved_directory.h"
#include "region_menus.h"
#include "free_area_mapping.h"
#include "overlap_mapping.h"
#include "exclusive_mapping.h"
#include "item_allocation_mapping.h"
#include "save_data_api.h"
#include "enum_archive_api.h"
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
constexpr std::uint32_t Version = 1, WithRegions = 2, WithAllocations = 4, WithFreeAreas = 5, WithOverlaps = 6, WithExclusives = 7;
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
    return names.contains("none") && names.contains("mod1") && names.contains("mod20");
}

struct Domain {
    std::string_view category;
    std::uint32_t first, firstId, limit;
    std::uint64_t Mask(std::uint32_t ordinal) const {
        return (category=="ItemAllocation" || category=="Region") ? std::uint64_t{1}<<ordinal : 0;
    }
};
constexpr Domain uniqueDomain{Category,FirstOrdinal,FirstId,CountLimit};
// Keep IDs 5 through 8 unassigned even though they are numerically free.
constexpr Domain region{"Region",static_cast<std::uint32_t>(RegionMapping::Names.size()),RegionMapping::Ids.back()+1,RegionMapping::Width};

constexpr Domain allocation{"ItemAllocation",static_cast<std::uint32_t>(ItemAllocationMapping::Names.size()),
    ItemAllocationMapping::Ids.back()+1,ItemAllocationMapping::Width};
constexpr Domain freeArea{"FreeAreaType",static_cast<std::uint32_t>(FreeAreaMapping::Names.size()),21,FreeAreaMapping::Width};
constexpr Domain overlap{"SocketScopeRadiusOverlapCategory",26,26,OverlapMapping::Width};
static_assert(overlap.first==OverlapMapping::Names.size());
constexpr auto OverlapEntries=overlap.limit-overlap.first;
constexpr Domain exclusive{"SocketExclusiveGroup",80,85,ExclusiveMapping::Width};
static_assert(exclusive.first==ExclusiveMapping::Names.size());
constexpr auto ExclusiveEntries=InvalidId-exclusive.firstId;
// Reserve the outer world header and CRC even for a directory without menus.
constexpr size_t DirectoryLimit=NMB_ENUM_RECORD_LIMIT-20;
constexpr auto FreeEntries=freeArea.limit-freeArea.first;
constexpr auto AllocationEntries=allocation.limit-allocation.first;
constexpr auto RegionEntries=region.limit-region.first;
constexpr auto CombinedBytes=MaxBytes+RegionEntries*(3+MaxOwnerBytes+region.category.size()+63+16);
static_assert(CombinedBytes==NMB_ENUM_DIRECTORY_LIMIT && CombinedBytes<=NMB_SAVE_DATA_MAX_MODULE_BYTES);

constexpr auto AllBytes=CombinedBytes+AllocationEntries*(3+MaxOwnerBytes+allocation.category.size()+63+16);
constexpr auto TreeBytes=AllBytes+FreeEntries*(3+MaxOwnerBytes+freeArea.category.size()+63+16);
static_assert(TreeBytes<=NMB_ENUM_RECORD_LIMIT-20);

Names StockNames(Reserved stock) {
    Names names{"count","invalid","[none]"};
    for (auto name : stock) names.insert(NameKey(name));
    return names;
}

Status Validate(const Definition& row, const Names& reserved, const Domain& domain) {
    if (row.category != domain.category) return Status::UnsupportedCategory;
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
    Domain domain;
    std::uint32_t nextId;
    explicit Table(Domain d=uniqueDomain) : domain(d), nextId(d.firstId) {}

    Status Init(const Directory& input, const Names& reserved) {
        if (input.size() > domain.limit-domain.first) return Status::Full;
        rows = input;
        std::sort(rows.begin(), rows.end(), [](const Entry& a, const Entry& b) { return a.ordinal < b.ordinal; });
        std::set<std::uint32_t> ids;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            const auto& row = rows[i];
            if (auto status = Validate(row.definition, reserved, domain); status != Status::Ok) return status;
            if (row.id < domain.firstId || row.id >= InvalidId || row.ordinal != domain.first + i ||
                row.mask != domain.Mask(row.ordinal))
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
        if (rows.size() == domain.limit-domain.first) return Status::Full;
        if (nextId == InvalidId) return Status::IdExhausted;
        index.emplace(key, rows.size());
        const auto ordinal=domain.first+static_cast<std::uint32_t>(rows.size());
        rows.push_back({definition, nextId++, ordinal, domain.Mask(ordinal)});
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

std::optional<Numbers> ByOrdinal(const std::vector<Numbers>& values, std::uint32_t ordinal, std::uint32_t first) {
    if (ordinal < first || ordinal - first >= values.size()) return std::nullopt;
    const auto value = values[ordinal - first];
    if (!value.id) return std::nullopt;
    return value;
}

std::optional<Numbers> ById(const Directory& rows, const std::vector<Numbers>& values, std::uint32_t id, std::uint32_t first) {
    for (const auto& row : rows) if (row.id == id) return ByOrdinal(values, row.ordinal, first);
    return std::nullopt;
}
}

Status Encode(const Directory& saved, Reserved reserved, Bytes& output) {
    return EncodeAll(saved, {}, reserved, output);
}

Status EncodeAll(const Directory& saved, const Directory& regions, Reserved reserved, Bytes& output,
                 const Directory& allocations,const Directory& freeAreas,const Directory& overlaps,const Directory& exclusives) {
    Names names;
    if (!Base(reserved, names)) return Status::InvalidBase;
    Table table;
    if (auto s = table.Init(saved, names); s != Status::Ok) return s;
    Table regional(region);
    if (!regions.empty())
        if (auto s=regional.Init(regions, StockNames(RegionMapping::Names)); s!=Status::Ok) return s;
    Table items(allocation);
    if (!allocations.empty())
        if (auto s=items.Init(allocations,StockNames(ItemAllocationMapping::Names)); s!=Status::Ok) return s;
    Table trees(freeArea);
    if (!freeAreas.empty())
        if (auto s=trees.Init(freeAreas,StockNames(FreeAreaMapping::Names)); s!=Status::Ok) return s;
    Bytes bytes{'N','E','E',0};
    Table radii(overlap);
    if (!overlaps.empty())
        if (auto s=radii.Init(overlaps,StockNames(OverlapMapping::Names)); s!=Status::Ok) return s;
    Table groups(exclusive);
    if (!exclusives.empty())
        if (auto s=groups.Init(exclusives,StockNames(ExclusiveMapping::Names)); s!=Status::Ok) return s;
    Put(bytes, !exclusives.empty() ? WithExclusives : !overlaps.empty() ? WithOverlaps : !freeAreas.empty() ? WithFreeAreas : !allocations.empty() ? WithAllocations : (regions.empty() ? Version : WithRegions));
    Put(bytes, static_cast<std::uint32_t>(table.rows.size()+regional.rows.size()+items.rows.size()+trees.rows.size()+radii.rows.size()+groups.rows.size()));
    for (const auto* group : {&table, &regional, &items, &trees, &radii, &groups}) for (const auto& row : group->rows) {
        const auto& d = row.definition;
        if (bytes.size()+3+d.modId.size()+d.category.size()+d.name.size()+16+4>DirectoryLimit) return Status::Full;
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
    Directory regions;
    return DecodeAll(bytes,reserved,output,regions);
}

Status DecodeAll(std::span<const std::uint8_t> bytes, Reserved reserved, Directory& output, Directory& regions,
                 Directory* allocations,Directory* freeAreas,Directory* overlaps,Directory* exclusives) {
    if (exclusives && (exclusives==overlaps || exclusives==freeAreas || exclusives==allocations ||
                       exclusives==&output || exclusives==&regions)) return Status::Malformed;
    if (overlaps && (overlaps==freeAreas || overlaps==allocations || overlaps==&output || overlaps==&regions)) return Status::Malformed;
    if (freeAreas && (freeAreas==allocations || freeAreas==&output || freeAreas==&regions)) return Status::Malformed;
    if (&output==&regions || allocations==&output || allocations==&regions ||
        bytes.size()<8 || Word(bytes)!=0x0045454e) return Status::Malformed;
    const auto version=Word(bytes.subspan(4));
    const bool hasGroups=version==WithExclusives && exclusives && overlaps && freeAreas && allocations;
    const bool radii=hasGroups || (version==WithOverlaps && overlaps && freeAreas && allocations);
    const bool trees=radii || (version==WithFreeAreas && freeAreas && allocations);
    const bool items=(version==WithAllocations && allocations) || trees;
    if (version!=Version && version!=WithRegions && !items) return Status::UnsupportedVersion;
    const bool combined=version!=Version;
    if (bytes.size() < 16 || bytes.size() > (radii ? DirectoryLimit : trees ? TreeBytes : items ? AllBytes : (combined ? CombinedBytes : MaxBytes)) ||
        Checksum(bytes.first(bytes.size()-4)) != Word(bytes.last(4))) return Status::Malformed;
    const auto count = Word(bytes.subspan(8));
    if (count > MaxEntries+(combined ? RegionEntries : 0)+(items ? AllocationEntries : 0)+(trees ? FreeEntries : 0)+(radii ? OverlapEntries : 0)+(hasGroups ? ExclusiveEntries : 0)) return Status::Full;
    bytes = bytes.subspan(12, bytes.size()-16);
    Directory uniqueRows, regionRows, itemRows, treeRows, radiusRows, exclusiveRows;
    unsigned previous=0;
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
        constexpr Domain domains[]{uniqueDomain,region,allocation,freeArea,overlap,exclusive};
        Directory* groups[]{&uniqueRows,&regionRows,&itemRows,&treeRows,&radiusRows,&exclusiveRows};
        const unsigned last=hasGroups ? 5 : radii ? 4 : trees ? 3 : items ? 2 : combined ? 1 : 0;
        unsigned index=0;
        while (index<=last && definition.category!=domains[index].category) ++index;
        if (index>last) return Status::UnsupportedCategory;
        if (index<previous) return Status::InvalidEntry;
        previous=index;
        auto& rows=*groups[index];
        const auto& domain=domains[index];
        if (rows.size()>=domain.limit-domain.first) return Status::Full;
        if (ordinal != domain.first + rows.size()) return Status::InvalidEntry;
        rows.push_back({std::move(definition), Word(bytes), ordinal,
                        Word(bytes.subspan(8)) | (static_cast<std::uint64_t>(Word(bytes.subspan(12))) << 32)});
        bytes = bytes.subspan(16);
    }
    if (!bytes.empty() || (version==WithRegions && regionRows.empty()) || (version==WithAllocations && itemRows.empty()) ||
        (version==WithFreeAreas && treeRows.empty()) || (version==WithOverlaps && radiusRows.empty()) ||
        (hasGroups && exclusiveRows.empty())) return Status::Malformed;
    Names names;
    if (!Base(reserved, names)) return Status::InvalidBase;
    Table table, regional(region);
    if (auto s=table.Init(uniqueRows, names); s!=Status::Ok) return s;
    if (combined)
        if (auto s=regional.Init(regionRows, StockNames(RegionMapping::Names)); s!=Status::Ok) return s;
    Table parsedItems(allocation);
    if (items)
        if (auto s=parsedItems.Init(itemRows,StockNames(ItemAllocationMapping::Names)); s!=Status::Ok) return s;
    Table parsedTrees(freeArea);
    if (trees)
        if (auto s=parsedTrees.Init(treeRows,StockNames(FreeAreaMapping::Names)); s!=Status::Ok) return s;
    Table parsedRadii(overlap);
    if (radii)
        if (auto s=parsedRadii.Init(radiusRows,StockNames(OverlapMapping::Names)); s!=Status::Ok) return s;
    Table parsedGroups(exclusive);
    if (!exclusiveRows.empty())
        if (auto s=parsedGroups.Init(exclusiveRows,StockNames(ExclusiveMapping::Names)); s!=Status::Ok) return s;
    if (exclusives) exclusives->swap(parsedGroups.rows);
    if (overlaps) overlaps->swap(parsedRadii.rows);
    if (freeAreas) freeAreas->swap(parsedTrees.rows);
    if (allocations) allocations->swap(parsedItems.rows);
    output.swap(table.rows);
    regions.swap(regional.rows);
    return Status::Ok;
}

namespace {
// NEE3 wraps an intact NEE2, NEE4 or private NEE5 directory, followed by ordered menu values.
// Reserve the maximum directory even on small saves. Adding enum owners
// later must never force existing menu data out of the record.
static_assert(NMB_ENUM_RECORD_LIMIT==NMB_SAVE_DATA_MAX_MODULE_BYTES);
constexpr std::uint32_t WithMenus=3;
constexpr size_t MenuLimit=RegionMenus::peers*(RegionMapping::Width-RegionMenus::first);
constexpr size_t MenuBudget(bool allocations,bool trees) {
    // Versions 1/2/4/5 reserve their worst-case directory size. Versions 6 and 7
    // use the actual encoded size instead because the WORD range exceeds 1 MiB.
    return NMB_ENUM_RECORD_LIMIT-(trees ? TreeBytes : allocations ? AllBytes : CombinedBytes)-20;
}
constexpr size_t ButtonBytes=5, RowBytes=24+9*ButtonBytes;

bool ValidMenu(const Directory& regions,const SavedMenu* previous,const SavedMenu& row) {
    if (row.peer>=RegionMenus::peers || (previous &&
        std::pair{previous->peer,previous->regionId}>=std::pair{row.peer,row.regionId})) return false;
    return std::any_of(regions.begin(),regions.end(),[&](const auto& r){ return r.id==row.regionId; });
}
}

bool LegacyMenusFit(std::span<const SavedMenu> menus,bool allocations,bool trees) {
    // Already decoded and bounded by the record limit. Only the reservation changes.
    size_t bytes=menus.size()*RowBytes;
    for (const auto& row:menus) bytes+=(row.value.left.size()+row.value.right.size())*ButtonBytes;
    return bytes<=MenuBudget(allocations,trees);
}

Status EncodeWorld(const Directory& unique,const Directory& regions,
                   std::span<const SavedMenu> menus,Reserved reserved,Bytes& output,const Directory& allocations,const Directory& freeAreas,const Directory& overlaps,const Directory& exclusives) {
    if (menus.empty()) return EncodeAll(unique,regions,reserved,output,allocations,freeAreas,overlaps,exclusives);
    if (menus.size()>MenuLimit) return Status::Full;
    Bytes directory;
    if (auto status=EncodeAll(unique,regions,reserved,directory,allocations,freeAreas,overlaps,exclusives); status!=Status::Ok) return status;
    const size_t budget=overlaps.empty() && exclusives.empty() ? MenuBudget(!allocations.empty(),!freeAreas.empty()) : DirectoryLimit-directory.size();
    size_t remaining=budget;
    const SavedMenu* previous=nullptr;
    for (const auto& row:menus) {
        if (!ValidMenu(regions,previous,row)) return Status::InvalidEntry;
        previous=&row;
        if (remaining<RowBytes) return Status::Full;
        remaining-=RowBytes;
        for (auto size:{row.value.left.size(),row.value.right.size()}) {
            if (size>remaining/ButtonBytes) return Status::Full;
            remaining-=size*ButtonBytes;
        }
    }
    Bytes bytes{'N','E','E',0};
    bytes.reserve(20+directory.size()+budget-remaining);
    Put(bytes,WithMenus);
    Put(bytes,static_cast<std::uint32_t>(directory.size()));
    bytes.insert(bytes.end(),directory.begin(),directory.end());
    Put(bytes,static_cast<std::uint32_t>(menus.size()));
    for (const auto& row:menus) {
        const auto& value=row.value;
        Put(bytes,row.peer);
        Put(bytes,row.regionId);
        Put(bytes,static_cast<std::uint32_t>(value.lockPosition));
        Put(bytes,static_cast<std::uint32_t>(value.lockPosition>>32));
        Put(bytes,static_cast<std::uint32_t>(value.left.size()));
        Put(bytes,static_cast<std::uint32_t>(value.right.size()));
        auto write=[&](const auto& buttons) {
            for (const auto& button:buttons) {
                Put(bytes,button.building);
                bytes.push_back(button.productionChain);
            }
        };
        write(value.buttons);
        write(value.left);
        write(value.right);
    }
    Put(bytes,Checksum(bytes));
    output.swap(bytes);
    return Status::Ok;
}

Status DecodeWorld(std::span<const std::uint8_t> bytes,Reserved reserved,
                   Directory& unique,Directory& regions,std::vector<SavedMenu>& menus,Directory* allocations,
                   Directory* freeAreas,Directory* overlaps,Directory* exclusives) {
    if (exclusives && (exclusives==overlaps || exclusives==freeAreas || exclusives==allocations ||
                       exclusives==&unique || exclusives==&regions)) return Status::Malformed;
    if (overlaps && (overlaps==freeAreas || overlaps==allocations || overlaps==&unique || overlaps==&regions)) return Status::Malformed;
    if (freeAreas && (freeAreas==allocations || freeAreas==&unique || freeAreas==&regions)) return Status::Malformed;
    if (&unique==&regions || allocations==&unique || allocations==&regions || bytes.size()<8 || Word(bytes)!=0x0045454e) return Status::Malformed;
    if (Word(bytes.subspan(4))!=WithMenus) {
        auto status=DecodeAll(bytes,reserved,unique,regions,allocations,freeAreas,overlaps,exclusives);
        if (status==Status::Ok) menus.clear();
        return status;
    }
    if (bytes.size()<20 || bytes.size()>NMB_ENUM_RECORD_LIMIT ||
        Checksum(bytes.first(bytes.size()-4))!=Word(bytes.last(4))) return Status::Malformed;
    const auto length=Word(bytes.subspan(8));
    if (length>(overlaps ? DirectoryLimit : freeAreas ? TreeBytes : AllBytes) || length>bytes.size()-20) return Status::Malformed;
    Directory families,areas,items,trees,radii,groups;
    if (auto status=DecodeAll(bytes.subspan(12,length),reserved,families,areas,allocations?&items:nullptr,freeAreas?&trees:nullptr,overlaps?&radii:nullptr,exclusives?&groups:nullptr);
        status!=Status::Ok) return status;
    if (radii.empty() && groups.empty() && bytes.size()-20-length>MenuBudget(!items.empty(),!trees.empty())) return Status::Malformed;
    auto count=Word(bytes.subspan(12+length));
    bytes=bytes.subspan(16+length,bytes.size()-20-length);
    if (!count || count>MenuLimit || count>bytes.size()/RowBytes) return Status::Malformed;
    std::vector<SavedMenu> rows;
    rows.reserve(count);
    for (std::uint32_t i=0;i<count;++i) {
        if (bytes.size()<RowBytes) return Status::Malformed;
        SavedMenu row{Word(bytes),Word(bytes.subspan(4)),{}};
        if (!ValidMenu(areas,i?&rows.back():nullptr,row)) return Status::InvalidEntry;
        auto& value=row.value;
        value.lockPosition=Word(bytes.subspan(8)) |
            (static_cast<std::uint64_t>(Word(bytes.subspan(12)))<<32);
        const auto left=Word(bytes.subspan(16)), right=Word(bytes.subspan(20));
        const size_t available=(bytes.size()-RowBytes)/ButtonBytes;
        if (left>available || right>available-left) return Status::Malformed;
        bytes=bytes.subspan(24);
        value.left.resize(left);
        value.right.resize(right);
        auto read=[&](auto& buttons) {
            for (auto& button:buttons) {
                button={Word(bytes),bytes[4]};
                bytes=bytes.subspan(ButtonBytes);
            }
        };
        read(value.buttons);
        read(value.left);
        read(value.right);
        rows.push_back(std::move(row));
    }
    if (!bytes.empty()) return Status::Malformed;
    unique.swap(families);
    regions.swap(areas);
    if (allocations) allocations->swap(items);
    if (exclusives) exclusives->swap(groups);
    if (overlaps) overlaps->swap(radii);
    if (freeAreas) freeAreas->swap(trees);
    menus.swap(rows);
    return Status::Ok;
}

Status Reconcile(const Directory& saved, const Directory& process,
                 std::span<const Definition> active, Reserved reserved, Mapping& output,
                 std::vector<Skipped>* omissions) {
    return Mapping::Build(saved, process, active, reserved, output, Family::UniqueType, omissions);
}

Status Mapping::Build(const Directory& saved, const Directory& process,
                      std::span<const Definition> active, Reserved reserved, Mapping& output, Family family,
                      std::vector<Skipped>* omissions) {
    const auto domain=family==Family::SocketExclusiveGroup ? exclusive :
        family==Family::SocketScopeRadiusOverlapCategory ? overlap : family==Family::FreeAreaType ? freeArea :
        family==Family::ItemAllocation ? allocation : (family==Family::Region ? region : uniqueDomain);
    Names names;
    if (family!=Family::UniqueType) {
        names=StockNames(reserved);
    } else if (!Base(reserved, names)) return Status::InvalidBase;
    if (active.size() > domain.limit-domain.first) return Status::Full;
    Table archive(domain), runtime(domain);
    if (auto s = archive.Init(saved, names); s != Status::Ok) return s;
    if (auto s = runtime.Init(process, names); s != Status::Ok) return s;
    std::map<std::string, const Definition*> claims;
    for (const auto& definition : active) {
        if (auto s = Validate(definition, names, domain); s != Status::Ok) return s;
        if (!claims.emplace(NameKey(definition.name), &definition).second) return Status::Duplicate;
    }
    // A full world keeps all prior definitions. Only the live UniqueType
    // loader opts into partial routes. Other callers retain strict errors.
    std::vector<Skipped> skipped;
    for (const auto& [key, claim] : claims) {
        auto s = archive.Add(key, *claim);
        // Report a conflicting saved name once, when we visit its row below.
        if (s == Status::OwnerConflict && omissions && runtime.index.contains(key) &&
            runtime.rows[runtime.index.at(key)].definition.modId == claim->modId) continue;
        if (s == Status::Full && omissions) skipped.push_back({*claim,{}});
        else if (s != Status::Ok) return s;
    }

    Mapping next;
    next.first_ = domain.first;
    next.inputCount_ = saved.size();
    for (const auto& row : archive.rows) {
        const auto key = NameKey(row.definition.name);
        auto s = runtime.Add(key, row.definition);
        if (omissions && next.toProcess_.size() < saved.size() &&
            (s == Status::Full || s == Status::OwnerConflict)) {
            // Preserve the saved slot, including its position and owner.
            // No other process slot may stand in for the missing name.
            skipped.push_back({row.definition, s == Status::OwnerConflict
                ? runtime.rows[runtime.index.at(key)].definition.modId : std::string{}});
            next.toProcess_.push_back({});
            continue;
        }
        if (s != Status::Ok) return s;
        const auto& current = runtime.rows[runtime.index.at(key)];
        next.toProcess_.push_back({current.id, current.ordinal});
        next.toSaved_.resize(runtime.rows.size());
        next.toSaved_[current.ordinal - domain.first] = {row.id, row.ordinal};
    }
    next.saved_ = std::move(archive.rows);
    next.process_ = std::move(runtime.rows);
    if (omissions) *omissions = std::move(skipped);
    output = std::move(next);
    return Status::Ok;
}

std::optional<Numbers> Mapping::ReadId(std::uint32_t id) const {
    for (std::size_t i = 0; i < inputCount_ && i < saved_.size() && i < toProcess_.size(); ++i)
        if (saved_[i].id == id) return FromSavedOrdinal(saved_[i].ordinal);
    return std::nullopt;
}

std::optional<Numbers> Mapping::ReadOrdinal(std::uint32_t ordinal) const {
    if (ordinal < first_ || ordinal - first_ >= inputCount_) return std::nullopt;
    return FromSavedOrdinal(ordinal);
}

std::optional<Numbers> Mapping::FromSavedId(std::uint32_t id) const { return ById(saved_, toProcess_, id, first_); }
std::optional<Numbers> Mapping::FromSavedOrdinal(std::uint32_t ord) const { return ByOrdinal(toProcess_, ord, first_); }
std::optional<Numbers> Mapping::FromProcessId(std::uint32_t id) const { return ById(process_, toSaved_, id, first_); }
std::optional<Numbers> Mapping::FromProcessOrdinal(std::uint32_t ord) const { return ByOrdinal(toSaved_, ord, first_); }
}
