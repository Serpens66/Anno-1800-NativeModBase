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
    CHECK(assetWord(0x7EE44B6C)->offset == 0x20 && !assetWord(crc32("Guid")) && !assetWord(crc32("attackrange")));
    const float whole = 55, part = 12.5f, tenth = 0.1f;
    const int negative = -1;
    const uint8_t yes = 1, no = 0;
    CHECK(fieldText(&whole, Float) == L"55" && fieldText(&part, Float) == L"12.5" && fieldText(&tenth, Float) == L"0.1");
    CHECK(fieldText(&negative, Integer) == L"-1" && fieldText(&yes, Boolean) == L"true" && fieldText(&no, Boolean) == L"false");
    const int64_t time = 5000000000;
    CHECK(fieldText(&time, Integer64) == L"5000000000");
    for (const AssetWord& word : assetWords) CHECK(assetWord(word.hash) == &word); // no word twice
    static_assert(std::size(assetWords) == 38);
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
