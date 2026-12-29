#pragma once
#include "fixed_enum_slots.h"
#include "layouts/offsets.h"
#include <Windows.h>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace nmb::battle::owner {
using Byte=unsigned char;
using Layer=std::uint16_t;
using Feature=anno1800::game::MilitaryFeature;
inline constexpr auto firstA=fixed_slots::attacks.firstOrdinal;
inline constexpr auto firstT=fixed_slots::attackables.firstOrdinal;
inline constexpr auto countA=firstA+fixed_slots::attacks.count;
inline constexpr auto countT=firstT+fixed_slots::attackables.count;
inline constexpr std::size_t prefixBytes=Feature::previewTimeOffset.offset+sizeof(std::uint64_t);
struct Row { std::uint32_t targeted,automatic,untargeted; };
struct Tail {
    std::array<Row,countA> rows;
    std::array<Layer,countA> influenced;
    std::array<Layer,countT> respected;
    std::array<Layer,countA> top;
};
static_assert(prefixBytes==0x168 && firstA==6 && firstT==5 && countA==128 && countT==32);
static_assert(sizeof(Row)==12 && std::is_trivially_copyable_v<Tail> && sizeof(Tail)==0x840);
static_assert(offsetof(Tail,rows)==0 && offsetof(Tail,influenced)==0x600 &&
    offsetof(Tail,respected)==0x700 && offsetof(Tail,top)==0x740);

inline std::atomic_bool started{},enabled{};
inline Byte* (*construct)(Byte*,Byte*){};
inline void (*reset)(Byte*){},(*copy)(Byte*,Byte*){},(*defaults)(Byte*){};
inline Byte (*xml)(Byte*,Byte*){};

namespace detail {
struct Preserve {
    DWORD value=GetLastError();
    ~Preserve() { SetLastError(value); }
};
using Getter=const Byte*(*)();
using Binder=void(*)(void*,Byte*);
inline Getter rowDefault{},influencedDefault{},respectedDefault{},topDefault{};
inline const Byte* (*baseline)(Byte*){};
inline Byte (*enter)(Byte*,const char*,int){};
inline Byte (*leave)(Byte*,const char*){};
inline Binder row{},influenced{},respected{},top{};

inline bool observe() noexcept {
    started.store(true,std::memory_order_release);
    return enabled.load(std::memory_order_acquire);
}
inline bool reading(const Byte* reader) noexcept {
    return reader && reader[anno1800::game::ToolOneXmlStream::reading.offset]!=0;
}
template<class T> inline T value(Getter get) {
    T result;
    std::memcpy(&result,get(),sizeof result);
    return result;
}
inline Tail read(const Byte* o) noexcept {
    Tail t{};
    std::memcpy(&t,o+prefixBytes,sizeof t);
    return t;
}
inline void publish(Byte* o,Tail& t) noexcept {
    // All Vanilla rows include the original parser's three (now wider logical) masks.
    std::memcpy(t.rows.data(),o+Feature::canAttackRows.offset,firstA*sizeof(Row));
    std::memcpy(t.influenced.data(),o+Feature::influencedLayers.offset,firstA*sizeof(Layer));
    std::memcpy(t.respected.data(),o+Feature::respectedLayers.offset,firstT*sizeof(Layer));
    std::memcpy(t.top.data(),o+Feature::topLevelLayers.offset,firstA*sizeof(Layer));
    std::memcpy(o+prefixBytes,&t,sizeof t);
}

// The game's global danger record ends immediately before an unrelated guard.
// Store only copied values. No engine calls while the process-local lock is held.
struct Danger {
    std::array<Layer,countA> influenced;
    std::array<Layer,countT> respected;
};
inline SRWLOCK lock=SRWLOCK_INIT;
inline Danger configured{};
inline bool ready{};
inline void scalarDefaults(Danger& d) {
    d.influenced.fill(value<Layer>(influencedDefault));
    d.respected.fill(value<Layer>(respectedDefault));
}
inline void restoreDanger(Tail& t) {
    Danger d{};
    AcquireSRWLockShared(&lock);
    const bool present=ready;
    if (present) d=configured;
    ReleaseSRWLockShared(&lock);
    if (!present) scalarDefaults(d);
    t.influenced=d.influenced;
    t.respected=d.respected;
}

// The native reader pushes only on success with missing-mode 0.
// 8C3E0 then pops the frame on the +91 read branch, including during unwinding.
template<class F> void child(Byte* r,const char* key,F visit) {
    if (!enter(r,key,0)) return;
    struct Pop {
        Byte* reader;
        const char* name;
        ~Pop() { leave(reader,name); }
    } pop{r,key};
    visit();
}
template<class T,std::size_t N>
void extra(Byte* r,const char* container,std::array<T,N>& entries,
           const fixed_slots::Range& names,Binder decode) {
    child(r,container,[&] {
        for (std::size_t i=names.firstOrdinal;i<N;++i) {
            char name[16];
            if (names.name(i-names.firstOrdinal,name))
                child(r,name,[&] { decode(&entries[i],r); });
        }
    });
}
template<class T> void dangerRows(Byte* r,T& t) {
    extra(r,"InfluencedDangerLayer",t.influenced,fixed_slots::attacks,influenced);
    extra(r,"RespectedDangerLayer",t.respected,fixed_slots::attackables,respected);
}
inline void fillRows(Tail& t) {
    t.rows.fill(value<Row>(rowDefault));
    t.top.fill(value<Layer>(topDefault));
}
} // namespace detail

