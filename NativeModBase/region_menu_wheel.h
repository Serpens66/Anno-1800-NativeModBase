#pragma once

// Included by the trial property group after region_menu_actions.h.
namespace nmb::region::property_hooks::selection {
extern "C" {
    void SelectWheelButtons();
    void CheckWheelIndex();
    void LoadWheelLocation();
    void StoreWheelLocation();
    void StoreWheelButton();
    inline void (*WheelButtonsOriginal)(){},(*WheelIndexOriginal)(){},(*WheelLoadOriginal)(){},
                (*WheelStoreOriginal)(){},(*WheelEditOriginal)(){};
    inline Byte *WheelButtonsContinue{},*WheelCenter{},*WheelApplyLocation{},*WheelSkipLocation{},
                *WheelLocationDone{},*WheelButtonDone{};
}

struct WheelOwner {
    enum_archive::Lease world;
    RewardPass::Ticket ticket;
    RegionAsset region{};
    std::optional<uint16_t> peer;
    bool stock{};
    bool bind() {
        auto view=archive::currentArchive();
        world=view.directory;
        if (!hasRegions(view)) {stock=true;return true;}
        auto pass=current();
        ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
        auto selected=displayedRegion();
        if (!ticket || !selected) return false;
        region=*selected;
        if (region.ordinal<8) {
            auto routes=menuRoutes(world);
            stock=routes && routes->vanilla(view,region);
            return stock;
        }
        peer=menuPeer();
        return peer.has_value();
    }
    bool currentOwner() const {
        auto pass=current();
        return pass && pinGameplay && pinGameplay(pass)==ticket && peer && menuPeer()==peer &&
               displayedRegion()==region && archive::currentArchive().directory==world;
    }
    bool read(archive::MenuValues& out) const {
        try {
            auto routes=menuRoutes(world);
            return routes && currentOwner() &&
                openButtons(archive::currentArchive(),*routes,region,*peer,out) && currentOwner();
        } catch (const std::bad_alloc&) {
        } catch (const std::length_error&) {}
        return false;
    }
    bool write(PinChange change) const {
        auto routes=menuRoutes(world);
        if (!routes || !currentOwner()) return false;
        change.peer=peer;
        return routes->apply(archive::currentArchive(),region,change,enum_sources::dispatch)==PinResult::Updated;
    }
};

// The painter retains the base address for all nine callbacks. The lock
// action can reenter UI code between choosing a row and storing X/Y.
struct WheelFrame {
    inline static thread_local WheelFrame* top{};
    WheelFrame* previous=std::exchange(top,this);
    WheelOwner owner;
    archive::MenuValues values;
    ~WheelFrame(){top=previous;}
};
inline void (*drawWheel)(Byte*){},(*lockWheel)(Byte*){};
inline void wheelCall(Byte* widget,void (*call)(Byte*)) {
    RewardPass::NativeError error;
    WheelFrame frame;
    if (!frame.owner.bind()) return;
    if (!frame.owner.stock && !frame.owner.read(frame.values)) return;
    SetLastError(error.value);
    call(widget);
    error.value=GetLastError();
}
inline void DrawWheel(Byte* widget){wheelCall(widget,drawWheel);}
inline void LockWheel(Byte* widget){wheelCall(widget,lockWheel);}

extern "C" const NmbMenuButton* WheelButtons() noexcept {
    RewardPass::NativeError error;
    auto frame=WheelFrame::top;
    if (!frame || frame->owner.stock) return nullptr;
    return frame->values.slots.data();
}
extern "C" Byte WheelLocation(unsigned ordinal,uint64_t* out) {
    RewardPass::NativeError error;
    WheelOwner owner;
    if (!owner.bind()) return 2;
    if (owner.stock) return !owner.ticket || owner.region.ordinal==ordinal?0:2;
    archive::MenuValues values;
    if (owner.region.ordinal!=ordinal || !owner.read(values)) return 2;
    *out=values.position;
    return 1;
}
// Returning false skips the fixed-profile store on both success and
// rejection. The original code still refreshes the global lock indicator.
extern "C" Byte WriteWheelLocation(uint64_t position) {
    RewardPass::NativeError error;
    auto frame=WheelFrame::top;
    if (!frame) return 0;
    if (frame->owner.stock) return 1;
    frame->owner.write({{},0,0,0,0,NMB_WHEEL_POSITION,position});
    return 0;
}
extern "C" Byte WriteWheelButton(uint32_t guid,int index,uint32_t building,const Byte* slot) {
    RewardPass::NativeError error;
    if (index<0 || index>=9) return 0;
    WheelOwner owner;
    if (!owner.bind() || (owner.ticket && guid!=owner.region.guid)) return 0;
    // The stock instruction reads the widget again after the native lookups.
    int currentIndex;
    std::memcpy(&currentIndex,slot,sizeof currentIndex);
    if (currentIndex!=index) return 0;
    if (owner.stock) return 1;
    owner.write({{},index,0,building,0,NMB_WHEEL_BUTTON});
    return 0;
}
}
