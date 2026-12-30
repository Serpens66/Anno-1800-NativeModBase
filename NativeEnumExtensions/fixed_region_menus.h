#pragma once
#include "menu_wire.h"

namespace nee::saved {
// NEEM, version, row count, ordered rows and CRC32. Menu-only saves
// retain these bytes, including when the difficulty provider is absent.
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

// NEEC v1: sorted (one-based slot, little-endian list index) triples,
// followed by an optional complete NEEM record and a checksum over both.
// Presence is separate from index zero. A missing XML definition on reload
// must never erase the saved choice or replace it with a new default.
using DifficultyChoices=std::array<std::optional<std::uint16_t>,66>;

inline Status EncodeFixedRecord(const DifficultyChoices& choices,
                                std::span<const SavedMenu> menus,Bytes& output) {
    std::uint32_t count=0;
    for (auto value:choices) if (value) {
        if (*value>32767) return Status::InvalidEntry;
        ++count;
    }
    if (!count) return EncodeFixedMenus(menus,output);
    Bytes region;
    if (!menus.empty()) {
        auto status=EncodeFixedMenus(menus,region);
        if (status!=Status::Ok) return status;
    }
    const size_t extra=16+3*count;
    if (region.size()>NMB_ENUM_RECORD_LIMIT-extra) return Status::Full;
    Bytes bytes{'N','E','E','C'};
    bytes.reserve(extra+region.size());
    menu_wire::Put(bytes,1);
    menu_wire::Put(bytes,count);
    for (size_t i=0;i<choices.size();++i) if (auto value=choices[i]) {
        bytes.push_back(static_cast<std::uint8_t>(i+1));
        bytes.push_back(static_cast<std::uint8_t>(*value));
        bytes.push_back(static_cast<std::uint8_t>(*value>>8));
    }
    bytes.insert(bytes.end(),region.begin(),region.end());
    menu_wire::Put(bytes,menu_wire::Checksum(bytes));
    output.swap(bytes);
    return Status::Ok;
}

// NEET v1 wraps at most one complete NEEM or NEEC. No nested tracker
// records. Persist an all-clear row set after the last bit was cleared.
using TrackerBits=std::array<std::uint8_t,NMB_TRACKER_BYTES>;
using TrackerRows=std::array<TrackerBits,RegionMenus::peers>;
static_assert(RegionMenus::peers==16 && NMB_TRACKER_BYTES==15 &&
              nmb::fixed_slots::trackerCategories.count==116);
inline constexpr size_t trackerPrefix=8+RegionMenus::peers*NMB_TRACKER_BYTES;
inline constexpr size_t trackerBytes=trackerPrefix+4; // Includes the checksum.
static_assert(trackerBytes==252 && trackerBytes<NMB_ENUM_RECORD_LIMIT);

// The inner bytes must come from a successful encode or full decode.
// Only swap after copying them, since they may belong to output itself.
inline Status WrapValidatedRecord(std::span<const uint8_t> previous,
                                  const TrackerRows& trackers,Bytes& output) {
    if (previous.size()>NMB_ENUM_RECORD_LIMIT-trackerBytes) return Status::Full;
    Bytes bytes{'N','E','E','T'};
    bytes.reserve(trackerBytes+previous.size());
    menu_wire::Put(bytes,1);
    for (const auto& row:trackers) {
        if (row.back()&0xf0) return Status::InvalidEntry;
        bytes.insert(bytes.end(),row.begin(),row.end());
    }
    bytes.insert(bytes.end(),previous.begin(),previous.end());
    menu_wire::Put(bytes,menu_wire::Checksum(bytes));
    output.swap(bytes);
    return Status::Ok;
}

inline Status EncodeFixedRecord(const DifficultyChoices& choices,std::span<const SavedMenu> menus,
                                const std::optional<TrackerRows>& trackers,Bytes& output) {
    if (!trackers) return EncodeFixedRecord(choices,menus,output);
    Bytes previous;
    if (!menus.empty() || choices!=DifficultyChoices{}) {
        auto status=EncodeFixedRecord(choices,menus,previous);
        if (status!=Status::Ok) return status;
    }
    return WrapValidatedRecord(previous,*trackers,output);
}

inline Status DecodeFixedRecord(std::span<const std::uint8_t> bytes,
                                DifficultyChoices& choices,std::vector<SavedMenu>& menus,
                                std::optional<TrackerRows>* trackers=nullptr) {
    using menu_wire::Word;
    if (bytes.size()<16 || bytes.size()>NMB_ENUM_RECORD_LIMIT) return Status::Malformed;
    std::optional<TrackerRows> state;
    if (Word(bytes)==0x5445454e) {
        if (Word(bytes.subspan(4))!=1) return Status::UnsupportedVersion;
        if (bytes.size()<trackerBytes ||
            menu_wire::Checksum(bytes.first(bytes.size()-4))!=Word(bytes.last(4))) return Status::Malformed;
        auto data=bytes.subspan(8);
        for (auto& row:state.emplace()) {
            std::copy_n(data.begin(),row.size(),row.begin());
            if (row.back()&0xf0) return Status::InvalidEntry;
            data=data.subspan(row.size());
        }
        bytes=bytes.subspan(trackerPrefix,bytes.size()-trackerBytes);
        if (!bytes.empty() && bytes.size()<16) return Status::Malformed;
    }
    DifficultyChoices parsed{};
    std::vector<SavedMenu> rows;
    if (!bytes.empty() && Word(bytes)==0x4345454e) {
        if (Word(bytes.subspan(4))!=1) return Status::UnsupportedVersion;
        const auto count=Word(bytes.subspan(8));
        if (!count || count>parsed.size() || 3*count>bytes.size()-16 ||
            menu_wire::Checksum(bytes.first(bytes.size()-4))!=Word(bytes.last(4))) return Status::Malformed;
        bytes=bytes.subspan(12,bytes.size()-16);
        unsigned previous=0;
        for (std::uint32_t i=0;i<count;++i) {
            const unsigned slot=bytes[0];
            if (slot<=previous || slot>parsed.size() || bytes[2]>=128) return Status::InvalidEntry;
            parsed[slot-1]=static_cast<std::uint16_t>(bytes[1]|(bytes[2]<<8));
            previous=slot;
            bytes=bytes.subspan(3);
        }
    }
    if (!bytes.empty()) {
        auto status=DecodeFixedMenus(bytes,rows);
        if (status!=Status::Ok) return status;
    }
    if (trackers) *trackers=state;
    choices=parsed;
    menus.swap(rows);
    return Status::Ok;
}

// Leave room for the first tracker edit without emitting a new save format.
// Larger legacy records remain editable at their current size or smaller.
// A wrapped record already includes the reservation in its actual length.
inline bool EncodeMenuUpdate(const DifficultyChoices& choices,std::span<const SavedMenu> menus,
                             const std::optional<TrackerRows>& trackers,size_t priorBytes,Bytes& output) {
    Bytes next;
    if (EncodeFixedRecord(choices,menus,trackers,next)!=Status::Ok) return false;
    if (!trackers && next.size()>NMB_ENUM_RECORD_LIMIT-trackerBytes && next.size()>priorBytes) return false;
    output.swap(next);
    return true;
}

// Only the host may resolve an asset to this fixed ID. Absence and a
// malformed record are distinct, including on first use after loading.
template<class Apply>
bool UpdateFixedMenu(std::optional<std::span<const std::uint8_t>> input,
                     std::uint32_t peer,std::uint32_t regionId,bool create,Apply apply,Bytes& output) {
    std::vector<SavedMenu> rows;
    DifficultyChoices choices{};
    std::optional<TrackerRows> trackers;
    if (input && DecodeFixedRecord(*input,choices,rows,&trackers)!=Status::Ok) return false;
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
    return EncodeMenuUpdate(choices,rows,trackers,input?input->size():0,output);
}
}
