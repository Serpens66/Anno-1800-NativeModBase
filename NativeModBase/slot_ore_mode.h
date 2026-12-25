#pragma once
#include "layouts/offsets.h"
#include "delivery.h"
#include "hook_registry.h"
#include <Windows.h>
#include <intrin.h>
#include <span>

namespace nmb::slot_ore::mode {
namespace off = anno1800::game;
// Host-only. An epoch identifies an accepted ordinary SP or MP request.
// It does not publish a world, retain an object, or validate archive contents.
struct Sites {
    size_t setup, meta, promote, zero, accept, pump;
    size_t savedPromotion, freshPromotion, savedLoader, freshLoader;
    size_t savedOuter, freshOuter, savedAccept, freshAccept;
};
inline constexpr Sites Ubisoft{0x62d08b0,0x62b6f80,0x353440,0x34f250,0xa86b80,0xa8d1d0,
    0x34cc65,0x34d294,0x34cd0c,0x34d422,0xa86a50,0xa85cd0,0xa86b1c,0xa86217};
inline constexpr Sites Steam{0x62d5b88,0x62bc260,0x356730,0x352540,0xa8a520,0xa90b70,
    0x34ff55,0x350584,0x34fffc,0x350712,0xa8a3f0,0xa89670,0xa8a4bc,0xa89bb7};
inline Sites sites{};
inline unsigned char* image{};
using Unary = void(*)(void*);
using Zero = void(*)(void*, void*);
using Accept = uint8_t(*)(void*, void*, void*, void*, uintptr_t, void*);
inline Unary promote{}, pump{};
inline Zero zero{};
inline Accept accept{};

struct Stamp {
    uintptr_t setup{}, meta{};
    uint64_t revision{};
    uint8_t multiplayer{};
    bool operator==(const Stamp&) const = default;
};
enum class Path { Unknown, Saved, Fresh };
struct Epoch { uint64_t id{}; Stamp stamp{}; Path path{}; };
struct Ticket {
    Epoch candidate{};
    Path path{};
    uintptr_t frame{};
    bool sawZero{};
};
inline thread_local Ticket pending{};
inline thread_local Ticket* promoting{};
inline thread_local void* accepting{};
inline SRWLOCK mutex = SRWLOCK_INIT;
struct Lock {
    Lock() { AcquireSRWLockExclusive(&mutex); }
    ~Lock() { ReleaseSRWLockExclusive(&mutex); }
    Lock(const Lock&) = delete;
};
inline uint64_t last{};
inline Epoch selected{}, outgoing{}, successor{};
inline bool acceptingNow{}, promotingNow{}, awaiting{}, ambiguous{};

// Read only scalar mode fields. These globals can disappear during teardown.
template<class T> inline bool scalar(uintptr_t base, size_t offset, T& result) noexcept {
    if (!base || base > UINTPTR_MAX - offset) return false;
    SIZE_T size{};
    return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(base + offset),
                             &result, sizeof result, &size) && size == sizeof result;
}
inline Stamp observe(bool committed) noexcept {
    Stamp result{};
    const auto base = reinterpret_cast<uintptr_t>(image);
    uint8_t next{}, current{};
    uint64_t applied{};
    if (!scalar(base, sites.setup, result.setup) || result.setup <= off::GameSetupManager::secondaryVtable.offset ||
        !scalar(base, sites.meta, result.meta) || result.meta <= 8) return {};
    const auto owner = result.setup - off::GameSetupManager::secondaryVtable.offset;
    if (!scalar(owner, off::GameSetupManager::pendingMultiplayer.offset, next) || next > 1 || !scalar(owner, off::GameSetupManager::pendingRevision.offset, result.revision)) return {};
    // The promotion consumes +63. Only the committed byte at +62 can
    // identify the running world once the pending byte has been cleared.
    if (committed && next) return {};
    if (committed && (!scalar(owner, off::GameSetupManager::currentMultiplayer.offset, current) || current > 1 ||
        !scalar(owner, off::GameSetupManager::appliedRevision.offset, applied) || applied != result.revision)) return {};
    result.multiplayer = committed ? current : next;
    return result;
}
inline const char* label(uint64_t request) noexcept {
    Lock lock;
    if (!request) return "unclassified";
    if (request == selected.id) return selected.stamp.multiplayer ? "mp" : "sp";
    if (request == outgoing.id) return outgoing.stamp.multiplayer ? "mp" : "sp";
    return "retired";
}
inline uint64_t active() noexcept {
    if (!delivery_active()) return 0;
    const auto error = GetLastError();
    uint64_t result{};
    {
        Lock lock;
        if (selected.id && !ambiguous && !promotingNow && !awaiting &&
            selected.stamp == observe(true)) result = selected.id;
    }
    SetLastError(error);
    return result;
}
// A missing archive is expected only on a positively identified fresh start.
inline Epoch singlePlayer() noexcept {
    if (!delivery_active()) return {};
    Lock lock;
    if (!selected.id || ambiguous || promotingNow || awaiting || selected.stamp.multiplayer ||
        selected.path==Path::Unknown || selected.stamp!=observe(true)) return {};
    return selected;
}
// The previous component can still be serialized while the next setup
// is selected. This ticket authorizes export only, never gameplay or reads.
// Require the same managers and a proven owner of the same mode. Before promotion the
// applied revision must still match. After promotion check the successor.
inline bool departing(uint64_t request) noexcept {
    if (!request || !delivery_active()) return false;
    Lock lock;
    if (ambiguous || promotingNow) return false;
    if (selected.id == request && !awaiting && !acceptingNow) {
        // Preparing another archive advances +70 before the old world's
        // teardown save. Its applied revision at +48 must still be ours.
        const auto now = observe(false);
        uint64_t applied{};
        uint8_t current{};
        return now.setup && (!now.multiplayer || selected.stamp.multiplayer) && now.revision != selected.stamp.revision &&
               now.setup == selected.stamp.setup && now.meta == selected.stamp.meta &&
               scalar(now.setup - off::GameSetupManager::secondaryVtable.offset, off::GameSetupManager::currentMultiplayer.offset, current) && current == selected.stamp.multiplayer &&
               scalar(now.setup - off::GameSetupManager::secondaryVtable.offset, off::GameSetupManager::appliedRevision.offset, applied) && applied == selected.stamp.revision;
    }
    return outgoing.id == request && successor.id &&
           successor.id == last && successor.stamp == observe(true) &&
           (acceptingNow || selected.id == successor.id);
}
inline bool from(void* caller, size_t at) noexcept { return caller == image + at + 5; }

