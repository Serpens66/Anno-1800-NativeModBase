#include "rules.h"
#include <cstdio>
static int failed;
#define CHECK(x) do { if (!(x)) { ++failed; std::printf("line %d: %s\n", __LINE__, #x); } } while (0)
int main() {
    using namespace ui;
    CHECK(comparesTwo("[A B] vs [C D]"));
    CHECK(!comparesTwo("[A(x vs y)]"));
    CHECK(!comparesTwo("[A B]"));
    CHECK(compareTwo(L"10 vs 9", Integer, 5));
    CHECK(!compareTwo(L"9 vs 10", Integer, 5));
    CHECK(compareTwo(L"2147483647 vs 2147483646", Integer, 5));
    CHECK(compareTwo(L"0.5 vs 0.50", Float, 0));
    CHECK(compareTwo(L"true vs 1", Boolean, 0));
    CHECK(!compareTwo(L" vs 1", Integer, 1));
    CHECK(!compareTwo(L"1 vs ", Integer, 1));
    CHECK(!compareTwo(L"abc vs 1", Integer, 1));
    CHECK(!compareTwo(L"1 vs 1", Integer, 9));
    CHECK(largeInteger(L"2147483647") == 2147483647.0);
    CHECK(!largeInteger(L"16777215") && !largeInteger(L"16777216.5") && !largeInteger(L""));
    // Neighbouring mod GUIDs share one float value.
    const double ids[]{0, 1500000001, 1500000002, 2147483647};
    std::vector<double> exact(ids, ids + 4);
    MapEntry entries[4];
    for (int i = 0; i < 4; ++i) entries[i] = {static_cast<float>(ids[i]), uint32_t(100 + i)};
    CHECK(entries[1].validFrom == entries[2].validFrom);
    CHECK(describes(exact, entries, 4) && !describes(exact, entries, 3));
    CHECK(findAsset(exact, entries, 1500000000) == 100);
    CHECK(findAsset(exact, entries, 1500000001) == 101);
    CHECK(findAsset(exact, entries, 1500000002) == 102);
    CHECK(findAsset(exact, entries, 2147483646) == 102);
    CHECK(findAsset(exact, entries, 2147483647) == 103);
    CHECK(findAsset(exact, entries, -5) == 100);
    Ship ships[]{{1, 0, 0, 1, 0, 0}, {2, 0, 0, 0, 0, 0}, {3, 0, 0, 1, 0, 0}, {4, 0, 0, 0, 0, 0}};
    CHECK(keepArmed(ships, 4, 0) == 4 && ships[0].id == 1);
    CHECK(keepArmed(ships, 4, 2) == 2 && ships[0].id == 1 && ships[1].id == 3);
    View view;
    for (int i = 0; i < 3; ++i) view.next(false);
    CHECK(view.standard());
    view.next(false); CHECK(view.label() == 24938);
    view.next(true); CHECK(view.label() == 1500006162);
    if (!failed) std::puts("ok");
    return failed != 0;
}
