#pragma once
#include "difficulty_entries.h"
#include "difficulty_sites.h"
#include <cstring>

namespace nmb::difficulty {
using unique_types::Byte;
using unique_types::read;
inline constexpr fixed_slots::Range slots{1,vanillaCount,count-vanillaCount};
static_assert(std::size(names)==33 && count==99 && count%33==0);
struct Tables { const char* text[count]; char owned[slots.count][8]; };
inline unsigned namesRva(bool steam) noexcept { return steam?0x52d2c20u:0x52cf900u; }

// Host verifies the exact executable profile before dispatching this provider.
// Offline tests accept only the private mapping of a hash-checked fixture.
inline bool validImage(Byte* base) noexcept {
    MEMORY_BASIC_INFORMATION m{};
    if (!base || VirtualQuery(base,&m,sizeof m)!=sizeof m || m.AllocationBase!=base || m.State!=MEM_COMMIT)
        return false;
#ifdef NMB_DIFFICULTY_OFFLINE
    return m.Type==MEM_PRIVATE;
#else
    return m.Type==MEM_IMAGE && base==reinterpret_cast<Byte*>(GetModuleHandleW(nullptr));
#endif
}
inline bool unpublished(Byte* base,bool steam) noexcept {
    uintptr_t owner{};
    if (!base || !read(base+(steam?0x62da320:0x62d5050),&owner,sizeof owner) || owner ||
        !unique_types::early(base,unique_types::layout(steam))) return false;
    for (auto off:{0x6422450u,0x642246cu,0x642275cu}) {
        int32_t state{};
        if (!read(base+off+(steam?0x5230:0),&state,sizeof state) || state) return false;
    }
    return !started.load(std::memory_order_acquire);
}
inline bool stock(Byte* base,bool steam,Tables& t) noexcept {
    if (!read(base+namesRva(steam),t.text,sizeof names)) return false;
    for (unsigned i=0;i<vanillaCount;++i) {
        char value[128];
        const auto n=strlen(names[i])+1;
        if (n>sizeof value || !read(t.text[i],value,n) || memcmp(value,names[i],n)) return false;
    }
    return true;
}
inline bool encode(const Site& s,Byte* code,unsigned namesDisp) noexcept {
    if (!s.length || s.length>sizeof s.bytes || s.operand<s.rva ||
        (s.width!=1 && s.width!=4) || s.operand-s.rva+s.width>s.length ||
        (s.operand&4095)+s.width>4096) return false;
    const auto offset=s.operand-s.rva;
    unsigned src{};
    memcpy(&src,s.bytes+offset,s.width);
    if (src!=s.original) return false;
    unsigned value=s.kind==Change::Indexed?namesDisp:s.replacement;
    if (!value || value>INT32_MAX || (s.width==1 && value>127)) return false;
    memcpy(code,s.bytes,s.length);
    memcpy(code+offset,&value,s.width);
    return true;
}


// Check every instruction and every unchanged byte in the original regions.
// Normalize operands in a local copy only after checking their exact live values.
inline bool guards(Byte* base,bool steam,unsigned namesDisp=0,const Entries* active=nullptr) noexcept {
    if (!factoryBytes(base,steam,active)) return false;
    Byte block[2048];
    const auto& sites=steam?steamLayout:ubisoft;
    for (const auto& k:steam?keepS:keepU)
        if (!k.length || k.length>sizeof k.bytes || !read(base+k.rva,block,k.length) ||
            memcmp(block,k.bytes,k.length)) return false;
    size_t index=0;
    for (const auto& g:steam?guardsS:guardsU) {
        uint64_t stamp=14695981039346656037ULL;
        if (g.end<=g.begin) return false;
        for (auto p=g.begin;p<g.end;) {
            unsigned n=g.end-p>sizeof block?sizeof block:g.end-p;
            if (!read(base+p,block,n)) return false;
            if (active && !active->normalize(base,steam,p,block,n)) return false;
            while (index<sites.size() && sites[index].rva<p+n) {
                const auto& s=sites[index];
                if (s.rva<p || s.rva+s.length>g.end) return false;
                const auto off=s.rva-p;
                if (off+s.length>n) { n=off; break; }
                Byte updated[sizeof s.bytes];
                if (!encode(s,updated,namesDisp?namesDisp:namesRva(steam)) ||
                    memcmp(block+off,namesDisp?updated:s.bytes,s.length)) return false;
                memcpy(block+off,s.bytes,s.length);
                ++index;
            }
            if (!n) return false;
            for (unsigned i=0;i<n;++i) stamp=(stamp^block[i])*1099511628211ULL;
            p+=n;
        }
        if (stamp!=g.stamp) return false;
    }
    return index==sites.size();
}
inline bool prepare(const char*,bool steam,Byte* base) noexcept {
    Tables t{};
    return validImage(base) && unpublished(base,steam) && stock(base,steam,t) && guards(base,steam);
}
inline bool claim(Byte* base,bool steam,const HookRegistry& hooks,HookRegistry* reserved,std::span<const HookSpec> owned={}) {
    if (!validImage(base)) return false;
    const auto& ranges=steam?guardsS:guardsU;
    if (!owned.empty()) {
        if (owned.size()!=Entries::total) return false;
        for (unsigned i=0;i<Entries::total;i++) {
            if (!Entries::accepts(base,steam,i,owned[i])) return false;
            unsigned hits=0;
            for (const auto& h:hooks.hooks()) if (same(h,owned[i])) ++hits;
            if (hits!=1) return false;
        }
    }
    auto visit=[&](auto fn) {
        const auto f=factory(steam);
        if (!fn(f,f+0x9b) || !fn(f+0x7868,f+0x86e0)) return false;
        for (auto& g:ranges) if (!fn(g.begin,g.end)) return false;
        for (auto& k:steam?keepS:keepU) {
            bool covered=false;
            for (auto& g:ranges) if (k.rva>=g.begin && k.rva+k.length<=g.end) covered=true;
            if (!covered && !fn(k.rva,k.rva+k.length)) return false;
        }
        const unsigned text=namesRva(steam);
        return fn(text,text+static_cast<unsigned>(sizeof names));
    };
    auto available=[&](unsigned begin,unsigned end) {
        auto check=[&](const HookRegistry& r) {
            if (r.rejection()) return false;
            auto hit=[&](HookRange x) {
                return x.begin<reinterpret_cast<uintptr_t>(base+end) &&
                    reinterpret_cast<uintptr_t>(base+begin)<x.end;
            };
            for (auto x:r.reservations()) if (hit(x)) return false;
            for (auto& h:r.hooks()) {
                auto x=guarded_range(h);
                if (!x) return false;
                if (!hit(*x)) continue;
                if (&r!=&hooks || owned.size()!=Entries::total) return false;
                bool ours=false;
                for (unsigned i=0;i<Entries::total;i++) {
                    const auto g=Entries::range(steam,i);
                    if (begin==g.begin && end==g.end && same(h,owned[i])) ours=true;
                }
                if (!ours) return false;
            }
            return true;
        };
        return check(hooks) && (!reserved || check(*reserved));
    };
    if (!visit(available)) return false;
    return !reserved || visit([&](unsigned a,unsigned b) {
        reserved->reserve(base+a,0,b-a);
        return !reserved->rejection();
    });
}

class Plan {
    const Entries& active_;
    Byte* const base_;
    const bool steam_;
    Tables* table_{};
    Tables expected_{};
    unsigned disp_{};
    bool built_{};
    const auto& sites() const noexcept { return steam_?steamLayout:ubisoft; }
    bool intact() const noexcept {
        Tables actual{},vanilla{};
        MEMORY_BASIC_INFORMATION m{};
        return table_ && VirtualQuery(table_,&m,sizeof m)==sizeof m && m.Protect==PAGE_READONLY &&
            read(table_,&actual,sizeof actual) && !memcmp(&actual,&expected_,sizeof actual) &&
            stock(base_,steam_,vanilla) && !memcmp(vanilla.text,expected_.text,sizeof names);
    }
    template<class Owner,class S,size_t N>
    friend BOOL region::bounds::applyPages(Owner&,Byte*,const std::array<S,N>&) noexcept;
    // The host's existing page transaction calls this only after ready().
    void write(unsigned total) const noexcept {
        for (auto& s:sites()) {
            Byte bytes[sizeof s.bytes];
            if (!encode(s,bytes,disp_)) return;
            memcpy(base_+s.operand,(total==width?bytes:s.bytes)+(s.operand-s.rva),s.width);
        }
    }
public:
    static constexpr unsigned original=vanillaCount,width=count;
    bool written_{},restored_{true};
    Plan(Byte* base,bool steam,const Entries& active):active_(active),base_(base),steam_(steam){}
    Plan(const Plan&)=delete;
    ~Plan() {
        if (table_ && !written_ && restored_) VirtualFree(table_,0,MEM_RELEASE);
    }
    bool build() noexcept {
        if (table_ || !validImage(base_) || !early() || !guards(base_,steam_,0,&active_) || !stock(base_,steam_,expected_)) return false;
        table_=static_cast<Tables*>(enum_storage::allocate(base_,sizeof(Tables)));
        if (!table_) return false;
        auto delta=reinterpret_cast<uintptr_t>(table_)-reinterpret_cast<uintptr_t>(base_);
        if (!delta || delta>INT32_MAX) return false;
        disp_=static_cast<unsigned>(delta);
        for (unsigned i=0;i<slots.count;++i) {
            if (!slots.name(i,expected_.owned[i])) return false;
            expected_.text[original+i]=table_->owned[i];
        }
        memcpy(table_,&expected_,sizeof expected_);
        DWORD old{};
        built_=VirtualProtect(table_,sizeof(Tables),PAGE_READONLY,&old) && intact();
        return built_;
    }
    bool early() const noexcept { return unpublished(base_,steam_); }
    bool appliedTo(const Byte* base,bool steam) const noexcept {
        return base==base_ && steam==steam_ && written_ && restored_ && matches();
    }
    bool ready() const noexcept {
        return built_ && !written_ && restored_ && early() && intact() && guards(base_,steam_,0,&active_);
    }
    bool matches(unsigned total=width) const noexcept {
        if (!built_ || (total!=width && total!=original) || !intact()) return false;
        return guards(base_,steam_,total==width?disp_:0,&active_);
    }
    static BOOL WINAPI apply(void* context) noexcept {
        if (!context) return FALSE;
        auto& self=*static_cast<Plan*>(context);
        const auto result=region::bounds::applyPages(self,self.base_,self.sites());
        // Publish the row filter before other threads may see the expanded layout.
        if (self.written_) expanded.store(true,std::memory_order_release);
        return result;
    }
};
}
