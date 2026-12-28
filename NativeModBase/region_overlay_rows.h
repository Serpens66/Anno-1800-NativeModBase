#pragma once
#include "region_filter_xml.h"
#include <atomic>

namespace nmb::region::overlay {
// The property, FactorySelection default and CurrentTargetHighlight
// default have different bases. Key the filter by its eight inline DWORDs
// in each case. PathTexture immediately follows them and remains native.
struct Seed {
    const unsigned char* factory;
    uint32_t common;
    std::array<uint32_t,32> targetRows,factoryRows;
};
class Catalog final {
    using Byte=unsigned char;
    using Fields=anno1800::game::RegionStreetOverlayFeature;
    using Xml=replacements::XmlColumns;
    static constexpr size_t offset=Fields::regionPathColors.offset;
    static_assert(offset+8*sizeof(uint32_t)==Fields::pathTexture.offset);

    filters::Catalog<false> colors_;
    const Byte *target_,*factory_,*common_;
    std::atomic<bool> hasDefaults_{false};
    decltype(Xml::enter) enter_;

    template<class T>
    static T* colors(T* property) { return property?property+offset:nullptr; }

    bool readTarget(const Byte* dest,const Byte* parent,Byte* input) {
        colors_.reset(dest,parent);
        if (!enter_(input,"CurrentTargetHighlight",0)) return true;
        colors_.decode(dest,parent,input);
        return Xml::leave(input);
    }
public:
    Catalog(Byte* image,bool steam,const RegionTable& names)
        :colors_(image,steam,names,0,"RegionPathColors","PathColor",steam?0x6423f20:0x641ecf0),
         target_(image+(steam?0x6423f40:0x641ed10)),
         factory_(image+(steam?0x6424008:0x641edd8)),
         common_(image+(steam?0x6423f20:0x641ecf0)),
         enter_(reinterpret_cast<decltype(enter_)>(image+0x8c250)) {}

    std::optional<Seed> snapshot() const {
        auto target=colors_.snapshot(target_);
        auto factory=colors_.snapshot(factory_);
        if (!target || !factory) return {};
        uint32_t scalar{};
        memcpy(&scalar,common_,sizeof scalar);
        return Seed{factory_,scalar,*target,*factory};
    }
    // The game can keep static defaults without reading them again.
    // Never carry over asset rows or a different image's defaults.
    void restore(const Seed& seed) {
        if (seed.factory!=factory_ || memcmp(common_,&seed.common,4) ||
            memcmp(target_,seed.targetRows.data(),32) || memcmp(factory_,seed.factoryRows.data(),32)) return;
        colors_.restore(target_,seed.targetRows);
        colors_.restore(factory_,seed.factoryRows);
        hasDefaults_.store(true);
    }

    // Called before the native FactorySelection default reader. Do not
    // use a previous factory table if the refresh never completes.
    void resetDefaults(bool keepTarget=false) {
        if (!keepTarget) colors_.retire(target_);
        hasDefaults_.store(true);
        colors_.retire(factory_);
    }
    // Private cursor at FactorySelection after the native read. Its inner
    // ContainerValues/RegionPathColors/PathColor scalar is already applied.
    void defaults(Byte* input) try {
        PoolCursor cursor(input);
        bool refreshed=false;
        if (enter_(input,"ContainerValues",0)) {
            if (enter_(input,"CurrentTargetHighlight",0)) {
                refreshed=true;
                colors_.reset(target_,nullptr);
                colors_.decode(target_,nullptr,input);
                if (!Xml::leave(input)) return resetDefaults();
            }
            if (!Xml::leave(input)) return resetDefaults();
        }
        // An omitted target keeps its previous defaults within this pass.
        if (!refreshed && !colors_.get(target_,8)) colors_.reset(target_,nullptr);
        if (!readTarget(factory_,target_,input) || !cursor.restored())
            return resetDefaults();
        hasDefaults_.store(true);
    } catch (const std::bad_alloc&) {
        resetDefaults();
    }

    void reset(const Byte* p,const Byte* parent) {
        // With no parent the native reset changes only CostColorGradient.
        if (parent) colors_.reset(colors(p),colors(parent));
    }
    void decode(const Byte* p,const Byte* parent,Byte* input) {
        PoolCursor cursor(input);
        auto dest=colors(p);
        auto source=parent?colors(parent):(hasDefaults_.load()?factory_:nullptr);
        // A complete read copies FactorySelection even when XML omits it.
        if (!enter_(input,"FactorySelection",0)) {
            colors_.reset(dest,source);
            return;
        }
        if (!readTarget(dest,source,input) || !Xml::leave(input) || !cursor.restored())
            colors_.retire(dest);
    }
    void retire(const Byte* p) { colors_.retire(colors(p)); }
    std::optional<uint32_t> get(const Byte* p,unsigned ordinal) const {
        return colors_.get(colors(p),ordinal);
    }
    template<class Invoke>
    Byte* clone(Byte* p,void* owner,Invoke invoke) {
        Byte* result{};
        colors_.clone(colors(p),owner,[&](Byte*,void* asset) {
            result=invoke(p,asset);
            return colors(result);
        });
        return result;
    }
};
}
