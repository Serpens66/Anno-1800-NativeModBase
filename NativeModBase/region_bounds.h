#pragma once
#include "unique_types.h"
#include <array>

namespace nmb::region::bounds {
using unique_types::Byte;
struct Bound {
    unsigned start,end,operand;
    uint64_t stamp;
    unsigned maximum{};
};
using Sites=std::array<Bound,11>;
// Complete .pdata intervals on the two hash-checked images. Exactly
// one count operand per function. The final two Building predicates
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
    {0x1002690,0x1002788,0x1002722,0x3d988238017ca8f0ULL,0x10026e6}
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
    {0x1006030,0x1006128,0x10060c2,0x4996ad3a6349ff64ULL,0x1006086}
}};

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

class Plan {
    Byte* const base_;
    const bool steam_;
    const Sites& sites() const noexcept { return steam_?steam:ubisoft; }
    bool early() const noexcept {
        return unique_types::early(base_,unique_types::layout(steam_));
    }
    const HookRegistry* owner_{};
    bool restored_=true;
    void write(Byte count) const noexcept {
        for (auto& site:sites()) {
            base_[site.operand]=count;
            if (site.maximum) base_[site.maximum]=static_cast<Byte>(count-1);
        }
    }
    bool written_{};
    template<class Owner,class Site,size_t N>
    friend BOOL applyPages(Owner&,Byte*,const std::array<Site,N>&) noexcept;
    static BOOL WINAPI apply(void* context) noexcept {
        auto& self=*static_cast<Plan*>(context);
        return applyPages(self,self.base_,self.sites());
    }
public:
    // Physical DWORD width only. The XML adapter and Region index must
    // independently restrict values to registered ordinals.
    static constexpr Byte original=8,width=32;
    Plan(Byte* base,bool isSteam):base_(base),steam_(isSteam){}
    Plan(const Plan&)=delete;

    bool matches(Byte expected) const noexcept {
        Byte code[0x1200];
        for (auto& site:sites()) {
            const auto n=site.end-site.start,offset=site.operand-site.start;
            if (n>sizeof code || offset>=n || !unique_types::read(base_+site.start,code,n) ||
                code[offset]!=expected) return false;
            if (site.maximum) {
                const auto maxOffset=site.maximum-site.start;
                if (maxOffset>=n || code[maxOffset]!=expected-1 ||
                    (reinterpret_cast<uintptr_t>(base_+site.maximum)>>12)!=
                    (reinterpret_cast<uintptr_t>(base_+site.operand)>>12)) return false;
                code[maxOffset]=original-1;
            }
            code[offset]=original;
            uint64_t hash=14695981039346656037ULL;
            for (unsigned i=0;i<n;++i) hash=(hash^code[i])*1099511628211ULL;
            if (hash!=site.stamp) return false;
        }
        return true;
    }
    bool ready() const noexcept {return !written_ && restored_ && early() && matches(original);}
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
        auto status=NmbStartupEdit(apply,this);
        if (!restored_ || (written_ && (status!=MH_OK || !matches(width)))) return MH_UNKNOWN;
        return status;
    }
};
}
