#pragma once
#include "menu_wire.h"

namespace nee::saved {
// NEEM, version, row count, ordered rows and CRC32. A world with no
// edited or initialized menus has no module record at all.
inline Status EncodeFixedMenus(std::span<const SavedMenu> menus,Bytes& output) {
    size_t used{};
    auto status=menu_wire::Measure(menus,nullptr,NMB_ENUM_RECORD_LIMIT-16,used);
    if (status!=Status::Ok) return status;
    Bytes bytes{'N','E','E','M'};
    bytes.reserve(16+used);
    menu_wire::Put(bytes,1);
    menu_wire::Write(bytes,menus);
    menu_wire::Put(bytes,menu_wire::Checksum(bytes));
    output.swap(bytes);
    return Status::Ok;
}

inline Status DecodeFixedMenus(std::span<const std::uint8_t> bytes,std::vector<SavedMenu>& output) {
    using menu_wire::Word;
    if (bytes.size()<16 || bytes.size()>NMB_ENUM_RECORD_LIMIT || Word(bytes)!=0x4d45454e)
        return Status::Malformed;
    if (Word(bytes.subspan(4))!=1) return Status::UnsupportedVersion;
    if (menu_wire::Checksum(bytes.first(bytes.size()-4))!=Word(bytes.last(4))) return Status::Malformed;
    return menu_wire::Read(bytes.subspan(12,bytes.size()-16),Word(bytes.subspan(8)),nullptr,output);
}

// Only the host may resolve an asset to this fixed ID. Absence and a
// malformed record are distinct, including on first use after loading.
template<class Apply>
bool UpdateFixedMenu(std::optional<std::span<const std::uint8_t>> input,
                     std::uint32_t peer,std::uint32_t regionId,bool create,Apply apply,Bytes& output) {
    std::vector<SavedMenu> rows;
    if (input && DecodeFixedMenus(*input,rows)!=Status::Ok) return false;
    SavedMenu key{peer,regionId,{}};
    if (!menu_wire::ValidMenu(nullptr,nullptr,key)) return false;
    auto row=std::lower_bound(rows.begin(),rows.end(),std::pair{peer,regionId},
        [](const SavedMenu& item,auto target){return std::pair{item.peer,item.regionId}<target;});
    const bool exists=row!=rows.end() && row->peer==peer && row->regionId==regionId;
    if (!exists && !create) return false;
    if (exists) key.value=row->value;
    if (!apply(key.value,exists)) return false;
    if (exists && key.value==row->value) {
        Bytes original(input->begin(),input->end());
        output.swap(original);
        return true;
    }
    if (exists) row->value=std::move(key.value);
    else rows.insert(row,std::move(key));
    return EncodeFixedMenus(rows,output)==Status::Ok;
}
}
