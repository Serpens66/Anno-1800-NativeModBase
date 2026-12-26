#include "registration.h"
#include "region_mapping.h"
#include "item_allocation_mapping.h"
#include "test_unique_names.h"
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

void MixedCategories() {
    using R = nee::saved::RegionMapping;
    Fixture f;
    constexpr const char* reserved[]{"None","Palace","Mod20"};
    const Category domains[]{{"UniqueType",reserved,1},{"Region",R::Names,1}};
    f.Write(0, "<Enums><Region Name='North'/><UniqueType Name='Alpha'/>"
               "<Region Name='Shared'/><Region Name='mod3'/></Enums>");
    f.Write(1, "<Enums><Region Name='Alpha'/><Region Name='SHARED'/>"
               "<UniqueType Name='North'/><Region Name='South'/></Enums>");
    f.Write(2, "<Enums><Region Name='Old'/><Region Name='Moderate'/></Enums>");
    const Definition old{"alpha","Region","North"}, absent{"missing","Region","Old"},
        region{"beta","Region","Alpha"}, unique{"alpha","UniqueType","Alpha"};
    const Definition saved[]{old,absent};
    const auto first=CollectCategories(f.mods,domains,saved);
    Require(first.active==std::vector{region,old,unique} && first.diagnostics.size()==7,
            "mixed ownership, reserved names, capacity or duplicate");
    std::reverse(f.mods.begin(),f.mods.end());
    const auto second=CollectCategories(f.mods,domains,saved);
    auto messages=first.diagnostics, reversed=second.diagnostics;
    std::sort(messages.begin(),messages.end());
    std::sort(reversed.begin(),reversed.end());
    Require(first.active==second.active && messages==reversed,
            "mixed categories depend on loader order");
    const Category bad[]{domains[0],domains[0]};
    const auto invalid=CollectCategories(f.mods,bad,saved);
    Require(invalid.active.empty() && invalid.diagnostics.size()==1,"ambiguous category");
    for (const char* invalidName : std::array<const char*,3>{nullptr,"","mOd1"}) {
        const char* names[]{"Mod1",invalidName};
        const Category broken[]{domains[0],{"Region",names,1}};
        const auto rejected=CollectCategories(f.mods,broken,saved);
        Require(rejected.active.empty() && rejected.diagnostics.size()==1,"invalid base name");
    }
    // Confirm two different owners can use Alpha in independent domains
    // while removed owners keep their original region bit.
    R mapping;
    const nee::saved::Directory original{{old,12,8,256},{absent,13,9,512}};
    std::vector<Definition> selected;
    for (const auto& entry:first.active) if (entry.category=="Region") selected.push_back(entry);
    Require(R::Build(original,{},selected,mapping)==nee::saved::Status::Ok,"region claims rejected");
    Require(mapping.Saved().size()==3 && mapping.Saved()[0]==original[0] &&
            mapping.Saved()[1]==original[1] &&
            mapping.Saved()[2]==nee::saved::Entry{region,14,10,1024},"lost saved identity");
    const auto live=Collect(f.mods,reserved,saved,1);
    Require(live.active==std::vector{unique} && live.diagnostics.size()==9,
            "gated category leaked into live table");
}

void MixedRoundTrip() {
    using namespace nee::saved;
    using nee::test::base;
    using R=RegionMapping;
    Fixture f;
    std::string xml="<Enums>";
    for (unsigned i=0;i<90;++i) {
        const auto key="X"+std::to_string(100+i);
        xml+="<UniqueType Name='"+key+"'/>";
        if (i<25) xml+="<Region Name='"+key+"'/>";
    }
    f.Write(0,xml+"</Enums>");
    const Category domains[]{{"UniqueType",base,MaxEntries},{"Region",R::Names,R::Width-R::Names.size()}};
    const auto claims=CollectCategories(f.mods,domains,{});
    Require(claims.active.size()==113 && claims.diagnostics.size()==2,"independent overflow");
    std::vector<Definition> families,areas;
    for (const auto& row:claims.active)
        (row.category=="Region"?areas:families).push_back(row);
    Mapping unique;
    R regions;
    Require(Reconcile({},{},families,base,unique)==Status::Ok &&
            R::Build({},{},areas,regions)==Status::Ok,"fresh domains");
    Require(unique.Saved().size()==89 && regions.Saved().size()==24 &&
            regions.Saved().back().mask==0x80000000u,"last available slots");
    Bytes wire;
    Require(EncodeAll(unique.Saved(),regions.Saved(),base,wire)==Status::Ok,"encode claims");
    Directory u,r;
    Require(DecodeAll(wire,base,u,r)==Status::Ok && u==unique.Saved() && r==regions.Saved(),
            "mixed XML definitions lost");
    f.Write(0,"<Enums/>");
    f.Write(1,"<Enums><UniqueType Name='X100'/><Region Name='X100'/></Enums>");
    const Category full[]{{"UniqueType",base,0},{"Region",R::Names,0}};
    std::vector<Definition> known;
    for (const auto& table:{&u,&r}) for (const auto& row:*table) known.push_back(row.definition);
    auto absent=CollectCategories(f.mods,full,known);
    Require(absent.active.empty() && absent.diagnostics.size()==2,"owner takeover");
    for (const auto& line:absent.diagnostics)
        Require(line.find("reason=saved name unavailable to this owner")!=line.npos,
                "ownership conflict hidden by capacity");
    Require(Reconcile(u,{},{},base,unique)==Status::Ok &&
            R::Build(r,{},{},regions)==Status::Ok,"missing owner load");
    Bytes again;
    Require(EncodeAll(unique.Saved(),regions.Saved(),base,again)==Status::Ok && wire==again,
            "missing owner changed wire data");
    f.Write(0,xml+"</Enums>");
    f.Write(1,"<Enums/>");
    auto restored=CollectCategories(f.mods,full,known);
    Require(restored.active==claims.active && restored.diagnostics.size()==2,"owner reactivation");
    families.clear();
    areas.clear();
    for (const auto& row:restored.active)
        (row.category=="Region"?areas:families).push_back(row);
    Mapping returned;
    R returnedRegions;
    Require(Reconcile(u,unique.Process(),families,base,returned)==Status::Ok &&
            R::Build(r,regions.Process(),areas,returnedRegions)==Status::Ok,"reconcile returning owner");
    Bytes finalBytes;
    Require(EncodeAll(returned.Saved(),returnedRegions.Saved(),base,finalBytes)==Status::Ok &&
            finalBytes==wire,"returning owner changed wire data");
}

