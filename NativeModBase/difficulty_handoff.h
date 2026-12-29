#pragma once
#include "enum_archive.h"
#include "slot_ore_mode.h"
#include <utility>

// No game or archive writes.
namespace nmb::enum_archive::handoff {
namespace m=nmb::slot_ore::mode;
using Snapshot=bool(*)(void* pending,uint64_t revision,uint64_t receipt,DifficultyValues&) noexcept;
using Copy=void(*)(void*,void**,void*);
using Target=void(*)(void*,void*);
struct Profile {
    unsigned manager,difficulty,copy,serializer,caller;
    uint64_t copyHash,serializerHash;
};
inline constexpr Profile ubi{0x50bace0,0x52d7d50,0x352520,0x21d4630,0x353534,
    0xb19b0f89c4e3099cULL,0x24e35eeaf2767837ULL};
inline constexpr Profile steamProfile{0x50be370,0x52db2f0,0x355810,0x21d7fe0,0x356824,
    0xd5d88eb69a43220cULL,0x66a5a4d8e99ede49ULL};
inline Profile profile{};
inline uintptr_t imageBase{};
inline Snapshot snapshot{};
inline Copy copy{};
inline Target target{};
inline std::array<HookSpec,2> plan{};
struct LastError {
    DWORD value=GetLastError();
    void restore() const noexcept { SetLastError(value); }
    ~LastError(){ restore(); }
};
struct Capture {
    m::Epoch epoch{};
    uintptr_t applied{};
    uint64_t receipt{};
    DifficultyValues choices{};
};
// Guard this single slot with mode::mutex. Do not retain ticket, DB or pending object pointers.
inline Capture saved{};
inline uint64_t attempted{};
inline bool same(const m::Epoch& a,const m::Epoch& b) noexcept {
    return a.id && a.id==b.id && a.path==m::Path::Fresh && b.path==a.path &&
           !a.stamp.multiplayer && a.stamp==b.stamp;
}
inline bool points(uintptr_t object,size_t offset,uintptr_t expected) noexcept {
    uintptr_t found{};
    return expected && m::scalar(object,offset,found) && found==expected;
}
inline bool ownerMatches(uintptr_t owner,uintptr_t applied) noexcept {
    return points(owner,0,imageBase+profile.manager) && points(owner,0x38,applied) &&
           points(applied,0,imageBase+profile.difficulty);
}
// Called once for Fresh immediately before the host stages its unpublished candidate.
// Reject an old selected epoch restored by a failed subsequent Accept.
inline bool take(const m::Epoch& epoch,uint64_t receipt,DifficultyValues& out) noexcept {
    LastError error;
    if (!same(epoch,m::singlePlayer()) || !receipt) return false;
    m::Lock lock;
    if (!same(epoch,saved.epoch) || !same(epoch,m::selected) || m::last!=epoch.id ||
        m::ambiguous || m::awaiting || m::promotingNow || !delivery_active()) return false;
    auto captured=std::exchange(saved,Capture{});
    if (captured.receipt!=receipt || !src::selectionActive(receipt) ||
        epoch.stamp.setup<=8 || epoch.stamp!=m::observe(true) ||
        !ownerMatches(epoch.stamp.setup-8,captured.applied)) return false;
    out=captured.choices;
    return true;
}
struct Frame {
    uintptr_t db,from,to;
    enum Phase { Initial, Source, Destination, Invalid } phase=Initial;
};
inline thread_local Frame* top{};
struct Scope {
    Frame* previous;
    explicit Scope(Frame* frame):previous(std::exchange(top,frame)) {}
    ~Scope(){ top=previous; }
};
inline void onTarget(void* object,void* db,uintptr_t pc) {
    auto* active=top;
    target(object,db);
    if (!active || active!=top) return;
    LastError error;
    uint8_t reading{};
    const auto at=reinterpret_cast<uintptr_t>(object);
    if (reinterpret_cast<uintptr_t>(db)==active->db && m::scalar(active->db,0x40,reading)) {
        if (pc==imageBase+profile.copy+0x60 && active->phase==Frame::Initial &&
            at==active->from && reading==0) { active->phase=Frame::Source; return; }
        if (pc==imageBase+profile.copy+0x9d && active->phase==Frame::Source &&
            at==active->to && reading==1) { active->phase=Frame::Destination; return; }
    }
    active->phase=Frame::Invalid;
}
inline void onCopy(void* owner,void** out,void* input,uintptr_t pc) {
    auto* ticket=m::promoting;
    if (top) top->phase=Frame::Invalid;
    if (pc!=imageBase+profile.caller || !ticket || !snapshot || !delivery_active()) {
        Scope mask(nullptr);
        return copy(owner,out,input);
    }
    LastError err;
    auto epoch=ticket->candidate;
    auto addr=reinterpret_cast<uintptr_t>(owner);
    Frame frame{0,reinterpret_cast<uintptr_t>(input),0};
    Capture result{};
    result.epoch=epoch;
    result.receipt=src::pass.receipt.load();
    auto valid=[&]() noexcept {
        return addr && epoch.stamp.setup>8 && addr==epoch.stamp.setup-8 &&
            reinterpret_cast<uintptr_t>(out)==addr+0x38 && frame.from && frame.to && frame.from!=frame.to &&
            frame.db && imageBase==reinterpret_cast<uintptr_t>(m::image) &&
            ticket==m::promoting && ticket->sawZero && ticket->path==m::Path::Fresh &&
            same(epoch,ticket->candidate) && epoch.stamp==m::observe(false) &&
            src::selectionActive(result.receipt) && ownerMatches(addr,frame.to) &&
            points(addr,0x58,frame.from) && points(frame.from,0,imageBase+profile.difficulty) &&
            points(addr,0x1f8,frame.db);
    };
    bool unique=false;
    {
        m::Lock lock;
        if (m::last==epoch.id && m::promotingNow && !m::ambiguous) {
            saved={};
            unique=attempted<epoch.id;
            attempted=epoch.id;
        }
    }
    if (!unique || top || !m::scalar(addr,0x38,frame.to) || !m::scalar(addr,0x1f8,frame.db) || !valid()) {
        Scope mask(nullptr);
        err.restore();
        copy(owner,out,input);
        err.value=GetLastError();
        return;
    }
    Scope scope(&frame);
    result.choices.fill(-1);
    bool ok=snapshot(input,epoch.stamp.revision,result.receipt,result.choices);
    for (auto v:result.choices) if (v<-1) ok=false;
    err.restore();
    copy(owner,out,input);
    err.value=GetLastError();
    if (!ok || frame.phase!=Frame::Destination || !valid()) return;
    result.applied=frame.to;
    m::Lock lock;
    if (!m::ambiguous && m::promotingNow && m::last==epoch.id && attempted==epoch.id)
        saved=result;
}
__declspec(noinline) inline void CopyHook(void* owner,void** out,void* pending) {
    onCopy(owner,out,pending,reinterpret_cast<uintptr_t>(_ReturnAddress()));
}
__declspec(noinline) inline void TargetHook(void* obj,void* db) {
    onTarget(obj,db,reinterpret_cast<uintptr_t>(_ReturnAddress()));
}
// Startup preflight after the normal host executable-identity gate. No hook installation here.
inline bool prepare(unsigned char* base,bool steam,Snapshot reader) noexcept {
    if (!base || base!=reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr)) ||
        !reader || delivery_active()) return false;
    auto p=steam?steamProfile:ubi;
    if (imageBase && (reinterpret_cast<uintptr_t>(base)!=imageBase || snapshot!=reader || profile.copy!=p.copy)) return false;
    auto matches=[&](unsigned rva,unsigned size,uint64_t expected) {
        unsigned char bytes[0x1364];
        if (size>sizeof bytes || !unique_types::read(base+rva,bytes,size)) return false;
        uint64_t value=14695981039346656037ULL;
        for (unsigned i=0;i<size;i++) value=(value^bytes[i])*1099511628211ULL;
        return value==expected;
    };
    if (!matches(p.copy,0xdd,p.copyHash) || !matches(p.serializer,0x1364,p.serializerHash) ||
        !points(reinterpret_cast<uintptr_t>(base),p.difficulty+0x10,
                reinterpret_cast<uintptr_t>(base+p.serializer))) return false;
    plan[0]={"enum.difficulty.transfer.copy",base+p.copy,reinterpret_cast<void*>(CopyHook),reinterpret_cast<void**>(&copy),0,0xdd};
    plan[1]={"enum.difficulty.transfer.target",base+p.serializer,reinterpret_cast<void*>(TargetHook),reinterpret_cast<void**>(&target),0,0x1364};
    profile=p;
    imageBase=reinterpret_cast<uintptr_t>(base);
    snapshot=reader;
    return true;
}
inline std::span<const HookSpec> hooks() noexcept { return imageBase?std::span<const HookSpec>{plan}:std::span<const HookSpec>{}; }
}
