#pragma once
#include "difficulty_table.h"
#include "difficulty_definitions.h"
#include <intrin.h>
#include <memory>
#include <utility>

namespace nmb::difficulty::owner {
namespace xml=c2::xml;
namespace menu=c2::menu;
using Handle=xml::Properties::Handle;
static_assert(menu::first==vanillaCount && menu::slots==slots.count);
namespace detail {
using Binary=Byte*(*)(Byte*,Byte*);
using Unary=void(*)(Byte*);
using Xml=unsigned char(*)(Byte*,Byte*);
inline Binary construct{},clone{};
inline Unary destroy{},reset{};
inline Xml decode{};
inline xml::Properties catalog;
inline std::atomic_bool enabled{},failed{};
inline Byte* image{};
inline bool steam{};
inline const void* resetCaller{};

// Keep the saved game error across bookkeeping, including shared_ptr destruction.
// Never catch an exception thrown by the original engine function here.
struct Preserve {
    DWORD value=GetLastError();
    ~Preserve() { SetLastError(value); }
};
template<class F> void record(F&& fn) noexcept {
    Preserve saved;
    try { fn(); }
    catch (...) {
        // If a lifetime transition could not be recorded, reject every later lookup.
        failed.store(true,std::memory_order_release);
    }
}
inline Byte* onConstruct(Byte* o,Byte* parent) {
    observe();
    auto result=construct(o,parent);
    record([&]{ catalog.construct(result); });
    return result;
}
inline Byte* onClone(Byte* o,Byte* parent) {
    observe();
    Handle old;
    record([&]{ old=catalog.get(o); });
    auto result=clone(o,parent);
    Preserve saved;
    record([&]{ catalog.clone(result,o,old); });
    old.reset();
    return result;
}
inline void onDestroy(Byte* o) {
    observe();
    record([&]{ catalog.destroy(o); });
    destroy(o);
}
struct Parsing {
    static inline thread_local Parsing* top{};
    Parsing* previous=top;
    Byte* object;
    uint64_t serial;
    bool resetSeen{};
    Parsing(Byte* p,uint64_t serialNumber):object(p),serial(serialNumber) { top=this; }
    ~Parsing() { top=previous; }
};
inline void resetFor(Byte* o,const void* caller) {
    uint64_t continuing{};
    auto* frame=Parsing::top;
    if (frame && frame->object==o && !frame->resetSeen && caller==resetCaller) {
        frame->resetSeen=true;
        continuing=frame->serial;
    }
    record([&]{ catalog.reset(o,continuing); });
    reset(o);
}
__declspec(noinline) inline void onReset(Byte* o) {
    observe();
    resetFor(o,_ReturnAddress());
}
inline unsigned char onXml(Byte* o,Byte* reader) {
    observe();
    uint64_t serial{};
    Handle pending;
    record([&]{
        serial=catalog.begin(o);
        if (!serial || !reader || !reader[0x91]) return;
        const xml::Node* root{};
        memcpy(&root,reader+0x20,sizeof root);
        if (root) pending=std::make_shared<const xml::Catalog>(xml::read(root));
    });
    Parsing frame(o,serial);
    const auto ok=decode(o,reader);
    Preserve saved;
    record([&]{
        if (ok && frame.resetSeen) catalog.publish(o,serial,std::move(pending));
    });
    pending.reset();
    return ok;
}
} // namespace detail

inline std::array<HookSpec,6> hooks(Byte* base,bool steam) noexcept {
    using namespace detail;
    // Staged before hook creation. Never rebind while live.
    if (!base || (image && (image!=base || detail::steam!=steam))) return {};
    image=base;
    detail::steam=steam;
    resetCaller=base+Entries::range(steam,3).begin+0x28;
    return {{
        observer(base,steam,0,"enum.difficulty.construct",onConstruct,construct),
        observer(base,steam,1,"enum.difficulty.destroy",onDestroy,destroy),
        observer(base,steam,2,"enum.difficulty.reset",onReset,reset),
        observer(base,steam,3,"enum.difficulty.xml",onXml,decode),
        observer(base,steam,4,"enum.difficulty.clone",onClone,clone),
        factoryHook(base,steam)
    }};
}
inline bool activate(Byte* base,bool steam,const Plan& plan) noexcept {
    if (base!=detail::image || steam!=detail::steam || !plan.appliedTo(base,steam) ||
        detail::failed.load(std::memory_order_acquire)) return false;
    detail::enabled.store(true,std::memory_order_release);
    return true;
}

struct Snapshot {
    Handle data;
    std::array<menu::Display,menu::slots> rows{};
    const char* error="no active DifficultySettings";
    explicit operator bool() const noexcept { return bool(data) && !error; }
    const char* reason(int ordinal) const noexcept {
        if (!menu::custom(ordinal)) return "outside Mod1..Mod66";
        if (!*this) return error?error:"no XML catalog";
        const auto i=ordinal-menu::first;
        if (auto why=(*data)[i].error) return why;
        if (!rows[i].description) return "missing Description";
        if (!rows[i].infoTip) return "missing InfoTip";
        return nullptr;
    }
    bool describe(int ordinal,menu::Choice& choice,menu::Display& display) const noexcept {
        choice={};
        display={};
        if (reason(ordinal)) return false;
        const auto i=ordinal-menu::first;
        choice=(*data)[i].choice();
        display=rows[i];
        return true;
    }
};

namespace detail {
using Lookup=Byte*(*)(void*,unsigned);
using Getter=Byte*(*)(void*);
// Called in the same synchronous scene context as the original getter.
// Copy field values now. No native object or XML node survives in the snapshot.
inline Snapshot capture(Byte* base,bool st,Byte* registry,Lookup lookup,Getter getter) {
    const auto stable=[&] {
        return unique_types::registryMatches(base,unique_types::layout(st),reinterpret_cast<uintptr_t>(registry));
    };
    if (!registry || !lookup || !getter || !stable()) return {};
    auto asset=lookup(registry,2002450);
    if (!asset || !stable()) return {};
    auto p=getter(asset);
    auto defs=catalog.get(p);
    if (!p || !defs) return {{},{},"missing current XML definitions"};
    Byte* vt{};
    if (!read(p,&vt,sizeof vt) || vt!=base+(st?0x52db390:0x52d7df0)) return {};
    // 99 descriptions and three flag arrays. Exclude padding past the last flag.
    Byte bytes[0xdc1 - 0x980];
    if (!read(p+0x980,bytes,sizeof bytes) || !stable() || lookup(registry,2002450)!=asset ||
        !stable() || getter(asset)!=p || !stable() || catalog.get(p)!=defs) return {};
    Snapshot out{std::move(defs),{},nullptr};
    for (unsigned k=vanillaCount;k<count;++k) {
        auto& row=out.rows[k-vanillaCount];
        memcpy(&row.description,bytes+8*k,4);
        memcpy(&row.infoTip,bytes+8*k+4,4);
        row.inverted=bytes[0xc98-0x980+k]!=0;
        row.fixedCampaign=bytes[0xcfb-0x980+k]!=0;
        row.fixedCreative=bytes[0xd5e-0x980+k]!=0;
    }
    return out;
}
} // namespace detail
inline Snapshot current(Byte* base,bool steam) noexcept {
    detail::Preserve saved;
    if (!detail::enabled.load(std::memory_order_acquire) || base!=detail::image || steam!=detail::steam ||
        detail::failed.load(std::memory_order_acquire)) return {};
    try {
        Byte* registry{};
        Byte* vt{};
        detail::Lookup lookup{};
        if (!read(base+unique_types::layout(steam).registry,&registry,sizeof registry) ||
            !registry || !read(registry,&vt,sizeof vt) || !vt || !read(vt+0x18,&lookup,sizeof lookup)) return {};
        auto getter=reinterpret_cast<detail::Getter>(base+(steam?0x2019d90:0x20163e0));
        return detail::capture(base,steam,registry,lookup,getter);
    } catch (...) { return {}; }
}

// A difficulty InfoTip is an asset with property 640. Its text elements
// belong to a separate resource. Never treat the asset ID as a text key.
// Same synchronous, registry-stable scene context as current().
inline bool hasInfoTip(Byte* base,bool steam,uint32_t id) noexcept {
    detail::Preserve saved;
    if (!id || id>INT32_MAX || !detail::enabled.load(std::memory_order_acquire) ||
        base!=detail::image || steam!=detail::steam || detail::failed.load(std::memory_order_acquire))
        return false;
    try {
        Byte* entry=base+(steam?0x2022290:0x201e8e0);
        Byte code[0xfd];
        if (!read(entry,code,sizeof code)) return false;
        uint64_t stamp=14695981039346656037ULL;
        for (auto byte:code) stamp=(stamp^byte)*1099511628211ULL;
        if (stamp!=(steam?0x73721ee93b733ac6ULL:0xded8a240751d6ae6ULL)) return false;

        Byte* registry{};
        Byte* vt{};
        detail::Lookup lookup{};
        const auto& layout=unique_types::layout(steam);
        if (!read(base+layout.registry,&registry,sizeof registry) || !registry ||
            !read(registry,&vt,sizeof vt) || !vt || !read(vt+0x18,&lookup,sizeof lookup) || !lookup) return false;
        const auto stable=[&] {
            return unique_types::registryMatches(base,layout,reinterpret_cast<uintptr_t>(registry));
        };
        if (!stable()) return false;
        auto asset=lookup(registry,id);
        if (!asset || !stable()) return false;
        auto getter=reinterpret_cast<detail::Getter>(entry);
        auto property=getter(asset);
        Byte* table{};
        return property && read(property,&table,sizeof table) &&
            table==base+(steam?0x52ec640:0x52e5748) && stable() &&
            lookup(registry,id)==asset && stable() && getter(asset)==property && stable();
    } catch (...) { return false; }
}
} // namespace nmb::difficulty::owner
