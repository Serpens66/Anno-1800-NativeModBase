#pragma once
#include "region_bounds.h"
#include "difficulty_sites.h"
#include <atomic>
#include <cstring>
#include <span>

namespace nmb::difficulty {
using unique_types::Byte;
using unique_types::read;
// Never clear this when a registry is replaced. Only process startup is eligible.
inline std::atomic_bool started{},expanded{};
inline void observe() noexcept { started.store(true,std::memory_order_release); }

using Factory=Byte*(*)(Byte*,uint16_t);
inline Factory createProperty{};
inline Byte* create(Byte* owner,uint16_t property) {
    if (property==507) observe();
    return createProperty(owner,property);
}
inline constexpr unsigned factory(bool steam) { return steam?0x1feb9b0:0x1fe8000; }
inline HookSpec factoryHook(Byte* base,bool steam) noexcept {
    return {"enum.difficulty.factory",base+factory(steam),reinterpret_cast<void*>(create),
        reinterpret_cast<void**>(&createProperty),0,0x9b};
}
inline bool same(const HookSpec& a,const HookSpec& b) noexcept {
    return a.target==b.target && a.detour==b.detour && a.original==b.original &&
        a.guarded_before==b.guarded_before && a.guarded_after==b.guarded_after &&
        a.id && b.id && !strcmp(a.id,b.id);
}

struct Entries {
    // Constructor, destructor, reset, XML, clone, factory, editor, summary.
    static constexpr unsigned ids[]{4,6,7,8,9,28,13,15};
    static constexpr unsigned total=std::size(ids);
    static constexpr Guard range(bool steam,unsigned i) noexcept {
        if (i==5) return {factory(steam),factory(steam)+0x9b,
            steam?0x5b4395db3cea71e1ULL:0x29269a9d7b3e2c56ULL,true};
        return (steam?guardsS:guardsU)[ids[i]];
    }
    static bool accepts(Byte* base,bool steam,unsigned i,const HookSpec& h) noexcept {
        const auto g=range(steam,i);
        return h.id && h.target==base+g.begin && !h.guarded_before &&
            h.guarded_after==g.end-g.begin && h.detour && h.original &&
            (i!=5 || same(h,factoryHook(base,steam)));
    }
private:
    static constexpr Byte saved[][5]{
        {0x48,0x89,0x5c,0x24,0x18},{0x48,0x89,0x4c,0x24,8},
        {0x48,0x89,0x5c,0x24,8},{0x48,0x89,0x5c,0x24,0x10},
        {0x48,0x89,0x5c,0x24,8},{0x48,0x89,0x5c,0x24,0x18},
        {0x48,0x89,0x4c,0x24,8},{0x40,0x55,0x53,0x56,0x57}};
    static_assert(std::size(saved)==total);
    HookPatch patches[total]{};
    const Byte* trampolines[total]{};
    bool valid{};
public:
    bool bind(Byte* base,bool st,std::span<const HookSpec> hooks) noexcept {
        valid=false;
        if (hooks.size()!=total) return false;
        for (unsigned i=0;i<total;++i) {
            const auto& h=hooks[i];
            if (!accepts(base,st,i,h) || !*h.original) return false;
            trampolines[i]=static_cast<const Byte*>(*h.original);
            auto& patch=patches[i];
            patch.spec=h;
            // Do not reenter the backend lock from the startup edit.
            if (!NmbMinHookGetPatch(h.target,&patch.address,patch.expected.data(),patch.expected.size(),&patch.size) ||
                patch.address!=h.target || patch.size!=5 || patch.expected[0]!=0xe9) return false;
        }
        valid=true;
        return true;
    }
    static bool jump(const Byte* src,const void* dst) noexcept {
        Byte bytes[14];
        const Byte opcode[]{0xff,0x25,0,0,0,0};
        return read(src,bytes,sizeof bytes) && !memcmp(bytes,opcode,6) && !memcmp(bytes+6,&dst,8);
    }
    bool normalize(Byte* base,bool st,unsigned begin,Byte* block,unsigned n) const noexcept {
        for (unsigned i=0;i<total;i++) {
            const auto g=range(st,i);
            if (begin!=g.begin) continue;
            if (!valid) return false;
            const auto& patch=patches[i];
            const auto& h=patch.spec;
            const auto code=static_cast<const Byte*>(*h.original);
            Byte prefix[5];
            if (n<5 || h.target!=base+begin || !code || code!=trampolines[i] ||
                memcmp(block,patch.expected.data(),5) || !read(code,prefix,5) ||
                memcmp(prefix,saved[i],5) || !jump(code+5,base+begin+5)) return false;
            int32_t displacement{};
            memcpy(&displacement,block+1,4);
            const auto relay=reinterpret_cast<uintptr_t>(h.target)+5+displacement;
            if (!jump(reinterpret_cast<const Byte*>(relay),h.detour)) return false;
            memcpy(block,saved[i],5);
        }
        return true;
    }
};
template<class F>
inline HookSpec observer(Byte* base,bool steam,unsigned i,const char* id,F detour,F& original) noexcept {
    if (i>=5) return {};
    const auto g=Entries::range(steam,i);
    return {id,base+g.begin,reinterpret_cast<void*>(detour),reinterpret_cast<void**>(&original),
        0,g.end-g.begin};
}

inline bool factoryBytes(Byte* base,bool steam,const Entries* active=nullptr) noexcept {
    auto check=[&](unsigned off,unsigned n,uint64_t expected) {
        Byte bytes[926*4];
        if (n>sizeof bytes || !read(base+off,bytes,n)) return false;
        if (active && off==factory(steam) && !active->normalize(base,steam,off,bytes,n)) return false;
        uint64_t stamp=14695981039346656037ULL;
        for (unsigned i=0;i<n;++i) stamp=(stamp^bytes[i])*1099511628211ULL;
        return stamp==expected;
    };
    const auto g=Entries::range(steam,5);
    return check(g.begin,g.end-g.begin,g.stamp) &&
        check(g.begin+0x7868,926*4,steam?0x74b88e4590eb7f0cULL:0x642d493e89c87468ULL);
}
}