__declspec(noinline) inline void ZeroHook(void* owner, void* peers) {
    if (promoting && from(_ReturnAddress(), sites.promote + 0x64) &&
        promoting->candidate.stamp.setup == reinterpret_cast<uintptr_t>(owner) + off::GameSetupManager::secondaryVtable.offset)
        promoting->sawZero = true;
    zero(owner, peers);
}
inline void onPromotion(void* owner, void* caller, uintptr_t frame) {
    const auto error = GetLastError();
    Ticket ticket{};
    ticket.frame = frame;
    ticket.candidate.path = ticket.path = from(caller, sites.savedPromotion) ? Path::Saved :
                  from(caller, sites.freshPromotion) ? Path::Fresh : Path::Unknown;
    {
        Lock lock;
        if (acceptingNow || promotingNow || last == UINT64_MAX) ambiguous = true;
        outgoing = successor = {};
        promotingNow = true;
        if (!ambiguous) ticket.candidate.id = ++last;
    }
    pending = {};
    auto* previous = promoting;
    promoting = &ticket;
    ticket.candidate.stamp = observe(false);
    SetLastError(error);
    promote(owner);
    const auto result = GetLastError();
    promoting = previous;
    {
        Lock lock;
        promotingNow = false;
        const auto& input = ticket.candidate.stamp;
        // MP must enter with exactly 1 and commit 1 on this same manager.
        // A missing SP helper alone does not establish a network game.
        if (!ambiguous && ticket.path != Path::Unknown && owner && input.setup &&
            input.setup == reinterpret_cast<uintptr_t>(owner) + off::GameSetupManager::secondaryVtable.offset &&
            ticket.sawZero == (input.multiplayer == 0) && observe(true) == input)
            pending = ticket;
        else selected = {};
        awaiting = pending.candidate.id != 0;
    }
    SetLastError(result);
}
__declspec(noinline) inline void PromoteHook(void* owner) {
    if (!delivery_active()) return promote(owner);
    onPromotion(owner, _ReturnAddress(), reinterpret_cast<uintptr_t>(_AddressOfReturnAddress()));
}

