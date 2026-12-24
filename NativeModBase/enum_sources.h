#pragma once
#include "enum_sources_api.h"
#include "unique_types.h"
#include "module_parent_hooks.h"
#include <intrin.h>
#include <array>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace nmb::enum_sources {
using Byte=unique_types::Byte;
using Plan=unique_types::Plan;
using Mod=anno1800::game::LoaderModSource;
using unique_types::read;
struct Source { std::string id; std::wstring root; };
using Sources=std::vector<Source>;
using Log=void(__cdecl*)(const char*);
using Dispatch=bool(*)(const char*,const void*,uint32_t) noexcept;
inline Log logLine{};
inline Dispatch dispatch{};
inline std::optional<Plan> installed;

template<class C>
bool copyString(const Byte* src,std::basic_string<C>& value,size_t max) {
    struct Field { Byte storage[16]; uint64_t size,capacity; } field{};
    if (!read(src,&field,sizeof field) || field.size>field.capacity || field.size>max) return false;
    const void* data=field.storage;
    if (field.capacity>=16/sizeof(C)) memcpy(&data,field.storage,sizeof data);
    else if(field.capacity!=16/sizeof(C)-1) return false;
    value.resize(static_cast<size_t>(field.size)+1);
    if (!data || !read(data,value.data(),value.size()*sizeof(C)) || value.back()) return false;
    value.pop_back();
    return value.find(C{})==value.npos;
}

// Read only from the object accepted at A3B81. Selection copies passed as
// the other two arguments have already been consumed by the original.
inline bool capture(const Byte* object,Source& result,Log report,bool* skipped=nullptr) {
    uintptr_t provider{};
    std::wstring path,sub;
    if (!object || !read(object+Mod::provider.offset,&provider,sizeof provider)) return false;
    if (provider) {
        if(skipped) *skipped=true;
        report("enums.xml: virtual file provider unsupported, skipping source");
        return false;
    }
    if (!copyString(object+Mod::pathWide.offset,path,32767) ||
        !copyString(object+Mod::subPathWide.offset,sub,32767) ||
        !copyString(object+Mod::idUtf8.offset,result.id,255) || result.id.empty() ||
        !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,result.id.c_str(),-1,nullptr,0)) return false;
    for (unsigned char c:result.id) if (c<32 || c==127) return false;
    std::filesystem::path root(path),relative(sub);
    if (!root.is_absolute() || relative.has_root_path()) return false;
    for (const auto& part:relative) if (part==L"..") return false;
    if (!relative.empty()) root/=relative;
    result.root=root.native();
    return result.root.size()<32768;
}

struct Pass {
    std::mutex lock;
    Sources selected;
    DWORD collecting{};
    bool ready{},invalid{};
    void begin() {
        std::lock_guard guard(lock);
        invalid=collecting!=0;
        collecting=GetCurrentThreadId();
        selected.clear();
        ready=false;
    }
    void add(const Byte* mod,Log report) {
        std::lock_guard guard(lock);
        if (!collecting || invalid) return;
        if (collecting!=GetCurrentThreadId()) { invalid=true; return; }
        Source item;
        bool skipped=false;
        if (!capture(mod,item,report,&skipped)) {
            if (!skipped) { invalid=true; report("enums.xml: could not read selected mod source"); }
            return;
        }
        selected.push_back(std::move(item));
    }
    void finish() {
        std::lock_guard guard(lock);
        ready=!invalid && collecting==GetCurrentThreadId();
        collecting=0;
    }
    bool take(Sources& out) {
        std::lock_guard guard(lock);
        if (!ready || collecting) return false;
        ready=false;
        out=std::move(selected);
        return true;
    }
};
inline Pass pass;
inline std::atomic<bool> enabled{false};
inline std::atomic_flag running{};
struct Request {
    const Sources& sources;
    const Plan& plan;
    std::array<NmbEnumAddition,unique_types::maxCount> rows{};
    uint32_t size{};
    bool submitted{},invalid{};
};
inline thread_local Request* current{};
inline int __cdecl source(uint32_t index,char* id,uint32_t bytes,wchar_t* root,uint32_t chars) {
    if (!current || !id || !root || index>=current->sources.size()) return 0;
    const auto& row=current->sources[index];
    if (row.id.size()>=bytes || row.root.size()>=chars) return 0;
    memcpy(id,row.id.c_str(),row.id.size()+1);
    memcpy(root,row.root.c_str(),(row.root.size()+1)*sizeof(wchar_t));
    return 1;
}
inline int __cdecl entry(uint32_t index,NmbEnumAddition* out) {
    if (!current || !out || index>=current->plan.count) return 0;
    const auto& table=*current->plan.table;
    const char* text{};
    if (!read(&table.text[index],&text,sizeof text) || !text) return 0;
    for (size_t n=0;;++n) {
        if (n==sizeof out->name || !read(text+n,out->name+n,1)) return 0;
        if (!out->name[n]) break;
    }
    out->id=table.id[index];
    return 1;
}
inline int __cdecl submit(const NmbEnumAddition* rows,uint32_t count) {
    if(!current) return 0;
    auto& r=*current;
    if (r.submitted || count>unsigned(unique_types::maxCount-r.plan.count) ||
        (count && (!rows || !read(rows,r.rows.data(),count*sizeof(*rows))))) {
        r.invalid=true;
        return 0;
    }
    r.size=count;
    r.submitted=true;
    return 1;
}

