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
    using ConfigRows=catalog::RegionGlobalConfig;
    using ConfigCopy=catalog::RegionGlobalConfigClone;
    CHECK((!regionField<ConfigRows,std::uintptr_t>(ConfigRows::guidGroupBegin,0x10c8)));
    CHECK((!regionField<ConfigRows,std::uintptr_t>(ConfigRows::guidGroupEnd,0x10d0)));
    CHECK((!regionField<ConfigCopy,std::uintptr_t>(ConfigCopy::asset,0x08)));
    CHECK((!regionField<ConfigCopy,std::uintptr_t>(ConfigCopy::guidGroupLimit,0x10d8)));
    CHECK((!regionField<catalog::AllocationItem,std::uint16_t>(catalog::AllocationItem::exclusiveGroup,0x1e)));
    CHECK(catalog::AllocationItemConfig::exclusiveGroupText.offset+80*sizeof(std::uint32_t)==
          catalog::AllocationItemConfig::allocationText.offset);
    using Owner=catalog::ArchiveSessionOwner;
    using Job=catalog::ArchiveSessionJob;
    using Group=catalog::ArchiveSessionGroup;
    using Session=catalog::ArchiveSessionContext;
    using Descriptor=catalog::SessionDescriptor;
    CHECK((!regionField<Descriptor,std::uintptr_t>(Descriptor::session,0)));
    CHECK(Descriptor::path.offset==0x10 && Descriptor::layout.extent>=0x30);
    CHECK((!regionField<Session>(Session::loadState,0x20)));
    CHECK((!regionField<Session,std::uintptr_t>(Session::loadJob,0x28)));
    CHECK((!regionField<Session,std::uintptr_t>(Session::manager,0x208)));
    CHECK((!regionField<Owner,std::uintptr_t>(Owner::group,0x48)));
    CHECK((!regionField<Owner,std::uintptr_t>(Owner::control,0x50)));
    CHECK((!regionField<Owner,std::uintptr_t>(Owner::first,0x60)));
    CHECK((!regionField<Owner,std::uintptr_t>(Owner::last,0x68)));
    CHECK((!regionField<Owner,std::uintptr_t>(Owner::limit,0x70)));
    CHECK((!regionField<Owner,std::uint8_t>(Owner::success,0x78)));
    CHECK((!regionField<Group>(Group::pending,0x10)));
    CHECK((!regionField<Job,std::uintptr_t>(Job::table,0)));
    CHECK((!regionField<Job,std::uintptr_t>(Job::group,8)));
    CHECK((!regionField<Job,std::uintptr_t>(Job::control,0x10)));
    CHECK((!regionField<Job,std::uintptr_t>(Job::callable,0x18)));
    CHECK((!regionField<Job,std::uintptr_t>(Job::active,0x50)));
    static_assert(Job::payload.offset==0x20 && Job::layout.extent==0x58);
    for(auto hash:{profiles::ubisoft34203,profiles::steam34201}) {
        std::array<unsigned char,0x58> job{};
        std::array<std::byte,16> copy;
        copy.fill(std::byte{0x71});
        for(size_t i=0;i<16;++i) job[0x20+i]=0x71;
        auto reader=Job::layout.inspect(job.data(),hash);
        CHECK(reader && reader->read(Job::payload)==copy);
        CHECK(!job[0x1f] && job[0x20]==0x71 && job[0x2f]==0x71 && !job[0x30]);
    }
    CHECK((!regionField<catalog::RegionAsset,std::uint16_t>(catalog::RegionAsset::regionId,0x18)));
    CHECK((!regionField<catalog::RegionMapTemplate,std::uint16_t>(catalog::RegionMapTemplate::templateRegion,0x42)));
    CHECK((!regionField<catalog::RegionMapGeneratorInput,std::uint16_t>(catalog::RegionMapGeneratorInput::setRegion,0x1a)));
    CHECK((!regionField<catalog::RegionPopulationGroup,std::uint16_t>(catalog::RegionPopulationGroup::regional,0x28)));
    CHECK((!regionField<catalog::RegionGoodFilterRow,std::uint16_t>(catalog::RegionGoodFilterRow::region,0x8)));
    CHECK((!regionField<catalog::RegionCrafterRow,std::uint16_t>(catalog::RegionCrafterRow::region,0x4)));
    CHECK((!regionField<catalog::RegionMonumentRow,std::uint16_t>(catalog::RegionMonumentRow::region,0x4)));
    CHECK((!regionField<catalog::RegionProductionRow,std::uint16_t>(catalog::RegionProductionRow::regionType,0x0)));
    CHECK(!regionField<catalog::RegionThirdParty>(catalog::RegionThirdParty::allowedRegions,0x10));
    CHECK(!regionField<catalog::RegionAnimalBase>(catalog::RegionAnimalBase::autoSpawnRegions,0x30));
    CHECK(!regionField<catalog::RegionBuilding>(catalog::RegionBuilding::associatedRegions,0x70));
    CHECK(!regionField<catalog::RegionNewspaperBalancing>(catalog::RegionNewspaperBalancing::activeInRegion,0x178));
    CHECK(!regionField<catalog::RegionConstructionContext>(catalog::RegionConstructionContext::sessionGuid,0xbc));
    CHECK((!regionField<catalog::RegionConstructionContext,std::uint16_t>(catalog::RegionConstructionContext::cachedRegion,0xc0)));
    CHECK((!regionField<catalog::RegionConstructionContext,std::uintptr_t>(catalog::RegionConstructionContext::runtime,0xd0)));
    CHECK((!regionField<catalog::RegionConstructionRuntime,std::uintptr_t>(catalog::RegionConstructionRuntime::endNode,0x50)));
    CHECK((!regionField<catalog::RegionConstructionRuntime,std::uintptr_t>(catalog::RegionConstructionRuntime::buckets,0x60)));
    CHECK((!regionField<catalog::RegionConstructionRuntime,std::uint64_t>(catalog::RegionConstructionRuntime::mask,0x78)));
    CHECK((!regionField<catalog::RegionConstructionRuntime,std::uintptr_t>(catalog::RegionConstructionRuntime::config,0x360)));
    CHECK((!regionField<catalog::RegionConstructionAI,std::uintptr_t>(catalog::RegionConstructionAI::limitsBegin,0x1d8)));
    CHECK((!regionField<catalog::RegionConstructionAI,std::uintptr_t>(catalog::RegionConstructionAI::limitsEnd,0x1e0)));
    static_assert(catalog::RegionConstructionAI::ornaments.offset==0x208);
    CHECK((!regionField<catalog::RegionConstructionChild,std::uint32_t>(catalog::RegionConstructionChild::streets,0x3c)));
    CHECK((!regionField<catalog::RegionConstructionChild,std::uint32_t>(catalog::RegionConstructionChild::primaryMap,0x198)));
    CHECK((!regionField<catalog::RegionConstructionChild,std::uint32_t>(catalog::RegionConstructionChild::requirements,0x1d8)));
    CHECK((!regionField<catalog::RegionConstructionChild,std::uint32_t>(catalog::RegionConstructionChild::links,0x218)));
    CHECK((!regionField<catalog::RegionConstructionBuilding,std::uint8_t>(catalog::RegionConstructionBuilding::kind,0x1c)));
    CHECK((!regionField<catalog::RegionConstructionBuilding,std::uint32_t>(catalog::RegionConstructionBuilding::inputs,0xd0)));
    CHECK((!regionField<catalog::RegionConstructionBuilding,std::int32_t>(catalog::RegionConstructionBuilding::inputCount,0x120)));
    CHECK((!regionField<catalog::RegionConstructionBuilding,float>(catalog::RegionConstructionBuilding::outputAmount,0x12c)));
    CHECK((!regionField<catalog::RegionConstructionBuilding,std::int32_t>(catalog::RegionConstructionBuilding::width,0x19c)));
    CHECK((!regionField<catalog::RegionConstructionBuilding,std::int32_t>(catalog::RegionConstructionBuilding::height,0x1a0)));
    CHECK((!regionField<catalog::RegionConstructionChild,float>(catalog::RegionConstructionChild::ornamentProbabilities,0x430)));
    CHECK((!regionField<catalog::RegionConstructionChild,std::uint8_t>(catalog::RegionConstructionChild::ornamentUsage,0x440)));
    CHECK((!regionField<catalog::RegionConstructionChild,std::uint32_t>(catalog::RegionConstructionChild::listMap,0x258)));
    CHECK((!regionField<catalog::RegionConstructionChild,std::uint32_t>(catalog::RegionConstructionChild::selection,0x8)));
    CHECK((!regionField<catalog::RegionConstructionChild,std::uint32_t>(catalog::RegionConstructionChild::derivedMap,0x2d8)));
    CHECK((!regionField<catalog::RegionConstructionChild,std::uint32_t>(catalog::RegionConstructionChild::sourceMap,0x3c8)));
    CHECK((!regionField<catalog::RegionConstructionEntry,std::uintptr_t>(catalog::RegionConstructionEntry::previous,0x8)));
    CHECK((!regionField<catalog::RegionConstructionEntry,std::uint32_t>(catalog::RegionConstructionEntry::key,0x10)));
    CHECK((!regionField<catalog::RegionConstructionMap,std::uintptr_t>(catalog::RegionConstructionMap::endNode,0x8)));
    CHECK((!regionField<catalog::RegionConstructionMap,std::uint64_t>(catalog::RegionConstructionMap::count,0x10)));
    CHECK((!regionField<catalog::RegionConstructionMap,std::uintptr_t>(catalog::RegionConstructionMap::buckets,0x18)));
    CHECK((!regionField<catalog::RegionConstructionMap,std::uintptr_t>(catalog::RegionConstructionMap::bucketEnd,0x20)));
    CHECK((!regionField<catalog::RegionConstructionMap,std::uint64_t>(catalog::RegionConstructionMap::mask,0x30)));
    CHECK((!regionField<catalog::RegionConstructionWeights,std::uint32_t>(catalog::RegionConstructionWeights::items,0x148)));
    CHECK((!regionField<catalog::RegionConstructionWeights,std::uint32_t>(catalog::RegionConstructionWeights::count,0x1a8)));
    CHECK((!regionField<catalog::RegionConstructionWeights,std::uint32_t>(catalog::RegionConstructionWeights::levelGuid,0x1c4)));
    CHECK((!regionField<catalog::RegionSessionWorld,std::uintptr_t>(catalog::RegionSessionWorld::randomState,0x348)));
    CHECK((!regionField<catalog::RegionSessionScheduler,std::uintptr_t>(catalog::RegionSessionScheduler::state,0x58)));
    CHECK((!regionField<catalog::RegionSessionList,std::uintptr_t>(catalog::RegionSessionList::external,0x0)));
    CHECK((!regionField<catalog::RegionSessionList,std::int32_t>(catalog::RegionSessionList::count,0xa0)));
    CHECK((!regionField<catalog::RegionSessionList,std::uintptr_t>(catalog::RegionSessionList::queue,0xa8)));
    CHECK((!regionField<catalog::RegionSessionList,std::uintptr_t>(catalog::RegionSessionList::owner,0xb0)));
    CHECK((!regionField<catalog::RegionSessionQueue,std::uintptr_t>(catalog::RegionSessionQueue::list,0x0)));
    CHECK((!regionField<catalog::RegionSessionOwner,std::uintptr_t>(catalog::RegionSessionOwner::profile,0x8)));
    CHECK((!regionField<catalog::RegionSessionOwner,std::uintptr_t>(catalog::RegionSessionOwner::list,0x90)));
    CHECK((!regionField<catalog::RegionSessionOwner,std::uintptr_t>(catalog::RegionSessionOwner::runtime,0xc8)));
    CHECK((!regionField<catalog::RegionConstructionRuntime,std::uint64_t>(catalog::RegionConstructionRuntime::count,0x58)));
    CHECK((!regionField<catalog::RegionConstructionBuilding,std::uintptr_t>(catalog::RegionConstructionBuilding::next,0x0)));
    CHECK((!regionField<catalog::RegionConstructionBuilding,std::uint32_t>(catalog::RegionConstructionBuilding::building,0x10)));
    CHECK((!regionField<catalog::RegionConstructionBuilding,std::uint32_t>(catalog::RegionConstructionBuilding::primary,0x128)));
    CHECK((!regionField<catalog::RegionConstructionBuilding,std::uint32_t>(catalog::RegionConstructionBuilding::list,0x160)));
    CHECK((!regionField<catalog::RegionConstructionBuilding,std::uint32_t>(catalog::RegionConstructionBuilding::length,0x16c)));
    CHECK((!regionField<catalog::RegionConstructionBuilding,std::uint32_t>(catalog::RegionConstructionBuilding::regions,0x184)));
    CHECK((!regionField<catalog::RegionConstructionEntry,std::uint32_t>(catalog::RegionConstructionEntry::building,0x14)));
    CHECK((!regionField<catalog::RegionConstructionChild,std::uintptr_t>(catalog::RegionConstructionChild::limits,0x60)));
    CHECK((!regionField<catalog::RegionConstructionChild,std::uintptr_t>(catalog::RegionConstructionChild::limitEnd,0x68)));
    CHECK((!regionField<catalog::RegionConstructionChild,std::uintptr_t>(catalog::RegionConstructionChild::limitCapacity,0x70)));
    CHECK((!regionField<catalog::RegionConstructionChild,std::uint32_t>(catalog::RegionConstructionChild::bridges,0x408)));
    CHECK((!regionField<catalog::RegionConstructionStreet,std::uint32_t>(catalog::RegionConstructionStreet::bridgeAsset,0x28)));
    CHECK((!regionField<catalog::RegionConstructionBridge,std::uint32_t>(catalog::RegionConstructionBridge::minimum,0x10)));
    CHECK((!regionField<catalog::RegionConstructionBridge,std::uint32_t>(catalog::RegionConstructionBridge::maximum,0x14)));
    CHECK((!regionField<catalog::RegionConstructionChild,std::uintptr_t>(catalog::RegionConstructionChild::parent,0x9a0)));
    CHECK((!regionField<catalog::RegionConstructionChild,std::uint16_t>(catalog::RegionConstructionChild::ordinal,0x9a8)));
    CHECK((!regionField<catalog::RegionConstructionChild,std::uint32_t>(catalog::RegionConstructionChild::guid,0x9ac)));
    CHECK((!regionField<catalog::RegionConstructionEligibility,std::uintptr_t>(catalog::RegionConstructionEligibility::endNode,0x248)));
    CHECK((!regionField<catalog::RegionConstructionEligibility,std::uint64_t>(catalog::RegionConstructionEligibility::count,0x250)));
    CHECK((!regionField<catalog::RegionConstructionEligibility,std::uintptr_t>(catalog::RegionConstructionEligibility::buckets,0x258)));
    CHECK((!regionField<catalog::RegionConstructionEligibility,std::uintptr_t>(catalog::RegionConstructionEligibility::bucketEnd,0x260)));
    CHECK((!regionField<catalog::RegionConstructionEligibility,std::uintptr_t>(catalog::RegionConstructionEligibility::bucketLimit,0x268)));
    CHECK((!regionField<catalog::RegionConstructionEligibility,std::uint64_t>(catalog::RegionConstructionEligibility::mask,0x270)));
    CHECK((!regionField<catalog::RegionConstructionEligibility,std::uint64_t>(catalog::RegionConstructionEligibility::capacity,0x278)));
    CHECK((!regionField<catalog::RegionConstructionKey,std::uintptr_t>(catalog::RegionConstructionKey::previous,0x8)));
    CHECK((!regionField<catalog::RegionConstructionKey,std::uint16_t>(catalog::RegionConstructionKey::ordinal,0x10)));
    CHECK(!regionField<catalog::RegionSessionProperty>(catalog::RegionSessionProperty::regionGuid,0x10));
    CHECK((!regionField<catalog::RegionBuildingRegistryTable,std::uintptr_t>(catalog::RegionBuildingRegistryTable::lookup,0x18)));
    CHECK((!regionField<catalog::RegionBuildingRegistryTable,std::uintptr_t>(catalog::RegionBuildingRegistryTable::enumerate,0x28)));
    CHECK((!regionField<catalog::RegionBuildingRange,std::uintptr_t>(catalog::RegionBuildingRange::first,0x0)));
    CHECK((!regionField<catalog::RegionBuildingRange,std::uintptr_t>(catalog::RegionBuildingRange::last,0x8)));
    CHECK((!regionField<catalog::RegionBuildingStandard,std::uint32_t>(catalog::RegionBuildingStandard::guid,0x10)));
    CHECK((!regionField<catalog::RegionBuildingFilter,std::uint32_t>(catalog::RegionBuildingFilter::pathComparison,0x28)));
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
