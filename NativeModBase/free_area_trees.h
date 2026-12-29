#pragma once
#include "region_pool_xml.h"
#ifdef NMB_ENUM_CITY_NAMES_TRIAL
#include "participant_city_names.h"
#endif
#include <map>
#include <mutex>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <vector>

namespace nmb::free_area {
using Byte=unsigned char;
struct Tree {
    uint32_t guid;
    int32_t priority,percent;
};
static_assert(sizeof(Tree)==12 && offsetof(Tree,priority)==4 && offsetof(Tree,percent)==8);

// Private process ordinals only. The caller pins the loader's ordered
// definitions for the complete asset pass. No persistent IDs are inferred.
struct Entry { std::string owner,name; };
class Names {
    Byte* image_;
    bool steam_;
    std::vector<Entry> tail_;
    Names(Byte* image,bool steam):image_(image),steam_(steam) {}
public:
    static constexpr const char* stock[]{"None","Lumberjack","Hunter","Hunter2","Coconut","Camphor",
        "Citrus","LeafTrees","FirTrees","CypressTrees","Mod1","Mod2","Mod3","Mod4","Mod5","Mod6",
        "Mod7","Mod8","Mod9","Mod10"};
    static constexpr size_t first=std::size(stock);
    // The command uses a WORD, but placement stores just AL in a tile.
    static constexpr size_t limit=256-first;
private:
    static bool stockMatches(Byte* image,bool steam) {
        if(!image) return false;
        auto table=image+(steam?0x52d1fb0:0x52ce6d0);
        for(size_t i=0;i<first;++i) {
            const char* address{};
            char actual[64]{};
            if (!unique_types::read(table+8*i,&address,sizeof address) ||
                !unique_types::read(address,actual,strlen(stock[i])+1) ||
                strcmp(actual,stock[i])) return false;
        }
        return true;
    }
public:
    static std::shared_ptr<const Names> fixed(Byte* image,bool steam) {
        static_assert(first==fixed_slots::trees.firstOrdinal && limit==fixed_slots::trees.count);
        if(!stockMatches(image,steam)) return {};
        auto names=std::shared_ptr<Names>(new Names(image,steam));
        names->tail_.reserve(limit);
        // Mod11 occupies tile value 20 even when no content mod uses it.
        for(size_t i=0;i<limit;++i) {
            char name[9];
            if (!fixed_slots::trees.name(i,name)) return {};
            names->tail_.push_back({{},name});
        }
        return names;
    }
    static std::shared_ptr<const Names> create(Byte* image,bool steam,std::span<const Entry> extra) {
        if (extra.empty() || extra.size()>limit || !stockMatches(image,steam)) return {};
        std::set<std::string> used{"invalid","count"};
        auto claim=[&](std::string key) {
            for(auto& c:key) if(c>='A' && c<='Z') c+='a'-'A';
            return used.insert(std::move(key)).second;
        };
        for(auto name:stock) if(!claim(name)) return {};
        auto names=std::shared_ptr<Names>(new Names(image,steam));
        for(auto& entry:extra) {
            if(entry.owner.empty() || entry.owner.size()>255 || entry.name.empty() || entry.name.size()>63 ||
               !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,entry.owner.data(),
                                    int(entry.owner.size()),nullptr,0)) return {};
            for(unsigned char c:entry.owner) if(c<32 || c==127) return {};
            for(size_t i=0;i<entry.name.size();++i) {
                char c=entry.name[i];
                if(!(c=='_' || (c>='A' && c<='Z') || (c>='a' && c<='z') || (i && c>='0' && c<='9'))) return {};
            }
            if(!claim(entry.name)) return {};
            names->tail_.push_back(entry);
        }
        return names;
    }
    Byte* image() const { return image_; }
    bool steam() const { return steam_; }
    std::span<const Entry> tail() const { return tail_; }
};

