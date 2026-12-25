#include "test_unique_names.h"
#include "region_menus.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <stdexcept>

namespace {
using namespace nee::saved;
using nee::test::base;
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

void Categories() {
    // Independent struct.pack and zlib.crc32 vectors. Both X rows have
    // owner a and ID 67. Only the category distinguishes their identity.
    const auto golden=Hex("4e4545000200000002000000010a0161556e6971756554797065584300000028000000000000000000000001060161526567696f6e58430000000800000000010000000000009e32b50e");
    const Directory region{{{"a","Region","X"},67,8,256}};
    Directory one,two;
    Bytes bytes;
    Require(EncodeAll(sample,region,base,bytes)==Status::Ok && bytes==golden,"combined wire");
    Require(DecodeAll(bytes,base,one,two)==Status::Ok && one==sample && two==region,"shared ID");
    Require(Decode(bytes,base,one)==Status::UnsupportedVersion && one==sample,"silent downgrade");
    Require(DecodeAll(bytes,base,one,one)==Status::Malformed && one==sample,"aliased outputs");
    for (std::size_t i=0;i<golden.size();++i) {
        Require(DecodeAll(std::span(golden).first(i),base,one,two)!=Status::Ok,"combined truncation");
        auto damaged=golden;
        damaged[i]^=1;
        Require(DecodeAll(damaged,base,one,two)!=Status::Ok && one==sample && two==region,"partial import");
    }
    for (const auto* invalid : {
        "4e454500020000000200000001060161526567696f6e5843000000080000000001000000000000010a0161556e697175655479706558430000002800000000000000000000008c9a17d6",
        "4e4545000200000002000000010a0161556e6971756554797065584300000028000000000000000000000001060161526567696f6e584300000008000000000200000000000003285d3f",
        "4e4545000200000001000000010a0161556e69717565547970655843000000280000000000000000000000458cb1f8",
        "4e454500010000000100000001060161526567696f6e584300000008000000000100000000000037b94777"})
        Require(DecodeAll(Hex(invalid),base,one,two)!=Status::Ok && one==sample && two==region,"wrong group or mask");
    Require(EncodeAll(sample,sample,base,bytes)==Status::UnsupportedCategory && bytes==golden,"invalid second table");
    Require(EncodeAll({},region,base,bytes)==Status::Ok &&
        bytes==Hex("4e454500020000000100000001060161526567696f6e58430000000800000000010000000000002e8794fc") &&
        DecodeAll(bytes,base,one,two)==Status::Ok && one.empty() && two==region,"region only");
    Require(Encode(sample,base,bytes)==Status::Ok && DecodeAll(bytes,base,one,two)==Status::Ok &&
        one==sample && two.empty(),"stale region in old save");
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

void InputDomain() {
    Mapping first, next, legacy;
    const Directory process{{b,67,40},{a,68,41}};
    Require(Reconcile(sample,process,std::array{b},base,first)==Status::Ok,"append B");
    Require(first.ReadId(67)==Numbers{68,41} && first.ReadOrdinal(40)==Numbers{68,41},"existing A");
    Require(!first.ReadId(68) && !first.ReadOrdinal(41) && first.FromProcessOrdinal(40)==Numbers{68,41},
            "new B must be write-only in the incoming archive");
    Require(!first.ReadId(0xffff) && !first.ReadOrdinal(0xffffffff) && !first.ReadOrdinal(39),"bounds");
    Require(Reconcile({},process,std::array{b,a},base,legacy)==Status::Ok &&
            !legacy.ReadId(67) && !legacy.ReadOrdinal(41),"no inference without saved definitions");
    Require(Reconcile(first.Saved(),process,{},base,next)==Status::Ok &&
            next.ReadId(68)==Numbers{67,40} && next.ReadOrdinal(41)==Numbers{67,40} &&
            !first.ReadId(68),"reopening the extended directory must not alter the previous reader");
}

void AllSlotPairs() {
    // Every save slot visits every process slot. Deliberately separate wire IDs
    // from ordinals so a positional shortcut cannot pass the reverse lookup.
    constexpr auto count = static_cast<std::uint32_t>(MaxEntries);
    Directory archive;
    for (std::uint32_t i=0; i<count; ++i)
        archive.push_back({{"Owner"+std::to_string(i),"UniqueType","Family"+std::to_string(i)},
                           0xfffeu-2*i, FirstOrdinal+i});
    for (std::uint32_t shift=0; shift<count; ++shift) {
        Directory process;
        for (std::uint32_t j=0; j<count; ++j)
            process.push_back({archive[(j+shift)%count].definition,FirstId+j,FirstOrdinal+j});
        Mapping world;
        Require(Reconcile(archive,process,{},base,world)==Status::Ok &&
                world.Saved()==archive && world.Process()==process,"full directory changed");
        for (std::uint32_t i=0; i<count; ++i) {
            const auto j=(i+count-shift)%count;
            const Numbers wire{archive[i].id,archive[i].ordinal}, live{FirstId+j,FirstOrdinal+j};
            Require(world.ReadId(wire.id)==live && world.ReadOrdinal(wire.ordinal)==live &&
                    world.FromProcessId(live.id)==wire && world.FromProcessOrdinal(live.ordinal)==wire &&
                    !world.ReadId(live.id) && !world.FromProcessId(wire.id),"slot translation");
        }
    }
}

void Menus() {
    // Independent Python struct.pack and zlib.crc32, including malformed
    // records with a valid checksum for the length and identity checks.
    const auto golden=Hex("4e454500030000002b0000004e454500020000000100000001060161526567696f6e4e0c0000000800000000010000000000009b3865ec010000000f0000000c00000033221100bbaa99880100000001000000000000000000000000000000000000000000000000000000000000000000000000000000000000006745238101c203000000c403000001f664d9f3");
    Directory areas{{{"a","Region","N"},12,8,256}};
    RegionMenu menu{0x8899aabb00112233ull};
    menu.buttons[8]={0x81234567u,1};
    menu.left={{962,0}};
    menu.right={{964,1}};
    const std::vector<SavedMenu> records{{15,12,menu}};
    Bytes encoded;
    Require(EncodeWorld({},areas,records,base,encoded)==Status::Ok && encoded==golden,"menu bytes");
    Directory u,r;
    std::vector<SavedMenu> restored;
    Require(DecodeWorld(golden,base,u,r,restored)==Status::Ok && u.empty() &&
            r==areas && restored==records,"menu decode");
    Require(DecodeAll(golden,base,u,r)==Status::UnsupportedVersion,"lost menu data");
    u=sample;
    auto reject=[&](std::span<const uint8_t> bytes) {
        Require(DecodeWorld(bytes,base,u,r,restored)!=Status::Ok && u==sample &&
                r==areas && restored==records,"bad menu changed outputs");
    };
    for (size_t i=0;i<golden.size();++i) {
        reject(std::span(golden).first(i));
        auto bytes=golden;
        bytes[i]^=1;
        reject(bytes);
    }
    struct Change { size_t offset; uint32_t value,crc; };
    for (Change change:std::array<Change,10>{{{8,UINT32_MAX,0xd261c2ca},{55,0,0xf5a6b008},
            {55,385,0xb3b0f631},{59,16,0x8daff6dd},{63,11,0x6bd238e6},{63,13,0x0f87a36b},
            {75,UINT32_MAX,0xb43f2b31},{79,UINT32_MAX,0xa3aff358},{79,0,0x9a956107},{75,2,0x020cdb92}}}) {
        auto bytes=golden;
        for (size_t j=0;j<4;++j) {
            bytes[change.offset+j]=uint8_t(change.value>>(8*j));
            bytes[bytes.size()-4+j]=uint8_t(change.crc>>(8*j));
        }
        reject(bytes);
    }
    auto invalid=records;
    invalid.push_back(records.front());
    Require(EncodeWorld({},areas,invalid,base,encoded)==Status::InvalidEntry && encoded==golden,"duplicate menu");
    invalid.back().peer=0;
    Require(EncodeWorld({},areas,invalid,base,encoded)==Status::InvalidEntry && encoded==golden,"unordered menu");
    Require(EncodeWorld(sample,{},{},base,encoded)==Status::Ok &&
            DecodeWorld(encoded,base,u,r,restored)==Status::Ok && u==sample && r.empty() && restored.empty(),
            "old format retained menus");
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
    Directory regions,decoded;
    for (unsigned i=0;i<24;++i)
        regions.push_back({{rows[i].definition.modId,"Region",rows[i].definition.name},FirstId+i,8+i,1ull<<(8+i)});
    Require(EncodeAll(rows,regions,base,bytes)==Status::Ok && bytes.size()==38437 &&
        DecodeAll(bytes,base,restored,decoded)==Status::Ok && restored==rows && decoded==regions,"full combined");
    std::vector<SavedMenu> menus{{15,FirstId,{}}};
    menus.front().value.left.resize(202010,{962,1});
    std::vector<SavedMenu> read;
    Require(EncodeWorld(rows,regions,menus,base,bytes)==Status::Ok && bytes.size()==1048576 &&
            DecodeWorld(bytes,base,restored,decoded,read)==Status::Ok &&
            read==menus && restored==rows && decoded==regions,"maximum combined world");
    menus.front().value.right.push_back({964,0});
    const auto prior=bytes;
    Require(EncodeWorld({},regions,menus,base,bytes)==Status::Full && bytes==prior,
            "menu overflow consumed directory reserve");
    Mapping pending;
    Require(Reconcile(rows,{}, {},base,pending)==Status::Ok && pending.Process()==rows, "full restore");
    Require(Reconcile(rows,{},std::array{a},base,pending)==Status::Full && pending.Saved()==rows, "save overflow");
    Require(Reconcile(sample,rows,{},base,pending)==Status::Full && pending.Saved()==rows, "process overflow");
}
}

int main() {
    try { Wire(); Categories(); Validation(); Lifecycle(); InputDomain(); AllSlotPairs(); Menus(); Capacity(); }
    catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return 1; }
    return 0;
}
