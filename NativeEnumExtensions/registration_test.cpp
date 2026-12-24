#include "registration.h"
#include <Windows.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <fstream>
#include <stdexcept>

namespace {
namespace fs = std::filesystem;
using namespace nee::registration;

void Require(bool pass, const char* message) {
    if (!pass) throw std::runtime_error(message);
}

struct Fixture {
    fs::path directory;
    std::array<Source, 3> mods;
    Fixture() {
        directory = fs::current_path() / ("registration-" + std::to_string(GetCurrentProcessId()));
        Require(fs::create_directory(directory), "fixture already exists");
        mods = {{{"alpha", directory / "one" / L"m\u00f6d"},
                 {"beta", directory / "two" / L"m\u00f6d"}, {"gamma", directory / "three"}}};
        for (const auto& source : mods) fs::create_directories(source.root);
    }
    ~Fixture() {
        std::error_code ec;
        for (const auto& source : mods) {
            fs::remove(source.root / "enums.xml", ec);
            fs::remove(source.root, ec);
        }
        fs::remove(directory / "one", ec);
        fs::remove(directory / "two", ec);
        fs::remove(directory, ec);
    }
    void Write(size_t index, const std::string& xml) {
        std::ofstream out(mods.at(index).root / "enums.xml", std::ios::binary);
        out << xml;
        out.close();
        Require(out.good(), "could not write fixture");
    }
    Result Scan(size_t free = 2, std::span<const Definition> saved = {}) {
        constexpr const char* reserved[]{"None", "Palace", "Mod20"};
        auto first = Collect(mods, reserved, saved, free);
        auto reversed = mods;
        std::reverse(reversed.begin(), reversed.end());
        auto other = Collect(reversed, reserved, saved, free);
        Require(first.active == other.active, "loader order changed accepted claims");
        std::sort(first.diagnostics.begin(), first.diagnostics.end());
        std::sort(other.diagnostics.begin(), other.diagnostics.end());
        Require(first.diagnostics == other.diagnostics, "loader order changed errors");
        for (const auto& line : first.diagnostics) {
            Require(line.find_first_of("\r\n") == line.npos, "multiline diagnostic");
            for (auto part : {"ModID=", "source=", "enums.xml", "category=", "name=", "reason="})
                Require(line.find(part) != line.npos, "missing diagnostic field");
        }
        return first;
    }
};

void Test() {
    Fixture f;
    auto r = f.Scan();
    Require(r.active.empty() && r.diagnostics.empty(), "missing files should be silent");
    f.Write(0, "<?xml version='1.0' encoding='utf-8'?><Enums><!-- test -->"
               "<UniqueType Name='Alpha_1'/><UniqueType Name='Conflict'/></Enums>");
    f.Write(1, "<Enums><UniqueType Name='cONFLICT'/><UniqueType Name='B'></UniqueType></Enums>");
    f.Write(2, "<Enums><UniqueType Name='Last'/></Enums>");
    const Definition a{"alpha", "UniqueType", "Alpha_1"}, b{"beta", "UniqueType", "B"};
    r = f.Scan();
    Require(r.active == std::vector{a,b} && r.diagnostics.size() == 3, "new claims or capacity");
    r = f.Scan(0);
    Require(r.active.empty() && r.diagnostics.size() == 5, "full table");

    const Definition old{"alpha", "UniqueType", "Conflict"};
    const Definition absent{"missing", "UniqueType", "B"};
    const std::array saved{old, absent};
    r = f.Scan(0, saved);
    Require(r.active == std::vector{old} && r.diagnostics.size() == 4, "saved owner not preserved");
    const std::array ambiguous{old, Definition{"beta", "UniqueType", "CONFLICT"}};
    r = f.Scan(0, ambiguous);
    Require(r.active.empty() && r.diagnostics.size() == 5, "ambiguous old owner");

    f.Write(0, "<Enums><UniqueType Name='Ghost'/></Enums><Other/>");
    f.Write(1, "<!DOCTYPE Enums [<!ENTITY x 'Danger'>]><Enums><UniqueType Name='&x;'/></Enums>");
    r = f.Scan();
    Require(r.active == std::vector{Definition{"gamma","UniqueType","Last"}} &&
            r.diagnostics.size() == 2, "malformed XML or DTD leaked into claims");
    f.Write(0, "<Enums><UniqueType Name='Ghost'/></Enums");
    f.Write(1, "<Enums><UniqueType Name='Last'/><UniqueType Name='LAST'/></Enums>");
    f.Write(2, "<Enums/>");
    r = f.Scan();
    Require(r.active.empty() && r.diagnostics.size() == 3, "duplicate inside one mod");

    const std::string longest(63, 'Z');
    f.Write(0, "<Enums><UniqueType Name='Mod20'/><UniqueType Name='pALaCe'/>"
               "<UniqueType Name='[NONE]'/><UniqueType Name='None'/><UniqueType Name='COUNT'/>"
               "<UniqueType Name='invalid'/><UniqueType Name='unknown(42)'/>"
               "<UniqueType Name='2Bad'/><UniqueType Name='&#x00c4;'/><UniqueType Name='Bad&#10;Log'/>"
               "<UniqueType Name='Nested'><UniqueType Name='Child'/></UniqueType>"
               "<UniqueType Name='Body'>Bad</UniqueType><UniqueType/><Region Name='New'/>"
               "<UniqueType Name='Extra' ModID='beta'/><UniqueType Name='" + longest + "X'/>"
               "<UniqueType Name='" + longest + "'/><UniqueType Name='Alpha_1'/></Enums>");
    f.Write(1, "<Enums/>");
    r = f.Scan();
    Require(r.active == std::vector{a,Definition{"alpha","UniqueType",longest}} &&
            r.diagnostics.size() == 16, "entry validation or sibling isolation");

    f.Write(0, "\xEF\xBB\xBF<Enums><UniqueType Name='Alpha_1'/></Enums>");
    f.Write(1, "<Enums><Region Name='New'/></Enums>");
    r = f.Scan();
    Require(r.active == std::vector{a} && r.diagnostics.size() == 1, "UTF-8 BOM");
    for (auto part : {"ModID=\"beta\"", "m\xc3\xb6" "d", "category=\"Region\"",
                      "name=\"New\"", "reason=unsupported category"})
        Require(r.diagnostics.front().find(part) != std::string::npos, "wrong error context");

    auto file = CreateFileW((f.mods[0].root / "enums.xml").c_str(), GENERIC_READ, 0,
                            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    Require(file != INVALID_HANDLE_VALUE, "cannot lock fixture");
    r = f.Scan();
    CloseHandle(file);
    Require(r.active.empty() && r.diagnostics.size() == 2, "unreadable file");
    f.Write(0, std::string(1024 * 1024 + 1, ' '));
    f.Write(1, "<NotEnums/>");
    f.Write(2, "<Enums xmlns='bad'><UniqueType Name='Bogus'/></Enums>");
    r = f.Scan();
    Require(r.active.empty() && r.diagnostics.size() == 3, "document limits, root or namespace");
}
}

int main() {
    try {
        Test();
        puts("enums.xml registration passed");
        return 0;
    } catch (const std::exception& e) {
        fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}
