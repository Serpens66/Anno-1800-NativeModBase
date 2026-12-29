#pragma once
#include "region_reward_pass.h"
#include "item_allocation_hook_check.h"
#ifdef NMB_ENUM_REGION_TRIAL
#include "enum_archive_live.h"
#include "region_pins.h"
#include "region_building_cache.h"
#endif

namespace nmb::region::property_hooks {
using Byte=unsigned char;
using Guard=item_allocation::HookCheck;
using Phase=Guard::Phase;
using Provider=RewardPass*(*)() noexcept;
inline std::atomic<Provider> provider{};
inline Byte (*reader)(Byte*,Byte*){};
inline Byte* (*clone)(Byte*,void*){};
inline void* (*destroy)(Byte*,unsigned){};
inline RewardPass* current() noexcept {
    auto get=provider.load(std::memory_order_acquire);
    if (!get) return nullptr;
    auto error=GetLastError();
    auto result=get();
    SetLastError(error);
    return result;
}
inline Byte Read(Byte* p,Byte* xml) {
    auto pass=current();
    return pass?pass->readProperty(p,xml,reader):reader(p,xml);
}
inline Byte* Clone(Byte* p,void* owner) {
    auto pass=current();
    return pass?pass->cloneProperty(p,owner,clone):clone(p,owner);
}
inline void* Destroy(Byte* p,unsigned flags) {
    auto pass=current();
    return pass?pass->destroyProperty(p,flags,destroy):destroy(p,flags);
}

#ifdef NMB_ENUM_REGION_TRIAL
struct PrivateCursor {
    alignas(16) Byte local[0x140]{};
    void* stack[24]{};
    explicit PrivateCursor(const Byte* xml) {
        auto first=+stack,last=stack+24;
        memcpy(local+8,&first,8);
        memcpy(local+16,&first,8);
        memcpy(local+24,&last,8);
        memcpy(local+0x20,xml+0x20,8);
        memcpy(local+0x138,xml+0x20,8);
        local[0x91]=1;
    }
};

template<auto Member,size_t DestroyOffset=0,size_t CopyOffset=0>
struct ConfigField {
    inline static void (*decode)(Byte*,Byte*,Byte*){};
    inline static Byte* (*assign)(Byte*,Byte*){};
    inline static void (*destroy)(Byte*){};
    static RewardPass::Ticket active(RewardPass* pass) {
        if (!pass) return {};
        auto ticket=RewardPass::Dispatch::producer(*pass);
        if (!ticket || RewardPass::Load::regions(pass)!=&ticket->regions() ||
            pass->capture()!=ticket) return {};
        return ticket;
    }
    static RewardPass::Ticket invalidation(RewardPass* pass) {
        using Field=std::remove_reference_t<decltype(std::declval<RewardCatalog&>().*Member)>;
        if constexpr (std::is_same_v<Field,SpecialistCatalog> || std::is_same_v<Field,workforce::Catalog> ||
                      std::is_same_v<Field,happiness::Catalog> ||
                      std::is_same_v<Field,harbor::Catalog> || std::is_same_v<Field,overlay::Catalog> ||
                      std::is_same_v<Field,filters::Colors> || std::is_same_v<Field,lists::Catalog> || std::is_same_v<Field,filters::Catalog<false,4>> ||
                      std::is_same_v<Field,filters::Catalog<false>> || std::is_same_v<Field,filters::Catalog<true>> ||
                      std::is_same_v<Field,festivals::Catalog> || std::is_same_v<Field,incidents::Catalog> ||
                      std::is_same_v<Field,general::Catalog> || std::is_same_v<Field,menu::Catalog<true>> ||
                      std::is_same_v<Field,menu::Catalog<false>>)
            return pass->capture();
        else return pass->lookupTicket();
    }
    static RewardPass::Ticket writing(RewardPass* pass,Byte* target) {
        auto ticket=active(pass);
        if (!ticket && pass) {
            // A foreign loader may destroy or overwrite an object, but
            // cannot publish rows. Invalidate before native address reuse.
            auto published=invalidation(pass);
            if (published) (published.get()->*Member).retire(target);
        }
        return ticket;
    }
    inline static Byte* (*initialize)(Byte*){};
    static Byte* Initialize(Byte* p) {
        RewardPass::NativeError error;
        auto pass=current();
        auto ticket=writing(pass,p);
        SetLastError(error.value);
        auto result=initialize(p);
        error.value=GetLastError();
        if (ticket && active(pass)==ticket) {
            try { (ticket.get()->*Member).initialize(p); }
            catch (const std::bad_alloc&) { (ticket.get()->*Member).retire(p); }
        }
        return result;
    }
    static void Decode(Byte* p,Byte* xml,Byte* source) {
        RewardPass::NativeError error;
        auto pass=current();
        auto ticket=writing(pass,p);
        SetLastError(error.value);
        decode(p,xml,source);
        error.value=GetLastError();
        if (!ticket || active(pass)!=ticket) return;
        // Parse on a private stack so a failed extra row cannot move
        // the cursor used by the remaining LookAndFeel properties.
        if (!xml || !xml[0x91]) return (ticket.get()->*Member).retire(p);
        PrivateCursor cursor(xml);
        try {
            (ticket.get()->*Member).decode(p,source,cursor.local);
        } catch (const std::bad_alloc&) { (ticket.get()->*Member).retire(p); }
    }
    static Byte* Assign(Byte* p,Byte* source) {
        RewardPass::NativeError error;
        auto pass=current();
        if (p==source) {
            SetLastError(error.value);
            auto result=assign(p,source);
            error.value=GetLastError();
            return result;
        }
        auto ticket=writing(pass,p+CopyOffset);
        SetLastError(error.value);
        auto result=assign(p,source);
        error.value=GetLastError();
        if (ticket && active(pass)==ticket) {
            try {
                if (result==p) (ticket.get()->*Member).assign(p+CopyOffset,source?source+CopyOffset:nullptr);
                else (ticket.get()->*Member).retire(p+CopyOffset);
            } catch (const std::bad_alloc&) { (ticket.get()->*Member).retire(p+CopyOffset); }
        }
        return result;
    }
    static void Destroy(Byte* p) {
        {
            RewardPass::NativeError error;
            if (auto pass=current()) {
                auto ticket=active(pass);
                if (!ticket) ticket=invalidation(pass);
                if (ticket) {
                    (ticket.get()->*Member).retire(p+DestroyOffset);
                    if constexpr (DestroyOffset==priorities::Catalog::offset) ticket->defenses.retire(p);
                }
            }
        }
        destroy(p);
    }
};

using LookAndFeel=ConfigField<&RewardCatalog::ornaments>;
// MultiSession has no field destructor. Retire it at ConstructionAI teardown.
using MultiSession=ConfigField<&RewardCatalog::priorities,priorities::Catalog::offset>;

// The reader sees the table, assignment the materials, and destruction
// the enclosing EconomyRules. All three address the same eight headers.
using Materials=ConfigField<&RewardCatalog::supplements,0x30,0x18>;

inline void (*materialsRead)(Byte*,Byte*,Byte*){};
inline void ReadMaterials(Byte* target,Byte* xml,Byte* source) {
    {
        RewardPass::NativeError error;
        // The native reader copies all eight rows inline before it
        // tests for SupplementSessionAdditions. A missing node still
        // inherits the container default on the null-source tail call.
        auto field=target+0x18;
        if (auto ticket=Materials::writing(current(),field)) {
            try { ticket->supplements.assign(field,source?source+0x18:nullptr); }
            catch (const std::bad_alloc&) { ticket->supplements.retire(field); }
        }
    }
    materialsRead(target,xml,source);
}

// The full reader resets first, then resolves the XML parent again.
// A missing container keeps its reset values even if the second source differs.
template<auto Member>
struct InheritedConfig {
    inline static Byte* (*clone)(Byte*,void*){};
    static Byte* Clone(Byte* p,void* owner) {
        RewardPass::NativeError error;
        auto ticket=ConfigField<Member>::active(current());
        auto invoke=[&](Byte* source,void* asset) {
            SetLastError(error.value);
            auto result=clone(source,asset);
            error.value=GetLastError();
            return result;
        };
        return ticket?(ticket.get()->*Member).clone(p,owner,invoke):invoke(p,owner);
    }
    inline static void (*reset)(Byte*){};
    inline static Byte (*read)(Byte*,Byte*){};
    inline static void (*copy)(Byte*,Byte*){};
    inline static Byte* (*parent)(Byte*){};
    inline static std::atomic<const Byte*> afterResetParent{},afterReadParent{};
    inline static thread_local InheritedConfig* top{};
    InheritedConfig* prior=top;
    Byte* target;
    const Byte *site,*source{};
    bool resolved{};
    InheritedConfig(Byte* p,const Byte* pc):target(p),site(pc) { top=this; }
    ~InheritedConfig() { top=prior; }
    __declspec(noinline) static Byte* Parent(Byte* p) {
        auto pc=_ReturnAddress();
        auto result=parent(p);
        if (top && top->target==p && top->site==pc) {
            top->source=result;
            top->resolved=true;
        }
        return result;
    }
    template<class Invoke,class Capture>
    static void update(Byte* p,Invoke invoke,Capture capture) {
        RewardPass::NativeError error;
        auto pass=current();
        auto ticket=ConfigField<Member>::writing(pass,p);
        SetLastError(error.value);
        invoke();
        error.value=GetLastError();
        if (!ticket || MultiSession::active(pass)!=ticket) return;
        // Catalog invalidates the destination before building it. Never
        // discard a newer snapshot if native parsing reenters this hook.
        try { capture(ticket.get()->*Member); }
        catch (const std::bad_alloc&) {}
    }
    static void Reset(Byte* p) {
        InheritedConfig scope(p,afterResetParent);
        update(p,[&]{ reset(p); },[&](auto& rows) {
            if (scope.resolved) rows.reset(p,scope.source);
            else rows.retire(p);
        });
    }
    static void Copy(Byte* p,Byte* source) {
        if (p==source) return copy(p,source);
        update(p,[&]{ copy(p,source); },[&](auto& rows) { rows.assign(p,source); });
    }
    static Byte Read(Byte* p,Byte* xml) {
        InheritedConfig scope(p,afterReadParent);
        Byte result{};
        update(p,[&]{ result=read(p,xml); },[&](auto& rows) {
            if (!result || !scope.resolved || !xml || !xml[0x91]) return rows.retire(p);
            PrivateCursor cursor(xml);
            if constexpr (std::is_same_v<std::remove_reference_t<decltype(rows)>,SpecialistCatalog>)
                rows.overrideRows(p,scope.source,cursor.local);
            else rows.decode(p,scope.source,cursor.local);
        });
        return result;
    }
};

using DefenseConfig=InheritedConfig<&RewardCatalog::defenses>;
using Tourism=InheritedConfig<&RewardCatalog::specialists>;
using TourismField=ConfigField<&RewardCatalog::specialists>;

using GoodValue=InheritedConfig<&RewardCatalog::workforce>;
inline RewardPass::Ticket (*pinGameplay)(RewardPass*){};
inline uint32_t (*indexedRegions)(const RewardPass::Ticket&){};
inline uint32_t walkRegions(const RewardPass::Ticket& ticket) {
    if (!ticket->fixedRegions()) return UINT32_MAX;
    return indexedRegions?indexedRegions(ticket):0;
}

using Incident=InheritedConfig<&RewardCatalog::incidents>;
using IncidentField=ConfigField<&RewardCatalog::incidents>;
namespace incident {
extern "C" {
    void ResolverRow();
    void FirstMurmur();
    void SecondMurmur();
    inline void (*ResolverOriginal)(){},(*FirstOriginal)(){},(*SecondOriginal)(){};
    inline Byte *ResolverContinue{},*ResolverEmpty{},*FirstContinue{},*SecondContinue{};
}
inline void (*resolve)(Byte*){};
using Lease=std::shared_ptr<const incidents::Rows>;
inline thread_local Lease* active{};

inline void Resolve(Byte* self) {
    RewardPass::NativeError error;
    struct Frame {
        Lease held;
        Lease* previous=std::exchange(active,&held);
        ~Frame(){active=previous;}
    } frame;
    resolve(self);
    error.value=GetLastError();
}
inline Lease pin(const Byte* property,unsigned ordinal) {
    if (!property || ordinal<8 || ordinal>=32) return {};
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    auto lease=ticket?ticket->incidents.pin(property):nullptr;
    return lease && pinGameplay(pass)==ticket?lease:nullptr;
}
// A nested resolver has its own frame. Keep the whole row alive until
// the last use of the vector and both UTF-16 paths in this invocation.
extern "C" const Byte* ExtraResolver(const Byte* property,unsigned ordinal) noexcept {
    RewardPass::NativeError error;
    if (!active || *active) return nullptr;
    *active=pin(property,ordinal);
    return *active?(*active)->resolver(ordinal):nullptr;
}
extern "C" unsigned ExtraMurmur(const Byte* property,unsigned ordinal) noexcept {
    RewardPass::NativeError error;
    auto lease=pin(property,ordinal);
    return lease?lease->murmur(ordinal):0;
}
}

template<auto Member>
struct MenuConfig : InheritedConfig<Member> {
    inline static Byte (*process)(Byte*){};
    inline static Byte* (*remove)(Byte*,unsigned){};
    static Byte Process(Byte* property) {
        RewardPass::NativeError error;
        auto pass=current();
        auto ticket=pass?pass->capture():RewardPass::Ticket{};
        SetLastError(error.value);
        auto result=process(property);
        error.value=GetLastError();
        if (ticket && pass->capture()==ticket) result|=(ticket.get()->*Member).process(property);
        return result;
    }
    static Byte* Delete(Byte* property,unsigned flags) {
        {
            RewardPass::NativeError error;
            auto pass=current();
            auto ticket=pass?pass->capture():RewardPass::Ticket{};
            if (ticket) (ticket.get()->*Member).retire(property);
        }
        return remove(property,flags);
    }
};
using Wheel=MenuConfig<&RewardCatalog::wheel>;
using Bar=MenuConfig<&RewardCatalog::bar>;
using BarField=ConfigField<&RewardCatalog::bar>;

template<auto Member>
struct FilterHooks : InheritedConfig<Member> {
    inline static void* (*drop)(Byte*,unsigned){};
    static void* Drop(Byte* p,unsigned flags) {
        {
            RewardPass::NativeError error;
            if (auto pass=current())
                if (auto ticket=pass->capture()) (ticket.get()->*Member).retire(p);
        }
        return drop(p,flags);
    }
};
// The native loops borrow both pointers across calls that may reenter
// the UI. Retain one immutable row per enclosing call, including nesting.
template<bool Harbour>
struct ListFrame {
    inline static thread_local ListFrame* top{};
    ListFrame* prior=top;
    lists::Lease row;
    ListFrame() { top=this; }
    ~ListFrame() { top=prior; }
    ListFrame(const ListFrame&)=delete;
};
using CommuterFrame=ListFrame<true>;
using CrafterFrame=ListFrame<false>;
inline void (*commute[2])(Byte*,Byte){};
template<unsigned I> void Commute(Byte* scene,Byte flag) {
    RewardPass::NativeError error;
    CommuterFrame frame;
    SetLastError(error.value);
    commute[I](scene,flag);
    error.value=GetLastError();
}
inline Byte* (*craftOutput)(Byte*,Byte*){};
inline Byte* CraftOutput(Byte* receiver,Byte* out) {
    RewardPass::NativeError error;
    CrafterFrame frame;
    SetLastError(error.value);
    auto result=craftOutput(receiver,out);
    error.value=GetLastError();
    return result;
}
extern "C" const uint32_t* RegionalList(const Byte* property,unsigned ordinal,unsigned harbour,
                                          const uint32_t** end) {
    RewardPass::NativeError error;
    *end=nullptr;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket || ordinal>=32 || (harbour?!CommuterFrame::top:!CrafterFrame::top)) return nullptr;
    auto& lease=harbour?CommuterFrame::top->row:CrafterFrame::top->row;
    auto& rows=harbour?ticket->commuters:ticket->craftItems;
    lease=rows.get(property,ordinal);
    if (!lease || lease->empty() || pinGameplay(pass)!=ticket) return nullptr;
    *end=lease->data()+lease->size();
    return lease->data();
}
extern "C" uint32_t CraftingFilter(const Byte* property,unsigned ordinal) {
    RewardPass::NativeError error;
    if (!property || ordinal>=32) return 0;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket) return 0;
    auto result=ticket->craftFilters.get(property,ordinal).value_or(0);
    return pinGameplay(pass)==ticket?result:0;
}
extern "C" Byte HasCraftItem(const Byte* property,unsigned item) {
    RewardPass::NativeError error;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket) return 0;
    auto remaining=walkRegions(ticket)>>8;
    for (unsigned i=0;remaining && i<ticket->regions().count;++i,remaining>>=1) {
        if (!(remaining&1u)) continue;
        auto row=ticket->craftItems.get(property,8+i);
        if (row && std::find(row->begin(),row->end(),item)!=row->end())
            return pinGameplay(pass)==ticket;
    }
    return 0;
}
inline void (*expandCraft)(uint32_t,uint16_t,void*,uint32_t,void*){};
extern "C" void IndexCraftItems(const Byte* property,uint32_t asset,uint32_t flags,void* state) {
    RewardPass::NativeError error;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket) return;
    // The existing expansion hook owns the recursion into reward pools.
    // Use the same receiver fields and mode as the eight native rows.
    auto remaining=walkRegions(ticket)>>8;
    for (unsigned i=0;remaining && i<ticket->regions().count;++i,remaining>>=1) {
        if (!(remaining&1u)) continue;
        auto row=ticket->craftItems.get(property,8+i);
        if (!row) continue;
        for (auto item:*row) {
            if (pinGameplay(pass)!=ticket) return;
            alignas(8) Byte receiver[16]{};
            memcpy(receiver,&asset,sizeof asset);
            expandCraft(item,5,receiver,flags,state);
        }
    }
}
extern "C" {
    void SelectPopupMain();
    inline void (*PopupMainOriginal)(){};
    inline Byte *PopupMainNext{};
    void SelectPopupLeft();
    inline void (*PopupLeftOriginal)(){};
    inline Byte *PopupLeftNext{};
    void SelectPopupRight();
    inline void (*PopupRightOriginal)(){};
    inline Byte *PopupRightNext{};
    void SelectPopupOpen();
    inline void (*PopupOpenOriginal)(){};
    inline Byte *PopupOpenNext{};
    void SelectCraftList();
    inline void (*CraftListOriginal)(){};
    inline Byte *CraftListNext{};
    void SelectCraftLookup();
    inline void (*CraftLookupOriginal)(){};
    inline Byte *CraftLookupNext{};
    void SelectCraftIndex();
    inline void (*CraftIndexOriginal)(){};
    void SelectCommuterFirst();
    inline void (*CommuterFirstOriginal)(){};
    inline Byte *CommuterFirstNext{};
    void SelectCommuterSecond();
    inline void (*CommuterSecondOriginal)(){};
    inline Byte *CommuterSecondNext{};
}
extern "C" {
    void SelectHappiness();
    inline void (*HappinessOriginal)(){};
    inline Byte* HappinessDone{};
}

// The caller already resolved this exact property and region. Pin the
// immutable rule list across the native population callbacks.
extern "C" void RegionalHappiness(Byte* receiver,const Byte* feature,unsigned ordinal) {
    using State=anno1800::game::AreaHappiness;
    using Area=anno1800::game::RegionHappinessArea;
    using Rating=anno1800::game::AreaAttractivity;
    using Population=anno1800::game::CityPopulationVtable;
    RewardPass::NativeError error;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket) return;
    auto row=ticket->happiness.get(feature,ordinal);
    if (!row) return;
    if (!row->enabled) {
        const float zero=0.f;
        if (pinGameplay(pass)==ticket)
            std::memcpy(receiver+State::attractiveness.offset,&zero,sizeof zero);
        return;
    }
    auto pointer=[](const Byte* p,size_t offset) {
        Byte* result{};
        if (p) std::memcpy(&result,p+offset,sizeof result);
        return result;
    };
    auto block=pointer(reinterpret_cast<const Byte*>(__readgsqword(0x58)),0);
    auto area=pointer(block,anno1800::game::GameThreadBlock::areaScope.offset);
    auto rating=pointer(area,Area::attractivity.offset);
    if (!rating) return;
    auto residents=pointer(area,Area::population.offset);
    if (!residents) return;
    int32_t (*count)(Byte*,uint32_t){};
    // An enabled empty list still clears a stale milestone. Vanilla
    // needs the manager, but never touches its vtable in this case.
    if (!row->sizes.empty()) {
        auto table=pointer(residents,0);
        if (!table) return;
        std::memcpy(&count,table+Population::count.offset,sizeof count);
        if (!count) return;
    }
    uint16_t level{};
    HappinessState state{};
    std::memcpy(&level,rating+Rating::level.offset,sizeof level);
    std::memcpy(&state.index,receiver+State::citySizeIndex.offset,sizeof state.index);
    const HappinessRules rules{true,row->sizes,row->factor};
    auto next=rules.evaluate(state,level,[&](uint32_t guid) { return count(residents,guid); });
    if (!next || pinGameplay(pass)!=ticket || ticket->happiness.get(feature,ordinal)!=row) return;
    if (next->index!=state.index)
        std::memcpy(receiver+State::citySizeIndex.offset,&next->index,sizeof next->index);
    std::memcpy(receiver+State::requiredLevel.offset,&next->required,sizeof next->required);
    std::memcpy(receiver+State::attractiveness.offset,&next->contribution,sizeof next->contribution);
}
using HarborProps=FilterHooks<&RewardCatalog::harborProps>;
// Both callers retain vector iterators over native callbacks. Expose one
// immutable pair as row zero for the lifetime of the enclosing invocation.
struct HarborFrame {
    struct Range { const uint32_t *first,*last,*limit; };
    struct View { Byte unused[0x10]; Range regular,flat; } view{};
    static_assert(offsetof(View,regular)==0x10 && offsetof(View,flat)==0x28);
    inline static thread_local HarborFrame* top{};
    HarborFrame* prior=top;
    harbor::Lease row;
    HarborFrame() { top=this; }
    ~HarborFrame() { top=prior; }
    HarborFrame(const HarborFrame&)=delete;
    static Range borrow(const harbor::Values& values) {
        auto first=values.data();
        auto last=values.empty()?first:first+values.size();
        return {first,last,last};
    }
};
inline void (*buildHarbor)(Byte*){};
inline void (*takeover)(Byte*,Byte*,uint16_t){};
inline void BuildHarbor(Byte* manager) {
    RewardPass::NativeError error;
    HarborFrame frame;
    SetLastError(error.value);
    buildHarbor(manager);
    error.value=GetLastError();
}
inline void Takeover(Byte* area,Byte* objects,uint16_t participant) {
    RewardPass::NativeError error;
    HarborFrame frame;
    SetLastError(error.value);
    takeover(area,objects,participant);
    error.value=GetLastError();
}
extern "C" {
    void SelectHarbor();
    void AllowHarbor();
    void ExcludeHarbor();
    inline void (*HarborOriginal)(){},(*HarborLimitOriginal)(){},(*HarborExcludeOriginal)(){};
    inline Byte *HarborListsNext{},*HarborEnd{},*HarborLookup{},*HarborAbort{};
}
extern "C" const void* HarborLists(const Byte* property,unsigned ordinal) {
    RewardPass::NativeError error;
    auto frame=HarborFrame::top;
    if (!frame || frame->row || !property) return nullptr;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket) return nullptr;
    auto row=ticket->harborProps.get(property,ordinal);
    if (!row || pinGameplay(pass)!=ticket) return nullptr;
    frame->row=std::move(row);
    frame->view.regular=HarborFrame::borrow(frame->row->regular);
    frame->view.flat=HarborFrame::borrow(frame->row->flat);
    return &frame->view;
}
using Overlay=FilterHooks<&RewardCatalog::overlay>;
extern "C" {
    void SelectPathColor();
    inline void (*PathColorOriginal)(){};
    inline Byte *PathColorDraw{},*PathColorSkip{};
}
// A zero DWORD is a valid transparent color. Keep success outside the
// packed channels so the original conversion can consume the low DWORD.
extern "C" uint64_t RegionalPathColor(const Byte* highlight,unsigned ordinal) {
    RewardPass::NativeError error;
    if (!highlight) return 0;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket) return 0;
    constexpr auto offset=anno1800::game::RegionStreetOverlayFeature::regionPathColors.offset-0x10;
    auto color=ticket->overlay.get(highlight-offset,ordinal);
    return color && pinGameplay(pass)==ticket ? (uint64_t{1}<<32)|*color : 0;
}
using OverlayField=ConfigField<&RewardCatalog::overlay>;
inline void (*overlayDefaults)(Byte*,Byte*){};
inline Byte *factoryDefault{},*factoryReturn{};
__declspec(noinline) inline void OverlayDefaults(Byte* p,Byte* xml) {
    if (p!=factoryDefault) return overlayDefaults(p,xml);
    RewardPass::NativeError error;
    auto pass=current();
    auto ticket=_ReturnAddress()==factoryReturn?OverlayField::active(pass):RewardPass::Ticket{};
    if (pass) pass->withdrawOverlay(ticket);
    SetLastError(error.value);
    overlayDefaults(p,xml);
    error.value=GetLastError();
    if (ticket && OverlayField::active(pass)==ticket && xml && xml[0x91]) {
        PrivateCursor cursor(xml);
        ticket->overlay.defaults(cursor.local);
        pass->rememberOverlay(ticket);
    } else if (ticket) ticket->overlay.resetDefaults();
}
using Happiness=FilterHooks<&RewardCatalog::happiness>;
using Ships=FilterHooks<&RewardCatalog::transferShips>;
extern "C" {
    void SelectTransferStart();
    inline void (*TransferStartOriginal)(){};
    inline Byte *TransferStartNext{},*TransferMissing{};
    void SelectTransferRow();
    inline void (*TransferRowOriginal)(){};
    inline Byte* TransferRowNext{};
    void SelectTransferRoute();
    inline void (*TransferRouteOriginal)(){};
    inline Byte* TransferRouteNext{};
}
extern "C" uint32_t RegionalTransferShip(const Byte* property,unsigned ordinal) {
    RewardPass::NativeError error;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket || !property || ordinal<8 || ordinal>=32) return 0;
    auto result=ticket->transferShips.get(property,ordinal).value_or(0);
    return pinGameplay(pass)==ticket?result:0;
}
using Sets=FilterHooks<&RewardCatalog::setBuffs>;
extern "C" {
    void SelectSetList();
    inline void (*SetListOriginal)(){};
    inline Byte* SetListNext{};
    void SelectSetScope();
    inline void (*SetScopeOriginal)(){};
    inline Byte* SetScopeNext{};
    void SelectSetLookup();
    inline void (*SetLookupOriginal)(){};
    inline Byte* SetLookupNext{};
    void SelectSetChange();
    inline void (*SetChangeOriginal)(){};
    inline Byte* SetChangeNext{};
    void SelectSetPanel();
    inline void (*SetPanelOriginal)(){};
    inline Byte* SetPanelNext{};
}
extern "C" uint32_t RegionalSetBuff(const Byte* property,unsigned ordinal) {
    RewardPass::NativeError error;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket || !property || ordinal<8 || ordinal>=32) return 0;
    auto result=ticket->setBuffs.get(property,ordinal).value_or(0);
    return pinGameplay(pass)==ticket?result:0;
}
using CraftFilters=FilterHooks<&RewardCatalog::craftFilters>;
using CraftItems=FilterHooks<&RewardCatalog::craftItems>;
using Commuters=FilterHooks<&RewardCatalog::commuters>;
using Colors=FilterHooks<&RewardCatalog::colors>;
extern "C" {
    void SelectConsole();
    void SelectBlueprint();
    void SelectQuest();
    void SelectGhost();
    inline void (*ConsoleOriginal)(){},(*BlueprintOriginal)(){},(*QuestOriginal)(){},(*GhostOriginal)(){};
    inline Byte *BlueprintNext{},*BlueprintMissing{},*QuestNext{},*QuestMissing{},*GhostNext{};
}
// Keep a valid transparent colour distinct from a missing lookup.
// Blueprint indices have already been multiplied by three in the caller.
extern "C" uint64_t RegionalColor(const Byte* property,uint64_t index,unsigned field) {
    RewardPass::NativeError error;
    if (field>=2) index/=3;
    if (index>=32) return 0;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket) return 0;
    auto value=ticket->colors.get(property,static_cast<unsigned>(index),field);
    return value && pinGameplay(pass)==ticket?(uint64_t{1}<<32)|*value:0;
}
using Articles=FilterHooks<&RewardCatalog::articles>;
using States=FilterHooks<&RewardCatalog::states>;
extern "C" {
    void SelectArticle();
    void SelectState();
    inline void (*ArticleOriginal)(){},(*StateOriginal)(){};
    inline Byte *ArticleNext{},*StateNext{};
}
extern "C" uint32_t RegionSignal(const Byte* property,unsigned ordinal,unsigned sound) {
    RewardPass::NativeError error;
    if (ordinal>=32) return 0;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket) return 0;
    auto& rows=sound?ticket->states:ticket->articles;
    auto result=rows.get(property,ordinal).value_or(0);
    return pinGameplay(pass)==ticket?result:0;
}
using ItemFilters=FilterHooks<&RewardCatalog::itemFilters>;
using KontorFilters=FilterHooks<&RewardCatalog::kontorFilters>;
extern "C" {
    void SelectRegionalFilter();
    void CheckSubfilter();
    void SelectProductFilter();
    void SelectItemFilter();
    inline void (*SelectedFilterOriginal)(){},(*SubfilterOriginal)(){},
                (*ProductFilterOriginal)(){},(*ItemFilterOriginal)(){};
    inline Byte *SelectedFilterNext{},*FilterEmpty{},*ProductFilterNext{},*ItemFilterNext{};
}
extern "C" uint32_t RegionalFilter(const Byte* property,unsigned ordinal,unsigned field) {
    RewardPass::NativeError error;
    if (ordinal>=32 || field>2) return 0;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket) return 0;
    uint32_t result{};
    if (!field) result=ticket->itemFilters.get(property,ordinal).value_or(0);
    else if (auto pair=ticket->kontorFilters.get(property,ordinal)) result=(*pair)[field-1];
    return pinGameplay(pass)==ticket?result:0;
}

using TradeFilters=InheritedConfig<&RewardCatalog::tradeFilters>;
using TradeField=ConfigField<&RewardCatalog::tradeFilters>;
extern "C" {
    void SelectTradeFilter();
    inline void (*TradeFilterOriginal)(){};
    inline Byte* TradeFilterNext{};
}
extern "C" uint32_t RegionalTradeFilter(const Byte* property,unsigned ordinal,unsigned mode) {
    RewardPass::NativeError error;
    if (ordinal>=32 || mode>=4) return 0;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket) return 0;
    auto result=ticket->tradeFilters.get(property,ordinal,mode);
    return result && pinGameplay(pass)==ticket?*result:0;
}
inline void (*tradeRow)(Byte*,Byte*,Byte*){};
inline Byte *tradeDefault{},*tradeDefaultReturn{};
__declspec(noinline) inline void TradeRow(Byte* p,Byte* xml,Byte* source) {
    if (p!=tradeDefault || source || _ReturnAddress()!=tradeDefaultReturn)
        return tradeRow(p,xml,source);
    RewardPass::NativeError error;
    auto pass=current();
    auto ticket=TradeField::active(pass);
    if (ticket) ticket->tradeFilters.resetDefaults();
    SetLastError(error.value);
    tradeRow(p,xml,source);
    error.value=GetLastError();
    if (ticket && TradeField::active(pass)==ticket && xml && xml[0x91]) {
        PrivateCursor cursor(xml);
        ticket->tradeFilters.defaults(cursor.local);
    }
}

namespace selection {
extern "C" {
    void CheckIslandCandidate();
    inline void (*IslandCandidateOriginal)(){};
    inline Byte *IslandCandidateTest{},*IslandCandidateReject{};
    void CheckResourceFirst();
    inline void (*ResourceFirstOriginal)(){};
    inline Byte *ResourceFirstTest{},*ResourceFirstReject{};
    void CheckResourceSecond();
    inline void (*ResourceSecondOriginal)(){};
    inline Byte *ResourceSecondTest{},*ResourceSecondReject{};
    void CheckIslandFallback();
    inline void (*IslandFallbackOriginal)(){};
    inline Byte *IslandFallbackTest{},*IslandFallbackReject{};
    void CheckScannerPool();
    inline void (*ScannerPoolOriginal)(){};
    inline Byte *ScannerPoolTest{},*ScannerPoolReject{};
    void CheckNestedPool();
    inline void (*NestedPoolOriginal)(){};
    inline Byte *NestedPoolTest{},*NestedPoolReject{};
    void CheckIslandOverlap();
    inline void (*IslandOverlapOriginal)(){};
    inline Byte *IslandOverlapTest{},*IslandOverlapReject{};
    static_assert(anno1800::game::RegionNewspaperBalancing::activeInRegion.offset==0x178);
    void CheckNewspaper();
    inline void (*NewspaperOriginal)(){};
    inline Byte *NewspaperReturn{};
    void CheckProductMask();
    void CheckProductionRegion();
    inline void (*ProductMaskOriginal)(){},(*ProductionRegionOriginal)(){};
    inline Byte *ProductMaskTest{},*ProductMaskReject{},*ProductionDlc{},*ProductionReject{};
}
// A fixed name alone does not establish a Region. Use the same
// confirmed assets as the Building lists for the current XML pass.
extern "C" Byte RegisteredOverlap(uint32_t common) {
    RewardPass::NativeError error;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket) return 0;
    const auto& names=ticket->regions();
    if (ticket->fixedRegions())
        return indexedRegions && (indexedRegions(ticket)&common)!=0;
    for (unsigned i=0;i<names.count && i<24;++i)
        if ((common & (1u<<(8+i))) && names.rows[i].ordinal==8+i) return 1;
    return 0;
}
extern "C" Byte RegisteredProductRegion(unsigned ordinal) {
    RewardPass::NativeError error;
    if (ordinal<8 || ordinal>=32) return 0;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket || ordinal-8>=ticket->regions().count || ticket->regions().rows[ordinal-8].ordinal!=ordinal) return 0;
    if (!ticket->fixedRegions()) return 1;
    return indexedRegions && (indexedRegions(ticket)&(1u<<ordinal))!=0;
}

