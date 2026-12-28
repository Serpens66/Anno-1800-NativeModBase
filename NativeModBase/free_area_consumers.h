#pragma once
#include "free_area_cell.h"
#include "free_area_xml.h"
#include "enum_cache_scheduler.h"
#include "enum_archive_live.h"
#include "place_context.h"
#if defined(NMB_ENUM_REGION_TRIAL) && defined(NMB_FIXED_REGION_TRIAL)
#include "enum_reward_draw.h"
#endif

namespace nmb::free_area {
// A shared entry must already belong to the cache in both registries.
// The subsequent require() also checks detour, original slot and guards.
inline bool sharedEntry(const HookRegistry& registry,const HookRegistry& claims,const HookSpec& spec) {
    auto present=[&](const HookRegistry& source) {
        for (auto& h:source.hooks())
            if (h.target==spec.target) return !std::strcmp(h.id,spec.id);
        return false;
    };
    return present(registry) && present(claims);
}

// Both XML readers require an active worker for the current selection.
class Consumers {
    using Guard=item_allocation::HookCheck;
    using Entry=Guard::Entry;
    using Getter=const Byte*(*)(const void*);
    inline static Getter getter_{},region_{};
    inline static Productivity::Reader reader_{};
    inline static TreeAccess::Count count_{};
    inline static TreeAccess::Neighbor neighbor_{};
    inline static TreeAccess::Select select_{};
    inline static TreeAccess::Apply apply_{};
    inline static TreeAccess::Place place_{};
    inline static Byte* base_{};
    inline static bool steam_{};
    inline static CellPlan::Source source_{};
    struct Context {
        enum_sources::TreeRows pass=source_();
        const Trees::Pass& rows() const {
            static const Trees::Pass empty(nullptr);
            return pass?*pass:empty;
        }
    };
    static Byte read(Byte* target,Byte* reader) {
        auto error=GetLastError();
        auto pass=source_();
        auto names=pass && loading()?pass->names():nullptr;
        SetLastError(error);
        auto result=Productivity::read(names,target,reader,reader_,loading);
        error=GetLastError();
        pass.reset();
        SetLastError(error);
        return result;
    }
    static const Byte* property(const void* asset) {
        auto caller=_ReturnAddress();
        auto result=getter_(asset);
        return TreeAccess::productivity(result,caller,base_,steam_);
    }
    static const Byte* regionProperty(const void* asset) {
        auto caller=_ReturnAddress();
        return TreeAccess::resolve(region_(asset),caller);
    }
    static void count(void* receiver,int x,int y,uint16_t type,Byte added) {
        Context context;
        TreeAccess::count(context.rows(),nmb::place::currentRegionProperty,count_,receiver,x,y,type,added);
    }
    static Byte neighbor(Byte* capture,void** candidate) {
        Context context;
        return TreeAccess::neighbor(context.rows(),neighbor_,capture,candidate);
    }
    static void select(Byte* state,uint32_t guid) {
        Context context;
        TreeAccess::select(context.rows(),enum_archive::live::currentArchive(),select_,state,guid);
    }
    static void apply(void* owner,uint16_t type,int amount,uint16_t area,const int* rect) {
        Context context;
        TreeAccess::apply(context.rows(),enum_archive::live::currentArchive(),apply_,owner,type,amount,area,rect);
    }
    static Byte place(void* owner,int x,int y,Byte flag,uint16_t type) {
        Context context;
        // Only this loop clamps existing bytes >=20 to 1. Recover the exact
        // translated tile. An absent provider leaves it untouched for re-save.
        if(!flag && type==1 && _ReturnAddress()==base_+(steam_?0x8d429f:0x8d094f)) {
            auto lookup=reinterpret_cast<Byte(*)(void*,int,int)>(base_+(steam_?0x402460:0x3ff0e0));
            auto raw=lookup(static_cast<Byte*>(owner)+0xa0,x,y);
            if(raw>=Names::first) {
                enum_archive::live::TreeReplay replay(owner,raw);
                if(!replay.directory) return place_(owner,x,y,flag,type);
                auto result=TreeAccess::place(context.rows(),replay,place_,owner,x,y,flag,raw);
                static std::atomic_bool reported{};
                if(result && !reported.exchange(true))
                    enum_archive::live::log("FreeAreaType restored extended tree from occupied cell");
                return result;
            }
        }
        return TreeAccess::place(context.rows(),enum_archive::live::currentArchive(),place_,owner,x,y,flag,type);
    }
    struct Release {
        void operator()(CellPlan::Target* p) const noexcept {VirtualFree(p,0,MEM_RELEASE);}
    };
    std::unique_ptr<CellPlan::Target,Release> slot_;
    std::optional<CellPlan> cells_;
    std::array<HookSpec,9> specs_{};
    // The collector builds the stack capture consumed by Neighbor. The
    // recount helper must tail-call the shared Region getter at the same PC.
    template<class Check>
    static bool dependencies(Byte* image,bool steam,Check check) {
        return check(image+(steam?0x8d41f0:0x8d08a0),0xaf) &&
            check(image+(steam?0xd60cc0:0xd5d320),0x1ca) &&
            check(image+(steam?0x5121668:0x511dfd8),24) &&
            check(image+(steam?0x2368600:0x2364c50),0x29) &&
            check(image+(steam?0x52ed950:0x52e6aa8),32) &&
            check(image+(steam?0x2247080:0x22436d0),0x147);
    }
    static bool clear(const HookRegistry& registry,Byte* image,bool steam) {
        if(registry.rejection()) return false;
        return dependencies(image,steam,[&](Byte* address,size_t length){
            auto begin=reinterpret_cast<uintptr_t>(address);
            auto overlaps=[&](HookRange r){return r.begin<begin+length && begin<r.end;};
            for(auto r:registry.reservations()) if(overlaps(r)) return false;
            for(auto& h:registry.hooks()) if(overlaps(*guarded_range(h))) return false;
            return true;
        });
    }
    static bool intact(Byte* image,bool steam) {
        Byte code[0x1ca];
        auto hash=[&](size_t offset,size_t size,const char* expected){
            HookSpec span{"dependency",image+offset,nullptr,nullptr};
            return Guard::verify(span,code,size,expected,Guard::Phase::Original);
        };
        const Byte* slots[4]{};
        return Guard::read(image+(steam?0x52ed950:0x52e6aa8),slots,sizeof slots) &&
            slots[1]==image+(steam?0x22474a0:0x2243af0) && slots[3]==image+(steam?0x2247080:0x22436d0) &&
            hash(steam?0x2247080:0x22436d0,0x147,steam?
                "3595ba542d4086cc392ed5e779c1354da8030f3fd9be17297f755e6a051e9f5c":
                "3db5e15da1efea329c0aa1237ba2aa2e5e9903b3caac17ade06492cb2cb2813c") &&
            TreeAccess::sites(image,steam) && TreeAccess::neighborSites(image,steam) &&
            TreeAccess::countSites(image,steam) &&
            hash(steam?0x8d41f0:0x8d08a0,0xaf,
                "738db776bb30832527bde21547b8757cc4d9a1238923b6d1926a12bdef6bbe64") &&
            hash(steam?0xd60cc0:0xd5d320,0x1ca,steam?
                "012dc1fac10dca8086885e0d8b24f9bd145dfa50c8c77b718a66ca558f6ae9f9":
                "194d876ed2d630cc2ba9f06e3d3d133af768ff5f579725a73de1a1d708013108") &&
            hash(steam?0x2368600:0x2364c50,0x29,steam?
                "87f1f40a90d14725e4721545556833b1a817f19d4d686140524e97f78e405931":
                "3b15a46b1ba070391e314e48028274014d53fca33e8abc02938099666880bc53");
    }
    bool matches(bool steam,Guard::Phase phase) const {
        Byte code[0x1740]{};
        // Count and Neighbor span five and four adjacent unwind records.
        constexpr struct {Entry entry; const char *u,*s;} checks[]{
            {Entry::Seven,nmb::place::Ubisoft.regionProperty.sha256,nmb::place::Steam.regionProperty.sha256},
            {Entry::Seven,"f6189adb6c2d16351bee0c72bc618cdb90eccddbe8486cf6cb1e25ee18f4fcf8","dfd7dc38535a9a712d00990cbc9360cb9c8b7da1a953b8e56919d672cb770f89"},
            {Entry::Five,"6c71e7e283de5046fd80f7aed05ebf70e2c7221d45a43c3bb5820cb7eded3de9","eb70b1475a8f6a6ac6174e1b6f86b4bd73f972071101020f424fec99e41bd23d"},
            {Entry::Five,"072698e7498f9b27aa8fc202635f117b41fde550a9e54fee7c3a0eff69679491","e0711f07b4ce3e2e6a054fa0e461fb1436cbf99a9ea70b8842246b7636e921a6"},
            {Entry::Five,"d25b8d9d2d2cfb084e86781a5f7d8fa149c0d45c35fe8b3c51bf62f6891ba492","2602436365ca426adcce3f6182596042217074d3a565825bf10139ada68ab7e9"},
            {Entry::Seven,"856231648abf9575e51a4c2ea1918a821efd813e4ca87b782d0ff2cc798ad198","cda8f7117c8c775e53ef6bf717bff63503c3b65014123533f63e563657af300a"},
            {Entry::Seven,"9284146356e98ffeed54168b902ca0a9097a608f4bbe79561ac81d320be50f7b","9bc2ecf6605cb3ad6f4ad8d9da6ba1b84bc90c05012ab26340cd2eeb95efb876"},
            {Entry::Five,"1e01f3976aa246fe30b7285a6d4bd013731d49442562b06711e7900eaca394d4","dd817bd9a8f339bf5296688b95734b58dcc092db55d5e7175991ec4c757e4ac7"},
            {Entry::Seven,"baf5227292332c06f5cdb06ca8897e7f83b719d5db4982dca065ed18bb7811f0","2c2e93c83c0647f9ce3d7fcff691267695d2225dba80a988732a0b97057a6bb4"}
        };
        static_assert(std::size(checks)==std::tuple_size_v<decltype(specs_)>);
        for(size_t i=0;i<specs_.size();++i) {
            auto& spec=specs_[i];
            auto& check=checks[i];
            if(phase!=Guard::Phase::Original && !*spec.original) return false;
            if(!Guard::verify(spec,code,spec.guarded_after,steam?check.s:check.u,phase,check.entry)) return false;
        }
        return true;
    }
public:
    static bool loading() noexcept {
        return region::RewardPass::Load::regions(enum_sources::scheduler::propertyOwner())!=nullptr;
    }
    bool owns(const void* target) const {
        for(auto& spec:specs_) if(spec.target==target) return true;
        return false;
    }
    bool stage(HookRegistry& registry,HookRegistry& pending,HookRegistry& claims,
               Byte* image,bool steam,CellPlan::Source provider) {
        if(!provider || !Productivity::sites(image,steam) || !clear(pending,image,steam) || !clear(claims,image,steam) || !intact(image,steam)) return false;
        // A failed second check must not clear an accepted place provider.
        const auto previous=nmb::place::services;
        if(!nmb::place::prepare(nullptr,steam,image)) {
            nmb::place::services=previous;
            return false;
        }
        HookRegistry counter;
        if(!CellPlan::requireCount(counter,image,steam,count,count_)) return false;
        const auto& region=(steam?nmb::place::Steam:nmb::place::Ubisoft).regionProperty;
        specs_={{
#if defined(NMB_ENUM_REGION_TRIAL) && defined(NMB_FIXED_REGION_TRIAL)
            // RewardHooks::regionView already routes the tree return PCs.
            {"enum.reward.region",image+region.rva,reinterpret_cast<void*>(enum_sources::draw::Region),
                reinterpret_cast<void**>(&enum_sources::draw::regionGetter),5,region.size},
#else
            {"FreeAreaType.Region",image+region.rva,reinterpret_cast<void*>(regionProperty),reinterpret_cast<void**>(&region_),5,region.size},
#endif
            {"FreeAreaType.Property",image+(steam?0x202a690:0x2026ce0),reinterpret_cast<void*>(property),reinterpret_cast<void**>(&getter_),5,0xfd},
            counter.hooks().front(),
            {"FreeAreaType.Neighbor",image+(steam?0xd76890:0xd72ef0),reinterpret_cast<void*>(neighbor),reinterpret_cast<void**>(&neighbor_),5,0x130},
            {"FreeAreaType.Select",image+(steam?0xb40920:0xb3cf80),reinterpret_cast<void*>(select),reinterpret_cast<void**>(&select_),5,0xd2},
            {"FreeAreaType.Apply",image+(steam?0x298f60:0x295c70),reinterpret_cast<void*>(apply),reinterpret_cast<void**>(&apply_),5,0x818},
            {"FreeAreaType.Place",image+(steam?0x8d4e50:0x8d1500),reinterpret_cast<void*>(place),reinterpret_cast<void**>(&place_),5,0x57e},
            {"FreeAreaType.Reader",image+(steam?0x22474a0:0x2243af0),reinterpret_cast<void*>(read),reinterpret_cast<void**>(&reader_),5,0x347},
            {}
        }};
#if defined(NMB_ENUM_REGION_TRIAL) && defined(NMB_FIXED_REGION_TRIAL)
        if (!enum_sources::draw::routes || !sharedEntry(pending,claims,specs_.front())) return false;
#endif
        for(size_t i=0;i+1<specs_.size();++i)
            if(!pending.require(specs_[i]) || !claims.require(specs_[i])) return false;
        slot_.reset(static_cast<CellPlan::Target*>(enum_storage::allocate(image,sizeof(CellPlan::Target))));
        if(!slot_) return false;
        *slot_=CellPlan::readCell;
        DWORD old{};
        if(!VirtualProtect(slot_.get(),sizeof *slot_,PAGE_READONLY,&old)) return false;
        cells_.emplace(image,steam,slot_.get(),provider);
        if(!cells_->stage(registry,pending,claims)) return false;
        specs_.back()=pending.hooks().back();
        if(!Guard::available(pending,specs_,nullptr,false) || !Guard::available(claims,specs_,nullptr,false) ||
           !matches(steam,Guard::Phase::Original)) return false;
        dependencies(image,steam,[&](Byte* address,size_t length){claims.reserve(address,0,length);return true;});
        if(claims.rejection()) return false;
        base_=image;
        steam_=steam;
        source_=provider;
        return true;
    }
    bool verify(const HookRegistry& registry,bool enabled) const {
        if(!Guard::available(registry,specs_,nullptr,false) ||
           !clear(registry,base_,steam_) || !intact(base_,steam_)) return false;
        for(auto& spec:specs_) {
            bool found=false;
            for(auto& h:registry.hooks())
                if(h.target==spec.target && h.original==spec.original && h.detour==spec.detour &&
                   h.guarded_before==spec.guarded_before && h.guarded_after==spec.guarded_after) found=true;
            if(!found) return false;
        }
        return matches(steam_,enabled?Guard::Phase::Enabled:Guard::Phase::Created);
    }
    MH_STATUS install(const HookRegistry& registry) {
        if(!cells_ || !slot_) return MH_ERROR_UNSUPPORTED_FUNCTION;
        // A failed protection restore may still leave a reachable call.
        // Retain this single read-only target for the process lifetime.
        slot_.release();
        return cells_->install(registry);
    }
};
}
