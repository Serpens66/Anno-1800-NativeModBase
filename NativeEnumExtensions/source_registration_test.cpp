#include "source_registration.h"
#include <Windows.h>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <stdexcept>

namespace {
namespace fs = std::filesystem;
using nee::SourceRegistration;
using nee::registration::Source;

void Require(bool pass, const char* message) {
    if (!pass) throw std::runtime_error(message);
}

struct Host {
    std::vector<NmbEnumAddition> table;
    std::vector<Source> mods;
    std::vector<std::string> log;
    unsigned calls{}, last{};
    int failSource = -1;
    bool reject{};
    static inline Host* current{};
    static void __cdecl Log(const char* line) { current->log.emplace_back(line); }
    static int __cdecl SourceAt(uint32_t i, char* id, uint32_t bytes, wchar_t* path, uint32_t chars) {
        if (i >= current->mods.size() || int(i) == current->failSource) return 0;
        const auto& mod = current->mods[i];
        return bytes == 256 && chars == 32768 && !strcpy_s(id, bytes, mod.modId.c_str()) &&
            !wcscpy_s(path, chars, mod.root.c_str());
    }
    static int __cdecl Entry(uint32_t i, NmbEnumAddition* out) {
        if (i >= current->table.size()) return 0;
        *out = current->table[i];
        return 1;
    }
    static int __cdecl Submit(const NmbEnumAddition* rows, uint32_t count) {
        ++current->calls;
        current->last = count;
        if ((!count) != (!rows) || current->reject) return 0;
        if (count) current->table.insert(current->table.end(), rows, rows + count);
        return 1;
    }
    Host() {
        current = this;
        constexpr const char* fixed[]{"None","VisitorHarbor","Monument01","Headquarter","CoalHarbor","OilHarbor",
            "WorkforceConnector","Palace","PalaceMinistry","ResearchCenter","Dockland","TourismMonument",
            "HighLifeMonument","Hacienda","AirshipPlatform","PostModule","AirshipPlatformItemTransferModule",
            "AirshipPlatformWorkforceTransferModule"};
        constexpr uint16_t ids[]{0,1,2,7,17,18,21,30,33,34,36,37,38,39,41,42,43,44};
        for (unsigned i = 0; i < nee::saved::FirstOrdinal; ++i) {
            NmbEnumAddition row{};
            if (i < std::size(fixed)) {
                strcpy_s(row.name, fixed[i]);
                row.id = ids[i];
            } else {
                sprintf_s(row.name, "Mod%u", i - 17);
                row.id = static_cast<uint16_t>(i + 27);
            }
            table.push_back(row);
        }
    }
    void Send(SourceRegistration& receiver, uint32_t limit = 127, bool bad = false) {
        calls = last = 0;
        log.clear();
        NmbEnumSources pass{sizeof pass, NMB_ENUM_SOURCES_VERSION, static_cast<uint32_t>(mods.size()),
            static_cast<uint32_t>(table.size()), limit, SourceAt, Entry, Submit};
        NmbEvent event{sizeof event, sizeof pass, NMB_CAP_ENUM_SOURCES, 0, &pass};
        if (bad) --event.payload_size;
        Require(SourceRegistration::Receive(&event, &receiver) == NMB_VOTE_NONE, "unexpected policy vote");
    }
};

struct Fixture {
    fs::path directory = fs::current_path() / ("enum-source-" + std::to_string(GetCurrentProcessId()));
    Source a{"alpha", directory / "one"}, b{"beta", directory / "two"};
    Fixture() {
        Require(fs::create_directory(directory), "fixture already exists");
        for (const auto* mod : {&a, &b}) fs::create_directory(mod->root);
    }
    ~Fixture() {
        std::error_code ec;
        for (const auto* mod : {&a, &b}) {
            fs::remove(mod->root / L"enums.xml", ec);
            fs::remove(mod->root, ec);
        }
        fs::remove(directory, ec);
    }
    void Write(const Source& source, const std::string& xml) {
        std::ofstream out(source.root / L"enums.xml", std::ios::binary);
        out << xml;
        out.close();
        Require(out.good(), "could not write fixture");
    }
};
}

int main() try {
    Fixture files;
    Host host;
    SourceRegistration receiver(Host::Log);
    files.Write(files.a, R"(<Enums><UniqueType Name="Zulu"/><UniqueType Name="Mod21"/></Enums>)");
    files.Write(files.b, R"(<Enums><UniqueType Name="Apple"/></Enums>)");
    host.mods = {files.a, files.b};
    host.Send(receiver, 127, true);
    Require(!host.calls && !host.log.empty(), "short event");
    host.Send(receiver, 128);
    Require(!host.calls && !host.log.empty(), "out of range limit");
    host.failSource = 1;
    host.Send(receiver);
    Require(!host.calls && !host.log.empty(), "submitted a partial list");
    host.failSource = -1;
    host.reject = true;
    host.Send(receiver);
    Require(host.calls == 1 && host.last == 2 && receiver.ProposedProcess().empty() &&
        receiver.ProposedActive().empty(), "rejected state leaked");
    host.reject = false;
    host.Send(receiver);
    Require(host.calls == 1 && host.table.size() == 42 && host.log.size() == 1, "initial transaction");
    Require(!strcmp(host.table[40].name, "Apple") && host.table[40].id == 67 &&
            !strcmp(host.table[41].name, "Zulu") && host.table[41].id == 68, "wrong assignment");
    auto first = receiver.ProposedProcess();
    Require(first.size() == 2 && first[0].definition.modId == "beta" && first[0].ordinal == 40 &&
        first[1].definition.modId == "alpha" && first[1].ordinal == 41, "lost owners");
    std::reverse(host.mods.begin(), host.mods.end());
    host.Send(receiver);
    Require(host.calls == 1 && !host.last && receiver.ProposedProcess() == first, "order-dependent reload");

    host.mods.clear();
    host.Send(receiver);
    Require(host.calls == 1 && !host.last && receiver.ProposedActive().empty() &&
        receiver.ProposedProcess() == first, "removed source reused");
    host.mods = {files.a};
    files.Write(files.a, R"(<Enums><UniqueType Name="apple"/><UniqueType Name="zULU"/><UniqueType Name="Aardvark"/></Enums>)");
    host.Send(receiver, 42);
    Require(host.calls == 1 && !host.last && host.log.size() == 2 &&
        receiver.ProposedActive().size() == 1 && receiver.ProposedActive()[0] == first[1].definition,
        "owner, spelling or capacity");
    host.Send(receiver);
    Require(host.calls == 1 && host.last == 1 && host.table[42].id == 69 &&
        !strcmp(host.table[42].name, "Aardvark") && receiver.ProposedActive().size() == 2, "append");
    auto process = receiver.ProposedProcess();
    host.mods.clear();
    host.table[40].id = 82;
    host.Send(receiver);
    Require(!host.calls && !host.log.empty(), "changed dynamic ID");
    host.table[40].id = 67;
    host.table[41].name[0] = 'Y';
    host.Send(receiver);
    Require(!host.calls && !host.log.empty(), "changed dynamic name");
    host.table[41].name[0] = 'Z';
    std::swap(host.table[1], host.table[2]);
    host.Send(receiver);
    Require(!host.calls && !host.log.empty(), "changed base order");
    std::swap(host.table[1], host.table[2]);
    host.table.pop_back();
    host.Send(receiver);
    Require(!host.calls && !host.log.empty() && receiver.ProposedProcess() == process &&
        receiver.ProposedActive().size() == 2, "shortened host prefix");
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "%s\n", e.what());
    return 1;
}
