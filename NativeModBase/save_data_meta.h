#pragma once
#include "save_data_filedb.h"
#include <set>
#include <string_view>

namespace nmb::save_data {
// Only the current data member. No cursor changes, FileDB calls, or retained
// archive addresses. A malformed dictionary never means a new game.
struct MetaField {
    FieldStatus status=FieldStatus::Unreadable;
    uint16_t manager{},field{};
    std::span<const uint8_t> bytes{};
};

namespace detail {
struct Dictionary {
    std::vector<bool> known;
    uint16_t found{};
    bool parse(std::span<const uint8_t> bytes,uint32_t first,uint32_t limit,std::string_view wanted) {
        uint32_t count{};
        if (!ConsumeWord(bytes,count) || count>limit-first || bytes.size()<2ull*count) return false;
        auto ids=bytes.first(2ull*count);
        bytes=bytes.subspan(ids.size());
        known.resize(limit);
        std::set<std::string_view> names;
        for (size_t i=0;i<count;++i) {
            const auto id=static_cast<uint16_t>(ids[i*2] | (ids[i*2+1]<<8));
            if (id<first || id>=limit || known[id]) return false;
            const auto end=std::find(bytes.begin(),bytes.end(),uint8_t{0});
            if (end==bytes.end() || end==bytes.begin()) return false;
            const std::string_view name(reinterpret_cast<const char*>(bytes.data()),end-bytes.begin());
            if (!names.insert(name).second) return false;
            known[id]=true;
            if (name==wanted) found=id;
            bytes=bytes.subspan(name.size()+1);
        }
        return bytes.size()<8 && std::all_of(bytes.begin(),bytes.end(),[](auto b){return !b;});
    }
};
}

inline MetaField InspectMetaField(std::span<const uint8_t> member) {
    auto atoms=CurrentFileDbRecords(member);
    if (member.size()%8 || atoms.empty()) return {};
    auto footer=member.last(12);
    uint32_t split{};
    if (!ConsumeWord(footer,split) || split%8) return {};
    detail::Dictionary groups,fields;
    if (!groups.parse(member.subspan(atoms.size(),split-atoms.size()),2,0x8000,"MetaGameManager") ||
        !groups.found || !fields.parse(member.subspan(split,member.size()-24-split),0x8001,0xffff,"NativeModBase"))
        return {};

    uint32_t size{},id{};
    if (!ConsumeWord(atoms,size) || !ConsumeWord(atoms,id) || size || id!=groups.found) return {};
    MetaField result{FieldStatus::Missing,groups.found,fields.found};
    size_t depth=1;
    while (ConsumeWord(atoms,size) && ConsumeWord(atoms,id)) {
        if (id<0x8000) {
            if (size) return {};
            if (id) {
                if (id!=1 && !groups.known[id]) return {};
                ++depth;
            } else if (--depth==0) {
                // The manager and the synthetic root must be the last two closes.
                if (atoms.size()!=8 || !ConsumeWord(atoms,size) || !ConsumeWord(atoms,id) || size || id)
                    return {};
                return result;
            }
        } else {
            const auto padded=(uint64_t(size)+7)&~uint64_t{7};
            if (id>=0xffff || (id!=0x8000 && !fields.known[id]) || padded>atoms.size()) return {};
            if (depth==1 && id==fields.found) {
                if (result.status==FieldStatus::Present || size>MaxEnvelopeBytes) return {};
                result.status=FieldStatus::Present;
                result.bytes=atoms.first(size);
            }
            atoms=atoms.subspan(static_cast<size_t>(padded));
        }
    }
    return {};
}
} // namespace nmb::save_data
