#include "../rules.h"
#include <cstdio>
static int failures;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL %d: %s\n", __LINE__, #x); ++failures; } } while (false)
using namespace scope;
static Place at(uint32_t session, uint16_t id = 0, const char* path = "", const char* label = "") {
    return {session, {id != 0, id, normal_path(path), lower(label)}};
}
static bool denied(const Rules& r, uint32_t guid, const Place& place) { return r.decide(guid, place) == Vote::Deny; }
static bool everywhere(const Rules& r, uint32_t guid, uint32_t session) { return r.decide_everywhere(guid, session) == Vote::Deny; }
int main() {
    Rules r;
    std::string error;
    const char* north = "data\\Sessions/islands/Moderate_L_01/moderate_l_01.a7m";
    CHECK(r.parse("\xEF\xBB\xBF# c\r\n[Session 10]\r\ndeny = 1, 2 ; c\r\n[session 10 path=Moderate_L_01.a7m]\r\nallow=1\r\n"
        "[Session 10 label=Crown]\r\nexclusive=3\r\ndeny=4\r\n[Session 10 id=7]\r\ndeny=5\r\n[Session 11]\r\nexclusive=6", error));
    CHECK(!r.empty() && r.mentions(6) && !r.mentions(7));
    CHECK(denied(r, 1, at(10)) && denied(r, 1, at(10, 5, "x/other.a7m")));
    CHECK(!denied(r, 1, at(10, 5, north)) && denied(r, 2, at(10, 5, north)));
    CHECK(!denied(r, 1, at(11, 5, north)));
    CHECK(!denied(r, 3, at(10, 6, "", "CROWN")) && denied(r, 3, at(10, 5, north)) && denied(r, 3, at(12, 1)));
    CHECK(!denied(r, 3, at(10)));                       // unknown island: exclusivity is not guessed
    CHECK(denied(r, 4, at(10, 6, "", "crown")) && !denied(r, 4, at(10, 5)));
    CHECK(denied(r, 5, at(10, 7)) && !denied(r, 5, at(10, 8)));
    CHECK(!denied(r, 6, at(11, 3)) && denied(r, 6, at(10, 3)));
    CHECK(!denied(r, 1, at(0)) && !denied(r, 99, at(10, 5)));
    CHECK(everywhere(r, 2, 10) && !everywhere(r, 1, 10));                 // an island allows 1
    CHECK(!everywhere(r, 3, 10) && everywhere(r, 3, 11));                 // exclusive elsewhere
    CHECK(!everywhere(r, 4, 10) && !everywhere(r, 6, 11));                // one island, session allows
    CHECK(!everywhere(r, 2, 0) && !everywhere(r, 99, 10) && !everywhere(r, 2, 11));
    const auto print = r.fingerprint();

    Rules same, other;
    CHECK(same.parse("[Session 11]\nexclusive=6\n[Session 10 id=7]\ndeny=5\n[Session 10 label=crown]\ndeny=4\nexclusive=3\n"
        "[Session 10 path=moderate_l_01]\nallow=1\n[Session 10]\ndeny=2\ndeny=1", error) && same.fingerprint() == print);
    CHECK(other.parse("[Session 10]\ndeny=1", error) && other.fingerprint() != print);
    CHECK(r.parse("[Session 10 path=data/a/x.a7m]\ndeny=1", error));
    CHECK(denied(r, 1, at(10, 1, "DATA\\a\\X.a7m")) && !denied(r, 1, at(10, 1, "data/b/x.a7m")));
    // Two sections for one island: a denial wins in either order.
    for (auto* text : {"[Session 1 id=2]\nallow=9\n[Session 1 path=p]\ndeny=9", "[Session 1 path=p]\ndeny=9\n[Session 1 id=2]\nallow=9"})
        CHECK(r.parse(text, error) && denied(r, 9, at(1, 2, "p.a7m")));

    for (auto* bad : {"deny=1", "[Session]\n", "[Session x]", "[Session 0]", "[Session 1 path=]", "[Session 1 foo=2]",
        "[Session 1 id=128]", "[Session 1\n", "[Session 1]\nblock=1", "[Session 1]\ndeny=", "[Session 1]\ndeny=1,,2",
        "[Session 1]\ndeny=4294967296", "[Session 1]\ndeny=1\nallow=1", "[Session 1]\ndeny 1"}) {
        CHECK(!r.parse(bad, error) && r.empty() && !error.empty());
    }
    CHECK(r.parse("# nothing\n", error) && r.empty());

    // Rules of several mods in any order, below the player's own file.
    Rules a, b, own;
    CHECK(a.parse("[Session 10]\nallow=1\n[Session 10 path=north]\nexclusive=2", error, true));
    CHECK(b.parse("[Session 10]\ndeny=1,4\n[Session 10 path=south]\nallow=2\ndeny=5", error, true));
    CHECK(a.conflicts(b) == std::vector<std::string>{"1 in [Session 10]"} && b.conflicts(a).empty() && a.conflicts(a).empty());
    CHECK(!r.parse("[Session 10 id=2]\ndeny=1", error, true) && r.parse("[Session 10 id=2]\ndeny=1", error));
    Ruleset ab, ba;
    ab.mods.merge(a); ab.mods.merge(b);
    ba.mods.merge(b); ba.mods.merge(a);
    CHECK(ab.fingerprint() == ba.fingerprint() && ab.fingerprint() != Ruleset{}.fingerprint());
    const auto n = at(10, 1, "north.a7m"), s = at(10, 2, "south.a7m"), third = at(10, 3, "x.a7m");
    CHECK(ab.denied(1, n) && !ab.denied(2, n) && !ab.denied(2, s) && ab.denied(2, third) && ab.denied(4, s) && ab.denied(5, s) && !ab.denied(5, n));
    CHECK(own.parse("[Session 10]\nallow=1,2\ndeny=6\n[Session 10 path=north]\ndeny=2", error));
    auto all = ab;
    all.own = own;
    CHECK(!all.denied(1, n) && all.denied(2, n) && !all.denied(2, third) && all.denied(4, n) && all.denied(6, n) && all.mentions(5) && all.mentions(6) && !all.mentions(7));
    CHECK(ab.denied_everywhere(1, 10) && !all.denied_everywhere(1, 10) && all.denied_everywhere(4, 10) && all.denied_everywhere(6, 10));
    CHECK(all.fingerprint() != ab.fingerprint());
    Ruleset swapped;                                   // the same rules in the other layer act differently
    swapped.own = a;
    Ruleset plain;
    plain.mods = a;
    CHECK(swapped.fingerprint() != plain.fingerprint());
    std::printf("rules: %d failures\n", failures);
    return failures != 0;
}
