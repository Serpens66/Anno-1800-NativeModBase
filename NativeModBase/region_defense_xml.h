#pragma once
#include "region_defense.h"
#include "region_replacements.h"
#include <memory>
#include <mutex>
#include <unordered_map>

namespace nmb::region::defense {
// One immutable registration generation. Config hooks supply the actual
// parent selected by each native call and keep both properties alive.
class Catalog final {
    using Byte=unsigned char;
    using Config=anno1800::game::RegionConstructionAI;
    using Xml=replacements::XmlColumns;
    struct Native {
        const Item *begin{},*end{},*limit{};
        float security[6]{},high{},radius{};
        uint32_t minimum{},padding{};
    };
    static_assert(sizeof(Native)==0x40 && offsetof(Native,security)==0x18 &&
                  offsetof(Native,high)==0x30 && offsetof(Native,radius)==0x34 &&
                  offsetof(Native,minimum)==0x38);
    static constexpr size_t stride(bool air) {
        return air?offsetof(Native,minimum):sizeof(Native);
    }
    static const Byte* stock(const Byte* config,bool air,size_t ordinal) {
        return config+(air?Config::defenseStructuresAir.offset:Config::defenseStructuresGround.offset)
            +ordinal*stride(air);
    }

    // Never let game-owned vectors escape the reader. A frozen row still
    // needs every field, including the source list for InheritedIndex.
    struct Row {
        Native data{};
        std::vector<Item> items;
        bool capture(const void* source,bool air) {
            if (!source) return false;
            memcpy(&data,source,stride(air));
            auto first=reinterpret_cast<uintptr_t>(data.begin);
            auto last=reinterpret_cast<uintptr_t>(data.end);
            auto limit=reinterpret_cast<uintptr_t>(data.limit);
            if (first>last || last>limit || (!first && limit) ||
                first%alignof(Item) || (last-first)%sizeof(Item) ||
                (limit-first)%sizeof(Item)) return false;
            items.resize((last-first)/sizeof(Item));
            if (!items.empty()) memcpy(items.data(),data.begin,last-first);
            data.begin=items.empty()?nullptr:items.data();
            data.limit=data.end=data.begin?data.begin+items.size():nullptr;
            return true;
        }
        Input input() const { return {std::span<const Item>(items),data.radius}; }
    };
    struct Rows {
        Row values[2][32];
        std::shared_ptr<const Projection> projection;
        Rows()=default;
        Rows(const Rows&)=delete;
        Rows& operator=(const Rows&)=delete;
    };
    using Snapshot=std::shared_ptr<const Rows>;
    struct Entry {
        uint64_t ticket;
        Snapshot rows;
        bool reset;
    };

    using Action=void(*)(Native*);
    using Init=Native*(*)(Native*);
    using Copy=Native*(*)(Native*,const Native*);
    using Read=void(*)(Native*,Byte*,const Native*);
    using Default=const Native*(*)();
    struct Temporary {
        Native data{};
        Action destroy;
        Temporary(Byte* code,bool air):destroy(reinterpret_cast<Action>(code+0x2187730)) {
            reinterpret_cast<Init>(code+(air?0x2188300:0x21876d0))(&data);
        }
        Temporary(const Temporary&)=delete;
        Temporary& operator=(const Temporary&)=delete;
        ~Temporary() { destroy(&data); }
    };

    Byte* const code_;
    const RegionTable names_;
    decltype(Xml::enter) const enter_;
    mutable std::mutex mutex_;
    std::unordered_map<const Byte*,Entry> entries_;
    uint64_t next_{};

    static uintptr_t pointer(const Byte* reader,size_t offset) {
        uintptr_t value{};
        memcpy(&value,reader+offset,sizeof value);
        return value;
    }
    bool series(Rows& rows,bool air,const Byte* config,const Rows* source,
                const Rows* resetRows,Byte* reader) const {
        auto& dst=rows.values[air];
        for (size_t i=0;i<8;++i)
            if (!dst[i].capture(stock(config,air,i),air)) return false;

        // Missing group: preserve the first resolver's reset. Even an
        // empty group instead inherits the second resolver's entire series.
        bool opened=reader && enter_(reader,air?"DefenseStructuresAir":"DefenseStructuresGround",0);
        if (reader && !opened) source=resetRows;
        auto fallback=source?nullptr:reinterpret_cast<Default>(code_+(air?0x2188d10:0x2188140))();
        for (size_t j=0;j<names_.count;++j) {
            auto& name=names_.rows[j];
            auto index=j+8;
            auto inherited=source?&source->values[air][index].data:fallback;
            if (!inherited) return false;
            if (!opened || !enter_(reader,name.name,0)) {
                if (!dst[index].capture(inherited,air)) return false;
                continue;
            }
            Temporary temp(code_,air);
            auto copy=reinterpret_cast<Copy>(code_+(air?0x2188ad0:0x2187f00));
            if (copy(&temp.data,inherited)!=&temp.data) return false;
            reinterpret_cast<Read>(code_+(air?0x2188360:0x2187770))(&temp.data,reader,inherited);
            if (!Xml::leave(reader) || !dst[index].capture(&temp.data,air)) return false;
        }
        return !opened || Xml::leave(reader);
    }