// The closure issues both calls at the same stack depth. Its promotion
// return slot is reused for the outer loader return, above the Accept frame.
inline bool matches(const Ticket& ticket, void* caller, uintptr_t frame) noexcept {
    if (ticket.path == Path::Unknown || !ticket.candidate.id) return false;
    const bool saved = ticket.path == Path::Saved;
    const auto delta = saved ? 0x100u : 0x530u;
    void* outer{};
    return from(caller, saved ? sites.savedAccept : sites.freshAccept) &&
           ticket.frame > frame && ticket.frame - frame == delta && scalar(frame, delta, outer) &&
           from(outer, saved ? sites.savedLoader : sites.freshLoader);
}
inline void onPump(void* loader, void* caller) noexcept {
    // The blocking variant pumps state 1 while the Accept frame is live.
    if (!loader || accepting != loader || !from(caller, sites.accept + 0x2f9)) return;
    Lock lock;
    uint32_t state{};
    if (acceptingNow && !ambiguous && pending.candidate.id == last &&
        scalar(reinterpret_cast<uintptr_t>(loader), off::MetaGameLoader::state.offset, state) && state == 1 &&
        observe(true) == pending.candidate.stamp) selected = pending.candidate;
}
__declspec(noinline) inline void PumpHook(void* loader) {
    const auto error = GetLastError();
    if (delivery_active()) onPump(loader, _ReturnAddress());
    SetLastError(error);
    pump(loader);
}
inline uint8_t onAccept(void* loader, void* path, void* pair, void* payload, uintptr_t extra,
                        void* completion, void* caller, uintptr_t frame) {
    const auto error = GetLastError();
    Epoch previous{};
    {
        Lock lock;
        if (acceptingNow || promotingNow) ambiguous = true;
        acceptingNow = true;
        awaiting = false;
        previous = selected;
        selected = {};
        if (ambiguous || !matches(pending, caller, frame) || pending.candidate.id != last ||
            pending.candidate.stamp != observe(true)) pending = {};
        if (previous.id && pending.candidate.id &&
            previous.stamp.multiplayer == pending.candidate.stamp.multiplayer &&
            previous.stamp.setup == pending.candidate.stamp.setup &&
            previous.stamp.meta == pending.candidate.stamp.meta) {
            outgoing = previous;
            successor = pending.candidate;
        }
    }
    accepting = loader;
    SetLastError(error);
    const auto accepted = accept(loader,path,pair,payload,extra,completion);
    const auto result = GetLastError();
    accepting = nullptr;
    {
        Lock lock;
        const auto now = observe(true);
        if (!ambiguous && accepted == 1 && pending.candidate.id == last &&
            pending.candidate.stamp == now) selected = pending.candidate;
        else if (!ambiguous && !accepted && previous.id &&
                 previous.stamp.multiplayer == now.multiplayer &&
                 previous.stamp.setup == now.setup && previous.stamp.meta == now.meta)
            selected = {previous.id,now,previous.path};
        else selected = {};
        if (!selected.id || selected.id != successor.id) outgoing = successor = {};
        acceptingNow = false;
        pending = {};
    }
    SetLastError(result);
    return accepted;
}
__declspec(noinline) inline uint8_t AcceptHook(void* loader, void* path, void* pair, void* payload,
                                              uintptr_t extra, void* completion) {
    if (!delivery_active()) return accept(loader,path,pair,payload,extra,completion);
    return onAccept(loader,path,pair,payload,extra,completion,_ReturnAddress(),
                    reinterpret_cast<uintptr_t>(_AddressOfReturnAddress()));
}

