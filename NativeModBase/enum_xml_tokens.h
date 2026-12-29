#pragma once
#include "hook_registry.h"
#include "item_allocation_fields.h"
#include "free_area_xml.h"
#include "region_xml.h"
#include <intrin.h>
#ifdef NMB_ENUM_PARTICIPANT_TRIAL
#include "participant_inline_fields.h"
#include "participant_season.h"
#endif
#ifdef NMB_ENUM_FESTIVAL_TRIAL
#include "festival_mask.h"
#endif

namespace nmb::enum_xml {
// A single trampoline per game helper, even when multiple families are
// requested. Each observer checks its own active frame and return PC.
class Tokens {
    inline static unsigned char (*text_)(void*,const char*,void*){};
    inline static void* (*split_)(const void*,void*,uintptr_t,int*){};
    inline static region::RegionTable::Conversion game_{};

#ifdef NMB_ENUM_PARTICIPANT_TRIAL
    friend unsigned char participant::profile_xml::ParticipantTextDispatch(
        void*,const char*,void*,const participant::profile_xml::InlineFrame*);
    static unsigned char text(void* reader,const char* key,void* out,void* caller) {
#else
    static unsigned char text(void* reader,const char* key,void* out) {
        auto caller=_ReturnAddress();
#endif
        auto result=text_(reader,key,out);
        if (result && out) {
            region::xml::Capture::regionText(game_,caller,out);
            item_allocation::Fields::text(reader,caller,out);
            free_area::Productivity::text(reader,caller,out);
        }
        return result;
    }
#ifdef NMB_ENUM_PARTICIPANT_TRIAL
    friend void* participant::profile_xml::ParticipantSplitDispatch(
        const void*,void*,uintptr_t,int*,void*,uintptr_t);
    static void* split(const void* input,void* out,uintptr_t unused,int* cursor,void* caller) {
#else
    static void* split(const void* input,void* out,uintptr_t unused,int* cursor) {
        auto caller=_ReturnAddress();
#endif
        auto result=split_(input,out,unused,cursor);
        if (result) {
            region::xml::Capture::token(game_,caller,result);
#ifdef NMB_ENUM_FESTIVAL_TRIAL
            festivals::MaskRead::token(game_.compare,caller,result);
#endif
            item_allocation::Fields::split(caller,result);
        }
        return result;
    }
public:
    // Only during preparation of a pinned image, before hook creation.
    template<class Check>
    static bool require(HookRegistry& registry,unsigned char* image,Check accept) {
        using namespace region::xml;
        static_assert(ubisoft.text==0x77b40 && steam.text==ubisoft.text &&
            ubisoft.compare==0x50c20 && steam.compare==ubisoft.compare &&
            limitUbisoft.split==0x506f0 && limitSteam.split==limitUbisoft.split &&
            productUbisoft.split==limitUbisoft.split && productSteam.split==limitUbisoft.split &&
            thirdPartyUbisoft.split==limitUbisoft.split && thirdPartySteam.split==limitUbisoft.split);
        if (!image || text_ || split_) return false;
        auto compare=reinterpret_cast<decltype(game_.compare)>(image+ubisoft.compare);
        if (game_.compare && game_.compare!=compare) return false;
#ifdef NMB_ENUM_PARTICIPANT_TRIAL
        auto entry=participant::profile_xml::ParticipantTextEntry;
        auto splitEntry=participant::profile_xml::ParticipantSplitEntry;
#else
        auto entry=text;
        auto splitEntry=split;
#endif
        if (!registry.require({"enum.xml.text",image+ubisoft.text,reinterpret_cast<void*>(entry),
            reinterpret_cast<void**>(&text_),0,0x121}) ||
            !registry.require({"enum.xml.split",image+limitUbisoft.split,reinterpret_cast<void*>(splitEntry),
            reinterpret_cast<void**>(&split_),0,0x10f})) return false;
        // The enclosing plan may still reject a late field hook. Do
        // not retain its image after the temporary registry is discarded.
        if (!accept()) return false;
        game_.compare=compare;
        return true;
    }
    static bool require(HookRegistry& registry,unsigned char* image) {
        return require(registry,image,[]{return true;});
    }
};
}
