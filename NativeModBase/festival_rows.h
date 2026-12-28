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
    // The native weight helper scales the actual ordinal before its first
    // field load. Keep that offset inside a real object, including slot 31.
    struct Projection {
        Byte prefix[0x38+candidates.firstOrdinal*sizeof(Row)]{};
        std::array<Row,candidates.count> rows{};
    } view_;
    static_assert(offsetof(Projection,rows)==0xcb8);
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
        return i<view_.rows.size()?view_.rows[i].bytes:nullptr;
    }

    // Continue only after all 25 native lists missed. Like the native
    // loop, the first ordinal with a matching effect wins.
    unsigned findEffect(uint32_t guid) const noexcept {
        for (unsigned i=0;i<lists_.size();++i)
            for (auto value:lists_[i].effects)
                if (value==guid) return candidates.firstOrdinal+i;
        return UINT16_MAX;
    }

    int choose(Byte* image,bool steam,Byte* manager,const Byte* property,
               uint32_t mask,const Byte* generator) const {
        using Weight=int(*)(Byte*,const void*,uint16_t,const uint32_t*);
        using Draw=int(*)(void*,int,int);
        auto weight=reinterpret_cast<Weight>(image+(steam?0x798000:0x794690));
        auto draw=reinterpret_cast<Draw>(image+(steam?0x1fa95d0:0x1fa5c20));
        auto evaluate=[&](uint16_t ordinal) {
            const void* data=ordinal<candidates.firstOrdinal?static_cast<const void*>(property):&view_;
            return weight(manager,data,ordinal,&mask);
        };
        // Preserve the original signed comparisons and DWORD arithmetic.
        uint32_t total=0;
        for (uint16_t i=0;i<32;++i) total+=static_cast<uint32_t>(evaluate(i));
        if (static_cast<int32_t>(total)<=0) return -1;
        void* random{};
        std::memcpy(&random,generator+0x40,sizeof random);
        uint32_t remaining=static_cast<uint32_t>(draw(random,0,static_cast<int>(total-1)));
        for (uint16_t i=0;i<32;++i) {
            const auto part=evaluate(i);
            if (part && static_cast<int32_t>(remaining)<part) return i;
            remaining-=static_cast<uint32_t>(part);
        }
        return -1;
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
            auto src=parent?parent->view_.rows[i].bytes:fallback;
            assign(dst,src);
            char name[16]{};
            if (!candidates.name(i,name)) return {};
            if (present && enter(xml,name,0)) {
                decode(dst,xml,src);
                if (!Columns::leave(xml)) return {};
            }
            auto& row=out->view_.rows[i];
            row=temp.row;
            retain(row.bytes+0x28,out->lists_[i].effects);
            retain(row.bytes+0x50,out->lists_[i].wagons);
        }
        if (present && !Columns::leave(xml)) return {};
        return out;
    }
};
}