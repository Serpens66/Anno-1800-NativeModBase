#include <Anno1800Types/types.h>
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
