#pragma once
#include "fixed_enum_slots.h"
#include "layouts/offsets.h"
#include <Windows.h>
#include <intrin.h>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace nmb::quests::owner {
using Byte=unsigned char;
using Id=std::uint16_t;
using Text=std::uint32_t;
using TrackerFields=anno1800::game::QuestTrackerSceneProperty;
using BookFields=anno1800::game::QuestBookSceneProperty;
using GuiFields=anno1800::game::GuiQuestProperty;
inline constexpr auto source=fixed_slots::questCategories;
inline constexpr auto tracker=fixed_slots::trackerCategories;
inline constexpr auto book=fixed_slots::bookCategories;
inline constexpr unsigned sources=source.firstOrdinal+source.count;
inline constexpr unsigned trackers=tracker.firstOrdinal+tracker.count;
inline constexpr unsigned books=book.firstOrdinal+book.count;
static_assert(sources==127 && trackers==127 && books==126);
struct Heading { Text icon,text; };
struct Token { Text fields[3]; };
struct alignas(8) Tracker {
    static constexpr unsigned prefix=0xf8;
    std::array<Id,sources> group;
    std::array<Heading,trackers> headings;
    std::array<Text,sources> names;
    Text padding;
};
struct alignas(8) Book {
    static constexpr unsigned prefix=0x68;
    std::array<Id,sources> group;
    std::array<Text,books> texts;
};
struct alignas(8) Gui {
    static constexpr unsigned prefix=0x280;
    std::array<Token,sources> tokens;
    Text padding;
};
static_assert(sizeof(Tracker)==1784 && sizeof(Book)==760 && sizeof(Gui)==1528);
inline std::atomic_bool started{},enabled{};
struct Preserve {
    DWORD value=GetLastError();
    ~Preserve() { SetLastError(value); }
};
using Getter=const Byte*(*)();
using Binder=void(*)(void*,Byte*);
inline Getter groupTracker{},groupBook{},heading{},name{},text{},token{};
inline Binder assignTracker{},assignBook{},readToken{};
inline Byte (*enter)(Byte*,const char*,int){};
inline Byte (*leave)(Byte*,const char*){};
inline void (*scalar)(Byte*,const char*,Text*){};
inline Byte* ui{};
inline Byte* (*getTracker)(Byte*){};
inline Byte* (*getBook)(Byte*){};

template<class T> T value(Getter get) {
    T v;
    std::memcpy(&v,get(),sizeof v);
    return v;
}
inline void defaults(Tracker& t) {
    t.group.fill(value<Id>(groupTracker));
    t.headings.fill(value<Heading>(heading));
    t.names.fill(value<Text>(name));
}
inline void defaults(Book& t) {
    t.group.fill(value<Id>(groupBook));
    t.texts.fill(value<Text>(text));
}
inline void defaults(Gui& t) { t.tokens.fill(value<Token>(token)); }

// The original rows stay at their native offsets. Only the indexed scene
// reads use this contiguous snapshot, including its Vanilla prefix.
template<class T> void groups(T& t,Byte* rows,unsigned count) {
    std::memcpy(t.group.data(),rows,source.firstOrdinal*sizeof(Id));
    // [NONE] is legal on a quest, but would index before the group vectors.
    for (auto& id:t.group) if (id>=count) id=9;
}
inline void mirror(Tracker& t,Byte* o) {
    groups(t,o+TrackerFields::assignments.offset,trackers);
    std::memcpy(t.headings.data(),o+TrackerFields::headings.offset,tracker.firstOrdinal*sizeof(Heading));
    std::memcpy(t.names.data(),o+TrackerFields::names.offset,source.firstOrdinal*sizeof(Text));
}
inline void mirror(Book& t,Byte* o) {
    groups(t,o+BookFields::assignments.offset,books);
    std::memcpy(t.texts.data(),o+BookFields::texts.offset,book.firstOrdinal*sizeof(Text));
}
inline void mirror(Gui& t,Byte* o) {
    std::memcpy(t.tokens.data(),o+GuiFields::tokens.offset,source.firstOrdinal*sizeof(Token));
}
template<class F> void child(Byte* r,const char* key,F visit) {
    if (!enter(r,key,0)) return;
    struct Pop {
        Byte* reader;
        const char* name;
        ~Pop() { leave(reader,name); }
    } pop{r,key};
    visit();
}
template<class A,class F>
void extra(Byte* r,const char* container,A& entries,const fixed_slots::Range& names,F decode) {
    child(r,container,[&] {
        for (std::size_t i=names.firstOrdinal;i<entries.size();++i) {
            char key[16];
            if (names.name(i-names.firstOrdinal,key))
                child(r,key,[&] { decode(&entries[i],r); });
        }
    });
}
inline void decode(Byte* r,Tracker& t) {
    extra(r,"QuestCategoryAssignment",t.group,source,assignTracker);
    extra(r,"QuestCategories",t.headings,tracker,[](Heading* h,Byte* stream) {
        scalar(stream,"Icon",&h->icon);
        scalar(stream,"CategoryHeadline",&h->text);
    });
    extra(r,"QuestTypes",t.names,source,[](Text* v,Byte* stream){ scalar(stream,"Name",v); });
}
inline void decode(Byte* r,Book& t) {
    extra(r,"QuestBookCategories",t.texts,book,[](Text* v,Byte* stream){ scalar(stream,"Text",v); });
    extra(r,"QuestBookCategoryAssignment",t.group,source,assignBook);
}
inline void decode(Byte* r,Gui& t) { extra(r,"QuestMinimaptoken",t.tokens,source,readToken); }