inline bool Prepare(std::span<unsigned char> bytes, bool steam, HookRegistry& hooks) {
    const auto p = steam ? Steam : Ubisoft;
    auto* b = bytes.data();
    if (bytes.size() < p.setup + 8) return false;
    const auto guard = [&](size_t at, const auto& expected) {
        return !std::memcmp(b + at, expected, sizeof(expected)-1);
    };
    const auto call = [&](size_t at, size_t to) {
        int32_t rel;
        std::memcpy(&rel,b+at+1,4);
        return b[at] == 0xe8 && static_cast<int64_t>(at+5)+rel == static_cast<int64_t>(to);
    };
    if (!guard(p.promote,"\x48\x89\x5c\x24\x08\x55\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57") ||
        !guard(p.zero,"\x48\x89\x5c\x24\x10\x48\x89\x6c\x24\x18\x48\x89\x74\x24\x20\x57") ||
        !guard(p.accept,"\x48\x89\x5c\x24\x08\x4c\x89\x4c\x24\x20\x4c\x89\x44\x24\x18\x55") ||
        !guard(p.pump,"\x48\x89\x5c\x24\x18\x55\x56\x57\x41\x56\x41\x57\x48\x83\xec\x50") ||
        !guard(p.promote+0x47,"\x44\x38\x61\x63\x0f\x85\x83\x00\x00\x00") ||
        !guard(p.promote+0xd4,"\x4c\x8b\x47\x50\x48\x8d\x57\x30\x48\x8b\xcf") ||
        !guard(p.promote+0xfc,"\x0f\xb6\x47\x63\x88\x47\x62") ||
        !guard(p.promote+0x189,"\x48\x8b\x47\x70\x48\x89\x47\x48") ||
        !guard(p.promote+0x383,"\xc6\x47\x63\x00") ||
        !guard(p.accept+0x2d9,"\x41\xc7\x46\x0c\x01\x00\x00\x00") ||
        !guard(p.accept+0x377,"\xb0\x01\xeb\x7d") || !guard(p.accept+0x3f6,"\x32\xc0") ||
        !guard(p.savedOuter+15,"\x56\x57\x41\x56\x48\x81\xec\xe0\x00\x00\x00") ||
        !guard(p.freshOuter+15,"\x55\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8d\xac\x24\x10\xfc\xff\xff\x48\x81\xec\xf0\x04\x00\x00") ||
        !call(p.savedPromotion,p.promote) || !call(p.freshPromotion,p.promote) ||
        !call(p.promote+0x64,p.zero) || !call(p.accept+0x2f9,p.pump) ||
        !call(p.savedLoader,p.savedOuter) || !call(p.freshLoader,p.freshOuter) ||
        !call(p.savedAccept,p.accept) || !call(p.freshAccept,p.accept)) return false;
    const auto add = [&](const char* id,size_t at,auto detour,auto& original) {
        return hooks.require({id,b+at,reinterpret_cast<void*>(detour),reinterpret_cast<void**>(&original)});
    };
    if (!add("slot.promote",p.promote,PromoteHook,promote) ||
        !add("slot.zero",p.zero,ZeroHook,zero) ||
        !add("slot.accept",p.accept,AcceptHook,accept) ||
        !add("slot.pump",p.pump,PumpHook,pump)) return false;
    sites = p;
    image = b;
    return true;
}
} // namespace nmb::slot_ore::mode
