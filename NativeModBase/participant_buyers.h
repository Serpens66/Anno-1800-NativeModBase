#pragma once
#include "save_data_filedb.h"
#include "save_data_native.h"

namespace nmb::participant {
// Private FileDB adapter. The caller owns the current Sellable group and
// calls the original serializer first. No additional participant is published.
struct Buyers {
    using Mask=std::array<uint64_t,3>;
    using Integer=void(*)(void*,const char*,uint32_t*,uint32_t);
    static constexpr char key[]="NEE_Buyers170";
    static constexpr uint64_t lower=(uint64_t{1}<<41)-1;
    static constexpr uint64_t reserved=uint64_t{1}<<41; // scope sentinel 169
    static constexpr uint32_t additional=(1u<<22)-1;

    // Old unrestricted offers stay open. Explicit zero must be serialized
    // when an offer admits all original buyers but excludes the new ones.
    static constexpr uint32_t inherited(const Mask& bits) noexcept {
        return bits[0]==UINT64_MAX && bits[1]==UINT64_MAX && (bits[2]&lower)==lower
               ? additional : 0;
    }

    static bool write(void* db,Integer integer,bool onSale,const Mask& bits) {
        if (!db || !integer || (bits[2]&reserved)) return false;
        if (onSale) {
            uint32_t high=uint32_t(bits[2]>>42);
            const auto fallback=inherited(bits);
            if (high!=fallback) integer(db,key,&high,fallback);
        }
        return true;
    }

    // Run after the original Sellable method, while its group is still open.
    // The integer writer returns no status. Verify the actual appended record
    // after any buffer relocation before reporting success to the caller.
    static bool after(void* db,Integer integer,save_data::native::Lookup lookup,bool onSale,Mask& bits) {
        namespace off=anno1800::game;
        using save_data::native::read;
        if (!db || !lookup) return false;
        if (read<uint8_t>(db,off::FileDb::reading.offset))
            return restoreCurrent(db,lookup,onSale,bits);
        if (!onSale) return restore(bits,false,save_data::FieldStatus::Missing,{});
        if (bits[2]&reserved) return false;
        const auto high=uint32_t(bits[2]>>42);
        if (high==inherited(bits)) return true;
        const auto pos=read<uint32_t>(db,off::FileDb::length.offset);
        if (pos%8 || pos>UINT32_MAX-16 || !write(db,integer,true,bits) ||
            read<uint32_t>(db,off::FileDb::length.offset)!=pos+16) return false;
        const auto buffer=read<void*>(db,off::FileDb::buffer.offset);
        auto fields=read<void*>(db,off::FileDb::fields.offset);
        if (!buffer || !fields) return false;
        const auto begin=read<uintptr_t>(buffer,off::FileDbBytes::begin.offset);
        const auto end=read<uintptr_t>(buffer,off::FileDbBytes::end.offset);
        if (!begin || end<begin || end-begin<pos+16) return false;
        const auto field=save_data::native::dictionary(lookup,fields,key);
        const auto entry=reinterpret_cast<const void*>(begin+pos);
        return field>=0x8000 && field<0xffff && read<uint32_t>(entry,0)==4 &&
               read<uint32_t>(entry,4)==field && read<uint32_t>(entry,8)==high;
    }

    // Only the verified Sellable serializer knows which object owns this
    // group. A dictionary hit alone cannot distinguish adjacent offers.
    static bool restoreCurrent(void* db,save_data::native::Lookup lookup,bool onSale,Mask& bits) {
        namespace native=save_data::native;
        namespace off=anno1800::game;
        using native::read;
        using Status=save_data::FieldStatus;
        const auto records=save_data::CurrentFileDbRecords(native::CurrentMember(db));
        if (!lookup || records.empty()) return false;
        const auto top=read<uintptr_t>(db,off::FileDb::stackEnd.offset);
        auto parent=read<void*>(reinterpret_cast<void*>(top-16),off::FileDbFrame::parent.offset);
        auto fields=read<void*>(db,off::FileDb::fields.offset);
        if (!parent || !fields) return false;
        const auto atom=read<uintptr_t>(parent,off::FileDbNode::atom.offset);
        const auto start=reinterpret_cast<uintptr_t>(records.data());
        if (atom<start || atom-start>=records.size() || (atom-start)%8) return false;
        auto bytes=records.subspan(atom-start);
        auto header=bytes;
        uint32_t width,group;
        if (!save_data::ConsumeWord(header,width) || width || !save_data::ConsumeWord(header,group) ||
            !group || group>=0x8000) return false;
        const auto field=native::dictionary(lookup,fields,key);
        if (field==UINT32_MAX) return restore(bits,onSale,Status::Missing,{});
        if (field<0x8000 || field>=0xffff) return false;
        std::span<const uint8_t> payload;
        const auto status=save_data::ReadFileDbField(bytes,uint16_t(group),uint16_t(field),payload);
        return restore(bits,onSale,status,payload);
    }

    // Only a missing field inherits permissions. A malformed field must not
    // be silently converted to the native integer reader's fallback.
    static bool restore(Mask& stock,bool onSale,save_data::FieldStatus status,
                        std::span<const uint8_t> payload) noexcept {
        using Status=save_data::FieldStatus;
        if (stock[2]&~lower) return false;
        uint32_t high=inherited(stock);
        if (status==Status::Present) {
            if (!save_data::ConsumeWord(payload,high) || !payload.empty() || high>additional)
                return false;
        } else if (status!=Status::Missing || !payload.empty()) return false;
        // The original owner resets all low permissions when off sale.
        if (!onSale && (inherited(stock)!=additional || high!=additional)) return false;
        stock[2]|=uint64_t(high)<<42;
        return true;
    }
};
}
