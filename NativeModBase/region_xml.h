#pragma once
#include "region_names.h"
#include "layouts/offsets.h"

namespace nmb::region::xml {
using Reader=unsigned char(*)(void*,void*);
struct Field {
    uint32_t reader,afterParse;
    size_t mask;
};
struct Choice {
    uint32_t reader,after;
    size_t offset;
    bool viaParser{};
};
struct Layout {
    uint32_t parse,compare;
    Field fields[3];
    uint32_t text;
    Choice choices[8];
};
inline constexpr Layout ubisoft{0x213a950,0x50c20,{
    {0x2061cb0,0x20625f9,anno1800::game::RegionAnimalBase::autoSpawnRegions.offset},
    {0x20775a0,0x2078663,anno1800::game::RegionBuilding::associatedRegions.offset},
    {0x22e1280,0x22e2611,anno1800::game::RegionNewspaperBalancing::activeInRegion.offset}
},0x77b40,{
    {0x2361620,0x23616ca,anno1800::game::RegionAsset::regionId.offset},
    {0x22a9ce0,0x22aa6c4,anno1800::game::RegionMapTemplate::templateRegion.offset,true},
    {0x22a8900,0x22a8f98,anno1800::game::RegionMapGeneratorInput::setRegion.offset},
    {0x232c0c0,0x232c614,anno1800::game::RegionPopulationGroup::regional.offset},
    {0x23030c0,0x230313f,anno1800::game::RegionGoodFilterRow::region.offset},
    {0x217ba40,0x217baac,anno1800::game::RegionCrafterRow::region.offset},
    {0x2186f70,0x2186fda,anno1800::game::RegionMonumentRow::region.offset},
    {0x23340d0,0x233412d,anno1800::game::RegionProductionRow::regionType.offset}
}};
inline constexpr Layout steam{0x213e300,0x50c20,{
    {0x2065660,0x2065fa9,anno1800::game::RegionAnimalBase::autoSpawnRegions.offset},
    {0x207af50,0x207c013,anno1800::game::RegionBuilding::associatedRegions.offset},
    {0x22e4c30,0x22e5fc1,anno1800::game::RegionNewspaperBalancing::activeInRegion.offset}
},0x77b40,{
    {0x2364fd0,0x236507a,anno1800::game::RegionAsset::regionId.offset},
    {0x22ad690,0x22ae074,anno1800::game::RegionMapTemplate::templateRegion.offset,true},
    {0x22ac2b0,0x22ac948,anno1800::game::RegionMapGeneratorInput::setRegion.offset},
    {0x232fa70,0x232ffc4,anno1800::game::RegionPopulationGroup::regional.offset},
    {0x2306a70,0x2306aef,anno1800::game::RegionGoodFilterRow::region.offset},
    {0x217f3f0,0x217f45c,anno1800::game::RegionCrafterRow::region.offset},
    {0x218a920,0x218a98a,anno1800::game::RegionMonumentRow::region.offset},
    {0x2337a80,0x2337add,anno1800::game::RegionProductionRow::regionType.offset}
}};

struct TokenMask { uint32_t reader,split,first,next; };
inline constexpr TokenMask thirdPartyUbisoft{0x20fc9a0,0x506f0,0x20fca4a,0x20fcb8c};
inline constexpr TokenMask thirdPartySteam{0x2100350,0x506f0,0x21003fa,0x210053c};
inline constexpr TokenMask productUbisoft{0x2334b10,0x506f0,0x2334f0f,0x233506f};
inline constexpr TokenMask productSteam{0x23384c0,0x506f0,0x23388bf,0x2338a1f};
inline constexpr TokenMask randomIslandUbisoft{0x2354a00,0x506f0,0x2354ad9,0x2354c27};
inline constexpr TokenMask randomIslandSteam{0x23583b0,0x506f0,0x2358489,0x23585d7};
inline constexpr TokenMask resourceSetConditionUbisoft{0x236dd10,0x506f0,0x236ddb7,0x236defe};
inline constexpr TokenMask resourceSetConditionSteam{0x23716c0,0x506f0,0x2371767,0x23718ae};
inline constexpr TokenMask objectPoolUbisoft{0x230f260,0x506f0,0x230f302,0x230f43e};
inline constexpr TokenMask objectPoolSteam{0x2312c10,0x506f0,0x2312cb2,0x2312dee};
inline constexpr TokenMask limitUbisoft{0x217f4f0,0x506f0,0x217f579,0x217f6ae};
inline constexpr TokenMask limitSteam{0x2182ea0,0x506f0,0x2182f29,0x218305e};

// The original reader owns presence, reset, inheritance and tokenization.
// Only its own failed lookup may contribute an additional membership bit.
// Never pass a high ordinal into the game's eight-element bounds check.
class Capture {
    inline static thread_local Capture* current_{};
    Capture* prior_;
    const RegionTable& names_;
    const void* after_;
    const void* next_{};
    uint32_t bits_{};
    enum class Kind {Mask,Region,Template};
    Kind kind_{Kind::Mask};
    uint16_t ordinal_{UINT16_MAX};

