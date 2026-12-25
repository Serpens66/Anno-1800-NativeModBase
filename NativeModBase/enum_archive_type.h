#pragma once
#include "enum_archive.h"
#include "save_data_native.h"

namespace nmb::enum_archive {
namespace native=sd::native;
namespace off=anno1800::game;

struct TypeCodec {
    native::Lookup lookup;
    void (*begin)(void*,const char*);
    void (*field)(void*,const char*,uint16_t*,uint16_t);
    void (*end)(void*);
    bool (*open)(void*,const char*);
    void (*pop)(void*);
    using Original=void(*)(void*,void*,uint16_t*);

    uint16_t savedId(void* db,bool& nested) const {
        return savedIdInGroup(db,nested,"Type");
    }
    // Current group header and remaining records, not a bounded subtree.
    // The caller must qualify the serializer and check the exact end tag.
    template<size_t N>
    std::span<const uint8_t> groupRecords(void* db,const char (&group)[N]) const {
        using native::read;
        const auto member=native::CurrentMember(db);
        auto records=sd::CurrentFileDbRecords(member);
        if (records.empty()) return {};
        auto top=read<uintptr_t>(db,off::FileDb::stackEnd.offset);
        auto parent=read<void*>(reinterpret_cast<void*>(top-16),off::FileDbFrame::parent.offset);
        if (!parent) return {};
        auto atom=read<uintptr_t>(parent,off::FileDbNode::atom.offset);
        auto base=reinterpret_cast<uintptr_t>(records.data());
        if (atom<base || atom-base>records.size() || records.size()-(atom-base)<16) return {};
        auto groups=read<void*>(db,off::FileDb::groups.offset);
        if (!groups) return {};
        const auto type=native::dictionary(lookup,groups,group);
        auto data=records.subspan(atom-base);
        if (!type || type>=0x8000 || read<uint64_t>(data.data(),0)!=(uint64_t(type)<<32)) return {};
        return data;
    }
    // Count only direct children. A native open alone cannot distinguish
    // the first of two conflicting siblings from a unique group.
    template<size_t N,size_t M>
    sd::FieldStatus singleGroup(void* db,const char (&parent)[N],const char (&key)[M]) const {
        using Status=sd::FieldStatus;
        auto bytes=groupRecords(db,parent);
        if (bytes.empty()) return Status::Unreadable;
        auto groups=native::read<void*>(db,off::FileDb::groups.offset);
        const auto target=native::dictionary(lookup,groups,key);
        if (target!=UINT32_MAX && (!target || target>=0x8000)) return Status::Unreadable;
        bytes=bytes.subspan(8);
        size_t depth=1;
        Status result=Status::Missing;
        uint32_t width,id;
        while (sd::ConsumeWord(bytes,width) && sd::ConsumeWord(bytes,id)) {
            if (id>=0x8000) {
                const auto skip=(uint64_t(width)+7)&~uint64_t{7};
                if (id>=0xffff || skip>bytes.size()) return Status::Unreadable;
                bytes=bytes.subspan(size_t(skip));
            } else if (width) return Status::Unreadable;
            else if (!id) {
                if (!--depth) return result;
            } else {
                if (depth==1 && id==target) {
                    if (result==Status::Present) return Status::Unreadable;
                    result=Status::Present;
                }
                ++depth;
            }
        }
        return Status::Unreadable;
    }
    template<size_t N>
    bool fieldHeader(void* db,uint64_t header,const char (&key)[N]) const {
        auto fields=native::read<void*>(db,off::FileDb::fields.offset);
        if (!fields) return false;
        const auto id=native::dictionary(lookup,fields,key);
        return id>=0x8000 && id<0xffff && (header>>32)==id;
    }
    template<size_t N>
    uint16_t savedIdInGroup(void* db,bool& nested,const char (&group)[N]) const {
        nested=false;
        using native::read;
        auto data=groupRecords(db,group);
        if (data.size()<32) return UINT16_MAX;
        auto groups=read<void*>(db,off::FileDb::groups.offset);
        auto fields=read<void*>(db,off::FileDb::fields.offset);
        if (!fields) return UINT16_MAX;
        const auto id=native::dictionary(lookup,fields,"id");
        if (id<0x8000 || id>=0xffff) return UINT16_MAX;
        auto exact=[&](size_t offset) {
            return read<uint64_t>(data.data(),offset)==((uint64_t(id)<<32)|2) &&
                !read<uint64_t>(data.data(),offset+16);
        };
        if (exact(8)) return read<uint16_t>(data.data(),16);
        const auto value=native::dictionary(lookup,groups,"value");
        if (data.size()>=48 && value && value<0x8000 &&
            read<uint64_t>(data.data(),8)==(uint64_t(value)<<32) && exact(16) &&
            !read<uint64_t>(data.data(),40)) {
            nested=true;
            return read<uint16_t>(data.data(),24);
        }
        return UINT16_MAX;
    }
    void decode(Original original,void* self,void* db,uint16_t* ordinal,const Directory* world) const {
        bool nested{};
        const auto id=savedId(db,nested);
        if (id!=UINT16_MAX && id>=firstId) {
            // Consume through the native iterator without running the
            // unknown-ID legacy fallback on a current-format record.
            uint16_t wire=UINT16_MAX;
            if (!nested || open(db,"value")) {
                field(db,"id",&wire,UINT16_MAX);
                if (nested) pop(db);
            }
            *ordinal=world && wire==id ? world->incoming(id) : UINT16_MAX;
            return;
        }
        original(self,db,ordinal);
        // Never reinterpret a legacy process ordinal as a newly allocated family.
        if (*ordinal>=first) *ordinal=UINT16_MAX;
    }
    void encode(Original original,void* self,void* db,uint16_t* ordinal,const Directory* world) const {
        if (*ordinal<first || *ordinal==UINT16_MAX) return original(self,db,ordinal);
        auto id=world ? world->outgoing(*ordinal) : UINT16_MAX;
        if (id==UINT16_MAX) {
            uint16_t unknown=UINT16_MAX;
            return original(self,db,&unknown);
        }
        begin(db,"value");
        uint16_t wire=static_cast<uint16_t>(id);
        field(db,"id",&wire,UINT16_MAX);
        end(db);
    }
};
} // namespace nmb::enum_archive
