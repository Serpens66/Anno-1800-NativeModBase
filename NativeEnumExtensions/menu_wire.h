#pragma once
#include "region_menus.h"
#include "enum_archive_api.h"
#include "fixed_enum_slots.h"
#include <array>

namespace nee::saved::menu_wire {
inline std::uint32_t Checksum(std::span<const std::uint8_t> bytes) {
    // Nested records check the same menu bytes several times. Precompute
    // the eight reflected CRC-32 steps for one byte without changing the wire format.
    static constexpr auto table=[] {
        std::array<std::uint32_t,256> entries{};
        for (std::uint32_t i=0;i<entries.size();++i) {
            auto value=i;
            for (unsigned bit=0;bit<8;++bit)
                value=(value>>1)^((value&1)?0xedb88320u:0u);
            entries[i]=value;
        }
        return entries;
    }();
    std::uint32_t crc = 0xffffffff;
    for (auto byte : bytes) crc=(crc>>8)^table[(crc^byte)&0xffu];
    return ~crc;
}

inline void Put(Bytes& bytes, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) bytes.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
}

// Each caller first checks the remaining length of the complete fixed part.
inline std::uint32_t Word(std::span<const std::uint8_t> bytes) {
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) value |= static_cast<std::uint32_t>(bytes[i]) << (8 * i);
    return value;
}

inline constexpr size_t MenuLimit=RegionMenus::peers*(RegionMapping::Width-RegionMenus::first);
constexpr size_t ButtonBytes=5, RowBytes=24+9*ButtonBytes;

inline bool ValidMenu(const Directory* regions,const SavedMenu* previous,const SavedMenu& row) {
    if (row.peer>=RegionMenus::peers || (previous &&
        std::pair{previous->peer,previous->regionId}>=std::pair{row.peer,row.regionId})) return false;
    // An absent legacy directory denotes fixed IDs, never Vanilla slots.
    static_assert(nmb::fixed_slots::regions.firstOrdinal==RegionMenus::first &&
                  nmb::fixed_slots::regions.count==RegionMapping::Width-RegionMenus::first);
    if (!regions) return row.regionId>=nmb::fixed_slots::firstRegionId &&
        row.regionId-nmb::fixed_slots::firstRegionId<nmb::fixed_slots::regions.count;
    return std::any_of(regions->begin(),regions->end(),[&](const auto& r){ return r.id==row.regionId; });
}

inline Status Measure(std::span<const SavedMenu> menus,const Directory* regions,size_t budget,size_t& used) {
    if (menus.empty()) return Status::InvalidEntry;
    if (menus.size()>MenuLimit) return Status::Full;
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
    used=budget-remaining;
    return Status::Ok;
}

inline void Write(Bytes& bytes,std::span<const SavedMenu> menus) {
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
}

inline Status Read(std::span<const std::uint8_t> bytes,std::uint32_t count,
                   const Directory* areas,std::vector<SavedMenu>& output) {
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
    output.swap(rows);
    return Status::Ok;
}
}
