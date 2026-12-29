#pragma once
#include "enum_archive.h"
#include "slot_ore_mode.h"
#include <utility>

// Host-only observation of the two setup snapshots around object replacement.
// Only the two live endpoints have initialized mode fields. Never follow old
// addresses after a call. No storage is retained from the vanilla buffer.
namespace nmb::enum_archive::rebind {
namespace m=nmb::slot_ore::mode;
struct State {
    uintptr_t manager{},settings{},pending{};
    uint64_t revision{},receipt{};
    bool campaign{},creative{};
    bool operator==(const State&) const = default;
};
struct Change { State before,after; };
using Notify=void(*)(Change) noexcept;
using Unary=void(*)(void*);
struct Profile {
    unsigned manager,settings,difficulty,backup,restore,write,read;
    uint64_t hashBackup,hashRestore,hashWrite,hashRead;
};
inline constexpr Profile ubi{0x50bace0,0x52e6788,0x52d7d50,0x3435d0,0x3438e0,0x342060,0x342d80,
    0xca6c51e7e15f1791ULL,0x6505414b4d1aa98fULL,0xc4cf62adbbeec3a0ULL,0x9fca73604222e2e7ULL};
inline constexpr Profile steamProfile{0x50be370,0x52ed7c0,0x52db2f0,0x3468c0,0x346bd0,0x345350,0x346070,
    0x2a1a0b22e785fc29ULL,0xb7fc859183f79607ULL,0x1905cf26f344b273ULL,0x8734ca526bfd1c9dULL};
inline Profile profile{};
inline uintptr_t imageBase{};
inline Unary backup{},restore{};
inline Notify notify{};
inline std::array<HookSpec,2> plan{};
struct Buffer {
    uintptr_t object{},control{},begin{},end{};
    bool operator==(const Buffer&) const = default;
};
struct Bridge { State before{},middle{}; Buffer buffer{}; };
inline Bridge bridge{};
inline SRWLOCK guard=SRWLOCK_INIT;
struct Lock {
    Lock(){AcquireSRWLockExclusive(&guard);}
    ~Lock(){ReleaseSRWLockExclusive(&guard);}
};
inline unsigned active{};
inline bool overlap{};
// No lock across a game call. Overlapping or nested operations poison the pair.
struct Operation {
    Bridge prior{};
    Operation() {
        Lock l;
        if (active++) overlap=true;
        prior=std::exchange(bridge,Bridge{});
    }
    ~Operation() {
        Lock l;
        if (!--active) overlap=false;
    }
};
inline bool observe(void* owner,State& s,bool endpoint) noexcept {
    uintptr_t secondary{},vt{};
    uint8_t mp{},campaign{},creative{};
    s.manager=reinterpret_cast<uintptr_t>(owner);
    s.receipt=src::pass.receipt.load();
    if (!notify || !delivery_active() || !s.receipt || !src::selectionActive(s.receipt) ||
        reinterpret_cast<uintptr_t>(m::image)!=imageBase ||
        !m::scalar(imageBase,m::sites.setup,secondary) || secondary<=8 || s.manager!=secondary-8 ||
        !m::scalar(s.manager,0,vt) || vt!=imageBase+profile.manager ||
        !m::scalar(s.manager,0x63,mp) || mp ||
        !m::scalar(s.manager,0x50,s.settings) || !m::scalar(s.settings,0,vt) || vt!=imageBase+profile.settings ||
        !m::scalar(s.manager,0x58,s.pending) || !m::scalar(s.pending,0,vt) || vt!=imageBase+profile.difficulty ||
        !m::scalar(s.manager,0x70,s.revision)) return false;
    if (!endpoint) return true;
    if (!m::scalar(s.settings,0x90,campaign) || !m::scalar(s.settings,0x93,creative) ||
        campaign>1 || creative>1 || (campaign && creative)) return false;
    s.campaign=campaign!=0; s.creative=creative!=0;
    return true;
}
inline bool buffer(uintptr_t manager,Buffer& b) noexcept {
    return m::scalar(manager,0x328,b.object) && m::scalar(manager,0x330,b.control) &&
        b.object && b.control && m::scalar(b.object,0,b.begin) && m::scalar(b.object,8,b.end) &&
        b.begin && b.end>b.begin && b.end-b.begin>=4;
}
inline bool empty(uintptr_t manager) noexcept {
    uintptr_t a{},b{};
    return m::scalar(manager,0x328,a) && !a && m::scalar(manager,0x330,b) && !b;
}
inline void BackupHook(void* owner) {
    auto error=GetLastError();
    {
        Operation op;
        Bridge next;
        const auto& a=next.before;
        const auto& b=next.middle;
        bool watch=observe(owner,next.before,true) && a.revision!=UINT64_MAX && empty(a.manager);
        SetLastError(error);
        backup(owner);
        error=GetLastError();
        if (watch && observe(owner,next.middle,false) && b.revision==a.revision &&
            b.receipt==a.receipt && b.settings!=a.settings && b.pending!=a.pending &&
            buffer(b.manager,next.buffer)) {
            Lock l;
            if (!overlap) bridge=next;
        }
    }
    SetLastError(error);
}
inline void RestoreHook(void* owner) {
    auto error=GetLastError();
    {
        Operation op;
        const auto& a=op.prior.before;
        const auto& b=op.prior.middle;
        State middle{},after{};
        Buffer observed{};
        bool watch=a.manager && observe(owner,middle,false) && middle==b &&
            buffer(b.manager,observed) && observed==op.prior.buffer;
        SetLastError(error);
        restore(owner);
        error=GetLastError();
        // Both failure exits in the pending reader skip the revision increment.
        if (watch && observe(owner,after,true) && empty(after.manager) &&
            after.settings==b.settings && after.pending==b.pending &&
            after.receipt==a.receipt && after.revision==a.revision+1 &&
            after.campaign==a.campaign && after.creative==a.creative) {
            bool publish;
            { Lock l; publish=!overlap; }
            if (publish) notify({a,after});
        }
    }
    SetLastError(error);
}
inline bool prepare(unsigned char* base,bool steam,Notify listener) noexcept {
    if (!base || base!=reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr)) ||
        !listener || delivery_active()) return false;
    auto p=steam?steamProfile:ubi;
    auto address=reinterpret_cast<uintptr_t>(base);
    if (imageBase && (address!=imageBase || listener!=notify || p.manager!=profile.manager)) return false;
    auto matches=[&](unsigned rva,unsigned size,uint64_t expected) {
        unsigned char bytes[0x894];
        if (size>sizeof bytes || !unique_types::read(base+rva,bytes,size)) return false;
        uint64_t hash=14695981039346656037ULL;
        for (unsigned i=0;i<size;++i) hash=(hash^bytes[i])*1099511628211ULL;
        return hash==expected;
    };
    uintptr_t slot{};
    if (!matches(p.backup,0x30e,p.hashBackup) || !matches(p.restore,0xe3,p.hashRestore) ||
        !matches(p.write,0x894,p.hashWrite) || !matches(p.read,0x536,p.hashRead) ||
        !m::scalar(address,p.manager+0x168,slot) || slot!=address+p.backup ||
        !m::scalar(address,p.manager+0x170,slot) || slot!=address+p.restore) return false;
    plan[0]={"c2.rebind.backup",base+p.backup,reinterpret_cast<void*>(BackupHook),reinterpret_cast<void**>(&backup),0,0x30e};
    plan[1]={"c2.rebind.restore",base+p.restore,reinterpret_cast<void*>(RestoreHook),reinterpret_cast<void**>(&restore),0,0xe3};
    imageBase=address; profile=p; notify=listener;
    return true;
}
inline std::span<const HookSpec> hooks() noexcept { return imageBase?std::span<const HookSpec>{plan}:std::span<const HookSpec>{}; }
}
