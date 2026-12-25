#pragma once
#include "layouts/offsets.h"
#include "enum_sources.h"
#include "delivery.h"
#include "mod_pass_api.h"
#include <Windows.h>
#include <array>
#include <span>
#include <string>
#include <string_view>

// Keeps Vanilla's one-time start of the first modloader pass from being
// skipped. See Documentation/reverse-engineering/modloader-startup.md.
namespace nmb::mod_pass {
using enum_sources::Byte;
using Manager=anno1800::game::ModManager;
using Job=anno1800::game::ModManagerJob;
using Dispatch=uint32_t(*)(const char*,const void*,uint32_t) noexcept;
using Log=void(*)(std::string_view);

inline constexpr uint32_t Connected=4;
struct Addresses { unsigned update,queue; };
inline constexpr Addresses Ubisoft{0x3c10c0,0x3c15c0}, Steam{0x3c43b0,0x3c48b0};

inline Dispatch dispatch{};
inline Log report{};
inline void(*queueOriginal)(Byte*){};
// The state the previous update saw. The update has already overwritten its own
// copy when it calls the queue. Main thread only.
inline uint32_t lastState{};

template<class T> T load(const Byte* object,size_t offset) noexcept {
    T value{};
    memcpy(&value,object+offset,sizeof value);
    return value;
}
// The queue is a std::deque with two entries per block.
inline const Byte* firstJob(const Byte* manager) noexcept {
    const auto blocks=load<Byte**>(manager,Manager::jobBlocks.offset);
    const auto size=load<uint64_t>(manager,Manager::jobBlockCount.offset), first=load<uint64_t>(manager,Manager::jobFirst.offset);
    const auto* block=blocks && size ? blocks[first/2&(size-1)] : nullptr;
    return block ? load<const Byte*>(block,(first&1)*sizeof(void*)) : nullptr;
}
// True if this update must start the pass before it handles any answer.
inline bool hold(const Byte* manager) noexcept {
    const auto state=load<uint32_t>(manager,Manager::state.offset);
    const bool entered=state==Connected && lastState!=Connected;
    lastState=state;
    if (!entered || !delivery_active() || !dispatch) return false;
    const auto requests=load<uint64_t>(manager,Manager::jobCount.offset);
    // Nothing to protect once the pass ran, or with the loader switched off.
    if (!requests || load<uint8_t>(manager,Manager::firstPassDone.offset)
        || load<uint32_t>(manager,Manager::loaderSwitch.offset)!=1) return false;
    const auto* job=firstJob(manager);
    const NmbFirstModPass payload{sizeof payload,uint32_t(requests),job && load<uint8_t>(job,Job::done.offset),0};
    if (!(dispatch(NMB_CAP_FIRST_MOD_PASS,&payload,sizeof payload)&NMB_VOTE_DENY)) return false;
    if (report) report(payload.answered
        ? "first mod pass: early mod.io answer held for one update, the pass would have been skipped\r\n"
        : "first mod pass: mod.io requests held for one update\r\n");
    return true;
}
inline void queueHook(Byte* manager) {
    const auto error=GetLastError();
    const bool held=hold(manager);
    SetLastError(error);
    if (!held) queueOriginal(manager);
}

inline std::array<HookSpec,1> sites{};
inline const Addresses& addresses(bool steam) noexcept { return steam ? Steam : Ubisoft; }
inline void reserve(HookRegistry& reserved,Byte* exe,bool steam) { reserved.reserve(exe+addresses(steam).queue); }
inline bool prepare(const char*,bool steam,Byte* exe) {
    // Reads the state, replaces the remembered one, then calls the queue.
    constexpr Byte update[]{0x8b,0x59,0x30,0x44,0x8b,0x79,0x34,0x89,0x59,0x34};
    constexpr Byte queue[]{0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x6c,0x24,0x20,0x56,0x57,0x41,0x56,0x48,0x83,0xec,0x30,
        0x48,0x8b,0xf1,0x48,0x83,0xb9,0xa0,0x01,0,0,0,0x0f,0x84};
    const auto& at=addresses(steam);
    sites={};
    if (!exe || !matches_bytes(exe+at.update+0x2c,update) || !enum_sources::direct(exe,at.update+0x36,at.queue)
        || !matches_bytes(exe+at.queue,queue)) return false;
    sites={{{"mods.first-pass",exe+at.queue,reinterpret_cast<void*>(&queueHook),reinterpret_cast<void**>(&queueOriginal)}}};
    return true;
}
inline std::span<const HookSpec> hooks(const char*) noexcept {
    return sites[0].target ? std::span<const HookSpec>(sites) : std::span<const HookSpec>{};
}
} // namespace nmb::mod_pass