// The first 20 rows belong to Region. The following vector starts at
// +1230. Only the dedicated lookup may see the expanded read-only copy.
class Trees {
    friend class TreeAccess;
public:
    class Pass;
private:
    const Pass* pass_{};
    struct Generation { std::shared_ptr<const Trees> rows; };
    std::weak_ptr<Generation> generation_;
    static constexpr size_t offset=0x1140;
    static_assert(offset+Names::first*sizeof(Tree)==0x1230);
    std::shared_ptr<const Names> names_;
    const Byte* property_;
    std::vector<Byte> storage_;
#ifdef NMB_ENUM_CITY_NAMES_TRIAL
    // Both tables belong to the same Region property and resolver observations.
    participant::CityNames cities_;
#endif
    Trees(std::shared_ptr<const Names> names,const Byte* property)
        :names_(std::move(names)),property_(property),
         storage_(offset+(Names::first+names_->tail().size())*sizeof(Tree)) {}
    Byte* at(size_t i) { return storage_.data()+offset+i*sizeof(Tree); }
public:
    Trees(const Trees&)=delete;
    bool matches(const Byte* property) const {
        return !generation_.expired() && property==property_ && !memcmp(property+offset,storage_.data()+offset,Names::first*sizeof(Tree));
    }
    std::optional<Tree> row(size_t i) const {
        if(generation_.expired() || i>=Names::first+names_->tail().size()) return {};
        Tree value;
        memcpy(&value,storage_.data()+offset+i*sizeof(Tree),sizeof value);
        return value;
    }
    std::optional<uint16_t> firstMatch(const Pass& live,const Byte* property,uint32_t guid) const {
        if(&live!=pass_ || !matches(property)) return {};
        for(size_t i=0;i<Names::first+names_->tail().size();++i)
            if(auto value=row(i); value && value->guid==guid) return static_cast<uint16_t>(i);
        return {};
    }
    const Byte* forward(const Pass& live,const Byte* property,uint16_t index) const {
        if(&live!=pass_ || index>=Names::first+names_->tail().size() || !matches(property)) return nullptr;
        return index<Names::first?property:storage_.data();
    }
    // A standalone reset has one observation. XML also has to agree
    // with the reset before it can override individual entries.
    // The parent and destination stay pinned while their snapshots are checked.
private:
    static std::unique_ptr<Trees> decode(std::shared_ptr<const Names> names,Byte* reader,
        const Byte* property,const Byte* inherited,const Trees* parent) {
        if(!names || (reader && !reader[0x91]) || !property ||
           bool(parent)!=bool(inherited) || property==inherited ||
           (parent && (parent->names_!=names || !parent->matches(inherited)))) return {};
        auto result=std::unique_ptr<Trees>(new Trees(names,property));
        // Signed FFFF reads priority and percent immediately before row zero.
        memcpy(result->at(0)-8,property+offset-8,8+Names::first*sizeof(Tree));
        auto image=names->image();
        auto initial=image+(names->steam()?0x642e0e0:0x6428eb0);
        // Without an XML override the stock prefix must still be the
        // exact reset result. A nested change cannot supply a new parent.
        for(size_t i=reader?Names::first:0;i<Names::first+names->tail().size();++i) {
            auto from=parent?parent->storage_.data()+offset+i*sizeof(Tree):initial;
            if(i<Names::first) {
                if(memcmp(result->at(i),from,sizeof(Tree))) return {};
            } else memcpy(result->at(i),from,sizeof(Tree));
        }
#ifdef NMB_ENUM_CITY_NAMES_TRIAL
        result->cities_=parent?parent->cities_:participant::CityNames::defaults(image,names->steam());
        if(reader && !result->cities_.readConfig(image,reader,result->cities_)) return {};
#endif
        if(!reader) return result;
        using Decode=void(*)(void*,void*);
        auto read=reinterpret_cast<Decode>(image+(names->steam()?0x23637a0:0x235fdf0));
        using Xml=region::replacements::XmlColumns;
        auto enter=reinterpret_cast<decltype(Xml::enter)>(image+0x8c250);
        region::PoolCursor cursor(reader);
        bool present=enter(reader,"Trees",0)!=0;
        size_t ordinal=Names::first;
        for(auto& entry:names->tail()) {
            auto dest=result->at(ordinal);
            if(present && enter(reader,entry.name.c_str(),0)) {
                read(dest,reader);
                if(!Xml::leave(reader)) return {};
            }
            ++ordinal;
        }
        if((present && !Xml::leave(reader)) || !cursor.restored()) return {};
        return result;
    }
public:
    class Read;
    // The game owns the native bytes. Track overlapping loader operations
    // without holding the pass lock while the original routines execute.
    class Pass {
        friend class Read;
    public:
        class Write {
            friend class Pass;
            Pass& pass_;
            const Byte* property_;
            Write* next_;
            bool blocked_{};
        public:
            Write(Pass& pass,const Byte* property):pass_(pass),property_(property) {
                std::lock_guard guard(pass_.lock_);
                pass_.current_.erase(property);
                next_=pass_.writers_;
                for(auto prior=next_;prior;prior=prior->next_)
                    if(prior->property_==property) prior->blocked_=blocked_=true;
                pass_.writers_=this;
            }
            Write(const Write&)=delete;
            ~Write() {
                std::lock_guard guard(pass_.lock_);
                // Workers may finish in either order. Keep a rejected writer
                // visible until it too has returned from native code.
                auto link=&pass_.writers_;
                while(*link!=this) link=&(*link)->next_;
                *link=next_;
            }
        };
    private:
        Write* writers_{};
        std::shared_ptr<const Names> names_;
        mutable std::mutex lock_;
        std::map<const Byte*,std::shared_ptr<Generation>> current_;
        bool closed_{};
        std::weak_ptr<Generation> begin(const Byte* property) {
            std::lock_guard guard(lock_);
            if(closed_) return {};
            for(auto writer=writers_;writer;writer=writer->next_)
                if(writer->property_==property && writer->blocked_) return {};
            current_.erase(property); // Invalidate even if allocation or XML later fails.
            return current_.emplace(property,std::make_shared<Generation>()).first->second;
        }
    public:
        explicit Pass(std::shared_ptr<const Names> names):names_(std::move(names)) {}
        Pass(const Pass&)=delete;
        std::shared_ptr<const Names> definitions() const noexcept { return names_; }
        const Names* names() const noexcept { return names_.get(); }
        // The writer serializes reset with native property reads. Keep the
        // immutable bytes pinned even if a nested call retires this address.
        std::shared_ptr<const Trees> find(const Byte* property) const noexcept {
            std::lock_guard guard(lock_);
            auto pos=current_.find(property);
            if(pos==current_.end()) return {};
            auto rows=pos->second->rows;
            if(!rows || !rows->matches(property)) return {};
            return rows;
        }
#ifdef NMB_ENUM_CITY_NAMES_TRIAL
        bool snapshot(const void* property,participant::CityNames& out) const noexcept {
            auto rows=find(static_cast<const Byte*>(property));
            if(!rows) return false;
            out=rows->cities_;
            return true;
        }
#endif
        // Native Clone returns a newly owned allocation. Only the extra
        // rows come from the source. The signed sentinel belongs to the copy.
        bool clone(const Byte* target,const std::shared_ptr<const Trees>& source) {
            if(!target || (source && source->property_==target)) return false;
            std::lock_guard guard(lock_);
            if(closed_) return false;
            current_.erase(target);
            for(auto writer=writers_;writer;writer=writer->next_)
                if(writer->property_==target) return false;
            constexpr auto stock=Names::first*sizeof(Tree);
            if(!source || source->pass_!=this || !source->matches(source->property_) ||
               memcmp(target+offset,source->storage_.data()+offset,stock)) return false;
            auto generation=std::make_shared<Generation>();
            auto copy=std::unique_ptr<Trees>(new Trees(names_,target));
            memcpy(copy->at(0)-8,target+offset-8,8+stock);
            memcpy(copy->at(Names::first),source->storage_.data()+offset+stock,copy->storage_.size()-offset-stock);
#ifdef NMB_ENUM_CITY_NAMES_TRIAL
            copy->cities_=source->cities_;
#endif
            copy->pass_=this;
            copy->generation_=generation;
            generation->rows=std::move(copy);
            return current_.emplace(target,std::move(generation)).second;
        }
        void close() {
            std::lock_guard guard(lock_);
            closed_=true;
            current_.clear();
        }
        void retire(const Byte* property) { std::lock_guard guard(lock_); current_.erase(property); }
    };
    class Read {
        const Pass* pass_;
        std::weak_ptr<Generation> generation_;
        const Byte* property_;
        const Byte* parents_[2]{};
        const void* returns_[2]{};
        unsigned calls_{};
        bool valid_{true};
    public:
        Read(Pass& pass,const Byte* property):pass_(&pass),generation_(pass.begin(property)),property_(property) {}
        Read(const Read&)=delete;
        void observe(const Byte* property,const Byte* parent,const void* caller) noexcept {
            if(property!=property_ || calls_>=2) {valid_=false;return;}
            parents_[calls_]=parent;
            returns_[calls_++]=caller;
        }
        std::shared_ptr<const Trees> finish(bool success,std::shared_ptr<const Names> names,
                                     Byte* reader,const Trees* parent,bool (*allowed)() noexcept=nullptr) {
            return complete(success && reader,names,reader,parent,allowed);
        }
        std::shared_ptr<const Trees> finishReset(const Trees* parent) {
            return complete(true,pass_->definitions(),nullptr,parent,nullptr);
        }
    private:
        std::shared_ptr<const Trees> complete(bool success,const std::shared_ptr<const Names>& names,
                                              Byte* reader,const Trees* parent,bool (*allowed)() noexcept) {
            if(generation_.expired() || !success || !names || pass_->names_!=names || !valid_ ||
               calls_!=(reader?2u:1u)) {valid_=false;return {};}
            valid_=false;
            auto base=names->image()+(names->steam()?0x39b0:0);
            if(parent && parent->pass_!=pass_) return {};
            if(returns_[0]!=base+0x2360c50) return {};
            if(reader && (returns_[1]!=base+0x236165d || parents_[0]!=parents_[1])) return {};
            auto result=decode(names,reader,property_,parents_[0],parent);
            if(!result || generation_.expired() || (parent && !parent->matches(parents_[0]))) return {};
            result->pass_=pass_;
            result->generation_=generation_;
            std::shared_ptr<const Trees> rows=std::move(result);
            std::lock_guard guard(pass_->lock_);
            auto current=generation_.lock();
            // The extra XML reads can retire a worker without changing
            // the pass. Recheck its atomic ticket at publication.
            if(!current || (parent && parent->generation_.expired()) || (allowed && !allowed())) return {};
            current->rows=std::move(rows);
            return current->rows;
        }
    };
};
}
