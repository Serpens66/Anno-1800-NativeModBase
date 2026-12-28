#pragma once
#include "item_allocation_xml.h"

namespace nmb::item_allocation {
// These four generated readers inline the 43-name comparison. Borrow
// each string while the game owns it, before the next token replaces it.
class Fields {
public:
    enum class Kind { Item,Icon,Socket,Filter };
    struct Site { unsigned entry,first,next,offset; };
    static constexpr Site site(Kind kind,bool isSteam) {
        constexpr Site original[]{
            {0x2290f60,0x2290fc0,0,0x10},
            {0x2292f00,0x2292f52,0,0},
            {0x2295700,0x22957c6,0x2295900,0x18},
            {0x2298a30,0x2298acd,0x2298c0d,8}
        };
        auto s=original[static_cast<unsigned>(kind)];
        if (isSteam) {
            s.entry+=0x39b0;
            s.first+=0x39b0;
            if (s.next) s.next+=0x39b0;
        }
        return s;
    }
private:
    inline static thread_local Fields* top_{};
    Fields* prior_;
    const Names& names_;
    const Site site_;
    uint16_t ordinal_{UINT16_MAX};
    uint64_t bits_{};
    const Byte* groupReader_{};
    bool exclusive_{};
    uint16_t group_{UINT16_MAX};
    bool groupSeen_{};

    Fields(const Names& names,Kind kind):prior_(top_),names_(names),site_(site(kind,names.steam())) {
        top_=this;
    }
    Fields(const Fields&)=delete;
    ~Fields() { top_=prior_; }

    void match(const void* token) {
        auto compare=reinterpret_cast<int(*)(const void*,const char*)>(names_.image()+0x50c20);
        const auto error=GetLastError();
        for (auto& row:names_.rows()) {
            if (compare(token,row.name)) continue;
            ordinal_=row.ordinal;
            bits_|=uint64_t{1}<<row.ordinal;
            break;
        }
        SetLastError(error);
    }
    // Use only the decimal suffix to select one candidate. The original
    // comparator below still decides the full spelling and case match.
    static unsigned candidate(const void* token) noexcept {
        using T=anno1800::game::EnumGroupToken;
        auto raw=static_cast<const Byte*>(token);
        uint64_t size{},capacity{};
        memcpy(&size,raw+T::length.offset,sizeof size);
        memcpy(&capacity,raw+T::capacity.offset,sizeof capacity);
        if(size<5 || size>8 || capacity<size) return 0;
        auto text=reinterpret_cast<const char*>(raw+T::storage.offset);
        if(capacity>=16) memcpy(&text,raw+T::storage.offset,sizeof text);
        if(!text) return 0;
        unsigned number{};
        auto parsed=std::from_chars(text+3,text+size,number);
        return parsed.ec==std::errc{} && parsed.ptr==text+size?number:0;
    }
    void matchGroup(const void* token) {
        group_=UINT16_MAX;
        if(groupSeen_) return;
        groupSeen_=true;
        auto compare=reinterpret_cast<int(*)(const void*,const char*)>(names_.image()+0x50c20);
        auto error=GetLastError();
        size_t ordinal=exclusive_?Names::exclusiveFirst:Names::overlapFirst;
        if(auto count=names_.fixedCount(exclusive_)) {
            auto number=candidate(token);
            const auto& range=exclusive_?fixed_slots::exclusive:fixed_slots::overlap;
            if(range.contains(number) && number-range.firstNumber<count) {
                const auto index=number-range.firstNumber;
                char name[9];
                if(range.name(index,name) && !compare(token,name)) group_=static_cast<uint16_t>(ordinal+index);
            }
        } else for(const auto& row:exclusive_?names_.exclusive():names_.overlap()) {
            if(!compare(token,row.name.c_str())) {
                group_=static_cast<uint16_t>(ordinal);
                break;
            }
            ++ordinal;
        }
        SetLastError(error);
    }
    void apply(Byte* target) const {
        // Group fields are independent of the allocation or mask match.
        if(group_!=UINT16_MAX) {
            auto offset=exclusive_?anno1800::game::AllocationItem::exclusiveGroup.offset:0x28;
            memcpy(target+offset,&group_,sizeof group_);
        }
        if (site_.next) {
            if (!bits_) return;
            uint64_t mask{};
            memcpy(&mask,target+site_.offset,sizeof mask);
            mask|=bits_;
            memcpy(target+site_.offset,&mask,sizeof mask);
        } else if (ordinal_!=UINT16_MAX) {
            memcpy(target+site_.offset,&ordinal_,sizeof ordinal_);
        }
    }
public:
    // A nested stock reader returns to the same token PCs as an
    // extended outer reader. Do not lend it the outer capture.
    struct Suspend {
        Fields* prior{top_};
        Suspend() {top_=nullptr;}
        Suspend(const Suspend&)=delete;
        ~Suspend() {top_=prior;}
    };
    // Called alongside other host observers of 77B40 and 506F0. A
    // different field in the same property can use the same helpers.
    static void text(const void* reader,const void* caller,const void* token) {
        auto f=top_;
        if(f && reader && reader==f->groupReader_ && token) {
            auto after=f->exclusive_?0x2291399:0x2295ba6;
            if(caller==f->names_.image()+after+(f->names_.steam()?0x39b0:0)) f->matchGroup(token);
        }
        if (f && !f->site_.next && token && caller==f->names_.image()+f->site_.first)
            f->match(token);
    }
    static void split(const void* caller,const void* token) {
        auto f=top_;
        if (f && f->site_.next && token && (caller==f->names_.image()+f->site_.first ||
            caller==f->names_.image()+f->site_.next)) f->match(token);
    }
    // The owner pins the names across reset, inheritance and all nested
    // calls. A property reports success in AL, vector rows return void.
    template<Kind K,class Invoke>
    static Byte property(const Names& names,Byte* target,Byte* reader,Invoke original) {
        static_assert(K==Kind::Item || K==Kind::Socket);
        Fields frame(names,K);
        frame.exclusive_=K==Kind::Item;
        if(names.groupCount(frame.exclusive_)) frame.groupReader_=reader;
        auto ok=original(target,reader);
        if (ok) frame.apply(target);
        return ok;
    }
    template<Kind K,class Invoke>
    static void row(const Names& names,Byte* target,Byte* reader,Invoke original) {
        static_assert(K==Kind::Icon || K==Kind::Filter);
        Fields frame(names,K);
        original(target,reader);
        frame.apply(target);
    }
};
}
