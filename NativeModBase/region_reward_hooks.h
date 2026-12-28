#pragma once
#include "region_reward_catalog.h"
#include "free_area_access.h"
#include "item_allocation_candidate.h"
#include "hook_diagnostics.h"
#include <atomic>
#include <span>
#include <bcrypt.h>

namespace nmb::region {
// The compact row and the checked index form one contract. The resolver
// decides once at entry whether to create a frame for both getter calls.
class RewardHooks final {
    using Byte=unsigned char;
    struct Site {unsigned rva,length;const char* digest;};
    static constexpr Site profiles_[2][3]{
        {{0xf68b90,0x974,"1739ab373297447f3cb31c27fb8cd413786d7db4bfae9338b0595a31be160317"},
         {0x20222e0,0xfd,"7f818133b6ceacfd5e2450d6963cea7368423217f0535b5816038103ef8a7227"},
         {0x20227e0,0xfd,"f97bb37b5c923a0d70e6cae370af511d3cf83b60b501475be66e1367e82d7545"}},
        {{0xf6c530,0x974,"9529e7202a4f16b0eeb7517f7f9f02d07e923ed33b796c5676a507da22012567"},
         {0x2025c90,0xfd,"8112af17882b7268c5bc84e0dfa7768ac9007a058d4c50c48d9c53788ea12922"},
         {0x2026190,0xfd,"54db5d67e4da4e5c156228c5f253a7f8739947045d91c9779366d2bd52c91756"}}
    };
    const Site* sites_;
    std::array<HookSpec,3> specs_;
    // The allocation-only variant leaves Region and pool lookups with their
    // existing owners. Both variants check the same complete resolver.
    std::span<const HookSpec> targets() const noexcept {
        return {specs_.data(),specs_[1].target?specs_.size():size_t{1}};
    }
    std::atomic<bool> ready_{};
    using Candidate=item_allocation::CandidatePlan;
    std::optional<Candidate> candidate_;
    const HookRegistry* pending_{};
    bool registered_{},adjusted_{};
    bool unreserved(const HookRegistry& registry) const noexcept {
        if (registry.rejection()) return false;
        for (const auto& spec:targets()) {
            auto guard=guarded_range(spec);
            if (!guard) return false;
            for (const auto& other:registry.reservations())
                if (guard->begin<other.end && other.begin<guard->end) return false;
        }
        return true;
    }

    static bool read(const void* address,void* out,size_t length) noexcept {
        SIZE_T bytes{};
        return address && ReadProcessMemory(GetCurrentProcess(),address,out,length,&bytes) && bytes==length;
    }
    static bool jump(const Byte* address,const void* destination) noexcept {
        Byte code[14];
        return read(address,code,sizeof code) && !memcmp(code,"\xff\x25\0\0\0\0",6) &&
               !memcmp(code+6,&destination,sizeof destination);
    }
    enum class Phase {Original,Created,Enabled};
    bool check(Phase phase) const noexcept {
        const bool enabled=phase==Phase::Enabled;
        for (size_t i=0;i<targets().size();++i) {
            const auto& spec=specs_[i];
            const auto& site=sites_[i];
            auto target=static_cast<Byte*>(spec.target);
            Byte code[0x974];
            if (!read(target,code,site.length)) return false;
            if (phase!=Phase::Original) {
                HookPatch patch{spec};
                if (!NmbMinHookGetPatch(target,&patch.address,patch.expected.data(),patch.expected.size(),&patch.size) ||
                    patch.address!=target || patch.size!=5 || patch.expected[0]!=0xe9 ||
                    (enabled && memcmp(code,patch.expected.data(),5))) return false;
                int32_t displacement{};
                memcpy(&displacement,patch.expected.data()+1,4);
                const auto relay=reinterpret_cast<intptr_t>(target)+5+displacement;
                const auto trampoline=static_cast<const Byte*>(*spec.original);
                // Both profiles copy seven complete prologue bytes. Only
                // the first five are overwritten by the entry branch.
                Byte saved[7];
                if (!jump(reinterpret_cast<const Byte*>(relay),spec.detour) ||
                    !read(trampoline,saved,sizeof saved) || !jump(trampoline+7,target+7) ||
                    memcmp(saved+5,code+5,2) || (!enabled && memcmp(saved,code,5))) return false;
                if (enabled) memcpy(code,saved,5);
            }
            if (!i && adjusted_ && !candidate_->normalize(code,site.length)) return false;
            Byte digest[32];
            if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,code,site.length,digest,sizeof digest)<0)
                return false;
            constexpr char hex[]="0123456789abcdef";
            for (size_t j=0;j<sizeof digest;++j)
                if (site.digest[2*j]!=hex[digest[j]>>4] || site.digest[2*j+1]!=hex[digest[j]&15]) return false;
        }
        return true;
    }
