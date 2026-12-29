#pragma once
#include "enum_archive.h"
#include "slot_ore_mode.h"

// A technical template reapplication at Start is distinct from choosing a
// mode. Re-selecting a mode need not open a new menu or apply a template.
namespace nmb::enum_archive::reset_notice {
namespace m=nmb::slot_ore::mode;
enum class Event { Constructed, ArchiveReset, TemplateApplied, ModeSelected, TemplateReapplied };
struct Notice {
    Event kind;
    uintptr_t pending; // identity only
    uint64_t previous,revision;
    unsigned asset;
    uintptr_t callerRva;
};
using Notify=void(*)(Notice) noexcept;
using Reset=void(*)(void*);
using Apply=uint8_t(*)(void*,uint32_t,uint8_t);
inline Reset originalReset{},originalMode{};
struct Sites {
    unsigned thunk,body,size,repeat;
    uint64_t bodyHash;
    std::array<unsigned,3> mode;
};
inline constexpr Sites ubi{0x2792e40,0x798bbf0,0x265,0x79a2dca,0x2e305ae172ca0711ULL,
                           {0x7989842,0x798acbb,0x2792be7}};
inline constexpr Sites steamSites{0x2796720,0x1865f870,0x26c,0x18681aac,0xf1664f3989548cf3ULL,
                                  {0x1865b1aa,0x1865e1f2,0x27964c7}};
inline constexpr std::array<unsigned,3> assets{140984,140985,9470};
inline Apply originalApply{};
inline Notify notify{};
inline uintptr_t imageBase{};
inline bool isSteam{};
inline std::array<HookSpec,3> plan{};
struct State { uintptr_t owner{},pending{}; uint64_t revision{}; };
inline bool current(State& s) noexcept {
    uintptr_t setup{},managerTable{},table{};
    uint8_t multi{};
    if (!notify || !delivery_active() || reinterpret_cast<uintptr_t>(m::image)!=imageBase ||
        !m::scalar(imageBase,m::sites.setup,setup) || setup<=8) return false;
    s.owner=setup-8;
    return m::scalar(s.owner,0,managerTable) && managerTable==imageBase+(isSteam?0x50be370:0x50bace0) &&
        m::scalar(s.owner,0x63,multi) && !multi && m::scalar(s.owner,0x58,s.pending) && s.pending &&
        m::scalar(s.pending,0,table) && table==imageBase+(isSteam?0x52db2f0:0x52d7d50) &&
        m::scalar(s.owner,0x70,s.revision);
}
inline void onReset(void* obj,uintptr_t pc) {
    originalReset(obj);
    auto error=GetLastError();
    const auto caller=pc-imageBase; const auto delta=isSteam?0x32f0u:0u;
    State after;
    if ((caller==0x33f615+delta || caller==0x345927+delta) &&
        current(after) && after.pending==reinterpret_cast<uintptr_t>(obj))
        notify({caller==0x33f615+delta?Event::Constructed:Event::ArchiveReset,
                after.pending,after.revision,after.revision,0,caller});
    SetLastError(error);
}
inline uint8_t onApply(void* owner,uint32_t asset,uint8_t flag,uintptr_t pc) {
    auto beforeError=GetLastError();
    State before,after;
    bool watch=(asset==140984 || asset==140985 || asset==9470 || asset==24764) &&
        current(before) && before.owner==reinterpret_cast<uintptr_t>(owner);
    SetLastError(beforeError);
    auto result=originalApply(owner,asset,flag);
    auto error=GetLastError();
    if (watch && result==1 && current(after) && after.owner==before.owner &&
        before.pending==after.pending && before.revision!=UINT64_MAX &&
        after.revision==before.revision+1)
    {
        const auto caller=pc-imageBase;
        bool repeat=caller==(isSteam?steamSites:ubi).repeat && asset!=24764 && flag==1;
        notify({repeat?Event::TemplateReapplied:Event::TemplateApplied,after.pending,
                before.revision,after.revision,asset,caller});
    }
    SetLastError(error);
    return result;
}
inline void onMode(void* view,uintptr_t pc) {
    originalMode(view);
    const auto caller=pc-imageBase;
    const auto& sites=isSteam?steamSites:ubi;
    for (size_t i=0;i<assets.size();++i) if (sites.mode[i]==caller) {
        auto error=GetLastError();
        State s;
        if (view && current(s))
            notify({Event::ModeSelected,s.pending,s.revision,s.revision,assets[i],caller});
        SetLastError(error);
        return;
    }
}
__declspec(noinline) inline void ModeHook(void* view) {
    onMode(view,reinterpret_cast<uintptr_t>(_ReturnAddress()));
}
__declspec(noinline) inline void ResetHook(void* obj) {
    onReset(obj,reinterpret_cast<uintptr_t>(_ReturnAddress()));
}
__declspec(noinline) inline uint8_t ApplyHook(void* owner,uint32_t asset,uint8_t flag) {
    return onApply(owner,asset,flag,reinterpret_cast<uintptr_t>(_ReturnAddress()));
}
inline bool prepare(unsigned char* base,bool steam,Notify listener) noexcept {
    if (!base || base!=reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr)) ||
        !listener || delivery_active()) return false;
    auto address=reinterpret_cast<uintptr_t>(base);
    if (imageBase && (address!=imageBase || listener!=notify || isSteam!=steam)) return false;
    auto matches=[&](unsigned rva,unsigned size,uint64_t expected) {
        unsigned char bytes[0x26c];
        if (size>sizeof bytes || !unique_types::read(base+rva,bytes,size)) return false;
        uint64_t value=14695981039346656037ULL;
        for (unsigned i=0;i<size;i++) value=(value^bytes[i])*1099511628211ULL;
        return value==expected;
    };
    // The display entry is one rel32 jump. Other callers only refresh the UI.
    const auto& sites=steam?steamSites:ubi;
    auto edge=[&](unsigned next,uint8_t op,unsigned dest) {
        unsigned char bytes[5];
        int32_t rel{};
        if (!unique_types::read(base+next-5,bytes,5) || bytes[0]!=op) return false;
        std::memcpy(&rel,bytes+1,4);
        return int64_t(next)+rel==dest;
    };
    if (!edge(sites.thunk+5,0xe9,sites.body) || !matches(sites.body,sites.size,sites.bodyHash)) return false;
    for (auto next:sites.mode) if (!edge(next,0xe8,sites.thunk)) return false;
    unsigned reset=steam?0x21d4e10:0x21d1460, apply=steam?0x343360:0x340070;
    uintptr_t slot{};
    if (!edge(sites.repeat,0xe8,apply) || !matches(reset,0x1d4,0xd8568a5f908bc525ULL) ||
        !matches(apply,0x21d,steam?0x8798200e82d591edULL:0xc1b430ece74e45e4ULL) ||
        !m::scalar(address,(steam?0x52db2f0:0x52d7d50)+0x18,slot) ||
        slot!=address+reset) return false;
    plan[0]={"enum.difficulty.notice.reset",base+reset,reinterpret_cast<void*>(ResetHook),reinterpret_cast<void**>(&originalReset),0,0x1d4};
    plan[1]={"enum.difficulty.notice.apply",base+apply,reinterpret_cast<void*>(ApplyHook),reinterpret_cast<void**>(&originalApply),0,0x21d};
    plan[2]={"enum.difficulty.notice.mode",base+sites.thunk,reinterpret_cast<void*>(ModeHook),reinterpret_cast<void**>(&originalMode),0,5};
    imageBase=address; isSteam=steam; notify=listener;
    return true;
}
inline std::span<const HookSpec> hooks() noexcept { return imageBase?std::span<const HookSpec>{plan}:std::span<const HookSpec>{}; }
}