inline void bind(Byte* base,bool steam) noexcept {
    const auto at=base+(steam?0x39b0:0);
    detail::baseline=reinterpret_cast<decltype(detail::baseline)>(at+0x22bf770);
    detail::rowDefault=reinterpret_cast<detail::Getter>(at+0x22bc9a0);
    detail::influencedDefault=reinterpret_cast<detail::Getter>(at+0x22bcc10);
    detail::respectedDefault=reinterpret_cast<detail::Getter>(at+0x22bce70);
    detail::topDefault=reinterpret_cast<detail::Getter>(at+0x22bd700);
    detail::row=reinterpret_cast<detail::Binder>(at+0x22bc010);
    detail::influenced=reinterpret_cast<detail::Binder>(at+0x22bca30);
    detail::respected=reinterpret_cast<detail::Binder>(at+0x22bcc90);
    detail::top=reinterpret_cast<detail::Binder>(at+0x22bd520);
    detail::enter=reinterpret_cast<decltype(detail::enter)>(base+0x8c250);
    detail::leave=reinterpret_cast<decltype(detail::leave)>(base+0x8c3e0);
}

inline Byte* onConstruct(Byte* o,Byte* parent) {
    const bool active=detail::observe();
    auto result=construct(o,parent);
    if (active && result) {
        detail::Preserve error;
        Tail t{};
        // Vanilla ctor sets the nested arrays from scalar defaults, rows and top to zero.
        t.influenced.fill(detail::value<Layer>(detail::influencedDefault));
        t.respected.fill(detail::value<Layer>(detail::respectedDefault));
        detail::publish(result,t);
    }
    return result;
}
inline void onReset(Byte* o) {
    const bool active=detail::observe();
    reset(o);
    if (!active) return;
    detail::Preserve error;
    if (auto parent=detail::baseline(o)) {
        auto t=detail::read(parent);
        detail::publish(o,t);
    } else {
        // Reset alone leaves nested danger values intact. XML replaces them below.
        auto t=detail::read(o);
        detail::fillRows(t);
        detail::publish(o,t);
    }
}
inline void onCopy(Byte* dst,Byte* src) {
    const bool active=detail::observe();
    copy(dst,src);
    if (!active) return;
    detail::Preserve error;
    auto t=detail::read(src);
    detail::publish(dst,t);
}
inline void onDefaults(Byte* r) {
    const bool active=detail::observe();
    defaults(r);
    if (!active || !detail::reading(r)) return;
    detail::Preserve error;
    // As in the original, an absent DangerTable leaves the previous record intact.
    detail::child(r,"DangerTable",[&] {
        detail::Danger next;
        detail::scalarDefaults(next);
        detail::dangerRows(r,next);
        AcquireSRWLockExclusive(&detail::lock);
        detail::configured=next;
        detail::ready=true;
        ReleaseSRWLockExclusive(&detail::lock);
    });
}
inline Byte onXml(Byte* o,Byte* r) {
    const bool active=detail::observe();
    const auto result=xml(o,r);
    if (!active || !result || !detail::reading(r)) return result;
    detail::Preserve error;
    // Original XML dispatched virtual reset, then applied the Vanilla overrides.
    // Rebuild extra values from the same inherited source before sparse overrides.
    Tail t{};
    if (auto parent=detail::baseline(o)) t=detail::read(parent);
    else {
        detail::fillRows(t);
        detail::restoreDanger(t);
    }
    detail::extra(r,"CanAttackTable",t.rows,fixed_slots::attacks,detail::row);
    detail::child(r,"DangerTable",[&] { detail::dangerRows(r,t); });
    detail::extra(r,"InfluencedDangerLayer",t.top,fixed_slots::attacks,detail::top);
    detail::publish(o,t);
    return result;
}
} // namespace nmb::battle::owner