    void lookup(const RegionTable::Conversion& game,const void* token) {
        const auto error=GetLastError();
        for (uint32_t i=0;i<names_.count && i<names_.rows.size();++i) {
            if (!game.compare(token,names_.rows[i].name)) {
                if (kind_==Kind::Mask) bits_|=uint32_t{1}<<(8+i);
                else ordinal_=static_cast<uint16_t>(8+i);
                break;
            }
        }
        SetLastError(error);
    }
    Capture(const RegionTable& names,const void* after) noexcept
        :prior_(current_),names_(names),after_(after) { current_=this; }
    ~Capture(){ current_=prior_; }
    Capture(const Capture&)=delete;
public:
    using Valid=bool(*)(const RegionTable&) noexcept;
    static uint16_t parse(const RegionTable::Conversion& game,const void* caller,
                          const void* token,uint16_t fallback) {
        const auto result=game.parse(token,fallback);
        auto* frame=current_;
        if (frame && caller==frame->after_ &&
            ((frame->kind_==Kind::Mask && result==UINT16_MAX && fallback==UINT16_MAX) ||
             (frame->kind_==Kind::Template && result==fallback)))
            frame->lookup(game,token);
        return result;
    }

    // These token readers inline the eight-name comparison. Borrow each
    // splitter result before the reader moves or destroys the string.
    static void token(const RegionTable::Conversion& game,const void* caller,const void* value) {
        auto frame=current_;
        if (frame && frame->next_ && (caller==frame->after_ || caller==frame->next_))
            frame->lookup(game,value);
    }
    template<class Invoke>
    static void limit(const RegionTable& names,const unsigned char* image,
                      const TokenMask& field,uint32_t& mask,Invoke invoke,Valid valid=nullptr) {
        Capture scope(names,image+field.first);
        scope.next_=image+field.next;
        invoke();
        if (scope.bits_ && (!valid || valid(names))) mask|=scope.bits_;
    }

    static unsigned char tokenMask(const RegionTable& names,const unsigned char* image,
              const TokenMask& field,size_t offset,Reader original,void* property,void* reader,Valid valid=nullptr) {
        Capture scope(names,image+field.first);
        scope.next_=image+field.next;
        return scope.readMask(original,property,reader,offset,valid);
    }

    // RegionID uses an inlined search, unlike TemplateRegion. Observe
    // the borrowed string immediately after the matching XML getter.
    static void regionText(const RegionTable::Conversion& game,const void* caller,const void* text) {
        auto* frame=current_;
        if (frame && frame->kind_==Kind::Region && caller==frame->after_) frame->lookup(game,text);
    }
    // Property readers return AL. Row readers have no result and the
    // production row also takes a parent. Keep each original call typed.
    template<class Invoke>
    static unsigned char choice(const RegionTable& names,const unsigned char* image,
                                const Choice& field,void* property,Invoke invoke,Valid valid=nullptr) {
        Capture scope(names,image+field.after);
        scope.kind_=field.viaParser?Kind::Template:Kind::Region;
        const unsigned char result=invoke();
        if (result && scope.ordinal_!=UINT16_MAX && (!valid || valid(names)))
            memcpy(static_cast<unsigned char*>(property)+field.offset,&scope.ordinal_,sizeof scope.ordinal_);
        return result;
    }

    // The caller pins an immutable registration snapshot across this call.
    static unsigned char read(const RegionTable& names,const unsigned char* image,
                              const Field& field,Reader original,void* property,void* reader,Valid valid=nullptr) {
        Capture scope(names,image+field.afterParse);
        return scope.readMask(original,property,reader,field.mask,valid);
    }
private:
    unsigned char readMask(Reader original,void* property,void* reader,size_t offset,Valid valid=nullptr) const {
        const auto result=original(property,reader);
        if (result && bits_ && (!valid || valid(names_))) {
            auto* target=static_cast<unsigned char*>(property)+offset;
            uint32_t mask{};
            memcpy(&mask,target,sizeof mask);
            mask|=bits_;
            memcpy(target,&mask,sizeof mask);
        }
        return result;
    }
};
}
