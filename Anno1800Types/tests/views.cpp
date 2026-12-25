#include <Anno1800Types/catalog.h>
#include <array>
#include <utility>
using namespace anno1800;
struct Fixture;
using Word = Field<Fixture,std::uint32_t>;

template<class V, class = void> constexpr bool writable = false;
template<class V> constexpr bool writable<V, std::void_t<decltype(
    std::declval<V>().write(std::declval<Word>(), std::uint32_t{}))>> = true;
static_assert(!writable<View<Fixture,false>> && writable<View<Fixture,true>>);

#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (false)
template<class Owner,class Value=std::uint32_t,class F>
int regionField(F field,size_t offset) {
    std::array<unsigned char,Owner::layout.extent+2> data{};
    CHECK(field.offset==offset && Owner::layout.extent>=offset+sizeof(Value));
    for(auto hash:{profiles::ubisoft34203,profiles::steam34201}) {
        data.fill(0x5a);
        auto writer=Owner::layout.edit(data.data()+1,hash);
        auto view=Owner::layout.inspect(data.data()+1,hash);
        constexpr auto value=static_cast<Value>(0x80000101u);
        CHECK(writer && writer->write(field,value));
        CHECK(view && view->read(field)==value);
        CHECK(data[offset]==0x5a && data[offset+1+sizeof(Value)]==0x5a);
    }
    CHECK(!Owner::layout.inspect(data.data(),"unsupported"));
    CHECK(!Owner::layout.edit(data.data(),"unsupported"));
    return 0;
}
int main() {
    CHECK((!regionField<catalog::RegionAsset,std::uint16_t>(catalog::RegionAsset::regionId,0x18)));
    CHECK((!regionField<catalog::RegionMapTemplate,std::uint16_t>(catalog::RegionMapTemplate::templateRegion,0x42)));
    CHECK((!regionField<catalog::RegionMapGeneratorInput,std::uint16_t>(catalog::RegionMapGeneratorInput::setRegion,0x1a)));
    CHECK((!regionField<catalog::RegionPopulationGroup,std::uint16_t>(catalog::RegionPopulationGroup::regional,0x28)));
    CHECK((!regionField<catalog::RegionGoodFilterRow,std::uint16_t>(catalog::RegionGoodFilterRow::region,0x8)));
    CHECK((!regionField<catalog::RegionCrafterRow,std::uint16_t>(catalog::RegionCrafterRow::region,0x4)));
    CHECK((!regionField<catalog::RegionMonumentRow,std::uint16_t>(catalog::RegionMonumentRow::region,0x4)));
    CHECK((!regionField<catalog::RegionProductionRow,std::uint16_t>(catalog::RegionProductionRow::regionType,0x0)));
    CHECK(!regionField<catalog::RegionAnimalBase>(catalog::RegionAnimalBase::autoSpawnRegions,0x30));
    CHECK(!regionField<catalog::RegionBuilding>(catalog::RegionBuilding::associatedRegions,0x70));
    CHECK(!regionField<catalog::RegionNewspaperBalancing>(catalog::RegionNewspaperBalancing::activeInRegion,0x178));
    CHECK((!regionField<catalog::RegionBuildingRegistryTable,std::uintptr_t>(catalog::RegionBuildingRegistryTable::enumerate,0x28)));
    CHECK((!regionField<catalog::RegionBuildingRange,std::uintptr_t>(catalog::RegionBuildingRange::first,0x0)));
    CHECK((!regionField<catalog::RegionBuildingRange,std::uintptr_t>(catalog::RegionBuildingRange::last,0x8)));
    CHECK((!regionField<catalog::RegionBuildingStandard,std::uint32_t>(catalog::RegionBuildingStandard::guid,0x10)));
    CHECK((!regionField<catalog::RegionBuildingFilter,std::uint32_t>(catalog::RegionBuildingFilter::key,0x50)));
    CHECK((!regionField<catalog::RegionBuildingFilter,std::uint8_t>(catalog::RegionBuildingFilter::tag,0x5C)));
    CHECK((!regionField<catalog::RegionBuildingFilter,std::uint8_t>(catalog::RegionBuildingFilter::flag4,0x5D)));
    CHECK((!regionField<catalog::RegionBuildingFilter,std::uint8_t>(catalog::RegionBuildingFilter::excluded,0x5E)));
    CHECK((!regionField<catalog::RegionBuildingFilter,std::uint8_t>(catalog::RegionBuildingFilter::flag6,0x62)));
    CHECK((!regionField<catalog::RegionBuildingFilter,std::uint8_t>(catalog::RegionBuildingFilter::flag7,0x63)));
    CHECK((!regionField<catalog::RegionBuildingFilter,std::uint8_t>(catalog::RegionBuildingFilter::flag5,0x69)));
    CHECK((!regionField<catalog::RegionBuildingCriteria,std::uint8_t>(catalog::RegionBuildingCriteria::key,0x20)));
    CHECK((!regionField<catalog::RegionBuildingCriteria,std::uint8_t>(catalog::RegionBuildingCriteria::firstPair,0x34)));
    CHECK((!regionField<catalog::RegionBuildingCriteria,std::uint8_t>(catalog::RegionBuildingCriteria::secondPair,0x35)));
    CHECK((!regionField<catalog::RegionBuildingList,std::uintptr_t>(catalog::RegionBuildingList::first,0x0)));
    CHECK((!regionField<catalog::RegionBuildingList,std::uintptr_t>(catalog::RegionBuildingList::last,0x8)));
    CHECK((!regionField<catalog::RegionBuildingList,std::uintptr_t>(catalog::RegionBuildingList::limit,0x10)));
    CHECK((!regionField<catalog::RegionBuildingEntry,std::uint32_t>(catalog::RegionBuildingEntry::guid,0x0)));
    CHECK((!regionField<catalog::RegionBuildingEntry,std::uintptr_t>(catalog::RegionBuildingEntry::filter,0x8)));
    static_assert(catalog::MetaGameLoader::teardown.offset==0xc8);
    using Dict = catalog::FileDbDictionary;
    static_assert(Dict::nextId.offset==0x90 && Dict::layout.extent==0x92);
    std::array<unsigned char,Dict::layout.extent+1> dictionary{};
    dictionary[0x8f]=17;
    dictionary[0x92]=23;
    for (auto hash : {profiles::ubisoft34203,profiles::steam34201}) {
        auto writer=Dict::layout.edit(dictionary.data(),hash);
        CHECK(writer && writer->write(Dict::nextId,std::uint16_t{0xfffe}));
        auto reader=Dict::layout.inspect(dictionary.data(),hash);
        CHECK(reader && reader->read(Dict::nextId)==0xfffe);
        CHECK(dictionary[0x8f]==17 && dictionary[0x92]==23);
    }
    CHECK(!Dict::layout.inspect(dictionary.data(),"unsupported"));
    CHECK(!Dict::layout.edit(dictionary.data(),"unsupported"));
    CHECK(!catalog::steam34201::FileDbDictionary::layout.inspect(dictionary.data(),profiles::ubisoft34203));
    using Source = catalog::LoaderModSource;
    static_assert(Source::pathWide.offset==0x48 && Source::idUtf8.offset==0xd8 && Source::layout.extent==0x1f0);
    std::array<unsigned char,Source::layout.extent> source{};
    source[0x48]=42;
    source[0xd8]=11;
    source[0x1d0]=21;
    source[0x68]=3;
    for (auto hash : {profiles::ubisoft34203,profiles::steam34201}) {
        auto view=Source::layout.inspect(source.data(),hash);
        CHECK(view && view->read(Source::pathWide)->at(0)==std::byte{42}
            && view->read(Source::idUtf8)->at(0)==std::byte{11}
            && view->read(Source::subPathWide)->at(0)==std::byte{21}
            && view->read(Source::provider)==3u);
    }
    CHECK(!Source::layout.inspect(source.data(),"unsupported"));
    using Tree = catalog::CombatWaterTree;
    static_assert(Tree::stride.offset==0x8c && Tree::layout.extent==0x90);
    static_assert(catalog::CombatWaterLayer::kind.offset==0x39);
    static_assert(catalog::CombatWaterManager::initialized.offset==0x238);
    std::array<unsigned char,Tree::layout.extent> water{};
    water[0x8c]=4;
    for (auto hash : {profiles::ubisoft34203,profiles::steam34201}) {
        auto tree=Tree::layout.inspect(water.data(),hash);
        CHECK(tree && tree->read(Tree::stride)==4u);
    }
    CHECK(!catalog::steam34201::CombatWaterTree::layout.inspect(water.data(),profiles::ubisoft34203));
    using Object = catalog::ubisoft34203::GameObject;
    using SteamObject = catalog::steam34201::GameObject;
    using Clock = catalog::ubisoft34203::GameClock;
    static_assert(!std::is_same_v<Object,SteamObject>);
    static_assert(Object::guid.offset==8 && Object::identity.offset==0x28);
    std::array<unsigned char,Object::layout.extent> objectBytes{};
    using Shared = catalog::GameObject;
    static_assert(!std::is_same_v<Shared, Object> && !std::is_same_v<Shared, SteamObject>);
    static_assert(Shared::layout.extent == Object::layout.extent);
    for (const char* hash : {profiles::ubisoft34203, profiles::steam34201}) {
        auto view = Shared::layout.edit(objectBytes.data(), hash);
        CHECK(view && view->write(Shared::guid, std::uint32_t{42}));
        auto readOnly = Shared::layout.inspect(std::as_const(objectBytes).data(), hash);
        CHECK(readOnly && readOnly->read(Shared::guid) == 42u);
    }
    char unknown[66]{};
    for (const char* hash : {profiles::ubisoft34203, profiles::steam34201}) {
        std::memcpy(unknown, hash, 65);
        unknown[64] = 'a';
        CHECK(!Shared::layout.inspect(objectBytes.data(), unknown));
        unknown[64] = 0;
        unknown[63] = unknown[63] == '0' ? '1' : '0';
        CHECK(!Shared::layout.edit(objectBytes.data(), unknown));
    }
    CHECK(!Shared::layout.inspect(objectBytes.data(), nullptr));
    CHECK(!Shared::layout.edit(objectBytes.data(), "c323"));
    CHECK(!Shared::layout.inspect(nullptr, profiles::steam34201));
    objectBytes[8]=73;
    const auto obj=Object::layout.inspect(objectBytes.data(),profiles::ubisoft34203);
    CHECK(obj && obj->read(Object::guid)==73u);
    CHECK(!SteamObject::layout.inspect(objectBytes.data(),profiles::ubisoft34203));
    CHECK(!Object::layout.inspect(objectBytes.data(),profiles::steam34201));
    std::array<unsigned char,Clock::layout.extent> clockBytes{};
    const auto clockView=Clock::layout.edit(clockBytes.data(),profiles::ubisoft34203);
    CHECK(clockView && clockView->read(Clock::deltaRing)->size()==40);
    CHECK(clockView->write(Clock::speedFactor,1.25f) && clockView->read(Clock::speedFactor)==1.25f);
    using SteamClock = catalog::steam34201::GameClock;
    static_assert(Clock::layout.extent == SteamClock::layout.extent);
    static_assert(!std::is_same_v<Clock, SteamClock>);
    const auto steamClock = SteamClock::layout.inspect(clockBytes.data(), profiles::steam34201);
    CHECK(steamClock && steamClock->read(SteamClock::speedFactor) == 1.25f);
    CHECK(steamClock->read(SteamClock::deltaRing)->size() == 40);
    CHECK(!SteamClock::layout.inspect(clockBytes.data(), profiles::ubisoft34203));
    static_assert(catalog::steam34201::TerrainTile::accounted.offset == 0x40);
    static_assert(catalog::steam34201::UniqueGameAreaRecord::area.offset == 0x10);
    // All bytes are synthetic. Hashes exercise selection only.
    static constexpr Layout<Fixture> a{profiles::ubisoft34203, 5};
    static constexpr Layout<Fixture> b{profiles::steam34201, 5};
    static constexpr Layout<Fixture> other{profiles::ubisoft34203, 5};
    static constexpr Layout<Fixture> invalid{"zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz", 5};
    static constexpr Layout<Fixture> empty{profiles::ubisoft34203, 0};
    std::array<unsigned char,6> bytes{11,0,0,0,0,22};
    CHECK(!a.inspect(nullptr, profiles::ubisoft34203));
    CHECK(!a.edit(bytes.data(), profiles::steam34201));
    CHECK(!a.inspect(bytes.data(), nullptr));
    CHECK(!a.inspect(bytes.data(), "b02"));
    CHECK(!invalid.edit(bytes.data(), "zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz"));
    CHECK(!empty.inspect(bytes.data(), profiles::ubisoft34203));
    auto rw = a.edit(bytes.data(), profiles::ubisoft34203);
    auto ro = a.inspect(std::as_const(bytes).data(), profiles::ubisoft34203);
    CHECK(rw && ro && b.inspect(bytes.data(), profiles::steam34201));
    constexpr Word end{a,1};
    CHECK(rw->write(end, std::uint32_t{123}));
    CHECK(ro->read(end) == 123u);
    for (auto bad : {Word{b,1}, Word{other,1}, Word{a,2}, Word{a,~std::size_t{0}}}) {
        CHECK(!ro->read(bad));
        CHECK(!rw->write(bad, std::uint32_t{99}));
    }
    CHECK(bytes.front() == 11 && bytes.back() == 22 && ro->read(end) == 123u);
}
