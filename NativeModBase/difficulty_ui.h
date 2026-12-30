#pragma once
#include "difficulty_scene.h"
#include "difficulty_menu.h"
#include <memory>
#include <string>

namespace c2::ui {
using scene::View;
struct Callbacks {
    void* user{};
    bool (*describe)(int,menu::Choice&,menu::Display&,bool&,void*,void*) noexcept{};
    int (*get)(int,void*,void*) noexcept{};
    bool (*set)(int,int,void*) noexcept{};
    void (*log)(View,int,int,const char*,void*) noexcept{};
    void* (*begin)(View,void*) noexcept{};
    void (*end)(View,void*,void*) noexcept{};
    void (*textStatus)(int,bool,void*,void*) noexcept{};
};

namespace impl {
inline Callbacks provider{};
inline menu::Engine engine{};
using List=void(*)(menu::Vector*,uint16_t,uint8_t);
using Get=int(*)(uint16_t);
using Set=void(*)(void*,int,int);
inline List listOriginal{};
inline Get getOriginal{};
inline Set setOriginal{};
struct Preserve {
    DWORD error=GetLastError();
    ~Preserve() { SetLastError(error); }
};

// The game uses 32-byte UTF-16 strings. Copy the text into host-owned
// storage at admission. Never put host allocations in an engine vector.
struct Text {
    union { wchar_t small[8]; const wchar_t* pointer; };
    size_t length,capacity;
};
static_assert(sizeof(wchar_t)==2 && sizeof(Text)==32 && offsetof(Text,length)==16);
inline bool snapshot(uint32_t id,std::wstring& result) {
    Text raw{};
    const auto* native=engine(id);
    if (!native || !scene::detail::read(native,&raw,sizeof raw) ||
        !raw.length || raw.capacity<raw.length || raw.length>INT32_MAX) return false;
    const auto* p=raw.capacity<8?raw.small:raw.pointer;
    result.resize(raw.length);
    return p && scene::detail::read(p,result.data(),raw.length*sizeof(wchar_t)) &&
           result.find(L'\0')==std::wstring::npos;
}
inline Text borrow(const std::wstring& value) noexcept {
    Text text{};
    text.length=value.size();
    if (text.length<8) {
        text.capacity=7;
        std::memcpy(text.small,value.data(),text.length*sizeof(wchar_t));
    } else {
        text.capacity=text.length;
        text.pointer=value.c_str();
    }
    return text;
}

struct Row {
    int selection=-1;
    std::vector<std::wstring> values;
};
struct Scope {
    void* pin{};
    std::array<Row,menu::slots> rows;
};
inline void* begin(View v,void*) noexcept {
    auto owner=std::unique_ptr<Scope>(new(std::nothrow) Scope{});
    if (!owner) return nullptr;
    if (provider.begin && !(owner->pin=provider.begin(v,provider.user))) return nullptr;
    return owner.release();
}
inline void end(View v,void* token,void*) noexcept {
    std::unique_ptr<Scope> owner(static_cast<Scope*>(token));
    if (provider.end) provider.end(v,owner->pin,provider.user);
}
template<class Resolve>
inline const char* checkRow(int k,void* token,Resolve resolve) noexcept {
    if (!menu::custom(k) || !token) return "no menu scope";
    auto& owner=*static_cast<Scope*>(token);
    auto& row=owner.rows[k-menu::first];
    if (!row.values.empty()) return nullptr;
    try {
        menu::Choice choice{};
        menu::Display display{};
        bool locked{};
        if (!provider.describe(k,choice,display,locked,owner.pin,provider.user) ||
            !menu::defined(k,choice)) return "invalid choice definition";
        const int value=provider.get(k,owner.pin,provider.user);
        if (!menu::valid(k,choice,value)) return "invalid preview selection";
        // A later draw may recover missing translations without reparsing the XML.
        auto report=[&](const char* reason) {
            provider.textStatus(k,!reason,owner.pin,provider.user);
            return reason;
        };
        std::wstring description;
        if (!resolve(display.description,description)) return report("missing description");
        // InfoTip is an asset. describe verifies its availability.
        if (!display.infoTip) return "missing infotip";
        std::vector<std::wstring> labels(choice.names.size());
        for (size_t i=0;i<labels.size();++i)
            if (!resolve(choice.names[i],labels[i])) return report("missing choice text");
        row.selection=value;
        row.values.swap(labels);
        return report(nullptr);
    } catch (...) { return "choice text allocation failed"; }
}
inline const char* check(void*,View,int,int k,void* token,void*) noexcept {
    return checkRow(k,token,snapshot);
}
inline Scope* current() noexcept { return static_cast<Scope*>(scene::currentScope()); }

// TextSource can execute later, outside either synchronous scene draw.
// Release the temporary snapshot after validating all borrowed labels/indices.
struct Access {
    Scope* scope=current();
    void* pin{};
    bool temporary=false;
    bool available=false;
    Access() noexcept {
        if (scope) { pin=scope->pin; available=true; }
        else if (!scene::detail::active) {
            if (!provider.begin) available=true;
            else if ((pin=provider.begin(View::Text,provider.user))) temporary=available=true;
        }
    }
    ~Access() { if (temporary) provider.end(View::Text,pin,provider.user); }
    Access(const Access&)=delete;
};
__declspec(noinline) inline int get(uint16_t k) {
    if (!nmb::difficulty::expanded.load(std::memory_order_acquire) || (!menu::custom(k))) return getOriginal(k);
    Preserve saved;
    Access access;
    if (!access.available) return -1;
    if (access.scope) {
        const auto& row=access.scope->rows[k-menu::first];
        if (!row.values.empty()) return row.selection;
    }
    menu::Choice choice{};
    menu::Display display{};
    bool locked{};
    if (!provider.describe(k,choice,display,locked,access.pin,provider.user)) return -1;
    return menu::loaded(k,choice,provider.get(k,access.pin,provider.user));
}
__declspec(noinline) inline void set(void* helper,int k,int value) {
    if (!nmb::difficulty::expanded.load(std::memory_order_acquire) || (k>=0 && k<menu::first)) return setOriginal(helper,k,value);
    if (!menu::custom(k)) return;
    Preserve saved;
    Access access;
    menu::Choice choice{};
    menu::Display display{};
    bool locked{};
    if (!access.available || !provider.describe(k,choice,display,locked,access.pin,provider.user) ||
        locked || !menu::valid(k,choice,value)) return;
    const int old=provider.get(k,access.pin,provider.user);
    if (!menu::valid(k,choice,old) || old==value) return;
    // The provider independently verifies the current prepared setup on commit.
    if (!provider.set(k,value,provider.user)) return;
    if (access.scope) {
        auto& row=access.scope->rows[k-menu::first];
        if (row.values.size()==choice.names.size()) row.selection=value;
    }
}
__declspec(noinline) inline void list(menu::Vector* out,uint16_t k,uint8_t alternate) {
    if (!nmb::difficulty::expanded.load(std::memory_order_acquire) || (!menu::custom(k))) return listOriginal(out,k,alternate);
    Preserve saved;
    const auto ops=engine.strings();
    ops.clear(out);
    auto* scope=current();
    if (scope && !alternate) {
        const auto& row=scope->rows[k-menu::first];
        if (!row.values.empty()) {
            for (const auto& label:row.values) {
                const Text text=borrow(label);
                ops.append(out,&text);
            }
            return;
        }
    }
    // A missing admitted row is an integration fault. Never allow the
    // summary's unchecked first-element access to see an empty vector.
    provider.log(scene::detail::active?scene::detail::active->view:View::Text,0,k,
                 "choice list without matching frame",provider.user);
    const Text empty{{},0,7};
    ops.append(out,&empty);
}
inline constexpr scene::detail::Guard regions[2][3]={
    {{0xa6e8b0,0xde4,0x2ec3d635cc534fb5ULL},{0xa6f710,0x6c,0xb133fab76fac8963ULL},
     {0xa70810,0x197,0xa609fd46a974e7adULL}},
    {{0xa72250,0xde4,0xf29ee18b1c45df14ULL},{0xa730b0,0x6c,0x9b453c34d10a9819ULL},
     {0xa741b0,0x197,0x7422233095a308c6ULL}}
};
}
// The InfoTip asset is validated separately by the definition provider.
inline bool validTexts(int ordinal,menu::Choice choice,menu::Display display) noexcept {
    impl::Preserve saved;
    if (!menu::defined(ordinal,choice) || !display.infoTip) return false;
    try {
        std::wstring text;
        if (!impl::snapshot(display.description,text)) return false;
        for (auto id:choice.names) if (!impl::snapshot(id,text)) return false;
        return true;
    } catch (...) { return false; }
}
inline void* currentScope() noexcept {
    auto* p=impl::current();
    return p?p->pin:nullptr;
}
inline bool prepare(unsigned char* image,bool steam,Callbacks cb,std::array<nmb::HookSpec,6>& specs) noexcept {
    if (!image || !cb.describe || !cb.get || !cb.set || !cb.log || !cb.textStatus || bool(cb.begin)!=bool(cb.end) ||
        impl::listOriginal || impl::getOriginal || impl::setOriginal) return false;
    const auto& g=impl::regions[steam];
    for (auto r:g) if (!scene::detail::pristine(image,r)) return false;
    std::array<nmb::HookSpec,3> sceneHooks{};
    if (!scene::prepare(image,steam,{cb.user,impl::check,cb.log,impl::begin,impl::end},sceneHooks)) return false;
    impl::provider=cb;
    impl::engine={image,steam};
    // The original list bound at +55 is also a separately guarded Keep site.
    specs={{sceneHooks[0],sceneHooks[1],sceneHooks[2],
        {"enum.difficulty.choices",image+g[0].start,reinterpret_cast<void*>(impl::list),
          reinterpret_cast<void**>(&impl::listOriginal),0,0x55},
        {"enum.difficulty.preview",image+g[1].start,reinterpret_cast<void*>(impl::get),
          reinterpret_cast<void**>(&impl::getOriginal),0,g[1].size},
        {"enum.difficulty.select",image+g[2].start,reinterpret_cast<void*>(impl::set),
          reinterpret_cast<void**>(&impl::setOriginal),0,g[2].size}
    }};
    return true;
}
}
