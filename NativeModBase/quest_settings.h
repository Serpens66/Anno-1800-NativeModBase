#pragma once
#include "quest_owner.h"

namespace nmb::quests::settings {
using owner::Byte;
using owner::Id;
inline constexpr unsigned count=owner::tracker.count;
inline constexpr unsigned bytes=(count+7)/8;
static_assert(count==116 && bytes==15 && owner::tracker.firstOrdinal==11);

// The profile owner supplies synchronous access to the current peer.
// Bit zero is Mod1. A set bit means minimized, the inverse of ListIsOpenRW.
inline bool (*load)(Byte*){};
inline bool (*save)(unsigned,bool){};
inline void (*click)(Byte*,Byte*){},(*restore)(Byte*){};
inline Byte* (*row)(Byte*,Id){};
inline Byte (*isOpen)(Byte*){};
inline void (*setOpen)(Byte*,Byte){};

inline void bind(Byte* base,bool steam) noexcept {
    auto scene=base+(steam?0x38e0:0);
    row=reinterpret_cast<decltype(row)>(scene+0x260a130);
    isOpen=reinterpret_cast<decltype(isOpen)>(base+(steam?0x24334e0:0x242fb30));
    setOpen=reinterpret_cast<decltype(setOpen)>(scene+0x292ee80);
}

// A setter may dispatch the row callback synchronously. Keep only the
// recursion flag per thread. Never retain a scene, row or peer after return.
inline thread_local bool updating{};
struct Update {
    Update() noexcept { updating=true; }
    ~Update() { updating=false; }
};
inline Byte* extra(Byte* scene,unsigned slot) {
    return row(scene,static_cast<Id>(owner::tracker.firstOrdinal+slot));
}
inline void onClick(Byte* scene,Byte* item) {
    // The audited count operand limits the original search to categories
    // 1..10. Otherwise categories 11..16 overwrite Optional (9).
    click(scene,item);
    if (!owner::enabled.load(std::memory_order_acquire) || updating ||
        !scene || !item || !save) return;
    owner::Preserve error;
    Update guard;
    for (unsigned slot=0;slot<count;++slot) {
        if (extra(scene,slot)!=item) continue;
        save(slot,!isOpen(item));
        return;
    }
}
inline std::atomic_bool pending{};
inline void (*refresh)(Byte*,Id){};
inline void apply(Byte* scene) {
    owner::Preserve error;
    Byte bits[bytes]{};
    if (!load(bits)) return;
    pending.store(false,std::memory_order_release);
    for (unsigned slot=0;slot<count;++slot) {
        auto item=extra(scene,slot);
        if (!item) continue;
        const Byte open=(bits[slot/8] & (1u<<(slot%8)))==0;
        if (isOpen(item)!=open) setOpen(item,open);
    }
}
inline void onRestore(Byte* scene) {
    if (!owner::enabled.load(std::memory_order_acquire) || updating || !scene || !load)
        return restore(scene);
    Update guard;
    restore(scene);
    // The settings event can precede publication of the loaded world.
    // Retry from a live scene, never from a saved widget pointer.
    pending.store(true,std::memory_order_release);
    apply(scene);
}
inline void onRefresh(Byte* scene,Id category) {
    refresh(scene,category);
    if (category!=owner::tracker.firstOrdinal || !pending.load(std::memory_order_acquire) ||
        !scene || !load || updating || !owner::enabled.load(std::memory_order_acquire)) return;
    Update guard;
    apply(scene);
}
} // namespace nmb::quests::settings
