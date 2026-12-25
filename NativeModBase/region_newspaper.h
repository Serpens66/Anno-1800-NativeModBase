#pragma once
#include "layouts/offsets.h"
#include <cstdint>
#include <cstring>

namespace nmb::region::newspaper {
struct Layout {
    uint32_t query,property,afterProperty,index,manager;
};
inline constexpr Layout ubisoft{0x9afe90,0x20147e0,0x9afee0,0x2039fa0,0x62d5050};
inline constexpr Layout steam{0x9b37e0,0x2018190,0x9b3830,0x203d950,0x62da320};
using Query=unsigned char(*)(void*,int32_t);
using Property=const void*(*)(void*);
using Index=uint16_t(*)(const void*,int32_t);

// Preserve the original setup gate, asset lookup and short-circuit paths.
// The original query keeps its property in volatile R10 across Index.
// Do not intercept Index or widen the shared mask helper for other domains.
class Capture {
    inline static thread_local Capture* current_{};
    Capture* prior_;
    const void* after_;
    const unsigned char* cell_;
    const void* manager_{};
    uint32_t mask_{};
    const void* manager() const {
        const void* ptr{};
        memcpy(&ptr,cell_,sizeof ptr);
        return ptr;
    }
    Capture(const unsigned char* image,const Layout& profile)
        :prior_(current_),after_(image+profile.afterProperty),cell_(image+profile.manager) { current_=this; }
    ~Capture(){current_=prior_;}
    Capture(const Capture&)=delete;
public:
    static void observed(const void* caller,const void* property) {
        auto* frame=current_;
        if (!frame || caller!=frame->after_ || !property) return;
        frame->manager_=frame->manager();
        memcpy(&frame->mask_,static_cast<const unsigned char*>(property)+
            anno1800::game::RegionNewspaperBalancing::activeInRegion.offset,sizeof frame->mask_);
    }
    // Only the confirmed extra ordinals of this immutable registry pass
    // are eligible. No original property or index pointer escapes the call.
    static unsigned char query(const unsigned char* image,const Layout& profile,Query original,
                               void* self,int32_t guid,uint32_t eligible) {
        Capture scope(image,profile);
        const auto result=original(self,guid);
        if (result || !scope.manager_ || scope.manager()!=scope.manager_) return result;
        const uint32_t extra=scope.mask_ & eligible & 0xffffff00u;
        if (!extra) return result;
        const auto ordinal=reinterpret_cast<Index>(image+profile.index)(scope.manager_,guid);
        return ordinal<32 && (extra & (uint32_t{1}<<ordinal))!=0;
    }
};
}
