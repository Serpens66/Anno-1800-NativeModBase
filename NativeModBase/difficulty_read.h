#pragma once
#include "difficulty_api.h"
#include "enum_archive_live.h"

// Direct active-setup WORD fields. ThirdParty and DifficultyPreset are special.
namespace c2 {
inline constexpr uint8_t stockOffsets[33]={
    0x10, 0x12, 0x14, 0x16, 0x18, 0x1a, 0x1c, 0x1e, 0x20, 0x22, 0, 0x24, 0x26, 0x28, 0x2a, 0x2c, 0x2e, 0x30, 0x32, 0x34, 0x36, 0x38, 0x70, 0x72, 0x74, 0x76, 0x78, 0x7a, 0x7c, 0x7e, 0, 0x3a, 0x80
};
}
namespace nmb::enum_archive::live {
inline bool readDifficulty(int ordinal,uint64_t& generation,int& isNew,int& choice) {
    namespace m=nmb::slot_ore::mode;
    namespace l=anno1800::game;
    if (ordinal < -1 || ordinal>=99 || !enabled()) return false;
    auto view=currentArchive();
    if (!view.directory || !view.directory->difficulty || !view.key.generation || !view.key.selected || !view.key.manager) return false;
    const auto request=m::singlePlayer();
    if (request.id!=view.key.generation || request.stamp.setup<=8 || request.stamp.meta<=8 ||
        reinterpret_cast<void*>(request.stamp.meta-8)!=view.key.manager) return false;
    uintptr_t gameOwner{},setup{},table{};
    uint32_t teardown{},state{};
    uint8_t ready{},fresh{};
    const auto valid=[&] {
        if (!m::scalar(reinterpret_cast<uintptr_t>(image),steam?0x62bc250:0x62b6f70,gameOwner) ||
            gameOwner<=8 || gameOwner>UINTPTR_MAX-0x190) return false;
        const auto loader=gameOwner+0x190;
        return reinterpret_cast<void*>(loader)==view.key.loader &&
            m::scalar(loader,l::MetaGameLoader::teardown.offset,teardown) && !teardown &&
            m::scalar(loader,l::MetaGameLoader::state.offset,state) && !state &&
            m::scalar(loader,l::MetaGameLoader::ready.offset,ready) && !ready &&
            m::scalar(loader,l::MetaGameLoader::missingOptional.offset,fresh) && fresh<=1 &&
            bool(fresh)==(request.path==m::Path::Fresh) &&
            identify(reinterpret_cast<void*>(loader))==view.key &&
            stillActive(view.key,view.directory,view.directory->receipt);
    };
    if (!valid() || !m::scalar(request.stamp.setup-8,0x38,setup) || !setup ||
        !m::scalar(setup,0,table) || table!=reinterpret_cast<uintptr_t>(image)+(steam?0x52db2f0:0x52d7d50)) return false;
    int16_t value{};
    if (ordinal>=33) {
        value=(*view.directory->difficulty)[ordinal-33];
        if (value<0) return false;
    } else if (ordinal>=0 && (!c2::stockOffsets[ordinal] ||
        !m::scalar(setup,c2::stockOffsets[ordinal],value) || value<0)) return false;
    uintptr_t after{};
    if (!valid() || !m::scalar(request.stamp.setup-8,0x38,after) || after!=setup) return false;
    generation=request.id;
    isNew=fresh;
    choice=ordinal==-1?-1:value;
    return true;
}
}

namespace nmb::difficulty::provider {
inline const nmb::Group* receiver{};
inline int __cdecl query(int32_t ordinal,NmbDifficultyResult* out) noexcept {
    const auto error=GetLastError();
    int ok=0;
    try {
        NmbDifficultyResult value{};
        if (out && delivery_active() && receiver && receiver->active() &&
            enum_archive::live::readDifficulty(ordinal,value.generation,value.fresh,value.selection)) {
            *out=value;
            ok=1;
        }
    } catch (...) {}
    SetLastError(error);
    return ok;
}
inline constexpr NmbDifficultyApiV1 table{sizeof(NmbDifficultyApiV1),NMB_DIFFICULTY_VERSION,query};
}
