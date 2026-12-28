#pragma once
#include "region_bounds.h"
#include "region_building_cache.h"
#include <optional>

namespace nmb::region::bounds {
// Only the ten audited inline searches read this cell. Each fetches its
// base before resolving a Region, so keep the header storage resident
// even while empty. This is not a replacement for the global manager.
// Requires serialized native writers and inline searches. The two
// standalone queries additionally synchronize their extra-row reads.
class SearchWindow {
    alignas(8) Byte headers_[32*24]{};
    const void* const pointer_=headers_;
    std::unique_ptr<const buildings::Snapshot> owner_;
    uint64_t revision_{};
    SRWLOCK lock_=SRWLOCK_INIT;
    buildings::Source source_{};
    // Never call game code, release allocations or hold this lock across
    // callbacks. A reset drains existing standalone searches first.
    std::unique_ptr<const buildings::Snapshot> retire(size_t offset) noexcept {
        std::unique_ptr<const buildings::Snapshot> old;
        AcquireSRWLockExclusive(&lock_);
        ++revision_;
        memset(headers_+offset,0,sizeof headers_-offset);
        source_={};
        old=std::move(owner_);
        ReleaseSRWLockExclusive(&lock_);
        return old;
    }
    template<class Find>
    uint32_t search(const Byte* image,const buildings::Layout& profile,
                    const void* cache,bool fromGlobal,Find find) noexcept {
        const auto error=GetLastError();
        uint32_t result{};
        AcquireSRWLockShared(&lock_);
        if (owner_ && (fromGlobal || source_.cache==cache)) {
            const void *manager{},*registry{};
            memcpy(&manager,image+profile.cache,sizeof manager);
            memcpy(&registry,image+profile.registry,sizeof registry);
            if (source_.cache==manager && source_.registry==registry)
                result=find(owner_.get(),source_);
        }
        ReleaseSRWLockShared(&lock_);
        SetLastError(error);
        return result;
    }
public:
    SearchWindow()=default;
    SearchWindow(const SearchWindow&)=delete;
    const void* cell() const noexcept {return &pointer_;}
    // A single XML pass can build the index more than once. Read the
    // revision under the same lock that retires the borrowed filters.
    uint64_t generation() noexcept {
        AcquireSRWLockShared(&lock_);
        auto value=owner_?source_.generation:0;
        ReleaseSRWLockShared(&lock_);
        return value;
    }
    uint32_t indexed(const Byte* image,const buildings::Layout& profile) noexcept {
        return search(image,profile,nullptr,true,[](auto*,auto source){return source.eligible;});
    }
    void withdrawExtras() noexcept {retire(8*24);}
    // Before the native builder frees the old arrays or the manager exits.
    // A caller synchronizing multiple reset notifications must also
    // release its own lock before destroying the detached allocation.
    std::unique_ptr<const buildings::Snapshot> detach() noexcept {return retire(0);}
    void clear() noexcept {detach();}
    uint32_t query(const Byte* image,const buildings::Layout& profile,buildings::Query original,
                   const void* cache,uint16_t ordinal,uint64_t token,uint8_t a,uint8_t b,uint8_t c,uint8_t d) {
        if (ordinal<8 || ordinal>=32) return original(cache,ordinal,token,a,b,c,d);
        return search(image,profile,cache,false,[&](auto* rows,auto source) noexcept {
            return buildings::Snapshot::query(rows,source,nullptr,ordinal,token,a,b,c,d);
        });
    }
    // The original loop consumes a single first match synchronously.
    // No pointer back to the snapshot or the registry leaves this call.
    void project(buildings::Snapshot::Match& match,const Byte* image,const buildings::Layout& profile,
                 const void* cache,uint16_t ordinal,uint64_t token,bool pair,bool path) noexcept {
        if (ordinal<8 || ordinal>=32) return;
        match.lists[ordinal]={};
        search(image,profile,cache,false,[&](auto* rows,auto source) noexcept {
            return buildings::Snapshot::query(rows,source,nullptr,ordinal,token,1,pair,0,0,&match,path);
        });
    }
    uint32_t select(const Byte* image,const buildings::Layout& profile,buildings::Select original,
                    uint16_t ordinal,const void* criteria,uint8_t mask) {
        if (ordinal<8 || ordinal>=32) return original(ordinal,criteria,mask);
        return search(image,profile,nullptr,true,[&](auto* rows,auto source) noexcept {
            return buildings::Snapshot::select(rows,source,nullptr,ordinal,criteria,mask);
        });
    }
    // After the original builder returns. Keep ordinary searches working
    // even when a registration or the extra projection fails.
    bool refresh(const Byte* image,const buildings::Layout& profile,buildings::Source source,
                 bool fixed=false) noexcept {
        clear();
        if (!buildings::Snapshot::vanilla(headers_,image,profile,source)) return false;
        const auto revision=revision_;
        if (fixed && source.eligible) {
            source.eligible&=buildings::indexedMask(image,profile.cache==buildings::steam.cache,source.cache,[&]{
                if (revision!=revision_) return false;
                const void *cache{},*registry{};
                memcpy(&cache,image+profile.cache,sizeof cache);
                memcpy(&registry,image+profile.registry,sizeof registry);
                return cache==source.cache && registry==source.registry;
            });
            if (revision!=revision_) return false;
        }
        std::unique_ptr<const buildings::Snapshot> next;
        if (!buildings::Snapshot::rebuild(next,image,profile,source,&revision_) || revision!=revision_) return false;
        AcquireSRWLockExclusive(&lock_);
        source_=source;
        owner_=std::move(next);
        memcpy(headers_,owner_->headers(source),sizeof headers_);
        ReleaseSRWLockExclusive(&lock_);
        return true;
    }
};

// The optional private-image experiment keeps the manager load intact.
// Each call replaces only a complete pair of list loads, on the same
// protected page as the bound. The targets live in a sealed data page.
struct ListCalls {
#ifdef NMB_ENUM_REGION_TRIAL
    using Targets=std::array<void(*)(),14>;
    using MapCode=std::array<Byte,34>;
    struct MapSite {unsigned start,length; MapCode stock;};
    inline static constexpr MapSite maps[]{
        {0x117fc56,21,{0x48,0x8d,0x14,0xfe,0x4c,0x8d,0x0c,0x52,0x4c,0x03,0xcb,0x46,0x8b,0x44,0xc8,0x2c,0x42,0x8b,0x54,0xc8,0x28}},
        {0x1180056,34,{0x48,0x8d,0x14,0xca,0x48,0x8d,0x0c,0x52,0x48,0x8d,0x3c,0xc8,0x49,0x8b,0x07,0x49,0x8b,0xcf,0xff,0x50,0x18,0x48,0x0f,0xbf,0xc8,0x44,0x8b,0x44,0xcf,0x34,0x8b,0x54,0xcf,0x30}},
        {0x1180ef2,8,{0x42,0x8b,0x84,0xb8,0x68,0x02,0x00,0x00}},
    };
    static constexpr unsigned mapSite(size_t i,bool steamProfile) {
        return maps[i].start+(steamProfile?0x39a0:0);
    }
    bool encodeMap(size_t i,const Byte* at,MapCode& out) const noexcept {
        const auto delta=reinterpret_cast<intptr_t>(&(*cells)[11+i])-reinterpret_cast<intptr_t>(at+6);
        if (delta<INT32_MIN || delta>INT32_MAX) return false;
        out.fill(0x90);
        out[0]=0xff;
        out[1]=0x15;
        const auto rel=static_cast<int32_t>(delta);
        memcpy(out.data()+2,&rel,4);
        return true;
    }
    // Keep the original return PC and pass RCX unchanged. The Session
    // GUID distinguishes a real ordinal eight from the missing-link value.
    using AiCode=std::array<Byte,20>;
    static constexpr unsigned aiSite(bool steamProfile) {return steamProfile?0x147f2cc:0x147b90c;}
    static constexpr AiCode originalAi(bool steamProfile) {
        return {0x48,0x0f,0xbf,0x91,0xc0,0,0,0,0x48,0x8d,0x8b,0x6c,1,0,0,
                0xe8,static_cast<Byte>(steamProfile?0x70:0xe0),0xdf,0x55,0xff};
    }
    bool encodeAi(const Byte* at,AiCode& out) const noexcept {
        const auto delta=reinterpret_cast<intptr_t>(&(*cells)[10])-reinterpret_cast<intptr_t>(at+20);
        if (delta<INT32_MIN || delta>INT32_MAX) return false;
        // LEA RDX,[RBX+16C], padding, CALL [RIP+disp32].
        out={0x48,0x8d,0x93,0x6c,1,0,0,0x90,0x90,0x90,0x90,0x90,0x90,0x90,0xff,0x15};
        const auto rel=static_cast<int32_t>(delta);
        memcpy(out.data()+16,&rel,4);
        return true;
    }
#else
    using Targets=std::array<void(*)(),10>;
#endif
    const Targets* cells;
    Targets expected;
    bool valid() const noexcept {
        MEMORY_BASIC_INFORMATION memory{};
        Targets observed{};
        if (!cells || !VirtualQuery(cells,&memory,sizeof memory) || memory.Protect!=PAGE_READONLY ||
            reinterpret_cast<uintptr_t>(cells)!=reinterpret_cast<uintptr_t>(memory.BaseAddress) ||
            memory.RegionSize<sizeof observed || !unique_types::read(cells,&observed,sizeof observed) ||
            expected!=observed) return false;
        for (auto target:observed) {
            if (!target || !VirtualQuery(reinterpret_cast<const void*>(target),&memory,sizeof memory) ||
                memory.State!=MEM_COMMIT || memory.Type!=MEM_IMAGE ||
                memory.Protect!=PAGE_EXECUTE_READ) return false;
        }
        return true;
    }
    static constexpr unsigned offset(size_t i,bool steamProfile) {
        constexpr unsigned at[]{0x7c0f4d,0xa952f0,0xb35e93,0xb4118a,0xb450f6,
                                0xc6436e,0xc6441e,0xc644d0,0xc6457f,0xc64624};
        return at[i]+(steamProfile?(i?0x39a0:0x3970):0);
    }
    using Code=std::array<Byte,9>;
    static constexpr Code loads(size_t i) {
        if (i==1) return {0x48,0x8b,4,0xcb,0x4c,0x8b,0x44,0xcb,8};
        const Byte mod=i==2 || i==4 || i==9?0xcf:0xcb;
        return {0x48,0x8b,0x14,mod,0x4c,0x8b,0x4c,mod,8};
    }
    bool encode(size_t i,const Byte* at,Code& result) const noexcept {
        const auto distance=reinterpret_cast<intptr_t>(&(*cells)[i])-reinterpret_cast<intptr_t>(at+6);
        if (distance<INT32_MIN || distance>INT32_MAX) return false;
        result={0xff,0x15,0,0,0,0,0x90,0x90,0x90};
        const auto rel=static_cast<int32_t>(distance);
        memcpy(result.data()+2,&rel,sizeof rel);
        return true;
    }
};

class ReaderPlan {
    friend class nmb::region::walks::Group;
    struct Range {unsigned start,end; uint64_t stamp;};
    struct Pair {unsigned load,operand;};
#ifdef NMB_ENUM_REGION_TRIAL
    using Ranges=std::array<Range,9>;
#else
    using Ranges=std::array<Range,6>;
#endif
    using Pairs=std::array<Pair,10>;
    inline static constexpr Ranges u{{
        {0x7c0ec0,0x7c0fc9,0xee1e4c81624ae7bcULL},
        {0xa94d80,0xa956d6,0xc9b38f70fd1f082aULL},
        {0xb35990,0xb3633c,0xb7ec0073841bb24fULL},
        {0xb40e50,0xb4120f,0x084abe004a3978a8ULL},
        {0xb44310,0xb45498,0xcae78c1bceb980f6ULL},
        {0xc642c0,0xc646bb,0x58d39cbfd37b1a62ULL},
#ifdef NMB_ENUM_REGION_TRIAL
        {0x117f560,0x1180d57,0x048833320d684de5ULL},
        {0x1180d60,0x11811cb,0xe3dde293f92947e4ULL},
        {0x147b750,0x147b9b4,0xdc0f528ef0ee8c71ULL},
#endif
    }};
    inline static constexpr Ranges s{{
        {0x7c4830,0x7c4939,0x15b960f0c0ded382ULL},
        {0xa98720,0xa99076,0xd2f6820bd8752aebULL},
        {0xb39330,0xb39cdc,0x8e06b612cdd7a1d1ULL},
        {0xb447f0,0xb44baf,0x9bdcac69d9fda670ULL},
        {0xb47cb0,0xb48e38,0xd3b008befc31d2deULL},
        {0xc67c60,0xc6805b,0xc48dafca54252d4dULL},
#ifdef NMB_ENUM_REGION_TRIAL
        {0x1182f00,0x11846f7,0x7eca35857e75084cULL},
        {0x1184700,0x1184b6b,0x0a697878031128d2ULL},
        {0x147f110,0x147f374,0xf62189e3e90c1fe3ULL},
#endif
    }};
    Pairs sites_{{
        {0x7c0ef4,0x7c0f2e},{0xa9528e,0xa952d7},{0xb35e25,0xb35e72},
        {0xb41125,0xb41168},{0xb4508f,0xb450db},{0xc642ee,0xc64352},
        {0xc643ba,0xc64402},{0xc6446b,0xc644b5},{0xc6451a,0xc64564},{0xc645ca,0xc6460e}
    }};
    static constexpr Byte original=7,width=31;
    Byte* const base_;
    const bool steam_;
    const SearchWindow& window_;
    const std::optional<ListCalls> calls_;
    const HookRegistry* owner_{};
    bool restored_=true,written_=false;
    const Ranges& ranges() const {return steam_?s:u;}
    bool early() const noexcept {
        return unique_types::early(base_,unique_types::layout(steam_));
    }
    intptr_t displacement(Pair p,Byte maximum) const noexcept {
        const auto* target=maximum==original ?
            base_+(steam_?buildings::steam:buildings::ubisoft).cache : window_.cell();
        return reinterpret_cast<intptr_t>(target)-reinterpret_cast<intptr_t>(base_+p.load+7);
    }
    auto pages() const noexcept {
        std::array<Pair,std::tuple_size_v<ListCalls::Targets>> result{};
        std::copy(sites_.begin(),sites_.end(),result.begin());
#ifdef NMB_ENUM_REGION_TRIAL
        result[10].operand=ListCalls::aiSite(steam_);
        for (size_t i=0;i<std::size(ListCalls::maps);++i) result[11+i].operand=ListCalls::mapSite(i,steam_);
#endif
        return result;
    }
    void write(Byte maximum) noexcept {
#ifdef NMB_ENUM_REGION_TRIAL
        if (calls_) {
            for (size_t i=0;i<std::size(ListCalls::maps);++i) {
                auto* target=base_+ListCalls::mapSite(i,steam_);
                auto bytes=ListCalls::maps[i].stock;
                if (maximum!=original && !calls_->encodeMap(i,target,bytes)) return;
                memcpy(target,bytes.data(),ListCalls::maps[i].length);
            }
            auto* at=base_+ListCalls::aiSite(steam_);
            auto code=ListCalls::originalAi(steam_);
            if (maximum!=original && !calls_->encodeAi(at,code)) return;
            memcpy(at,code.data(),code.size());
        }
#endif
        for (size_t i=0;i<sites_.size();++i) {
            const auto p=sites_[i];
            if (calls_) {
                auto* at=base_+ListCalls::offset(i,steam_);
                auto code=ListCalls::loads(i);
                // Install the guarded reader first. On rollback lower
                // the bound before restoring the original short list.
                if (maximum==original) base_[p.operand]=original;
                else if (!calls_->encode(i,at,code)) return;
                memcpy(at,code.data(),code.size());
            } else {
                const auto offset=static_cast<int32_t>(displacement(p,maximum));
                memcpy(base_+p.load+3,&offset,4);
            }
            base_[p.operand]=maximum;
        }
    }
    template<class Owner,class Site,size_t N>
    friend BOOL applyPages(Owner&,Byte*,const std::array<Site,N>&) noexcept;
    static BOOL WINAPI apply(void* context) noexcept {
        auto& self=*static_cast<ReaderPlan*>(context);
        return applyPages(self,self.base_,self.pages());
    }
    bool available(const HookRegistry& registry,bool reserved) const {
        if (registry.rejection()) return false;
        for (auto range:ranges()) {
            const auto first=reinterpret_cast<uintptr_t>(base_+range.start);
            const auto last=reinterpret_cast<uintptr_t>(base_+range.end);
            auto overlaps=[&](auto r){return r.begin<last && first<r.end;};
            bool found=false;
            for (auto r:registry.reservations()) if (overlaps(r)) {
                if (!reserved || found || r.begin!=first || r.end!=last) return false;
                found=true;
            }
            if (reserved!=found) return false;
            for (auto& hook:registry.hooks()) {
                auto r=guarded_range(hook);
                if (!r || overlaps(*r)) return false;
            }
        }
        return true;
    }
public:
    ReaderPlan(Byte* image,bool isSteam,const SearchWindow& window,const ListCalls* table=nullptr)
        :base_(image),steam_(isSteam),window_(window),calls_(table?std::optional<ListCalls>(*table):std::nullopt) {
        if (steam_) for (auto& p:sites_) {
            const unsigned delta=p.load==0x7c0ef4?0x3970:0x39a0;
            p.load+=delta;
            p.operand+=delta;
        }
    }
    ReaderPlan(const ReaderPlan&)=delete;
    bool matches(Byte maximum) const noexcept {
        if (maximum!=original && maximum!=width) return false;
        if (calls_ && !calls_->valid()) return false;
        Byte code[0x1800];
#ifdef NMB_ENUM_REGION_TRIAL
        size_t mapCount=0;
#endif
        size_t count=0;
        for (auto r:ranges()) {
            const auto n=r.end-r.start;
            if (n>sizeof code || !unique_types::read(base_+r.start,code,n)) return false;
#ifdef NMB_ENUM_REGION_TRIAL
            if (calls_) for (size_t i=0;i<std::size(ListCalls::maps);++i) {
                const auto site=ListCalls::mapSite(i,steam_);
                if (site<r.start || site>=r.end) continue;
                const auto& spec=ListCalls::maps[i];
                ListCalls::MapCode edited{};
                if (spec.length<6 || spec.length>edited.size() || site+spec.length>r.end ||
                    (site>>12)!=((site+spec.length-1)>>12) || !calls_->encodeMap(i,base_+site,edited)) return false;
                auto bytes=code+(site-r.start);
                if (memcmp(bytes,(maximum==original?spec.stock:edited).data(),spec.length)) return false;
                memcpy(bytes,spec.stock.data(),spec.length);
                ++mapCount;
            }
            if (calls_ && r.start==ranges().back().start) {
                const auto site=ListCalls::aiSite(steam_);
                auto stock=ListCalls::originalAi(steam_);
                ListCalls::AiCode edited{};
                if (site<r.start || site+stock.size()>r.end || (site>>12)!=((site+19)>>12) ||
                    !calls_->encodeAi(base_+site,edited)) return false;
                auto bytes=code+(site-r.start);
                if (memcmp(bytes,(maximum==original?stock:edited).data(),stock.size())) return false;
                memcpy(bytes,stock.data(),stock.size());
            }
#endif
            for (auto p:sites_) {
                if (p.load<r.start || p.load>=r.end) continue;
                if (p.operand>=r.end || p.operand<p.load+7 ||
                    (reinterpret_cast<uintptr_t>(base_+p.load)>>12)!=
                    (reinterpret_cast<uintptr_t>(base_+p.operand)>>12)) return false;
                if (calls_) {
                    if (count>=sites_.size()) return false;
                    const auto site=ListCalls::offset(count,steam_);
                    ListCalls::Code encoded;
                    if (site<=p.operand || site+9>r.end || code[p.operand-r.start]!=maximum ||
                        ((site+8)>>12)!=(p.operand>>12) || !calls_->encode(count,base_+site,encoded)) return false;
                    const auto loads=ListCalls::loads(count);
                    const auto& wanted=maximum==original?loads:encoded;
                    auto* bytes=code+(site-r.start);
                    if (memcmp(bytes,wanted.data(),wanted.size())) return false;
                    memcpy(bytes,loads.data(),loads.size());
                    code[p.operand-r.start]=original;
                    ++count;
                    continue;
                }
                const auto offset=displacement(p,width);
                if (offset<INT32_MIN || offset>INT32_MAX) return false;
                const auto desired=static_cast<int32_t>(displacement(p,maximum));
                const auto old=static_cast<int32_t>(displacement(p,original));
                if (memcmp(code+(p.load-r.start)+3,&desired,4) || code[p.operand-r.start]!=maximum) return false;
                memcpy(code+(p.load-r.start)+3,&old,4);
                code[p.operand-r.start]=original;
                ++count;
            }
            uint64_t hash=14695981039346656037ULL;
            for (unsigned i=0;i<n;++i) hash=(hash^code[i])*1099511628211ULL;
            if (hash!=r.stamp) return false;
        }
#ifdef NMB_ENUM_REGION_TRIAL
        if (calls_ && mapCount!=std::size(ListCalls::maps)) return false;
#endif
        return count==sites_.size();
    }
    bool ready() const noexcept {return !written_ && restored_ && early() && matches(original);}
    bool reserve(HookRegistry& registry) {
        if (owner_ || !ready() || !available(registry,false)) return false;
        for (auto r:ranges()) registry.reserve(base_+r.start,0,r.end-r.start);
        owner_=&registry;
        return true;
    }
    MH_STATUS install(const HookRegistry& registry) noexcept {
        if (owner_!=&registry || !available(registry,true) || !ready()) return MH_ERROR_UNSUPPORTED_FUNCTION;
        auto status=NmbStartupEdit(apply,this);
        if (!restored_ || (written_ && (status!=MH_OK || !matches(width)))) return MH_UNKNOWN;
        return status;
    }
};
}
