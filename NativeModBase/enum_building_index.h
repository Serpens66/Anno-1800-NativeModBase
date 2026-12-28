#pragma once
#include "enum_cache_scheduler.h"
#include "region_building_lifetime.h"
#include "enum_storage.h"
#ifdef NMB_ENUM_REGION_TRIAL
#include "region_generation.h"
#endif

namespace nmb::enum_sources::building_index {
namespace b=region::buildings;
using Guard=item_allocation::HookCheck;
using Phase=Guard::Phase;
using Ticket=scheduler::Ticket;
inline b::Change build{},clear{},destroy{};
inline b::Query query{};
inline b::Select selectBuilding{};

#ifdef NMB_ENUM_REGION_TRIAL
extern "C" {
    void GeneratorLimits(); void ObjectLimits(); void DecorationCount();
    void List0(); void List1(); void List2(); void List3(); void List4();
    void List5(); void List6(); void List7(); void List8(); void List9();
}
#endif

class Group {
    Byte* base_;
    const b::Layout& profile_;
    region::bounds::SearchWindow window_;
    b::Lifetime lifetime_;
#ifdef NMB_ENUM_REGION_TRIAL
    using Calls=region::bounds::ListCalls;
    struct Release {
        void operator()(Calls::Targets* p) const noexcept {VirtualFree(p,0,MEM_RELEASE);}
    };
    std::unique_ptr<Calls::Targets,Release> cells_;
    std::optional<region::bounds::ReaderPlan> readers_;
    bool installed_{};
    // The original helper also serves non-Region domains. Replace only
    // this cached Building call, with the original DWORD mask argument.
    static Byte allowsRegion(const Byte* context,const void* mask) noexcept {
        using C=anno1800::game::RegionConstructionContext;
        region::RewardPass::NativeError error;
        auto ordinal=scheduler::field<uint16_t>(context,C::cachedRegion.offset);
        if (ordinal>=32 || !(scheduler::field<uint32_t>(mask,0)&(1u<<ordinal))) return 0;
        if (ordinal<8) return 1;
        auto selected=catalog.load();
        if (!selected) return 0;
        if (!selected->fixed) return 1;
        auto& self=*active_;
        auto ticket=self.published_.load();
        if (!ticket || !ticket->fixedRegions() || !(self.indexed(ticket)&(1u<<ordinal))) return 0;
        // The native runtime can fall back to a static owner. This test
        // needs a Session link, not an already constructed AI child.
        auto steamProfile=scheduler::steam;
        auto cache=scheduler::field<const Byte*>(self.base_,self.profile_.cache);
        auto revision=self.window_.generation();
        auto valid=[&]{
            return revision && self.window_.generation()==revision && self.published_.load()==ticket &&
                   self.current()==ticket && cache && scheduler::field<const Byte*>(self.base_,self.profile_.cache)==cache;
        };
        if (!valid() || !scheduler::field<uint32_t>(context,C::sessionGuid.offset)) return 0;
        namespace sessions=region::sessions;
        sessions::Sessions registry(self.base_,steamProfile?sessions::steamLayout:sessions::ubisoftLayout);
        auto confirm=[&](uint32_t guid,uint16_t index){
            using Guid=uint32_t(*)(const Byte*,uint16_t);
            auto resolve=reinterpret_cast<Guid>(self.base_+(steamProfile?region::children::steam:region::children::ubisoft).guid);
            return index==ordinal && guid && valid() && resolve(cache,index)==guid;
        };
        return registry.cached(context,confirm,valid)==ordinal;
    }
    bool reserveReaders(HookRegistry& registry,bool steam) {
        cells_.reset(static_cast<Calls::Targets*>(enum_storage::allocate(base_,sizeof(Calls::Targets))));
        if (!cells_) return false;
        *cells_={List0,List1,List2,List3,List4,List5,List6,List7,List8,List9,
                 reinterpret_cast<void(*)()>(allowsRegion),GeneratorLimits,ObjectLimits,DecorationCount};
        DWORD old{};
        if (!VirtualProtect(cells_.get(),sizeof *cells_,PAGE_READONLY,&old)) return false;
        Calls table{cells_.get(),*cells_};
        return readers_.emplace(base_,steam,window_,&table).reserve(registry);
    }
    bool pathGetter(const void* receiver) const noexcept {
        const Byte* table{};
        const Byte* getter{};
        constexpr Byte leaf[]{0x8b,0x41,0x44,0xc3};
        Byte code[sizeof leaf];
        return unique_types::read(receiver,&table,sizeof table) && table &&
               unique_types::read(table+0x50,&getter,sizeof getter) &&
               getter==base_+(&profile_==&b::steam?0x14524e0:0x144eb20) &&
               unique_types::read(getter,code,sizeof code) && !memcmp(code,leaf,sizeof leaf);
    }
#endif
    std::atomic<Ticket> published_{};
    std::array<HookSpec,5> hooks_{};
    std::array<HookSpec,3> dependencies_{};
    const char* hashes_[8]{};
    inline static Group* active_{};

