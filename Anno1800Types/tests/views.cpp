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
int main() {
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
