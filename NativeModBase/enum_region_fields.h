#pragma once
#include "enum_cache_scheduler.h"
#include "region_xml.h"
#include "free_area_loader.h"

namespace nmb::enum_sources::regional_fields {
using Guard=item_allocation::HookCheck;
using Phase=Guard::Phase;
using namespace region::xml;
inline Reader original[10]{};
using Row=void(*)(void*,void*);
using Product=void(*)(void*,void*,const void*);
inline Row rows[3]{},limitRow{},objectPoolRow{};
inline Product product{};
inline region::RegionTable::Conversion game{};
inline const region::RegionTable* current() noexcept {
    auto error=GetLastError();
    auto names=region::RewardPass::Load::regions(scheduler::propertyOwner());
    SetLastError(error);
    return names;
}
inline bool valid(const region::RegionTable& names) noexcept {return current()==&names;}
inline uint16_t parse(const void* token,uint16_t fallback) {
    return Capture::parse(game,_ReturnAddress(),token,fallback);
}
inline const region::RegionTable& tableForReader() noexcept {
    auto names=current();
    // Even a foreign nested call must mask the outer capture at the same PC.
    static constexpr region::RegionTable empty{};
    return names?*names:empty;
}
template<unsigned I>
Byte read(void* property,void* reader) {
    const auto& layout=scheduler::steam?steam:ubisoft;
    const auto& table=tableForReader();
    if constexpr (I==6)
        return Capture::tokenMask(table,scheduler::base,scheduler::steam?thirdPartySteam:thirdPartyUbisoft,
                                  anno1800::game::RegionThirdParty::allowedRegions.offset,original[I],property,reader,valid);
    else if constexpr (I==7)
        return Capture::tokenMask(table,scheduler::base,scheduler::steam?productSteam:productUbisoft,
                                  anno1800::game::RegionProduct::associatedRegion.offset,original[I],property,reader,valid);
#ifdef NMB_ENUM_REGION_TRIAL
    else if constexpr (I==8)
        return Capture::tokenMask(table,scheduler::base,scheduler::steam?randomIslandSteam:randomIslandUbisoft,
                                  anno1800::game::RegionRandomIsland::islandRegion.offset,original[I],property,reader,valid);
    else if constexpr (I==9)
        return Capture::tokenMask(table,scheduler::base,scheduler::steam?resourceSetConditionSteam:resourceSetConditionUbisoft,
                                  anno1800::game::RegionResourceSetCondition::allowedRegion.offset,original[I],property,reader,valid);
#endif
    else if constexpr (I>=3)
        return Capture::choice(table,scheduler::base,layout.choices[I-2],property,
                               [&]{return original[I](property,reader);},valid);
    else return Capture::read(table,scheduler::base,layout.fields[I],original[I],property,reader,valid);
}

// Row readers do not return a success byte. The production reader alone
// consumes the inherited row in R8, including for non-region fields.
template<unsigned I>
void row(void* property,void* reader) {
    const auto& layout=scheduler::steam?steam:ubisoft;
    Capture::choice(tableForReader(),scheduler::base,layout.choices[I+4],property,
                    [&]{rows[I](property,reader);return Byte{1};},valid);
}
inline void production(void* property,void* reader,const void* parent) {
    const auto& layout=scheduler::steam?steam:ubisoft;
    Capture::choice(tableForReader(),scheduler::base,layout.choices[7],property,
                    [&]{product(property,reader,parent);return Byte{1};},valid);
}
inline void limits(void* property,void* reader) {
    // The limit mask occupies the first DWORD of each 1Ch row.
    Capture::limit(tableForReader(),scheduler::base,scheduler::steam?limitSteam:limitUbisoft,
                   *static_cast<uint32_t*>(property),[&]{limitRow(property,reader);},valid);
}

#ifdef NMB_ENUM_REGION_TRIAL
inline void objectPool(void* property,void* reader) {
    // Default and vector rows already contain the GUID and inherited mask.
    // The reader reuses the saved R8 slot as its token cursor, not a parent.
    auto* mask=static_cast<Byte*>(property)+anno1800::game::RegionObjectPoolRow::region.offset;
    Capture::limit(tableForReader(),scheduler::base,scheduler::steam?objectPoolSteam:objectPoolUbisoft,
                   *reinterpret_cast<uint32_t*>(mask),[&]{objectPoolRow(property,reader);},valid);
}
#endif

inline Byte regionId(Byte* property,Byte* reader,free_area::TreeLoader::Reader next) {
    const auto& layout=scheduler::steam?steam:ubisoft;
    return Capture::choice(tableForReader(),scheduler::base,layout.choices[0],property,
                           [&]{return next(property,reader);},valid);
}

struct Group {
#ifdef NMB_ENUM_REGION_TRIAL
    static constexpr size_t count=18;
#else
    static constexpr size_t count=14;
#endif
    std::array<HookSpec,count> specs{};
    const char* hashes[count]{};
    Group(Byte* imageBase,bool isSteam) {
        const auto& layout=isSteam?steam:ubisoft;
        game.compare=reinterpret_cast<decltype(game.compare)>(imageBase+layout.compare);
        auto add=[&]<class F>(unsigned i,const char* name,unsigned rva,size_t length,
                              const char* u,const char* s,F detour,F& slot) {
            specs[i]={name,imageBase+rva,reinterpret_cast<void*>(detour),reinterpret_cast<void**>(&slot),5,length};
            hashes[i]=isSteam?s:u;
        };
        add(0,"enum.region.autospawn",layout.fields[0].reader,0xc60,
            "afba3e4afea93091f2a004a57fb90cadddf75420b8b7ce36709ddcd4b5a066d7",
            "069f1141eb67fbed8c362685cc740a0fcd4d1358bd631f280bf144b7c4fdc031",read<0>,original[0]);
        add(1,"enum.region.associated",layout.fields[1].reader,0x1a3d,
            "49451fc9cc3a9ade4b1ae8f5be9b25c926f1c04960e61f86195c676b40f77cbb",
            "5af1c44efa15a38a044b4f62a3b1c2957247210de8702a20743bf643c99e3496",read<1>,original[1]);
        add(2,"enum.region.active",layout.fields[2].reader,0x150d,
            "986e819cdb8a051ccc3b0e03e6fb162b32b2a756e83cf3dcdba582394d4fe474",
            "e747cd5b0f7c6fdb5bdbe0dc035bbaa1e156bd0be57ca5c57b75bd6658801558",read<2>,original[2]);
        add(3,"enum.region.template",layout.choices[1].reader,0xcc5,
            "fa4faa8407c9d50b9ee21715649e43a2c0d23752dec29d8eb8e3e2f7dbd7478a",
            "53d82472a8341117b96aae76ee728269ae1de376c129bdb113cf04c1e5563e8a",read<3>,original[3]);
        add(4,"enum.region.parse",layout.parse,0xa7,
            "7c711b305772a593c54a9983956c6f4beb98032bbfa432983a7a7c904a9ddc0c",
            "140c900a3e5fe2327b7915e00b47fafbb5a2b490d67b3cb3bcff29527b2a9214",parse,game.parse);
        add(5,"enum.region.set",layout.choices[2].reader,0xe7f,
            "19908925370fd6b08427699940553db23a9986754515d9f8c73d41755dd0825b",
            "1313c851db8f814514acc681453cb6407c9cf623c7eb4c39cda9e0517623c6e9",read<4>,original[4]);
        add(6,"enum.region.regional",layout.choices[3].reader,0x6c6,
            "a2174684e85430ae9b423f35aa831debe5f16316f03aa504733196155309b0c8",
            "70565d2b2b56c9362098ec1250c81babc211e68c2b6d0e1aba9d08a527820ee5",read<5>,original[5]);
        add(7,"enum.region.good",layout.choices[4].reader,0x205,
            "ce6643da66086150bfe7da5b928570ba69f562a4991523bcf2b7865196a278db",
            "412a81c79010613091c831018e198dd177df8dcb37e67822213bb535795a8369",row<0>,rows[0]);
        add(8,"enum.region.crafter",layout.choices[5].reader,0x363,
            "dc0ff6342104d9721cb313a1bc1f4dae15b128626d409feb092f487daf2622fc",
            "39890fae51c92e69cf9210a441ba5884295d79238040cda80c75440592e1dad7",row<1>,rows[1]);
        add(9,"enum.region.monument",layout.choices[6].reader,0x4da,
            "cc0152fed2c53e3f78ebb9218781b86fdd1561f20b14cd3b8aa949608fa68e89",
            "3fb62d7fd0d3e719ef3a97bfa0bd154c091e10dcde60330e8627e5bf0719f545",row<2>,rows[2]);
        add(10,"enum.region.production",layout.choices[7].reader,0x689,
            "e2244ad5521f3cfb62e4d02b046ea9ce4d24e955ab397c9ff863de1a68ddf30d",
            "cfd92bccaefd5d92af2a82416f08270c61617598e0c4849158c845fd092a2e99",production,product);
        add(11,"enum.region.allowed",(isSteam?thirdPartySteam:thirdPartyUbisoft).reader,0xa45,
            "60c2756db8e3c91eb6af18d93e78a5b3caf5a69cc32c1e8dc60d93086669b746",
            "39f8f862c16ed0a76ef8d4db5a97f35ce90226a4e415ffb225b0c7b6d9686f4d",read<6>,original[6]);
        add(12,"enum.region.limits",(isSteam?limitSteam:limitUbisoft).reader,0x3d8,
            "0032efa00f8ab06e9166f1b429c9a1bb5cfb350d61da0dfabf21942fc6293199",
            "a2ff957c24cb2061fbc6b19d89bfbed70e752d92c25e3e56535563fe976944d2",limits,limitRow);
#ifdef NMB_ENUM_REGION_TRIAL
        add(13,"enum.region.product",(isSteam?productSteam:productUbisoft).reader,0xf22,
            "5d803137641e35fd940e3a78833b84d3fff620606bac776abd6f09c62e5a37f1",
            "cc22998ad9edf81cfb582a777bd473a50c51d5a50b8e514ca127fce029fcca23",read<7>,original[7]);
        add(14,"enum.region.randomIsland",(isSteam?randomIslandSteam:randomIslandUbisoft).reader,0xf28,
            "f7629f0ee3e71ce09b39d84c0d814ae34ae819e7b62a1cd2b7198a586f9d616b",
            "5e38e86cf3b9f198f5029dac4bc6fa9eb446ba8ceeaa9472831c855202277833",read<8>,original[8]);
        add(15,"enum.region.resourceSetCondition",(isSteam?resourceSetConditionSteam:resourceSetConditionUbisoft).reader,0xe97,
            "8f7955a005b1b5809f625ee8e370adbbf78868b353e2c8a37af66193e8068304",
            "3f6ea0701d3d604bd38292560479f41b27ad236b58b45bf68f6d42f6272cbfc9",read<9>,original[9]);
        add(16,"enum.region.objectPool",(isSteam?objectPoolSteam:objectPoolUbisoft).reader,0x37c,
            "c57543d2322cf7e120f43cce723272f9db98358b5bff75ce523d372f762a67a1",
            "f43efb756b564961dd33a9b6b788830461c3bb174c078711158a2c8f2bf4d409",objectPool,objectPoolRow);
#endif
        specs.back()=free_area::TreeLoader::readerSpec<regionId>(imageBase,isSteam);
        hashes[count-1]=isSteam?"37dfcb51591d800fe9e9c3ff2c20f3a34f0d799b3ae3c6a3a5d42b055f3b9cb4":
                           "31718819f9056c801b176a7560a60ea7a51003c6a5364f27f717c2a6acec7101";
    }
    bool owns(const void* target) const noexcept {
        for (auto& spec:specs) if (spec.target==target) return true;
        return false;
    }
    bool verify(const HookRegistry& registry,Phase phase) const {
        if (!Guard::available(registry,specs,nullptr,false)) return false;
        Byte code[0x2e6c];
        for (size_t i=0;i<specs.size();++i) {
            auto& spec=specs[i];
            if (!Guard::verify(spec,code,spec.guarded_after,hashes[i],phase)) return false;
            if (phase==Phase::Original) continue;
            if (std::none_of(registry.hooks().begin(),registry.hooks().end(),[&](const HookSpec& h){
                return h.target==spec.target && h.detour==spec.detour && h.original==spec.original &&
                    h.guarded_before==spec.guarded_before && h.guarded_after==spec.guarded_after && !strcmp(h.id,spec.id);
            })) return false;
        }
        return true;
    }
    bool prepare(HookRegistry& staged) const {
        if (!verify(staged,Phase::Original)) return false;
        // Trees may already own the combined entry. Only that exact
        // descriptor is shareable, regardless of registration order.
        const auto& shared=specs.back();
        bool existing=false;
        for (const auto& h:staged.hooks()) if (owns(h.target)) {
            if (h.target!=shared.target || strcmp(h.id,shared.id)) return false;
            existing=true;
        }
        auto before=staged.hooks().size();
        // HookRegistry also compares detour, trampoline slot and both guards.
        for (auto& spec:specs) if (!staged.require(spec)) return false;
        return staged.hooks().size()+size_t(existing)==before+specs.size();
    }
};
}
