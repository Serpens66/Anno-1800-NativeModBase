#pragma once
#include "quest_owner.h"
#include "unique_types.h"

// The binding is at +5A0 / +5BD in PHXWI 1174aba6-24df-
// 45ce-bde4-bbae46abed11: QTSidequesListBase (24CFC0B4) -> DataSource
// (30000001). VisibleItemCount (374A4E11) is 99 at +3BF.
// SHA256 4b6380f15382237733cbf35e694f83cbaa003b6fd2be600ed25a061f1db52ef0.
namespace nmb::quests::visibility {
using owner::Byte;
inline unsigned (*visible)(Byte*){};
inline Byte* code{};
inline Byte* sideArray{};

inline void bind(Byte* base,bool steam) noexcept {
    code=base+(steam?0x38e0:0);
    sideArray=base+(steam?0x5358240:0x5354790);
}

inline bool trackerList(Byte* self) noexcept {
    // The getter is shared with unrelated properties including
    // FocusedIndexStorageGood. Check the concrete Phoenix list dispatch
    // before inspecting any model fields. An unbound list stays untouched.
    using unique_types::read;
    Byte* table{};
    Byte* dispatch[4]{};
    if (!read(self,&table,sizeof table) || !table ||
        !read(table+0xe0,dispatch,sizeof dispatch) ||
        dispatch[0]!=code+0x4188570 || dispatch[2]!=code+0x4187c20 ||
        dispatch[3]!=code+0x28e4eb0) return false;

    // 411E8A0 obtains the current DataSource from this pair. No callbacks
    // or writes in the getter. A type-specific vtable distinguishes the
    // tracker side array from campaign rows, quest buttons and other lists.
    Byte *model{},*source{},*type{},*check{};
    return read(self+anno1800::game::QuestPhoenixList::model.offset,&model,sizeof model) && model &&
        read(model+anno1800::game::QuestPhoenixModel::dataSource.offset,&source,sizeof source) && source &&
        read(source,&type,sizeof type) && type==sideArray &&
        read(model+anno1800::game::QuestPhoenixModel::dataSource.offset,&check,sizeof check) && check==source;
}

inline unsigned onVisible(Byte* self) {
    auto original=visible(self);
    if (original!=99 || !owner::enabled.load(std::memory_order_acquire)) return original;
    owner::Preserve error;
    return trackerList(self)?owner::trackers-1:original;
}
} // namespace nmb::quests::visibility
