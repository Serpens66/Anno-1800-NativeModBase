#pragma once
#include "region_bounds.h"
#include "region_building_cache.h"

namespace nmb::region::bounds {
// Only the ten audited inline searches read this cell. Each fetches its
// base before resolving a Region, so keep the header storage resident
// even while empty. This is not a replacement for the global manager.
// The owner must serialize publication and withdrawal with all readers.
class SearchWindow {
    alignas(8) Byte headers_[32*24]{};
    const void* const pointer_=headers_;
public:
    SearchWindow()=default;
    SearchWindow(const SearchWindow&)=delete;
    const void* cell() const noexcept {return &pointer_;}
    void clear() noexcept {memset(headers_,0,sizeof headers_);}
    bool publish(const buildings::Snapshot& snapshot,buildings::Source source) noexcept {
        const auto* src=snapshot.headers(source);
        if (!src) {clear();return false;}
        memcpy(headers_,src,sizeof headers_);
        return true;
    }
};

class ReaderPlan {
    struct Range {unsigned start,end; uint64_t stamp;};
    struct Pair {unsigned load,operand;};
    using Ranges=std::array<Range,6>;
    using Pairs=std::array<Pair,10>;
    inline static constexpr Ranges u{{
        {0x7c0ec0,0x7c0fc9,0xee1e4c81624ae7bcULL},
        {0xa94d80,0xa956d6,0xc9b38f70fd1f082aULL},
        {0xb35990,0xb3633c,0xb7ec0073841bb24fULL},
        {0xb40e50,0xb4120f,0x084abe004a3978a8ULL},
        {0xb44310,0xb45498,0xcae78c1bceb980f6ULL},
        {0xc642c0,0xc646bb,0x58d39cbfd37b1a62ULL},
    }};
    inline static constexpr Ranges s{{
        {0x7c4830,0x7c4939,0x15b960f0c0ded382ULL},
        {0xa98720,0xa99076,0xd2f6820bd8752aebULL},
        {0xb39330,0xb39cdc,0x8e06b612cdd7a1d1ULL},
        {0xb447f0,0xb44baf,0x9bdcac69d9fda670ULL},
        {0xb47cb0,0xb48e38,0xd3b008befc31d2deULL},
        {0xc67c60,0xc6805b,0xc48dafca54252d4dULL},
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
    void write(Byte maximum) noexcept {
        for (auto p:sites_) {
            const auto offset=static_cast<int32_t>(displacement(p,maximum));
            memcpy(base_+p.load+3,&offset,4);
            base_[p.operand]=maximum;
        }
    }
    template<class Owner,class Site,size_t N>
    friend BOOL applyPages(Owner&,Byte*,const std::array<Site,N>&) noexcept;
    static BOOL WINAPI apply(void* context) noexcept {
        auto& self=*static_cast<ReaderPlan*>(context);
        return applyPages(self,self.base_,self.sites_);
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
    ReaderPlan(Byte* image,bool steam,const SearchWindow& window)
        :base_(image),steam_(steam),window_(window) {
        if (steam_) for (auto& p:sites_) {
            const unsigned delta=p.load==0x7c0ef4?0x3970:0x39a0;
            p.load+=delta;
            p.operand+=delta;
        }
    }
    ReaderPlan(const ReaderPlan&)=delete;
    bool matches(Byte maximum) const noexcept {
        Byte code[0x1200];
        size_t count=0;
        for (auto r:ranges()) {
            const auto n=r.end-r.start;
            if (n>sizeof code || !unique_types::read(base_+r.start,code,n)) return false;
            for (auto p:sites_) {
                if (p.load<r.start || p.load>=r.end) continue;
                if (p.operand>=r.end || p.operand<p.load+7 ||
                    (reinterpret_cast<uintptr_t>(base_+p.load)>>12)!=
                    (reinterpret_cast<uintptr_t>(base_+p.operand)>>12)) return false;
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