inline void publish(Sources& selected,Plan& plan,uintptr_t registry) noexcept {
    if(!plan.matches() || !unique_types::registryMatches(plan.base,plan.l,registry)) { logLine("enum source table integrity check failed"); return; }
    Request request{selected,plan};
    const NmbEnumSources payload{sizeof(NmbEnumSources),NMB_ENUM_SOURCES_VERSION,
        static_cast<uint32_t>(selected.size()),plan.count,unique_types::maxCount,source,entry,submit};
    current=&request;
    const bool clean=dispatch(NMB_CAP_ENUM_SOURCES,&payload,sizeof payload);
    current=nullptr;
    if (!clean || request.invalid || !request.submitted) {
        logLine("enum source proposal rejected or absent");
        return;
    }
    if (!request.size) {
        logLine(plan.matches() ? "enum sources verified, no new entries" : "enum table integrity failed");
        return;
    }
    unique_types::Addition tail[unique_types::maxCount]{};
    for (unsigned i=0;i<request.size;++i) tail[i]={request.rows[i].name,request.rows[i].id};
    if (!plan.extend({tail,request.size},registry)) {
        if(!plan.restored) enabled.store(false);
        logLine(plan.restored ? "enum extension failed preflight or rolled back" :
            "enum extension integrity failure, further requests disabled, restart required");
        return;
    }
    module_parent::typeCount.store(plan.count,std::memory_order_release);
    logLine("enum sources published before modded ToolOne worker");
}

// Separate the signed-in loader thread from the cache worker. The second
// sort only closes collection. Its contents are never imported.
inline void (*sortOriginal)(void*,void*){};
inline unsigned char (*filterOriginal)(Byte*,void*,void*){};

inline Byte* image{};

inline void sortHook(void* self,void* output) {
    auto ret=reinterpret_cast<uintptr_t>(_ReturnAddress())-reinterpret_cast<uintptr_t>(image);
    sortOriginal(self,output);
    auto error=GetLastError();
    if (enabled.load()) {
        try {
            if (ret==0xa65da) {
                pass.begin();
            } else if (ret==0xa6b56) {
                // All selected sources are known before the loader schedules
                // the reload. Never delay the null-registry handoff itself.
                pass.finish();
                Sources selected;
                uintptr_t registry{};
                if (pass.take(selected) && installed && installed->written && installed->restored &&
                    read(image+installed->l.registry,&registry,sizeof registry) && registry &&
                    !running.test_and_set()) {
                    publish(selected,*installed,registry);
                    running.clear();
                }
            }
        } catch (...) { enabled=false; logLine("enum source collection disabled after exception"); }
    }
    SetLastError(error);
}
inline unsigned char filterHook(Byte* mod,void* a,void* b) {
    const bool final=_ReturnAddress()==image+0xa3b81;
    const auto result=filterOriginal(mod,a,b);
    auto error=GetLastError();
    if (final && result && enabled.load()) {
        try { pass.add(mod,logLine); }
        catch (...) { enabled=false; logLine("enum source collection failed"); }
    }
    SetLastError(error);
    return result;
}
inline std::array<HookSpec,2> sites{};
inline std::array<unsigned,2> targets(bool steam) {
    return {steam ? 0x172160u : 0x1711e0u,0xb7400u};
}
inline bool direct(Byte* base,unsigned caller,unsigned target) {
    Byte code[5]{};
    if (!read(base+caller,code,sizeof code) || code[0]!=0xe8) return false;
    int32_t rel{};
    memcpy(&rel,code+1,4);
    return int64_t(caller)+5+rel==target;
}
inline bool prepare(const char*,bool steam,Byte* base) {
    auto [sort,filter]=targets(steam);
    const unsigned cache=steam ? 0x203b760u : 0x2037db0u;
    const unsigned reload=steam ? 0xa67eff : 0xa645af;
    constexpr Byte sortBytes[]{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x48,0x89,0x7c,0x24,0x20,0x55};
    constexpr Byte filterBytes[]{0x4c,0x8b,0xdc,0x4d,0x89,0x43,0x18,0x49,0x89,0x53,0x10,0x53,0x55,0x56,0x57,0x41};
    constexpr Byte cacheBytes[]{0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xec,0x60,0x48};
    if (!base || !matches_bytes(base+sort,sortBytes) || !matches_bytes(base+filter,filterBytes) ||
        !matches_bytes(base+cache,cacheBytes) || !direct(base,0xa65d5,sort) || !direct(base,0xa6b51,sort) ||
        !direct(base,0xa3b7c,filter) || !direct(base,reload,cache) ||
        !direct(base,0xa6a85,0xa3ac0) || !unique_types::early(base,unique_types::layout(steam))) return false;
    image=base;

    sites={{{"enum.loader.sort",base+sort,reinterpret_cast<void*>(&sortHook),reinterpret_cast<void**>(&sortOriginal)},
            {"enum.loader.filter",base+filter,reinterpret_cast<void*>(&filterHook),reinterpret_cast<void**>(&filterOriginal)}}};
    return true;
}
inline std::span<const HookSpec> hooks(const char*) noexcept { return sites; }
} // namespace nmb::enum_sources