    // The global cache can outlive a registry and both addresses can
    // repeat. Pin the completed XML pass as well as the native pointers.
    Ticket current() const {
        auto worker=scheduler::propertyOwner();
        auto ticket=worker?worker->lookupTicket():Ticket{};
        if (!ticket) return {};
        auto cache=scheduler::field<Byte*>(base_,profile_.cache);
        return worker->pin(ticket,scheduler::sample(cache))?ticket:Ticket{};
    }
public:
    // Only scalar results can leave the window. No lock spans a worker
    // lookup, an allocator call or the supplied search.
    template<class Find>
    uint32_t search(Find find) {
        auto error=GetLastError();
        uint32_t result{};
        {
            auto ticket=published_.load();
            auto generation=window_.generation();
            if (generation && ticket && current()==ticket) {
                result=find();
                if (ticket!=published_.load() || current()!=ticket || generation!=window_.generation()) result=0;
            }
        }
        SetLastError(error);
        return result;
    }
private:
    static uint32_t Query(const void* cache,uint16_t id,uint64_t token,Byte a,Byte c,Byte d,Byte e) {
        if (id<8 || id>=32) return query(cache,id,token,a,c,d,e);
        auto& self=*active_;
        return self.search([&]{return self.window_.query(self.base_,self.profile_,query,cache,id,token,a,c,d,e);});
    }
    static uint32_t Select(uint16_t id,const void* criteria,Byte mask) {
        if (id<8 || id>=32) return selectBuilding(id,criteria,mask);
        auto& self=*active_;
        return self.search([&]{return self.window_.select(self.base_,self.profile_,selectBuilding,id,criteria,mask);});
    }
    static void Clear(void* registry) {active_->lifetime_.clearRegistry(registry,clear);}
    static void Destroy(void* cache) {active_->lifetime_.destroyCache(cache,destroy);}
    __declspec(noinline) static void Build(void* cache) {
        auto& self=*active_;
        auto error=GetLastError();
        {
            auto same=cache==scheduler::field<void*>(self.base_,self.profile_.cache);
            if (same) self.published_.store({});
            auto ticket=same && scheduler::site(_ReturnAddress(),0x20419f5)?self.current():Ticket{};
            auto count=ticket?ticket->regions().count:0u;
            auto bits=count && count<=24?(UINT32_MAX>>(24-count))&0xffffff00u:0u;
            self.lifetime_.sources(ticket?pass.receipt.load():0,bits);
            SetLastError(error);
            self.lifetime_.rebuild(cache,build,ticket && ticket->fixedRegions());
            error=GetLastError();
            if (ticket && self.current()==ticket && self.window_.generation()) self.published_.store(ticket);
        }
        SetLastError(error);
    }
public:
    uint32_t indexed(const Ticket& ticket) {
        if (!ticket || published_.load()!=ticket) return 0;
        return search([&]{return published_.load()==ticket?window_.indexed(base_,profile_):0u;});
    }
    Group(Byte* imageBase,bool isSteam)
        :base_(imageBase),profile_(isSteam?b::steam:b::ubisoft),lifetime_(window_,base_,profile_) {
        auto& profile=profile_;
        auto& life=isSteam?b::lifetimeSteam:b::lifetimeUbisoft;
        auto add=[&]<class F>(unsigned i,const char* name,unsigned rva,size_t length,const char* u,const char* s,F fn,F& slot) {
            // Only three padding bytes separate Build and Query. Both
            // trampolines must use regular entries, never patch-above.
            hooks_[i]={name,base_+rva,reinterpret_cast<void*>(fn),reinterpret_cast<void**>(&slot),i==1?0u:5u,length};
            hashes_[i]=isSteam?s:u;
        };
        auto dependency=[&](unsigned i,const char* name,unsigned rva,size_t length,const char* u,const char* s) {
            dependencies_[i]={name,base_+rva,nullptr,nullptr,0,length};
            hashes_[hooks_.size()+i]=isSteam?s:u;
        };
        add(0,"enum.building.build",profile.build,0x1bd,
            "dfcc8c6d72ff1a79b1848afddcd0193c11f68d9ff2bfd3b5d1baa7839d97e916",
            "ecaaaa4e3a06247721bbd584f0170e0eeb67f661d3bc0f3e856dbfa3d1e43315",Build,build);
        add(1,"enum.building.query",profile.query,0x8b,
            "eb398260b7acb398e6dbbbc3aa81e0c5f55f24f2c0d2fcba965ca51679ba72ca",
            "eb398260b7acb398e6dbbbc3aa81e0c5f55f24f2c0d2fcba965ca51679ba72ca",Query,query);
        add(2,"enum.building.select",profile.select,0x11f,
            "d77936cedbd025176a418944fa3e917938c4ff103e43372d3b5941281e71c538",
            "5757124ad9112de0d14bf33f2432413672e21bdf26d67ad647d8bd3e0ec41fa1",Select,selectBuilding);
        add(3,"enum.building.clear",life.clearRegistry,0xe4,
            "98372199e1d13ca37aed2fb5dd3a0c9f1ed2c7683962fda4a7fd8738f92a1464",
            "8b85275f8e4887acd2dd6165e64129a1f5b2bc65fc729cac37ca123e61e7d88d",Clear,clear);
        add(4,"enum.building.destroy",life.destroyCache,0x959,
            "71717fccf72a171e8e86181a61ddea1cf3b00115e7653d2216b1277595b07f89",
            "dfcebd1eaa312b710189ef0bac1959b8c62ee2ab046db5a22805aa45b1941a6e",Destroy,destroy);
        dependency(0,"enum.building.standard",profile.standard,0xde,
            "d7f3b9e0b15e765a81d9645627b801156710212ce2d0b67a60f1ee8dc7395763",
            "9bbb4637d91362a9490172606127a4be43999a922e571deefb2f41c944607c04");
        dependency(1,"enum.building.filter",profile.filter,0xfd,
            "eee6732c033a29cf4d520babf75e368cfcf96c85dc8b97ab23d01fc5764d1420",
            "289adc3cb66eed7195377a5be9b9157479bc1d50835fe9ed726f500c2b8b507e");
        dependency(2,"enum.building.property",profile.building,0xfd,
            "e39619fcebd7ceed1a90526639f447f897e80cb3ed1e660a33e97a337c27bb70",
            "0612a77eec2803dd34fa0c6c2c2ffda3d700a7f057b42e83bd7d54bc346dc812");
    }
#ifdef NMB_ENUM_REGION_TRIAL
    template<class Walks>
    MH_STATUS install(const HookRegistry& registry,Walks& walks) {
        if (!readers_ || installed_ || !verify(registry,Phase::Enabled)) return MH_ERROR_UNSUPPORTED_FUNCTION;
        auto status=walks.install(registry,&*readers_);
        // Even a failed restoration can leave an indirect call in the image.
        if (status==MH_OK || status==MH_UNKNOWN) cells_.release();
        installed_=status==MH_OK;
        return status;
    }
    bool enabled() const noexcept {return installed_ && readers_->matches(31);}
    static const void* project(unsigned site,uint16_t ordinal,const void* cache,const void* receiver) noexcept {
        const auto error=GetLastError();
        static thread_local b::Snapshot::Match result{};
        b::Snapshot::Match staged{};
        auto& self=*active_;
        bool hit=false;
        if (site<10 && ordinal>=8 && ordinal<32 && (site!=1 || self.pathGetter(receiver))) {
            const auto token=site>=6 && site<=8 ? (uint64_t{1}<<32)|(site-5) : 0;
            hit=self.search([&]{
                self.window_.project(staged,self.base_,self.profile_,cache,ordinal,token,site==9,site==1);
                // The first row can legitimately have GUID zero.
                return staged.lists[ordinal].first?1u:0u;
            })!=0;
        }
        // Finish ticket destruction and any nested searches before publishing
        // the copy. Rebase both pointers to thread-local storage.
        result={};
        if (hit) result.set(ordinal,staged.item,site==1);
        SetLastError(error);
        return result.lists;
    }
#endif
    Group(const Group&)=delete;
    ~Group(){if (active_==this) active_=nullptr;}
    bool owns(const void* target) const noexcept {
        for (auto& h:hooks_) if (target==h.target) return true;
        return false;
    }
    bool verify(const HookRegistry& registry,Phase phase) const {
#ifdef NMB_ENUM_REGION_TRIAL
        if (phase!=Phase::Original && (!readers_ || !(installed_?enabled():readers_->ready()))) return false;
#endif
        if (!Guard::available(registry,hooks_,nullptr,false)) return false;
        Byte code[0x959];
        for (size_t i=0;i<dependencies_.size();++i) {
            const auto& dep=dependencies_[i];
            auto range=*guarded_range(dep);
            auto overlaps=[&](HookRange other){return range.begin<other.end && other.begin<range.end;};
            for (auto& h:registry.hooks()) if (overlaps(*guarded_range(h))) return false;
            bool reserved=false;
            for (auto other:registry.reservations()) if (overlaps(other)) {
                if (reserved || other.begin!=range.begin || other.end!=range.end) return false;
                reserved=true;
            }
            if (reserved!=(phase!=Phase::Original) ||
                !Guard::verify(dep,code,dep.guarded_after,hashes_[hooks_.size()+i],Phase::Original)) return false;
        }
        for (size_t i=0;i<hooks_.size();++i) {
            auto& spec=hooks_[i];
            if (!Guard::verify(spec,code,spec.guarded_after,hashes_[i],phase,
                               i==1?Guard::Entry::Six:Guard::Entry::Five)) return false;
            if (phase==Phase::Original) continue;
            if (active_!=this || std::none_of(registry.hooks().begin(),registry.hooks().end(),[&](const HookSpec& h){
                return h.target==spec.target && h.detour==spec.detour && h.original==spec.original &&
                       h.guarded_before==spec.guarded_before && h.guarded_after==spec.guarded_after && !strcmp(h.id,spec.id);
            })) return false;
        }
        return true;
    }
    bool prepare(HookRegistry& registry) {
        if (active_ || !verify(registry,Phase::Original)) return false;
        auto staged=registry;
        for (auto& dep:dependencies_) staged.reserve(dep.target,0,dep.guarded_after);
        for (auto& spec:hooks_) if (!staged.require(spec)) return false;
        if (staged.hooks().size()!=registry.hooks().size()+hooks_.size()) return false;
#ifdef NMB_ENUM_REGION_TRIAL
        // Reserve on the permanent registry so the plan can check its owner.
        std::swap(registry,staged);
        try {
            if (!reserveReaders(registry,&profile_==&b::steam)) {
                std::swap(registry,staged);
                return false;
            }
        } catch (...) {
            std::swap(registry,staged);
            throw;
        }
#else
        registry=std::move(staged);
#endif
        active_=this;
        return true;
    }
};
#ifdef NMB_ENUM_REGION_TRIAL
namespace gen=region::generation;
// Borrow one completed pass, never a worker's partially built rows.
// The snapshot contains both property families and every live clone.
inline uint64_t mapValue(gen::Source kind,const void* owner,unsigned ordinal,
                         unsigned amount,unsigned size,bool count=false) noexcept {
    region::RewardPass::NativeError error;
    auto worker=scheduler::propertyOwner();
    auto ticket=worker?worker->lookupTicket():Ticket{};
    if (!ticket) return 0;
    auto cache=scheduler::field<Byte*>(scheduler::base,scheduler::steam?0x62da320:0x62d5050);
    auto snapshot=worker->pin(ticket,scheduler::sample(cache));
    auto rows=snapshot?snapshot->columns(owner):nullptr;
    if (!rows) return 0;
    gen::Columns::Identity id{kind,owner,&ticket->regions()};
    if (count) return rows->decoration(id,ordinal).value_or(0);
    auto pair=rows->select(id,ordinal,amount,size);
    return pair?(uint64_t(pair->maximum)<<32)|pair->minimum:0;
}
extern "C" uint64_t ExtraGenerator(const void* owner,unsigned ordinal,unsigned amount,unsigned size) noexcept {
    return mapValue(gen::Source::Generator,owner,ordinal,amount,size);
}
extern "C" uint64_t ExtraObject(const void* owner,unsigned ordinal,unsigned amount,unsigned size) noexcept {
    return mapValue(gen::Source::Object,owner,ordinal,amount,size);
}
extern "C" uint32_t ExtraDecoration(const void* owner,unsigned ordinal) noexcept {
    return static_cast<uint32_t>(mapValue(gen::Source::Generator,owner,ordinal,0,0,true));
}
extern "C" const void* ProjectRow(unsigned site,uint16_t ordinal,const void* cache,const void* receiver) noexcept {
    return Group::project(site,ordinal,cache,receiver);
}
#endif
}
