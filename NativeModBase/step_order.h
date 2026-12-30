#pragma once
#include "layouts/offsets.h"
#include "enum_sources.h"
#include "delivery.h"
#include "step_order_api.h"
#include <Windows.h>
#include <intrin.h>
#include <array>
#include <span>

// Keeps a simulation step from being closed while a session still computes.
// See Documentation/reverse-engineering/residence-path-desync-20261230.md.
namespace nmb::step_order {
using enum_sources::Byte;
using Group=anno1800::game::StepGroup;
using Session=anno1800::game::StepSession;
using Dispatch=uint32_t(*)(const char*,const void*,uint32_t) noexcept;

// The function that updates the session list, its call in the dispatcher, the
// group job and the check that closes the step.
struct Addresses { unsigned update,dispatcher,group,check; };
inline constexpr Addresses Ubisoft{0xe6230,0xe39c0,0xe61a0,0xe6bd0}, Steam{0xe71b0,0xe4940,0xe7120,0xe7b50};

inline Dispatch dispatch{};
inline void(*updateOriginal)(Byte*){};

template<class F> void each(const Byte* group,F f) {
    Byte* const* at{}; Byte* const* end{};
    memcpy(&at,group+Group::first.offset,sizeof at);
    memcpy(&end,group+Group::last.offset,sizeof end);
    for (;at!=end;++at) if (*at) f(reinterpret_cast<volatile char*>(*at+Session::finished.offset));
}
// The dispatcher calls this only for a new step and always submits the group
// afterwards. All jobs of the previous step are done, the list is final.
inline void updateHook(Byte* group) {
    updateOriginal(group);
    if (!delivery_active() || !dispatch) return;
    const auto error=GetLastError();
    NmbStepOrder payload{sizeof payload,0,0,0};
    each(group,[&](volatile char* finished) { ++payload.sessions; payload.finished+=*finished!=0; });
    if (payload.sessions && dispatch(NMB_CAP_STEP_ORDER,&payload,sizeof payload)&NMB_VOTE_DENY)
        each(group,[](volatile char* finished) { _InterlockedExchange8(finished,0); });
    SetLastError(error);
}

inline std::array<HookSpec,1> sites{};
inline const Addresses& addresses(bool steam) noexcept { return steam ? Steam : Ubisoft; }
inline void reserve(HookRegistry& reserved,Byte* exe,bool steam) { reserved.reserve(exe+addresses(steam).update); }
inline bool prepare(const char*,bool steam,Byte* exe) {
    constexpr Byte update[]{0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0x6c,0x24,0xe1};
    constexpr Byte list[]{0x49,0x8b,0x45,0x10,0x49,0x8b,0x55,0x18};
    // Submitted only if a step starts, the displayed session is marked afterwards.
    constexpr Byte submit[]{0x45,0x84,0xed,0x74,0x66};
    constexpr Byte displayed[]{0x4c,0x8b,0x47,0x20,0x49,0x8b,0x48,0x30,0x48,0x85,0xc9,0x74,0x2c,0x8b,0xc6,0x86,0x41,0x08};
    constexpr Byte groupList[]{0x48,0x8b,0x77,0x18,0x48,0x8b,0x5f,0x10};
    constexpr Byte groupMark[]{0xc6,0x44,0x24,0x20,0,0x41,0x86,0x40,0x08};
    constexpr Byte checkList[]{0x4c,0x8b,0x41,0x10,0x48,0x8b,0xf9,0x4c,0x8b,0x49,0x18};
    constexpr Byte checkMark[]{0x0f,0xb6,0x42,0x08,0x84,0xc0,0x0f,0x84};
    const auto& at=addresses(steam);
    sites={};
    if (!exe || !matches_bytes(exe+at.update,update) || !matches_bytes(exe+at.update+0x2c8,list)
        || !enum_sources::direct(exe,at.dispatcher+0x96b,at.update)
        || !matches_bytes(exe+at.dispatcher+0xaa4,submit) || !matches_bytes(exe+at.dispatcher+0xad6,displayed)
        || !matches_bytes(exe+at.group+0x17,groupList) || !matches_bytes(exe+at.group+0x34,groupMark)
        || !matches_bytes(exe+at.check+6,checkList) || !matches_bytes(exe+at.check+0x1e,checkMark)) return false;
    sites={{{"simulation.step-order",exe+at.update,reinterpret_cast<void*>(&updateHook),reinterpret_cast<void**>(&updateOriginal)}}};
    return true;
}
inline std::span<const HookSpec> hooks(const char*) noexcept {
    return sites[0].target ? std::span<const HookSpec>(sites) : std::span<const HookSpec>{};
}
} // namespace nmb::step_order
