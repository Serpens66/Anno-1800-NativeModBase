#include "saved_directory.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <stdexcept>

namespace {
using namespace nee::saved;
constexpr const char* base[]{"None","VisitorHarbor","Monument01","Headquarter","CoalHarbor","OilHarbor",
    "WorkforceConnector","Palace","PalaceMinistry","ResearchCenter","Dockland","TourismMonument","HighLifeMonument",
    "Hacienda","AirshipPlatform","PostModule","AirshipPlatformItemTransferModule","AirshipPlatformWorkforceTransferModule",
    "Mod1","Mod2","Mod3","Mod4","Mod5","Mod6","Mod7","Mod8","Mod9","Mod10","Mod11","Mod12","Mod13","Mod14","Mod15",
    "Mod16","Mod17","Mod18","Mod19","Mod20","Mod21","Mod22"};
const Definition a{"a", "UniqueType", "X"}, b{"b", "UniqueType", "Alpha"}, c{"c", "UniqueType", "Zulu"};
const Directory sample{{a,67,40}};

void Require(bool pass, const char* message) {
    if (!pass) throw std::runtime_error(message);
}

Bytes Hex(std::string_view hex) {
    auto nibble = [](char ch) { return ch <= '9' ? ch-'0' : ch-'a'+10; };
    Bytes bytes;
    for (std::size_t i = 0; i < hex.size(); i += 2)
        bytes.push_back(static_cast<std::uint8_t>(16*nibble(hex.at(i)) + nibble(hex.at(i+1))));
    return bytes;
}

void Wire() {
    // Independent Python struct.pack("<II3B",...) + strings + pack("<IIQ",...)
    // under b"NEE\0" with zlib.crc32 appended as a little endian DWORD.
    const auto golden = Hex("4e4545000100000001000000010a0161556e69717565547970655843000000280000000000000000000000be902a2b");
    Bytes out;
    Directory restored;
    Require(Encode(sample,base,out)==Status::Ok && out==golden, "wire format mismatch");
    Require(Decode(golden,base,restored)==Status::Ok && restored==sample, "golden sample");
    for (std::size_t i=0; i<golden.size(); ++i) {
        Require(Decode(std::span(golden).first(i),base,restored)!=Status::Ok && restored==sample, "truncation");
        auto bytes=golden;
        bytes[i]^=1;
        Require(Decode(bytes,base,restored)!=Status::Ok && restored==sample, "undetected damage");
    }
    out[4]=2;
    Require(Decode(out,base,restored)==Status::UnsupportedVersion && restored==sample, "future version");
    for (const auto* bytes : {
        "4e454500010000000100000033bc1d09",
        "4e4545000100000001000000010a0161556e6971756554797065584300000028000000000000000000000000965bf0fe",
        "4e4545000100000001000000ff0a0161556e69717565547970655843000000280000000000000000000000e77c9f82"})
        Require(Decode(Hex(bytes),base,restored)==Status::Malformed && restored==sample, "bad length or tail");
    Require(Decode(Hex("4e4545000100000058000000010a0161556e6971756554797065584300000028000000000000000000000055759385"),
                   base,restored)==Status::Full && restored==sample, "excessive row count");
    for (const auto* bytes : {
        "4e4545000100000001000000010a01ff556e69717565547970655843000000280000000000000000000000482998e2",
        "4e4545000100000001000000010a0100556e6971756554797065584300000028000000000000000000000043895f71",
        "4e4545000100000001000000010a0161556e69717565547970655843000000280000000100000000000000209080e7",
        "4e4545000100000001000000010a0161556e697175655479706558430000002800000000000000000000809e1392c6",
        "4e4545000100000001000000010a0161556e697175655479706558420000002800000000000000000000002f014285",
        "4e4545000100000001000000010a0161556e69717565547970655843000000270000000000000000000000cf0fbe59",
        "4e4545000100000001000000010a0461556e69717565547970654e6f6e6543000000280000000000000000000000a07ae99f"})
        Require(Decode(Hex(bytes),base,restored)==Status::InvalidEntry && restored==sample, "semantic check");
    Require(Decode(Hex("4e4545000100000001000000010a016141747461636b547970655843000000280000000000000000000000a2f4658c"),
                   base,restored)==Status::UnsupportedCategory && restored==sample, "unknown category");
    Require(Decode(golden,{},restored)==Status::InvalidBase && restored==sample, "missing base");
    out=golden;
    out.resize(1024*1024);
    Require(Decode(out,base,restored)==Status::Malformed && restored==sample, "oversize");
    Require(Encode({},base,out)==Status::Ok && Decode(out,base,restored)==Status::Ok && restored.empty(), "empty directory");
}

void Validation() {
    const Bytes initial{4,5};
    auto reject = [&](Directory rows) {
        Bytes bytes=initial;
        Require(Encode(rows,base,bytes)!=Status::Ok && bytes==initial, "invalid row serialized");
    };
    for (auto name : {"none","Mod20","MOD21","Mod22","Palace","INVALID","count","1abc","a-b",""})
        reject({{{"owner","UniqueType",name},67,40}});
    for (const std::string& id : std::array<std::string,5>{"", "line\nbreak", std::string("a\0b",3),
                                                         "\xc0\xaf",std::string(256,'a')})
        reject({{{id,"UniqueType","Valid"},67,40}});
    reject({{a,67,40},{b,67,41}});
    reject({{a,67,40},{b,68,40}});
    reject({{a,67,40},{b,68,42}});
    reject({{a,67,40},{{"other","UniqueType","x"},68,41}});
    reject({{a,65535,40}});
    reject({{a,65536,40}});
    reject({{a,65,40}});
    reject({{a,67,38}});
    reject({{a,67,40,1}});
    Mapping result;
    Require(Reconcile({{a,65534,40}}, {}, std::array{b}, base,result)==Status::IdExhausted, "wrapped ID");
    Require(Reconcile({}, {}, std::array{a,a}, base,result)==Status::Duplicate, "duplicate claim");
}

void Lifecycle() {
    Mapping first, other, resumed, clean;
    Require(Reconcile({}, {}, std::array{c,a}, base,first)==Status::Ok, "initial registration");
    const Directory original{{a,67,40},{c,68,41}};
    Require(first.Saved()==original && first.Process()==original, "canonical allocation");
    Require(Reconcile({}, {}, std::array{a,c},base,other)==Status::Ok && other.Saved()==original,
            "registration order changed the directory");
    Bytes savedA, reversed;
    Require(Encode(first.Saved(),base,savedA)==Status::Ok &&
            Encode({original[1],original[0]},base,reversed)==Status::Ok && savedA==reversed, "unstable row order");
    Require(Reconcile(sample,first.Process(), std::array{a,b},base,resumed)==Status::Ok, "add after older save");
    Require(resumed.Saved()==Directory{{a,67,40},{b,68,41}} && !resumed.FromProcessId(68), "unrelated name leaked");
    Require(Reconcile({{b,67,40}},first.Process(), {},base,other)==Status::Ok, "independent world");
    Require(other.FromSavedId(67)==Numbers{69,42} && other.FromSavedOrdinal(40)==Numbers{69,42} &&
            other.FromProcessId(69)==Numbers{67,40} && other.FromProcessOrdinal(42)==Numbers{67,40}, "B translation");
    Require(!other.FromProcessId(67) && !other.FromSavedId(69) && !other.FromSavedId(66) &&
            !other.FromSavedOrdinal(39) && !other.FromProcessOrdinal(0xffff), "numeric fallback");
    Directory loaded;
    Require(Decode(savedA,base,loaded)==Status::Ok &&
            Reconcile(loaded,other.Process(),std::array{b,a},base,resumed)==Status::Ok, "return to A");
    const Directory extended{{a,67,40},{c,68,41},{b,69,42}};
    Require(resumed.Saved()==extended && resumed.FromSavedId(68)==Numbers{68,41}, "removed owner was reused");
    Bytes backup;
    Require(Encode(resumed.Saved(),base,backup)==Status::Ok &&
            Decode(backup,base,loaded)==Status::Ok, "exit backup");
    const Definition nonAsciiOwner{"M\xc3\xb6" "d", "UniqueType", "Utf8Owner"};
    const Directory utf8{{nonAsciiOwner,67,40}};
    Directory roundTrip;
    Require(Encode(utf8,base,backup)==Status::Ok && Decode(backup,base,roundTrip)==Status::Ok &&
            roundTrip==utf8, "UTF-8 owner");
    const Directory preassigned{{b,100,40},{a,77,41}};
    Require(Reconcile(loaded,preassigned,std::array{a,b},base,clean)==Status::Ok, "clean process");
    Require(clean.FromSavedId(68)==Numbers{101,42} && clean.FromProcessOrdinal(42)==Numbers{68,41},
            "absent mod translation");
    Require(clean.FromSavedOrdinal(40)==Numbers{77,41} && clean.FromProcessId(100)==Numbers{69,42},
            "non-contiguous IDs");
    const Definition returned{"c","UniqueType","ZULU"}, thief{"z","UniqueType","zuLu"};
    Require(Reconcile(clean.Saved(),clean.Process(),std::array{b,returned,a},base,clean)==Status::Ok &&
            clean.Saved()==extended, "owner return and original spelling");
    Require(Reconcile(clean.Saved(),clean.Process(),std::array{thief},base,clean)==Status::OwnerConflict &&
            clean.Saved()==extended && clean.FromSavedId(68)==Numbers{101,42}, "failed candidate changed A");
    Require(Reconcile(clean.Saved(),{{thief,67,40}}, {},base,clean)==Status::OwnerConflict &&
            clean.Saved()==extended, "wrong process owner");
}

void Capacity() {
    Directory rows;
    for (unsigned i=0; i<MaxEntries; ++i) {
        auto name=std::to_string(i);
        name.insert(0,63-name.size(),'A');
        rows.push_back({{std::string(MaxOwnerBytes,'x'),"UniqueType",name},FirstId+i,FirstOrdinal+i});
    }
    Bytes bytes;
    Directory restored;
    Require(Encode(rows,base,bytes)==Status::Ok && bytes.size()==30205 &&
            Decode(bytes,base,restored)==Status::Ok && rows==restored, "maximum payload");
    Mapping pending;
    Require(Reconcile(rows,{}, {},base,pending)==Status::Ok && pending.Process()==rows, "full restore");
    Require(Reconcile(rows,{},std::array{a},base,pending)==Status::Full && pending.Saved()==rows, "save overflow");
    Require(Reconcile(sample,rows,{},base,pending)==Status::Full && pending.Saved()==rows, "process overflow");
}
}

int main() {
    try { Wire(); Validation(); Lifecycle(); Capacity(); }
    catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return 1; }
    return 0;
}