public:
    using Resolver=RewardCatalog::Scope::Resolver;
    using Getter=const Byte*(*)(void*);
    RewardHooks(Byte* image,bool steam,Resolver resolver,Resolver& nativeResolver,
                Getter pool,Getter& nativePool,Getter region,Getter& nativeRegion,
                const Candidate::Target* adjustment=nullptr)
        :sites_(profiles_[steam]),specs_{{
            {"enum.reward.resolve",image+sites_[0].rva,reinterpret_cast<void*>(resolver),reinterpret_cast<void**>(&nativeResolver),5,sites_[0].length},
            {"enum.reward.pool",image+sites_[1].rva,reinterpret_cast<void*>(pool),reinterpret_cast<void**>(&nativePool),5,sites_[1].length},
            {"enum.reward.region",image+sites_[2].rva,reinterpret_cast<void*>(region),reinterpret_cast<void**>(&nativeRegion),5,sites_[2].length}
        }} {
        if (adjustment) candidate_.emplace(image,steam,adjustment);
    }
    RewardHooks(Byte* image,bool steam,Resolver resolver,Resolver& nativeResolver,
                Candidate::Target& adjustment)
        :sites_(profiles_[steam]),specs_{{
            {"enum.reward.resolve",image+sites_[0].rva,reinterpret_cast<void*>(resolver),reinterpret_cast<void**>(&nativeResolver),5,sites_[0].length},
            {},{}
        }} {
        candidate_.emplace(image,steam,&adjustment);
    }
    bool prepare(HookRegistry& registry) {
        if (registered_ || !check(Phase::Original) || !unreserved(registry) ||
            (candidate_ && !candidate_->ready())) return false;
        for (const auto& spec:targets()) if (!registry.require(spec)) return false;
        registered_=true;
        pending_=&registry;
        return true;
    }
    // The Region group may already own the complete resolver by the
    // time the optional allocation display has passed its own checks.
    bool attachAdjustment(const HookRegistry& registry,Byte* image,bool steam,Candidate::Target& slot) {
        if (!registered_ || ready() || candidate_ || pending_!=&registry ||
            !specs_[1].target || sites_!=profiles_[steam] || specs_[0].target!=image+sites_[0].rva ||
            !unreserved(registry) || !check(Phase::Original)) return false;
        if (candidate_.emplace(image,steam,&slot).ready()) return true;
        candidate_.reset();
        return false;
    }
    bool adjusted(const HookRegistry& registry) const noexcept {
        return adjusted_ && (ready() || pending_==&registry) && unreserved(registry) && check(Phase::Enabled);
    }
    bool unchanged() const noexcept {return registered_ && !adjusted_ && check(Phase::Original);}
    bool prepared() const noexcept {return registered_ && check(Phase::Created);}
    // Install after all requested trampolines exist and before any is enabled.
    // The resolver HookSpec already guards the entire adjustment interval.
    MH_STATUS installAdjustment(const HookRegistry& registry) noexcept {
        if (!candidate_ || adjusted_ || pending_!=&registry || !unreserved(registry) ||
            !prepared() || !candidate_->ready()) return MH_ERROR_UNSUPPORTED_FUNCTION;
        auto status=candidate_->installChecked();
        if (status!=MH_OK) return status;
        adjusted_=true;
        return prepared()?MH_OK:MH_UNKNOWN;
    }
    template<class Activate>
    bool publishWith(const HookRegistry* registry,Activate activate) {
        if (!registered_ || ready()) return false;
        if (candidate_ && (!adjusted_ || !registry || pending_!=registry || !unreserved(*registry))) return false;
        if (registry) {
            if (!unreserved(*registry)) return false;
            for (const auto& spec:targets()) {
                bool found=false;
                for (const auto& h:registry->hooks())
                    if (h.target==spec.target && h.detour==spec.detour && h.original==spec.original &&
                        h.guarded_before==spec.guarded_before && h.guarded_after==spec.guarded_after &&
                        !strcmp(h.id,spec.id)) found=true;
                if (!found) return false;
            }
        }
        if (!check(Phase::Enabled) || !activate()) return false;
        pending_=nullptr;
        ready_.store(true,std::memory_order_release);
        return true;
    }
    bool publish(const HookRegistry* registry=nullptr) noexcept {
        return publishWith(registry,[]{return true;});
    }
    bool ready() const noexcept {return ready_.load(std::memory_order_acquire);}
    bool intact() const noexcept {return ready() && check(Phase::Enabled);}
    // One physical Region getter serves both features. Reward lookup
    // consumes a pending index only at its own direct return address.
    const Byte* regionView(const Byte* property,const void* caller) const noexcept {
        if (!ready()) return property;
        if (caller==resolverReturn(0xd0) && RewardCatalog::Scope::resolving())
            return RewardCatalog::Scope::region(property);
        return free_area::TreeAccess::resolve(property,caller);
    }
    const Byte* resolverReturn(unsigned offset) const noexcept {
        return static_cast<const Byte*>(specs_[0].target)+offset;
    }
};
}
