#pragma once
#include "hook_registry.h"
#include "difficulty_entries.h"
#include <Windows.h>
#include <intrin.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Private host provider. Only the exact, preflighted call sites consume the
// projected data. No edits to assets, XML nodes or engine-owned vectors.
namespace c2::scene {
enum class View { Editor, Summary, Text };
struct Callbacks {
    void* user{};
    // Return nullptr for an admitted row, otherwise a stable log reason.
    const char* (*check)(void*,View,int,int,void*,void*) noexcept{};
    void (*log)(View,int,int,const char*,void*) noexcept{};
    void* (*begin)(View,void*) noexcept{};
    void (*end)(View,void*,void*) noexcept{};
};
namespace detail {
using B=unsigned char;
using Draw=void(*)(void*);
using Getter=void*(*)(void*);
inline Draw editor{},summary{};
inline Getter getScene{};
inline Callbacks callbacks{};
inline const void* returns[2]{};
struct Option {
    int16_t type,category;
    int32_t header;
    uint8_t important,padding[3];
    int32_t icon,lightIcon;
};
template<class T> struct Range { T *first,*last,*capacity; };
struct Page { int16_t type,tab; int32_t name; Range<Option> options; };
struct Projection {
    B unused[0x250];
    Range<Page> pages;
    B gap[0x10];
    uint32_t heading;
    B gap2[0x70];
    uint32_t mapCode;
};
static_assert(sizeof(Option)==0x14 && offsetof(Option,important)==8 && offsetof(Option,lightIcon)==16);
static_assert(sizeof(Page)==0x20 && offsetof(Page,options)==8 && offsetof(Projection,pages)==0x250 &&
              offsetof(Projection,heading)==0x278 && offsetof(Projection,mapCode)==0x2ec);
inline bool read(const void* from,void* to,size_t n) noexcept {
    SIZE_T got{};
    return n==0 || (ReadProcessMemory(GetCurrentProcess(),from,to,n,&got) && got==n);
}
template<class T>
bool copy(const Range<T>& src,std::vector<T>& dst) {
    auto lo=reinterpret_cast<uintptr_t>(src.first),hi=reinterpret_cast<uintptr_t>(src.last);
    auto limit=reinterpret_cast<uintptr_t>(src.capacity);
    if ((!lo && limit) || hi<lo || limit<hi || lo%alignof(T) ||
        (hi-lo)%sizeof(T) || (limit-lo)%sizeof(T) || (hi-lo)/sizeof(T)>INT32_MAX) return false;
    dst.resize((hi-lo)/sizeof(T));
    return read(src.first,dst.data(),hi-lo);
}
template<class T> Range<T> viewOf(std::vector<T>& v) noexcept {
    if (v.empty()) return {};
    return {v.data(),v.data()+v.size(),v.data()+v.size()};
}
struct Frame;
inline thread_local Frame* active{};
struct Frame {
    Frame* previous=active;
    View view;
    void* token{};
    void* original{};
    void* result{};
    Projection shape{};
    std::vector<Page> pages;
    std::vector<std::vector<Option>> options;
    explicit Frame(View v) noexcept:view(v) {
        const auto error=GetLastError();
        active=this;
        if (callbacks.begin) token=callbacks.begin(view,callbacks.user);
        SetLastError(error);
    }
    Frame(const Frame&)=delete;
    ~Frame() {
        if (callbacks.end && token) callbacks.end(view,token,callbacks.user);
        active=previous;
    }
    void report(int page,int ordinal,const char* why) const noexcept {
        callbacks.log(view,page,ordinal,why,callbacks.user);
    }
    void* fail(const char* why) const noexcept {
        report(0,-1,why);
        return nullptr;
    }
    void* build(void* raw) {
        Range<Page> source{};
        auto* p=static_cast<B*>(raw);
        if (!read(p+0x250,&source,sizeof source) || !copy(source,pages)) return fail("invalid page range");
        options.resize(pages.size());
        bool filtered=false;
        for (size_t j=0;j<pages.size();++j) {
            auto& page=pages[j];
            auto& rows=options[j];
            if (!copy(page.options,rows)) return fail("invalid options range");
            size_t kept=0;
            for (const auto& row:rows) {
                const int k=row.category;
                const char* reason=nullptr;
                if (k<0 || k>=99) reason="category outside table";
                else if (k>=33) {
                    if (row.type!=2) reason="expected Choice";
                    else if (page.type!=2) reason="expected OptionPage";
                    else if (callbacks.begin && !token) reason="view unavailable";
                    else reason=callbacks.check(raw,view,page.name,k,token,callbacks.user);
                }
                if (reason) { report(page.name,k,reason); filtered=true; continue; }
                if (&row!=&rows[kept]) rows[kept]=row;
                ++kept;
            }
            rows.resize(kept);
            page.options=viewOf(rows);
        }
        if (!filtered) return raw;
        // Only the two verified accessors consume this prefix, never issue
        // virtual calls or pass this object to the engine's destructor.
        shape.pages=viewOf(pages);
        if (view==View::Editor && (!read(p+0x278,&shape.heading,4) || !read(p+0x2ec,&shape.mapCode,4)))
            return fail("unreadable scene labels");
        return &shape;
    }
    void* resolve(void* raw) noexcept {
        if (!raw) return nullptr;
        if (original) return original==raw?result:fail("changed scene in one view");
        original=raw;
        try { result=build(raw); }
        catch (...) { return fail("scene allocation failed"); }
        return result;
    }
};
__declspec(noinline) inline void* property(void* asset) {
    const auto caller=_ReturnAddress();
    auto* raw=getScene(asset);
    auto* frame=active;
    if (!frame || caller!=returns[static_cast<unsigned>(frame->view)]) return raw;
    const auto error=GetLastError();
    auto* result=frame->resolve(raw);
    SetLastError(error);
    return result;
}
__declspec(noinline) inline void drawEditor(void* self) {
    nmb::difficulty::observe();
    if (!nmb::difficulty::expanded.load(std::memory_order_acquire)) return editor(self);
    DWORD error;
    { Frame frame(View::Editor); editor(self); error=GetLastError(); }
    SetLastError(error);
}
__declspec(noinline) inline void drawSummary(void* self) {
    nmb::difficulty::observe();
    if (!nmb::difficulty::expanded.load(std::memory_order_acquire)) return summary(self);
    DWORD error;
    { Frame frame(View::Summary); summary(self); error=GetLastError(); }
    SetLastError(error);
}
struct Guard { unsigned start,size; uint64_t stamp; };
inline constexpr Guard regions[2][3]={
    {{0x282e960,0xebc,0x0e6754eac4a48251ULL},{0x2e1d080,0x77c,0xa5670ccdb888486fULL},
     {0x201a8e0,0xfd,0xeaf78cd416b0f74aULL}},
    {{0x2832240,0xebc,0x7489c67e4e58ffc8ULL},{0x2e20960,0x77c,0x2efa12e6039aa665ULL},
     {0x201e290,0xfd,0x02c74fec2c95646aULL}}
};
inline bool pristine(B* image,Guard g) noexcept {
    B bytes[0xebc];
    if (g.size>sizeof bytes || !read(image+g.start,bytes,g.size)) return false;
    uint64_t h=14695981039346656037ULL;
    for (unsigned j=0;j<g.size;++j) h=(h^bytes[j])*1099511628211ULL;
    return h==g.stamp;
}
}
inline void* currentScope() noexcept { return detail::active?detail::active->token:nullptr; }
// Call only before hook creation, after the host has verified the full EXE.
// The editor and summary guards overlap the settings table by design.
// Include their exact MinHook descriptors in its startup edit.
inline bool prepare(unsigned char* image,bool steam,Callbacks cb,std::array<nmb::HookSpec,3>& specs) noexcept {
    using namespace detail;
    if (!image || !cb.check || !cb.log || bool(cb.begin)!=bool(cb.end) ||
        editor || summary || getScene) return false;
    const auto& g=regions[steam];
    for (auto r:g) if (!pristine(image,r)) return false;
    specs={{
        {"enum.difficulty.editor",image+g[0].start,reinterpret_cast<void*>(drawEditor),reinterpret_cast<void**>(&editor),0,g[0].size},
        {"enum.difficulty.summary",image+g[1].start,reinterpret_cast<void*>(drawSummary),reinterpret_cast<void**>(&summary),0,g[1].size},
        {"enum.difficulty.scene",image+g[2].start,reinterpret_cast<void*>(property),reinterpret_cast<void**>(&getScene),0,g[2].size}
    }};
    returns[0]=image+g[0].start+0x5b;
    returns[1]=image+g[1].start+0x145;
    callbacks=cb;
    return true;
}
}
