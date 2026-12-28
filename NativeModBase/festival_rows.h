#pragma once
#include "festival_mask.h"
#include "region_pool_xml.h"
#include <array>
#include <memory>
#include <vector>

namespace nmb::festivals {
// During decode the game owns the temporary vectors. Only immutable copies
// may survive the XML pass or be shared with a cloned property.
class Rows final {
    using Byte=unsigned char;
    struct alignas(8) Row { Byte bytes[0x80]{}; };
    static_assert(sizeof(Row)==0x80);
    struct Temporary {
        Row row;
        void (*destroy)(Byte*);
        ~Temporary(){destroy(row.bytes);}
    };
    struct Lists {
        std::vector<uint32_t> effects;
        std::vector<uint16_t> wagons;
    };
    std::array<Row,candidates.count> rows_{};
    std::array<Lists,candidates.count> lists_{};
    template<class T>
    static void retain(Byte* header,std::vector<T>& values) {
        const T* span[3]{};
        std::memcpy(span,header,sizeof span);
        if (span[0]!=span[1]) values.assign(span[0],span[1]);
        span[0]=values.empty()?nullptr:values.data();
        span[1]=span[2]=values.empty()?nullptr:values.data()+values.size();
        std::memcpy(header,span,sizeof span);
    }
public:
    Rows()=default;
    Rows(const Rows&)=delete;
    Rows& operator=(const Rows&)=delete;
    const Byte* get(unsigned ordinal) const noexcept {
        const unsigned i=ordinal-candidates.firstOrdinal;
        return i<rows_.size()?rows_[i].bytes:nullptr;
    }

    // Only after the original reset initialized the shared default.
    static std::shared_ptr<const Rows> read(Byte* image,bool steam,Byte* xml,
                                           const std::shared_ptr<const Rows>& parent) {
        using Columns=region::replacements::XmlColumns;
        auto code=image+(steam?0x39b0:0);
        auto enter=reinterpret_cast<decltype(Columns::enter)>(image+0x8c250);
        auto init=reinterpret_cast<Byte*(*)(Byte*)>(code+0x22777e0);
        auto destroy=reinterpret_cast<void(*)(Byte*)>(code+0x2277840);
        auto assign=reinterpret_cast<Byte*(*)(Byte*,const Byte*)>(code+0x22785d0);
        auto decode=reinterpret_cast<void(*)(Byte*,Byte*,const Byte*)>(code+0x2277890);
        const bool present=xml && enter(xml,"FestivalTypes",0);
        if (!present && parent) return parent;
        auto fallback=parent?nullptr:reinterpret_cast<const Byte*(*)()>(code+0x2278890)();
        auto out=std::make_shared<Rows>();
        for (unsigned i=0;i<candidates.count;++i) {
            Temporary temp{{},destroy};
            auto dst=init(temp.row.bytes);
            auto src=parent?parent->rows_[i].bytes:fallback;
            assign(dst,src);
            char name[16]{};
            if (!candidates.name(i,name)) return {};
            if (present && enter(xml,name,0)) {
                decode(dst,xml,src);
                if (!Columns::leave(xml)) return {};
            }
            auto& row=out->rows_[i];
            row=temp.row;
            retain(row.bytes+0x28,out->lists_[i].effects);
            retain(row.bytes+0x50,out->lists_[i].wagons);
        }
        if (present && !Columns::leave(xml)) return {};
        return out;
    }
};
}