template<class T> struct Property {
    inline static Byte* (*construct)(Byte*,Byte*){};
    inline static Byte* (*clone)(Byte*,Byte*){};
    inline static void (*reset)(Byte*){};
    inline static Byte (*xml)(Byte*,Byte*){};
    inline static const Byte* (*baseline)(Byte*){};
    static bool observe() noexcept {
        started.store(true,std::memory_order_release);
        return enabled.load(std::memory_order_acquire);
    }
    static T read(const Byte* o) noexcept {
        T t{};
        std::memcpy(&t,o+T::prefix,sizeof t);
        return t;
    }
    static void publish(Byte* o,T& t) noexcept {
        mirror(t,o);
        std::memcpy(o+T::prefix,&t,sizeof t);
    }
    static Byte* onConstruct(Byte* o,Byte* parent) {
        const bool active=observe();
        auto result=construct(o,parent);
        if (active && result) {
            Preserve error;
            T t{};
            publish(result,t);
        }
        return result;
    }
    static void onReset(Byte* o) {
        const bool active=observe();
        reset(o);
        if (!active) return;
        Preserve error;
        T t{};
        if (auto parent=baseline(o)) t=read(parent);
        else defaults(t);
        publish(o,t);
    }
    static Byte onXml(Byte* o,Byte* r) {
        const bool active=observe();
        auto result=xml(o,r);
        if (!active || !result || !r || !r[anno1800::game::ToolOneXmlStream::reading.offset]) return result;
        Preserve error;
        // The native XML entry already dispatched the virtual reset above.
        auto t=read(o);
        decode(r,t);
        publish(o,t);
        return result;
    }
    static Byte* onClone(Byte* o,Byte* parent) {
        const bool active=observe();
        auto result=clone(o,parent);
        if (active && result) {
            Preserve error;
            auto t=read(o);
            publish(result,t);
        }
        return result;
    }
};

// Only these eight audited call sites borrow one indexed array. The title,
// baseline lookup and every other caller must receive the real property.
inline Byte* trackerView(Byte* o,const void* ret) noexcept {
    if (o && enabled.load(std::memory_order_acquire)) {
        if (ret==ui+0x2605490 || ret==ui+0x2605e36)
            return o+Tracker::prefix+offsetof(Tracker,group)-TrackerFields::assignments.offset;
        if (ret==ui+0x2604584 || ret==ui+0x260613c)
            return o+Tracker::prefix+offsetof(Tracker,headings)-TrackerFields::headings.offset;
    }
    return o;
}
inline Byte* bookView(Byte* o,const void* ret) noexcept {
    if (o && enabled.load(std::memory_order_acquire)) {
        if (ret==ui+0x25f01f8 || ret==ui+0x25f0351)
            return o+Book::prefix+offsetof(Book,group)-BookFields::assignments.offset;
        if (ret==ui+0x25f15cb || ret==ui+0x25f31c7)
            return o+Book::prefix+offsetof(Book,texts)-BookFields::texts.offset;
    }
    return o;
}
inline Byte* onTracker(Byte* p) { return trackerView(getTracker(p),_ReturnAddress()); }
inline Byte* onBook(Byte* p) { return bookView(getBook(p),_ReturnAddress()); }
inline void bind(Byte* base,bool steam) noexcept {
    ui=base+(steam?0x38e0:0);
    auto at=base+(steam?0x39b0:0);
    using Baseline=decltype(Property<Tracker>::baseline);
    Property<Tracker>::baseline=reinterpret_cast<Baseline>(at+0x2352e80);
    Property<Book>::baseline=reinterpret_cast<Baseline>(at+0x2348d60);
    Property<Gui>::baseline=reinterpret_cast<Baseline>(at+0x2264480);
    groupTracker=reinterpret_cast<Getter>(at+0x2352120);
    groupBook=reinterpret_cast<Getter>(at+0x2348610);
    heading=reinterpret_cast<Getter>(at+0x2352190);
    name=reinterpret_cast<Getter>(at+0x2352200);
    text=reinterpret_cast<Getter>(at+0x23483c0);
    token=reinterpret_cast<Getter>(at+0x225fe80);
    assignTracker=reinterpret_cast<Binder>(at+0x2351f40);
    assignBook=reinterpret_cast<Binder>(at+0x2348430);
    readToken=reinterpret_cast<Binder>(at+0x225fe20);
    scalar=reinterpret_cast<decltype(scalar)>(base+0x90840);
    enter=reinterpret_cast<decltype(enter)>(base+0x8c250);
    leave=reinterpret_cast<decltype(leave)>(base+0x8c3e0);
}
} // namespace nmb::quests::owner