    enum class Mode { Reset, Decode, Assign };
    bool update(Mode mode,const Byte* config,const Byte* source,Byte* reader) {
        if (!config) return false;
        uint64_t ticket,sourceTicket{};
        Snapshot prior,parent;
        {
            std::lock_guard lock(mutex_);
            auto& entry=entries_[config];
            if (entry.reset) prior=entry.rows;
            ticket=++next_;
            entry={ticket,{},false};
            if (source) {
                auto it=entries_.find(source);
                if (it==entries_.end() || !it->second.rows) return false;
                parent=it->second.rows;
                sourceTicket=it->second.ticket;
            } else if (mode==Mode::Assign) return false;
        }
        if (!code_ || !names_.count || names_.count>names_.rows.size()) return false;
        for (size_t j=0;j<names_.count;++j) {
            auto& name=names_.rows[j];
            if (name.ordinal!=8+j || name.id!=12+j || !name.name[0] ||
                !memchr(name.name,0,sizeof name.name) || !name.owner[0] ||
                !memchr(name.owner,0,sizeof name.owner)) return false;
        }
        if (mode==Mode::Decode && (!prior || !reader || !reader[0x91])) return false;
        auto initial=reader?pointer(reader,0x20):0;
        auto depth=reader?pointer(reader,16)-pointer(reader,8):0;
        if (reader && (!initial || !pointer(reader,8) || pointer(reader,16)<pointer(reader,8) ||
            pointer(reader,16)>pointer(reader,24) || depth%sizeof(void*))) return false;
        auto rows=std::make_shared<Rows>();
        for (bool air:{false,true}) {
            if (!series(*rows,air,config,parent.get(),prior.get(),reader)) return false;
            if (reader && (initial!=pointer(reader,0x20) ||
                depth!=pointer(reader,16)-pointer(reader,8))) return false;
        }
        Pair pairs[32]{};
        size_t count=8+names_.count;
        for (size_t i=0;i<count;++i)
            pairs[i]={rows->values[0][i].input(),rows->values[1][i].input()};
        rows->projection=std::make_shared<Projection>(std::span<const Pair>(pairs,count));

        // Native allocation and XML traversal above may reenter the hooks.
        // Neither a superseded destination nor a replaced parent may publish.
        std::lock_guard lock(mutex_);
        auto it=entries_.find(config);
        if (it==entries_.end() || it->second.ticket!=ticket) return false;
        if (source) {
            auto from=entries_.find(source);
            if (from==entries_.end() || from->second.ticket!=sourceTicket) return false;
        }
        it->second={ticket,std::move(rows),mode==Mode::Reset};
        return true;
    }
public:
    Catalog(Byte* image,bool steam,const RegionTable& names)
        :code_(image?image+(steam?0x39b0:0):nullptr),names_(names),
         enter_(image?reinterpret_cast<decltype(Xml::enter)>(image+0x8c250):nullptr) {}

    bool reset(const Byte* config,const Byte* resolvedSource) {
        return update(Mode::Reset,config,resolvedSource,nullptr);
    }
    bool decode(const Byte* config,const Byte* resolvedSource,Byte* privateCursor) {
        return update(Mode::Decode,config,resolvedSource,privateCursor);
    }
    bool assign(const Byte* config,const Byte* source) {
        return update(Mode::Assign,config,source,nullptr);
    }
    void retire(const Byte* config) {
        std::lock_guard lock(mutex_);
        entries_.erase(config);
    }
    std::shared_ptr<const Projection> get(const Byte* config) const {
        std::lock_guard lock(mutex_);
        auto it=entries_.find(config);
        if (it==entries_.end() || !it->second.rows) return {};
        return it->second.rows->projection;
    }
};
}
