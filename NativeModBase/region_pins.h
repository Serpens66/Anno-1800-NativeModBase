#pragma once
#include "enum_archive_live.h"
#include <optional>

namespace nmb::region {
namespace archive=enum_archive::live;

// Independent projections of the asset enumeration and of the completed
// ordinal index. Insertion drops repeated ordinals, so the latter alone
// cannot prove that a GUID belongs to one extra region.
struct RegionAsset {
    uint32_t guid;
    uint16_t ordinal;
    bool operator==(const RegionAsset&) const = default;
};
struct RegionName {
    uint16_t ordinal;
    std::string owner,name;
};
// The raw getter alone cannot distinguish an unmatched account from
// the real player in slot zero. Require a positive list match as well.
inline std::optional<uint16_t> verifiedPeer(uint16_t raw,std::optional<uint16_t> matched) {
    if (!matched || raw!=*matched || raw>=16) return std::nullopt;
    return raw;
}
struct PinChange {
    std::optional<uint16_t> peer;
    int32_t slot;
    uint8_t left;
    uint32_t building;
    uint8_t chain;
    uint32_t operation{};
    uint64_t position{};
};
enum class PinResult { Vanilla, Rejected, Updated };

class PinRoutes {
    enum_archive::Lease directory_;
    std::vector<RegionAsset> assets_,index_;
    std::vector<RegionName> names_;

    template<class Predicate>
    static bool unique(const std::vector<RegionAsset>& list,RegionAsset target,Predicate overlaps) {
        size_t matches=0;
        for (auto row:list) if (overlaps(row)) {
            if (row!=target || ++matches>1) return false;
        }
        return matches==1;
    }
public:
    // Only accept copied values from one resolved world. The caller must
    // retire this projection when the underlying registry is rebuilt.
    PinRoutes(enum_archive::Lease directory,std::span<const RegionAsset> assets,
              std::span<const RegionAsset> index,std::span<const RegionName> names)
        : directory_(std::move(directory)),assets_(assets.begin(),assets.end()),
          index_(index.begin(),index.end()),names_(names.begin(),names.end()) {}

private:
    PinResult identify(const archive::ArchiveView& view,RegionAsset session,std::optional<uint16_t> peer,
                       NmbEnumPin& pin) const noexcept {
        // Keep ordinary Vanilla fallback behavior unless an extra region
        // claims the same GUID. Never forward a known extra ordinal.
        auto conflicts=[&](auto row) { return row.guid==session.guid || row.ordinal==session.ordinal; };
        if (session.ordinal<8) {
            for (auto row:index_) if (row.guid==session.guid && row.ordinal>=8) return PinResult::Rejected;
            for (auto row:assets_) if (row.guid==session.guid && row.ordinal>=8) return PinResult::Rejected;
            return PinResult::Vanilla;
        }
        if (!peer || *peer>=16 || !directory_ || view.directory!=directory_ || !session.guid || session.ordinal>=32 ||
            !unique(assets_,session,conflicts) || !unique(index_,session,conflicts)) return PinResult::Rejected;
        const RegionName* binding=nullptr;
        for (const auto& row:names_) if (row.ordinal==session.ordinal) {
            if (binding) return PinResult::Rejected;
            binding=&row;
        }
        const bool fixed=archive::fixedSessions(*directory_);
        if (!binding || binding->owner.empty()!=fixed || binding->owner.size()>=sizeof pin.owner ||
            binding->name.empty() || binding->name.size()>=sizeof pin.name ||
            binding->owner.find('\0')!=std::string::npos || binding->name.find('\0')!=std::string::npos)
            return PinResult::Rejected;
        // A stale list can still contain two valid names at switched ordinals.
        // Match the session to the published asset prefix before dispatch.
        const auto* expected=directory_->regions?directory_->regions->editable(session.ordinal):nullptr;
        if (!expected || binding->owner!=expected->owner ||
            (fixed ? binding->name!=expected->name : !unique_types::sameName(binding->name.c_str(),expected->name)))
            return PinResult::Rejected;
        for (const auto& row:names_) if (&row!=binding &&
            unique_types::sameName(row.name.c_str(),binding->name.c_str())) return PinResult::Rejected;
        std::memcpy(pin.owner,binding->owner.data(),binding->owner.size());
        std::memcpy(pin.name,binding->name.data(),binding->name.size());
        pin.peer=*peer;
        return PinResult::Updated;
    }
public:
    // The load pass has no displayed session. Require the same unique
    // asset and index entry as a UI request before considering a saved row.
    bool restorable(uint16_t ordinal) const noexcept {
        if (!directory_ || ordinal<8 || ordinal>=32 || !archive::fixedSessions(*directory_)) return false;
        archive::ArchiveView view{};
        view.directory=directory_;
        NmbEnumPin pin{};
        for (auto row:index_) if (row.ordinal==ordinal)
            return identify(view,row,uint16_t{0},pin)==PinResult::Updated;
        return false;
    }
    bool vanilla(const archive::ArchiveView& view,RegionAsset session) const noexcept {
        NmbEnumPin unused{};
        return view.directory==directory_ && session.ordinal<8 &&
            identify(view,session,{},unused)==PinResult::Vanilla;
    }
    PinResult open(const archive::ArchiveView& view,RegionAsset session,std::optional<uint16_t> peer,
                   const archive::MenuSeed& seed,archive::MenuValues& output,
                   enum_sources::Dispatch dispatch) const noexcept {
        NmbEnumPin pin{};
        auto route=identify(view,session,peer,pin);
        if (route!=PinResult::Updated) return route;
        return archive::openMenu(view,pin,seed,output,dispatch)?PinResult::Updated:PinResult::Rejected;
    }
    PinResult apply(const archive::ArchiveView& view,RegionAsset session,PinChange change,
                    enum_sources::Dispatch dispatch) const noexcept {
        NmbEnumPin pin{};
        auto route=identify(view,session,change.peer,pin);
        if (route!=PinResult::Updated) return route;
        pin.index=change.slot;
        pin.left=change.left!=0;
        pin.building=change.building;
        pin.production_chain=change.chain;
        if (change.operation)
            return archive::editWheel(view,{pin,change.operation,0,change.position},dispatch)
                ? PinResult::Updated : PinResult::Rejected;
        return !change.position && archive::editPin(view,pin,dispatch) ? PinResult::Updated : PinResult::Rejected;
    }
};
}
