#pragma once
#include "fixed_enum_slots.h"
#include <atomic>
#include <cstdint>
#include <cstring>
#include <windows.h>

namespace nmb::festivals {
inline constexpr auto candidates=fixed_slots::festivals;
static_assert(candidates.firstOrdinal==25 && fixed_slots::firstFestivalId==58);
// Serialized host setup decides before creating any hook. The historical
// offline harness exercises all consumers without a fixed SDK module.
#ifdef NMB_FIXED_TABLES
inline bool staged{};
// MASM reads this byte directly on x64. Unlike the preflight decision it
// remains zero if hook activation stops before the fixed catalog is live.
extern "C" { inline std::atomic<uint8_t> FestivalPublished{}; }
static_assert(sizeof(FestivalPublished)==1 && FestivalPublished.is_always_lock_free);
#else
inline constexpr bool staged=true;
extern "C" { inline std::atomic<uint8_t> FestivalPublished{1}; }
#endif
static_assert(candidates.firstOrdinal+candidates.count==32);

// Observe the two split returns only while the original AllowedFestivals
// reader owns this call. It still controls defaults, clearing and stock bits.
class MaskRead final {
    using Byte=unsigned char;
    inline static thread_local MaskRead* active_{};
    MaskRead* previous_=active_;
    const Byte* reader_;
    uint32_t bits_{};

    explicit MaskRead(const Byte* reader) noexcept :reader_(reader) {active_=this;}
    ~MaskRead(){active_=previous_;}
    MaskRead(const MaskRead&)=delete;
public:
    using Compare=int(*)(const void*,const char*);
    static void token(Compare compare,const void* caller,const void* value) noexcept {
        auto frame=active_;
        if (!frame || (caller!=frame->reader_+0x8c && caller!=frame->reader_+0x1ce)) return;
        auto error=GetLastError();
        for (unsigned i=0;i<candidates.count;++i) {
            char name[16]{};
            if (candidates.name(i,name) && !compare(value,name)) {
                frame->bits_|=uint32_t{1}<<(candidates.firstOrdinal+i);
                break;
            }
        }
        SetLastError(error);
    }

    // The test image already passed the full profile hash check. Verify the
    // two return sites independently before invoking the field reader.
    static bool matches(const Byte* reader,bool steam) noexcept {
        constexpr Byte first[][5]{{0xe8,0x04,0x7d,0xdd,0xfd},{0xe8,0x54,0x43,0xdd,0xfd}};
        constexpr Byte next[][5]{{0xe8,0xc2,0x7b,0xdd,0xfd},{0xe8,0x12,0x42,0xdd,0xfd}};
        return reader && !std::memcmp(reader+0x87,first[steam],5) &&
            !std::memcmp(reader+0x1c9,next[steam],5);
    }

    static bool decode(Byte* image,bool steam,uint32_t& mask,Byte* xml) {
        if (!image || !xml || !xml[0x91]) return false;
        auto reader=image+(steam?0x227c310:0x2278960);
        if (!matches(reader,steam)) return false;
        MaskRead scope(reader);
        reinterpret_cast<void(*)(uint32_t*,Byte*)>(reader)(&mask,xml);
        mask|=scope.bits_;
        return true;
    }
};
}