#pragma once
#include "unique_types.h"
#include <array>

namespace nmb::region::walks { class Group; }

namespace nmb::region::bounds {
using unique_types::Byte;
struct Bound {
    unsigned start,end,operand;
    uint64_t stamp;
    unsigned maximum{};
    std::array<unsigned,3> additional{};
    // Only the three RegionRewardPool walks consume a count stored in
    // a private row projection. No native property has this prefix.
    enum class Count { Immediate, CompareR14, LoadRax, IconText } count{};
    unsigned after{};
    struct Encoding { Byte bytes[5]; unsigned size; };
    Encoding encoding(bool projected) const noexcept {
        // ItemConfig keeps its vector offsets. Only this call reads
        // Text at +310 from a private projection instead of +170.
        if (count==Count::IconText)
            return projected?Encoding{{0x10,0x03,0,0},4}:Encoding{{0x70,0x01,0,0},4};
        if (count==Count::CompareR14)
            return projected?Encoding{{0x41,0x3b,0x1e},3}:Encoding{{0x83,0xfb,8},3};
        return projected?Encoding{{0x8b,0x38,0x90,0x90,0x90},5}:Encoding{{0xbf,8,0,0,0},5};
    }
};
// A projected walk needs a dedicated getter for the entire lifetime of
// the changed count. Replace the argument move and CALL as one unit,
// preserving the original return PC, stack alignment and RCX argument.
struct WalkCall {
    using Target=const Byte*(*)(void*);
    using Code=std::array<Byte,8>;
    const Target* cell{};
    Target expected{};
    bool valid() const noexcept { return validCell(cell,expected); }
    template<class Function>
    static bool validCell(const Function* slot,Function function) noexcept {
        MEMORY_BASIC_INFORMATION memory{};
        Function actual{};
        return slot && function && VirtualQuery(slot,&memory,sizeof memory) &&
            memory.BaseAddress==slot && memory.State==MEM_COMMIT && memory.Protect==PAGE_READONLY &&
            memory.RegionSize>=sizeof actual && unique_types::read(slot,&actual,sizeof actual) && actual==function &&
            VirtualQuery(reinterpret_cast<const void*>(actual),&memory,sizeof memory) &&
            memory.Type==MEM_IMAGE && memory.State==MEM_COMMIT && memory.Protect==PAGE_EXECUTE_READ;
    }
    bool encode(const Byte* base,const Bound& site,bool steam,bool enabled,Code& code) const noexcept {
        const auto next=reinterpret_cast<intptr_t>(base+site.after);
        auto getter=site.count==Bound::Count::IconText?(steam?0x2028590:0x2024be0):(steam?0x2025c90:0x20222e0);
        const auto target=enabled?reinterpret_cast<intptr_t>(cell):reinterpret_cast<intptr_t>(base+getter);
        auto distance=target-next;
        if (distance<INT32_MIN || distance>INT32_MAX) return false;
        // XCHG RAX,RCX uses two bytes. RAX is volatile and replaced by
        // the getter result. The RIP-relative indirect CALL uses six.
        code=enabled?Code{0x48,0x91,0xff,0x15}:Code{0x48,0x8b,0xc8,0xe8};
        const auto relative=static_cast<int32_t>(distance);
        memcpy(code.data()+4,&relative,4);
        return true;
    }
};
using Sites=std::array<Bound,12>;
// Complete .pdata intervals on the two hash-checked images. Exactly
// one count operand per function. Two Building predicates
// also have an earlier unsigned maximum check on the same page.
inline constexpr Sites ubisoft{{
    {0xea48b0,0xea4ffc,0xea4a2c,0xbb506d5671cfc49fULL},
    {0xea5090,0xea5453,0xea51ce,0x25211189b58c4cd9ULL},
    {0xea5d40,0xea64a1,0xea5ec1,0xf0023797fa5d55eeULL},
    {0xea64b0,0xea686b,0xea65ed,0x409327f73b60aa75ULL},
    {0xea6d60,0xea7411,0xea6eac,0xd295e3c983c14c1fULL},
    {0xea78d0,0xea8a28,0xea7a59,0x4b7ee7e946c04ec7ULL},
    {0xea8ab0,0xea8f98,0xea8e5c,0x0b1f3f302837c357ULL},
    {0xead090,0xead7d7,0xead20a,0xfea86e427bf934daULL},
    {0xead7e0,0xeadcbc,0xead92a,0x084f730904fe3e8cULL},
    {0xeddbc0,0xeddc6b,0xeddc33,0x9edad54acde406baULL,0xeddc06},
    {0x1002690,0x1002788,0x1002722,0x3d988238017ca8f0ULL,0x10026e6},
    {0x1187130,0x1187a7b,0x118732f,0xb0702b24cf521086ULL}
}};
inline constexpr Sites steam{{
    {0xea8250,0xea899c,0xea83cc,0x4b7252506e30b08bULL},
    {0xea8a30,0xea8df3,0xea8b6e,0xb8b7bb2a1dd5b526ULL},
    {0xea96e0,0xea9e41,0xea9861,0x2e091422c24fc4beULL},
    {0xea9e50,0xeaa20b,0xea9f8d,0xc9575ff0128ef565ULL},
    {0xeaa700,0xeaadb1,0xeaa84c,0xe288e68cc7f35246ULL},
    {0xeab270,0xeac3c8,0xeab3f9,0x5f4ce404976670c5ULL},
    {0xeac450,0xeac938,0xeac7fc,0xae828d9388861ff5ULL},
    {0xeb0a30,0xeb1177,0xeb0baa,0xd9b510be8eabb02fULL},
    {0xeb1180,0xeb165c,0xeb12ca,0xb14c2e91a8f209e7ULL},
    {0xee1560,0xee160b,0xee15d3,0x897b49365657e4f9ULL,0xee15a6},
    {0x1006030,0x1006128,0x10060c2,0x4996ad3a6349ff64ULL,0x1006086},
    {0x118aad0,0x118b41b,0x118accf,0x0083169885c81c64ULL}
}};

// Four accesses to the same DWORD at Building+70. The other immediate
// eights in this builder have different meanings and remain unchanged.
inline constexpr std::array<Bound,1> filtersU{{
    {0xee0a00,0xee38fb,0xee1af6,0x688ea0057c7a01c2ULL,0,{0xee1bf7,0xee1d02,0xee1d85}}
}};
inline constexpr std::array<Bound,1> filtersS{{
    {0xee43a0,0xee729b,0xee5496,0xc0a6426dae074a43ULL,0,{0xee5597,0xee56a2,0xee5725}}
}};
// Private runs only. Never widen D150D0 on a live eight-column resolver.
inline constexpr std::array<Bound,1> memberU{{
    {0xd150d0,0xd15206,0xd15119,0x272c916513866e3bULL,0,{0xd1516f}}
}};
inline constexpr std::array<Bound,1> memberS{{
    {0xd18a70,0xd18ba6,0xd18ab9,0x066713eaf9f3d38eULL,0,{0xd18b0f}}
}};
template<class Rows>
constexpr auto withFilters(const Rows& sites,const Bound& filters) {
    std::array<Bound,std::tuple_size_v<Rows>+1> result{};
    for (size_t i=0;i<sites.size();++i) result[i]=sites[i];
    result.back()=filters;
    return result;
}
#ifdef NMB_ENUM_REGION_TRIAL
inline constexpr auto sessionUbisoft=withFilters(withFilters(ubisoft,filtersU.front()),memberU.front());
inline constexpr auto sessionSteam=withFilters(withFilters(steam,filtersS.front()),memberS.front());
#else
inline constexpr auto sessionUbisoft=withFilters(ubisoft,filtersU.front());
inline constexpr auto sessionSteam=withFilters(steam,filtersS.front());
#endif

// All operands in one site must share its checked page. The backend
// suspends other threads during this callback. No allocation or logging.
template<class Owner,class Site,size_t N>
BOOL applyPages(Owner& self,Byte* base,const std::array<Site,N>& sites) noexcept {
    if (!self.ready()) return FALSE;
    std::array<DWORD,N> old{};
    size_t protectedCount=0;
    for (auto& site:sites) {
        if (!VirtualProtect(base+site.operand,1,PAGE_EXECUTE_READWRITE,&old[protectedCount])) break;
        ++protectedCount;
    }
    if (protectedCount==sites.size() && self.ready()) {
        self.write(Owner::width);
        self.written_=self.matches(Owner::width) && self.early() &&
            FlushInstructionCache(GetCurrentProcess(),nullptr,0);
        if (!self.written_) {
            self.write(Owner::original);
            if (!FlushInstructionCache(GetCurrentProcess(),nullptr,0) || !self.matches(Owner::original))
                self.restored_=false;
        }
    }
    // Two sites can share a page. Restore their protections in reverse.
    while (protectedCount) {
        const auto i=--protectedCount;
        DWORD ignored{};
        if (!VirtualProtect(base+sites[i].operand,1,old[i],&ignored)) self.restored_=false;
    }
    return self.written_ && self.restored_;
}

template<const auto& UbisoftSites,const auto& SteamSites,Byte OriginalCount=8,Byte MaskWidth=32>
class MaskPlan {
    // Only the audited Region projections support run-time count loads.
    static_assert([] {
        constexpr bool regions=OriginalCount==8 && MaskWidth==32;
        if constexpr (!regions && (OriginalCount!=43 || MaskWidth!=64)) return false;
        for (auto group:{&UbisoftSites,&SteamSites}) {
            for (const auto& site:*group) {
                if (site.count==Bound::Count::Immediate) continue;
                if (site.count==Bound::Count::IconText) {
                    if constexpr (regions) return false;
                    if ((site.start!=0x2405ec0 && site.start!=0x2409870) || site.after!=site.start+0x39 ||
                        site.operand!=site.start+0x9e ||
                        site.additional!=std::array<unsigned,3>{site.start+0x67}) return false;
                } else if constexpr (!regions) return false;
            }
        }
        return true;
    }());
    Byte* const base_;
    const bool steam_;
    const WalkCall walk_;
    const auto& sites() const noexcept { return steam_?SteamSites:UbisoftSites; }
    bool early() const noexcept {
        // A reload temporarily clears the registry while its cache owner
        // is still live. Count loads may only change before that owner
        // is published, during the host's serialized startup. The
        // ItemAllocation scan also depends on a projected property even
        // though its loop limit is encoded as an immediate.
        constexpr bool beforeCache=[] {
            for (const auto& site:UbisoftSites) if (site.count!=Bound::Count::Immediate) return true;
            for (const auto& site:SteamSites) if (site.count!=Bound::Count::Immediate) return true;
            return OriginalCount==43;
        }();
        if constexpr (beforeCache) {
            uintptr_t owner{};
            if (!unique_types::read(base_+(steam_?0x62da320:0x62d5050),&owner,sizeof owner) || owner)
                return false;
        }
        return unique_types::early(base_,unique_types::layout(steam_));
    }
    const HookRegistry* owner_{};
    bool restored_=true;
    void write(Byte count) const noexcept {
        for (auto& site:sites()) {
            if (site.count!=Bound::Count::Immediate) {
                const auto op=site.encoding(count!=original);
                WalkCall::Code call{};
                if (!walk_.encode(base_,site,steam_,count!=original,call)) return;
                // Publish the getter first, restore the immediate first.
                if (count==original) {
                    if (site.count==Bound::Count::IconText) base_[site.additional[0]]=original;
                    memcpy(base_+site.operand,op.bytes,op.size);
                }
                memcpy(base_+site.after-call.size(),call.data(),call.size());
                if (count!=original) {
                    memcpy(base_+site.operand,op.bytes,op.size);
                    if (site.count==Bound::Count::IconText) base_[site.additional[0]]=width;
                }
                continue;
            }
            base_[site.operand]=count;
            for (auto operand:site.additional)
                if (operand) base_[operand]=count;
            if (site.maximum) base_[site.maximum]=static_cast<Byte>(count-1);
        }
    }
    bool written_{};
    template<class Owner,class Site,size_t N>
    friend BOOL applyPages(Owner&,Byte*,const std::array<Site,N>&) noexcept;
    static BOOL WINAPI apply(void* context) noexcept {
        auto& self=*static_cast<MaskPlan*>(context);
        return applyPages(self,self.base_,self.sites());
    }
public:
    // For projected counts width denotes the enabled encoding. The
    // projection supplies the actual count on every invocation.
    static constexpr Byte original=OriginalCount,width=MaskWidth;
    MaskPlan(Byte* base,bool isSteam,WalkCall walk={}):base_(base),steam_(isSteam),walk_(walk){}
    MaskPlan(const MaskPlan&)=delete;