// Later generator passes walk the same metadata through a shared predicate.
// Both masks are single DWORDs. Leave the stock subregion checks intact.
using IslandMatch=Byte(*)(const Byte*,uint16_t,uint16_t);
inline IslandMatch islandMatch{};
inline Byte MatchIsland(const Byte* masks,uint16_t regionId,uint16_t subregion) {
    if (regionId<8) return islandMatch(masks,regionId,subregion);
    if (!masks || subregion>=2 || !RegisteredProductRegion(regionId)) return 0;
    uint32_t bits[2];
    memcpy(bits,masks,sizeof bits);
    return (bits[0]&(1u<<regionId)) && (bits[1]&(1u<<subregion));
}

extern "C" {
    void CheckOrnaments();
    void ToggleCategories();
    inline void (*OrnamentsOriginal)(){},(*ToggleOriginal)(){};
    inline Byte *OrnamentsContinue{},*ToggleOn{},*ToggleOff{},*ToggleEmptyOn{},*ToggleEmptyOff{},*ToggleInvalid{};
    void SelectVisibleList();
    inline void (*VisibleOriginal)(){};
    inline Byte *VisibleRelease{},*VisibleSettings{},*VisibleUpdateReturn{},*VisibleSceneReturn{};
    void ChooseCategoryList();
    inline void (*ChooseListOriginal)(){};
    inline Byte *BuildingListContinue{},*OrnamentListContinue{};
    void LoadCategory();
    void StoreCategory();
    void ResetCategories();
    inline void (*LoadCategoryOriginal)(){},(*StoreCategoryOriginal)(){},(*ResetCategoriesOriginal)(){};
    inline Byte *LoadCategoryContinue{},*StoreCategoryContinue{};
}

// The selector retains the vector header across visibility and UI callbacks.
// Pin its backing XML rows for the entire call, including nested refreshes.
struct ListFrame {
    inline static thread_local ListFrame* top{};
    std::shared_ptr<const menu::Rows> rows;
    struct Range { const uint32_t *first,*last; } range{};
    ListFrame* previous=std::exchange(top,this);
    ~ListFrame(){top=previous;}
};
inline void (*refresh)(Byte*){};
inline void Refresh(Byte* widget) {
    RewardPass::NativeError error;
    ListFrame frame;
    refresh(widget);
    error.value=GetLastError();
}
extern "C" const ListFrame::Range* ExtraCategoryList(const Byte* property,unsigned ordinal,unsigned column) noexcept {
    RewardPass::NativeError error;
    static constexpr ListFrame::Range empty{};
    auto frame=ListFrame::top;
    if (!frame || frame->rows || ordinal<8 || ordinal>=32 || column>=4) return &empty;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    auto rows=ticket?ticket->bar.pin(property):nullptr;
    if (!rows || pinGameplay(pass)!=ticket) return &empty;
    auto list=rows->categories(ordinal,column);
    if (list.empty()) return &empty;
    frame->rows=std::move(rows);
    frame->range={list.data(),list.data()+list.size()};
    return &frame->range;
}

// Only a scalar escapes the probe. An explicitly listed zero GUID still
// takes the game's nonempty path, unlike an absent list.
extern "C" uint64_t FirstCategory(const Byte* property,unsigned ordinal,unsigned column) noexcept {
    RewardPass::NativeError error;
    ListFrame frame;
    auto list=ExtraCategoryList(property,ordinal,column);
    return list->first==list->last?0:(uint64_t{1}<<32)|*list->first;
}

// Only the two audited callers borrow a header, and neither stores it.
inline void (*update)(Byte*,unsigned,unsigned,unsigned,unsigned){};
inline void (*secondScene)(Byte*){};
inline Byte* image{};
inline bool steam{};

inline std::optional<RegionAsset> displayedRegion() {
    RewardPass::NativeError error;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket || !image) return {};
    const auto world=archive::currentArchive();
    if (!world.directory || !world.key.manager) return {};
    auto displayed=[&]()->Byte* {
        Byte *base{},*context{};
        std::memcpy(&base,image+(steam?0x62bc260:0x62b6f80),sizeof base);
        if (reinterpret_cast<uintptr_t>(base)>8 && base-8==world.key.manager)
            std::memcpy(&context,base-8+anno1800::game::MenuSimulation::displayed.offset,sizeof context);
        return context;
    };
    auto context=displayed();
    if (!context) return {};
    auto guid=reinterpret_cast<uint32_t(*)(Byte*)>(image+(steam?0x2a8240:0x2a4f50))(context);
    if (!guid || pinGameplay(pass)!=ticket || displayed()!=context) return {};
    sessions::Sessions assets(image,steam?sessions::steamLayout:sessions::ubisoftLayout);
    auto ordinal=assets.regionOrdinal(guid);
    if (!ordinal || *ordinal>=32 || pinGameplay(pass)!=ticket || displayed()!=context ||
        archive::currentArchive().directory!=world.directory) return {};
    return RegionAsset{guid,*ordinal};
}

// A running solo game can have a local key but no roster entry. Both
// the profile selector and the pin sender use slot zero in that case.
// Require the same accepted solo request that admitted this world.
inline bool soloMenuWorld(const archive::ArchiveView& world) {
    auto epoch=enum_archive::mode::singlePlayer();
    return world.directory && world.key.manager && epoch.id && epoch.id==world.key.generation &&
           epoch.stamp.meta>8 && reinterpret_cast<const void*>(epoch.stamp.meta-8)==world.key.manager &&
           archive::stillActive(world.key,world.directory,world.directory->receipt);
}

// Only on the UI thread with a stable player context. Keep the key and
// roster borrowed for this lookup. A raw zero can also mean no match.
inline std::optional<uint16_t> menuPeer() {
    RewardPass::NativeError error;
    using Context=anno1800::game::MenuPlayerContext;
    using Key=anno1800::game::MenuPlayerKey;
    using Row=anno1800::game::MenuPlayerRow;
    if (!image) return {};
    auto pointer=[](const Byte* p,size_t offset) {
        Byte* result;
        std::memcpy(&result,p+offset,sizeof result);
        return result;
    };
    auto base=pointer(image,steam?0x62d5b98:0x62d08c8);
    if (reinterpret_cast<uintptr_t>(base)<=8) return {};
    auto roster=pointer(base-8,Context::roster.offset);
    auto source=pointer(base-8,Context::source.offset);
    if (!roster || !source) return {};
    auto key=reinterpret_cast<const Byte*(*)(Byte*)>(image+(steam?0x107960:0x1069e0))(source);
    if (!key) return {};
    uint64_t length;
    // The getter adds its member displacement even to a null identity.
    if (!Guard::read(key+Key::length.offset,&length,sizeof length) || !length) return {};
    auto row=reinterpret_cast<const Byte*(*)(Byte*,const Byte*)>(image+(steam?0xbb1e80:0xbae4e0))(roster,key);
    auto local=reinterpret_cast<uint16_t(*)()>(image+(steam?0x3de320:0x3db030));
    if (!row) {
        auto world=archive::currentArchive();
        if (!local() && soloMenuWorld(world)) return uint16_t{0};
        return {};
    }
    uint16_t slot;
    std::memcpy(&slot,row+Row::peer.offset,sizeof slot);
    return verifiedPeer(local(),slot);
}
// Build both projections at the edit, while registry and manager are
// stable. The native index drops later assets with a repeated ordinal.
// Consume immediately on the same thread. A registry rebuild invalidates
// the projection even when the world directory remains unchanged.
inline std::optional<PinRoutes> menuRoutes(const enum_archive::Lease& world) try {
    RewardPass::NativeError error;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!world || !ticket || !image) return {};
    auto active=[&]{return pinGameplay(pass)==ticket && archive::currentArchive().directory==world;};
    using Table=anno1800::game::RegionBuildingRegistryTable;
    using Range=anno1800::game::RegionBuildingRange;
    using Node=anno1800::game::MenuRegionNode;
    using Index=anno1800::game::MenuRegionIndex;
    using Property=const Byte*(*)(const Byte*);
    using Enumerate=const Byte*(*)(const Byte*,uint32_t);
    auto pointer=[](const Byte* p,size_t offset) {
        const Byte* result{};
        if (p) std::memcpy(&result,p+offset,sizeof result);
        return result;
    };
    auto& layout=steam?buildings::steam:buildings::ubisoft;
    auto& session=steam?sessions::steamLayout:sessions::ubisoftLayout;
    auto registry=pointer(image,layout.registry);
    auto manager=pointer(image,layout.cache);
    auto table=pointer(registry,0);
    Enumerate enumerate{};
    if (!table || !manager || !active()) return {};
    std::memcpy(&enumerate,table+Table::enumerate.offset,sizeof enumerate);
    auto range=enumerate?enumerate(registry,0x2bf):nullptr;
    if (!range || !active()) return {};
    auto first=reinterpret_cast<uintptr_t>(pointer(range,Range::first.offset));
    auto last=reinterpret_cast<uintptr_t>(pointer(range,Range::last.offset));
    if (!first || last<=first || (first|last)%sizeof(void*)) return {};
    std::vector<RegionAsset> assets,index;
    std::vector<RegionName> names;
    for (;first!=last;first+=sizeof(void*)) {
        if (!active()) return {};
        auto asset=pointer(reinterpret_cast<const Byte*>(first),0);
        if (!asset) return {};
        auto standard=reinterpret_cast<Property>(image+layout.standard)(asset);
        if (!active()) return {};
        if (!standard) continue;
        RegionAsset row{};
        std::memcpy(&row.guid,standard+anno1800::game::RegionBuildingStandard::guid.offset,sizeof row.guid);
        auto region=reinterpret_cast<Property>(image+session.region)(asset);
        if (!active()) return {};
        if (!region) continue;
        std::memcpy(&row.ordinal,region+anno1800::game::RegionAsset::regionId.offset,sizeof row.ordinal);
        assets.push_back(row);
    }
    index.reserve(assets.size());
    if (!active()) return {};
    auto head=pointer(manager,Index::head.offset);
    if (!head) return {};
    for (auto node=pointer(head,Node::next.offset);node!=head;node=pointer(node,Node::next.offset)) {
        if (!node || index.size()>=assets.size()) return {};
        RegionAsset row{};
        std::memcpy(&row.guid,node+Node::guid.offset,sizeof row.guid);
        std::memcpy(&row.ordinal,node+Node::ordinal.offset,sizeof row.ordinal);
        index.push_back(row);
    }
    const auto& registered=ticket->regions();
    for (unsigned i=0;i<registered.count;++i) {
        const auto& row=registered.rows[i];
        names.push_back({row.ordinal,row.owner,row.name});
    }
    PinRoutes result(world,assets,index,names);
    if (!active()) return {};
    return result;
} catch (const std::bad_alloc&) {
    return {};
} catch (const std::length_error&) {
    return {};
}
inline void Update(Byte* cache,unsigned mode,unsigned building,unsigned context,unsigned category) {
    RewardPass::NativeError error;
    ListFrame frame;
    update(cache,mode,building,context,category);
    error.value=GetLastError();
}
inline void SecondScene(Byte* widget) {
    RewardPass::NativeError error;
    ListFrame frame;
    secondScene(widget);
    error.value=GetLastError();
}
extern "C" const ListFrame::Range* VisibleList(unsigned ordinal,unsigned column) noexcept {
    RewardPass::NativeError error;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket || !ListFrame::top) return nullptr;
    sessions::Sessions assets(image,steam?sessions::steamLayout:sessions::ubisoftLayout);
    auto property=assets.constructionMenu();
    if (!property || pinGameplay(pass)!=ticket) return nullptr;
    return ExtraCategoryList(property,ordinal,column);
}

// The UI remembers its last category per mode in the final 0x80 bytes
// of the object. Additional rows expire on both widget and world reset.
struct Choices {
    std::weak_ptr<const enum_archive::Directory> world;
    uint32_t values[24][4]{};
};
inline std::mutex guard;
inline std::unordered_map<const Byte*,Choices> choices;
inline Byte* (*remove)(Byte*,unsigned){};
extern "C" void ForgetCategories(const Byte* widget) noexcept {
    RewardPass::NativeError error;
    std::lock_guard lock(guard);
    choices.erase(widget);
}
inline Byte* Destroy(Byte* widget,unsigned flags) {
    ForgetCategories(widget);
    return remove(widget,flags);
}
inline enum_archive::Lease resolve(unsigned ordinal,unsigned mode) {
    if (ordinal<8 || ordinal>=32 || mode>=4) return {};
    auto view=enum_archive::live::currentArchive();
    auto& dir=view.directory;
    if (!dir || !dir->regions || !dir->regions->editable(static_cast<uint16_t>(ordinal)) ||
        !enum_archive::live::stillActive(view.key,dir,dir->receipt)) return {};
    return dir;
}
extern "C" unsigned LastCategory(const Byte* widget,unsigned ordinal,unsigned mode) noexcept {
    RewardPass::NativeError error;
    auto world=resolve(ordinal,mode);
    if (!world) return 0;
    std::lock_guard lock(guard);
    auto it=choices.find(widget);
    if (it==choices.end() || it->second.world.lock()!=world) return 0;
    return it->second.values[ordinal-8][mode];
}
extern "C" void RememberCategory(const Byte* widget,unsigned ordinal,unsigned mode,unsigned guid) noexcept {
    RewardPass::NativeError error;
    auto world=resolve(ordinal,mode);
    if (!world) return;
    try {
        std::lock_guard lock(guard);
        auto& row=choices[widget];
        if (row.world.lock()!=world) row=Choices{world};
        row.values[ordinal-8][mode]=guid;
    } catch (const std::bad_alloc&) {
        // A missing entry selects the first visible category.
    }
}
}


}
#include "region_menu_actions.h"
#include "region_menu_wheel.h"
namespace nmb::region::property_hooks {
using General=InheritedConfig<&RewardCatalog::general>;
using GeneralField=ConfigField<&RewardCatalog::general>;
namespace incident {
extern "C" {
    void UnlockRow();
    void PopulationRow();
    void AreaUnlockRow();
    inline void (*AreaUnlockOriginal)(){};
    inline Byte* AreaUnlockExit{};
    inline void (*UnlockOriginal)(){},(*PopulationOriginal)(){};
    inline Byte *UnlockContinue{},*PopulationContinue{},*PopulationEmpty{};
}
inline const Byte* (*message)(uint16_t,uint16_t){};
inline void (*populate)(Byte*,uint32_t){};
inline bool (*matches)(const RewardPass::Ticket&,Byte*,unsigned){};
inline Byte* base{};
inline bool steam{};
inline const Byte* Message(uint16_t ordinal,uint16_t type) {
    if (ordinal<8) return message(ordinal,type);
    RewardPass::NativeError error;
    if (ordinal>=32 || type>=24) return nullptr;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket) return nullptr;
    sessions::Sessions assets(base,steam?sessions::steamLayout:sessions::ubisoftLayout);
    auto property=assets.generalIncident();
    auto rows=property?ticket->general.pin(property):nullptr;
    auto guid=rows?rows->communication(ordinal,type):0;
    if (!guid || pinGameplay(pass)!=ticket) return nullptr;
    auto result=assets.communication(guid);
    return pinGameplay(pass)==ticket && ticket->general.pin(property)==rows?result:nullptr;
}
#ifdef NMB_ENUM_PARTICIPANT_TRIAL
extern "C" {
    void IncidentObject();
    void IncidentArea();
    void IncidentCondition();
    void IncidentParticipant();
    void IncidentAction();
    void IncidentTarget();
    void IncidentCandidate();
    void IncidentAllowed();
    inline void *PermissionOriginal[8]{},*PermissionNext[8]{};

    unsigned char ExtraIncidentPermission(const Byte* property,uint16_t id) noexcept {
        RewardPass::NativeError error;
        auto pass=current();
        auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
        auto rows=ticket?ticket->general.pin(property):nullptr;
        return rows && rows->permissions.allowed(id) && pinGameplay(pass)==ticket &&
               ticket->general.pin(property)==rows;
    }
}
#endif
extern "C" unsigned ExtraUnlock(const Byte* property,unsigned ordinal,unsigned type) noexcept {
    RewardPass::NativeError error;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    auto rows=ticket?ticket->general.pin(property):nullptr;
    return rows && pinGameplay(pass)==ticket?rows->unlock(ordinal,type):0;
}

struct PopulationFrame {
    inline static thread_local PopulationFrame* top{};
    std::shared_ptr<const general::Rows> held;
    PopulationFrame* previous=std::exchange(top,this);
    Byte* child{};
    ~PopulationFrame(){top=previous;}
};
// The area loop reads five vectors and calls back into the game between
// cells. Keep this snapshot for the whole invocation, including nested calls.
inline void (*updateArea)(Byte*){};
inline void UpdateArea(Byte* area) {
    RewardPass::NativeError error;
    PopulationFrame frame;
    updateArea(area);
    error.value=GetLastError();
}
extern "C" const Byte* ExtraAreaUnlocks(const Byte* property,unsigned ordinal) noexcept {
    RewardPass::NativeError error;
    auto frame=PopulationFrame::top;
    if (!frame || frame->child || frame->held || ordinal<8 || ordinal>=32) return nullptr;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket) return nullptr;
    frame->held=ticket->general.pin(property);
    return frame->held && pinGameplay(pass)==ticket?frame->held->data(ordinal):nullptr;
}
inline void Populate(Byte* child,uint32_t guid) {
    RewardPass::NativeError error;
    PopulationFrame frame;
    frame.child=child;
    populate(child,guid);
    error.value=GetLastError();
}
extern "C" const Byte* ExtraPopulation(Byte* child,const Byte* property,unsigned ordinal) noexcept {
    RewardPass::NativeError error;
    auto frame=PopulationFrame::top;
    if (!child || !frame || frame->held || frame->child!=child || ordinal>=32 || !matches) return nullptr;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket || !matches(ticket,child,ordinal)) return nullptr;
    frame->held=ticket->general.pin(property);
    return frame->held && pinGameplay(pass)==ticket?frame->held->data(ordinal):nullptr;
}
}

using Festival=InheritedConfig<&RewardCatalog::festivals>;
using FestivalField=ConfigField<&RewardCatalog::festivals>;
extern "C" {
    void FestivalMask();
    inline void (*FestivalOriginal)(){};
    inline Byte* FestivalContinue{};
#ifdef NMB_ENUM_FESTIVAL_TRIAL
    inline Byte* FestivalResult{};
    void FestivalAction();
    void FestivalCondition();
    inline void (*FestivalActionOriginal)(){},(*FestivalConditionOriginal)(){};
    inline Byte *FestivalActionNext{},*FestivalConditionNext{};
    void FestivalDefault();
    void FestivalRead();
    void FestivalWrite();
    inline void (*FestivalDefaultOriginal)(){},(*FestivalReadOriginal)(){},(*FestivalWriteOriginal)(){};
    inline Byte *FestivalDefaultNext{},*FestivalReadNext{},*FestivalWriteNext{};
    void FestivalScan();
    inline void (*FestivalScanOriginal)(){};
    inline Byte *FestivalScanHit{},*FestivalScanMiss{};
    void FestivalPanel();
    void FestivalTip();
    inline void (*FestivalPanelOriginal)(){},(*FestivalTipOriginal)(){};
    inline Byte *FestivalPanelNext{},*FestivalPanelExit{},*FestivalTipNext{},*FestivalTipExit{};
    void FestivalEffects();
    void FestivalParade();
    inline void (*FestivalEffectsOriginal)(){},(*FestivalParadeOriginal)(){};
    inline Byte *FestivalEffectsNext{},*FestivalEffectsExit{},*FestivalParadeNext{},*FestivalParadeExit{};
    inline Byte* FestivalEffectManager{};
    void FestivalDecoration();
    inline void (*FestivalDecorationOriginal)(){};
    inline Byte* FestivalDecorationNext{};
    void FestivalWarning();
    void FestivalProtect();
    void FestivalAny();
    inline void (*FestivalWarningOriginal)(){},(*FestivalProtectOriginal)(){},(*FestivalAnyOriginal)(){};
    inline Byte *FestivalWarningNext{},*FestivalWarningSkip{},*FestivalProtectNext{},*FestivalAnyNext{};
    void FestivalStartRow();
    void FestivalEndRow();
    inline void (*FestivalStartOriginal)(){},(*FestivalEndOriginal)(){};
    inline Byte *FestivalStartNext{},*FestivalEndNext{},*FestivalStartFailed{};
#endif
}
#ifdef NMB_ENUM_FESTIVAL_TRIAL
inline auto activeFestivalRows(const Byte* property) {
    auto pass=nmb::festivals::FestivalPublished.load(std::memory_order_acquire)?current():nullptr;
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    return ticket?ticket->festivals.rows(property):nullptr;
}
inline const Byte* (*festivalProperty)(){};
namespace festival_lists {
using Lease=std::shared_ptr<const nmb::festivals::Rows>;
inline thread_local Lease* active{};
inline void (*effects)(Byte*){},(*parade)(Byte*){};

// Each native traversal can call back into another manager. Hold its
// immutable vector storage through the last iteration, even on withdrawal.
inline void visit(Byte* manager,void (*original)(Byte*)) {
    RewardPass::NativeError error;
    struct Frame {
        Lease held;
        Lease* previous=std::exchange(active,&held);
        ~Frame(){active=previous;}
    } frame;
    original(manager);
    error.value=GetLastError();
}
inline void Effects(Byte* manager){visit(manager,effects);}
inline void Parade(Byte* manager){visit(manager,parade);}
extern "C" const Byte* PinFestivalList(unsigned ordinal) noexcept {
    if (!active || *active || ordinal<25 || ordinal>=32) return nullptr;
    auto property=festivalProperty();
    if (!property) return nullptr;
    RewardPass::NativeError error;
    *active=activeFestivalRows(property);
    return *active?(*active)->get(ordinal):nullptr;
}
}
extern "C" unsigned FestivalToken(const char* text) noexcept {
    constexpr auto range=nmb::festivals::candidates;
    static_assert(range.firstNumber==1 && range.count<10);
    // Match the native case-insensitive comparison for ASCII ModN.
    if ((text[0]|32)!='m' || (text[1]|32)!='o' || (text[2]|32)!='d') return 0;
    const auto number=static_cast<unsigned>(text[3]-'0');
    return range.contains(number)?range.firstOrdinal+number-range.firstNumber:0;
}
extern "C" unsigned FindFestivalEffect(const Byte* property,uint32_t guid) noexcept {
    RewardPass::NativeError error;
    auto rows=activeFestivalRows(property);
    return rows?rows->findEffect(guid):UINT16_MAX;
}
using ExplicitFestival=void(*)(Byte*,uint16_t);
inline ExplicitFestival explicitFestival{},acceptedFestival{};
inline void StartFestival(Byte* manager,uint16_t ordinal) {
    if (ordinal<25 || ordinal>=32) return explicitFestival(manager,ordinal);
    // The accepted path clears timers and can end a running festival.
    // Reject missing supplemental data before either change.
    auto property=festivalProperty();
    if (!property) return;
    RewardPass::NativeError error;
    auto rows=activeFestivalRows(property);
    if (!rows || !rows->get(ordinal)) return;
    SetLastError(error.value);
    acceptedFestival(manager,ordinal);
    error.value=GetLastError();
}
extern "C" bool ActiveFestivalDisplay(unsigned ordinal,Byte* out) noexcept {
    if (ordinal>=32) return false;
    auto property=festivalProperty();
    if (!property) return false;
    RewardPass::NativeError error;
    auto rows=activeFestivalRows(property);
    auto row=rows?rows->get(ordinal):nullptr;
    if (!row) return false;
    memcpy(out,row+0x44,8); // FestivalName and FestivalIcon
    return true;
}
extern "C" uint32_t ActiveFestivalDecoration(unsigned ordinal) noexcept {
    if (ordinal>=32) return 0;
    auto property=festivalProperty();
    if (!property) return 0;
    RewardPass::NativeError error;
    auto rows=activeFestivalRows(property);
    auto row=rows?rows->get(ordinal):nullptr;
    uint32_t guid{};
    if (row) memcpy(&guid,row+0x7c,sizeof guid);
    return guid;
}
extern "C" Byte ActiveFestivalProtection(const Byte* property,unsigned ordinal,unsigned incident) noexcept {
    RewardPass::NativeError error;
    auto rows=activeFestivalRows(property);
    auto row=rows?rows->get(ordinal):nullptr;
    return row && incident<5?row[0x1c+incident]:0;
}
extern "C" bool ActiveFestivalWarning(const Byte* property,unsigned ordinal,Byte* out) noexcept {
    RewardPass::NativeError error;
    auto rows=activeFestivalRows(property);
    auto row=rows?rows->get(ordinal):nullptr;
    if (!row) return false;
    memcpy(out,row+8,4);
    memcpy(out+8,row+0x10,8);
    return true;
}
extern "C" bool ActiveFestivalValues(const Byte* property,unsigned ordinal,Byte* out) noexcept {
    RewardPass::NativeError error;
    auto rows=activeFestivalRows(property);
    auto row=rows?rows->get(ordinal):nullptr;
    if (!row) {
        memset(out,0,8);
        return false;
    }
    memcpy(out,row,8); // start and end notifications
    memcpy(out+0x18,row+0x18,4); // attractiveness
    return true;
}
extern "C" int ChooseFestival(const Byte* property,unsigned ordinal,Byte* manager,const Byte* generator) {
    if (!nmb::festivals::FestivalPublished.load(std::memory_order_acquire)) return -2;
    RewardPass::NativeError error;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    return ticket?ticket->festivals.choose(property,ordinal,manager,generator):-2;
}
#endif
extern "C" uint32_t AllowedFestivals(const Byte* property,unsigned ordinal) noexcept {
    RewardPass::NativeError error;
    if (ordinal>=32) return 0;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    if (!ticket) return 0;
    auto mask=ticket->festivals.get(property,ordinal);
    return mask && pinGameplay(pass)==ticket?*mask:0;
}

namespace work {
inline void* (*destroy)(Byte*,unsigned){};
inline void* Destroy(Byte* p,unsigned flags) {
    {
        RewardPass::NativeError error;
        if (auto pass=current())
            if (auto ticket=pass->capture()) ticket->workforce.retire(p);
    }
    return destroy(p,flags);
}
extern "C" {
    void WorkforceScan();
    inline void (*WorkforceOriginal)(){};
}
inline Byte* entry{};
inline RegionTable::Conversion text{};
inline const Byte* afterFormat{};
__declspec(noinline) inline void* Format(void* out,uint16_t ordinal) {
    auto pc=_ReturnAddress();
    auto error=GetLastError();
    auto pass=current();
    if (pass && pc==afterFormat && ordinal>=8 && ordinal<32) {
        RewardPass::NativeError saved;
        auto ticket=pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
        if (ticket) {
            SetLastError(error);
            auto result=ticket->regions().formatOrdinal(text,out,ordinal);
            saved.value=GetLastError();
            return result;
        }
    }
    SetLastError(error);
    return text.format(out,ordinal);
}
struct Result { float modifier,value; unsigned ordinal,required; };
static_assert(sizeof(Result)==16 && offsetof(Result,ordinal)==8);

// Enter only after the native scan missed all eight low bits. Return
// scalars, never the temporary projection or a pointer to a tier.
extern "C" Byte* ResolveWorkforce(const Byte* building,const Byte* property,Result* out,unsigned tier) noexcept {
    RewardPass::NativeError error;
    auto absent=entry+0x54; // original missing-property return
    uint32_t mask{};
    memcpy(&mask,building+0x70,4);
    if (!mask || (mask&255)) return absent;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    auto lease=ticket?ticket->workforce.pin(property):nullptr;
    auto view=lease?lease->select(mask):nullptr;
    if (!view) return absent;
    auto ordinal=static_cast<unsigned>(std::countr_zero(mask));
    auto& row=view->rows[ordinal];
    auto resume=entry+0xbd; // no tier requested
    float value{};
    if (out->required) {
        resume=entry+0x41; // missing tier
        for (auto p=row.begin;p!=row.end;++p) if (p->guid==tier) {
            value=p->value;
            resume=entry+0x3a; // original UCOMISS including zero and NaN
            break;
        }
    }
    if (pinGameplay(pass)!=ticket || ticket->workforce.pin(property)!=lease) return absent;
    out->modifier=row.modifier;
    out->value=value;
    out->ordinal=ordinal;
    return resume;
}
}

namespace visitors {
inline Byte* (*getter)(Byte*){};
inline uint32_t (*select)(Byte*){};
inline const Byte* after{};
__declspec(noinline) inline Byte* Getter(Byte* asset) {
    auto pc=_ReturnAddress();
    auto native=getter(asset);
    if (!SpecialistSelection::active()) return native;
    return static_cast<Byte*>(const_cast<void*>(SpecialistSelection::property(pc,after,native)));
}
inline uint32_t Select(Byte* visitor) {
    RewardPass::NativeError error;
    auto pass=current();
    auto ticket=pass && pinGameplay?pinGameplay(pass):RewardPass::Ticket{};
    SetLastError(error.value);
    auto invoke=[&] {
        auto result=select(visitor);
        error.value=GetLastError();
        return result;
    };
    if (!pass || (!ticket && !pass->regionalStarted()) || (ticket && !ticket->regions().count)) return invoke();
    // With no usable generation, exit at the selector's null-property
    // branch. The region WORD is loaded only after that branch.
    auto result=SpecialistSelection::select(ticket?&ticket->specialists:nullptr,invoke);
    return ticket && pinGameplay(pass)==ticket?result:0;
}
}

// Both readers call Reset first, then resolve their own XML parent.
// Capture the latter result without repeating a stateful game lookup.
template<auto Kind>
struct MapCallbacks {
    inline static void (*defaults)(Byte*,Byte*){};
    inline static decltype(reader) read{};
    inline static decltype(clone) copy{};
    inline static decltype(destroy) drop{};
    inline static Byte* (*parent)(Byte*){};
    inline static void (*reset)(Byte*){};
    inline static const Byte *afterParent{},*afterDefaults{},*defaultMatrix{};
    struct Frame {
        Byte* property;
        generation::ParentResult inherited{};
        Frame* previous=active;
        explicit Frame(Byte* value):property(value){active=this;}
        ~Frame(){active=previous;}
    };
    inline static thread_local Frame* active{};
    __declspec(noinline) static void Defaults(Byte* target,Byte* xml) {
        auto pc=_ReturnAddress();
        auto pass=current();
        if (!pass || target!=defaultMatrix) return defaults(target,xml);
        RewardPass::NativeError error;
        pass->withdrawDefaults(Kind);
        auto ticket=pc==afterDefaults && RewardPass::Load::initialRegistry(pass)?
            RewardPass::Dispatch::producer(*pass):RewardPass::Ticket{};
        SetLastError(error.value);
        defaults(target,xml);
        error.value=GetLastError();
        if (!ticket || pass->capture()!=ticket) return;
        std::shared_ptr<const RewardCatalog::Seed> seed;
        try {
            if (RewardPass::Load::initialRegistry(pass)) seed=ticket->refresh(Kind,target,xml);
        } catch (const std::bad_alloc&) {}
        if (seed) pass->remember(Kind,ticket,std::move(seed));
        else pass->retire(ticket);
    }
    static Byte ReadMap(Byte* p,Byte* xml) {
        auto pass=current();
        if (!pass) return read(p,xml);
        Frame scope(p);
        return pass->readMap(Kind,p,xml,scope.inherited,read);
    }
    __declspec(noinline) static Byte* Parent(Byte* p) {
        auto pc=_ReturnAddress();
        auto result=parent(p);
        if (active && active->property==p && pc==afterParent) {
            active->inherited={result,true};
        }
        return result;
    }
    __declspec(noinline) static void Reset(Byte* p) {
        // The reader's reset returns exactly MOV RCX,reg / CALL rel32
        // before its parent return PC. Other resets invalidate the row.
        if (!active || active->property!=p || _ReturnAddress()!=afterParent-8) {
            RewardPass::NativeError error;
            if (auto pass=current()) pass->release(p);
        }
        reset(p);
    }
    static Byte* Copy(Byte* p,void* asset) {
        auto pass=current();
        return pass?pass->cloneProperty(p,asset,copy):copy(p,asset);
    }
    static void* Drop(Byte* p,unsigned flags) {
        auto pass=current();
        return pass?pass->destroyProperty(p,flags,drop):drop(p,flags);
    }
};
#endif

