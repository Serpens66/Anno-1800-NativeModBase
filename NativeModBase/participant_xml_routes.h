#pragma once
#include "enum_xml_tokens.h"
#include "enum_cache_scheduler.h"
#include "item_allocation_hook_check.h"

namespace nmb::participant::profile_xml {
namespace cache=enum_sources::scheduler;
inline thread_local unsigned suppliedFields{}; // Offline comparison with the isolated reader tests.

// The shared helpers are already checked at their entries. Also check
// the callers that supply a field base register or the live season mask.
inline bool verifyCallers(unsigned char* image,bool steam) noexcept {
    constexpr size_t count=std::size(inlineFields)+2;
    unsigned char windows[count][32]{};
    for(size_t i=0;i<count;++i){
        auto pc=i<std::size(inlineFields)?
            (steam?inlineFields[i].steam:inlineFields[i].ubisoft):
            (steam?0x23880f0u:0x2384740u)+(i==count-2?0x57fu:0x6c9u);
        if(!item_allocation::HookCheck::read(image+pc-16,windows[i],32))return false;
    }
    static constexpr unsigned char expected[2][32]{
        {0x58,0xb7,0x5f,0x24,0xc9,0x1c,0xf4,0x1d,0x49,0xbf,0x9a,0xea,0xb5,0x06,0x0d,0x5d,0x04,0x65,0x46,0xcb,0x32,0x03,0xef,0x1f,0x33,0xee,0xdd,0x0f,0x92,0x84,0xd7,0x7f},
        {0x96,0x1d,0x23,0xc2,0x27,0xf0,0x9d,0x2c,0xab,0xea,0x0d,0xab,0x7d,0xea,0x5d,0x63,0x37,0xff,0x77,0x9b,0xf5,0xd6,0xfd,0x13,0xa4,0xa8,0x14,0x94,0x66,0xf8,0xd9,0xe2}
    };
    unsigned char digest[32];
    return BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,windows[0],sizeof windows,digest,sizeof digest)>=0 &&
        !std::memcmp(digest,expected[steam],sizeof digest);
}

extern "C" unsigned char ParticipantTextDispatch(void* reader,const char* key,void* out,const InlineFrame* frame){
    auto result=enum_xml::Tokens::text(reader,key,out,reinterpret_cast<void*>(frame->caller));
    if(result && cache::binding.load(std::memory_order_acquire) &&
       supplyInline(reinterpret_cast<uintptr_t>(cache::base),cache::steam,static_cast<unsigned char*>(reader),key,out,*frame))
        ++suppliedFields;
    return result;
}
extern "C" void* ParticipantSplitDispatch(const void* input,void* out,uintptr_t arg,int* cursor,void* mask,uintptr_t pc){
    auto result=enum_xml::Tokens::split(input,out,arg,cursor,reinterpret_cast<void*>(pc));
    if(result && cache::binding.load(std::memory_order_acquire))
        supplySeason(reinterpret_cast<uintptr_t>(cache::base),cache::steam,pc,mask,result);
    return result;
}
}
