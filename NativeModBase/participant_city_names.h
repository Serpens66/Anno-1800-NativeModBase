#pragma once
#include "participant_music.h"
#include <memory>
#include <vector>

namespace nmb::participant {
// Immutable snapshots keep a name list alive while a region is reloaded.
// The game owns only the temporary vector and its backing allocation.
class CityNames {
    using Values=std::vector<uint32_t>;
    using Lease=std::shared_ptr<const Values>;
    struct Header {const uint32_t *first,*last,*end;};
    static_assert(sizeof(Header)==24);
    std::array<Lease,candidates.count> rows_{};
    bool steam_{};

    static Lease copy(const Header& h) {
        if(h.first==h.last)return std::make_shared<const Values>();
        return std::make_shared<const Values>(h.first,h.last);
    }
public:
    // Only after the native Region defaults have been initialized.
    static CityNames defaults(unsigned char* image,bool steam) {
        CityNames result;
        result.steam_=steam;
        auto get=reinterpret_cast<const Header*(*)()>(image+(steam?0x2363630:0x235fc80));
        result.rows_.fill(copy(*get()));
        return result;
    }

    Lease names(uint16_t id) const noexcept {
        const auto n=id-candidates.firstOrdinal;
        return n<rows_.size()?rows_[n]:Lease{};
    }

    bool readConfig(unsigned char* image,unsigned char* reader,const CityNames& inherited) {
        if(!image || !reader || !reader[0x91] || !inherited.rows_[0])return false;
        using Xml=region::replacements::XmlColumns;
        auto enter=reinterpret_cast<decltype(Xml::enter)>(image+0x8c250);
        auto read=reinterpret_cast<void(*)(Header*,void*,const Header*)>(
            image+(inherited.steam_?0x2363130:0x235f780));
        auto assign=reinterpret_cast<void(*)(Header*,const uint32_t*,const uint32_t*)>(
            image+(inherited.steam_?0x20a9d50:0x20a63a0));
        region::PoolCursor cursor(reader);
        auto next=inherited;
        if(enter(reader,"PredefinedCityNames",0)){
            for(size_t n=0;n<rows_.size();++n){
                char key[16]{};
                if(!candidates.name(n,key))return false;
                if(!enter(reader,key,0))continue;
                // InheritedIndex refers to the source even when Names
                // clears the destination before reading the first Item.
                const auto& prior=*inherited.rows_[n];
                auto first=prior.data();
                auto last=prior.empty()?first:first+prior.size();
                Header source{first,last,last};
                struct Temporary {
                    Header row{};
                    void (*release)(Header*);
                    ~Temporary(){release(&row);}
                } temp{{},reinterpret_cast<void(*)(Header*)>(image+0x94e00)};
                if(!prior.empty())assign(&temp.row,first,last);
                read(&temp.row,reader,&source);
                if(!Xml::leave(reader))return false;
                next.rows_[n]=copy(temp.row);
            }
            if(!Xml::leave(reader))return false;
        }
        if(!cursor.restored())return false;
        *this=std::move(next);
        return true;
    }
};
using CityNameCatalog=ParticipantCatalog<CityNames>;

// One scope per native region initialization. Hold one snapshot until
// the last append and shuffle have returned, including recursive calls.
template<class Source>
class CityAssignmentScope {
public:
    struct Row { const uint32_t *first,*last; uint16_t participant; };
    static_assert(offsetof(Row,participant)==16 && sizeof(Row)==24);
private:
    inline static thread_local CityAssignmentScope* active_{};
    CityAssignmentScope* previous_;
    const Source* catalog_;
    const void* property_{};
    CityNames snapshot_;
    Row row_{};
public:
    // A nested foreign loader must mask the outer assignment as well.
    explicit CityAssignmentScope(const Source* catalog) noexcept
        :previous_(active_),catalog_(catalog) { active_=this; }
    explicit CityAssignmentScope(const Source& catalog) noexcept :CityAssignmentScope(&catalog) {}
    ~CityAssignmentScope(){ active_=previous_; }
    CityAssignmentScope(const CityAssignmentScope&)=delete;
    CityAssignmentScope& operator=(const CityAssignmentScope&)=delete;

    static const Row* next(const void* property,unsigned start) noexcept {
        auto pass=active_;
        if(!pass || !pass->catalog_ || !property || start<169 || start>191)return nullptr;
        if(start==169){
            if(pass->property_ || !pass->catalog_->snapshot(property,pass->snapshot_))return nullptr;
            pass->property_=property;
            ++start;
        }
        if(pass->property_!=property)return nullptr;
        for(;start<=191;++start){
            auto id=static_cast<uint16_t>(start);
            auto names=pass->snapshot_.names(id);
            if(!names || names->empty())continue;
            pass->row_={names->data(),names->data()+names->size(),id};
            return &pass->row_;
        }
        return nullptr;
    }
};
using CityAssignment=CityAssignmentScope<CityNameCatalog>;

// The original set at owner+158h stores DWORDs by value. Finish the
// stock lists before appending extras. Release the lock before insertion.
template<class Source>
inline bool collectCityNames(const Source& catalog,const void* property,void* set,
                             void* (*insert)(void*,void*,const uint32_t*)) {
    CityNames snapshot;
    if(!set || !insert || !catalog.snapshot(property,snapshot))return false;
    for(unsigned n=0;n<candidates.count;++n){
        auto row=snapshot.names(static_cast<uint16_t>(candidates.firstOrdinal+n));
        if(!row)return false;
        for(const auto& id:*row){
            alignas(8) unsigned char result[16]{};
            insert(set,result,&id);
        }
    }
    return true;
}
}
