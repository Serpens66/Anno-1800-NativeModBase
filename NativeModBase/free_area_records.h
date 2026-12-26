#pragma once
#include "enum_archive_type.h"
#include <vector>

namespace nmb::enum_archive {
// Current FileDB only. Inspect the direct children without advancing the
// native cursor. Vanilla probes both dictionaries for CreatedTreeMap.
class TreeRecords {
    struct Atom { uint32_t id{}; std::span<const uint8_t> data; };
    std::span<const uint8_t> bytes_;
    uint32_t width_,height_;
    const FreeAreaProjection& mapping_;
    uint32_t block_,enabled_,x_,y_,mode_,zero_,values_,bits_;

    static constexpr bool fieldId(uint32_t id) {
        return id==UINT32_MAX || (id>=0x8000 && id<0xffff);
    }
    bool next(Atom& atom) {
        uint32_t size;
        if (!sd::ConsumeWord(bytes_,size) || !sd::ConsumeWord(bytes_,atom.id) ||
            atom.id>=0xffff || (atom.id<0x8000 && size)) return false;
        const auto padded=(size_t(size)+7)&~size_t{7};
        if (padded>bytes_.size()) return false;
        atom.data=bytes_.first(size);
        bytes_=bytes_.subspan(padded);
        return true;
    }
    bool tag(uint32_t id) {
        Atom atom;
        return id<0x8000 && next(atom) && atom.id==id;
    }
    template<class T> bool scalar(uint32_t id,T value) {
        Atom atom;
        return id>=0x8000 && next(atom) && atom.id==id && atom.data.size()==sizeof(T) &&
               read<T>(atom.data.data(),0)==value;
    }
    bool dimensions() { return scalar(x_,width_) && scalar(y_,height_); }
    bool legacy() {
        Atom bits;
        return bits_>=0x8000 && dimensions() && next(bits) && bits.id==bits_ &&
               bits.data.size()==((width_+31)/32)*height_*4 && tag(0);
    }
    bool coordinate(Atom& atom,uint32_t id,unsigned extent,unsigned& value) {
        value=0;
        if (atom.id!=id) return true;
        if (atom.data.size()!=2) return false;
        value=read<uint16_t>(atom.data.data(),0);
        return value<extent && !(value%16) && next(atom);
    }
    bool sparse() {
        if (!block_ || !fieldId(values_) || !scalar(enabled_,uint8_t{1}) || !dimensions() || !tag(block_) ||
            !scalar(mode_,uint8_t{1}) || !scalar(x_,uint16_t{16}) || !scalar(y_,uint16_t{16}) ||
            !scalar(zero_,uint8_t{0}) || !tag(0)) return false;
        // Block coordinates are tile origins. A New World row can have
        // 148 pages, so a fixed 128-page pitch aliases distinct blocks.
        const auto stride=width_/16;
        std::vector<bool> used(size_t(stride)*(height_/16));
        while (tag(block_)) {
            Atom atom;
            if (!next(atom)) return false;
            if (atom.id==mode_)
                return atom.data.size()==1 && !atom.data.front() && tag(0) && tag(0);
            unsigned x,y;
            if (!coordinate(atom,x_,width_,x) || !coordinate(atom,y_,height_,y) ||
                atom.id!=values_ || atom.data.size()!=256 || !tag(0)) return false;
            auto index=(y/16)*stride+x/16;
            if (used[index]) return false;
            used[index]=true;
            for (auto cell:atom.data) if (mapping_.read[cell]>255) return false;
        }
        return false;
    }
    bool skipGroup() {
        size_t depth=1;
        Atom atom;
        while (next(atom)) {
            if (!atom.id) {
                if (!--depth) return true;
            } else if (atom.id<0x8000) ++depth;
        }
        return false;
    }
    TreeRecords(std::span<const uint8_t> bytes,unsigned width,unsigned height,
                const FreeAreaProjection& mapping,native::Lookup lookup,void* groups,void* fields)
        : bytes_(bytes),width_(width),height_(height),mapping_(mapping),
          block_(native::dictionary(lookup,groups,"block")),enabled_(native::dictionary(lookup,fields,"SparseEnabled")),
          x_(native::dictionary(lookup,fields,"x")),y_(native::dictionary(lookup,fields,"y")),
          mode_(native::dictionary(lookup,fields,"mode")),zero_(native::dictionary(lookup,fields,"default")),
          values_(native::dictionary(lookup,fields,"values")),bits_(native::dictionary(lookup,fields,"bits")) {}
public:
    // The native writer advances unsigned WORD coordinates by 16. The
    // terminating step must fit too. Dimensions come from the live manager.
    static bool validSize(unsigned w,unsigned h) noexcept {
        return w && h && w<=UINT16_MAX && h<=UINT16_MAX && !(w%16) && !(h%16);
    }
    struct Maps { bool sparse{},legacy{}; };
    static std::optional<Maps> inspect(void* db,const TypeCodec& codec,unsigned width,unsigned height,
                                       const FreeAreaProjection& mapping) try {
        if (!validSize(width,height) || !codec.lookup) return {};
        auto bytes=codec.groupRecords(db,"RegrowManager");
        if (bytes.empty()) return {};
        auto groups=read<void*>(db,off::FileDb::groups.offset);
        auto fields=read<void*>(db,off::FileDb::fields.offset);
        if (!groups || !fields) return {};
        auto legacy=native::dictionary(codec.lookup,groups,"CreatedTreeMap");
        auto sparse=native::dictionary(codec.lookup,groups,"CreatedTreeMapSparse");
        auto legacyField=native::dictionary(codec.lookup,fields,"CreatedTreeMap");
        auto groupId=[](uint32_t id){ return id==UINT32_MAX || (id && id<0x8000); };
        if (!groupId(legacy) || !groupId(sparse) || !fieldId(legacyField) ||
            (legacy!=UINT32_MAX && legacy==sparse)) return {};
        TreeRecords stream(bytes.subspan(8),width,height,mapping,codec.lookup,groups,fields);
        Maps found;
        Atom atom;
        while (stream.next(atom)) {
            if (!atom.id) return found.legacy || found.sparse ? std::optional{found} : std::nullopt;
            if (atom.id==legacyField) return {};
            if (atom.id==legacy) {
                if (found.legacy || !stream.legacy()) return {};
                found.legacy=true;
            } else if (atom.id==sparse) {
                if (found.sparse || !stream.sparse()) return {};
                found.sparse=true;
            } else if (atom.id<0x8000 && !stream.skipGroup()) return {};
        }
        return {};
    } catch (const std::bad_alloc&) { return {}; }
};
}
