#pragma once
#include "region_reward_property_hooks.h"

namespace nmb::participant {
// The outer XML method copies defaults even without ThirdPartyMusic.
// A standalone parentless reset leaves +98h unchanged.
struct MusicPropertyHooks {
    using Byte=unsigned char;
    using Pass=region::RewardPass;
    using Ticket=Pass::Ticket;
    struct Site {
        const char* name;
        unsigned rva[2],length;
        const char* hash[2];
    };
    static constexpr Site sites[]{
        {"Participant.MusicRead",{0x22d6f60,0x22da910},0x12cc,
         {"c0ac2eb99ab7b1c4885a26327e97e01d49581ead53344f141ee024d0a4006515","1ff23463c8b8cb9c4c881b0e29c554b44539ce3c3bc4499c1b8b4162e101c9e7"}},
        {"Participant.MusicReset",{0x22d6be0,0x22da590},0x379,
         {"e0cc4bc3bb2fb6d38f261b3e53e1f8e5aae431ce768aa378a9fbb04c9d24542a","b8f9509deb933c896e066c48181b94d4b2838085c7c70651e66d36a84d7b5a48"}},
        {"Participant.MusicAssign",{0x22d8300,0x22dbcb0},0x20c,
         {"8126fb8289f0875a8c85050344f4176134c24ab49ced6bfc73936690640baa1a","8126fb8289f0875a8c85050344f4176134c24ab49ced6bfc73936690640baa1a"}},
        {"Participant.MusicDestroy",{0x22d6b00,0x22da4b0},0xd8,
         {"426a69b23481d6d3e3462a2938563abc734ea079345c22206cc02543cb6073aa","14aafdb20d3f56f03d99fbb85973b1132b566d1b0455a52c6d81af0b3542de05"}}
    };
    inline static Byte* image{};
    inline static bool steam{};
    inline static bool (*readOriginal)(Byte*,Byte*){};
    inline static void (*resetOriginal)(Byte*){};
    inline static void (*assignOriginal)(Byte*,Byte*){};
    inline static void (*destroyOriginal)(Byte*){};
    static Byte* resolve(Byte* property){
        return reinterpret_cast<Byte*(*)(Byte*)>(image+(steam?0x22dbbe0:0x22d8230))(property);
    }
    static Ticket writer(Pass* pass,Byte* property){
        if(!pass)return {};
        auto ticket=Pass::Dispatch::producer(*pass);
        auto current=pass->capture();
        if(ticket && ticket==current && Pass::Load::regions(pass)==&ticket->regions())return ticket;
        if(current)current->music.erase(property);
        return {};
    }
    static bool read(Byte* property,Byte* xml){
        Pass::NativeError error;
        auto pass=region::property_hooks::current();
        auto ticket=writer(pass,property);
        auto original=[&](Byte* p,Byte* input){
            SetLastError(error.value);
            bool result=readOriginal(p,input);
            error.value=GetLastError();
            return result;
        };
        if(!ticket)return original(property,xml);
        MusicRows defaults;
        uint64_t revision{};
        auto seed=pass->musicDefaults(ticket,defaults,&revision)?&defaults:nullptr;
        std::unique_lock<std::mutex> hold;
        return ticket->music.readConfig(image,property,xml,seed,resolve,original,
            [&]{return pass->currentMusic(ticket,revision,hold);}).native;
    }
    __declspec(noinline) static void reset(Byte* property){
        // The enclosing read already owns the pending revision.
        if(_ReturnAddress()==image+sites[0].rva[steam]+0x34)return resetOriginal(property);
        Pass::NativeError error;
        auto ticket=writer(region::property_hooks::current(),property);
        auto parent=ticket?resolve(property):nullptr;
        auto original=[&]{
            SetLastError(error.value);
            resetOriginal(property);
            error.value=GetLastError();
        };
        if(parent)ticket->music.copy(property,parent,original);
        else original();
    }
    static void assign(Byte* property,Byte* source){
        Pass::NativeError error;
        auto ticket=writer(region::property_hooks::current(),property);
        auto original=[&]{
            SetLastError(error.value);
            assignOriginal(property,source);
            error.value=GetLastError();
        };
        if(ticket && source)ticket->music.copy(property,source,original);
        else original();
    }
    static void destroy(Byte* property){
        {
            Pass::NativeError error;
            if(auto pass=region::property_hooks::current())
                if(auto ticket=pass->capture())ticket->music.erase(property);
        }
        destroyOriginal(property);
    }
    static HookSpec spec(size_t index,Byte* base,bool isSteam){
        auto& site=sites[index];
        void* adapters[]{reinterpret_cast<void*>(read),reinterpret_cast<void*>(reset),
                         reinterpret_cast<void*>(assign),reinterpret_cast<void*>(destroy)};
        void** originals[]{reinterpret_cast<void**>(&readOriginal),reinterpret_cast<void**>(&resetOriginal),
                           reinterpret_cast<void**>(&assignOriginal),reinterpret_cast<void**>(&destroyOriginal)};
        return {site.name,base+site.rva[isSteam],adapters[index],originals[index],5,site.length};
    }
};

inline MusicRows publishedMusic(const unsigned char* property) noexcept {
    region::RewardPass::NativeError error;
    namespace hooks=region::property_hooks;
    auto pass=hooks::current();
    auto ticket=pass && hooks::pinGameplay?hooks::pinGameplay(pass):region::RewardPass::Ticket{};
    MusicRows rows;
    return ticket && ticket->music.snapshot(property,rows) && hooks::pinGameplay(pass)==ticket
         ? rows:MusicRows{};
}
extern "C" unsigned MusicChoice(const unsigned char* property,uint16_t id) noexcept {
    return publishedMusic(property).choice(id);
}
extern "C" unsigned MusicBits(const unsigned char* property) noexcept {
    return publishedMusic(property).candidateBits();
}
}
