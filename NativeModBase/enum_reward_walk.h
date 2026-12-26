#pragma once
#include "enum_reward_draw.h"
#include "region_reward_bounds.h"

namespace nmb::region::walks {
using Byte=unsigned char;
using Call=bounds::WalkCall;
using Guard=item_allocation::HookCheck;
using Validate=bool(*)(uint32_t,void*);
using List=void(*)(void*,uint16_t,void*,uint32_t,void*);
using Expand=void(*)(uint32_t,uint16_t,void*,uint32_t,void*);
inline Validate validate{};
inline List list{};
inline Expand expand{};
using Links=void(*)(void*,uint16_t,void*,uint32_t,void*,Byte);
inline Links links{};

class Frame final {
    inline static thread_local Frame* top_{};
    Frame* previous_=top_;
    unsigned index_;
    RewardCatalog::Lease rows_;
    RegionalRewards::Walk fallback_;
    bool recursive(const void* pc) const noexcept {
        if (!previous_) return false;
        // The intermediate 2BD walk can also be called from an ordinary
        // root. Link its children only through the paired call edges.
        auto code=enum_sources::scheduler::base+(enum_sources::scheduler::steam?0x39a0:0);
        if (index_==3) {
            if (previous_->index_==1) return pc==code+0xada216 || pc==code+0xada28c;
            if (previous_->index_==2) return pc==code+0xada507 || pc==code+0xada5ad;
            return false;
        }
        if (index_==2 && previous_->index_==3) return pc==code+0xada42d || pc==code+0xada468;
        if (index_ || previous_->index_) return false;
        // Only direct calls back into the validator share its snapshot.
        // A predicate may itself initiate an unrelated validation.
        auto start=enum_sources::scheduler::base+(enum_sources::scheduler::steam?steamSites:ubisoft)[0].start;
        for (auto offset:{0x8e,0x12a,0x197,0x216,0x28d,0x32d,0x3ad,0x40d,0x46d})
            if (pc==start+offset) return true;
        return false;
    }
public:
    Frame(unsigned index,const void* caller):index_(index),
        rows_(recursive(caller)?previous_->rows_:enum_sources::draw::pin()) {top_=this;}
    Frame(const Frame&)=delete;
    ~Frame(){top_=previous_;}
    static const Byte* get(const void* pc,void* asset) {
        auto frame=top_;
        if (!frame || frame->index_>=3 || !asset) return nullptr;
        auto& sites=enum_sources::scheduler::steam?steamSites:ubisoft;
        if (pc!=enum_sources::scheduler::base+sites[frame->index_].after) return nullptr;
        auto property=enum_sources::draw::pool(asset);
        if (!property) return nullptr;
        if (frame->rows_) if (auto row=frame->rows_->lookup(property)) return row;
        // A missing companion still has eight stock cells. Never expose
        // the vtable to an instruction that now expects a count.
        return frame->fallback_.stock(property);
    }
};
__declspec(noinline) inline const Byte* Get(void* asset) {
    auto caller=_ReturnAddress();
    return Frame::get(caller,asset);
}
__declspec(noinline) inline bool Check(uint32_t guid,void* predicate) {
    auto error=GetLastError();
    bool result;
    {
        Frame scope(0,_ReturnAddress());
        SetLastError(error);
        result=validate(guid,predicate);
        error=GetLastError();
    }
    SetLastError(error);
    return result;
}
template<unsigned Index,class F,class... Args>
inline void visit(const void* pc,F original,Args... args) {
    auto error=GetLastError();
    {
        Frame scope(Index,pc);
        SetLastError(error);
        original(args...);
        error=GetLastError();
    }
    SetLastError(error);
}
inline void ListRows(void* input,uint16_t id,void* receiver,uint32_t flags,void* state) {
    visit<1>(nullptr,list,input,id,receiver,flags,state);
}
__declspec(noinline) inline void ExpandRows(uint32_t guid,uint16_t id,void* receiver,uint32_t flags,void* state) {
    visit<2>(_ReturnAddress(),expand,guid,id,receiver,flags,state);
}
__declspec(noinline) inline void LinkedRows(void* input,uint16_t id,void* receiver,uint32_t flags,void* state,Byte all) {
    visit<3>(_ReturnAddress(),links,input,id,receiver,flags,state,all);
}

// The entry hooks guard the full functions including the paired edits.
// Shared lifetime with the scheduler, getter trampolines and read-only cell.
class Group final {
    Byte* base_;
    const std::array<bounds::Bound,3>& sites_;
    struct Release {
        void operator()(Call::Target* p) const noexcept {VirtualFree(p,0,MEM_RELEASE);}
    };
    using Cell=std::unique_ptr<Call::Target,Release>;
    static Cell makeCell(Byte* image) noexcept {
        Cell slot(static_cast<Call::Target*>(enum_storage::allocate(image,sizeof(Call::Target))));
        if (!slot) return {};
        *slot=Get;
        DWORD old{};
        if (!VirtualProtect(slot.get(),sizeof *slot,PAGE_READONLY,&old)) return {};
        return slot;
    }
    Cell cell_;
    Plan plan_;
    const HookRegistry* owner_{};
    std::array<HookSpec,4> specs_{};
    bool linked(Guard::Phase phase) const noexcept {
        Byte code[0x130];
        return Guard::verify(specs_[3],code,sizeof code,&sites_==&steamSites?
            "43ef024f1d0c4dcb563f54de3810dd520979b8500330dd37c3807b158c9b1a35":
            "51090951928228eb1b26d2913e9e2e8a540e204261bb8f05fb5717ff033ec679",phase);
    }
    bool installed_{};
    bool verify(const HookRegistry& registry,bool enabled) const noexcept {
        if (owner_!=&registry || !Guard::available(registry,specs_,nullptr,false)) return false;
        for (auto& spec:specs_) {
            if (!*spec.original) return false;
            bool found=false;
            for (auto& hook:registry.hooks())
                if (hook.target==spec.target && hook.original==spec.original && hook.detour==spec.detour &&
                    hook.guarded_before==spec.guarded_before && hook.guarded_after==spec.guarded_after &&
                    !strcmp(hook.id,spec.id)) found=true;
            if (!found) return false;
        }
        if (!linked(enabled?Guard::Phase::Enabled:Guard::Phase::Created)) return false;
        return plan_.matchesEntries(installed_?Plan::width:Plan::original,[&](const bounds::Bound& site,Byte* code){
            auto index=&site-sites_.data();
            return Guard::verifyEntry(specs_[index],code,enabled,
                index==2?Guard::Entry::RewardExpand:Guard::Entry::Five);
        });
    }
public:
    Group(Byte* image,bool steam)
        :base_(image),sites_(steam?steamSites:ubisoft),cell_(makeCell(image)),plan_(image,steam,{cell_.get(),Get}) {
        auto set=[&]<class F>(unsigned i,const char* name,F detour,F& original) {
            const auto& site=sites_[i];
            specs_[i]={name,base_+site.start,reinterpret_cast<void*>(detour),reinterpret_cast<void**>(&original),
                       i==2?0u:5u,site.end-site.start};
        };
        set(0,"enum.reward.validate",Check,validate);
        set(1,"enum.reward.list",ListRows,list);
        set(2,"enum.reward.expand",ExpandRows,expand);
        // Only one padding byte follows List, none follows LinkedRows.
        // Entry checks accept regular jumps only at these boundaries.
        specs_[3]={"enum.reward.links",base_+(steam?0xaddd10:0xada370),
                   reinterpret_cast<void*>(LinkedRows),reinterpret_cast<void**>(&links),0,0x130};
    }
    bool owns(const void* target) const noexcept {
        for (auto& spec:specs_) if (target==spec.target) return true;
        return false;
    }
    bool prepare(HookRegistry& registry) {
        if (owner_ || !linked(Guard::Phase::Original) || !plan_.ready() || !Guard::available(registry,specs_,nullptr,false)) return false;
        auto staged=registry;
        for (auto& spec:specs_) if (!staged.require(spec)) return false;
        registry=std::move(staged);
        owner_=&registry;
        return true;
    }
    MH_STATUS install(const HookRegistry& registry) noexcept {
        if (installed_ || !verify(registry,false) || !plan_.ready()) return MH_ERROR_UNSUPPORTED_FUNCTION;
        auto status=plan_.installChecked();
        // A failed restoration can leave calls to the cell in the image.
        // Never retire it after a successful or indeterminate startup edit.
        if (status==MH_OK || status==MH_UNKNOWN) cell_.release();
        if (status!=MH_OK) return status;
        installed_=true;
        return verify(registry,false)?MH_OK:MH_UNKNOWN;
    }
    bool prepared(const HookRegistry& registry) const noexcept {return installed_ && verify(registry,false);}
    bool enabled(const HookRegistry& registry) const noexcept {return installed_ && verify(registry,true);}
};
}
