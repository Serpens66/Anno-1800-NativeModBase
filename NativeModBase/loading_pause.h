#pragma once
#include "layouts/offsets.h"
#include "enum_sources.h"
#include "delivery.h"
#include "loading_pause_api.h"
#include <Windows.h>
#include <intrin.h>
#include <array>
#include <span>

// Lets the pause of the loading screen work in multiplayer.
// See Documentation/reverse-engineering/simulation-clock.md.
namespace nmb::loading_pause {
using enum_sources::Byte;
using Setup=anno1800::game::GameSetupManager;
using Dispatch=uint32_t(*)(const char*,const void*,uint32_t) noexcept;
using Send=void(*)(Byte*);

// Both senders build the same message. Only menu forbids it in multiplayer.
// screen and loader are the two calls of menu that belong to loading.
struct Addresses { unsigned request,menu,paused,screen,loader,setup; };
inline constexpr Addresses Ubisoft{0x752a30,0x752ff0,0x752f80,0x23f61eb,0xa8700b,0x62d08b0},
                           Steam{0x7562f0,0x7568b0,0x756840,0x23f9b9b,0xa8a9ab,0x62d5b88};

inline Dispatch dispatch{};
inline Send menuOriginal{}, pausedSend{};
inline Byte* image{};
inline const Addresses* used{};

inline uint32_t stage(const void* from) noexcept {
    const auto* const at=static_cast<const Byte*>(from);
    if (at==image+used->screen+5) return NMB_LOADING_PAUSE_SCREEN;
    if (at==image+used->loader+5) return NMB_LOADING_PAUSE_LOADER;
    return 0;
}
// The same byte that makes Vanilla drop the request on arrival.
inline bool multiplayer() noexcept {
    Byte* setup{};
    memcpy(&setup,image+used->setup,sizeof setup);
    return setup && setup[Setup::currentMultiplayer.offset-Setup::secondaryVtable.offset];
}
// The only decision taken on one computer alone is what it asks for. The state
// changes when the message arrives, for all computers in the same step.
__declspec(noinline) inline void menuHook(Byte* manager) {
    const auto place=stage(_ReturnAddress());
    auto send=menuOriginal;
    if (place && delivery_active() && dispatch && multiplayer()) {
        const auto error=GetLastError();
        const NmbLoadingPause payload{sizeof payload,place};
        if (dispatch(NMB_CAP_LOADING_PAUSE,&payload,sizeof payload)&NMB_VOTE_DENY) send=pausedSend;
        SetLastError(error);
    }
    send(manager);
}

inline std::array<HookSpec,1> sites{};
inline const Addresses& addresses(bool steam) noexcept { return steam ? Steam : Ubisoft; }
inline void reserve(HookRegistry& reserved,Byte* exe,bool steam) { reserved.reserve(exe+addresses(steam).menu); }
inline bool prepare(const char*,bool steam,Byte* exe) {
    constexpr Byte entry[]{0x48,0x83,0xec,0x68,0x48,0x8b,0x05};
    constexpr Byte menuArguments[]{0xc6,0x44,0x24,0x20,0,0x41,0xb1,0x01,0x41,0xb8,0x01,0,0,0};
    constexpr Byte pausedArguments[]{0xc6,0x44,0x24,0x20,1,0x41,0xb1,0x01,0x41,0xb8,0x01,0,0,0};
    // Permission given, or no multiplayer match.
    constexpr Byte permission[]{0x44,0x38,0xa5,0x20,0x02,0,0,0x75,0x16};
    constexpr Byte match[]{0x45,0x38,0x60,0x62,0x0f,0x85};
    const auto& at=addresses(steam);
    sites={};
    if (!exe) return false;
    int32_t distance{};
    memcpy(&distance,exe+at.request+0x40,sizeof distance);
    if (!matches_bytes(exe+at.menu,entry) || !matches_bytes(exe+at.menu+0x34,menuArguments)
        || !matches_bytes(exe+at.paused,entry) || !matches_bytes(exe+at.paused+0x34,pausedArguments)
        || at.request+0x44+distance!=at.setup
        || !matches_bytes(exe+at.request+0x44,permission) || !matches_bytes(exe+at.request+0x59,match)
        || !enum_sources::direct(exe,at.screen,at.menu) || !enum_sources::direct(exe,at.loader,at.menu)) return false;
    image=exe; used=&at;
    pausedSend=reinterpret_cast<Send>(exe+at.paused);
    sites={{{"simulation.loading-pause",exe+at.menu,reinterpret_cast<void*>(&menuHook),reinterpret_cast<void**>(&menuOriginal)}}};
    return true;
}
inline std::span<const HookSpec> hooks(const char*) noexcept {
    return sites[0].target ? std::span<const HookSpec>(sites) : std::span<const HookSpec>{};
}
} // namespace nmb::loading_pause
