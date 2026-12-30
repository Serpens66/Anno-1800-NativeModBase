#pragma once

// Included by the private property hook group after its selection adapters.
namespace nmb::region::property_hooks::selection {
extern "C" {
    void CheckPinRow();
    inline void (*PinRowOriginal)(){};
    inline Byte* PinRowEnd{};
}
inline void (*editPin)(Byte*,int,Byte,uint32_t,Byte){};
inline void (*dropPin)(Byte*,void*){};
struct BarRange {const NmbMenuButton *first,*last,*end;};
inline void (*paintSide)(void*,void*,const BarRange*,uintptr_t){};
static_assert(sizeof(NmbMenuButton)==8 && offsetof(NmbMenuButton,production_chain)==4);

// The drop handler calls the writer twice. A failed first write must
// never authorize the second, even when a nested drop has succeeded.
struct DropFrame {
    inline static thread_local DropFrame* top{};
    DropFrame* previous=std::exchange(top,this);
    Byte* widget{};
    RegionAsset region{};
    std::optional<uint16_t> peer;
    enum_archive::Lease world;
    decltype(archive::ArchiveView::snapshot) revision;
    RewardPass::Ticket ticket;
    int slot{};
    bool left{},stock{},accepted{};
    ~DropFrame(){top=previous;}
};
inline void DropPin(Byte* widget,void* event) {
    DropFrame frame;
    frame.widget=widget;
    dropPin(widget,event);
}

template<class Live>
struct SavedMenuSource {
    Live& live;
    const PinRoutes& routes;
    const menu::Rows& sides;
    const menu::Rows& ring;
    bool get(uint32_t ordinal,archive::RestoreButtons& out) const {
        if (!routes.restorable(static_cast<uint16_t>(ordinal))) return false;
        out.slots=ring.buttons(ordinal,0);
        out.sizes[0]=uint32_t(out.slots.size());
        for (unsigned i=0;i<2;++i) {
            if (!live()) return false;
            auto pins=sides.buttons(ordinal,i);
            out.sizes[i+1]=uint32_t(pins.size());
            out.slots.insert(out.slots.end(),pins.begin(),pins.end());
        }
        return true;
    }
    int valid(uint32_t guid) const {
        // Loss of the registry must never look like a removed building.
        using Lookup=void*(*)(void*,uint32_t);
        using Property=const void*(*)(void*);
        const auto& layout=steam?buildings::steam:buildings::ubisoft;
        auto registry=children::read<Byte*>(image,layout.registry);
        if (!registry) return -1;
        auto table=children::read<const Byte*>(registry,0);
        if (!table) return -1;
        auto lookup=children::read<Lookup>(table,anno1800::game::RegionBuildingRegistryTable::lookup.offset);
        if (!lookup) return -1;
        auto asset=lookup(registry,guid);
        if (!live()) return -1;
        return asset && reinterpret_cast<Property>(image+layout.standard)(asset)?1:0;
    }
};

inline bool restoreMenus(enum_archive::Lease& directory,const enum_archive::mode::Epoch& epoch) noexcept try {
    RewardPass::NativeError error;
    if (!directory || !archive::fixedSessions(*directory) || epoch.path!=enum_archive::mode::Path::Saved ||
        !epoch.id || epoch.id!=directory->generation || !image || !pinGameplay) return false;
    auto pass=current();
    auto ticket=pass?pinGameplay(pass):RewardPass::Ticket{};
    auto catalog=enum_sources::publishedCatalog();
    if (!ticket || !catalog || !catalog->fixed || catalog->menuModule!=directory->recordOwner ||
        !directory->menuRegistry) return false;
    auto bound=[&] {
        auto now=enum_archive::mode::singlePlayer();
        return now.id==epoch.id && now.path==epoch.path && now.stamp==epoch.stamp &&
            current()==pass && pinGameplay(pass)==ticket && enum_sources::installed &&
            enum_sources::installed->base==image && enum_sources::selectionActive(directory->receipt) &&
            enum_sources::publishedCatalog()==catalog &&
            unique_types::registryMatches(image,enum_sources::installed->l,directory->menuRegistry);
    };
    if (!bound()) return false;
    auto routes=collectMenuRoutes(directory,bound);
    if (!routes || !bound()) return false;
    sessions::Sessions assets(image,steam?sessions::steamLayout:sessions::ubisoftLayout);
    auto bar=assets.constructionMenu();
    if (!bound()) return false;
    auto wheel=assets.rightClickMenu();
    if (!bound()) return false;
    if (!bar || !wheel) return true;
    auto sides=ticket->bar.pin(bar);
    auto ring=ticket->wheel.pin(wheel);
    if (!sides || !ring) return false;
    auto live=[&]{return bound() && ticket->bar.pin(bar)==sides && ticket->wheel.pin(wheel)==ring;};
    SavedMenuSource<decltype(live)> source{live,*routes,*sides,*ring};
    return archive::MenuRestore<decltype(source)>{source}.stage(directory,enum_sources::dispatch);
} catch (...) { return false; }

inline bool openButtons(const archive::ArchiveView& view,const PinRoutes& routes,RegionAsset region,
                        uint16_t peer,archive::MenuValues& out) {
    if (routes.open(view,region,peer,{},out,enum_sources::dispatch)==PinResult::Updated) return true;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket) return false;
    sessions::Sessions assets(image,steam?sessions::steamLayout:sessions::ubisoftLayout);
    auto bar=assets.constructionMenu();
    if (!bar || pinGameplay(pass)!=ticket) return false;
    auto sides=ticket->bar.pin(bar);
    if (!sides) return false;
    auto wheel=assets.rightClickMenu();
    if (pinGameplay(pass)!=ticket) return false;
    auto ring=wheel?ticket->wheel.pin(wheel):nullptr;
    if (wheel && !ring) return false;
    auto buttons=ring?ring->buttons(region.ordinal,0):std::vector<NmbMenuButton>{};
    auto left=sides->buttons(region.ordinal,0),right=sides->buttons(region.ordinal,1);
    archive::MenuSeed seed{NMB_MENU_DEFAULTS,uint32_t(buttons.size()),uint32_t(left.size()),
                           uint32_t(right.size()),{},nullptr};
    buttons.insert(buttons.end(),left.begin(),left.end());
    buttons.insert(buttons.end(),right.begin(),right.end());
    seed.slots=buttons;
    if (pinGameplay(pass)!=ticket || ticket->bar.pin(bar)!=sides ||
        (wheel && ticket->wheel.pin(wheel)!=ring)) return false;
    return routes.open(view,region,peer,seed,out,enum_sources::dispatch)==PinResult::Updated;
}