// One host registration. The provider borrows a stable scheduler owner
// for the full native invocation and is published only after activation.
class Group final {
    Byte *image_,*table_;
    bool steam_;
    const HookRegistry* owner_{};
    bool checked_{};
    bool validate(const HookRegistry& registry,Phase phase,HookRegistry* stage=nullptr) const {
        if (provider || registry.rejection() || (!stage && owner_!=&registry)) return false;
#ifdef NMB_ENUM_REGION_TRIAL
        Byte code[0x1f61];
#else
        Byte code[0x180];
#endif
        auto address=[&](unsigned rva){return image_+rva+(steam_?0x39b0u:0);};
        auto slot=[&](unsigned index,unsigned rva) {
            Byte* value{};
            return Guard::read(table_+index*8,&value,8) && value==address(rva);
        };
        auto dependency=[&](Byte* p,size_t size,const char* hash) {
            auto start=reinterpret_cast<uintptr_t>(p);
            auto overlaps=[&](HookRange r){return r.begin<start+size && start<r.end;};
            for (auto& h:registry.hooks()) if (overlaps(*guarded_range(h))) return false;
            bool reserved=false;
            for (auto r:registry.reservations()) if (overlaps(r)) {
                if (stage || reserved || r.begin!=start || r.end!=start+size) return false;
                reserved=true;
            }
            if (stage) stage->reserve(p,0,size);
            else if (!reserved) return false;
            return !hash || Guard::verify({"dependency",p,nullptr,nullptr},code,size,hash,Phase::Original);
        };
        if (!slot(1,0x2364ef0) || !slot(8,0x23650f0) || !slot(0,0x2364dd0) || !slot(3,0x2364e40) ||
            !dependency(table_,0x48,nullptr) ||
            !dependency(address(0x2364e40),0xa7,"4772fdad442c2c77b090823081678a885db838229177e5aa59afd6c1873e80c5") ||
            !dependency(address(0x2365070),0x7e,"12a9ba4d1a4b1ad0a6bddd92b49b97560ff5ef4564a2976dcd17e43b63fac9ff")) return false;
        auto add=[&]<class F>(unsigned rva,size_t length,const char* u,const char* s,const char* name,F detour,F& original) {
            // The clone starts two bytes beyond the parent resolver.
            // Guard accepts only a regular five-byte jump, never patch-above.
            unsigned before=rva==0x23650f0?0u:5u;
            auto entry=Guard::Entry::Five;
#ifdef NMB_ENUM_REGION_TRIAL
            if (rva==0xab3fc8) { before=0; entry=Guard::Entry::Eight; }
            if (rva==0x2266e10) entry=Guard::Entry::Eight;
            if (rva==0x9afef6) { before=0; entry=Guard::Entry::Newspaper; }
            if (rva==0x7970a0) { before=0; entry=Guard::Entry::HarborLists; }
            if (rva==0xb0d6f8) { before=0; entry=Guard::Entry::HarborLimit; }
            if (rva==0xb0d729) { before=0; entry=Guard::Entry::Seven; }
            if (rva==0xc74d32) before=0;
            if (rva==0x20ec1a0) entry=Guard::Entry::Six;
            if (rva==0x2268110 || rva==0x2268200 || rva==0x22683b0 ||
                rva==0x20ebfa0 || rva==0x20ec640) entry=Guard::Entry::RelativeJump;
            if (rva==0x2267170) entry=Guard::Entry::RelativeJump;
            if (rva==0x212a630) before=0;
            if (rva==0x212a300 || rva==0x212a3e0) entry=Guard::Entry::RelativeJump;
            if (rva==0x10142bd || rva==0x10144e4) { before=0; entry=Guard::Entry::Eight; }
            if (rva==0x1014dae) { before=0; entry=Guard::Entry::TransferRoute; }
            if (rva==0x229f2c0 || rva==0x8a9800 || rva==0x8aa749 || rva==0x8ab286 || rva==0x8ab65c) before=0;
            if (rva==0x284f8b9) { before=0; entry=Guard::Entry::Six; }
            if (rva==0x208cff0) before=0;
            if (rva==0x208dd50) entry=Guard::Entry::RelativeJump;
            if (rva==0x689a526 || rva==0x1062dc1 || rva==0x1062dcb || rva==0x1062e6c) {
                entry=rva==0x689a526?Guard::Entry::Seven:Guard::Entry::Eight;
                before=0;
            }
            if (rva==0x2462679) { before=0; entry=Guard::Entry::PopupLong; }
            if (rva==0x245b603) { before=0; entry=Guard::Entry::PopupShort; }
            if (rva==0x245bd83) { before=0; entry=Guard::Entry::PopupShort; }
            if (rva==0x2ef51c5) { before=0; entry=Guard::Entry::PopupShort; }
            if (rva==0x1059a00) { before=0; entry=Guard::Entry::Five; }
            if (rva==0x1059a54) { before=0; entry=Guard::Entry::Five; }
            if (rva==0x252959c) { before=0; entry=Guard::Entry::Five; }
            if (rva==0xaea1e9) { before=0; entry=Guard::Entry::Five; }
            if (rva==0x2691eb0) { before=0; entry=Guard::Entry::Six; }
            if (rva==0x2692164) { before=0; entry=Guard::Entry::Eight; }
            if (rva==0x2692960) { before=0; entry=Guard::Entry::Six; }
            if (rva==0x2692be8) { before=0; entry=Guard::Entry::Eight; }
            if (rva==0x21959b0 || rva==0x2195a80 || rva==0x2195c60 ||
                rva==0x22974e0 || rva==0x2297590 || rva==0x2297730 ||
                rva==0x23009f0 || rva==0x2301290) entry=Guard::Entry::RelativeJump;
            if (rva==0x23009f0) before=0;
            if (rva==0x2290520 || rva==0x22905f0 || rva==0x2290790 || rva==0x22b13d0)
                entry=Guard::Entry::RelativeJump;
            if (rva==0x22b0ab0 || rva==0xb895bb || rva==0xc4accc) before=0;
            if (rva==0x116c3e0) { before=0; entry=Guard::Entry::RelativeJump; }
            if (rva==0x117c181) { before=0; entry=Guard::Entry::Eight; }
            if (rva==0x117ddb9) { before=0; entry=Guard::Entry::Five; }
            if (rva==0x117ebfc) { before=0; entry=Guard::Entry::Five; }
            if (rva==0x11732f6) { before=0; entry=Guard::Entry::Seven; }
            if (rva==0xa4c6e0) { before=0; entry=Guard::Entry::Eight; }
            if (rva==0xcb5352) { before=0; entry=Guard::Entry::Seven; }
            if (rva==0x6d5a534) { before=0; entry=Guard::Entry::Seven; }
            if (rva==0x24a6434 || rva==0x24ac641) {
                before=0;
                entry=rva==0x24a6434?Guard::Entry::Eight:Guard::Entry::Seven;
            }
            if (rva==0x23b9924) before=0;
            if (rva==0x263e5e6 || rva==0x263ed94 || rva==0x263e640 || rva==0x263f24e) {
                entry=(rva==0x263e640 || rva==0x263f24e)?Guard::Entry::Seven:Guard::Entry::Eight;
                before=0;
            }
            if (rva==0x20bf660 || rva==0x258dd4c) before=0;
            if (rva==0x20bb0d0 || rva==0x20c0a40) entry=Guard::Entry::RelativeJump;
            if (rva==0x2303de0) entry=Guard::Entry::RelativeJump;
            if (rva==0x2299b60 || rva==0x2299be0) before=0;
            if (rva==0x246257a || rva==0x2462623 || rva==0x275e4e4 || rva==0x275e55f) {
                before=0;
                if (rva==0x2462623 || rva==0x275e55f) entry=Guard::Entry::Eight;
            }
            if (rva==0x263decf) before=0;
            if (rva==0x15d27ef || rva==0x6dcaef2) {
                entry=rva==0x15d27ef?Guard::Entry::ProductRegion:Guard::Entry::Seven;
                before=0;
            }
            if (rva==0x24aa3aa || rva==0x24aafe0 || rva==0x24ac150) {
                entry=rva==0x24ac150?Guard::Entry::Seven:Guard::Entry::Eight;
                before=0;
            }
            if (rva==0x24a67ab || rva==0x24a4370 || rva==0x24a6b58 || rva==0x24a864d) {
                before=0;
                entry=rva==0x24a864d?Guard::Entry::Eight:Guard::Entry::Seven;
            }
            if (rva==0x2373df0 || rva==0x2373f50 || rva==0x23741d0 || rva==0x21927f0)
                entry=Guard::Entry::RelativeJump;
            if (rva==0x2373f50 || rva==0x2191920 || rva==0x21927f0) before=0;
            if (rva==0x2251650 || rva==0x18caf50) entry=Guard::Entry::RelativeJump;
            if (rva==0x2250060 || rva==0x6eb3400 || rva==0x89cba7) before=0;
            if (rva==0x79c440) entry=Guard::Entry::Six;
            if (rva==0x79c4e4) { before=0; entry=Guard::Entry::Nine; }
            if (rva==0x89cba7) entry=Guard::Entry::Eight;
            if (rva==0xabac59 || rva==0xabde8a) {
                entry=Guard::Entry::Eight;
                before=0;
            }
            if (rva==0x18724ba) {
                entry=Guard::Entry::Seven;
                before=0;
            }
            if (rva==0x2273f00 || rva==0x2273f80) before=0;
            // The festival reader touches reset and ends one byte before
            // the resolver. Neither can use MinHook's patch-above form.
#ifdef NMB_ENUM_FESTIVAL_TRIAL
            if (rva==0x20580b4) { before=0; entry=Guard::Entry::Six; }
            if (rva==0x2097ea4) { before=0; entry=Guard::Entry::Nine; }
            if (rva==0x1928314 || rva==0x19285c1 || rva==0x19285d6) before=0;
            if (rva==0x19285c1) entry=Guard::Entry::Seven;
            if (rva==0x19285d6) entry=Guard::Entry::Eight;
            if (rva==0x1093454) { before=0; entry=Guard::Entry::Seven; }
            if (rva==0x792f00) { before=0; entry=Guard::Entry::FestivalStart; }
            if (rva==0x24182a2 || rva==0x283c21a) before=0;
            if (rva==0x793340 || rva==0x793374 || rva==0x7954a0 || rva==0x7954e5) before=0;
            if (rva==0x7954e5) entry=Guard::Entry::Six;
            if (rva==0x794c8b || rva==0x795110 || rva==0x7928cd || rva==0x792b61 || rva==0x793ae8 || rva==0xfb7511) before=0;
#endif
            if (rva==0x794984 || rva==0x22791c0 || rva==0x2279530 || rva==0xa66e92) before=0;
            if (rva==0x794984 || rva==0xa66e92 || rva==0x20120e0) entry=Guard::Entry::Seven;
            if (rva==0x2279530 || rva==0x225e530 || rva==0x225e600 || rva==0x225e7f0 || rva==0x21025c0) entry=Guard::Entry::RelativeJump;
            if (rva==0x22791c0 || rva==0x2183200 || rva==0x2186de0) entry=Guard::Entry::Six;
            // The generator reset ends immediately at the reader.
            if (rva==0x22a81d0 || rva==0x23581d0) before=0;
            if (rva==0x217d5e0 || rva==0x2186bc0 || rva==0x22a8600 || rva==0x225c9c0) entry=Guard::Entry::RelativeJump;
#endif
            auto target=address(rva);
#ifdef NMB_ENUM_REGION_TRIAL
            if (steam_ && rva==0x9afef6) target=image_+0x9b3846;
            if (steam_ && (rva==0x796d70 || rva==0x7970a0)) target=image_+rva+0x3970;
            if (steam_ && (rva==0xb0d650 || rva==0xb0d6f8 || rva==0xb0d729)) target=image_+rva+0x39a0;
            if (steam_ && rva==0xc74d32) target=image_+0xc786d2;
            if (steam_ && rva==0xab3fc8) target=image_+0xab7968;
            if (steam_ && (rva==0x10142bd || rva==0x10144e4 || rva==0x1014dae)) target=image_+rva+0x39a0;
            if (steam_ && (rva==0x8a9800 || rva==0x8aa749 || rva==0x8ab286 || rva==0x8ab65c)) target=image_+rva+0x3950;
            if (steam_ && rva==0x284f8b9) target=image_+0x2853199;
            if (steam_ && rva==0x689a526) target=image_+0x68bcfad;
            if (steam_ && (rva==0x1062dc1 || rva==0x1062dcb || rva==0x1062e6c)) target=image_+rva+0x39a0;
            if (steam_ && rva==0x2ef51c5) target=image_+0x2ef8aa5;
            if (steam_ && rva==0x1059a00) target=image_+0x105d3a0;
            if (steam_ && rva==0x1059a54) target=image_+0x105d3f4;
            if (steam_ && rva==0x252959c) target=image_+0x252cf0c;
            if (steam_ && rva==0xaea1e9) target=image_+0xaedb89;
            if (steam_ && rva==0x2691eb0) target=image_+0x2695790;
            if (steam_ && rva==0x2692164) target=image_+0x2695a44;
            if (steam_ && rva==0x2692960) target=image_+0x2696240;
            if (steam_ && rva==0x2692be8) target=image_+0x26964c8;
            if (steam_ && (rva==0xb895bb || rva==0xc4accc)) target=image_+rva+0x39a0;
            if (steam_ && rva==0x116c3e0) target=image_+0x116fd80;
            if (steam_ && rva==0x117c181) target=image_+0x117fb21;
            if (steam_ && rva==0x117ddb9) target=image_+0x1181759;
            if (steam_ && rva==0x117ebfc) target=image_+0x118259c;
            if (steam_ && rva==0x11732f6) target=image_+0x1176c96;
            if (steam_ && rva==0xa4c6e0) target=image_+0xa50030;
            if (steam_ && rva==0xcb5352) target=image_+0xcb8cf2;
            if (steam_ && rva==0x6d5a534) target=image_+0xf72d774;
            if (steam_ && rva==0x258dd4c) target=image_+0x25916bc;
            if (steam_ && (rva==0x275e4e4 || rva==0x275e55f)) target=image_+rva+0x38e0;
            if (steam_ && rva==0x15d27ef) target=image_+0x15d61af;
            if (steam_ && rva==0x6dcaef2) target=image_+0xf778e22;
            if (steam_ && rva>=0x263decf && rva<=0x263f24e) target=image_+rva+0x38e0;
            if (steam_ && (rva==0x24ac150 || rva==0x24aafe0 || rva==0x24aa350 || rva==0x24aa3aa ||
                           rva==0x24a3d30 || rva==0x24a4370 || rva==0x24a6434 || rva==0x24a6700 ||
                           rva==0x24a67ab || rva==0x24a6b58 || rva==0x24a864d || rva==0x24ac641 || rva==0x24bafe0))
                target=image_+rva+0x3970;
            if (steam_ && (rva==0x89b9a0 || rva==0x89cba7)) target=image_+rva+0x3950;
            if (steam_ && (rva==0x79c440 || rva==0x79c4e4)) target=image_+rva+0x3970;
            if (steam_ && rva==0x18caf50) target=image_+0x18ce910;
            if (steam_ && rva==0x6eb3400) target=image_+0xf7fd478;
            if (steam_ && (rva==0x1872380 || rva==0x18724ba)) target=image_+rva+0x39c0;
            if (steam_ && (rva==0xabac59 || rva==0xabde8a)) target=image_+rva+0x39a0;
#ifdef NMB_ENUM_FESTIVAL_TRIAL
            if (steam_ && (rva==0x20580b4 || rva==0x2097ea4)) target=image_+rva+0x39b0;
            if (steam_ && (rva==0x1928314 || rva==0x19285c1 || rva==0x19285d6))
                target=image_+rva+0x39c0;
            if (steam_ && rva==0x1093454) target=image_+0x1096df4;
            if (steam_ && rva==0x792f00) target=image_+0x796870;
            if (steam_ && rva==0x24182a2) target=image_+0x241bc52;
            if (steam_ && rva==0x283c21a) target=image_+0x283fafa;
            if (steam_ && (rva==0x793340 || rva==0x793374 || rva==0x7954a0 || rva==0x7954e5))
                target=image_+rva+0x3970;
            if (steam_ && (rva==0x794c8b || rva==0x795110 || rva==0x7928cd || rva==0x792b61 || rva==0x793ae8))
                target=image_+rva+0x3970;
            if (steam_ && rva==0xfb7511) target=image_+0xfbaeb1;
#endif
            if (steam_ && rva==0x794984) target=image_+0x7982f4;
            if (steam_ && rva==0xa66e92) target=image_+0xa6a7e2;
            if (steam_ && rva==SpecialistSelection::ubisoft.selector) target=image_+SpecialistSelection::steam.selector;
#endif
            HookSpec spec{name,target,reinterpret_cast<void*>(detour),reinterpret_cast<void**>(&original),
                          before,length};
            if (!Guard::available(registry,std::array{spec},nullptr,false) ||
                !Guard::verify(spec,code,length,steam_?s:u,phase,entry)) return false;
            if (stage) return stage->require(spec);
            for (auto& h:registry.hooks())
                if (h.target==spec.target && h.detour==spec.detour && h.original==spec.original &&
                    h.guarded_before==spec.guarded_before && h.guarded_after==length && !strcmp(h.id,name)) return true;
            return false;
        };
#ifdef NMB_ENUM_REGION_TRIAL
        auto mapSlot=[&](Byte* table,unsigned index,unsigned rva,unsigned steamRva=0) {
            Byte* value{};
            return Guard::read(table+index*8,&value,8) && value==(steam_ && steamRva?image_+steamRva:address(rva));
        };
        {
            if (!dependency(image_+(steam_?0x52c2000:0x52bebe0),0x48,nullptr) ||
                !mapSlot(image_+(steam_?0x52c2000:0x52bebe0),0,0x20bf570) ||
                !mapSlot(image_+(steam_?0x52c2000:0x52bebe0),1,0x20bfd20) ||
                !mapSlot(image_+(steam_?0x52c2000:0x52bebe0),3,0x20bf660) ||
                !mapSlot(image_+(steam_?0x52c2000:0x52bebe0),8,0x20c0ac0) ||
                !dependency(image_+(steam_?0x20c2470:0x20beac0),0x82e,steam_?
                    "83968a599441ca20fcceca01af110ec4be2f9f59e571ffa30510db312497219a":
                    "8f8c8c9b7bc237d1ec6f770f4be45fa7331dadfed666d0dab68183f4edc30fee") ||
                !dependency(image_+(steam_?0x20c2f20:0x20bf570),0x34,steam_?
                    "f41ac248dfebe09350c6e6ee6a05121171c6bf1af61b7caffe6ae155f9c6bbd6":
                    "37bd5c489e10fb1551447dc06a39e47866c9aeb194e213e773e97d2ba27470bf") ||
                !dependency(image_+(steam_?0x20c44c0:0x20c0b10),0x50f,steam_?
                    "5aa45e0785961bb6bd9108ec3a94205ad8041cd6d9cffd77b12066665f63bf44":
                    "5aa45e0785961bb6bd9108ec3a94205ad8041cd6d9cffd77b12066665f63bf44") ||
                !dependency(image_+(steam_?0x20c49d0:0x20c1020),0x2c,steam_?
                    "c1db4b1e20659bd87122f31463e0341469dfa090873ecfd7e58d997910652822":
                    "dcac97ef2beb98437121e68d7d38ccf5256015e8d046782101f5f2b77a387ff1") ||
                !dependency(image_+(steam_?0xfc60ec0:0x73ab0b0),steam_?0x85:0x8b,steam_?
                    "daabda7a212a744369a0a383ead81a5ec131d147a1fdfbd58c70653f06c82ab0":
                    "3f94c8986ebbeaa482a5ed4d027731f68b67b6ab5a1d16d50b62f51175113f2d") ||
                !dependency(image_+(steam_?0xfc60d30:0x73a8ac0),steam_?0x163:0x16a,steam_?
                    "1387878f14105a08dafd08b9f2f85040719cab3ecd3685a5527699a633314108":
                    "e380c10da43b1729a2cd043dc7d5ea7c936905241925b71b57da5d8d026723ac") ||
                !add(0x20bb0d0,0x9,
                    "8fca0ae012cfc8de284eaefdca896869e89419fe6bb31b6eebe22972760f0be7",
                    "63fcffd1f3f0556697d1003767f3c14da2039fd3c064ad795975a601513075b0",
                    "enum.filter.trade.row",TradeRow,tradeRow) ||
                !add(0x20bf5b0,0xad,
                    "b83c2e20aaf09c2257d8b3ccc701718bbe79bf488d060593360639b88ee963ff",
                    "2523e4abfa8f1f392850b13835b0a96b540bc965244bd8a0ee9bc2b570d9bba8",
                    "enum.filter.trade.destroy",TradeField::Destroy,TradeField::destroy) ||
                !add(0x20bf660,0x6b6,
                    "3b933763804b8ad7fbd96555e102c638e393b1db434775d2069d940a64f9b26a",
                    "b7c482ab8c5efb17f4231821a147722bd35b715727613edaa381625c20748c65",
                    "enum.filter.trade.reset",TradeFilters::Reset,TradeFilters::reset) ||
                !add(0x20bfd20,0xd15,
                    "991a9c9b10a3780a78ed99848008c403372c153bb9bedaed2288dcfdffcd8ed4",
                    "7366b4cde2d270fbaa497d4485f2350b6ee522c99356d010d47ed51697fcbdd6",
                    "enum.filter.trade.read",TradeFilters::Read,TradeFilters::read) ||
                !add(0x20c0a40,0x9,
                    "899ec1a6f9528df425ea82c73d8b696024d94f74b53f48959605d6e647bd5cd9",
                    "e353e53317a3b9a35670934669794ea867ddea601773d6adb67fc235a3c91918",
                    "enum.filter.trade.parent",TradeFilters::Parent,TradeFilters::parent) ||
                !add(0x20c0ac0,0x46,
                    "6f1464c7f88068106c970e4a1974a4c4d29239298cf8299d872f8eee87b0bd8d",
                    "0f7b0268bc6ba6c951f6da07e96be4c6652eda4c49ca09700c30fbbaa9e3ff7b",
                    "enum.filter.trade.clone",TradeFilters::Clone,TradeFilters::clone) ||
                !dependency(image_+(steam_?0x25914d0:0x258db60),0x1ec,steam_?
                    "21c3cf009ef0e24dca2af3c4e1f4225ade6650450189abd1b8d6a723e9501b7b":
                    "ba2035a9fc7c48cb31c72d12b9bf0f2051d1e94a9ad1f5fbc740b234662ee2a2") ||
#ifdef NMB_ENUM_CANDIDATES_TRIAL
                // The participant display owns the remaining [DB6h,F95h) of this panel.
                !add(0x258dd4c,0xbca,
                    "c80cee5412ab02de991be385c7ac00584659a1c6abbe48b72b4ea4fd1f205404",
                    "b3735886c39776c85eedba10be713a4df3480d78eb438fb9cf69e2202b81c1f4",
#else
                !add(0x258dd4c,0xda9,
                    "e3a25aaa22ec4ef812a0060c5acf90edac5fb1e21672b1bea814a29ace0db8a1",
                    "ae60221562b483dc25926b5e30d9202a8b42f8722abd7dabcbda8efb7a7b3149",
#endif
                    "enum.filter.trade.select",SelectTradeFilter,TradeFilterOriginal)) return false;
            if (!dependency(image_+(steam_?0x52eba10:0x52e4a78),0x48,nullptr) ||
                !mapSlot(image_+(steam_?0x52eba10:0x52e4a78),0,0x2299850) ||
                !add(0x2299850,0x62,
                    "e23bfedd344c76ff5ed76a5990904666e1f32a58e98e89dd4f1d7287c73e8139",
                    "aeae9db42fddaf863778b6cd8ed92718fdd81f9de0d0e421fd45bb82a9df76a1",
                    "enum.filter.items.drop",ItemFilters::Drop,ItemFilters::drop) ||
                !mapSlot(image_+(steam_?0x52eba10:0x52e4a78),3,0x22998c0) ||
                !add(0x22998c0,0xc7,
                    "f1d93f921335fe85a93701a4edeeeb4e58d9fc83dffbad9f180804572194c972",
                    "f1d93f921335fe85a93701a4edeeeb4e58d9fc83dffbad9f180804572194c972",
                    "enum.filter.items.reset",ItemFilters::Reset,ItemFilters::reset) ||
                !mapSlot(image_+(steam_?0x52eba10:0x52e4a78),1,0x2299990) ||
                !add(0x2299990,0x1cc,
                    "2218e90d4e2782471b7ee4ee27e4c69f50b5b547b1245a4024973ac72057d8a0",
                    "e37b46e8e29b081c13abf40a66a4ed1237313fc9034b8f266982d13120609c32",
                    "enum.filter.items.read",ItemFilters::Read,ItemFilters::read) ||
                !add(0x2299b60,0x7e,
                    "4d09dc8f6ca3f037d027ff8eac0d72a4bb640ed89ab77b5798836d153978a0f6",
                    "4d09dc8f6ca3f037d027ff8eac0d72a4bb640ed89ab77b5798836d153978a0f6",
                    "enum.filter.items.parent",ItemFilters::Parent,ItemFilters::parent) ||
                !mapSlot(image_+(steam_?0x52eba10:0x52e4a78),8,0x2299be0) ||
                !add(0x2299be0,0xe5,
                    "e6ecb33a901a690966dfd31fc4d02e3b19735f6bb2f7baf3adf99f3988811aa9",
                    "d83d3092db9f8e67beca564c93ff31bdd039032b4820dc9ea37545317ac2ad13",
                    "enum.filter.items.clone",ItemFilters::Clone,ItemFilters::clone) ||
                !dependency(image_+(steam_?0x52f23b0:0x52eec30),0x48,nullptr) ||
                !mapSlot(image_+(steam_?0x52f23b0:0x52eec30),0,0x23034d0) ||
                !add(0x23034d0,0x6b,
                    "4027a357c23ef18caea5a11547021e6ab683fbd1e60a071709cd1d485ffec5ad",
                    "4243d660cade8ad6bee2ae8e3887b85be1f37743f0132ef52118fdf78ed79015",
                    "enum.filter.kontor.drop",KontorFilters::Drop,KontorFilters::drop) ||
                !mapSlot(image_+(steam_?0x52f23b0:0x52eec30),3,0x2303540) ||
                !add(0x2303540,0x143,
                    "9234f3aba272857a27e4c29d086043961941fb4647113866ada320e4aef77840",
                    "9234f3aba272857a27e4c29d086043961941fb4647113866ada320e4aef77840",
                    "enum.filter.kontor.reset",KontorFilters::Reset,KontorFilters::reset) ||
                !mapSlot(image_+(steam_?0x52f23b0:0x52eec30),1,0x2303690) ||
                !add(0x2303690,0x742,
                    "a512109946cd8a8fffab2d4a9e7ee81da592d1d9af21f241f2db16f6c55d93dc",
                    "d42f29e1dd0ed00200b1e6beb5e4bc593b8bf4ed109919f25c4d6529eb9eff24",
                    "enum.filter.kontor.read",KontorFilters::Read,KontorFilters::read) ||
                !add(0x2303de0,0x9,
                    "d25170213d36466443b628d17431db9ac2d46036d34861da4a8ed2237dba7790",
                    "95dd8a5050e3963d0220fc69ae765be2c68a40d9b91b2d12d8c9a10a4e8439a1",
                    "enum.filter.kontor.parent",KontorFilters::Parent,KontorFilters::parent) ||
                !mapSlot(image_+(steam_?0x52f23b0:0x52eec30),8,0x2303e60) ||
                !add(0x2303e60,0x101,
                    "bb0c15f757844a53e8aae00a14dbd9ab67383bde025793bea6849f5335479282",
                    "1a05d0005c567aed35d4ad7c84a9d5bc9cbca94e83318bb1cd5d8d0ce8292d20",
                    "enum.filter.kontor.clone",KontorFilters::Clone,KontorFilters::clone) ||
                !dependency(image_+(steam_?0x184cf6c0:0x77eace0),steam_?0x8c:0x85,steam_?
                    "7d1abf6bd9fafe528f2c96f582352e2be4819ec52f9b975489150ba9fff4ba73":
                    "6922277d7d53a0a07635fc1b6c9fecb6c4f7afa54c7c5eb05807bae2c2b1bc44") ||
                !dependency(image_+(steam_?0x24639e0:0x2460030),0x94,steam_?
                    "a1d3acd9218c367db2d939a143e2ad889597516a70831a19a3cb9f6e97bc8dfc":
                    "b1477d7b09c6d6f28bf2f6d840e580e6214ae280d89876a2f971d15649284e7e") ||
                !dependency(image_+(steam_?0x2465e80:0x24624d0),0xaa,steam_?
                    "d342941cc6b630a72b17f3624584dc3b44bd7cc9e8ca37eb1b95dce8bf22b7ad":
                    "5b81d2c307799b0fc396f24c6eb128620e0a58d733cd0c2e2eb276329a47f11d") ||
                !add(0x246257a,0x29,
                    "0a792b096009f4f5b960b5c4ffd4dad0be81f0114065aaf6f4ff1f36d3c618c6",
                    "0a792b096009f4f5b960b5c4ffd4dad0be81f0114065aaf6f4ff1f36d3c618c6",
                    "enum.filter.product",SelectProductFilter,ProductFilterOriginal) ||
                !dependency(image_+(steam_?0x2465f60:0x24625b0),0x73,steam_?
                    "e309807596e7294c5dd5191bb66119249b28a762ae6aa5d01f5211f5761e45ce":
                    "7b3bd1657c94d78f88c95269927a5c79fc27c1fa851d04622978a1c664dcc944") ||
                !add(0x2462623,0x29,
                    "3ab1bd80512d28849df6995938529cf8d03e6af1ce6794103f9da0e532af5dc7",
                    "3ab1bd80512d28849df6995938529cf8d03e6af1ce6794103f9da0e532af5dc7",
                    "enum.filter.item",SelectItemFilter,ItemFilterOriginal) ||
                !dependency(image_+(steam_?0x2761cf0:0x275e410),0xd4,steam_?
                    "50bf530d49a7daaf42308e09867245bef5f75b0d5c3ae7e39dbc2f69125e54ce":
                    "6799e841bca9280dc9aa3825f3992c99e140b4ddf76039d2f413cd945127e983") ||
                !add(0x275e4e4,0x7b,
                    "0dd2890e3bcc1728a3b93c4ece181b3cc6ab856c553ab479030c37a806c18af5",
                    "2a372a0fa1216df83c7ba3b30b0100997c854e18bb85219feb74ff26266e18d1",
                    "enum.filter.selected",SelectRegionalFilter,SelectedFilterOriginal) ||
                !add(0x275e55f,0x220,
                    "ef50409ce22495ebd98a3b00597bc97386c72dfe5d5f0bfa266acc3c95ce01fb",
                    "008ea9da8259511b0e0d844bc1e3e0dec9469959107718225ed3f92bb5cdae19",
                    "enum.filter.subfilter",CheckSubfilter,SubfilterOriginal)) return false;
            if (!dependency(image_+(steam_?0x2466000:0x2462650),0x29,steam_?
                    "0785fad2142e503377431acd65743880ccf7f0ace54c4cdb97e0b631bfdea4e0":
                    "3dd9cce106fd12e926989551b0dc6796100a5add652a42a47f6d36ab6b6d8555") ||
                !add(0x2462679,0x17,
                    "dcf8d8f22f3aaebb6a6373b6b1206023f13830498158f7e1eb9397c7cff47094",
                    "dcf8d8f22f3aaebb6a6373b6b1206023f13830498158f7e1eb9397c7cff47094",
                    "enum.list.PopupMain",SelectPopupMain,PopupMainOriginal) ||
                !dependency(image_+(steam_?0x245ef60:0x245b5b0),0x53,steam_?
                    "9694a8707a3ef38c6fcc98f992dac6d8dc96ca6f25f40a27aca5c5b9e1663574":
                    "b206f8f0e4df8a31c51ae61476ad6284d8f468457006476361edbf3feca52ebd") ||
                !add(0x245b603,0x1b,
                    "a62436d9a561fcfa8f204340de2e5605cc24d20a6e499de31ca69d2328f0c62f",
                    "14fa5055042f64e18e174f9efc1389eb1978d0822ab86deb92eaeea65b29233c",
                    "enum.list.PopupLeft",SelectPopupLeft,PopupLeftOriginal) ||
                !dependency(image_+(steam_?0x245f700:0x245bd50),0x33,steam_?
                    "7faf1b41c8311ab11735d8d4837acbe2b1b26462740b06e811657d832b449bcf":
                    "0b967f1fbf266f5028cb0ddf461b916f5c3512a718443a000183c7ac5ff95f51") ||
                !add(0x245bd83,0x1a,
                    "c361b1bb80656f2e6a472e0cc9a307edf93130550f121efab1bb53d4a9955a6d",
                    "e0903bcc8876aa69848c6ec868c0432047a7550afbf6a462d2be2a1a31bbb5b1",
                    "enum.list.PopupRight",SelectPopupRight,PopupRightOriginal) ||
                !dependency(image_+(steam_?0x2ef8a5e:0x2ef517e),0x47,steam_?
                    "5e62ad8ee17d92da4e6f9ee666867983a5d0ff43c4c53ec5b1601d4bc6f3036f":
                    "8157278cdf68e04a5af53d92ce3642b4dcd0e36bc55ac60f9e5cbd619ceec851") ||
                !add(0x2ef51c5,0x48,
                    "91240856e22846ab0fcd739540c014e377c31fbf78fe73a0448fe08830ca8394",
                    "b624eb952a5a667e2abdec61f363393ffaac60f557767f576a5134b0e0649e4a",
                    "enum.list.PopupOpen",SelectPopupOpen,PopupOpenOriginal) ||
                !add(0x1059a00,0x54,
                    "dfacda1eada4793f955c0f50d8c40686789f29f1c8f13848853b4c4ee58b4dca",
                    "01c6d283c0fb5a483e7fec022e7b8027f7783e94eb0551ce144909cfd0b69f6a",
                    "enum.list.CraftListFrame",CraftOutput,craftOutput) ||
                !add(0x1059a54,0x140,
                    "3af249d7f3ef342c9a13553d7cb662d1b759d46cb7502674f081440c6334b4b2",
                    "ebd6c13d1b94f5bb6e4478f22fc9ee3c5718caad62cbac40456b50d0031f550d",
                    "enum.list.CraftList",SelectCraftList,CraftListOriginal) ||
                !dependency(image_+(steam_?0x252ce80:0x2529510),0x8c,steam_?
                    "048c987fb04e43c0c85a90821aa8f88fc41aa6991b0b2c6276e5bc8bc16c8e65":
                    "f4fd8944d547ecda1577837aa7ca1de63318350a3dd49686a0a778ca7f01be79") ||
                !add(0x252959c,0x34,
                    "7b5def2c7ef0928fe99d312fb2336be7e668b357c90d63333a85533bdfdd4376",
                    "7b5def2c7ef0928fe99d312fb2336be7e668b357c90d63333a85533bdfdd4376",
                    "enum.list.CraftLookup",SelectCraftLookup,CraftLookupOriginal) ||
                !dependency(image_+(steam_?0xaeda50:0xaea0b0),0x139,steam_?
                    "139b1a0881563eb737f5c459b1a501d048e4c83e272fe661e38678103954c5a2":
                    "988f5f37cfafb467bcd31f71943b553ccb40e3fbe2c16e820c9c565d3deb555f") ||
                !add(0xaea1e9,0x1d,
                    "27b2fbbf66f7f19fa3ec26212eb709166adb11b35f39b58b615957976953060f",
                    "27b2fbbf66f7f19fa3ec26212eb709166adb11b35f39b58b615957976953060f",
                    "enum.list.CraftIndex",SelectCraftIndex,CraftIndexOriginal) ||
                !add(0x2691eb0,0x2b4,
                    "5f47b1a4de577d26bd60ef383510b2be61edf741b4c1f82cc273492e9a242349",
                    "85aec5d2a795b2753b37adb784bb8d8b466a24184972f7398aa8e36761f99877",
                    "enum.list.CommuterFirstFrame",Commute<0>,commute[0]) ||
                !add(0x2692164,0x7fb,
                    "4d42bd95d8990926738833e21bc3fc57b64d19d6e69798aaf456dc1b95c21ee2",
                    "ae999ea64da3f70b1e5be8111e99c4d28a807f3734975e2b32f8048d0e39a117",
                    "enum.list.CommuterFirst",SelectCommuterFirst,CommuterFirstOriginal) ||
                !add(0x2692960,0x288,
                    "a0c6386b10b8727daa5ab16342489ef55bfae1b27f7c7157689128d8bfc83469",
                    "49572103bc31ea658ef5dd1eb38b89df0cea466676bbb9ca0eab6310892ef50e",
                    "enum.list.CommuterSecondFrame",Commute<1>,commute[1]) ||
                !add(0x2692be8,0x61e,
                    "943cfc09973162f22ea7e9bb9a804a7cd7abc37c37e80b39ca4446f45ae5fe0b",
                    "b527638da2f2f29d1bb83339fe1611955a660ae001ed133256120e6fd1d252a7",
                    "enum.list.CommuterSecond",SelectCommuterSecond,CommuterSecondOriginal)) return false;
            auto tableArticles=image_+(steam_?0x52ec460:0x52e4f28);
            auto tableStates=image_+(steam_?0x52eae80:0x52e3998);
            auto signalSlot=[&](Byte* table,unsigned index,unsigned rva) {
                Byte* entry{};
                return Guard::read(table+8*index,&entry,8) && entry==address(rva);
            };
            // The session index leaf must preserve the property in R10.
            if (!add(0x9afef6,0x23,
                    "413a300b1d4d8b47eeefb59e831c91b0c83efcd1e784efabcd05b84c2934d10f",
                    "413a300b1d4d8b47eeefb59e831c91b0c83efcd1e784efabcd05b84c2934d10f",
                    "enum.newspaper.active",selection::CheckNewspaper,selection::NewspaperOriginal) ||
                !dependency(image_+(steam_?0x9b37e0:0x9afe90),0x66,steam_?
                    "9d02c7d731e38a4d8f76ceaef4a35af6c7a27d61238de496b5e32eb31061bc45":
                    "6525dedd9c7555a3471bf5dc9adedc726008627e37cbb6b67aee6068735e691f") ||
                !dependency(image_+(steam_?0x203d950:0x2039fa0),0x85,steam_?
                    "08d79e64df27985398220ec7fd9baf924949017873e4315f1fa37df9aeca28f7":
                    "08d79e64df27985398220ec7fd9baf924949017873e4315f1fa37df9aeca28f7") ||
                !dependency(image_+(steam_?0x9dd250:0x9d9900),0x2e,steam_?
                    "6af204351a361045054c6522e192722aa59ca5df067e25fa1c7b4a150a644820":
                    "ebbb311a21e46694c15bc240c17cc249dd10517bcf78e0bb9800efcac2fcf635")) return false;
            auto tableHarborManager=image_+(steam_?0x50d70d8:0x50d3a48);
            if (!dependency(tableHarborManager+8,8,nullptr) ||
                !mapSlot(tableHarborManager,1,0x796d70,0x79a6e0)) return false;
            auto tableHarborProps=image_+(steam_?0x52ed450:0x52e6288);
            if (!dependency(tableHarborProps,0x48,nullptr) ||
                !add(0x796d70,0x330,
                    "0d60e7d5262abf0bb1a53f21da56fda4eea8f4e119132a92880d766793a5e4f7",
                    "07e01caad7dd1a9af4f6a00fb2f77e48900d8d1be7274cc9f5f1e03eebb6ad85",
                    "enum.harbor.manager",BuildHarbor,buildHarbor) ||
                !add(0x7970a0,0x49d,
                    "447d7677944d2784ba678be3fee6b296f08746d186ee31397695596daea4b053",
                    "c43d66bb41937096d60ccaf737d17b6f510c90b35cfae9a38615cee583875eb4",
                    "enum.harbor.lists",SelectHarbor,HarborOriginal) ||
                !add(0xb0d650,0xa8,
                    "6510300db2f8a3f59d3b3255b7356398e719f644371c88113807dde0db4eb64f",
                    "3ae9d11af819c184ef7434070f15b87cce4be5c97a5ea7e547604b8ea2bc7de7",
                    "enum.harbor.takeover",Takeover,takeover) ||
                !add(0xb0d6f8,0x31,
                    "2c04e125bdba796763de1cdeb9b01c870f731d078115ea08d0b7479bff94d5d1",
                    "d49973195cd63c16eb61496977cd77f119c551bec63845542ad63cd734f99e61",
                    "enum.harbor.limit",AllowHarbor,HarborLimitOriginal) ||
                !add(0xb0d729,0x590,
                    "6bc5802a257770446bfa022871f39e65f74995b5082f9fae640f87dbfc68ac65",
                    "c7138efd8535d6500c89ccc4ba3c273fdbe9203f59243deae90e543b33797b8d",
                    "enum.harbor.exclude",ExcludeHarbor,HarborExcludeOriginal) ||
                !signalSlot(tableHarborProps,0,0x22680a0) ||
                !add(0x22680a0,0x62,
                    "bf5111d37095a48857cbce84e0cb1e339e6a1fbf744ee92fd52aa1f54bf862c4",
                    "c2333fc94f23e4864d4314c59b2a9f144086df9393e1925a330b30e4804ab1ee",
                    "enum.harbor.drop",HarborProps::Drop,HarborProps::drop) ||
                !signalSlot(tableHarborProps,3,0x2268110) ||
                !add(0x2268110,0x9,
                    "dca7926c8a9590c63a8f7cc9fa68bbeb7893dc279d1e6e7693b748e39abf6960",
                    "1e8eb1648626be9f1ac5d530f2a3e0321e447e90ab6dcc0c7b928ca9ec9204f9",
                    "enum.harbor.reset",HarborProps::Reset,HarborProps::reset) ||
                !signalSlot(tableHarborProps,1,0x2268200) ||
                !add(0x2268200,0x9,
                    "c3fc8a8877f3cd2d33d5fb49d281103627af3d5977a2de2299d95db913a02696",
                    "5d3668aea7bae5789cf6c7b693a88b946f3930bd493cede3d1533b5bdf1759f7",
                    "enum.harbor.read",HarborProps::Read,HarborProps::read) ||
                !add(0x22683b0,0x9,
                    "d7d4f950a61b48d10dceb47944273c69ca47a8678519322bb5569f2e44c7acb8",
                    "af7f09f15a98b7a18ead6e9637c51ef19dba10b846d665b307fadd558e10d5e5",
                    "enum.harbor.parent",HarborProps::Parent,HarborProps::parent) ||
                !signalSlot(tableHarborProps,8,0x2268430) ||
                !add(0x2268430,0xe4,
                    "b3ec1273ae38fbd65ab6914735d4557d5a78144987f47b6c2579fc45a3387df3",
                    "a6fdc150988c33caa1783c82d0843755fc631a0395bb497cd6c9fe3c3ac85c72",
                    "enum.harbor.clone",HarborProps::Clone,HarborProps::clone) ||
                !dependency(image_+(steam_?0x226add0:0x2267420),0x9ae,steam_?
                    "5ebe9af29776af5166511811ae5fcc5424656921e35eac18cdaacf5af65459bc":
                    "06f91d02c0f719170fe12199d37c882131a7deb86dafb5b0392d881af097fd18") ||
                !dependency(image_+(steam_?0x20d4600:0x20d0c50),0x24,steam_?
                    "9a5a7d74a7c2d6ba98d764788c2880ca9ec96a72d7f084500d66911dd629c079":
                    "99a5e58f04d3ba6416c3282a5db150b32913649eef64ae262b9ca1deec0e5929") ||
                !dependency(image_+(steam_?0x1834b690:0x76668f0),0xf3,steam_?
                    "d31aa835a3023d53a0ad19b1063cc4b57a7630888331ea61a0cce4f6c25c5f34":
                    "01b7facecd1c3bd882585408e6d55724c3e5d4c4092d03b1c994cf6109d3da53") ||
                !dependency(image_+(steam_?0x1834e5d0:0x7667790),0x1b5,steam_?
                    "78dc4c1c8bee37f69a634c62d921a48d3046ac80785c4bb8c936c644145cc373":
                    "86e4ea4af7fdb848544afb4e3c26eba45043fa599020f297d05cb51de1a6c694")) return false;
            auto tableOverlay=image_+(steam_?0x52c1318:0x52bde78);
            if (!dependency(tableOverlay,0x48,nullptr) ||
                !add(0xc74d32,0x11f,
                    "5d58feaba9673e745498403831fecae70844651c7bc20b1ef213afe2e7926a4f",
                    "300216fa0d39d780a35c2b4d36b3b235457aab7897cb00af6055845ecbe3cdc0",
                    "enum.overlay.color",SelectPathColor,PathColorOriginal) ||
                !signalSlot(tableOverlay,0,0x20ebf00) ||
                !add(0x20ebf00,0x34,
                    "fe0fc120eb673b7c9b582c99c9173b8b09c452c03a615bf7827726ea4dbc4c62",
                    "37ab8f2a54c1589299a22eb630db5f995e6ab86b93d14c34a2563eda16fdf609",
                    "enum.overlay.drop",Overlay::Drop,Overlay::drop) ||
                !signalSlot(tableOverlay,3,0x20ebfa0) ||
                !add(0x20ebfa0,0x9,
                    "786368c83ee265be45dcc0dbe65903e3a3899bf4acc05b4ac6d1384dab761562",
                    "4612fe5fee6684ec2a9e6418c77a548357e2fa23837bb6df5f4c42ad6a46eb9e",
                    "enum.overlay.reset",Overlay::Reset,Overlay::reset) ||
                !signalSlot(tableOverlay,1,0x20ec1a0) ||
                !add(0x20ec1a0,0x498,
                    "bb81020fdea9f1d3513ddb615e98aacfdc4ee3b61d23605fb5d73cef551e230d",
                    "5fe5f6ca411f3e473e93404fc0dc6ad952b753f363b58e476366c1d55556f848",
                    "enum.overlay.read",Overlay::Read,Overlay::read) ||
                !add(0x20ec640,0x9,
                    "b3c9d7b336925ae7fcef65a502052c58328937313787963a3b863c242a8af69f",
                    "290790766e3e06030acbb647a1909651fe23a80b30e7bbf25904a6c8470b0ac9",
                    "enum.overlay.parent",Overlay::Parent,Overlay::parent) ||
                !signalSlot(tableOverlay,8,0x20ec6c0) ||
                !add(0x20ec6c0,0x1b5,
                    "d958dc48139237e07d217e77ca33091eafa0cee811a7c61f615e2c1474d3c823",
                    "3d6078d968c454c97e537047a94d56982176749cbd47cecaa830952ef055d939",
                    "enum.overlay.clone",Overlay::Clone,Overlay::clone) ||
                !add(0x20ead20,0x63f,
                    "8e0e75aa737a8cf8506afc2a581d93d8cc5ab32cd9e30ad0df276d85a78c7ae0",
                    "9ed4d77416f7e9a834cf5ed309d97908261f64009798a0337e5c51de2bdc2132",
                    "enum.overlay.defaults",OverlayDefaults,overlayDefaults) ||
                !dependency(image_+(steam_?0xfc907a0:0x73e7f50),steam_?0x1fe:0x20e,steam_?
                    "6919d8d23d656e05d6cee8c6c8eba6582e05cb064dfad9803726864c83cd7d3e":
                    "e0172fe7a11ebdb0bb3ee3391759627110449f5450eedfeff294b81370b87959")) return false;
            auto tableHappiness=image_+(steam_?0x52ed220:0x52e6238);
            if (!dependency(tableHappiness,0x48,nullptr) ||
                !add(0xab3fc8,0x1ae,
                    "35dcecf4f671350045af090ad32cab9366c3911bf0d685e574852d4c50cba599",
                    "35dcecf4f671350045af090ad32cab9366c3911bf0d685e574852d4c50cba599",
                    "enum.happiness.update",SelectHappiness,HappinessOriginal) ||
                !signalSlot(tableHappiness,0,0x2266ca0) ||
                !add(0x2266ca0,0x34,
                    "2fd245fd9ac34dbca467aac7b3f0b099324c4202e4c4ae76e2ca05f675ad0b9a",
                    "9c2e13434882512f273dd6d0c17130627fd085a1b8660334199824fdd2ca926a",
                    "enum.happiness.drop",Happiness::Drop,Happiness::drop) ||
                !signalSlot(tableHappiness,3,0x2266d40) ||
                !add(0x2266d40,0xc5,
                    "fa33f79719b0b123240fe97bdbdcfe50faf0b046c0b030f90abf5551980fd5f5",
                    "fa33f79719b0b123240fe97bdbdcfe50faf0b046c0b030f90abf5551980fd5f5",
                    "enum.happiness.reset",Happiness::Reset,Happiness::reset) ||
                !signalSlot(tableHappiness,1,0x2266e10) ||
                !add(0x2266e10,0x358,
                    "ef075b13bfd9c3545ec2b65054c719bd1ae05de8ea1d0bebd6a3c97d9fc8ad08",
                    "0513e63cee0dc315c210a269d5c2f371c84a29de70357938d157040e261e5f33",
                    "enum.happiness.read",Happiness::Read,Happiness::read) ||
                !add(0x2267170,0x9,
                    "8eb99b023eba6fe6fef1b2a1f14ded17a081bb9de156a0a3ad9976e807328e24",
                    "5aebe40edf652b735193bbdb236068e2f46c576bc0c2a8043c0be2fd9be079c9",
                    "enum.happiness.parent",Happiness::Parent,Happiness::parent) ||
                !signalSlot(tableHappiness,8,0x22671f0) ||
                !add(0x22671f0,0x108,
                    "361de46633f5852e2ce913c947f6d61c403c71b2bea4430b18faeff539c19da0",
                    "ed22a55647ad9d45b72d9f8e3d9c228e1be2c3993e8b540e68df9dee0a7bc109",
                    "enum.happiness.clone",Happiness::Clone,Happiness::clone) ||
                !dependency(image_+(steam_?0x183494e0:0x7665fa0),steam_?0x8b:0x85,steam_?
                    "5d59e6f4e38cf9d34f3ecad8e81a8bcc06e712d32bbb31bcccdb32a63ee17613":
                    "4a25a168541c89a6e13727e89c3afb334b3682b5a6353b05285ff6755801f6f3") ||
                !dependency(image_+(steam_?0x2269800:0x2265e50),0x549,steam_?
                    "fb4a2b660f3dbfc6850d929d999c47e5c5b11af53f1a714bc80794a05140eb3a":
                    "93efbbb5f43ca1d0c95d9254c8795cc3c298c472f167784f9ae064062d5b06f9") ||
                !dependency(image_+(steam_?0x1d01670:0x1cfdcb0),0x16,steam_?
                    "0c37c8f5bb61e7313d6f6e366d56aafce795b4370f7205e5a9be28a019b8cbb4":
                    "6f6d898bbc4a1b219830072425ee45a1b52508c1a7ac5a5e3f9b3340515bf893") ||
                !dependency(image_+(steam_?0x22f2d70:0x22ef3c0),0x227,steam_?
                    "4ba9051a0bfcdccfecc9bcec3486b0843b3d334ce1393010742470d87a13dd71":
                    "2d33b10e0c23041c7f8dbca23a28117fefe5ee74ec4489d625ea34508a6f06de")) return false;
            auto tableShips=image_+(steam_?0x52bfd78:0x52bc320);
            if (!dependency(tableShips,0x48,nullptr) ||
                !signalSlot(tableShips,0,0x212a290) ||
                !add(0x212a290,0x62,
                    "062de818710e00776afb77ee2c39a92cb11e9e3ca8603ffa1ffeb793748feb2b",
                    "89e73fcd1d2ade695d77de6014457e19d5764d88df1ce8245b7bce197ce7abdf",
                    "enum.transfer.drop",Ships::Drop,Ships::drop) ||
                !signalSlot(tableShips,3,0x212a300) ||
                !add(0x212a300,0x9,
                    "785ca1379fcc3702eade3b18606ad7cdf055a6f995b897cafdc6991b43d2631d",
                    "4d4bdc2caad2eb51f79ab60c236fc4ae4f9ea8d4631da479817163eaf58dfb96",
                    "enum.transfer.reset",Ships::Reset,Ships::reset) ||
                !signalSlot(tableShips,1,0x212a3e0) ||
                !add(0x212a3e0,0x9,
                    "862df7904580cc347df8fcd0e86e90f237db2694dfd4d821e307c49ea3226bce",
                    "9964d6a36534f2f2b45518779c8877bcf541011649e2f63768f16078f755d907",
                    "enum.transfer.read",Ships::Read,Ships::read) ||
                !add(0x212a5b0,0x7e,
                    "5b4d9e3438ec7912cf845e9014b6f5e51a926651aecc81a68dc5e1b3268c8004",
                    "5b4d9e3438ec7912cf845e9014b6f5e51a926651aecc81a68dc5e1b3268c8004",
                    "enum.transfer.parent",Ships::Parent,Ships::parent) ||
                !signalSlot(tableShips,8,0x212a630) ||
                !add(0x212a630,0xe0,
                    "245370607ae569f257f079719587fc4f85f9376098451c122114e54f4e1aaf24",
                    "66cbb59e5b80ac49dda90d1f9dc119392a0045c572037cb7ca8a41147730cf7f",
                    "enum.transfer.clone",Ships::Clone,Ships::clone) ||
                !add(0x10142bd,0x19,
                    "e47496c106662dcc14e92200f3393d5e402ea4b8a19147968ebbfe361ae6bcd9",
                    "e47496c106662dcc14e92200f3393d5e402ea4b8a19147968ebbfe361ae6bcd9",
                    "enum.transfer.transferstart",SelectTransferStart,TransferStartOriginal) ||
                !add(0x10144e4,0x10,
                    "105957b13d253b5d89a95125ab73f9df44efbc516ef08b62af88957306615eac",
                    "105957b13d253b5d89a95125ab73f9df44efbc516ef08b62af88957306615eac",
                    "enum.transfer.transferrow",SelectTransferRow,TransferRowOriginal) ||
                !add(0x1014dae,0x1a,
                    "d8d8879f32720aeb801a4eda09f708a82fb35219c99a9effb2fc3f72352191ea",
                    "d8d8879f32720aeb801a4eda09f708a82fb35219c99a9effb2fc3f72352191ea",
                    "enum.transfer.transferroute",SelectTransferRoute,TransferRouteOriginal) ||
                !dependency(image_+(steam_?0xfd04520:0x746d490),steam_?0xdc:0xe3,steam_?
                    "9eae2484e378e1e169aa734233ce36df0219d0252902f2032392bb7485786153":
                    "0cd111425c6212f7d20be6e565baa847006cf2beae9db567fff79d1a618ce60d") ||
                !dependency(image_+(steam_?0xfd04ce0:0x746eab0),steam_?0x1d0:0x1c6,steam_?
                    "898067453e6a42ab9b16c955601657b8107f7efffa8fe637a7c576364b0b5fe8":
                    "8fb6be998fa322118c4473d9e265c69675d8a3e42626498c951d97c5ece50cbd")) return false;
            auto tableSets=image_+(steam_?0x52ebbf0:0x52e4668);
            if (!dependency(tableSets,0x48,nullptr) ||
                !signalSlot(tableSets,0,0x229ea20) ||
                !add(0x229ea20,0x34,
                    "c3d2461c5307584288a15630a3ac2d1ffb0895ec7161603d0204f73ef82aaf37",
                    "592cf396b5cfab820b11f6fcdb6bba83efc2b4c3d4eddb116d00a18880b00e3e",
                    "enum.set.drop",Sets::Drop,Sets::drop) ||
                !signalSlot(tableSets,3,0x229eac0) ||
                !add(0x229eac0,0xe7,
                    "46f67e6221eda17a658537709f76ec0872e03aac53ebdee50f64d0dbf85ddf92",
                    "6f0f7bc872da1a09c9a7e7b93e2598624bdae6b4630eba9fc0ec6c8af5e5f621",
                    "enum.set.reset",Sets::Reset,Sets::reset) ||
                !signalSlot(tableSets,1,0x229ebb0) ||
                !add(0x229ebb0,0x686,
                    "934921f0bb975493c0f8326bccf2a0b5252b3a23a9add84c0eba9d89304562ab",
                    "6781329944c201d8454184851def4a765b721e7aa582335dc1a3597c5de80bb3",
                    "enum.set.read",Sets::Read,Sets::read) ||
                !add(0x229f240,0x7e,
                    "333d43c4ecec6373150526b5b6992643c595ca6a8fe05427c0d0785ed6efa1f9",
                    "333d43c4ecec6373150526b5b6992643c595ca6a8fe05427c0d0785ed6efa1f9",
                    "enum.set.parent",Sets::Parent,Sets::parent) ||
                !signalSlot(tableSets,8,0x229f2c0) ||
                !add(0x229f2c0,0xb3,
                    "e0ca034692fbd7b5b424714ff4e9617c8a5ebbe16a52acbd4f1edeaf89fb36e7",
                    "9bbe8a705808c38054c5418dce6531f213b94cff3a68cfd620be34d69426936b",
                    "enum.set.clone",Sets::Clone,Sets::clone) ||
                !add(0x8a9800,0x19,
                    "3dbea35cf2679717379bbf4c10469a505e2389934fb64374438db34b633feb46",
                    "3dbea35cf2679717379bbf4c10469a505e2389934fb64374438db34b633feb46",
                    "enum.set.setlist",SelectSetList,SetListOriginal) ||
                !add(0x8aa749,0x16,
                    "46838967d806944ef2c0c99301a0944df49731f7cb799abbc4361c6f12234f85",
                    "46838967d806944ef2c0c99301a0944df49731f7cb799abbc4361c6f12234f85",
                    "enum.set.setscope",SelectSetScope,SetScopeOriginal) ||
                !add(0x8ab286,0x1a,
                    "25ac9415505108cc5aef4f1b81361dc1e535a89a02b464b0b3c2d5249d32fe73",
                    "7c220a444fc318d93612f2f6344dc4ad34dbdb674c5fbc927c3ae402a12a01a1",
                    "enum.set.setlookup",SelectSetLookup,SetLookupOriginal) ||
                !add(0x8ab65c,0x16,
                    "bec2237a5a40495ad39471d5e2d9db28bd0d0aacd77dd07c912cbd53cf75a895",
                    "bec2237a5a40495ad39471d5e2d9db28bd0d0aacd77dd07c912cbd53cf75a895",
                    "enum.set.setchange",SelectSetChange,SetChangeOriginal) ||
                !add(0x284f8b9,0x1f,
                    "f08011ded412d3c229bac1da7a3e4fcc9afc6336f5112a3c44338c660f9d50d9",
                    "f08011ded412d3c229bac1da7a3e4fcc9afc6336f5112a3c44338c660f9d50d9",
                    "enum.set.setpanel",SelectSetPanel,SetPanelOriginal)) return false;
            auto tableCraftFilters=image_+(steam_?0x52db750:0x52d8660);
            auto tableCraftItems=image_+(steam_?0x52ec0a0:0x52e4bb8);
            auto tableCommuters=image_+(steam_?0x52f2220:0x52eef50);
            if (!dependency(tableCraftFilters,0x48,nullptr) ||
                !signalSlot(tableCraftFilters,0,0x2195940) ||
                !add(0x2195940,0x62,
                    "a6683f2409f5616f443edc9a61f7160989ec80f7b73e04442eb5a8e3da4c264c",
                    "67f2b5ec5a786d1f3730df18f7114ebc155e7f2eafcd59ea8fa0a8f065448b18",
                    "enum.signal.craftfilters.drop",CraftFilters::Drop,CraftFilters::drop) ||
                !signalSlot(tableCraftFilters,3,0x21959b0) ||
                !add(0x21959b0,0x9,
                    "6148ddbc4a20a2bcbb28ee1c4ff6814bcbd966cb4324aeca21f8b49ad7c590ce",
                    "67b0329663b5df043682c485ff9fdab427fe06a52df064f115deb275ff72c9e7",
                    "enum.signal.craftfilters.reset",CraftFilters::Reset,CraftFilters::reset) ||
                !signalSlot(tableCraftFilters,1,0x2195a80) ||
                !add(0x2195a80,0x9,
                    "3b4841e6d956c991b7c905f14b7aa7543f625291d1d9216ab2b3d1dc3e4a59e6",
                    "9744c6fc1b26c3595cb9a2d555fcebf4281034b7d1e3aca83fa1501e714db95f",
                    "enum.signal.craftfilters.read",CraftFilters::Read,CraftFilters::read) ||
                !add(0x2195c60,0x9,
                    "f44db9822f20c1dabd47722d85e562ae03370279cdf1a5a564cd6f660676d689",
                    "5646062de2f9fc0a1a85a62c932c7dab53d9659aea4b0f142cfd3ad70203965d",
                    "enum.signal.craftfilters.parent",CraftFilters::Parent,CraftFilters::parent) ||
                !signalSlot(tableCraftFilters,8,0x2195ce0) ||
                !add(0x2195ce0,0xe5,
                    "93ff4699f06b8bd087adf0c72bd81152155017274a370f8d0c232a0a0dc1313c",
                    "7697d8eb8274f653ef5e0a0ae1b95db837e5c148c8ec9fab9b71117c6e082e57",
                    "enum.signal.craftfilters.clone",CraftFilters::Clone,CraftFilters::clone) ||
                !dependency(tableCraftItems,0x48,nullptr) ||
                !signalSlot(tableCraftItems,0,0x2297470) ||
                !add(0x2297470,0x62,
                    "5542004ae376d42ddadb83d019d76f182959db9c1376f1089bd2a60a97871b3b",
                    "f7ff7c256db15a7ca2b2417ae4cf9027aac8e8a713ed7624b23f6ebfa82f2ba7",
                    "enum.signal.craftitems.drop",CraftItems::Drop,CraftItems::drop) ||
                !signalSlot(tableCraftItems,3,0x22974e0) ||
                !add(0x22974e0,0x9,
                    "debcfd61a8727ca2ca4b46febdc431446c018cb0ede446223868f24e92f1814e",
                    "dad78d7bfd4e7e6c6e5930e57818c74fdf67dec62d959f4623b02595196a4efb",
                    "enum.signal.craftitems.reset",CraftItems::Reset,CraftItems::reset) ||
                !signalSlot(tableCraftItems,1,0x2297590) ||
                !add(0x2297590,0x9,
                    "4721518c67278fb4651dc0d8b0e688567acfcb126ddf8dbb4e269072166254d9",
                    "794bf8a4d062006c6035286b2b8f94c1860431a93afcc829d8bc74f3d3490c1f",
                    "enum.signal.craftitems.read",CraftItems::Read,CraftItems::read) ||
                !add(0x2297730,0x9,
                    "bc4c97e10e377229f3f09ad40d7ff87d599b3e0ddc9490b1466ed929eb445f27",
                    "05078e296e8be41dcee86b894dbb01af2d64f6543e6bb53c4a764acd0db0f687",
                    "enum.signal.craftitems.parent",CraftItems::Parent,CraftItems::parent) ||
                !signalSlot(tableCraftItems,8,0x22977b0) ||
                !add(0x22977b0,0xc5,
                    "2dec4d51a42a5d09ba3782e32258a2e37d5952047e4ef69d4a4e491de95f2c12",
                    "fa362246d07685981647e96d43e8a2154d2582db0d208cafeb07b3f1ea691fb4",
                    "enum.signal.craftitems.clone",CraftItems::Clone,CraftItems::clone) ||
                !dependency(tableCommuters,0x48,nullptr) ||
                !signalSlot(tableCommuters,0,0x2300980) ||
                !add(0x2300980,0x6f,
                    "760b7c00da85f5f2d5330237d2472f191ac849d95c7421ebc53493cfd6f53218",
                    "515c54e001426f74832df21a9885409e657331ae99d3574b0e0bf36aef0053a4",
                    "enum.signal.commuters.drop",Commuters::Drop,Commuters::drop) ||
                !signalSlot(tableCommuters,3,0x23009f0) ||
                !add(0x23009f0,0x9,
                    "ad133cb23a19d63fc1839159360a40f02e90035ee5e0d0cef3faa870c3162fc4",
                    "7badc5d304f7ec19993a2e99580e0510ad42061b71a4debb8ff0bc1d9efe0a95",
                    "enum.signal.commuters.reset",Commuters::Reset,Commuters::reset) ||
                !signalSlot(tableCommuters,1,0x2300b50) ||
                !add(0x2300b50,0x73a,
                    "0ce7f98cc51192dce11f2d4c8a0535ba906cfc972f17d1e3bd41ef294c42ee90",
                    "7835bc3f3a2e461829586410e6969f3c064d1214d8197311091e9303cd50fa6f",
                    "enum.signal.commuters.read",Commuters::Read,Commuters::read) ||
                !add(0x2301290,0x9,
                    "7e0ea25a882589aeebff038fa7b2e6faecf092e44e1fde01a3c1b91e96287b59",
                    "069c2a6cffbc4d5aa965649c2281d08dd1ddbaf67c1e45b4a6ab532e01666f3e",
                    "enum.signal.commuters.parent",Commuters::Parent,Commuters::parent) ||
                !signalSlot(tableCommuters,8,0x2301310) ||
                !add(0x2301310,0x10b,
                    "c99765b1dc1b2bc2ea5047a6b58ef64b38a12c2e68f9a2d32ef18e5c56049892",
                    "b78a5185f90326598d228e91f5c2cbf029e33adee286ad62b11ef94e93ab9669",
                    "enum.signal.commuters.clone",Commuters::Clone,Commuters::clone) ||
                !dependency(image_+(steam_?0x1825e390:0x74d8760),steam_?0xd0:0xd1,steam_?
                    "75c47aec6997fed58133f48e7a121f1b922804fbcbb4cb056932239124e4dbfb":
                    "1ad2aaddaca9dab5ddacdd14889615f511e59640e1266e6c10cb0b7cf7c3211d") ||
                !dependency(image_+(steam_?0x1825f0a0:0x74d9fd0),steam_?0x1ec:0x1dc,steam_?
                    "c330383118ffec3758b4fa551896b58c39ad44ff77a0138326148665b8e8b027":
                    "6897134cbf52554cb9f9c021db706f74600a1797bfe3dd9a0caa78e1b658c4aa") ||
                !dependency(image_+(steam_?0x18260430:0x74da440),steam_?0x7e:0x7e,steam_?
                    "c5194f70265e7b622295accf6a6471da100f2f1b216cf5f3d74bc54158004d37":
                    "c83e828bfe816a945151bdb4891e80a4caca76314064683a9b4aecbd8bcfc573") ||
                !dependency(image_+(steam_?0x183edd00:0x76fd170),steam_?0xb7:0xa7,steam_?
                    "6fe22bca41ee2aa6b6f18b548f83f7ca999edddf6f781854f7acbc69f0680bdc":
                    "8b18d21a09ccd880b27d95889d520f9b09f7acc23826691f17dab2b7c0531ce1") ||
                !dependency(image_+(steam_?0x183ef1c0:0x76fd370),steam_?0x1a8:0x1a1,steam_?
                    "3d2666d37d51cf82bfdb477a0e4229e86def155e0cac6b19325bc9cd562c58cf":
                    "f49d801a55db2fd2a536ca5c16bc2361809e14e49291b4f347a0978c3daccbe0") ||
                !dependency(image_+(steam_?0x183f0000:0x76fee40),steam_?0x85:0x87,steam_?
                    "9a38346967a5572bcb08b2dcb6e272c0cf759c04f33ab9460d5504f78cfcfa1e":
                    "7acc3ab136cb71a6dac5e7e796e11fc148516f67be8aee09514a690b77b3d2c4") ||
                !dependency(image_+(steam_?0x184bc580:0x77b8d60),steam_?0x154:0x160,steam_?
                    "6e2d151e73a14eef249f77ba0a7adc4b8f6cd785e0b215cf4c5346f04008ea44":
                    "863bb9e08ca369f5bc2c68c9ff0ecbf605f3715eb0bb7180afa0281963254466") ||
                !dependency(image_+(steam_?0x184bcd20:0x77b9490),steam_?0x8b:0x7e,steam_?
                    "77e43e9bf477c7fe291209b7fd4dda78725ad5c466e9c3b717bad4edddc7d439":
                    "fad57e1946cb6c41be102d40b027c8d3aac17e70b29a3617cafc637f75d148b3") ||
                !dependency(image_+(steam_?0x229a6e0:0x2296d30),0x4f6,steam_?
                    "862492498077ca698181df531b03e06d81e8c7a47ce5dbf86bf661f1bc596bd1":
                    "d5b5456c0ac29ad52f35767d4c03e3a656756e5e89b6927e2604b69ccbeefacb") ||
                !dependency(image_+(steam_?0x23038d0:0x22fff20),0x4f6,steam_?
                    "3759fd55aff86bf7e81b30d9aae46edd9af9763159bae6c9fea3a7b08023d479":
                    "9939eb4ba4d8bae98e6242c0e99d811e1bb5a8bdaed5ae65f63484a882730fca")) return false;
            auto tableColors=image_+(steam_?0x52a9068:0x52b0f48);
            if (!dependency(tableColors,0x48,nullptr) ||
                !signalSlot(tableColors,0,0x208c770) ||
                !add(0x208c770,0x34,
                    "f750eaf735c90f6e9daf4d2202971df2c3c1f6f8e28c6fdcb02af77eb28d2eed",
                    "3f75155efccac2abcf60bb125bda078da495cf5c33b612831a8ecedd0ab58d35",
                    "enum.signal.color.drop",Colors::Drop,Colors::drop) ||
                !signalSlot(tableColors,3,0x208c8c0) ||
                !add(0x208c8c0,0x72d,
                    "3db7f6cfcc51282b059ffc7292a91cc0a4104fe0042593653f69724d7d27901d",
                    "701fd12007604b93e533448278962aecabd78a3088cf696fe170b74f49575d67",
                    "enum.signal.color.reset",Colors::Reset,Colors::reset) ||
                !signalSlot(tableColors,1,0x208cff0) ||
                !add(0x208cff0,0xd54,
                    "70724df411212dc3cf16e24a5c2a0c4d97e15b23a45135081024f6ea4c893e92",
                    "44f86f9fd3ece9d29423178149a2d6fc709a49c8ceafb72766c6ee1f64ee6544",
                    "enum.signal.color.read",Colors::Read,Colors::read) ||
                !add(0x208dd50,0x9,
                    "d7b32edefc4f45f16a011361e64786d936029c092b50533340510ec748b243e6",
                    "f4a2883690bfd89adacf0e6c76dbbd22631a5a67627e236efa17a29bb66fd716",
                    "enum.signal.color.parent",Colors::Parent,Colors::parent) ||
                !signalSlot(tableColors,8,0x208ddd0) ||
                !add(0x208ddd0,0x46,
                    "8c934d7b0385c546e9b63aec1b17beb181346f4a6e0449ad66293905ce9969ca",
                    "f076fb188cd8df03c8949aa39d1cc562be600cd9a587c2a131a421282d0e14b5",
                    "enum.signal.color.clone",Colors::Clone,Colors::clone) ||
                !dependency(image_+(steam_?0x2090160:0x208c7b0),0x102,steam_?
                    "f33e5f49f1bce53ce387dbc66895c8d682adfeb992c31b5e67885d55ebe7b88b":
                    "9af293d5d8e810c6930fab8e49226e6797a30745bff75ee096f06ff5eebd7bce") ||
                !dependency(image_+(steam_?0x20917d0:0x208de20),0x4a2,steam_?
                    "24782eb34ed2bc161083cb1e4e296c4cd4853ed224f05e4a9e8d1f17e7081c02":
                    "24782eb34ed2bc161083cb1e4e296c4cd4853ed224f05e4a9e8d1f17e7081c02") ||
                !dependency(image_+(steam_?0xfbd6530:0x73512f0),steam_?0x8b:0x7e,steam_?
                    "968d806ae36611436f8e4215adf89c6e6712fd44a62fde251a72505f9db769bd":
                    "b35dab2956a1fe3c822e4294b4e7174e277ed5cf0014869a2acec8786be76090") ||
                !dependency(image_+(steam_?0x10664a0:0x1062b00),0x2c1,steam_?
                    "89f2a1e7af7bb5aecda20ea5277136590f914530e15baf1e85b0e076dfa7039e":
                    "7d01742b8dc674b0cb63780bdb74beb3a893ac8e48743d2788e70f1d2be5c5d9") ||
                !add(0x1062dc1,0xa,
                    "7856531ee3147e48a93a3d1da5c3ef6532cb4218dde3445ade3cc1c8bebcdbb7",
                    "7856531ee3147e48a93a3d1da5c3ef6532cb4218dde3445ade3cc1c8bebcdbb7",
                    "enum.signal.color.console",SelectConsole,ConsoleOriginal) ||
                !add(0x1062dcb,0xa1,
                    "a170686c4fcc8764cd2c38218181366908bf14bcfb87f5bb9f7dd292b8f1a284",
                    "18b54579ac7f72c978c6eeac89e3abbf91d902515ce3acc5fd73ddb0c442b933",
                    "enum.signal.color.blueprint",SelectBlueprint,BlueprintOriginal) ||
                !add(0x1062e6c,0x401,
                    "2817141fa0c130978209ba60c4e43a87062be86fb119d7dce1bb1ab2a3db04e2",
                    "c86cbecc7d8487f82d29eafc918d82ff5fdd97d80e73767dd0b39b268c06356b",
                    "enum.signal.color.quest",SelectQuest,QuestOriginal) ||
                !dependency(image_+(steam_?0x68bcf20:0x689a4a0),steam_?0x8d:0x86,steam_?
                    "391b3bac26544d58a8b96ab57a6de2c622cb7622804e614bb42f0baba3b0e7f6":
                    "7455ae4acb202f74b18b5a3e07e29d15c7c4c9de9daeea4717c5a941e7e1aa5f") ||
                !add(0x689a526,steam_?0xa6:0xc1,
                    "e279ac7d83b44236945aa3a85bb2382c76a0e42994192eec53693105e52ebd83",
                    "5102f4868a67d3e8576fcf05840ee6febfcffa7fcc1653f979f56726f6323fe8",
                    "enum.signal.color.ghost",SelectGhost,GhostOriginal)) return false;
            if (!dependency(tableArticles,0x48,nullptr) ||
                !signalSlot(tableArticles,0,0x22904b0) ||
                !add(0x22904b0,0x62,
                    "8deee46178777c2aa1a9b6305476339de89d8475269ed6fe13d940bf8a0598e6",
                    "6f4e7b5178f82af8cd0722169423fde4eec73b5cc261723cf4f7c8431258ffd9",
                    "enum.signal.articles.drop",Articles::Drop,Articles::drop) ||
                !signalSlot(tableArticles,3,0x2290520) ||
                !add(0x2290520,0x9,
                    "1a9cde6658022330f8fb422a3a6142f98ca933055440ec26d73f92567ea4ed7b",
                    "11dfa49fe65eb80f0b5c2f21945e8d3132655613d0ed4923c39370023f6424e0",
                    "enum.signal.articles.reset",Articles::Reset,Articles::reset) ||
                !signalSlot(tableArticles,1,0x22905f0) ||
                !add(0x22905f0,0x9,
                    "74923cc6643440e4a5a9b5bf304063d35341c8d92919ed7d23b6c2113fe843ad",
                    "fa95f2e5f634d9b343c266768298a20adefc37889f644374f2f7cc3771d7844a",
                    "enum.signal.articles.read",Articles::Read,Articles::read) ||
                !add(0x2290790,0x9,
                    "6801cfc5ddfa1a2665d631ef2e590ac0b5d8e534963c189c71ac37f855fa3009",
                    "7becdd80d4f9f62f0514df442dd4e038f965ae08884ec00777892a8065605a9d",
                    "enum.signal.articles.parent",Articles::Parent,Articles::parent) ||
                !signalSlot(tableArticles,8,0x2290810) ||
                !add(0x2290810,0xd1,
                    "aa339bedd1e2e05c80315867456cde9e4fbdcf0fd7db9da0b79c6499cb30bc41",
                    "6c78c25a48630bb99bda1f80b29d96f52c31cebaae3b5fa505cb8543b1cd886c",
                    "enum.signal.articles.clone",Articles::Clone,Articles::clone) ||
                !dependency(tableStates,0x48,nullptr) ||
                !signalSlot(tableStates,0,0x22b04c0) ||
                !add(0x22b04c0,0x34,
                    "404fcee95406713e67ea53fecda92da736dd889c07f0d13e75b5e107f0fc9cae",
                    "f280f7f2772f83d1827426696f4ed819d05f10561c698428751b689d70e67e87",
                    "enum.signal.states.drop",States::Drop,States::drop) ||
                !signalSlot(tableStates,3,0x22b05c0) ||
                !add(0x22b05c0,0x4ee,
                    "61832199498b9dee678d2dd1aead29a9be8406e8d69a7016a5151f2178736c4e",
                    "cd382aff61eaeca487eb17068071fe465fa0bb6ce194b6b572cf3e2e2d34d930",
                    "enum.signal.states.reset",States::Reset,States::reset) ||
                !signalSlot(tableStates,1,0x22b0ab0) ||
                !add(0x22b0ab0,0x914,
                    "43ebf4c96d6bde9dfdc669626177a65fee6564553f8bad7c5137e910cad2cabc",
                    "0881dc91eb13cdb1bc31601fce8c260fceb4f8c7de46fc579c3d786c801b884d",
                    "enum.signal.states.read",States::Read,States::read) ||
                !add(0x22b13d0,0x9,
                    "6350a9011a3ad1c45cd8a5d818667219d4552717b4dc2a37e91cb75407c5bf9e",
                    "80a6d275f55725ca28db5ea29eff69446df6eff6d73f3f0f581701ef8b2e63bd",
                    "enum.signal.states.parent",States::Parent,States::parent) ||
                !signalSlot(tableStates,8,0x22b1450) ||
                !add(0x22b1450,0x46,
                    "a7d795f9e11821b8cfa1474b77144c4b607bf1d3564ccdc00702db6b8dc0ce87",
                    "c279329b849e9a51af0d10326403162c684652aaafb695c4c8ecb6da2e5a4d60",
                    "enum.signal.states.clone",States::Clone,States::clone) ||
                !dependency(image_+(steam_?0x183d9fb0:0x76deaa0),steam_?0xcf:0xca,steam_?
                    "2a5bef118b305c09f70dc28d2ba0678f92a6e2a94375c2f80f54d7bfa6a99154":
                    "d328c67b1dcb0575ea7affd114b238637e22c2763c5f5474bff90d8edd1313fe") ||
                !dependency(image_+(steam_?0x183da850:0x76dff20),steam_?0x1a5:0x19b,steam_?
                    "329cbf3d3ecc5d17ed6c1edc2f78ac73f986d0865212d0f5ebde4ea84d6822fa":
                    "0b5e9febe6801d0782bd92d45e3834ef9a8ff361f047813ed029b71ca0135067") ||
                !dependency(image_+(steam_?0x183daf70:0x76e0980),steam_?0x84:0x85,steam_?
                    "09a89208c1762e7327e2b007fa25250a0f61d4917672f0d06c9cc795592648f8":
                    "d53a671e873a19d472f8a7150aa2aa2716198365f7c712028aef3058f9c3dbdc") ||
                !dependency(image_+(steam_?0x184203d0:0x77464d0),steam_?0x8a:0x85,steam_?
                    "cff8b32e2acad51d0a947b757b17a8ee3048b66ba7735316515d40a16a43720c":
                    "18a5a0dedf2f1d3f90af4637d32c02a8a00164f975d28ac6410132bab1ce2516") ||
                !dependency(image_+(steam_?0x22b3eb0:0x22b0500),0xb2,steam_?
                    "741c42b1f89f259ba8ab8bec60c923c0f0c100a0f5a1e152d18aa2144f8b76a0":
                    "dcd4a4f440ce64ccd3240c1f2025d0849c15b006b79e443340fdc401e09fb09f") ||
                !dependency(image_+(steam_?0x22b4e50:0x22b14a0),0x2d7,steam_?
                    "614b42e59714542d4e6c8780197ed9290bf9ed7bdea26b3058441b9bfb090098":
                    "614b42e59714542d4e6c8780197ed9290bf9ed7bdea26b3058441b9bfb090098") ||
                !dependency(image_+(steam_?0xb8cf51:0xb895b1),0xa,steam_?
                    "413da9a42fd6700e719001da3d56d8564ba6ddf51967b12482514d6fa21b1355":
                    "1bbadb115615bed5f03ceb2763d764c6e9644e45626621683bf594c9d28e39f8") ||
                !add(0xb895bb,0x1f,
                    "19ac995c5acffba95f544db4b536456dce0837f49a552c1bd2bc14dc17ec1444",
                    "3e00e09b211814607ebf16808fef4a11c95d749b34fc85a4a2ee794cb8ab1804",
                    "enum.signal.article",SelectArticle,ArticleOriginal) ||
                !dependency(image_+(steam_?0xc4e654:0xc4acb4),0x18,steam_?
                    "0e43451415ebbfb882e6c8e377559844eaa2028b0585ebfe14d66785df645d94":
                    "0e43451415ebbfb882e6c8e377559844eaa2028b0585ebfe14d66785df645d94") ||
                !add(0xc4accc,0x16,
                    "7dd1a263078e852999796a43710384ac34648cf6866280d96b1a098e256159a1",
                    "661c66374cde10bf65e4e87c0635a88d1f493103562d23863b3e9ccd90d8aa43",
                    "enum.signal.state",SelectState,StateOriginal)) return false;
            if (!dependency(image_+(steam_?0xf723e90:0x6d4b0a0),0x61,steam_?
                    "eb87f0fb337fad181a476e5331ebbf7d42141d1eacd947509984de9ca556244b":
                    "c0b6f536210fa7cdf99050deb015853a91bd9fdfc22d5ce5d7fe8a56e817fa24") ||
                !add(0x116c3e0,9,
                    "f100bdb4e4d04de7b5f071d759b93dd95e6799ab6f40e51f84ac0ea611173ee6",
                    "501d9eb84f743e979268ccdb17d55390cb4a49c745abd751778d95e6df3e2e39",
                    "enum.world.IslandMatch",selection::MatchIsland,selection::islandMatch) ||
                !dependency(image_+(steam_?0x117fa69:0x117c0c9),0xb8,
                    "63b5b3b3926d2590c97d16c0a89ab6e4e73f4b5b610b684a2cee014e1ab97158") ||
                !add(0x117c181,0x332,
                    "032f77b7eea11b57e636180d953c2daba3e06ccdaf9aeda496e59a7391d770da",
                    "0a23f04680514503dfc0a3a95ae4ab95f56cf4bd5eb842c4fb073b3ed5a1fc69",
                    "enum.world.IslandCandidate",selection::CheckIslandCandidate,selection::IslandCandidateOriginal) ||
                !dependency(image_+(steam_?0x1181704:0x117dd64),0x55,steam_?
                    "d8947d4446d85c7f0d26b05980717f1bf181ff1ea5471a502480b1fc8ae9765e":
                    "0189cc6117a0a165d60b7cabb408d7181e419bab6f38eecb60cc395ba7386471") ||
                !add(0x117ddb9,0x63,
                    "374a69c85a5f8e5fbd7dde5cc6ba507e03cf024cef75877771fe3859e6c27d5c",
                    "7a51856457b4fabcb2f8e417613fd821ef6986bba23c4e14186c9be0b639df4b",
                    "enum.world.ResourceFirst",selection::CheckResourceFirst,selection::ResourceFirstOriginal) ||
                !dependency(image_+(steam_?0x1182547:0x117eba7),0x55,steam_?
                    "27021ae0c018cd9c2b3b8d3923bd5c7218d99d47cd2cd8e3033243cd3739889e":
                    "bfa998da5bcc92c3f4210bb6854995ca0b9e652cf1fb2ca08ecc4637b0149d1a") ||
                !add(0x117ebfc,0x63,
                    "6a638679448757cbf2877c277595af9443b2d3197c422db7c87ed543917aaa1c",
                    "1c0213e43d3b9b012a1796cd69871d6462364f0c54eec0e81572a8b383e141da",
                    "enum.world.ResourceSecond",selection::CheckResourceSecond,selection::ResourceSecondOriginal) ||
                !dependency(image_+(steam_?0x1176bb0:0x1173210),0xe6,steam_?
                    "5b65212074c1e8ffb4975d8fea07bdc5aa2af90bed8f74767562b6d93bd39c4c":
                    "af683406c05c3658b01c8f21d4b8d3fa6b9c616da541368787e6ea0464900299") ||
                !add(0x11732f6,0x186,
                    "cd21b07bc67b93c55b435d9fc0e8f0f1f43203f2570ae758ae95de928b88e8d8",
                    "833a6e736a121ef279ba6ff7d2cb580dc59c78d8718adcb54966926b3a1398d9",
                    "enum.world.IslandFallback",selection::CheckIslandFallback,selection::IslandFallbackOriginal) ||
                !dependency(image_+(steam_?0xa50000:0xa4c6b0),0x30,steam_?
                    "b97eb7ad6b43cc06aa7b113f0be7121a97b085ab2207b0690f7f09d3a4902a96":
                    "b97eb7ad6b43cc06aa7b113f0be7121a97b085ab2207b0690f7f09d3a4902a96") ||
                !add(0xa4c6e0,0x83,
                    "f63e00444c2619725d54906dac17ec4ff92d3f54823c7766db954790b2162e0d",
                    "dbdfe679e62ca55b56b85a8c904985f96bff24d5765f3cc48879d8f390e4bc6d",
                    "enum.world.ScannerPool",selection::CheckScannerPool,selection::ScannerPoolOriginal) ||
                !dependency(image_+(steam_?0xcb8cb0:0xcb5310),0x42,steam_?
                    "cb0ed4a3fefb287bbec187a692b3c3c7ceeb0bed9a09afe06161d07f4c7d738d":
                    "cb0ed4a3fefb287bbec187a692b3c3c7ceeb0bed9a09afe06161d07f4c7d738d") ||
                !add(0xcb5352,0x94,
                    "c23fe164d8e169888e911c720e238c0b94e7265941e4a8aee4a4a2825d89cb2c",
                    "149a1f083b3268ba0a1878c08d58930b4145092583d1a7a82590919a8ac347e1",
                    "enum.world.NestedPool",selection::CheckNestedPool,selection::NestedPoolOriginal) ||
                !dependency(image_+(steam_?0xf72d6b0:0x6d5a480),steam_?0xc4:0xb4,steam_?
                    "8c8f82e87a70a01a7307d1fb4b48abb96ce1a77c9042e2fa267e69ca243b9851":
                    "656280a3c2cbd0597ff8bc4a197304fccd314bd801a1330aa91469ab9086b6bb") ||
                !add(0x6d5a534,0xa1,
                    "851de6877d7abfb3240a07067e4cecfc903e079b0bf30d5a2ad44d3d2656d391",
                    "3c8b18ce9d585d18aa59186699f1abb3053ccdc02966f04fec9409b8dc48fd72",
                    "enum.world.IslandOverlap",selection::CheckIslandOverlap,selection::IslandOverlapOriginal)) return false;
            if (!dependency(image_+(steam_?0x15d6100:0x15d2740),9,steam_?
                    "3979d7dcab7a861bb832d91c7eb3a1621db7c6e7da1f1626b8c561c7808cb058":
                    "423bcfc198148ced6557814bf9dc7310d338998c1c93fb8ff478f2a59aca227b") ||
                !dependency(image_+(steam_?0xf778df0:0x6dcaec0),0x32,steam_?
                    "34ddfa686a0819731065325165fc0fef0bf6e896298a13ff7f5a6dfec2250782":
                    "31e4250870ed89df2992f3a37982ded5d41600c3baf5feba65558f23e47d9ca4") ||
                !add(0x6dcaef2,0x34,
                    "e3f929d6be07fbcab5a4de5ef56c6d68b7e7c1a6e00a10f93eaa4cd94dab97ff",
                    "ce1cd1da984fcd1c0b2a611dfd5a12231dca579e654c444ff58bba7d9dc6bca0",
                    "enum.product.mask",selection::CheckProductMask,selection::ProductMaskOriginal) ||
                !dependency(image_+(steam_?0x15d6170:0x15d27b0),0x3f,steam_?
                    "116facd2f5ec9f0f41b284dc89cd2c477f86fa118f51c634cbbbf3d897611c3d":
                    "8608c40d43a5291465ba1846404a64bafa57dc7fc47bcf97970386ca5913fa80") ||
                !add(0x15d27ef,0xac,
                    "df7073ebeb5b043e0a299f1027369467a0831f603f658e3e9f20c9ab8eb3485b",
                    "3a78e48922d3fa40e97d1e573d6b1cd3c1a71090bb65cd00a9ebac9efca98daa",
                    "enum.product.production",selection::CheckProductionRegion,selection::ProductionRegionOriginal)) return false;
            auto wheel=image_+(steam_?0x38e0:0);
            if (!dependency(wheel+0x263ddd0,0xff,steam_?
                    "8d5ee5cd540e0f80040dc2961cf2a54b7ec1b3a0bba07e67dbbc92e7df17009a":
                    "06aaae7cf72af0429f803403fed66d21c855a600d4899d7249d0f6d891d93558") ||
                !add(0x263decf,0x89,
                    "53d6a2ec19b88bf4161d042a2b6bc5611c85ab725d7b84126511842947c5782f",
                    "1bff7dff148045a278e4af17ec7d8ce904afc9acf0451c81f656ac728c571e87",
                    "enum.wheel.load",selection::LoadWheelLocation,selection::WheelLoadOriginal) ||
                !add(0x263e520,0xc6,
                    "856c38502b5428241fe265dd9508a979465da6e09b8e30a32691443ab4f22b1f",
                    "687e5d5bc8b9e37ffcfb6b99def0b0f84df6f287aaa340781a2c67b528056009",
                    "enum.wheel.draw",selection::DrawWheel,selection::drawWheel) ||
                !add(0x263e5e6,0x5a,
                    "45142899c7d4aa78c0de427b4815d6d5f1184c65971994e2ebe39b8847d32629",
                    "45142899c7d4aa78c0de427b4815d6d5f1184c65971994e2ebe39b8847d32629",
                    "enum.wheel.rows",selection::SelectWheelButtons,selection::WheelButtonsOriginal) ||
                !add(0x263e640,0x111,
                    "ad6d37e99f29c024ee844b8da47b37e6dbd63639a2310ca1a237c23cfe800171",
                    "ee02c49212d4ef42d44b15833eb7fdb5022e921c6ce5cf5a8871b51015fc5b86",
                    "enum.wheel.index",selection::CheckWheelIndex,selection::WheelIndexOriginal) ||
                !add(0x263ec00,0x194,
                    "605fe5b2af4a163b090ab1c3cd90efb39bc3f4d5baa19a11b26ceb7a510f2473",
                    "4facc2c99913c26166c216620a6ee86425e546291c2993839d263e8b44171e00",
                    "enum.wheel.lock",selection::LockWheel,selection::lockWheel) ||
                !add(0x263ed94,0x95,
                    "49e4b668d0f90830e5d3d49cc076a7c3dd5d44d27d3bdcfea459856f3b8aaa36",
                    "63376dee304a6c5e2e4439a3d2af5e5221ad00771777c6516a58a4c64d525107",
                    "enum.wheel.store",selection::StoreWheelLocation,selection::WheelStoreOriginal) ||
                !dependency(wheel+0x263f080,0x1ce,steam_?
                    "30b9f664fe5ca9d95020e5be1338752d87efcaeb89686a5ca97e0d0d6d781994":
                    "39415bc4d717bf8dd3b5351da7625fe7ab162eefac06ae28d37be64636f47dfa") ||
                !add(0x263f24e,0x120,
                    "71b1ffab7574aad231ac50cc09760dad33373952c0a74337eb33d2c00a296eab",
                    "f3e156e4f6b59b6d5f524fbd52f282909850fa4d7849f41d7c4954f7c0057459",
                    "enum.wheel.edit",selection::StoreWheelButton,selection::WheelEditOriginal)) return false;
            if (!add(0x24aafe0,0x23c,
                    "94d61697bd46714f5a10196b853db5154b28c750e123fb3ef704e670cceb91d8",
                    "351553d2e7e6bc2d80c41204a39695169de1f6d4a540e7912fe2e069782dc836",
                    "enum.pin.drop",selection::DropPin,selection::dropPin) ||
                !add(0x24ac150,0x191,
                    "8f3dbff4db6dfd7f29bddba4bfd58f29b51afb4b0d851cc5795cf92da57a347a",
                    "4b6f165ae173df7f2d9d8b7ba3a69c7a8fa33e293ec0298aa3c341fe2566bce4",
                    "enum.pin.edit",selection::EditPin,selection::editPin) ||
                !add(0x24aa3aa,0x65d,
                    "07d0a7d247f2061d4850151e0ffab80ec1168b4e291482747d6264c4c99d6f94",
                    "9a5fe17722be1b7cff96003ea157c46d2099dcb47a87dea80c8736e62a22fc9f",
                    "enum.pin.row",selection::CheckPinRow,selection::PinRowOriginal) ||
                !add(0x24aa350,0x5a,
                    "ac2f2b55f27ea53a7c0677f110f2ea38150872dac6551040ad2023f6c81d010a",
                    "ac2f2b55f27ea53a7c0677f110f2ea38150872dac6551040ad2023f6c81d010a",
                    "enum.pin.paint",selection::PaintSide,selection::paintSide) ||
                !dependency(address(0x2019ce0),0xfd,steam_?
                    "3ebe7911c3231e5d56f036f560cb3226b5d30ac0c5a4447faef0146ad23265d5":
                    "13d9d50b58502179c44366bdfe32b7d02b8a032ddec7b26acb6fa7d99be254a6") ||
                !dependency(image_+(steam_?0x24adba0:0x24aa230),9,steam_?
                    "a9a36989111e092edacef37b32b0ae92a6fb06e3ffc68f7832d23a3927f00a1b":
                    "929dbff855950a910a4cd0ab5159f5bd4e6bcfaf7295e0f8000b7d62d653b6b3") ||
                !dependency(image_+(steam_?0x185e9490:0x791bfc0),steam_?0x137:0x13a,steam_?
                    "5924d0ad045e6a395a2d9d27a39fa2009e701d88d9ea4334be3095e4abd64d75":
                    "3e4da15c9fd2121c8344d9bf7b09e1f1ff4ef99a7c4221dd8df81376aec1aa09") ||
                !dependency(image_+(steam_?0x2a8240:0x2a4f50),0x209,steam_?
                    "0be51d3160c8fd76dcb96ffd0cdc63b6c35bcf76510070ba23c6bc6f44afbc5d":
                    "1bcc99437483e8093953fbfefe68a8dcf5ddcde884ac3091c8f072a7fd326493") ||
                !dependency(image_+(steam_?0x3de320:0x3db030),9,steam_?
                    "ca6e406153f28a3e51b8012bdb8ddf882dfc53ae1ae156524493081c57a70cf4":
                    "115ae294c95de039a3a675ea27481b10a12768e596812dee2d4c0b361bf12a30") ||
                !dependency(image_+(steam_?0xf3abcd0:0x68fcf90),0x66,steam_?
                    "854733f2b6603fef5b78fa97c240bd87bd03167e8424ea64f059e1b68c5f028b":
                    "06cbc9a8ab8c7f4fffab28dabff0efd22957ca4407d78051c5a1f4e84d19f538") ||
                !dependency(image_+(steam_?0x107960:0x1069e0),0x68,steam_?
                    "a5f63fe6c0d90b3dd8fcd444a9342b262d70de856b19fe2f05a1baa1235d20cd":
                    "7ef5dceda32e14362eac4a0a4269f563e69ada9131e7c6c2538cfa313d71a6e3") ||
                !dependency(image_+(steam_?0xbb1e80:0xbae4e0),0x61,steam_?
                    "eb68c95dcbb35fc83bea28d27169dcad65a7279c3ec8f333e8186d04aa19f8d6":
                    "39cac1a905403dc0d0b28e890c1571ed7478426082ec9c73d5058ed16ffa983a") ||
                !dependency(image_+0x4e920,0x61,steam_?
                    "4d515e43a281f962e04ce18b1aff3660e160005d4f50a6d837cdf903afa8d31f":
                    "1deeabe631ba59faaba528c5086fb09700b77c15ed9034217f89a338114163a7") ||
                !dependency(address(0x23b9890),0x94,steam_?
                    "425ac624d935b7f521c92b22f12097a14c4e8adccc03e13302a2cc979554ab1f":
                    "758f41b6c3f950a78776ccf5a0830def1ff5502f53f09bf3ba3c151f035f81be") ||
                !dependency(address(0x20191e0),0xfd,steam_?
                    "e23c61b4abb68d3354d53291a75913385a2130fccfeb94167950e83ec6997357":
                    "d7536e98c36dd6ef4d399793187dcc2bc2d76bc4bee60d6399da8ea4b4e52bbe") ||
                !dependency(image_+(steam_?0x21c3e0:0x219040),0xb6,steam_?
                    "e42e81ae737dc54104aec531a6e9d76e611e8d79870c9ecaa52bcb9c32df751e":
                    "0db4ae512427c730e4e23dd87b9f5c127a7b7e834cca7339712f058c59d80c7a") ||
                !add(0x23b96c0,0x1d0,
                    "a449694814c3a21527f2697e0e7f989fda54b91a2360ceb25b18f45573e66f7e",
                    "54e39d2e287ec6a5bf0556aae72fd0d3311dabce880c6dec22c8a68bc6d6560b",
                    "enum.category.update",selection::Update,selection::update) ||
                !add(0x24bafe0,0x2dc,
                    "bcc9ddc01879957bf8d4ea3c4052c67fc42527ec8fe131821e4306ba563ee761",
                    "7ebaede7b765f3a5948ed7c36d3b891a18efcfb8792eaf336bfbafe3595ac77a",
                    "enum.category.second",selection::SecondScene,selection::secondScene) ||
                !add(0x23b9924,0x20b,
                    "3b4e075921e5c0fd23d8e4f04a562a9522affbbf07439d34c8c9797b653104db",
                    "2d061b889cbbcb0aefc806574f5c9ccf13bddf8b253052310793a076e23faccc",
                    "enum.category.visible",selection::SelectVisibleList,selection::VisibleOriginal)) return false;
            if (!dependency(image_+(steam_?0x24a9c50:0x24a62e0),0x154,steam_?
                    "f1c64d5834030afb554cf6c9a49774d9a163253d2c6a0eef8d1b9e06181af42f":
                    "5c36c7b88a866abcc4ab1d59287a03cf2d7ba0ffd2382a4dc0f23b217dfd7796") ||
                !dependency(image_+(steam_?0x24aff40:0x24ac5d0),0x71,steam_?
                    "0340dffcbcec53d9c5fb2ea119f2c5863edbf76359c6fb73f88a3f6c5e4018a7":
                    "a4a41653079b725448927b457419784df96a2d121bc66419c66dfbf8118e6627") ||
                !add(0x24a6434,0xf5,
                    "d765b652a218cd3ed1a08ac6494a977cdf854c9464267b011d69339f16a42c39",
                    "bd6e159d889ae42c56e480fe268eecac47c39de57258ce248dee1f2f3535264e",
                    "enum.category.ornaments",selection::CheckOrnaments,selection::OrnamentsOriginal) ||
                !add(0x24ac641,0xef,
                    "04edd350d70a30500bcda98f36db235c8cffe673072746738c9e8ac7203ffd3d",
                    "6345c45d398e0e5c5c5c9c822c5de58d3e488f847b3eb78cae06447a2eef9896",
                    "enum.category.toggle",selection::ToggleCategories,selection::ToggleOriginal)) return false;
            auto widget=image_+(steam_?0x530ec70:0x530b6a8);
            if (!dependency(widget,0x40,nullptr) ||
                !mapSlot(widget,0,0x24a3d30,0x24a76a0) || !mapSlot(widget,7,0x24a3da0,0x24a7710) ||
                !dependency(image_+(steam_?0x24a7710:0x24a3da0),0x5d0,steam_?
                    "90d8bbdea11bba1e36bbf51499df4968e30f5e3b3c14ddddc1ed25152884bcee":
                    "9e416a067955baf86ca9d697693e51870fd20643d1b71d2f885fae5f15dd318d") ||
                !dependency(image_+(steam_?0x24aa4a1:0x24a6b31),0x27,steam_?
                    "f926a1fd34c72b6ffbfdf23b4699d3bf70cf79c0430ed0323946c226cb477fe5":
                    "f926a1fd34c72b6ffbfdf23b4699d3bf70cf79c0430ed0323946c226cb477fe5") ||
                !dependency(image_+(steam_?0x24abf50:0x24a85e0),0x6d,steam_?
                    "bb96586706fc62c998d2ae09c884324b4949b5e28f83b2998f81d554cfbf2763":
                    "00479ca1ecba5d73ea5e196a0524e472df12df1c2c033c247ac8157672dfdac9")) return false;
            if (!add(0x24a6700,0xab,
                    "8eb50d7376e790cd61c2145500c8e644ffd5b4198a6e8f372823a1976b98780e",
                    "5b4b66a0e96aae434e9949e8625a6a2c9a4c301959ba538d18484eb44db6ca06",
                    "enum.category.refresh",selection::Refresh,selection::refresh) ||
                !add(0x24a67ab,0x386,
                    "e3c3765c9a5debadbe11ce646419da03e10230c182c74237c7628cc7e80013e1",
                    "1ce259f2f75a582099ed4bbc1131d7478d170ea8e6f40fd3b69dc4101da6e5e4",
                    "enum.category.list",selection::ChooseCategoryList,selection::ChooseListOriginal) ||
                !add(0x24a3d30,0x6d,
                    "242d7878c905a2627e61879c64cc34fba4bd288121ec47b860b9075d66f444db",
                    "88b9c3417c45ce4afd34794cdbefb4d51b8ebd3acf989ff1aae5307e268ea986",
                    "enum.category.destroy",selection::Destroy,selection::remove) ||
                !add(0x24a4370,0x35,
                    "c6b6e8de41f5876e53927c11a423211240aa05b349c0c97e0b9692e3ed6ec2e8",
                    "c6b6e8de41f5876e53927c11a423211240aa05b349c0c97e0b9692e3ed6ec2e8",
                    "enum.category.reset",selection::ResetCategories,selection::ResetCategoriesOriginal) ||
                !add(0x24a6b58,0x46,
                    "dcf43d69dfc8b066adb06ccd426d088079fc78296430046a5d863d58c73d0501",
                    "ebc4dbd8304fb58b700754b1c4b8a672de922bd4ea1595d1367519bd18583024",
                    "enum.category.load",selection::LoadCategory,selection::LoadCategoryOriginal) ||
                !add(0x24a864d,0x5e,
                    "c7453a4a2f1f1f2b5d429fd1edff500904a90e37b9cb5d2bfcfd13e27a3d9942",
                    "188004e6fb31ff615f2a5ac95eaab866e5f2ac7b24829fa4d006f1a56031a765",
                    "enum.category.store",selection::StoreCategory,selection::StoreCategoryOriginal)) return false;
        }
        {
            auto wheel=image_+(steam_?0x52ef200:0x52eb990);
            auto bar=image_+(steam_?0x52dbc50:0x52d8480);
            if (!dependency(wheel,0x48,nullptr) || !dependency(bar,0x48,nullptr) ||
                !mapSlot(wheel,0,0x2373d80) || !mapSlot(wheel,1,0x2373f50) || !mapSlot(wheel,3,0x2373df0) ||
                !mapSlot(wheel,7,0x2373ee0) || !mapSlot(wheel,8,0x2374250) ||
                !mapSlot(bar,0,0x2191860) || !mapSlot(bar,1,0x2191d20) || !mapSlot(bar,3,0x2191920) ||
                !mapSlot(bar,7,0x2191c70) || !mapSlot(bar,8,0x2192870) ||
                !dependency(address(0x2373d10),0x64,steam_?
                    "dc90c8e7a547db181cf3a0f198951330b90896abad4c85c2df867b1849916bef":
                    "0a04c83368246acee8d5236bc3812a935ccb28319a218782e5f51d76164764e2") ||
                !dependency(address(0x23733f0),0x65,steam_?
                    "527e31a9b2c84d7360b6bd2fdfc4ddd47ad7d2025ff4e771a6d5462972fe3814":
                    "527e31a9b2c84d7360b6bd2fdfc4ddd47ad7d2025ff4e771a6d5462972fe3814") ||
                !dependency(address(0x2373460),0x12,steam_?
                    "e397b9aea9e19f64d6a7a9ef2d698a9f97a2827a5de05b7d30f56ca47434d085":
                    "4fd083bf3f895a2e117df6c1e3d7f5e3702b1314ce1e4b0f06e54a5fc60784e4") ||
                !dependency(address(0x2373480),0x532,steam_?
                    "65f123d5a93df0b91f4dee4f027e7c0f4c86e479612aaf4416f62cc693fc7e43":
                    "84c601835747aa1bf57532e4ec745ca725affbc8aeb1729fdd797d799c5ab635") ||
                !dependency(address(0x23739c0),0x8a,steam_?
                    "7d82fd8c4ced85b93cac51f21341d9a44de0c140de8fff4691611ee64f47bfa4":
                    "4296173dbbe0cf23982bd40b4ebcd27ff2e452e091078297a84368ca0fe8a872") ||
                !dependency(address(0x2191790),0xc1,steam_?
                    "9929f05125a78b6f97501cc93a338f96506fbba2e3843e25e1b485fa572334b5":
                    "32b021a33626b44f81f3a2e0e0dbcab4bf2a2058c03de8a272f725dc8eac6113") ||
                !dependency(address(0x2191860),0x34,steam_?
                    "0054f2642b898e9f1d188cdc3c595f23d53180f6125811c7f6e671c96c81bc8b":
                    "9052ef0fd9678a111f5535f265e828918b094b5b7fb34bcd5f10586f2243a527") ||
                !dependency(address(0x21906d0),0xa6,steam_?
                    "dfb1378657612a32ef1cc392925f864d6138c7869aa7abb58935442bfe0d45de":
                    "dfb1378657612a32ef1cc392925f864d6138c7869aa7abb58935442bfe0d45de") ||
                !dependency(address(0x218e630),0x70,steam_?
                    "29ce77fa12a18589d9219c6f1084d891a9591ac5188a65a79b62f2f61ca22c17":
                    "753ccffb60f488002636430122e2e9c8eb1f160fafde0277e89001f62c51cf42") ||
                !dependency(address(0x218e6a0),0x1d,steam_?
                    "3d68e79a72fb1133155e4409b4b5f30acb4f6680b991c50d2b8f7f2545944e81":
                    "3d68e79a72fb1133155e4409b4b5f30acb4f6680b991c50d2b8f7f2545944e81") ||
                !dependency(address(0x218e6c0),0x4f6,steam_?
                    "f02cb09eaa91edffa9038c1e6e9dc97502c09d024f85356ad789321381947e62":
                    "2e8aa97d35670ab50d15bd0e26e94c2fc0647808c79b4029147bb2212c764009") ||
                !dependency(address(0x218ebc0),0x8a,steam_?
                    "9e135b533fc335c38fe6c5f23e72c4e3bf3f320d5c831bce49fc6cd576dd4b5c":
                    "05ed6d01ab99f38b3b165c59cb0d7dee1c50e52d5d6c742a03352cd92adf3557") ||
                !dependency(address(0x218ec50),0x70,steam_?
                    "46c32e2e9c1a891d5164a6360df26b3e17ea8163ad2f8f034d0f32467be1db4d":
                    "8067cb3baabb4cbc21b8daa8b2d34d109100bbed651a55ad6e1619880fb21487") ||
                !dependency(address(0x218ecc0),0x4f6,steam_?
                    "16f997085a8fefa32302f92143c98d168694fb8782fabc70af2289ae1bb94642":
                    "085d5aa7aa0f5f09a154418fabe77744f7f0c0c44b9df8f938be79f972c479f2") ||
                !dependency(address(0x218f1c0),0x8a,steam_?
                    "bcd9d136013936d94569003deb93d71dd3fa93702d2e0f3daded99e0545a71b1":
                    "51cc2fa7afa7147726be7348687cec730c9dbd7b9ac1e45fe3403c55f4435959") ||
                !dependency(address(0x218f250),0x67,steam_?
                    "b6d0a7ff84f8b30e2696b57b01601fb78a4c2eab3a6435b5d0b3c9622c923110":
                    "b0a4b3afe5cb9db996ec5089b80e7f4e0e6913977f727ad619e9db41fa411094") ||
                !dependency(address(0x218f2c0),0x46,steam_?
                    "72c4215217f59f37af01bab892e9e9c4ec32f6c9426f138ced3cbd28c2e0a2ef":
                    "e6f3166c3577915799b8ac12a8774058a5772d734c6f96eb4f61d4069594f3f4") ||
                !dependency(address(0x218f310),0x9,steam_?
                    "b004cc0f848417dd90f500b3a60c24306b558bc3a33e61582f747256ff7ff498":
                    "9715bd156251ab038984bb24d516b37cb0fede29301c3ea934dbb8fff76ad658") ||
                !dependency(image_+(steam_?0xfd5f860:0x74d2250),steam_?0x293:0x296,steam_?
                    "0e2c6becc99777cbe0f4e015b3892f3e12895c4acc765b761eb4cb62ec8e6775":
                    "065241e7b6930887f46208f62a8ff2158614c0827e0b780e0e5df551209cf33e") ||
                !dependency(address(0x218f5a0),0x7c,steam_?
                    "15a9a7549e844301530126c5e969d169421be84a2c25af0bdf600e8bd42a0a46":
                    "15a9a7549e844301530126c5e969d169421be84a2c25af0bdf600e8bd42a0a46") ||
                !dependency(address(0x218f620),0xa9,steam_?
                    "7869d1d910ca6c4b88ad7abacbe8b3ccb5e182520e08e065dc1b1f3b6dd9e3e6":
                    "7869d1d910ca6c4b88ad7abacbe8b3ccb5e182520e08e065dc1b1f3b6dd9e3e6") ||
                !dependency(address(0x218f6d0),0x2dd,steam_?
                    "b2fe276735b69db022eee728cee5df8b551a6471cee82c4cee80ac81a547a9cf":
                    "53e5290494c080ff6e0ef37adaf7812d9b38a62a5afd8f7ae58cea8ec32003a6") ||
                !dependency(address(0x218f9b0),0x140,steam_?
                    "50a0d5034f8f19f63dcfe44f069cc47889420ac4475b1d7b389b937772ccac5f":
                    "be43f3f64e996a511edff764c4cb8f19a6bd0c0ff223c4433e2ae792a003debb") ||
                !dependency(address(0x20a63a0),0x1a6,steam_?
                    "e8ae958f4ee21323c7a7cda671c567bbd44b637a87c7f522afd11aa4c3db5f12":
                    "eb478ce1fa88202192154c697f4bb6284f1372c37c22e4c406946d37c463f43a") ||
                !dependency(address(0x20d17a0),0x12,steam_?
                    "99da817b880ff1fd4067759f02f8c88b59bec8f99266da861be97976443357d5":
                    "2f4ff4562c798b082202eea58e6559a0944b166f61a028f69e81582dbba17d50") ||
                !dependency(address(0x2190780),0x24,steam_?
                    "ffeeab98ef5b1be020ee0e23cfdb2dfa73e8387335455d5c2e5b45ca102a2d46":
                    "f171d23318715642a829b2b4c78160fd00a8c8ac489913646ffddb97beb3a4cc") ||
                !dependency(address(0x21907b0),0xa04,steam_?
                    "087a524be6aba75ef11f3a1843410949b56d80f78b07b3c0759627b8d29b9a9a":
                    "9ebcc13f768d1c26e756e0ecff6f572e829126df3bc34dbf0bb3cd00464caf2d") ||
                !dependency(address(0x2191390),0x75,steam_?
                    "a979383dac14cfe6e3822fcd9098887098078f9956227a7f59fcbab37feac40f":
                    "53b3452e116a962158755ec05d2f43a92cf952753725b89f2d1ba151f9937dfc") ||
                !dependency(address(0x2190180),0x40b,steam_?
                    "6a811031decf7a984f048c2cf30fa166ae43a857b8fbf7cf2fc07b36396579de":
                    "ff7f9547e6175984b72a53d28c1dfbf217cf39ac6b124a6f7107a545ba4fd3ae") ||
                !dependency(address(0x1fe6f30),0xa44,steam_?
                    "146f30a9bfd1e8019c417b38561a55dafca02c10c2d201dd7f9ddd249a4b1aaa":
                    "a44d261ebb90040ff7125b645c566bb8b7c05498a4022e4f6bb0b6412e79acdf") ||
                !dependency(address(0x20a95f0),0x86,steam_?
                    "967df86b3096dc34072ae79f2f588ec035fdf6e0bc63225c2593863952d53b13":
                    "1d7acc85a55055b838893c1adc1a530cffed2c8865a970c912cae4726df43ccd") ||
                !dependency(address(0x20aa8f0),0x73,steam_?
                    "fb3b516ef9d0497d8fdf81fd9eb152cfa0e185fa1f100a93bed66ea196564d49":
                    "36e948aa267757c294eea9b5abfb18827c21500cd3749e04f022cfa2978a53f2") ||
                !dependency(address(0x20078e0),0xfd,steam_?
                    "6f685f76c1d8ef74e21c13272fdeda57529317b307e1364c918abea3fe44e92e":
                    "98306b25f7b70c68981b4a2e5cd2f2a22e6c04c5d2169b6c51518e321d1b03ba") ||
                !dependency(address(0x20a8b50),0x1d2,steam_?
                    "12f7564136d855bbba5ca117f5304ad5c2dc57d4f2dcef3e87b7db051bc3499f":
                    "1b502eb24683c169688c94a3e92214b8b9ffa8e83cc5b03712f223fa5e17763e") ||
                !dependency(address(0x1ff6570),0x1f0,steam_?
                    "7d4f8ad0dd5c08f25029ba8e202643cb3b262949ea1d13eb87f9fcd11688ea53":
                    "27c1b797647b9da1433934aba1ce92615dbc49f02c22e574ff991dd6596ab6dd") ||
                !dependency(address(0x1fe6b00),0x261,steam_?
                    "498bc5c2921309182d765a2f07e036a2197750b0c398d0865b66991d6dd0cf52":
                    "4e581540f3b938efe6dc1f40cda3f51746dad3e9feff846ef5af881156384beb") ||
                !dependency(image_+0xab950,0x98,steam_?
                    "3c09022f329d914b0fbf62ed19c7187038ddaf845a488472dae0b0d81292e22a":
                    "3c1101b4739d23d6dfd81e1b94297de4d524cc8bb054ff780378f8a436156890") ||
                !dependency(image_+(steam_?0x185b0930:0x78ab4b0),steam_?0xf4:0xfb,steam_?
                    "15569fce40d25420807e8f02b83ae241e97e5b8eb20b196231c100e7e01e8b6b":
                    "c26d92af020b5b91a5194852102967e379a9d9ae724c4ccb5c817fe40a9e9935") ||
                !dependency(image_+(steam_?0x185b0cc0:0x78ac080),steam_?0x289:0x280,steam_?
                    "4824a50e62577dd15d9848b61222b085967bf4a423f6a79e47a8512409b7054b":
                    "d833f8ae871f693804fde3eff9569ebe80c1fea9dd8a0b62d058abcda813cd4f") ||
                !dependency(image_+(steam_?0x185b1ec0:0x78ad960),steam_?0x7e:0x84,steam_?
                    "a577d0435090849458e2667b4e7791fdc6e9f5f945e4f51ac8056f1f23fc0974":
                    "f5653f391eb0c35e4fc02252f42fe5de1649ce9f7ae41166ab244cabebc553a3") ||
                !dependency(image_+(steam_?0xfd61cd0:0x74d3e60),steam_?0x84:0x85,steam_?
                    "e4a870a9200a4ea227d1c947e9d900d5db6e75eeadfc862b77f50e6cb8616d29":
                    "7bc11a7d0f50f4885f785f8d229a1fd70e2d4d4c62f6f5c7809b44ef0674a00f")) return false;
            if (!add(0x2373d80,0x62,
                    "57acaf8a176cc3e1c86c312fe2c73dd1d9f15dd696bc4b5c25545251775ea62e",
                    "232db30219cfbc29d4a9a36d9d8606765ea8e5cc8b53185aa05f264f3de3c186",
                    "enum.wheel.destroy",Wheel::Delete,Wheel::remove) ||
                !add(0x2373df0,0x9,
                    "f98ff95ae1c64cd212e275f912e71eda479633cbc9298f70e55160da49ad5557",
                    "c5b4fb6757c4f41a6cfe2063827040218ae1494af8d5e5ded7055eb579aa2f99",
                    "enum.wheel.reset",Wheel::Reset,Wheel::reset) ||
                !add(0x2373ee0,0x6f,
                    "92bf31aa24144d583761d54accd9d265be46b453386fd608bf336d8dc4646278",
                    "92bf31aa24144d583761d54accd9d265be46b453386fd608bf336d8dc4646278",
                    "enum.wheel.process",Wheel::Process,Wheel::process) ||
                !add(0x2373f50,0x9,
                    "9849e902b99e27d885836c0525358baebe41f23d020d00756f1b20f1f92eed39",
                    "1eaff8b5467e9d34ceba023eac7899507d341d1946b26a20f231d05fd66c6971",
                    "enum.wheel.read",Wheel::Read,Wheel::read) ||
                !add(0x23741d0,0x9,
                    "ef886fda96e684af5e15958401b50c0f8c1c2f6e7f684fbd06b21042b99efeea",
                    "6389f633afe25ebd6a00285a6f588ade7c2a157e8dee8094af8413acb8aba6bc",
                    "enum.wheel.parent",Wheel::Parent,Wheel::parent) ||
                !add(0x2374250,0xc4,
                    "3532c392f642f3575039bee7111115d895babef82eb49a858aa20520cb81c4be",
                    "dae3b2022df4bbb7879167d2273931012c41a0e8fe38b8471ab3d58bd389cb5b",
                    "enum.wheel.clone",Wheel::Clone,Wheel::clone) ||
                !add(0x21918a0,0x7d,
                    "68ae9d5905c15f8e77a7de77358e45e53a9431ec6991499b0b81c5fa3f7303cd",
                    "c2fa45af0e171783bb301e2f70f75c9b24f0fd3de3398bc0dbc7c57d58146459",
                    "enum.bar.destroy",BarField::Destroy,BarField::destroy) ||
                !add(0x2191920,0x348,
                    "86e2d9d723eb05b710513a28ce17671fb432d6ffa5ccbfe44afb33fccf1b76d8",
                    "e567fabb318e5fc42cbfb9bffa7dd436a46c1ed880f95188c9e3a184616384ed",
                    "enum.bar.reset",Bar::Reset,Bar::reset) ||
                !add(0x2191c70,0xa1,
                    "f224d37a014f62014a0dd8a6ba7a7be9c4684e5d84cfd2589cdf6e1bc193a374",
                    "f224d37a014f62014a0dd8a6ba7a7be9c4684e5d84cfd2589cdf6e1bc193a374",
                    "enum.bar.process",Bar::Process,Bar::process) ||
                !add(0x2191d20,0xace,
                    "088d28cb1330b28afbcf0dc81ee33ba46e997a8838e98782f235f8f2d6ebd6e3",
                    "f9569639c247600f1b7b7d9856e938bf4a2ba0b32fcc5eb241621cdb77afd8e0",
                    "enum.bar.read",Bar::Read,Bar::read) ||
                !add(0x21927f0,0x9,
                    "f0cdec705fe86321fe788d4fab727f589fad6820ffa4a4974bc93de45147a4ea",
                    "8156b4a650311c02b1ac1617796ecb391b99bbf60502250248f45b44221d34c8",
                    "enum.bar.parent",Bar::Parent,Bar::parent) ||
                !add(0x2192870,0x1b7,
                    "0c3af832b356c306d406a4af543fa235da8b87fb49482e0edc92ac7c256481c0",
                    "4b08aae73073e7791158ca80d7b3d056a23956a32ef5c9185be44ac0e813ad67",
                    "enum.bar.clone",Bar::Clone,Bar::clone)) return false;
        }
        {
            auto table=image_+(steam_?0x52ed860:0x52e64b8);
            if (!dependency(table,0x48,nullptr) ||
                !mapSlot(table,0,0x224ff20) || !mapSlot(table,1,0x22505b0) ||
                !mapSlot(table,3,0x2250060) || !mapSlot(table,8,0x22516d0) ||
                !dependency(address(0x224fdb0),0x162,steam_?
                    "7f425e638cc7aa7f981a33bb26114cf0bf5abce3e27a21c0845d947484301475":
                    "c32f9235b79604437cdc70ea8f0f169c060f4e9b1aa0bfa9db3c5d0df87ff69e") ||
                !dependency(address(0x224ff20),0x34,steam_?
                    "f78a1dea7d8ee3cc23128866ab0afff6c3cfba4b702a412cc5f19654be70d65b":
                    "1153733cf9015c2ce4bd701c7520c1bd7552ba9339e48852d9789ccd412b82c6") ||
                !dependency(address(0x2251720),0x24c,steam_?
                    "000d9bbef9c2e15b5aec5420aa296e9b1a6c3679754e002067bb3f6f6ac15088":
                    "000d9bbef9c2e15b5aec5420aa296e9b1a6c3679754e002067bb3f6f6ac15088") ||
                !dependency(address(0x224f760),0x9b,steam_?
                    "8385c4093bd5720ffcc9fb797c55e2ead0e9d0e35dd90820f93aaf2c82f702a3":
                    "c55f21548aceb8d88272da704d3533e589894bc4d11a2bcc38d448e41feecfcd") ||
                !dependency(address(0x224f230),0x75,steam_?
                    "95379e0720c44449fe551aa22acee3815c3f5bdf78225ea72478356f49081e49":
                    "64d2d4f73106f20023e7bd4c89f4144474ade5b606b6c116651e01f2d091d817") ||
                !dependency(address(0x224ede0),0x80,steam_?
                    "79b0de6518f6c889261bbd52a78165e4b45a7cf4893236078d525500aa4e7f12":
                    "f936280adcf41c216a095be85f383f92336ea22f2d4ebe7477639489cf294aba") ||
                !dependency(address(0x224ee60),0x24,steam_?
                    "d9c950c8ab565fb7a785d78db3ce9dbe511b362741f4f63c1da6372438334516":
                    "3bae3c346d57a4ce0b256f7719ee5c510a3b3fd65fc2a18e43f06620ac0fb57d") ||
                !dependency(address(0x20a8350),0x1bb,steam_?
                    "a10e6858ac5037974694446aa59372cf4770ca97283dd9aef8953d0d134baf0a":
                    "3e88020d29b1981642e94b869daa669a2f96e993c93e435f9ad7d5dd91f65402") ||
                !dependency(address(0x224e820),0x528,steam_?
                    "639796db96eb24e1289050fb69d34bb61c5f6bf7ec27a25ab7655480414e17e7":
                    "e1c8f8c8694df11b89765b67bbe14557c815b5b502c6fe9580f42d1eb98aaa78") ||
                !dependency(address(0x224ee90),0x9,steam_?
                    "3365c8ab8f9f548617bc7a7ee93d583d969f48814719b631de808b7e26b0b418":
                    "168dfcfd35ce2d62742f98001cfd225c01896b6c37299c258eabb4a298ef1e37") ||
                !dependency(address(0x224f480),0x9,steam_?
                    "6899b05acc11b61cbcc3a989c44426140ba656e9c74fc5f2da57bd28a6d1cf92":
                    "8c7485a431a193a0bf87ac1f7088a051d29240e0a0fd8cf9c96d577885f00fef") ||
                !dependency(address(0x2028ae0),0xfd,steam_?
                    "799e0c03cb2fbe1ebfe28eaed8914917e9489b2043e5fbe2e34ef7d5d82a41ea":
                    "138dc4c138abaf53b612598866f164f15dff02fd64106433c4f1ef58b33a4999") ||
                !dependency(image_+(steam_?0x182ffd10:0x763fa60),steam_?0x84:0x7e,steam_?
                    "babc745d720b673e05a1cf29e775540bba32cfcedc0703d3e74c91e1b3821ae2":
                    "39b696f1e2b98b46c9f65056f7ff7f7d987b7ad9e21bda6ec5ea5294826cd7d8") ||
                !dependency(image_+(steam_?0x182fee80:0x763dac0),steam_?0x196:0x190,steam_?
                    "386ded7261676d0f0a7de465d5f85d1cf43dd0458357eb40510b8e8f10ce8ac6":
                    "6dbea5100793e23900bfe87787c2626604e9cc4419b06d708e7f585722c0d9ad") ||
                !dependency(image_+(steam_?0x182ff980:0x763e1b0),steam_?0x16a:0x16d,steam_?
                    "f4ec347ca8dbcc3f5c7a05f328f0337695d5f4008d7f6c859df621c161a461f8":
                    "5b255ad40999ed443509c313bc6a428d7114af34c8528f0c3487a5cb48135653") ||
                !dependency(image_+(steam_?0x8a0480:0x89cb30),0x77,steam_?
                    "9a0b2365b37c9e12da80fcba49f56896601667834822d39f18c176b92526ca03":
                    "0fc5d3f59c2cdf87b5550bbfa976dcea3969f3466f261c6cca04dd925cbf2160") ||
                !dependency(image_+(steam_?0xf7fd420:0x6eb33b0),steam_?0x58:0x50,steam_?
                    "19e5bf4ffa291cbcd24858caab0d10f9db0ed9259a655fe655dc46482ca3863c":
                    "6afefeb7c63fef9a588b1877a32560298c572586f950ea127ea3b6b80bb3acf4")) return false;
            if (!add(0x224ff60,0xfd,
                    "f4db54913143fd965bd6ab1ae1dc8b15b8077fb30591a4f2030b7a66811a1504",
                    "bafa1450556613b9225474213a5d2d6a5615ccf092b0ef1c09e6dcbfbda02272",
                    "enum.general.destroy",GeneralField::Destroy,GeneralField::destroy) ||
                !add(0x2250060,0x54b,
                    "4c2619577944a39ff070b02405a76f97ca8981b4ef49841b385c757aea82a217",
                    "36562f8ee7b346aa13d1b1c2093c840836067e1264dbeb6439ac41afaf7c5459",
                    "enum.general.reset",General::Reset,General::reset) ||
                !add(0x22505b0,0x1093,
                    "95994a54e5efcf2a9456bd0d90fe9957e62773366a40ae9dd0681b89d1cdaf52",
                    "469710a2afae6433572a2bfc976420302b8469e60584a9db2cc6e70bea6e3ad3",
                    "enum.general.read",General::Read,General::read) ||
                !add(0x2251650,0x9,
                    "e451e61ea8b66f4d756dcfa50255ca1f25fe38401d436870ea8294d63a64eb07",
                    "23c7b315ae5f9470e28279ba6ed3255d442ba11300a7813c5347760a982d1db9",
                    "enum.general.parent",General::Parent,General::parent) ||
                !add(0x22516d0,0x46,
                    "04cbfca4eea8fd0114b7f1dd90670f0d08210d03762ee9265386d8bf6e182e16",
                    "e4dcd62d70835825898ebb670a18626d632be25cc5c90d5501ef8ffd5274778a",
                    "enum.general.clone",General::Clone,General::clone) ||
                !add(0x89b9a0,0x86,
                    "75b9ca6d90eaf6bbf1c2019c2408e3aabce8c537867bb6f73efe0e7f076cfdf7",
                    "19fd6c6fe6bff5319913c282654a1655db276dce591963cfc0f9109f3818e7df",
                    "enum.general.communication",incident::Message,incident::message) ||
                !add(0x89cba7,0x2e,
                    "082c98bbc3ee7a177a7ae3f41cd493178a1ec5f5b959969db77b58bb498ba105",
                    "082c98bbc3ee7a177a7ae3f41cd493178a1ec5f5b959969db77b58bb498ba105",
                    "enum.general.unlock",incident::UnlockRow,incident::UnlockOriginal) ||
                !add(0x79c440,0xa4,
                    "5326fed3cd8c161a6b2fee0f8f860d44888a897041bf05705f2f772366bd6121",
                    "e5dd948d88943d81527ec9c7b344a6a08972a648b74e0305e002cfeabf4f6f29",
                    "enum.general.area",incident::UpdateArea,incident::updateArea) ||
                !add(0x79c4e4,0x261,
                    "cd168a0e7206a7b1ad4ea5fd990ae32843690c75f913468553fb803097a00997",
                    "350af77a68c78f2dda6c47d495ea3a205f20ae62017f12a5f4e1307f42c4ffd0",
                    "enum.general.area.row",incident::AreaUnlockRow,incident::AreaUnlockOriginal) ||
                !add(0x18caf50,0x9,
                    "66dc985fa9245ffcc248e96910274a357a6379b756525a0542156cf7a028b190",
                    "c5e7a68a8798dbf6d9b572fb80247404e632759a17e2e290148279c679a60da2",
                    "enum.general.populate",incident::Populate,incident::populate) ||
                !add(0x6eb3400,steam_?0x205:0x21d,
                    "caf90c5f31143b24ead24bee8098e62bfe925fee287266068454893ea5115794",
                    "0ddb458227ee47596f5eb918281e1579704d42e9bc9f548a53d66552bffbfa82",
                    "enum.general.population",incident::PopulationRow,incident::PopulationOriginal)) return false;
        }
        {
            auto table=image_+(steam_?0x52ed1d0:0x52e5b58);
            if (!dependency(table,0x48,nullptr) ||
                !mapSlot(table,0,0x2272260) || !mapSlot(table,1,0x2272a80) ||
                !mapSlot(table,3,0x2272350) || !mapSlot(table,8,0x2273f80) ||
                !dependency(address(0x2272140),0x119,steam_?
                    "4dda41e8f860cd3944e8d7c46be8a85faa3a781122fe061cef350dd4b49b9227":
                    "dc7d751915e58c9f96915faebd54b0c0017d0ea4a5bb7380c409efe4047aae46") ||
                !dependency(address(0x2272260),0x34,steam_?
                    "56e06eda39663af6cd7ba72bdf3f4d5421dcf80dfaa171d5eeeb364e390ffe58":
                    "312406a5a37d4ca55cdc42c6e2484df3ea54727173f3142ddddda4a3acee2b43") ||
                !dependency(address(0x2273fd0),0x48b,"bb3b814eac7569a87f4fe1479ea1d063476cd866b23e40e17742ce2fad2eead5") ||
                !dependency(address(0x2271210),0xb8,steam_?
                    "13f06e455be8e25fa5743a65c596f054f2661b943db6a9670e9af3f25f2b6aed":
                    "9207379638b2247f33eedd3d193939b7e94b30e2da22e05986f3f5b5d0496a40") ||
                !dependency(address(0x22712d0),0x48,steam_?
                    "2202aa761477fae0b7045a6df4c5a27a90426feddc4b5e9de9aa9715af28c6dd":
                    "4978a3f036d67f252299f5623269f424ef4aea4b8790e0a61fcac5b5f91412db") ||
                !dependency(address(0x2271320),0x60a,steam_?
                    "0c8fc7998bbb5b7d350695bae9c1403e5dc6bd144657df620a90537651491846":
                    "1f22a00f42efcccbfe4764a6d3d1796ed2d29ec8b23dd9976f6484c93ee6ae3f") ||
                !dependency(address(0x2271ad0),0x75,steam_?
                    "7b33ae2536bb40c379e1f4639d59d78312ba3df88d52115fb2557b0f5c386578":
                    "65db3166e4c851adb9c127889f5a8a2d0e43ae930654e0f3a48019554b6efba9") ||
                !dependency(address(0x2271c40),0x6f,steam_?
                    "c47f4a2ae8805329ffdfad22962560365e5512214fa5fc6c3a60d72e71d0d9eb":
                    "68b85a4ffb8c7709f66557fd8d69eec39d0cf5fae476f281301c1bebf2c96ea5") ||
                !dependency(address(0x22ef170),0x245,steam_?
                    "0aefab83c96486af9017ce2989ebbd2ab94319770ac00df56b3ec2e68d8e5782":
                    "3eec637026201bd4b307d8d0690f2028ea50dcdf05bb9b9cc553f2df3afd2e06") ||
                !dependency(address(0x209b780),0x81,steam_?
                    "774ae484dbad64aa25e7ffc69758aa7f295710ed01e8ce77fb76a6614a3c4c93":
                    "410538d5438308d61647e38985ff80266adc15d2b3cb666a5efcf1938513f68a") ||
                !dependency(address(0x205fb90),0x1dc,steam_?
                    "508d0f8a5d0322560ca1d7e5737f991d995f7f24384cca3101b229317459dead":
                    "be2a655e91b35bbde8c89da4aee68cd6dd182912878e0ce7d998d23f1da156a5") ||
                !dependency(address(0x20288e0),0xfd,steam_?
                    "bfff369ef739c301b9d7d3c7d0f6eed58c4446d208b705a3ef018d1bbf80ba8f":
                    "73043e0d555173b900576d9448208ef6495adda02fd542298cafa8e1732fe863") ||
                !dependency(address(0x20287e0),0xfd,steam_?
                    "09355805a0c7b42849d28f43fb1800542e2b85a4644be0407acf5b03220e90ad":
                    "116202e6137f26a62e910b48824b8faf213d6c37cbb3586fa9208f9fd4e92664") ||
                !dependency(address(0x209de50),0x11c,steam_?
                    "c92931a245e2dcb08b302b60b95e792de0a3ff682ae603173f761d82bddfbc76":
                    "0d107807cbbda1957c6be4a7bfeb46be82a8df71ad19fc543692459c59c53693") ||
                !dependency(address(0x2271050),0x94,steam_?
                    "bbffc3dfc1d73c9dd1d5a6574fcafdeb900a66a2745f89744803d9b484fa296f":
                    "1f1bf30b6e115e3873539c54ea263367412bc7806119279b8ead65cdba5dbee7") ||
                !dependency(address(0x2270fa0),0xa5,steam_?
                    "f10e3cea34ad4407b5df831f2970c0a2020e9cb10efef07bebf6ccf3c4770b6b":
                    "24b043439d31502f4efc2db0afde7629fce1dc3de5a14f883a1af2f6ae4d7d3f") ||
                !dependency(address(0x22710f0),0x8b,steam_?
                    "8bdc8175ca4f2414c5c009ce97f3520ffab9a0aa754f5d6e941cc237e47a8ab7":
                    "a3dd051c08e7028bc0d7884979552399daf7fb9890b518eecdba9214ec2155e7") ||
                !dependency(address(0x2271180),0x87,steam_?
                    "6ddf256d3ac042dead67a189358a7476bb0c97c8a425ba1e8241de1cb971328c":
                    "d4eda1b9e14f4329e402359deb2bfa3e5d29436e5ce4b8c8803450ffbed04704") ||
                !dependency(image_+(steam_?0x1877720:0x1873d60),0x44a,steam_?
                    "5ab45dd14f043a19c30d7c212eed0bafe5292598d7fb905c0dbb703bdf8ac989":
                    "bd90af68d5e8efef3ac993faa930cc393136e20cca3222e3a7e2d8bd7479f938") ||
                !dependency(image_+(steam_?0x1877030:0x1873670),0x2dc,steam_?
                    "06c99b8c8faeb268cc44dd5ab28c81b3b2b630b569c552633d88f4312b8a461d":
                    "691e287e4c240799ee1fc51b7522f6a99da3babcfcc2acd3eb380c9ed15b1f20") ||
                !dependency(image_+(steam_?0xf04140:0xf007a0),0xaa,steam_?
                    "ddaa91ebcb5a4f9ce72fdd6c3514c2e53ccd921b766ceef6738755084f1b53a8":
                    "c7288c9c8ffdb352e887c521dce0b6b7cec056f7703c10d27113987316eb9fc9") ||
                !dependency(image_+(steam_?0xac1bc0:0xabe220),0x59,steam_?
                    "ccf9163dee6f3261792e588a19fffb144caf2a6f56e03f093ace90092069ca25":
                    "2d1da29b7ef1ba2cc41e2de87f05173d7b16b0f3f4f6eece64ae091f5b856b49") ||
                !dependency(image_+(steam_?0xabe529:0xabab89),0xd0,steam_?
                    "6751bfccceaf02abde2de7042c193adde5f0adc667743ac79f828fa5de566147":
                    "2576f31025e1e12930229086f35a627d2f7e42a28d5ed957d3a0ad644cbf3498") ||
                !dependency(image_+(steam_?0xac17e3:0xabde43),0x47,steam_?
                    "321acdd169b6d7850ff2d2c6e91318928a46812e9a3f9676faaec16f75ed9045":
                    "aa9b641ceb1e046562c720ee8eedc8260bcc43d855e5446fe1f41f1eaa7544d0") ||
                !add(0x22722a0,0xa8,
                    "7877a6bea2a9509b89397ec035b5836c2903d26b521decfabb8d50d757e2c4de",
                    "978a2f87a7a7db0a84def4637f1f93206c641dc93b4599a2f9eba43185315be7",
                    "enum.incident.destroy",IncidentField::Destroy,IncidentField::destroy) ||
                !add(0x2272350,0x724,
                    "b3968d926eebd09327acb64bac9e4d189d447fa3cbf8c65243a1e1e1adcf8ccb",
                    "7bda7a30e143748210d26709a9529300894a7912eb9515cba91edf7b44b870c3",
                    "enum.incident.reset",Incident::Reset,Incident::reset) ||
                !add(0x2272a80,0x147e,
                    "86051ceb32b0c34fe4d9bfebc520bf5765119d1a0e137e382a4ec7c1b9c87afe",
                    "dae15ab352ad0e79e5fb5e3622de236a61ad0c50cf122160dbd161f20c9984c8",
                    "enum.incident.read",Incident::Read,Incident::read) ||
                !add(0x2273f00,0x7e,
                    "afc23e33c2cc86bc2b477fa777552a819489fa4c3e99bfc1d3a23ef4cdaf5db9",
                    "afc23e33c2cc86bc2b477fa777552a819489fa4c3e99bfc1d3a23ef4cdaf5db9",
                    "enum.incident.parent",Incident::Parent,Incident::parent) ||
                !add(0x2273f80,0x46,
                    "5533de804f1892cf1beca969a95045576e774bab599f454445dddb1f5a7409c0",
                    "879cb0b60cedad9d3e98a6a3b628acf6ee072cf9174c00542a5f0e660ebf6c90",
                    "enum.incident.clone",Incident::Clone,Incident::clone) ||
                !add(0x1872380,0x13a,
                    "a15d872f6a5f320e93f314e7abc7f0cf9ea82b33aba4b0fa8152815dfca243d7",
                    "a595e0b6ec13953a0bad40fc32b17d4dd73e2dea57040d828ad0faf06bdd2e5e",
                    "enum.incident.resolve",incident::Resolve,incident::resolve) ||
                !add(0x18724ba,0xc8d,
                    "541907de1685c376cec2eb14980c133a70b5c653dae6f847018cc8ff57b1dbc1",
                    "e29857528679de371fb51aa07763891162de59c2c57e4a2c912678343cd511ba",
                    "enum.incident.row",incident::ResolverRow,incident::ResolverOriginal) ||
                !add(0xabac59,0xdf,
                    "dd5103f13119c6b32e25cdf8ea92f3f9d852c463df7b680c82b59838be06a342",
                    "a3e3f94570e4737438de6be60eed4624df177fbacce0c479f31139134274beab",
                    "enum.incident.first",incident::FirstMurmur,incident::FirstOriginal) ||
                !add(0xabde8a,0x50,
                    "45a222b04e67e95b2276faf8f4ee0c8ae4f62abe0b458200211b0913f05ec863",
                    "924fd710ac6b83f71c4104cb7d7b1fccd7d515e97540632d33c793e7b6b49e14",
                    "enum.incident.second",incident::SecondMurmur,incident::SecondOriginal)) return false;
        }
        {
            auto table=image_+(steam_?0x52ecf00:0x52e5838);
            if (!dependency(table,0x48,nullptr) ||
                !mapSlot(table,0,0x2278f40) || !mapSlot(table,1,0x22791c0) ||
                !mapSlot(table,3,0x2279000) || !mapSlot(table,8,0x22795b0) ||
                !dependency(address(0x2278e90),0xa9,steam_?
                    "5c8a40ab1ded09bf8dab7fc95dc03963806baa40bfbb047c3b8e9737136715fb":
                    "41deabbc5c724831fa7ea5fecee54f38dcdaa4384c3900df46c7aca3880b29af") ||
                !dependency(address(0x2278f40),0x34,steam_?
                    "ff9a94cf032bf6107d4c32f7a0f27539ea33972f8ed3f0da2250a947c8d08849":
                    "5358f3ca53ee098752ed5f99bea2e89a9ce0742b1249fe640d2d58ca0890f21d") ||
                !dependency(address(0x2278960),0x36c,steam_?
                    "0023f5511359474e30e847b0763831876cff0fca9f81ad8a64e3bbed85e552ce":
                    "2df64e18a4ad7cc4a52815a23680dbbea2ef107fdc29edd547eceae9b6084911") ||
                !dependency(address(0x2278cd0),0x70,steam_?
                    "05e6922c31a4a976f7e83e3183f01fbe5a507da4a3fe8b16835fbe0e1d7b73db":
                    "9e2cd049912de0c2a57b07c9f191fafa13dd569743835b0320678740f899db51") ||
                !dependency(address(0x2028de0),0xfd,steam_?
                    "62fd9612eedce64bdaa92b5889ffecb331e5ec0b638e28ec87f79e7b035b00ef":
                    "bb75503a264ed263f1f310b15df9e76f058eba1cf7af8a3b3b32858d787f61c5") ||
                !dependency(image_+(steam_?0x1838b2e0:0x76881c0),steam_?0x84:0x8b,steam_?
                    "d04bceb6ce42fb7cf30364c5921aa79c159cf18c69eb3c9444549831d61dc389":
                    "f1530def364478d14c52ee1c8653a7455a67f63c9b02e0f7904071a4d853a20d") ||
#ifdef NMB_ENUM_FESTIVAL_TRIAL
                (nmb::festivals::staged && (
                !dependency(image_+(steam_?0x205b910:0x2057f60),0x154,steam_?
                    "15167e4d76aa00cf999b64fd7936f2354b63db9c40067158a9bd99748ece839d":
                    "1378993ec50d61f93410bcdd5ad5b53721cc47067412ff39cc336a9c014fbd06") ||
                !add(0x20580b4,0x85,
                    "e90ef48638497da98eaf1faa866df2e9a7563c1731836bcf8d9b735afa0b56ec",
                    "0a4571772b2c13cf37427e99b82dec33ce0e4e1868b35741ea615d9efec03ba4",
                    "enum.festival.action",FestivalAction,FestivalActionOriginal) ||
                !dependency(image_+(steam_?0x209b700:0x2097d50),0x154,steam_?
                    "46b15ec9f8de47a3115872a0ff4446e41f008215c967ba6a4bff20d6656e6efd":
                    "181a70879068016c9a4626b1f856bfef3f1e03097469d43c95b99f09d6a55f15") ||
                !add(0x2097ea4,0xba,
                    "e92c0c4ad1527fd528711777553bae4f1507e32fd48fa5c417771833534d265d",
                    "383557801c991b2e1537636015e1f17598285d9fc8bdebc0cd67a020a1260065",
                    "enum.festival.condition",FestivalCondition,FestivalConditionOriginal) ||
                !dependency(image_+(steam_?0x192bca0:0x19282e0),0x34,
                    "e76ce6dc9809c0684e3209873b1f1847b521260e3a6da87c91fb05488c2cd472") ||
                !add(0x1928314,0x2ad,
                    "fae9e58260134723b2f632a207ac359675660f02eb01af08bbf5454da890da5e",
                    "63481bb69762ecc6f4ca257cddd395c452e1b4cac31dedf44d76d4810b1d4b8b",
                    "enum.festival.archive.default",FestivalDefault,FestivalDefaultOriginal) ||
                !add(0x19285c1,0x15,
                    "05a33a741099af7e9860de11caa3bffe26459dabd28059d2bb4aaca2229852c4",
                    "05a33a741099af7e9860de11caa3bffe26459dabd28059d2bb4aaca2229852c4",
                    "enum.festival.archive.read",FestivalRead,FestivalReadOriginal) ||
                !add(0x19285d6,0x43,
                    "818755ecfe4f7d6bd1998fa628c6b119f640ce610b4e909fea87432e3df43975",
                    "47f9200ecef1c3c41e005f6c8f12c038075418afc89c2969918513c30a3d11ba",
                    "enum.festival.archive.write",FestivalWrite,FestivalWriteOriginal) ||
                !dependency(image_+(steam_?0x1096890:0x1092ef0),0x564,steam_?
                    "6550fe079e9ecedd0762963651974b5995049d3de9b215a32847f9456afa496b":
                    "14e76016ab94c7ef10929a10d6d77528f0c1407840f68e8a4c41aad3459af304") ||
                !add(0x1093454,0x265,
                    "3cc3c9560f0d776c5edd22559e919471599cf2187ff96474d11a2197be5f7246",
                    "5922ac8d0372a1dad67e95f6c839c212734aecb5e722bbcbfaebd0c9f1f53cd9",
                    "enum.festival.scan",FestivalScan,FestivalScanOriginal) ||
                !add(0x792f00,0x5a,
                    "de2abd0ae6a37f5ab44b6c48eb2b2e740d3f4ce9359d7b67b9c86711c25329da",
                    "de2abd0ae6a37f5ab44b6c48eb2b2e740d3f4ce9359d7b67b9c86711c25329da",
                    "enum.festival.explicit",StartFestival,explicitFestival) ||
                !dependency(image_+(steam_?0x241bb80:0x24181d0),0xd2,steam_?
                    "68692772ada59b91f68d1d90dcf6687a884534996bb0fa0e566738e349039fda":
                    "50366b6fe37e9db78d0cd7af8e6a97735a66e42df20439dbbe0175fad20574bd") ||
                !add(0x24182a2,0x834,
                    "2409e014fa4424cec76311e98effaf591b32f3662cf046d19a959024f57b380b",
                    "65ef340e9168c9433400e9a59493044f480371d3261a89a79c9a0f953dfd8f48",
                    "enum.festival.panel",FestivalPanel,FestivalPanelOriginal) ||
                !dependency(image_+(steam_?0x283faa0:0x283c1c0),0x5a,
                    "ce9d53dbeead7527f950a4f28db8adf3dbc9a21f2f68b7dc0470a864483dca59") ||
                !add(0x283c21a,0x251,
                    "46f195b06d8b01f134f24e1aae5e0c303043575e1a2e1f320a392a89a28b7b00",
                    "30b6ceed8031cb1c69a27deeb1eae72b934e4468923e78f13d37977d73657a44",
                    "enum.festival.tip",FestivalTip,FestivalTipOriginal) ||
                !dependency(image_+(steam_?0x8a90c0:0x8a5770),0x5d,steam_?
                    "7a71ca63aa71748b885197c808ebf41fab27af15562f7c4c65059b5ac134a3ec":
                    "7a406ff58d5f40d5f7e3a8f9061f9ecbe993f77f7591718639a6689a0468fe47") ||
                !add(0x793340,0x34,
                    "14a73d8cb37593f49ed1343e36a1180bf1ebadeb20392e19ff3c68fa12e33d1d",
                    "14a73d8cb37593f49ed1343e36a1180bf1ebadeb20392e19ff3c68fa12e33d1d",
                    "enum.festival.effects",festival_lists::Effects,festival_lists::effects) ||
                !add(0x793374,0x3ab,
                    "c6709b56a2d07976d070f9480fbbdccfae3d16ff75ce3567154d1830de379faf",
                    "e6c8cc0ae5197703e51c083608bbf6c016dc5ad8dee97dd3c725674851552d57",
                    "enum.festival.effects.row",FestivalEffects,FestivalEffectsOriginal) ||
                !add(0x7954a0,0x45,
                    "d2d4b8b2db80111e092f2edb633c32c80507a88d35f556d01c1d006aa9a599d4",
                    "4a6cef605df829139bfe44237cda8e47f3c67d3970f0935ec80c0192333b0dad",
                    "enum.festival.parade",festival_lists::Parade,festival_lists::parade) ||
                !add(0x7954e5,0x24c,
                    "79d99f09b9a6c85d8f3538bfe9632e50413fee17890326cd55fe529b46d8a6a4",
                    "9ee7ac9a23e2cde31eeba44d82794346c4d623ca885ebf97b0cd8e05647745c9",
                    "enum.festival.parade.row",FestivalParade,FestivalParadeOriginal) ||
                !dependency(image_+(steam_?0x227d070:0x22796c0),0x2c,steam_?
                    "9b495ae37a10df8dac18d9c3b0a1aecf74072e4f5278ee41dbbb9d524d44997c":
                    "d8783931a973b7759b9645a960cc530b5341d76e4ed0faa9498b6a5d0fb69b6e") ||
                !dependency(image_+(steam_?0x797430:0x793ac0),0x28,
                    "10c8744e73040f00210657fb2a27ef113560abd17418cb04ba350de8518fb3c9") ||
                !add(0x793ae8,0x449,
                    "14eaea3f5a8a0424429cd6abe0a326861d445cac5ed53bec7fee79be475162ff",
                    "80228dfebfbd10a88a83a148de6abaa8cc7f3279748ebd5e5c5a396fa590448a",
                    "enum.festival.decoration",FestivalDecoration,FestivalDecorationOriginal) ||
                !dependency(image_+(steam_?0x7961e0:0x792870),0x5d,steam_?
                    "78f135ae08bd17337f9203b10da4d20f09b3bfa9d043037716c4300185b8f4fd":
                    "642d198642082351e9b5a2ff32adb860678babdb44d9e8afaa4b3e72f71e65a6") ||
                !add(0x7928cd,0x248,
                    "bfcaec3b3bdb90d2f494e5f5fdc04d3040141d8b6e7c24e896107210fd110545",
                    "1a2b7609a994918768826748f4237615e4b7235a26fb32034769df6b8a82840d",
                    "enum.festival.warning",FestivalWarning,FestivalWarningOriginal) ||
                !dependency(image_+(steam_?0x796490:0x792b20),0x41,steam_?
                    "c66122aa7ac9d0c50c29ac4a1894e57a451d1e366077cdacc42653e0d773de8a":
                    "0e2f3fd62ea0999755b5e46a70aaaa9580cc10160351e17ffc07bdd1fdef0603") ||
                !add(0x792b61,0x29,
                    "0bb5aed6006c9e85e098777273b1830f0a0f5978ced34214fcb22c6aca2aa234",
                    "0bb5aed6006c9e85e098777273b1830f0a0f5978ced34214fcb22c6aca2aa234",
                    "enum.festival.protect",FestivalProtect,FestivalProtectOriginal) ||
                !dependency(image_+(steam_?0xfbad00:0xfb7360),0x1b1,steam_?
                    "59d3b39053115d1d9aeee4ae134127077dcbecef2a297cddc9c95ece3921b760":
                    "5008923f642f225b08ea46ec030714214daa6c92e301271888c66ebf14b93db2") ||
                !add(0xfb7511,0x344,
                    "91ae76ef98e7c5b16eeab68e073ff66637b591d988f3b071fdc0337106b6b71a",
                    "e97d11916e62e128ad641a323897fea4325a37a9f615cd748d2765a583da5aee",
                    "enum.festival.any",FestivalAny,FestivalAnyOriginal) ||
                !dependency(image_+(steam_?0x7984f0:0x794b80),0x10b,steam_?
                    "33d4b1c2fb2f4adc64b6d6dda5f59cb20e3ea2bc36f70d261c09a4c3a24de421":
                    "640a4a809609606f49cdf7b715377c1d483442b23a8b9453ac200f7e12586f8a") ||
                !add(0x794c8b,0x415,
                    "15fb38e0e81b93ff39d47673dd49e4cea9bb259230e67be951a582eab918a53a",
                    "6fed1a96d9c425f938fd8c572e41389841b4f0cd66f941a75113b237b1050bab",
                    "enum.festival.start",FestivalStartRow,FestivalStartOriginal) ||
                !dependency(image_+(steam_?0x798a10:0x7950a0),0x70,steam_?
                    "3cc376058236bba11b6de73d66d5faa3b65cd16bcb862166304e6d49635c960c":
                    "f08ac4a263e627f96484a510ef35a7eca0b26dea333e1a99e0d525256221e627") ||
                !add(0x795110,0x389,
                    "985a7e2e7eef10496175ec45b1793df3e208da72f7711e9b616f4deed8e5ce73",
                    "e0a62d764f2d8db0b16c167f4baab9ee31dbd1246f9492cfde38fb9a4afc1e4b",
                    "enum.festival.end",FestivalEndRow,FestivalEndOriginal) ||
                !dependency(image_+(steam_?0x1fa95d0:0x1fa5c20),0x5d,
                    "1601115bb8685990422a88d124fcfebdff6d81ef7d1b574eb6db8ce008ad8747"))) ||
#endif
                !dependency(image_+(steam_?0x798000:0x794690),0x1ee,steam_?
                    "809b5136e7d28fa158484cd3b32060ad2945d31e18c480423ddadbf746284e83":
                    "13c619e4d680fad61822189505a76959642a2b899480803da027d769b300ef03") ||
                !dependency(image_+(steam_?0x7981f0:0x794880),0x104,steam_?
                    "b20232f8fa690291aa5c3c2de86ea0111cc7ceb4352358709b1a1bcee9cbe483":
                    "34551b7b0cc3a1cd51a3c4c53eb0149d4559064d0ec28980cb67021225743aeb") ||
                !add(0x2278f80,0x78,
                    "0c4fe4f88dacbf948978ba0c26e940760dcb2df127a8566babbdced95050f60b",
                    "1bcb8404a2b9eb020fe8146b60300e16b6835783f9babea54481a19a8f6d39c1",
                    "enum.festival.destroy",FestivalField::Destroy,FestivalField::destroy) ||
                !add(0x2279000,0x1c0,
                    "1e7bc3e6fa7c2e83f1bb6853c3582473b16352e23106daf3f09f357b3d12cc84",
                    "cb6b1747175e9229ad5f35b1f77bb6a83f1fc17362a5a6438be0f64ab3b3ee65",
                    "enum.festival.reset",Festival::Reset,Festival::reset) ||
                !add(0x22791c0,0x36f,
                    "2029c6571e3d2e9e8c1ead49e94b4c5731f016d865cd7bbc7872363fff81a36a",
                    "f51ecd4c352f279b010a3fa3df7ed2accebfe5ea73a56f2ec427b49eb140fa84",
                    "enum.festival.read",Festival::Read,Festival::read) ||
                !add(0x2279530,0x9,
                    "6b726ce4f455c75ad62bbeb51bf611648dde73d2e05e61d5fffc24f4aa569799",
                    "9ef51f2bd7923c0e2bc89ee789a76444b8927e9b634d8c8c2fd70002f5a41a8f",
                    "enum.festival.parent",Festival::Parent,Festival::parent) ||
                !add(0x22795b0,0x10a,
                    "596ad53e51ea150f29c5e997adb5f4433acf85479d66e88bb32baaf55d22ba6b",
                    "5babcc08510af1ada5c2a5ada83d6b783ef798de91ed7f5ac21f04a5f4452de8",
                    "enum.festival.clone",Festival::Clone,Festival::clone) ||
                !add(0x794984,0x1fc,
                    "8d8ccd8a517c90f2c207320bc00a3aa362104a58a46d97846c6d7984a385d5ec",
                    "52119ff2c0f4ded53de38c8639362af477c96e61d264883b47278b340d8fd44e",
                    "enum.festival.select",FestivalMask,FestivalOriginal)) return false;
        }
        {
            auto table=image_+(steam_?0x52ed540:0x52e6378);
            if (!dependency(table,0x48,nullptr) ||
                !mapSlot(table,0,0x225e4c0) || !mapSlot(table,1,0x225e600) ||
                !mapSlot(table,3,0x225e530) || !mapSlot(table,8,0x225e870) ||
                !dependency(address(0x20165e0),0xfd,steam_?
                    "6fd147c7e59a26ffe745b4c7700fad80dbc3b0cdfa7786b2c6da6af4c687c90e":
                    "c801b03b6423cd3e910291a415e90ba61a716dfe9c8b0943e1b4794c8ac14b6d") ||
                !dependency(image_+0x4f950,0x17c,steam_?
                    "fa466eb89ea20d9d07e40c1e3c3049f22d854564128d772168d0ac950026e608":
                    "5385dbc40b6d14d216dbc4b30eae35a28d8a47b5638d9cbcb031f14e5be210a6") ||
                !dependency(image_+(steam_?0xa6bc52:0xa68302),0x5a,steam_?
                    "6ca3511e193ecaa0bc5927571a36269c587c42d132660dcc58f3b9b0095ce000":
                    "e44d700517d25c13809995f8682f5a14e63248dcdc5088608744fdc7643d3141") ||
                !dependency(address(0x225dd20),0x52e,steam_?
                    "480beae62592a0ea66e8be6a13d3c0c348d7fdec90c20fe1e88cc771944ed677":
                    "4f0fb08adfbd46814467ddaa5a7915975e4fb7f7ef2e3a04ada5f7d8391d3b28") ||
                !dependency(address(0x225e250),0x92,steam_?
                    "c1b8868e1c10a9ae4f4f8876f777dec614c632f455e6724e53affbf292c942a5":
                    "0ea69d66e50b8b4ec6c850f1bc7b9fa5c27837c6c4f3ee8509310cb1fb1c5d54") ||
                !dependency(address(0x225dc80),0x7b,steam_?
                    "b0ad95b9f293aece7d529052277c4d5df3b2301e8ed7b5991c88e2f05abc45d6":
                    "7555b31e3d25a58b41438fe52fd56de974f35dbbeeee0a29f27afc150d560cd6") ||
                !dependency(address(0x2133930),0x1bb,steam_?
                    "0ef8d05a78154ef18873c7ceeaa587f6e56e837acdf868fea7cef412e94b144e":
                    "06e657c58ed491aa3c12080c27bd5dcd30521851cebe65b1d716cb192b326625") ||
                !dependency(address(0x225e460),0x54,steam_?
                    "f231f4a25ead673b5a2d964114407c8810575a1b503403719ff7329395d9c179":
                    "4cb537e3deb864d85b21735073300426d14b16798071f98f520f96365137e414") ||
                !dependency(image_+(steam_?0x18341dd0:0x7651380),steam_?0xc5:0xcc,steam_?
                    "79286ca653e26995b1908cf5784ade4d24011dcc5075f8a7309402b8344b3a6f":
                    "d05da62d77c4a4ddf848dd97f177215f18163ce1d84b8d70e231257df0fefa6b") ||
                !dependency(image_+(steam_?0x183428b0:0x765e220),steam_?0x1fd:0x1ed,steam_?
                    "74e86749ef5c1e3480f1c2d277cc4b4cc9b9a1e34a00424d672e9f22b4412cdd":
                    "b5ce1ab233135c062b6899640411897f8a2a2ae1d5bdf9ff38b490124d14b112") ||
                !dependency(image_+(steam_?0x18343770:0x765f090),steam_?0x85:0x8a,steam_?
                    "843b3eb6a86d8013f467db5bdd4108ec723776865f8f3d202fcbe25ec297634e":
                    "975b9c5eb332a6d584e3837fffb73b5bc245c61670dd9756d4ccb16d29280845") ||
                !dependency(image_+(steam_?0xa6a5b0:0xa66c60),0x232,steam_?
                    "992cc1765109bae19f27bfb3b13848860e16213bc307abedb5e73e563d4b2b74":
                    "d7d3c38145bfcb2c30ed3bb11236c8080a3dc24882e7dddab612388539005a73") ||
                !add(0x213aa00,0x10b,
                    "2668c55289fb5c4edf42bb0f66cfd1ede1cb92cb88346fc952b2d768db69237c",
                    "e8133dcb974e58dade17b4e52d0dafb336669957293ddf062fd0f59b1bd45482",
                    "enum.workforce.format",work::Format,work::text.format) ||
                !add(0x225e4c0,0x62,
                    "58853c6b78ca040cf507277c4f047089fb34648592b3e32d74449ea2084b6f63",
                    "87003e7a4c3e6284e9c466ffebfc21a6f92948b6e9b24599fdf4ebbc6dd4593a",
                    "enum.workforce.destroy",work::Destroy,work::destroy) ||
                !add(0x225e530,0x9,
                    "98439e15fa7d57aa6f9bd3682cab3a8151258a8c713006036b4db1773e4bcc86",
                    "e3d93c1623094debdacfbce2b5f0f3cfda19280ab15f4f150fa6207772691277",
                    "enum.workforce.reset",GoodValue::Reset,GoodValue::reset) ||
                !add(0x225e600,0x9,
                    "5820a2021545814953051c51e5aa351736beb04114c9d7fb52c075f2dc5f10da",
                    "899359b4d46a56ff887c18e6aca8a06b0fa93faec3aa6794fed729158ecc398f",
                    "enum.workforce.read",GoodValue::Read,GoodValue::read) ||
                !add(0x225e7f0,0x9,
                    "99bf8e3c9d2fcb8c47a3e86bd91eeede07b548be7caf60066823cae614da9492",
                    "4a0e533625a5ab854ee21afa61d9b65f84e7ab8c40b558687f01e8144000ded2",
                    "enum.workforce.parent",GoodValue::Parent,GoodValue::parent) ||
                !add(0x225e870,0xe4,
                    "dd0622a3d89934542f3ec5f702e6cc9748ff76a273b9ebedebe30f5e723f0921",
                    "8931e6f401274b130e4d756962e2963c339f091d318677504a7f23b05e64decf",
                    "enum.workforce.clone",GoodValue::Clone,GoodValue::clone) ||
                !add(0xa66e92,0xb28,
                    "2ecb5d7f4f3451d83c01d23f88fb77ce8610ad3bece260a6c5d7b2cd70420e57",
                    "7a6bd94c1a382eb413e9e0e91669090c584d1beac69c6bb084f9ee8d482e86c4",
                    "enum.workforce.select",work::WorkforceScan,work::WorkforceOriginal)) return false;
        }
        {
            auto table=image_+(steam_?0x52c0f58:0x52bd768);
            if (!dependency(table,0x48,nullptr) ||
                !mapSlot(table,0,0x20ffdb0) || !mapSlot(table,1,0x2100650) ||
                !mapSlot(table,3,0x20ffed0) || !mapSlot(table,8,0x2102640) ||
                !dependency(image_+(steam_?0xfca8120:0x742e540),steam_?0x8a:0x88,steam_?
                    "023c4cce725834d2de5cecc8046b3715b46ad662df0be87af15fc5e21433a621":
                    "f7df5d8d426123fda79992f95c3dc41b9e88c7a788dfeb14f91cdecc01b7874a") ||
                !dependency(address(0x20fee10),0x8a,steam_?
                    "8805d4c6f91d29f281828445d17cfaba22b78ecb19bcfa9e936e5300c88c0d96":
                    "9155d22bd30f4752e8d7a8b427684dea7e63d4064f4c05cdc01d1138f00b7ad5") ||
                !dependency(address(0x20fe910),0x4f9,steam_?
                    "aa7a97eda38610b60b76034f166d0547ee0796d14ccfa08ef2000bdefe3d2a74":
                    "e54a608f813632a354a0ff04a35512f1120af8afb5e4df293078d6bfe439cbe9") ||
                !dependency(address(0x20a7710),0x1bd,steam_?
                    "28c4c05e39173c15fe76f626059f52966062db48030e62d0ba8f329a65c10761":
                    "e76a980fc7932a0b5008c49ebab907da58c7579294dae7ed95035efa1f546b4e") ||
                !dependency(image_+0xc89b0,0x12,"87684764eb6584e2be4c7d2cc0a00b0189734c6847d7e38cca12c14d0d387f5c") ||
                !dependency(address(0x2102690),0x56a,"49da6ef7a66f498c73f2626c55ef2dd986e415e50719dcb74437be117453c2f0") ||
                !dependency(address(0x20fe870),0x75,steam_?
                    "5705c112dd721102c8f4ce8dded33d914bb2fab16cd90154abbc0f95557047af":
                    "4a060a9b7bf6b4e8fd3676c82dc9c27badbe38c4ebc1e24f540f8e4182a5b7b5") ||
                !dependency(address(0x20fe680),0x1f0,steam_?
                    "dd5a484e482b5662406549afcb658dbd2765c7507bf6322b0e10866ca2c0adec":
                    "38a2adf20f4e03a047fb998f639da67b3ca3278ac3b0f4d9a11be1017184ba90") ||
                !dependency(image_+0x82590,0x5b,steam_?
                    "f42b8eb8792b3533cecdfd5ac6dc95b67bea8fcf491c1b4f62951902f6c161bc":
                    "7997db553eddee9553106e474bb33c69ccc99fa9ae0f905ff0b3f4d1eb89cf8a") ||
                !dependency(address(0x20ffdb0),0x34,steam_?
                    "3ce83a00c8e6afa104ceeac4e1a912339ee1aa0fef5a65b0fb1e3020b242ae66":
                    "1b6c202f100596a4005d4f3994e1eb54d9b795a297670da42923a5090552a748") ||
                !dependency(address(0x20ffc70),0x131,steam_?
                    "0e644edc43cdd8f266f7a20e94063f54568618c2150c7bcf70a510e0ecaabdb0":
                    "d9431225d3cc6b9563d7e7077e95e4bd2176dd85d424d5d17edf7ca9755b10f0") ||
                !add(0x20ffdf0,0xd2,
                    "bce8c6f170c8ac64f7c8e09766725b29d8bfeb5ddc927ca58f902c300df5f0a3",
                    "f43de5a80356143110cef4658c864af4411d784c3cbf8f2ba05b9a8d60650b5e",
                    "enum.tourism.destroy",TourismField::Destroy,TourismField::destroy) ||
                !add(0x2100650,0x1f61,
                    "ba179f4b6ba3afbd0970b0eb4e223e91599194ffd0599f5e11be4b5b73dc7e39",
                    "c6227a88c865bc232b093cd84eef35565aff035d0ef1176e115563f182c6a89a",
                    "enum.tourism.read",Tourism::Read,Tourism::read) ||
                !add(0x20ffed0,0x779,
                    "27386a83c94038e0f9669f1a3de43319644a4334b4219f61df0b5fce56a49e47",
                    "674f3c4ab23f4847c652d6ce7cc538b8ac629dc730a768733ebf70f2ab74aa14",
                    "enum.tourism.reset",Tourism::Reset,Tourism::reset) ||
                !add(0x2102640,0x46,
                    "d8846f359ec11be2ca12a19954c5bcf415a790a243ebc314f7128162812c2883",
                    "ea5bae4e720c0698005a356dfbd6d32df10f03457175ca050fb467c7d84f5024",
                    "enum.tourism.clone",Tourism::Clone,Tourism::clone) ||
                !add(0x21025c0,0x9,
                    "a8e610e78d436f8afc35c3a165368e0423b1bc945220ab09ab8a280034119769",
                    "0793c48362b845bcf9fbb9c600bddbfe21a3df7532c3217bd20a2add9ee3dc5f",
                    "enum.tourism.parent",Tourism::Parent,Tourism::parent) ||
                !add(0x20120e0,0xfd,
                    "dd98ad65120a595e61434ea2ebd25b5e18e68cf43e2f361d77a7a09dc7578cf1",
                    "f79de2a622f0ad6752dc399558a461b84d8cf3dba3d0447631da9358aedd790c",
                    "enum.tourism.getter",visitors::Getter,visitors::getter) ||
                !add(0x1005420,0x178,
                    "84d8f883aac00de0c50b1251c71c70df094a5ee46af819fe86bc0fcb9a8f645e",
                    "8ecd5903829f31bdea0a69d084b571cb72bba8e524f806970f76e33ad9d608f0",
                    "enum.tourism.select",visitors::Select,visitors::select)) return false;
        }
        {
            // The two generator entry jumps lead into separate code
            // sections. Reserve both complete destinations as well.
            if (!dependency(image_+(steam_?0x18416800:0x77364c0),steam_?0x7e:0x84,steam_?
                "1d0f2ed0d9a6ce59056827598fa32f69dd3a169cd692bf2910245c22e208a4d2":
                "a7a964ebc7b7bec61041904162cbfba06c586fd384462188c39e75b0737fa096") ||
                !dependency(image_+(steam_?0x18410db0:0x772d1b0),steam_?0x183:0x18a,steam_?
                "dff003879c485adf67ce17b5917f37b0bfbdd4dfe52a3b142c30cd18331bdcd9":
                "3c9d426adb7414542340a542e6e0e86f9c330298ab2ed1dd29fa9b801500ed63")) return false;
            using M=MapCallbacks<generation::Source::Generator>;
            auto table=image_+(steam_?0x52eb100:0x52e43e8);
            if (!dependency(table,0x48,nullptr) ||
                !dependency(address(0x22a7380),0x9,steam_?
                    "13cb4fd6bbb405e05447ad80bce924be870493ef5ac2a562e41a6a3112e33390":
                    "ad07a9443ea1ef4e3f098b986df02fc0d636734300819cd21fa5ac3815d50e53") ||
                !mapSlot(table,0,0x22a7f40) ||
                !mapSlot(table,1,0x22a81d0) ||
                !mapSlot(table,3,0x22a8000) ||
                !mapSlot(table,8,0x22a8680) ||
                !dependency(address(0x22a75c0),0x9b,steam_?
                    "202633c4fa3f7dbd387bbfdb8370d4f5c263a7146963e359ffd9eb54caf59a0a":
                    "7371e75ac18634691a6816fbcbbb6a16c95e4dd8e0b3635c94182cefcfd07bae") ||
                !dependency(address(0x22a7cb0),0x70,steam_?
                    "4e97b1e9673797b299f105e548ade9790f6b1ca1603e0019e38a9ba8002abe35":
                    "78dcb4d37f781557f4e0a3e942c90d7d681988f9cc4711eff75c0bbed96b99e6") ||
                !add(0x22a79a0,0x1d6,
                    "e9701dcc74daafcd19f8c59a0ae6d60aa15825a71a38bbfaaba36cc5ff544768",
                    "932fba999c16dda09d6659a43f71931eccce4464ec44e9866c0a1d1f07dd84b1",
                    "enum.map.generator.defaults",M::Defaults,M::defaults) ||
                !add(0x22a7f40,0x34,
                    "d7fa3645c833f4d450cb9a9d579a2f029046929fc07c83fc4d2ba38de7f04c56",
                    "89e4ed06520cc056aec7b2cfd50f0ad1a0783f5413f2d473f6a285ee38cbe0ff",
                    "enum.map.generator.destroy",M::Drop,M::drop) ||
                !add(0x22a81d0,0x42a,
                    "565b73023a8dd4c4ee19d90aaff86904938c2aa61432b294477fe293afe8d580",
                    "141bf3047d97c99bdcd984a77952c45d53ae601ec3a43a335da1a7c493064e80",
                    "enum.map.generator.read",M::ReadMap,M::read) ||
                !add(0x22a8000,0x1d0,
                    "097cfdf0a7e95e73c372e03624b79371ad260cddb4adb2e4dac4d0f4578486b3",
                    "ff78f69f4533050cdb14df7879e36d42f1271117f3c19c53257938cd9c1a1e92",
                    "enum.map.generator.reset",M::Reset,M::reset) ||
                !add(0x22a8680,0x118,
                    "487cd9e8e20cb05f3f3f91c9df1b0be306b10ecb544eb7537253fdbb3c18e6e3",
                    "8451c04caecdbf024a806a8c2ca6adf64da6e9389a76228694ffb088f69465fe",
                    "enum.map.generator.clone",M::Copy,M::copy) ||
                !add(0x22a8600,0x9,
                    "a1b51602de7121949dfeefc3f6ef82ab6c5da57bb537bd0a69b95f893454490e",
                    "dab718faabeeef8a668a31c306b9364c6bae91aecafa55d4eaaae02800fda364",
                    "enum.map.generator.parent",M::Parent,M::parent)) return false;
        }
        {
            using M=MapCallbacks<generation::Source::Object>;
            auto table=image_+(steam_?0x52efe30:0x52ecd90);
            if (!dependency(table,0x48,nullptr) ||
                !dependency(address(0x2355e40),0x183,steam_?
                    "9a123b94294481f863b5ebfa94376203c0c0da093f55f64f7d9c5f4db72dc429":
                    "37b934a905ef5c1cafade71de8a2cf5f124e3e590cd6ebbefcbe1331bb8ed5a1") ||
                !mapSlot(table,0,0x2356d50) ||
                !mapSlot(table,1,0x2357350) ||
                !mapSlot(table,3,0x2356df0) ||
                !mapSlot(table,8,0x23581d0) ||
                !dependency(address(0x2356080),0x9b,steam_?
                    "9906406b2cd587685a2a7ae652ee022f84f9e3f1ab9ca4f4c68e28f622d159ad":
                    "391e357e32c3586b9eb023f5e6bcf8af4aa6ff36bfbfe29a4cc5cc326a2dc07a") ||
                !add(0x23563a0,0x1d6,
                    "5b9e9387deb6ac14435498173eebca8be9d01aa8117f612fd13133b64b2e13b1",
                    "5c9ed1aa5cfa7743630a8937b0ddc076b2c9bc110180a4021ee80fb9ec08f01c",
                    "enum.map.object.defaults",M::Defaults,M::defaults) ||
                !add(0x2356d50,0x34,
                    "0346f35f4133892887930ab6f335af9ed83c32180920392e7736eaa18042ed20",
                    "09208a6f5acc50a79fed20dcb9b0a25291ae1b819e5fb528ac286871b562cc82",
                    "enum.map.object.destroy",M::Drop,M::drop) ||
                !add(0x2357350,0xdf1,
                    "362a54004e0e02b16d19de187985763a1d23f9420a85e7541092e77641dda540",
                    "a249f551c7d6ff3df3cf91ad26465cad9be7f7adfb0e5218ab12b759bd1511b9",
                    "enum.map.object.read",M::ReadMap,M::read) ||
                !add(0x2356df0,0x1a7,
                    "1adf8117766b0b803f566ca5188e8c04ec56b983963af63ed85b96b5dbf47880",
                    "1adf8117766b0b803f566ca5188e8c04ec56b983963af63ed85b96b5dbf47880",
                    "enum.map.object.reset",M::Reset,M::reset) ||
                !add(0x23581d0,0x137,
                    "be89619c38dbc78b19cfa26df71663d9a4f0fbeb8cebdc48351669066cfe7090",
                    "67d5b1fdb4dd658117f1f3d41810e4ac421a37d9b9e12afc68e6668a7b936cfa",
                    "enum.map.object.clone",M::Copy,M::copy) ||
                !add(0x2358150,0x7e,
                    "1da32cb225c50e426ddc8d718796e092645a8a719644f13107a3ce5f606abedb",
                    "1da32cb225c50e426ddc8d718796e092645a8a719644f13107a3ce5f606abedb",
                    "enum.map.object.parent",M::Parent,M::parent)) return false;
        }
        {
            using M=MapCallbacks<children::StreetSource::Balancing>;
            auto table=image_+(steam_?0x52ed5e0:0x52e6418);
            if (!dependency(table,0x48,nullptr) ||
                !mapSlot(table,0,0x225bb60) || !mapSlot(table,1,0x225c1a0) ||
                !mapSlot(table,3,0x225bc10) || !mapSlot(table,8,0x225ca40) ||
                !dependency(image_+(steam_?0x183041e0:0x7649e40),steam_?0x85:0x8a,steam_?
                    "fa73508ae56ec98bdbdbc2e91377c2af87abf7f2d1822b4d5a54d3ead7a3f10f":
                    "e7a229506553fcf3625f9ef7a0b4baaf69049451d6be9f552617db2413740548") ||
                !dependency(address(0x225b800),0xc4,steam_?
                    "3ed0ea9833c1ab9fd53852ddbd17ee53a412c6d3e3d4fb919709b59987a3cc69":
                    "30c29482518cede39f19672c6de2dd76306d2239fc29bc9b32ce012d116ea1ea") ||
                !dependency(address(0x225b8d0),0x86,steam_?
                    "fbab3e4f363764d835154d56b463ac03fa9c3d318c87a9a419197c40c3a4dfb3":
                    "1f8e031430bb92c0567124ac4a71ee3e861ecbb9f88cd88dd05d5f3012846742") ||
                !dependency(address(0x202d7e0),0xfd,steam_?
                    "1a879aac6f0e29d550cd8fd3f3d14dd93306da25f59e65333383a05f2f3b65e9":
                    "7d9e1b9733738d078978b2a3a1b76463d2f6803183d141046c9e4931dca6f06a") ||
                !add(0x225bb60,0x34,
                    "f621c784866bc9a22f84650c6abb561e9ead0d48ac0936043e6282c97470e2b1",
                    "b39873925602c06a547eac7a4b276eab5b90c6368d4f64882fffa8402ad6d661",
                    "enum.streets.destroy",M::Drop,M::drop) ||
                !add(0x225c1a0,0x813,
                    "1aea4cafcdcb59f5655bf7d35baf9e3c9a031994e6619e1a1620e7dbf6a9dd44",
                    "9310255ee0993f09a74de08b978b9d55b4cd9e84aa8eecbdf0d1faeac1779498",
                    "enum.streets.read",M::ReadMap,M::read) ||
                !add(0x225bc10,0x584,
                    "c49c9d80243b3f379befbdb7e906636d6a0287bf776a0d1f383a89e6adfef119",
                    "c49c9d80243b3f379befbdb7e906636d6a0287bf776a0d1f383a89e6adfef119",
                    "enum.streets.reset",M::Reset,M::reset) ||
                !add(0x225c9c0,0x9,
                    "3727e64516f4df0efab8588bb774957e2ca2d2a300db8e8437e80d3685e0d894",
                    "04e2b81df61ecebae67215e529b3439b9d23adca359437fef5e4201ee998e953",
                    "enum.streets.parent",M::Parent,M::parent) ||
                !add(0x225ca40,0x46,
                    "1aa2f0cd477ea5e924bdc10077c95fdeb8352ca9c7534bdeb2b498523d900682",
                    "a60ab652724c292e8ee3dcde2e78086eaaa8268b0b689bbf6882e72462d9feb7",
                    "enum.streets.clone",M::Copy,M::copy)) return false;
        }
        if (!add(0x2183200,0x167,
                "2d6a75ee1bf12816129599de2a4f724b674a2cefbbd04ed46425d5cc670d3f55",
                "04cb622f434d8257ff3aa8d4f91e77027eaa02633e0461d85198d5d82becda24",
                "enum.ornaments.read",LookAndFeel::Decode,LookAndFeel::decode) ||
            !add(0x2184480,0x9c,
                "a04837a01a153d6e94245e66e916f7c55b2b17b0582503779986b835dc42fdb3",
                "a04837a01a153d6e94245e66e916f7c55b2b17b0582503779986b835dc42fdb3",
                "enum.ornaments.assign",LookAndFeel::Assign,LookAndFeel::assign) ||
            !add(0x2183d80,0x8a,
                "b9f6d08acabf62a3b360c1a4d0c3db811203d577597b15f1932778cdeb6924e2",
                "bbea030147e237875519fd537c4434cc4b59b64be2d4d76939e8d731e144b83f",
                "enum.ornaments.destroy",LookAndFeel::Destroy,LookAndFeel::destroy) ||
            !dependency(address(0x2182cd0),0xe8,steam_?
                "07ff4fa3eeef512a164a473bc2aa83f522da981e6de1fd6140803ff6bff0bccc":
                "07ff4fa3eeef512a164a473bc2aa83f522da981e6de1fd6140803ff6bff0bccc") ||
            !dependency(address(0x2182ee0),0xa8,steam_?
                "5ceaca6fe00a861f795aeda2f8a52c315db75e8f2a2f0822094f5b59e81defed":
                "d07ec751af183c68b1a09dd4c5d32f34ffa18908bac9c27f68c64eda785d4c9a") ||
            !dependency(address(0x2181b60),0x45,steam_?
                "b6c6e82be639643e407630cf4753731369a6d30c14e8a462f37abc719a533938":
                "b6c6e82be639643e407630cf4753731369a6d30c14e8a462f37abc719a533938") ||
            !dependency(address(0x2181bb0),0x24,steam_?
                "fb92897e764045cc66418ad774e2d89baf307bbc2f4b3adc88381ba246e939d3":
                "788f222387b9d6069becb9e3731f96438a5c474126a96dd65a6c9e43456fc224") ||
            !dependency(address(0x2183130),0xc6,steam_?
                "5831261f8b5a58446e267802e26f8fce60c790a1efcf7525a6c10b0ac66fdedb":
                "e4a72ffb9255b80b8dfa588fe4aee48e04642a8d902a62961021e1b073902007")) return false;
        if (!add(0x217d540,0x6c,
                "57b3f34035ce9b89acaa59c0bf124163df296d2cb2f41a5b60e00bcde58d5b47",
                "d3ef2ef4cd94412d9ddcc66d310b395d873f6fafc079cc308df5a35a9b522b9a",
                "enum.supplement.initialize",Materials::Initialize,Materials::initialize) ||
            !add(0x217d5e0,0x9,
                "7da31b295d995239b3e0d4fe3b87262042f22f4b511b8e89775a7539bde34d9f",
                "564d18fb32ab146ce43f5523ae6d3955efadc3671ac1de970d06e8b4c6cca2e3",
                "enum.supplement.decode",Materials::Decode,Materials::decode) ||
            !add(0x217df10,0x6d,
                "279d0d527753ff889bd223682ca60a8df4098799c11457cb178fef19b1eb56e0",
                "279d0d527753ff889bd223682ca60a8df4098799c11457cb178fef19b1eb56e0",
                "enum.supplement.assign",Materials::Assign,Materials::assign) ||
            !add(0x217fac0,0xa7,
                "c347a552aa682126acc370ac8a07521b7a7ce40d639e2c8f36f61de8432f4797",
                "249fc439fb977b8d17b119f686785e1b1677fc532306b1e549812f778f9bc703",
                "enum.supplement.destroy",Materials::Destroy,Materials::destroy) ||
            !dependency(address(0x217cde0),0x519,steam_?
                "102f6fc78dc6cc159c2f099233fdab10e11a32966ac69e24140e7d0bebb265ed":
                "c57f69ee232269a2a1e8e80d92b5ecd55cb8b1483882f2896a3a22be969d88d0") ||
            !dependency(address(0x217cdc0),0x12,steam_?
                "b2ef90b259ca2fbf35d91e37923bb16431d229c5eac0123c41206a4fbc6d4b9a":
                "b2ef90b259ca2fbf35d91e37923bb16431d229c5eac0123c41206a4fbc6d4b9a") ||
            !dependency(address(0x217d4c0),0x75,steam_?
                "fd08aa57bf10f5dab10a108113c93ef185d12efa683cca7ab92000fd23625c01":
                "e641e767341f35871ea92df6e651e98ef92cc5fd65c35d150f8df3b4cbfaae5b") ||
            !dependency(address(0x221c3f0),0x237,steam_?
                "637085ed1069e7cde5a2dc620b6ece03b6a061c5751c912281a88c988e64d43a":
                "73b8364db23d484a3b93d180a7761d5dcc2e22d79c26ab55f6ad011f9f7feab8") ||
            !add(0x217d910,0x5fb,
                "1178baac4f6b23ff0af40305602ad8f158d0c609ae73dfead561cd75cfd226b5",
                "221ae513fbe5e2db20c0856b0a954a8874b4b50c30c4bdf1735cb9a019a4e417",
                "enum.supplement.materials",ReadMaterials,materialsRead) ||
            !dependency(address(0x2210b90),0xcc,steam_?
                "c951ec3ac0d308bc6d6b54a50a4e6dce8a212080577de0ee558a3fd5a11a6843":
                "58e92c08470ae6c9f1464d97a5ef9df506969d6666697e7142ecf17d730e017f") ||
            !dependency(address(0x217df80),0x2fe,steam_?
                "e3a52d7f1cb452d19b7e41347e22356a0a956e21282665caec3d86222791b593":
                "831a9c317c470c53e16061dabf4d458b6b9ad57700f364aa8d56e9c2c72288e9") ||
            !dependency(address(0x217d760),0xdc,steam_?
                "a975bae171816a64e71e1310564b89372240c4ead736d0054b095563044ccf80":
                "325ec3ef3e547a0ff5c98e20c274a79c6ae9220a5e17e58fda0e20ae50de3379") ||
            !dependency(image_+(steam_?0xfd50700:0x74c6710),steam_?0x17c:0x192,steam_?
                "5c3450dd3f9c69e098d878cac4197e43937eda3d2c78a2f94e17066e50b4f226":
                "d27dd43cb4a1f6c36d11aae2b7268c8a05aa8ae3386c72d13e981039ad590d32")) return false;
        if (!add(0x218af40,0x5d2,
                "967a789e5f74ee377629ab7e12981af356bb3358c264bfdde6e11716f863cc63",
                "c10973b640bef6fb8da6e8f42ef4d36a4a609eac774312bfd4647d1008800316",
                "enum.defense.reset",DefenseConfig::Reset,DefenseConfig::reset) ||
            !add(0x218b520,0x1cd9,
                "8c66b61c82ab8726c352f0f7edcf63f50ae0de53ce5a340f0a427deb1ef45ec1",
                "5832eb948c3a54188d2e6245c9b156fe2fec4b7ab3ae535aac460210527d651e",
                "enum.defense.read",DefenseConfig::Read,DefenseConfig::read) ||
            !add(0x218d2d0,0x472,
                "6c2300008bfdfc65da7ab2f03d35dad5b60d0b6e97b90c027b4cf58545a5e809",
                "6c2300008bfdfc65da7ab2f03d35dad5b60d0b6e97b90c027b4cf58545a5e809",
                "enum.defense.copy",DefenseConfig::Copy,DefenseConfig::copy) ||
            !add(0x218d200,0x7e,
                "2265f96544a91308ab46a7382404971cb9415b891c7c84a61dfca064a02247e1",
                "2265f96544a91308ab46a7382404971cb9415b891c7c84a61dfca064a02247e1",
                "enum.defense.parent",DefenseConfig::Parent,DefenseConfig::parent) ||
            !dependency(address(0x2188140),0xb5,steam_?
                "299faeafb199ee014d7f76674ecc2f3b2e333ea19df09049249684791427aeae":
                "b70b6e080aeb0b5be1ae33748174dd23b6b2fdd5187b47368a5538530bae71f3") ||
            !dependency(address(0x2188d10),0xb5,steam_?
                "3707f6e5e2444bf64a366a3e2fbe3155f24744a10e99570f32c8276953ff17e0":
                "fe5d7e25e1f338c1ddfbf52e4b6bb354142f556a8eef0e7415cb747fb7b7ed20") ||
            !dependency(address(0x21876d0),0x52,steam_?
                "d3a79bd1ab6fb648b394f55c66696fbc744aa71b86417048f28c5b4385908594":
                "bc9d6783166f39dd1d5d7c821fbb21fe01fda4d8bf90cf2a6d27311fbaacb8c0") ||
            !dependency(address(0x2188300),0x52,steam_?
                "da7a5b08a4f6e176fc577e7df88cce5eb2c10660d5dadd6433a48e4ae7f8d80a":
                "476221cc5ca368889f03dba4e1513f5e5a4f13c7382c92760ca8d3ada6f83ddf") ||
            !dependency(address(0x2187730),0x34,steam_?
                "e7843311681f5cf06d5754bc222a4f9323cc90f11c65cd5392f1794d68d0c40d":
                "a28705d1e3efdc1ca033be977c40afdc2b35f9733112d6d7073c984163bd6b7e") ||
            !dependency(address(0x2187f00),0x90,
                "d0ed95fd23159beae810edc52891b72a12f5532fa64620e34409eab4bf666421") ||
            !dependency(image_+0x8c250,0x11b,
                "7ece6d3193f8b0eed5524f574bb067cd1a8ef750f7261fe2000b3283b9fce15c") ||
            !dependency(address(0x2188ad0),0x8a,steam_?
                "cb34111f38a3211294e7892f18504f93b0d68b03b50fb709bdeab07cd90f56f6":
                "cb34111f38a3211294e7892f18504f93b0d68b03b50fb709bdeab07cd90f56f6") ||
            !dependency(address(0x2187770),0x6b7,steam_?
                "99e44fe291c4c4c213c74489df281c664cb96c2bee911259dc8a2739d3670459":
                "6278881d2187ca64d686b47ffa780248a1d9b5574a5581ab3699cdfb53a11d19") ||
            !dependency(address(0x2188360),0x6a4,steam_?
                "cb783a1d748c2ddbaea74ff58d6ff970902808484bd38ee20ac461fb9336a319":
                "2c5ae7dc1455732bd8de38b7cb08e6f4d85a1048393e4437eca8797ea83c3b30")) return false;
        if (!add(0x2186bc0,0x9,
                "5cca72987762608d8762def1647f95dd17a1c4f88c136bdc9f5f711718c33996",
                "ff09802a1450ea64e08ff4f7adfec948f2fc5b935c75b82395133a8d9d2d9d22",
                "enum.priorities.read",MultiSession::Decode,MultiSession::decode) ||
            !add(0x2186de0,0x68,
                "68be860966f083a8c07554e0edccf11e14b93a99c369894476a8bf247bb977b6",
                "68be860966f083a8c07554e0edccf11e14b93a99c369894476a8bf247bb977b6",
                "enum.priorities.assign",MultiSession::Assign,MultiSession::assign) ||
            !add(0x218ad90,0x1a1,
                "9f173567b225577a69da92dd7d9ebdb56d3164c7e9f9065cf9c3d093420aeac2",
                "d5605a3b08ecefb0794d7fd63308e0d380c7f22d83aa2726c9a60ca9bae03518",
                "enum.priorities.destroy",MultiSession::Destroy,MultiSession::destroy) ||
            !dependency(image_+(steam_?0xfd50e90:0x74c6a00),0x180,steam_?
                "815cbafc5d21c827acaed3eda792797faf7b9cddd2947c149ff510f3bae7ab1f":
                "5d30f461ac8991586843b1564626f8702d645ddadfd3e3d8f44d230ba517b90f")) return false;
#endif
        // Include all three chained unwind ranges of the XML reader.
        return add(0x2364ef0,0x180,
            "53134c554187f4a9b888eb49d59ded9284da834e006eaff8dcca394c00840d4e",
            "adc880ed92cc872652ec9afae79a8a5bfa7d05aa30ee76a46dd99b17c8f3aaa4",
            "enum.reward.read",Read,reader) &&
            add(0x23650f0,0xc5,
            "a81ac7be498aaa1d475964ae8de27ac2abe1c0618ab69c1b61ec67eef93cb766",
            "c80e40713b45bffe6e92bb1a77c64f85040a6e48198240fb3f8ad8b14b97ec34",
            "enum.reward.clone",Clone,clone) &&
            add(0x2364dd0,0x62,
            "df82d3d0fcd246df9bca492205bed93d741f1c56156a074abbe679bc849d885f",
            "a6c5a793f7a00519b7b5ca80ac511e5b2fba64257684489d855969addb655892",
            "enum.reward.destroy",Destroy,destroy);
    }
public:
    Group(Byte* image,bool steam):image_(image),table_(image+(steam?0x52ef7f0:0x52ec160)),steam_(steam) {}
    Group(const Group&)=delete;
    bool prepare(HookRegistry& registry) {
        if (owner_) return false;
        auto staged=registry;
        if (!validate(registry,Phase::Original,&staged)) return false;
        registry=std::move(staged);
        owner_=&registry;
        return true;
    }
    bool prepared(const HookRegistry& registry) {
        checked_=validate(registry,Phase::Created);
#ifdef NMB_ENUM_REGION_TRIAL
        if (checked_) {
            TradeFilterNext=image_+(steam_?0x25916ce:0x258dd5e);
            tradeDefault=image_+(steam_?0x64232a0:0x641e070);
            tradeDefaultReturn=image_+(steam_?0x20c2573:0x20bebc3);
            SelectedFilterNext=image_+(steam_?0x2761dc9:0x275e4e9);
            FilterEmpty=image_+(steam_?0x2762032:0x275e752);
            ProductFilterNext=image_+(steam_?0x2465f33:0x2462583);
            ItemFilterNext=image_+(steam_?0x2465fdb:0x246262b);
            selection::IslandCandidateTest=image_+(steam_?0x117fb2f:0x117c18f);
            // Restore the type index from the stack before advancing the cursor.
            selection::IslandCandidateReject=image_+(steam_?0x117fe3f:0x117c49f);
            selection::ResourceFirstTest=image_+(steam_?0x1181768:0x117ddc8);
            selection::ResourceFirstReject=image_+(steam_?0x11817b3:0x117de13);
            selection::ResourceSecondTest=image_+(steam_?0x11825ab:0x117ec0b);
            selection::ResourceSecondReject=image_+(steam_?0x11825f6:0x117ec56);
            selection::IslandFallbackTest=image_+(steam_?0x1176ca3:0x1173303);
            selection::IslandFallbackReject=image_+(steam_?0x1176cc3:0x1173323);
            selection::ScannerPoolTest=image_+(steam_?0xa5003e:0xa4c6ee);
            selection::ScannerPoolReject=image_+(steam_?0xa500a6:0xa4c756);
            selection::NestedPoolTest=image_+(steam_?0xcb8cff:0xcb535f);
            selection::NestedPoolReject=image_+(steam_?0xcb8d66:0xcb53c6);
            selection::IslandOverlapTest=image_+(steam_?0xf72d790:0x6d5a550);
            selection::IslandOverlapReject=image_+(steam_?0xf72d77d:0x6d5a53d);
            selection::ProductMaskTest=image_+(steam_?0xf778e2b:0x6dcaefb);
            selection::ProductMaskReject=image_+(steam_?0xf778e48:0x6dcaf18);
            selection::ProductionDlc=image_+(steam_?0x15d61b9:0x15d27f9);
            selection::ProductionReject=image_+(steam_?0x15d6237:0x15d2877);
            auto wheelBase=image_+(steam_?0x38e0:0);
            selection::WheelButtonsContinue=wheelBase+0x263e5f9;
            selection::WheelCenter=wheelBase+0x263e68c;
            selection::WheelApplyLocation=wheelBase+0x263ded7;
            selection::WheelSkipLocation=wheelBase+0x263dee0;
            selection::WheelLocationDone=wheelBase+0x263ed9f;
            selection::WheelButtonDone=wheelBase+0x263f30d;
            selection::PinRowEnd=image_+(steam_?0x24ae356:0x24aa9e6);
            selection::OrnamentsContinue=image_+(steam_?0x24a9dc6:0x24a6456);
            selection::ToggleOn=image_+(steam_?0x24affec:0x24ac67c);
            selection::ToggleOff=image_+(steam_?0x24b0073:0x24ac703);
            selection::ToggleEmptyOn=image_+(steam_?0x24afff4:0x24ac684);
            selection::ToggleEmptyOff=image_+(steam_?0x24b007b:0x24ac70b);
            selection::ToggleInvalid=image_+(steam_?0x24b0090:0x24ac720);
            selection::image=image_;
            selection::steam=steam_;
            selection::VisibleRelease=image_+(steam_?0x23bd2ef:0x23b993f);
            selection::VisibleSettings=image_+(steam_?0x21c3e0:0x219040);
            selection::VisibleUpdateReturn=image_+(steam_?0x23bd08b:0x23b96db);
            selection::VisibleSceneReturn=image_+(steam_?0x24be9bc:0x24bb04c);
            selection::BuildingListContinue=image_+(steam_?0x24aa317:0x24a69a7);
            selection::OrnamentListContinue=image_+(steam_?0x24aa13f:0x24a67cf);
            selection::LoadCategoryContinue=image_+(steam_?0x24aa4da:0x24a6b6a);
            selection::StoreCategoryContinue=image_+(steam_?0x24abfcc:0x24a865c);
            incident::base=image_;
            incident::steam=steam_;
            incident::UnlockContinue=image_+(steam_?0x8a050d:0x89cbbd);
            incident::AreaUnlockExit=image_+(steam_?0x7a0089:0x79c719);
            incident::PopulationContinue=image_+(steam_?0xf7fd483:0x6eb340b);
            incident::PopulationEmpty=image_+(steam_?0xf7fd663:0x6eb3603);
            incident::ResolverContinue=image_+(steam_?0x1875e84:0x18724c4);
            incident::ResolverEmpty=image_+(steam_?0x1876a9d:0x18730dd);
            incident::FirstContinue=image_+(steam_?0xabe601:0xabac61);
            incident::SecondContinue=image_+(steam_?0xac1832:0xabde92);
        }
#ifdef NMB_ENUM_FESTIVAL_TRIAL
        if (checked_) {
            auto base=image_+(steam_?0x3970:0);
            FestivalResult=base+0x794a77;
            festivalProperty=reinterpret_cast<decltype(festivalProperty)>(image_+(steam_?0x227d070:0x22796c0));
            FestivalActionNext=image_+(steam_?0x205ba6a:0x20580ba);
            FestivalConditionNext=image_+(steam_?0x209b85d:0x2097ead);
            auto archive=image_+(steam_?0x39c0:0);
            FestivalDefaultNext=archive+0x192831d;
            FestivalReadNext=archive+0x19285ca;
            FestivalWriteNext=archive+0x19285e4;
            FestivalScanHit=image_+(steam_?0x1096e03:0x1093463);
            FestivalScanMiss=image_+(steam_?0x1096cdf:0x109333f);
            acceptedFestival=reinterpret_cast<ExplicitFestival>(base+0x792f06);
            FestivalPanelNext=image_+(steam_?0x241bc91:0x24182e1);
            FestivalPanelExit=image_+(steam_?0x241c3d4:0x2418a24);
            FestivalTipNext=image_+(steam_?0x283fb1e:0x283c23e);
            FestivalTipExit=image_+(steam_?0x283fd21:0x283c441);
            FestivalEffectManager=image_+(steam_?0x8a90c0:0x8a5770);
            FestivalEffectsNext=base+0x7933b1;
            FestivalEffectsExit=base+0x793705;
            FestivalParadeNext=base+0x795529;
            FestivalParadeExit=base+0x7956b0;
            FestivalDecorationNext=base+0x793b28;
            FestivalWarningNext=base+0x7928d6;
            FestivalWarningSkip=base+0x7928fe;
            FestivalProtectNext=base+0x792b72;
            FestivalAnyNext=image_+(steam_?0xfbaeca:0xfb752a);
            FestivalStartNext=base+0x794c94;
            FestivalStartFailed=base+0x795022;
            FestivalEndNext=base+0x79511c;
        }
#endif
        if (checked_) FestivalContinue=image_+(steam_?0x7982ff:0x79498f);
        if (checked_) work::entry=image_+(steam_?0xa6a7e2:0xa66e92);
#endif
        // ApplyQueued can expose these entries even when a later startup
        // check fails. Install every continuation before enabling any hook.
        if (checked_) bindContinuations();
        return checked_;
    }
private:
    void bindContinuations() {
#ifdef NMB_ENUM_REGION_TRIAL
        using Generator=MapCallbacks<generation::Source::Generator>;
        using Object=MapCallbacks<generation::Source::Object>;
        MapCallbacks<children::StreetSource::Balancing>::afterParent=image_+(steam_?0x225fb8c:0x225c1dc);
        work::text.construct=reinterpret_cast<decltype(work::text.construct)>(image_+0x4f950);
        work::afterFormat=image_+(steam_?0xa6bcac:0xa6835c);
        TradeFilters::afterResetParent=image_+(steam_?0x20c302c:0x20bf67c);
        TradeFilters::afterReadParent=image_+(steam_?0x20c3700:0x20bfd50);
        PopupMainNext=image_+(steam_?0x2466032:0x2462682);
        PopupLeftNext=image_+(steam_?0x245efc1:0x245b611);
        PopupRightNext=image_+(steam_?0x245f740:0x245bd90);
        PopupOpenNext=image_+(steam_?0x2ef8ab2:0x2ef51d2);
        CraftListNext=image_+(steam_?0x105d407:0x1059a67);
        CraftLookupNext=image_+(steam_?0x252ceff:0x252958f);
        CommuterFirstNext=image_+(steam_?0x2695a5b:0x269217b);
        CommuterSecondNext=image_+(steam_?0x26964df:0x2692bff);
        expandCraft=reinterpret_cast<decltype(expandCraft)>(image_+(steam_?0xadde40:0xada4a0));
        HappinessDone=image_+(steam_?0xab7b0a:0xab416a);
        selection::NewspaperReturn=image_+(steam_?0x9b3863:0x9aff13);
        HarborListsNext=image_+(steam_?0x79aa25:0x7970b5);
        HarborEnd=image_+(steam_?0x79ae92:0x797522);
        HarborLookup=image_+(steam_?0xb110a2:0xb0d702);
        HarborAbort=image_+(steam_?0xb1156a:0xb0dbca);
        HarborProps::afterResetParent=image_+(steam_?0x1834b6ac:0x766690c);
        HarborProps::afterReadParent=image_+(steam_?0x1834e5ee:0x76677ae);
        Overlay::afterResetParent=image_+(steam_?0xfc907b7:0x73e7f67);
        Overlay::afterReadParent=image_+(steam_?0x20efb78:0x20ec1c8);
        PathColorDraw=image_+(steam_?0xc786e9:0xc74d49);
        PathColorSkip=image_+(steam_?0xc787ae:0xc74e0e);
        factoryDefault=image_+(steam_?0x6423fc0:0x641ed90);
        factoryReturn=image_+(steam_?0x20ef618:0x20ebc68);
        Happiness::afterResetParent=image_+(steam_?0x226a707:0x2266d57);
        Happiness::afterReadParent=image_+(steam_?0x226a7eb:0x2266e3b);
        Ships::afterResetParent=image_+(steam_?0xfd04537:0x746d4a7);
        Ships::afterReadParent=image_+(steam_?0xfd04cfd:0x746eacd);
        auto transferCode=image_+(steam_?0x39a0:0);
        TransferStartNext=transferCode+0x10142cf;
        TransferMissing=transferCode+0x1014b0b;
        TransferRowNext=transferCode+0x10144ec;
        TransferRouteNext=transferCode+0x1014dc0;
        Sets::afterResetParent=image_+(steam_?0x22a248c:0x229eadc);
        Sets::afterReadParent=image_+(steam_?0x22a2595:0x229ebe5);
        SetListNext=image_+(steam_?0x8ad162:0x8a9812);
        SetScopeNext=image_+(steam_?0x8ae0ac:0x8aa75c);
        SetLookupNext=image_+(steam_?0x8aebe9:0x8ab299);
        SetChangeNext=image_+(steam_?0x8aefbf:0x8ab66f);
        SetPanelNext=image_+(steam_?0x28531b5:0x284f8d5);
        CraftFilters::afterResetParent=image_+(steam_?0x1825e3a2:0x74d8772);
        CraftFilters::afterReadParent=image_+(steam_?0x1825f0bd:0x74d9fed);
        CraftItems::afterResetParent=image_+(steam_?0x183edd12:0x76fd182);
        CraftItems::afterReadParent=image_+(steam_?0x183ef1de:0x76fd38e);
        Commuters::afterResetParent=image_+(steam_?0x184bc59c:0x77b8d7c);
        Commuters::afterReadParent=image_+(steam_?0x230453c:0x2300b8c);
        Colors::afterResetParent=image_+(steam_?0x2090290:0x208c8e0);
        Colors::afterReadParent=image_+(steam_?0x20909cd:0x208d01d);
        BlueprintNext=image_+(steam_?0x1066773:0x1062dd3);
        BlueprintMissing=image_+(steam_?0x1066782:0x1062de2);
        QuestNext=image_+(steam_?0x1066814:0x1062e74);
        QuestMissing=image_+(steam_?0x1066817:0x1062e77);
        GhostNext=image_+(steam_?0x68bcfb4:0x689a52d);
        Articles::afterResetParent=image_+(steam_?0x183d9fc7:0x76deab7);
        Articles::afterReadParent=image_+(steam_?0x183da86d:0x76dff3d);
        States::afterResetParent=image_+(steam_?0x22b3f92:0x22b05e2);
        States::afterReadParent=image_+(steam_?0x22b4490:0x22b0ae0);
        ArticleNext=image_+(steam_?0xb8cf60:0xb895c0);
        StateNext=image_+(steam_?0xc4e671:0xc4acd1);
        ItemFilters::afterResetParent=image_+(steam_?0x229d287:0x22998d7);
        ItemFilters::afterReadParent=image_+(steam_?0x229d35d:0x22999ad);
        KontorFilters::afterResetParent=image_+(steam_?0x2306f07:0x2303557);
        KontorFilters::afterReadParent=image_+(steam_?0x230707a:0x23036ca);
        Wheel::afterResetParent=image_+(steam_?0x185b0947:0x78ab4c7);
        Wheel::afterReadParent=image_+(steam_?0x185b0ce5:0x78ac0a5);
        Bar::afterResetParent=image_+(steam_?0x21952f4:0x2191944);
        Bar::afterReadParent=image_+(steam_?0x2195707:0x2191d57);
        General::afterResetParent=image_+(steam_?0x2253a31:0x2250081);
        General::afterReadParent=image_+(steam_?0x2253f9c:0x22505ec);
        Incident::afterResetParent=image_+(steam_?0x2275d26:0x2272376);
        Incident::afterReadParent=image_+(steam_?0x227646d:0x2272abd);
        Festival::afterResetParent=image_+(steam_?0x227c9d2:0x2279022);
        Festival::afterReadParent=image_+(steam_?0x227cb90:0x22791e0);
        GoodValue::afterResetParent=image_+(steam_?0x18341de7:0x7651397);
        GoodValue::afterReadParent=image_+(steam_?0x183428ce:0x765e23e);
        Tourism::afterResetParent=image_+(steam_?0x21038a6:0x20ffef6);
        Tourism::afterReadParent=image_+(steam_?0x210403c:0x210068c);
        visitors::after=image_+(steam_?SpecialistSelection::steam:SpecialistSelection::ubisoft).after;
        DefenseConfig::afterResetParent=image_+(steam_?0x218e912:0x218af62);
        DefenseConfig::afterReadParent=image_+(steam_?0x218ef10:0x218b560);
        Generator::afterDefaults=image_+(steam_?0x18415fcd:0x22a7ddd);
        Generator::defaultMatrix=image_+(steam_?0x642af10:0x6425ce0);
        Object::afterDefaults=image_+(steam_?0x235a4f6:0x2356b46);
        Object::defaultMatrix=image_+(steam_?0x642df00:0x6428cd0);
        Generator::afterParent=image_+(steam_?0x22abbb5:0x22a8205);
        Object::afterParent=image_+(steam_?0x235ad3d:0x235738d);
#endif
    }
public:
    template<class Activate>
    bool publish(const HookRegistry& registry,Provider get,Activate activate) {
        if (!get || !checked_ || !validate(registry,Phase::Enabled) || !activate()) return false;
        provider.store(get,std::memory_order_release);
        return true;
    }
    bool publish(const HookRegistry& registry,Provider get) {
        return publish(registry,get,[]{return true;});
    }
};
}