void AllocationRoundTrip() {
    using namespace nee::saved;
    using A=ItemAllocationMapping;
    const Category domains[]{{"ItemAllocation",A::Names,A::Width-A::Names.size()}};
    Fixture f;
    std::string xml="<Enums><ItemAllocation Name='Mod20'/><ItemAllocation Name='HEADQUARTER'/>";
    for (unsigned i=0;i<22;++i) xml+="<ItemAllocation Name='Group"+std::to_string(100+i)+"'/>";
    f.Write(0,xml+"</Enums>");
    const auto claims=CollectCategories(f.mods,domains,{});
    Require(claims.active.size()==21 && claims.diagnostics.size()==3,"allocation capacity or stock collision");
    A initial;
    Require(A::Build({},{},claims.active,initial)==Status::Ok && !initial.ReadOrdinal(43) &&
            !initial.ReadMask(1ull<<63),"new names became old input");
    for (unsigned i=0;i<43;++i)
        Require(initial.ReadId(A::Ids[i])==Numbers{A::Ids[i],i} &&
                initial.WriteOrdinal(i)==initial.ReadId(A::Ids[i]),"stock ID order");
    Require(initial.ReadId(17)==Numbers{17,5} && !initial.ReadId(13) && !initial.ReadId(32) &&
            !initial.ReadId(65535) && !initial.ReadOrdinal(64),"gap or sentinel reused");
    const auto& original=initial.Saved();
    Require(original.front().id==57 && original.back().id==77 &&
            original.back().mask==0x8000000000000000ull,"last allocation bit");
    Bytes wire;
    Require(EncodeAll({},{},nee::test::base,wire,original)==Status::Ok,"allocation output");
    Directory u,r,items;
    Require(DecodeAll(wire,nee::test::base,u,r,&items)==Status::Ok && items==original,"allocation input");

    // A different launch has already bound the last name to its first slot.
    A restarted,restored;
    Require(A::Build({},{},std::array{claims.active.back()},restarted)==Status::Ok &&
            A::Build(items,restarted.Process(),{},restored)==Status::Ok,"missing allocation owners");
    Require(restored.ReadMask(0)==0 && restored.ReadMask(UINT64_MAX)==UINT64_MAX &&
            restored.ReadMask(1ull<<63)==(1ull<<43) && restored.ReadId(77)==Numbers{57,43},
            "high bit did not move to first slot");
    for (unsigned i=0;i<64;++i) {
        const auto mask=(1ull<<i)|1;
        const auto mapped=restored.ReadMask(mask);
        Require(mapped && restored.WriteMask(*mapped)==mask,"non-invertible allocation mask");
    }
    f.Write(0,"<Enums/>");
    f.Write(1,"<Enums><ItemAllocation Name='GROUP120'/></Enums>");
    const Category full[]{{"ItemAllocation",A::Names,0}};
    auto rejected=CollectCategories(f.mods,full,claims.active);
    Require(rejected.active.empty() && rejected.diagnostics.size()==1 &&
            rejected.diagnostics.front().find("saved name unavailable")!=std::string::npos,"stolen owner");
    f.Write(1,"<Enums/>");
    f.Write(0,xml+"</Enums>");
    auto returning=CollectCategories(f.mods,full,claims.active);
    A result;
    Bytes again;
    Require(returning.active==claims.active && A::Build(items,restored.Process(),returning.active,result)==Status::Ok &&
            EncodeAll({},{},nee::test::base,again,result.Saved())==Status::Ok && wire==again,"changed on return");
}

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
        MixedCategories();
        MixedRoundTrip();
        AllocationRoundTrip();
        puts("enums.xml registration passed");
        return 0;
    } catch (const std::exception& e) {
        fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}