inline bool hasRegions(const archive::ArchiveView& view) {
    return view.directory && view.directory->regions && view.directory->regions->registered;
}
inline void PaintSide(void* self,void* target,const BarRange* stock,uintptr_t opaque) {
    auto caller=_ReturnAddress();
    bool left=caller==image+(steam?0x185e9590:0x791c0c3);
    if (!left && caller!=image+(steam?0x185e95ad:0x791c0e0))
        return paintSide(self,target,stock,opaque);
    archive::MenuValues values;
    BarRange selected{};
    const BarRange* rows=&selected;
    {
        RewardPass::NativeError error;
        auto view=archive::currentArchive();
        auto region=hasRegions(view)?displayedRegion():std::optional<RegionAsset>{};
        if (!hasRegions(view)) {
            rows=stock;
        } else if (region && region->ordinal<8) {
            auto routes=menuRoutes(view.directory);
            if (routes && routes->vanilla(view,*region)) rows=stock;
        } else if (region) {
            try {
                auto peer=menuPeer();
                auto routes=menuRoutes(view.directory);
                if (peer && routes && openButtons(view,*routes,*region,*peer,values)) {
                    auto first=values.slots.data()+9+(left?0:values.left);
                    auto last=first+(left?values.left:values.right);
                    selected={first,last,last};
                }
            } catch (const std::bad_alloc&) {
            } catch (const std::length_error&) {}
        }
    }
    // The painter only reads the range and its two scalar fields. Keep
    // this copy alive across the movie's callbacks and nested refreshes.
    paintSide(self,target,rows,opaque);
}

inline void EditPin(Byte* widget,int slot,Byte left,uint32_t guid,Byte chain) {
    auto caller=_ReturnAddress();
    bool target=caller==image+(steam?0x24aeb2f:0x24ab1bf);
    bool source=caller==image+(steam?0x24aeb68:0x24ab1f8);
    auto frame=DropFrame::top;
    if ((target || source) && (!frame || frame->widget!=widget)) return;
    bool vanilla=false;
    {
        RewardPass::NativeError error;
        auto view=archive::currentArchive();
        auto region=hasRegions(view)?displayedRegion():std::optional<RegionAsset>{};
        if (hasRegions(view) && !region) return;
        vanilla=!region || region->ordinal<8;
        if (source && (!frame->accepted || frame->stock!=vanilla || frame->world!=view.directory ||
            frame->region!=region.value_or(RegionAsset{}))) return;
        if (vanilla && region) {
            auto routes=menuRoutes(view.directory);
            if (!routes || !routes->vanilla(view,*region)) return;
        }
        if (!vanilla) {
            if (source && frame->revision!=view.snapshot) return;
            auto pass=current();
            auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
            auto peer=menuPeer();
            if (!ticket || !peer || (source && (frame->peer!=peer || frame->ticket!=ticket ||
                (frame->slot==slot && frame->left==bool(left))))) return;
            auto routes=menuRoutes(view.directory);
            if (!routes || pinGameplay(pass)!=ticket || routes->apply(view,*region,
                {peer,slot,left,guid,chain},enum_sources::dispatch)!=PinResult::Updated) return;
            if (target) {
                frame->peer=peer;
                frame->ticket=ticket;
                frame->revision=archive::currentArchive().snapshot;
            }
        }
        if (target) {
            frame->world=view.directory;
            frame->region=region.value_or(RegionAsset{});
            frame->stock=vanilla;
            // Stock calls retain the game's own two-step behavior.
            // Only extra rows have a confirmed revision before refresh.
            frame->accepted=true;
            frame->slot=slot;
            frame->left=bool(left);
        }
    }
    if (vanilla) return editPin(widget,slot,left,guid,chain);
    // Only the private single-player path is enabled. Its own event is
    // ignored by the receiving peer. Refresh the local lists directly.
    reinterpret_cast<void(*)(Byte*)>(image+(steam?0x24adba0:0x24aa230))(widget);
}
}