    bool matches(Byte expected) const noexcept {
        return matchesEntries(expected,[](const Bound&,Byte*){return true;});
    }
private:
    // The three reward walks own both the entry detours and their paired
    // count loads. Only their owner can reconstruct the hooked prologues.
    friend class nmb::region::walks::Group;
    template<class Check>
    bool matchesEntries(Byte expected,Check check) const noexcept {
        // Reserve only the largest verified interval in this plan.
        static constexpr auto capacity=[] {
            unsigned bytes=0;
            for (const auto* group:{&UbisoftSites,&SteamSites})
                for (auto& site:*group)
                    if (site.end-site.start>bytes) bytes=site.end-site.start;
            return bytes;
        }();
        static_assert(capacity>0 && capacity<=0x3000);
        Byte code[capacity];
        for (auto& site:sites()) {
            const auto n=site.end-site.start,offset=site.operand-site.start;
            if (n>sizeof code || offset>=n || !unique_types::read(base_+site.start,code,n) ||
                !check(site,code)) return false;
            if (site.count!=Bound::Count::Immediate) {
                auto before=site.encoding(false),op=site.encoding(expected==width);
                if ((expected!=original && expected!=width) || site.maximum ||
                    (site.count!=Bound::Count::IconText && site.additional!=std::array<unsigned,3>{}) ||
                    op.size>n-offset || (reinterpret_cast<uintptr_t>(base_+site.operand)&4095)+op.size>4096 ||
                    memcmp(code+offset,op.bytes,op.size)) return false;
                WalkCall::Code native{},call{};
                if (site.after<site.start+call.size() || site.after>site.operand ||
                    ((reinterpret_cast<uintptr_t>(base_+site.after-call.size()) ^
                      reinterpret_cast<uintptr_t>(base_+site.operand))>>12) ||
                    !walk_.encode(base_,site,steam_,false,native) ||
                    !walk_.encode(base_,site,steam_,expected==width,call) ||
                    (expected==width && !walk_.valid())) return false;
                auto at=code+(site.after-site.start-call.size());
                if (memcmp(at,call.data(),call.size())) return false;
                memcpy(at,native.data(),native.size());
                memcpy(code+offset,before.bytes,before.size);
            } else if (code[offset]!=expected) return false;
            for (auto operand:site.additional) if (operand) {
                const auto offset2=operand-site.start;
                if (offset2>=n || code[offset2]!=expected ||
                    (reinterpret_cast<uintptr_t>(base_+operand)>>12)!=
                    (reinterpret_cast<uintptr_t>(base_+site.operand)>>12)) return false;
                code[offset2]=original;
            }
            if (site.maximum) {
                const auto maxOffset=site.maximum-site.start;
                if (maxOffset>=n || code[maxOffset]!=expected-1 ||
                    (reinterpret_cast<uintptr_t>(base_+site.maximum)>>12)!=
                    (reinterpret_cast<uintptr_t>(base_+site.operand)>>12)) return false;
                code[maxOffset]=original-1;
            }
            if (site.count==Bound::Count::Immediate) code[offset]=original;
            uint64_t hash=14695981039346656037ULL;
            for (unsigned i=0;i<n;++i) hash=(hash^code[i])*1099511628211ULL;
            if (hash!=site.stamp) return false;
        }
        return true;
    }
public:
    bool ready() const noexcept {
        if (written_ || !restored_ || !early() || !matches(original)) return false;
        for (auto& site:sites()) if (site.count!=Bound::Count::Immediate) {
            WalkCall::Code call{};
            if (!walk_.valid() || !walk_.encode(base_,site,steam_,true,call)) return false;
        }
        return true;
    }
    bool available(const HookRegistry& registry,bool reserved) const {
        if (registry.rejection()) return false;
        for (auto& site:sites()) {
            const auto first=reinterpret_cast<uintptr_t>(base_+site.start);
            const auto last=reinterpret_cast<uintptr_t>(base_+site.end);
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
    bool reserve(HookRegistry& registry) {
        if (owner_ || !ready() || !available(registry,false)) return false;
        for (auto& site:sites()) registry.reserve(base_+site.start,0,site.end-site.start);
        owner_=&registry;
        return true;
    }
    // Called only during serialized startup. MH_UNKNOWN requires restart.
    MH_STATUS install(const HookRegistry& registry) noexcept {
        if (owner_!=&registry || !available(registry,true) || !ready()) return MH_ERROR_UNSUPPORTED_FUNCTION;
        return installChecked();
    }
private:
    MH_STATUS installChecked() noexcept {
        auto status=NmbStartupEdit(apply,this);
        if (!restored_ || (written_ && (status!=MH_OK || !matches(width)))) return MH_UNKNOWN;
        return status;
    }
};
using Plan=MaskPlan<ubisoft,steam>;
using SessionMasks=MaskPlan<sessionUbisoft,sessionSteam>;
}
