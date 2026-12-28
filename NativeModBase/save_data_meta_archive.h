#pragma once
#include "save_data_meta.h"
#include "save_data_native.h"

namespace nmb::save_data::native {
inline constexpr char ManagerName[]="MetaGameManager", HostName[]="NativeModBase";

// Only within a qualified synchronous manager call. No borrowed pointer
// survives the callback. Require agreement with both native dictionaries.
inline MetaField ReadMeta(void* db, Lookup lookup) {
    if (!lookup) return {};
    auto bytes=CurrentMember(db);
    if (bytes.empty()) return {};
    auto frames=read<const uint8_t*>(db,off::FileDb::stackBegin.offset);
    if (read<uintptr_t>(db,off::FileDb::stackEnd.offset)-reinterpret_cast<uintptr_t>(frames)!=32)
        return {};
    auto root=read<void*>(db,off::FileDb::root.offset);
    if (read<void*>(frames+16,off::FileDbFrame::parent.offset)!=
        read<void*>(root,off::FileDbNode::firstChild.offset)) return {};
    auto groups=read<void*>(db,off::FileDb::groups.offset);
    auto fields=read<void*>(db,off::FileDb::fields.offset);
    auto result=InspectMetaField(bytes);
    if (!groups || !fields || result.status==FieldStatus::Unreadable ||
        dictionary(lookup,groups,ManagerName)!=result.manager ||
        dictionary(lookup,fields,HostName)!=(result.field ? result.field : UINT32_MAX)) return {};
    return result;
}

inline std::span<const uint8_t> Written(void* db) noexcept {
    if (!db || read<uint8_t>(db,off::FileDb::reading.offset)) return {};
    auto buffer=read<void*>(db,off::FileDb::buffer.offset);
    auto size=read<uint32_t>(db,off::FileDb::length.offset);
    if (!buffer || size%8 || !size) return {};
    auto first=read<uintptr_t>(buffer,off::FileDbBytes::begin.offset);
    auto end=read<uintptr_t>(buffer,off::FileDbBytes::end.offset);
    if (!first || end<first || end-first<size || end>read<uintptr_t>(buffer,off::FileDbBytes::capacity.offset))
        return {};
    return {reinterpret_cast<const uint8_t*>(first),size};
}

inline bool OpenManager(std::span<const uint8_t> bytes,uint32_t group) {
    uint32_t size{},id{};
    if (group<2 || group>=0x8000 || !ConsumeWord(bytes,size) || !ConsumeWord(bytes,id) ||
        size || id!=group) return false;
    size_t depth=1;
    while (!bytes.empty()) {
        if (!ConsumeWord(bytes,size) || !ConsumeWord(bytes,id) || id>=0xffff) return false;
        if (id<0x8000) {
            if (size) return false;
            if (id) ++depth;
            else if (!--depth) return false;
        } else {
            auto skip=(uint64_t(size)+7)&~uint64_t{7};
            if (skip>bytes.size()) return false;
            bytes=bytes.subspan(static_cast<size_t>(skip));
        }
    }
    return depth==1;
}

// Only the initial manager header is safe. Session substreams can share
// both dictionaries once the original serializer starts scheduling jobs.
// The caller owns an immutable snapshot outside FileDB. A failed postcheck
// is a failed request, never permission to retry against this buffer.
inline bool InitialManager(void* db,Lookup lookup) {
    if (!lookup) return false;
    const auto bytes=Written(db);
    if (bytes.size()!=8) return false;
    auto groups=read<void*>(db,off::FileDb::groups.offset);
    auto fields=read<void*>(db,off::FileDb::fields.offset);
    if (!groups || !fields || dictionary(lookup,fields,HostName)!=UINT32_MAX ||
        !OpenManager(bytes,dictionary(lookup,groups,ManagerName))) return false;
    return read<uint16_t>(fields,off::FileDbDictionary::nextId.offset)==0x8001;
}

inline bool AppendMeta(void* db,Lookup lookup,BlobWriter write,std::span<const uint8_t> payload) {
    if (!write || payload.empty() || payload.size()>MaxEnvelopeBytes || !InitialManager(db,lookup)) return false;
    constexpr size_t start=8;
    constexpr uint16_t next=0x8001;
    const auto end=payload.data()+payload.size();
    const FileDbBuffer view{payload.data(),end,end};
    write(db,HostName,&view);
    // Reacquire after a possible reallocation.
    const auto result=Written(db);
    auto fields=read<void*>(db,off::FileDb::fields.offset);
    if (!fields || result.size()!=start+8+((payload.size()+7)&~size_t{7})) return false;
    const auto key=dictionary(lookup,fields,HostName);
    return key==next && read<uint32_t>(result.data(),start)==payload.size() &&
        read<uint32_t>(result.data(),start+4)==key &&
        !std::memcmp(result.data()+start+8,payload.data(),payload.size());
}
} // namespace nmb::save_data::native
