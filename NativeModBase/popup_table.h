#pragma once
#include "region_bounds.h"
#include "popup_sites.h"
#include <cstring>

namespace nmb::popups {
using unique_types::Byte;
using unique_types::read;
inline constexpr unsigned original=fixed_slots::popups.firstOrdinal;
inline constexpr unsigned extra=fixed_slots::popups.count;
inline constexpr unsigned width=original+extra;
static_assert(original==std::size(names) && width==127); // signed imm8 limits
struct Tables {
    const char* text[width];
    uint16_t id[width];
    char owned[extra][8];
};

inline bool stock(Byte* base,bool steam,Tables& t) noexcept {
    if (!read(base+(steam?0x52d1b50:0x52ce1e0),t.text,sizeof names) ||
        !read(base+(steam?0x51dbae0:0x51d8910),t.id,sizeof ids) ||
        memcmp(t.id,ids,sizeof ids)) return false;
    for (unsigned i=0;i<original;++i) {
        char value[128];
        const auto n=strlen(names[i])+1;
        if (n>sizeof value || !read(t.text[i],value,n) || memcmp(value,names[i],n)) return false;
    }
    return true;
}
inline bool unpublished(Byte* base,bool steam) noexcept {
    // The registry can also be null during reload. Never enlarge live properties.
    uintptr_t owner{};
    return base && read(base+(steam?0x62da320:0x62d5050),&owner,sizeof owner) && !owner &&
        unique_types::early(base,unique_types::layout(steam));
}
inline bool guards(Byte* base,bool steam) noexcept {
    Byte block[2048];
    for (const auto& g:steam?guardsS:guardsU) {
        uint64_t hash=14695981039346656037ULL;
        for (auto p=g.begin;p<g.end;) {
            const unsigned n=g.end-p>sizeof block?sizeof block:g.end-p;
            if (!read(base+p,block,n)) return false;
            for (unsigned i=0;i<n;++i) hash=(hash^block[i])*1099511628211ULL;
            p+=n;
        }
        if (hash!=g.stamp) return false;
    }
    return true;
}
inline bool prepare(const char*,bool steam,Byte* base) noexcept {
    Tables t{};
    if (!unpublished(base,steam) || !stock(base,steam,t) || !guards(base,steam)) return false;
    for (const auto& s:steam?steamLayout:ubisoft) {
        Byte live[sizeof s.bytes];
        const unsigned n=s.kind==Change::Count?1:4;
        if (s.length>sizeof live || s.operand<s.rva || s.operand+n>s.rva+s.length ||
            (s.operand&4095)+n>4096 || !read(base+s.rva,live,s.length) ||
            memcmp(live,s.bytes,s.length)) return false;
    }
    return true;
}

inline bool claim(Byte* base,bool steam,const HookRegistry& hooks,HookRegistry* reserved,
                  const HookSpec* associated=nullptr) {
    auto range=[&](unsigned begin,unsigned end) {
        const auto first=reinterpret_cast<uintptr_t>(base+begin);
        const auto last=reinterpret_cast<uintptr_t>(base+end);
        auto available=[&](const HookRegistry& registry) {
            if (registry.rejection()) return false;
            for (auto r:registry.reservations()) if (r.begin<last && first<r.end) return false;
            for (auto& hook:registry.hooks()) {
                auto r=guarded_range(hook);
                if (!r) return false;
                if (r->begin>=last || first>=r->end) continue;
                // The Region owner guards the whole Building reader. Its detour
                // writes only the entry. Check its exact staged descriptor and
                // allow just the two MoveConfirmationPopup operands downstream.
                if (!associated || begin!=(steam?0x207b167u:0x20777b7u) ||
                    end!=begin+0x10a || hook.target!=base+(steam?0x207af50:0x20775a0) ||
                    hook.guarded_before!=5 || hook.guarded_after!=0x1a3d ||
                    strcmp(hook.id,"enum.region.associated") || hook.target!=associated->target ||
                    hook.detour!=associated->detour || hook.original!=associated->original ||
                    hook.guarded_before!=associated->guarded_before ||
                    hook.guarded_after!=associated->guarded_after || strcmp(hook.id,associated->id)) return false;
            }
            return true;
        };
        if (!available(hooks) || (reserved && !available(*reserved))) return false;
        if (reserved) reserved->reserve(base+begin,0,end-begin);
        return true;
    };
    for (auto& g:steam?guardsS:guardsU) if (!range(g.begin,g.end)) return false;
    const unsigned text=steam?0x52d1b50:0x52ce1e0,id=steam?0x51dbae0:0x51d8910;
    return range(text,text+sizeof names) && range(id,id+sizeof ids);
}

class Plan {
    Byte* const base_;
    const bool steam_;
    Tables* table_{};
    Tables expected_{};
    bool built_{};
    const auto& sites() const noexcept { return steam_?steamLayout:ubisoft; }
    // Preserve every opcode and instruction length. The two error arrays
    // follow the inline popup rows and move together by exactly their growth.
    bool encode(const Site& s,Byte* code) const noexcept {
        auto dst=code+(s.operand-s.rva);
        if (s.kind==Change::Count) { *dst+=extra; return true; }
        uint32_t value{};
        if (s.kind==Change::Size) {
            memcpy(&value,dst,4);
            value+=extra*0x28;
        } else {
            auto target=reinterpret_cast<intptr_t>(s.kind==Change::Ids?
                static_cast<void*>(table_->id):static_cast<void*>(table_->text));
            const auto origin=reinterpret_cast<intptr_t>(base_)+(s.kind==Change::Indexed?0:s.rva+s.length);
            if (target-origin>INT32_MAX || target-origin<INT32_MIN) return false;
            value=static_cast<uint32_t>(target-origin);
        }
        memcpy(dst,&value,4);
        return true;
    }
    bool intact() const noexcept {
        Tables actual{},vanilla{};
        return table_ && read(table_,&actual,sizeof actual) && !memcmp(&actual,&expected_,sizeof actual) &&
            stock(base_,steam_,vanilla) && !memcmp(vanilla.text,expected_.text,sizeof names);
    }
public:
    static constexpr unsigned original=popups::original,width=popups::width;
    bool written_{},restored_{true};
    Plan(Byte* base,bool steam):base_(base),steam_(steam){}
    Plan(const Plan&)=delete;
    ~Plan() {
        // Published references survive the startup plan, even on uncertain rollback.
        if (table_ && !written_ && restored_) VirtualFree(table_,0,MEM_RELEASE);
    }
    bool build() noexcept {
        if (table_ || !prepare(nullptr,steam_,base_) || !stock(base_,steam_,expected_)) return false;
        table_=static_cast<Tables*>(enum_storage::allocate(base_,sizeof(Tables)));
        if (!table_) return false;
        for (unsigned i=0;i<extra;++i) {
            if (!fixed_slots::popups.name(i,expected_.owned[i])) return false;
            expected_.text[original+i]=table_->owned[i];
            expected_.id[original+i]=static_cast<uint16_t>(fixed_slots::firstPopupId+i);
        }
        for (auto s:sites()) if (!encode(s,s.bytes)) return false;
        memcpy(table_,&expected_,sizeof expected_);
        DWORD old{};
        built_=VirtualProtect(table_,sizeof(Tables),PAGE_READONLY,&old) && intact();
        return built_;
    }
    bool early() const noexcept { return unpublished(base_,steam_); }
    bool ready() const noexcept {
        return built_ && !written_ && restored_ && early() && intact() && guards(base_,steam_) && matches(original);
    }
    bool matches(unsigned count=width) const noexcept {
        if (count==width && (!built_ || !intact())) return false;
        for (auto s:sites()) {
            Byte live[sizeof s.bytes];
            if (count==width && !encode(s,s.bytes)) return false;
            if (!read(base_+s.rva,live,s.length) || memcmp(live,s.bytes,s.length)) return false;
        }
        return true;
    }
    void write(unsigned count) const noexcept {
        for (auto s:sites()) {
            if (count==width && !encode(s,s.bytes)) return;
            memcpy(base_+s.operand,s.bytes+(s.operand-s.rva),s.kind==Change::Count?1:4);
        }
    }
    static BOOL WINAPI apply(void* context) noexcept {
        auto& self=*static_cast<Plan*>(context);
        return region::bounds::applyPages(self,self.base_,self.sites());
    }
};
}
