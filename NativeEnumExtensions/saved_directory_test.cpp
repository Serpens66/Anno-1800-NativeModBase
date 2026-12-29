#include "test_unique_names.h"
#include "region_menus.h"
#include "fixed_region_menus.h"
#include "fixed_menu_callback.h"
#include "difficulty_callback.h"
#include "free_area_mapping.h"
#include "overlap_mapping.h"
#include "exclusive_mapping.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <stdexcept>

namespace {
using namespace nee::saved;
using nee::test::base;
const Definition a{"a", "UniqueType", "X"}, b{"b", "UniqueType", "Alpha"}, c{"c", "UniqueType", "Zulu"};
const Directory sample{{a,67,38}};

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
    const auto golden = Hex("4e4545000100000001000000010a0161556e69717565547970655843000000260000000000000000000000a0431bc2");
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
        "4e4545000100000001000000010a0161556e697175655479706558430000002600000000000000000000000026571604",
        "4e4545000100000001000000ff0a0161556e69717565547970655843000000260000000000000000000000f9afae6b"})
        Require(Decode(Hex(bytes),base,restored)==Status::Malformed && restored==sample, "bad length or tail");
    Require(Decode(Hex("4e454500010000005a000000010a0161556e697175655479706558430000002600000000000000000000009a8fef28"),
                   base,restored)==Status::Full && restored==sample, "excessive row count");
    for (const auto* bytes : {
        "4e4545000100000001000000010a01ff556e6971756554797065584300000026000000000000000000000056faa90b",
        "4e4545000100000001000000010a0100556e697175655479706558430000002600000000000000000000005d5a6e98",
        "4e4545000100000001000000010a0161556e697175655479706558430000002600000001000000000000003e43b10e",
        "4e4545000100000001000000010a0161556e6971756554797065584300000026000000000000000000008080c0a32f",
        "4e4545000100000001000000010a0161556e6971756554797065584200000026000000000000000000000031d2736c",
        "4e4545000100000001000000010a0161556e69717565547970655843000000250000000000000000000000509185b5",
        "4e4545000100000001000000010a0461556e69717565547970654e6f6e6543000000260000000000000000000000bea9d876"})
        Require(Decode(Hex(bytes),base,restored)==Status::InvalidEntry && restored==sample, "semantic check");
    Require(Decode(Hex("4e4545000100000001000000010a016141747461636b547970655843000000260000000000000000000000bc275465"),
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
    const auto golden=Hex("4e4545000200000002000000010a0161556e6971756554797065584300000026000000000000000000000001060161526567696f6e5843000000080000000001000000000000a25a296b");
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
        "4e454500020000000200000001060161526567696f6e5843000000080000000001000000000000010a0161556e697175655479706558430000002600000000000000000000009249263f",
        "4e4545000200000002000000010a0161556e6971756554797065584300000026000000000000000000000001060161526567696f6e58430000000800000000020000000000003f40c15a",
        "4e4545000200000001000000010a0161556e697175655479706558430000002600000000000000000000005b5f8011",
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
    static_assert(FirstOrdinal==38 && FirstId==67 && MaxEntries==89);
    const Directory formerDemo{{{"owner","UniqueType","Mod21"},67,38},
                               {{"owner","UniqueType","Mod22"},68,39}};
    Bytes encoded;
    Directory decoded;
    Require(Encode(formerDemo,base,encoded)==Status::Ok && Decode(encoded,base,decoded)==Status::Ok &&
            decoded==formerDemo,"former demo names should be available");
    const Bytes initial{4,5};
    auto reject = [&](Directory rows) {
        Bytes bytes=initial;
        Require(Encode(rows,base,bytes)!=Status::Ok && bytes==initial, "invalid row serialized");
    };
    for (auto name : {"none","Mod20","Palace","INVALID","count","1abc","a-b",""})
        reject({{{"owner","UniqueType",name},67,38}});
    for (const std::string& id : std::array<std::string,5>{"", "line\nbreak", std::string("a\0b",3),
                                                         "\xc0\xaf",std::string(256,'a')})
        reject({{{id,"UniqueType","Valid"},67,38}});
    reject({{a,67,38},{b,67,39}});
    reject({{a,67,38},{b,68,38}});
    reject({{a,67,38},{b,68,40}});
    reject({{a,67,38},{{"other","UniqueType","x"},68,39}});
    reject({{a,65535,38}});
    reject({{a,65536,38}});
    reject({{a,65,38}});
    reject({{a,67,37}});
    reject({{a,67,38,1}});
    Mapping result;
    Require(Reconcile({{a,65534,38}}, {}, std::array{b}, base,result)==Status::IdExhausted, "wrapped ID");
    Require(Reconcile({}, {}, std::array{a,a}, base,result)==Status::Duplicate, "duplicate claim");
}

void Lifecycle() {
    Mapping first, other, resumed, clean;
    Require(Reconcile({}, {}, std::array{c,a}, base,first)==Status::Ok, "initial registration");
    const Directory original{{a,67,38},{c,68,39}};
    Require(first.Saved()==original && first.Process()==original, "canonical allocation");
    Require(Reconcile({}, {}, std::array{a,c},base,other)==Status::Ok && other.Saved()==original,
            "registration order changed the directory");
    Bytes savedA, reversed;
    Require(Encode(first.Saved(),base,savedA)==Status::Ok &&
            Encode({original[1],original[0]},base,reversed)==Status::Ok && savedA==reversed, "unstable row order");
    Require(Reconcile(sample,first.Process(), std::array{a,b},base,resumed)==Status::Ok, "add after older save");
    Require(resumed.Saved()==Directory{{a,67,38},{b,68,39}} && !resumed.FromProcessId(68), "unrelated name leaked");
    Require(Reconcile({{b,67,38}},first.Process(), {},base,other)==Status::Ok, "independent world");
    Require(other.FromSavedId(67)==Numbers{69,40} && other.FromSavedOrdinal(38)==Numbers{69,40} &&
            other.FromProcessId(69)==Numbers{67,38} && other.FromProcessOrdinal(40)==Numbers{67,38}, "B translation");
    Require(!other.FromProcessId(67) && !other.FromSavedId(69) && !other.FromSavedId(66) &&
            !other.FromSavedOrdinal(37) && !other.FromProcessOrdinal(0xffff), "numeric fallback");
    Directory loaded;
    Require(Decode(savedA,base,loaded)==Status::Ok &&
            Reconcile(loaded,other.Process(),std::array{b,a},base,resumed)==Status::Ok, "return to A");
    const Directory extended{{a,67,38},{c,68,39},{b,69,40}};
    Require(resumed.Saved()==extended && resumed.FromSavedId(68)==Numbers{68,39}, "removed owner was reused");
    Bytes backup;
    Require(Encode(resumed.Saved(),base,backup)==Status::Ok &&
            Decode(backup,base,loaded)==Status::Ok, "exit backup");
    const Definition nonAsciiOwner{"M\xc3\xb6" "d", "UniqueType", "Utf8Owner"};
    const Directory utf8{{nonAsciiOwner,67,38}};
    Directory roundTrip;
    Require(Encode(utf8,base,backup)==Status::Ok && Decode(backup,base,roundTrip)==Status::Ok &&
            roundTrip==utf8, "UTF-8 owner");
    const Directory preassigned{{b,100,38},{a,77,39}};
    Require(Reconcile(loaded,preassigned,std::array{a,b},base,clean)==Status::Ok, "clean process");
    Require(clean.FromSavedId(68)==Numbers{101,40} && clean.FromProcessOrdinal(40)==Numbers{68,39},
            "absent mod translation");
    Require(clean.FromSavedOrdinal(38)==Numbers{77,39} && clean.FromProcessId(100)==Numbers{69,40},
            "non-contiguous IDs");
    const Definition returned{"c","UniqueType","ZULU"}, thief{"z","UniqueType","zuLu"};
    Require(Reconcile(clean.Saved(),clean.Process(),std::array{b,returned,a},base,clean)==Status::Ok &&
            clean.Saved()==extended, "owner return and original spelling");
    Require(Reconcile(clean.Saved(),clean.Process(),std::array{thief},base,clean)==Status::OwnerConflict &&
            clean.Saved()==extended && clean.FromSavedId(68)==Numbers{101,40}, "failed candidate changed A");
    Require(Reconcile(clean.Saved(),{{thief,67,38}}, {},base,clean)==Status::OwnerConflict &&
            clean.Saved()==extended, "wrong process owner");
}

void InputDomain() {
    Mapping first, next, legacy;
    const Directory process{{b,67,38},{a,68,39}};
    Require(Reconcile(sample,process,std::array{b},base,first)==Status::Ok,"append B");
    Require(first.ReadId(67)==Numbers{68,39} && first.ReadOrdinal(38)==Numbers{68,39},"existing A");
    Require(!first.ReadId(68) && !first.ReadOrdinal(39) && first.FromProcessOrdinal(38)==Numbers{68,39},
            "new B must be write-only in the incoming archive");
    Require(!first.ReadId(0xffff) && !first.ReadOrdinal(0xffffffff) && !first.ReadOrdinal(37),"bounds");
    Require(Reconcile({},process,std::array{b,a},base,legacy)==Status::Ok &&
            !legacy.ReadId(67) && !legacy.ReadOrdinal(39),"no inference without saved definitions");
    Require(Reconcile(first.Saved(),process,{},base,next)==Status::Ok &&
            next.ReadId(68)==Numbers{67,38} && next.ReadOrdinal(39)==Numbers{67,38} &&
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

void FixedMenuRequests() {
    // No context pointer in the private ABI. Record each synchronous call.
    static Bytes record;
    static std::string calls;
    static char fail{};
    static uint64_t position{};
    static std::vector<NmbMenuButton> reply;
    NmbEnumMenu seed{};
    auto& pin=seed.target;
    pin.header={sizeof seed,NMB_ENUM_ARCHIVE_VERSION,NMB_ENUM_FIXED_MENU,0,9,71,0,0,
        nullptr,[](void* dest,uint32_t bytes) {
            calls+='C';
            if (fail=='C' || bytes!=record.size() || bool(dest)!=bool(bytes)) return 0;
            if (bytes) std::memcpy(dest,record.data(),bytes);
            return 1;
        },nullptr,[](const void* src,uint32_t bytes,const NmbEnumRoute* routes,uint32_t count) {
            calls+='F';
            if (fail=='F' || !src || !bytes || routes || count) return 0;
            auto data=static_cast<const uint8_t*>(src);
            record.assign(data,data+bytes);
            return 1;
        }};
    strcpy_s(pin.name,"Mod27");
    pin.peer=15;
    seed.mode=NMB_MENU_DEFAULTS;
    seed.wheel=seed.left=seed.right=1;
    seed.defaults=[](NmbMenuButton* out,uint32_t count) {
        calls+='D';
        if (!out || count!=3 || fail=='D') return 0;
        out[0]={901,0,1};
        out[1]={902,0,1};
        out[2]={903,0,1};
        if (fail=='B') out[2].present=0;
        return 1;
    };
    seed.submit=[](uint64_t pos,const NmbMenuButton* buttons,uint32_t left,uint32_t right) {
        calls+='S';
        if (fail=='S' || !buttons || left!=1 || right!=1) return 0;
        reply.assign(buttons,buttons+11);
        position=pos;
        return 1;
    };
    auto expect=[](const auto& payload,bool success,const char* order) {
        const auto original=record;
        calls.clear();
        Require(nee::FixedMenuCallback(&payload,sizeof payload)==success && calls==order &&
                (success || record==original),"fixed menu callback result, order or record");
    };
    auto invalid=[&](auto change) {
        auto bad=seed;
        change(bad);
        expect(bad,false,"");
    };
    Require(!nee::FixedMenuCallback(nullptr,sizeof seed) && !nee::FixedMenuCallback(&seed,sizeof seed-1),
            "fixed menu malformed payload");
    for (auto name:{"Mod3","Mod28","Mod04","mod4","Mod+4","Mod4x","Mod4294967296",""})
        invalid([&](auto& m){strcpy_s(m.target.name,name);});
    invalid([](auto& m){std::memset(m.target.name,'4',sizeof m.target.name);});
    invalid([](auto& m){m.target.owner[0]='A';});
    invalid([](auto& m){m.target.peer=16;});
    invalid([](auto& m){m.mode=99;});
    invalid([](auto& m){m.wheel=10;});
    invalid([](auto& m){m.left=UINT32_MAX;});
    invalid([](auto& m){m.target.header.phase=NMB_ENUM_PIN;});
    invalid([](auto& m){m.target.header.size=sizeof(NmbEnumPin);});
    invalid([](auto& m){m.target.header.version=2;});
    invalid([](auto& m){m.target.header.registered=1;});
    invalid([](auto& m){m.target.header.generation=0;});
    invalid([](auto& m){m.target.header.source_sequence=0;});
    invalid([](auto& m){m.target.header.record_version=1;});
    invalid([](auto& m){m.target.header.bytes=1;});
    invalid([](auto& m){m.target.header.record_version=1; m.target.header.bytes=NMB_ENUM_RECORD_LIMIT+1;});
    invalid([](auto& m){m.target.header.entry=[](uint32_t,NmbEnumAddition*){return 0;};});
    invalid([](auto& m){m.target.header.extend=[](const NmbEnumAddition*,uint32_t){return 0;};});
    invalid([](auto& m){m.target.header.copy_record=nullptr;});
    invalid([](auto& m){m.target.header.freeze=nullptr;});
    invalid([](auto& m){m.submit=nullptr;});
    invalid([](auto& m){m.defaults=nullptr;});
    auto lookup=seed;
    lookup.mode=NMB_MENU_LOOKUP;
    lookup.wheel=lookup.left=lookup.right=0;
    lookup.defaults=nullptr;
    expect(lookup,false,"C");
    for (auto stage:{'C','D','B','S','F'}) {
        fail=stage;
        expect(seed,false,stage=='C'?"C":stage=='S'?"CDS":stage=='F'?"CDSF":"CD");
    }
    fail=0;
    expect(seed,true,"CDSF");
    Require(reply[0].building==901 && reply[9].building==902 && reply[10].building==903,"fixed defaults");
    auto& header=lookup.target.header;
    header.record_version=1;
    header.bytes=static_cast<uint32_t>(record.size());
    const auto original=record;
    expect(lookup,true,"CSF");
    Require(record==original,"fixed lookup rewrote menu");
    record.back()^=1;
    expect(lookup,false,"C");
    record=original;

    auto edit=lookup.target;
    edit.header.size=sizeof edit;
    edit.left=1;
    edit.production_chain=0xff;
    edit.building=964;
    expect(edit,true,"CF");
    edit.index=1;
    expect(edit,false,"C");
    edit.index=-1;
    expect(edit,false,"");
    edit.index=0;
    edit.left=2;
    expect(edit,false,"");
    NmbEnumWheel wheel{};
    wheel.target=lookup.target;
    wheel.target.header.size=sizeof wheel;
    wheel.operation=99;
    expect(wheel,false,"");
    wheel.operation=NMB_WHEEL_BUTTON;
    wheel.target.building=966;
    expect(wheel,true,"CF");
    wheel.target.building=0;
    wheel.operation=NMB_WHEEL_POSITION;
    wheel.position=0x8000000000000001ull;
    expect(wheel,true,"CF");
    expect(lookup,true,"CSF");
    Require(position==wheel.position && reply[0].building==966 && reply[9].building==964 &&
            reply[9].production_chain==0xff && reply[10].building==903,"fixed edited values");

    seed.target.header=header;
    seed.mode=NMB_MENU_REPAIR;
    seed.valid=[](uint32_t guid){calls+='V'; return fail=='V' || guid!=966?-1:0;};
    fail='V';
    expect(seed,false,"CDV");
    fail=0;
    expect(seed,true,"CDVSF");
    Require(reply[0].building==901 && reply[9].building==964,"fixed repair");
    strcpy_s(seed.target.name,"Mod4");
    seed.target.peer=0;
    expect(seed,true,"CDSF");
    std::vector<SavedMenu> rows;
    Require(DecodeFixedMenus(record,rows)==Status::Ok && rows.size()==2 &&
            rows[0].peer==0 && rows[0].regionId==12 && rows[0].value.left.at(0).building==902 &&
            rows[1].peer==15 && rows[1].regionId==35 && rows[1].value.left.at(0).building==964,
            "fixed request keys");
}

void FixedMenuEdits() {
    Bytes world;
    auto create=[](RegionMenu& value,bool exists) {
        if (exists) return false;
        value.buttons[8]={962,0x80};
        value.left={{964,1}};
        value.right={{966,0}};
        return true;
    };
    Require(!UpdateFixedMenu(std::nullopt,0,12,false,create,world) &&
            !UpdateFixedMenu(std::span<const uint8_t>{},0,12,true,create,world) &&
            !UpdateFixedMenu(std::nullopt,16,12,true,create,world) &&
            !UpdateFixedMenu(std::nullopt,0,36,true,create,world) && world.empty(),"invalid first menu");
    Require(UpdateFixedMenu(std::nullopt,15,35,true,create,world) &&
            UpdateFixedMenu(world,0,35,true,create,world) &&
            UpdateFixedMenu(world,15,12,true,create,world),"first and ordered insertion");
    const auto original=world;
    auto apply=[&](PinEdit edit) {
        return UpdateFixedMenu(world,15,35,false,[&](RegionMenu& value,bool exists){
            return exists && edit.apply(value);
        },world);
    };
    Require(!apply({15,31,true,1,{999,1}}) && world==original,"invalid fixed pin");
    Require(apply({15,31,true,0,{901,0}}) && apply({15,31,false,0,{902,1}}) &&
            apply({15,31,false,8,{903,0},MenuAction::Button}) &&
            apply({15,31,false,0,{},MenuAction::Position,0x8000000000000001ull}),"fixed edits");
    std::vector<SavedMenu> before,after;
    Require(DecodeFixedMenus(original,before)==Status::Ok && DecodeFixedMenus(world,after)==Status::Ok &&
            after.size()==3 && after[2].peer==15 && after[2].regionId==35,"fixed reload");
    before[2].value.left[0]={901,0};
    before[2].value.right[0]={902,1};
    before[2].value.buttons[8].building=903;
    before[2].value.lockPosition=0x8000000000000001ull;
    Require(before==after,"fixed peer and region isolation");
    const auto edited=world;
    Require(apply({15,31,true,0,{901,0}}) && world==edited,"fixed no-op");
    auto damaged=edited;
    damaged.back()^=1;
    Require(!UpdateFixedMenu(damaged,0,12,true,create,world) && world==edited,"fixed edit on damaged world");
}

void DifficultyCallbacks() {
    static Bytes bytes;
    static std::array<int16_t,NMB_FIXED_DIFFICULTY_COUNT> decoded;
    NmbDifficultyRecord request{};
    request.size=sizeof request;
    request.version=NMB_ENUM_ARCHIVE_VERSION;
    request.generation=2;
    request.source_sequence=8;
    request.mode=NMB_DIFFICULTY_NEW;
    std::fill_n(request.choices,NMB_FIXED_DIFFICULTY_COUNT,int16_t{-1});
    request.submit_record=[](const void* input,uint32_t count) {
        const auto first=static_cast<const uint8_t*>(input);
        bytes.assign(first,first+count);
        return 1;
    };
    auto send=[&] { return nee::DifficultyCallback(&request,sizeof request); };
    Require(!send() && bytes.empty(),"empty choice wrote record");
    request.choices[0]=0;
    request.choices[65]=32767;
    request.choices[1]=-2;
    Require(!send() && bytes.empty(),"negative selection");
    request.choices[1]=-1;
    Require(send() && !bytes.empty(),"fresh choices");
    request.mode=NMB_DIFFICULTY_LOAD;
    request.bytes=static_cast<uint32_t>(bytes.size());
    request.copy_record=[](void* data,uint32_t count) {
        if (count!=bytes.size()) return 0;
        std::memcpy(data,bytes.data(),count);
        return 1;
    };
    request.submit_choices=[](const int16_t* input,uint32_t count) {
        if (count!=decoded.size()) return 0;
        std::copy_n(input,count,decoded.begin());
        return 1;
    };
    Require(!send(),"write enabled on load");
    request.submit_record=nullptr;
    Require(send() && std::equal(decoded.begin(),decoded.end(),request.choices),"choice callback roundtrip");
    decoded.fill(-2);
    bytes.back()^=1;
    Require(!send() && decoded.front()==-2,"invalid checksum reached host");
    Require(EncodeFixedMenus(std::array<SavedMenu,1>{{{0,12,{}}}},bytes)==Status::Ok,"menu fixture");
    request.bytes=static_cast<uint32_t>(bytes.size());
    Require(send() && std::all_of(decoded.begin(),decoded.end(),[](auto n){return n==-1;}),
            "legacy menu produced implicit defaults");
    request.reserved=1;
    Require(!send(),"reserved field");
}

void DifficultyRecords() {
    DifficultyChoices selected{},restored{};
    selected.front()=uint16_t{0};
    selected.back()=uint16_t{32767};
    const auto golden=Hex("4e454543010000000200000001000042ff7fab34d490");
    Bytes world;
    std::vector<SavedMenu> rows;
    Require(EncodeFixedRecord(selected,{},world)==Status::Ok && world==golden &&
            DecodeFixedRecord(world,restored,rows)==Status::Ok && rows.empty() &&
            restored==selected,"choices without menus");
    auto create=[](RegionMenu& menu,bool exists) {
        menu.left.push_back({962,1});
        return !exists;
    };
    Require(UpdateFixedMenu(world,1,12,true,create,world) &&
            DecodeFixedRecord(world,restored,rows)==Status::Ok && rows.size()==1 &&
            restored==selected,"first region menu lost difficulty");
    Bytes legacy;
    Require(EncodeFixedMenus(rows,legacy)==Status::Ok &&
            std::equal(legacy.begin(),legacy.end(),world.begin()+18),"changed menu encoding");
    const auto original=world;
    Require(UpdateFixedMenu(world,1,12,false,[](RegionMenu&,bool exists){return exists;},world) &&
            world==original,"unchanged menu rewrote choices");
    Require(UpdateFixedMenu(world,1,12,false,[](RegionMenu& v,bool){v.buttons[2]={964,0};return true;},world) &&
            DecodeFixedRecord(world,restored,rows)==Status::Ok && restored==selected &&
            rows.front().value.buttons[2].building==964,"region edit lost selections");
    const auto previous=rows;
    auto reject=[&](const Bytes& data) {
        Bytes target=original;
        Require(DecodeFixedRecord(data,restored,rows)!=Status::Ok && rows==previous &&
                restored==selected && !UpdateFixedMenu(data,2,12,true,create,target) &&
                target==original,"damaged input changed state");
    };
    for (size_t i=0;i<world.size();++i) {
        reject(Bytes(world.begin(),world.begin()+i));
        auto damaged=world;
        damaged[i]^=1;
        reject(damaged);
    }
    // A valid outer checksum must not hide invalid slots or a corrupt inner record.
    struct Mutation { size_t offset; uint8_t value; };
    for (auto [offset,value]:std::array<Mutation,10>{{
            {4,2},{8,0},{8,67},{12,0},{12,66},{12,67},{14,128},{15,1},{15,0},{18,0}}}) {
        auto damaged=world;
        damaged[offset]=value;
        damaged.resize(damaged.size()-4);
        const auto checksum=menu_wire::Checksum(damaged);
        menu_wire::Put(damaged,checksum);
        reject(damaged);
    }
    Require(DecodeFixedRecord(legacy,restored,rows)==Status::Ok && restored==DifficultyChoices{} &&
            EncodeFixedRecord(restored,rows,world)==Status::Ok && world==legacy,"legacy conversion");
    selected[1]=uint16_t{32768};
    Require(EncodeFixedRecord(selected,rows,world)==Status::InvalidEntry && world==legacy,"high index");
    for (size_t i=0;i<selected.size();++i) selected[i]=static_cast<uint16_t>(i*499);
    Require(EncodeFixedRecord(selected,rows,world)==Status::Ok && world.size()==214+legacy.size() &&
            DecodeFixedRecord(world,restored,rows)==Status::Ok && restored==selected,"all 66 choices");
}

void FixedMenus() {
    // Independent Python struct.pack("<IIQII", ...) + 9 wheel buttons,
    // left and right pins ("<IB"), with zlib.crc32 over header and rows.
    const auto golden=Hex(
        "4e45454d0100000002000000010000000c00000033221100bbaa998801000000010000000000000000"
        "000000000000000000000000000000000000000000000000000000000000000000000067452381ffc2"
        "03000080c4030000010f0000000c000000000000000000000000000000000000000000000000000000"
        "0000000000000000000000000000000000000000000000000000000000000000000000000004a50ba9");
    RegionMenu menu{0x8899aabb00112233ull};
    menu.buttons[8]={0x81234567u,0xff};
    menu.left={{962,0x80}};
    menu.right={{964,1}};
    const std::vector<SavedMenu> records{{1,12,menu},{15,12,{}}};
    Bytes encoded;
    std::vector<SavedMenu> restored;
    Require(EncodeFixedMenus(records,encoded)==Status::Ok && encoded==golden,"fixed menu bytes");
    Require(DecodeFixedMenus(golden,restored)==Status::Ok && restored==records,"fixed menu decode");
    auto reject=[&](std::span<const uint8_t> bytes) {
        Require(DecodeFixedMenus(bytes,restored)!=Status::Ok && restored==records,"bad fixed menu changed output");
    };
    auto rejectRows=[&](std::span<const SavedMenu> rows) {
        Require(EncodeFixedMenus(rows,encoded)!=Status::Ok && encoded==golden,"bad fixed rows changed output");
    };
    for (size_t i=0;i<golden.size();++i) {
        reject(std::span(golden).first(i));
        auto bytes=golden;
        bytes[i]^=1;
        reject(bytes);
    }
    reject(Hex("4e45454d0100000000000000063f7c9e"));
    rejectRows({});
    auto put=[](Bytes& bytes,size_t offset,uint32_t value) {
        for (size_t i=0;i<4;++i) bytes.at(offset+i)=uint8_t(value>>(8*i));
    };
    // Valid independent checksums, including reversed and duplicate keys.
    struct Change { size_t offset; uint32_t value,crc; };
    for (Change change:std::array<Change,12>{{{0,0x0045454e,0xf9b6a735},{4,2,0x8eedf7c8},
            {8,1,0xc211dd96},{8,385,0xfa856ebe},{12,16,0x9b3b913a},{16,11,0x580e81b7},
            {16,36,0x4a05508b},{28,UINT32_MAX,0xee18a5f5},{32,UINT32_MAX,0xa7a35555},
            {91,0,0xf11c2616},{91,1,0x24195a6a},{111,1,0x26538a17}}}) {
        auto bytes=golden;
        put(bytes,change.offset,change.value);
        put(bytes,bytes.size()-4,change.crc);
        reject(bytes);
    }
    auto invalid=records;
    for (auto row:std::array<SavedMenu,5>{{{0,12,{}},{1,12,{}},{16,12,{}},{15,11,{}},{15,36,{}}}}) {
        invalid.back()=row;
        rejectRows(invalid);
    }
    std::vector<SavedMenu> all;
    for (uint32_t peer=0;peer<16;++peer) for (uint32_t id=12;id<=35;++id) {
        all.push_back({peer,id,{}});
        all.back().value.buttons[0]={peer*100+id,uint8_t(id)};
    }
    Bytes full;
    std::vector<SavedMenu> decoded;
    Require(EncodeFixedMenus(all,full)==Status::Ok && full.size()==16+384*69 &&
            DecodeFixedMenus(full,decoded)==Status::Ok && decoded==all,"all fixed menu keys");
    all.push_back({16,12,{}});
    rejectRows(all);

    // Five rows reach the exact limit. Four rows with 14 more pins
    // exceed it by one byte, despite a correct length and checksum.
    constexpr size_t limit=1024*1024;
    std::vector<SavedMenu> large;
    for (uint32_t id=12;id<=16;++id) large.push_back({0,id,{}});
    large.back().value.left.resize(209643);
    Require(EncodeFixedMenus(large,full)==Status::Ok && full.size()==limit &&
            DecodeFixedMenus(full,decoded)==Status::Ok && decoded==large,"fixed menu byte limit");
    DifficultyChoices choices{};
    choices[0]=uint16_t{0};
    Require(EncodeFixedRecord(choices,large,full)==Status::Full && full.size()==limit,
            "difficulty record exceeded shared budget");
    Require(Bytes(full.end()-4,full.end())==Hex("23031ef5"),"fixed menu limit checksum");
    large.pop_back();
    large.back().value.left.resize(209657);
    rejectRows(large);
    Bytes over(limit+1);
    put(over,0,0x4d45454e);
    put(over,4,1);
    put(over,8,4);
    for (uint32_t i=0;i<4;++i) put(over,12+69*i+4,12+i);
    put(over,12+69*3+16,209657);
    put(over,over.size()-4,0x3d519f19);
    reject(over);
}

void Allocations() {
    const auto golden=Hex("4e4545000400000001000000010e01614974656d416c6c6f636174696f6e58"
                          "390000002b000000000000000008000086388422");
    Directory items{{{"a","ItemAllocation","X"},57,43,1ull<<43}};
    Directory u=sample,r=sample,decoded=sample;
    Bytes out;
    Require(EncodeAll({},{},base,out,items)==Status::Ok && out==golden,"allocation golden bytes");
    Require(DecodeAll(out,base,u,r)==Status::UnsupportedVersion && u==sample && r==sample,"lost third domain");
    Require(DecodeAll(out,base,u,r,&u)==Status::Malformed && u==sample,"aliased output");
    for (size_t i=0;i<golden.size();++i) {
        auto wrong=golden;
        wrong[i]^=1;
        Require(DecodeAll(wrong,base,u,r,&decoded)!=Status::Ok &&
                u==sample && r==sample && decoded==sample,"partial corrupt allocation");
    }
    // Independent CRC32 values for structurally wrong, intact records.
    struct Change { size_t offset; uint8_t value; uint32_t crc; };
    for (Change change:std::array<Change,3>{{{31,56,0x8ceca917},{35,64,0x7b44f080},{44,0,0x2c97693e}}}) {
        auto wrong=golden;
        wrong[change.offset]=change.value;
        for (size_t j=0;j<4;++j) wrong[wrong.size()-4+j]=uint8_t(change.crc>>(8*j));
        Require(DecodeAll(wrong,base,u,r,&decoded)==Status::InvalidEntry &&
                u==sample && r==sample && decoded==sample,"accepted invalid allocation numbers");
    }
    const auto reordered=Hex("4e4545000400000002000000010e01614974656d416c6c6f636174696f6e58"
                             "390000002b000000000000000008000001060161526567696f6e58"
                             "0c0000000800000000010000000000001722a60e");
    Require(DecodeAll(reordered,base,u,r,&decoded)==Status::InvalidEntry,"Region after ItemAllocation");
    Require(DecodeAll(Hex("4e454500040000000000000032d541f9"),base,u,r,&decoded)==Status::Malformed,
            "empty allocation format");
    auto nested=Hex("4e454500030000004e0000004e454500040000000200000001060161526567696f6e58"
                    "0c000000080000000001000000000000010e01614974656d416c6c6f636174696f6e58"
                    "390000002b0000000000000000000000bbf277f501000000000000000c000000");
    nested.resize(nested.size()+61);
    const auto crc=Hex("e2a1e2d4");
    nested.insert(nested.end(),crc.begin(),crc.end());
    std::vector<SavedMenu> previous{{1,12,{}}};
    Require(DecodeWorld(nested,base,u,r,previous,&decoded)==Status::InvalidEntry &&
            u==sample && r==sample && decoded==sample && previous.size()==1 && previous[0].peer==1,
            "invalid nested directory changed outputs");
    Require(DecodeAll(out,base,u,r,&decoded)==Status::Ok && u.empty() && r.empty() && decoded==items,
            "allocation golden read");
    items.front().mask=0;
    Require(EncodeAll({},{},base,out,items)==Status::InvalidEntry && out==golden,"truncated mask");
    Require(EncodeAll(sample,{},base,out)==Status::Ok && DecodeAll(out,base,u,r,&decoded)==Status::Ok &&
            decoded.empty(),"old save retained allocation output");
}

void Trees() {
    FreeAreaMapping map;
    Directory all,reverse,u,r,items,decoded;
    for (unsigned i=20;i<256;++i) {
        Definition d{"plants","FreeAreaType","Tree"+std::to_string(i)};
        all.push_back({d,i+1,i});
        reverse.push_back({d,276-i,275-i});
    }
    Bytes bytes;
    Require(EncodeAll(sample,{},base,bytes,{},all)==Status::Ok && bytes[4]==5 &&
            DecodeAll(bytes,base,u,r,&items)==Status::UnsupportedVersion &&
            DecodeAll(bytes,base,u,r,&items,&items)==Status::Malformed &&
            DecodeAll(bytes,base,u,r,&items,&decoded)==Status::Ok && decoded==all && u==sample,
            "explicit tree directory");
    Require(map.Build(decoded,reverse,{})==Status::Ok && map.Saved()==all,"missing owners retained");
    std::array<std::uint8_t,256> raw{},result{},expected{};
    for (unsigned i=0;i<256;++i) {
        raw[i]=static_cast<std::uint8_t>(i);
        expected[i]=static_cast<std::uint8_t>(i<20 ? i : 275-i);
    }
    Require(map.TranslatePage(raw,result,true) && result==expected &&
            map.TranslatePage(result,result,false) && result==raw,"tree byte permutation");
    auto bad=all;
    bad.back().mask=1;
    auto prior=bytes;
    Require(EncodeAll({}, {},base,bytes,{},bad)==Status::InvalidEntry && prior==bytes,"tree has no mask");
    bytes.back()^=1;
    Require(DecodeAll(bytes,base,u,r,&items,&decoded)==Status::Malformed && decoded==all,"tree CRC");
    auto claim=all.front().definition;
    claim.modId="imposter";
    Require(map.Build(all,{},std::array{claim})==Status::OwnerConflict && map.Saved()==all,"tree owner conflict");
    Require(map.Build({},map.Process(),std::array{all.front().definition})==Status::Ok &&
            map.Saved().size()==1,"tree new world");
    result.fill(0);
    result.back()=20;
    expected=result;
    Require(!map.TranslatePage(result,result,true) && result==expected,"new claim cannot decode old cell");
    result[0]=255;
    expected=result;
    Require(!map.TranslatePage(result,result,false) && result==expected,"foreign tree write changed page");
    result.back()=0;
    Require(map.TranslatePage(result,result,false) && result[0]==20,"new owner can write");
    Require(map.Build(all,map.Process(),std::array{all.front().definition})==Status::Ok &&
            map.Saved()==all && map.TranslatePage(raw,result,true) && result[20]==255 &&
            result[255]==20,"reactivated tree world");
    Require(EncodeAll(sample,{},base,bytes)==Status::Ok &&
            DecodeAll(bytes,base,u,r,&items,&decoded)==Status::Ok && decoded.empty(),"old world leaked trees");
}

void Overlaps() {
    constexpr auto category="SocketScopeRadiusOverlapCategory";
    const Directory first{{{"a",category,"X"},26,26}},second{{{"b",category,"Y"},26,26}};
    // Python struct.pack and zlib.crc32, no preceding categories.
    const auto golden=Hex("4e454500060000000100000001200161536f636b657453636f70655261646975734f7665726c617043617465676f7279581a0000001a000000000000000000000012d42ce6");
    Bytes out;
    Directory u=sample,r,items,trees,got=second;
    Require(EncodeAll({}, {},base,out,{}, {},first)==Status::Ok && out==golden,"radius bytes");
    Require(DecodeAll(out,base,u,r,&items,&trees)==Status::UnsupportedVersion && u==sample &&
            DecodeAll(out,base,u,r,&items,&trees,&trees)==Status::Malformed,"radius output loss");
    out.back()^=1;
    Require(DecodeAll(out,base,u,r,&items,&trees,&got)==Status::Malformed && got==second && u==sample,"radius CRC");
    Require(DecodeAll(golden,base,u,r,&items,&trees,&got)==Status::Ok && got==first && u.empty(),"radius decode");
    OverlapMapping map;
    Require(map.Build(got,{}, {})==Status::Ok && map.Process()==first &&
            map.Build(second,map.Process(),{})==Status::Ok && map.ReadOrdinal(26)==Numbers{27,27} &&
            !map.WriteOrdinal(26) && map.WriteOrdinal(27)==Numbers{26,26},"radius A to B");
    Require(map.Build(got,map.Process(),std::array{Definition{"a",category,"x"}})==Status::Ok &&
            map.Saved()==first && map.ReadOrdinal(26)==Numbers{26,26} && !map.WriteOrdinal(27) &&
            map.Build(got,map.Process(),std::array{Definition{"b",category,"x"}})==Status::OwnerConflict &&
            map.Saved()==first,"radius owner return");
    Require(map.Build({},map.Process(),std::array{second.front().definition})==Status::Ok &&
            !map.ReadOrdinal(26) && map.WriteOrdinal(27)==Numbers{26,26},"new radius in old world");
    for (auto name:OverlapMapping::Names)
        Require(map.Build({}, {},std::array{Definition{"a",category,name}})==Status::InvalidEntry,"radius stock");
    for (auto bad:Directory{{{"a",category,"X"},65535,26},{{"a",category,"X"},25,26},
                            {{"a",category,"X"},26,26,1},{{"a",category,"X"},26,27}})
        Require(EncodeAll({}, {},base,out,{}, {},{bad})==Status::InvalidEntry,"radius invalid row");
    Directory areas{{{"a","Region","N"},12,8,256}},plants{{{"a","FreeAreaType","X"},21,20}};
    Directory slots{{{"a","ItemAllocation","X"},100,43,1ull<<43}};
    RegionMapping mapping;
    std::vector<SavedMenu> menus{{15,12,{}}},read;
    menus[0].value.left={{962,0}};
    Require(RegionMapping::Build(areas,{}, {},mapping)==Status::Ok &&
            EncodeWorld(sample,areas,menus,base,out,slots,plants,first)==Status::Ok,"five families");
    const auto original=out;
    const PinEdit pin{15,8,true,0,{964,1}};
    Require(!MenuEditor(1,2,mapping,sample,slots,plants,second).editPin(1,2,out,base,pin,out) && out==original &&
            MenuEditor(1,2,mapping,sample,slots,plants,first).editPin(1,2,out,base,pin,out) &&
            DecodeWorld(out,base,u,r,read,&items,&trees,&got)==Status::Ok && got==first &&
            u==sample && r==areas && items==slots && trees==plants && read.at(0).value.left.at(0)==pin.button,
            "radius identity through pin edit");
    Require(EncodeAll({}, {},base,out,{},plants)==Status::Ok &&
            DecodeWorld(out,base,u,r,read,&items,&trees,&got)==Status::Ok && got.empty() && read.empty(),"old radius residue");
    // Align the variable-length owner so five-byte pins fill the last byte.
    Directory exact=first;
    constexpr size_t limit=1048576;
    Require(EncodeWorld(sample,areas,menus,base,out,slots,plants,exact)==Status::Ok,"radius menu size");
    exact.front().definition.modId.append((limit-out.size())%5,'a');
    menus.front().value.right.resize((limit-out.size())/5);
    Require(EncodeWorld(sample,areas,menus,base,out,slots,plants,exact)==Status::Ok && out.size()==limit &&
            DecodeWorld(out,base,u,r,read,&items,&trees,&got)==Status::Ok && read==menus && got==exact,
            "radius exact menu limit");
    exact.front().definition.modId.push_back('b');
    const auto full=out;
    Require(EncodeWorld(sample,areas,menus,base,out,slots,plants,exact)==Status::Full && out==full,
            "radius one byte over");
    Directory large;
    for (unsigned i=0;i<3500;++i)
        large.push_back({{std::string(255,'a'),category,"Radius"+std::to_string(i)},26+i,26+i});
    out=golden;
    Require(EncodeAll({}, {},base,out,{}, {},large)==Status::Full && out==golden,"radius byte limit");
}

void Exclusives() {
    constexpr auto category="SocketExclusiveGroup";
    static_assert(ExclusiveMapping::Names.size()==80 && ExclusiveMapping::Width==65535);
    const Directory first{{{"a",category,"X"},85,80}}, second{{{"b",category,"Y"},85,80}};
    // Python struct.pack and zlib.crc32. No overlap rows required in v7.
    const auto golden=Hex("4e454500070000000100000001140161536f636b65744578636c757369766547726f7570585500000050000000000000000000000089288459");
    Bytes out;
    Directory u=sample,r,items,trees,radii,got=second;
    Require(EncodeAll({}, {},base,out,{}, {},{},first)==Status::Ok && out==golden,"exclusive bytes");
    Require(DecodeAll(out,base,u,r,&items,&trees,&radii)==Status::UnsupportedVersion && u==sample &&
            DecodeAll(out,base,u,r,&items,&trees,&radii,&radii)==Status::Malformed,"exclusive output loss");
    out.back()^=1;
    Require(DecodeAll(out,base,u,r,&items,&trees,&radii,&got)==Status::Malformed && got==second && u==sample,
            "exclusive CRC");
    Require(DecodeAll(golden,base,u,r,&items,&trees,&radii,&got)==Status::Ok && got==first && u.empty(),
            "exclusive decode");
    ExclusiveMapping map;
    Require(map.Build(got,{}, {})==Status::Ok && map.Process()==first &&
            map.Build(second,map.Process(),{})==Status::Ok && map.ReadOrdinal(80)==Numbers{86,81} &&
            !map.WriteOrdinal(80) && map.WriteOrdinal(81)==Numbers{85,80},"exclusive A to B");
    Require(map.Build(got,map.Process(),std::array{Definition{"a",category,"x"}})==Status::Ok &&
            map.Saved()==first && map.ReadOrdinal(80)==Numbers{85,80} && !map.WriteOrdinal(81) &&
            map.Build(got,map.Process(),std::array{Definition{"b",category,"x"}})==Status::OwnerConflict &&
            map.Saved()==first,"exclusive owner return");
    for (auto name:ExclusiveMapping::Names)
        Require(map.Build({}, {},std::array{Definition{"a",category,name}})==Status::InvalidEntry,"exclusive stock");
    for (auto bad:Directory{{{"a",category,"X"},65535,80},{{"a",category,"X"},84,80},
                            {{"a",category,"X"},85,80,1},{{"a",category,"X"},85,65535}})
        Require(EncodeAll({}, {},base,out,{}, {},{},{bad})==Status::InvalidEntry,"exclusive invalid row");
    const Directory last{{{"a",category,"X"},65534,80}};
    Require(map.Build(last,{}, {})==Status::Ok && map.WriteOrdinal(80)==Numbers{65534,80} &&
            !map.ReadOrdinal(65535) && !map.WriteOrdinal(65535) &&
            map.Build(last,{},std::array{second.front().definition})==Status::IdExhausted &&
            map.Saved()==last,"exclusive last ID");

    Directory areas{{{"a","Region","N"},12,8,256}},plants{{{"a","FreeAreaType","X"},21,20}};
    Directory slots{{{"a","ItemAllocation","X"},100,43,1ull<<43}};
    Directory radius{{{"a","SocketScopeRadiusOverlapCategory","X"},26,26}};
    RegionMapping mapping;
    std::vector<SavedMenu> menus{{15,12,{}}},read;
    menus[0].value.left={{962,0}};
    Require(RegionMapping::Build(areas,{}, {},mapping)==Status::Ok &&
            EncodeWorld(sample,areas,menus,base,out,slots,plants,radius,first)==Status::Ok,"six families");
    const auto original=out;
    const PinEdit pin{15,8,true,0,{964,1}};
    Require(!MenuEditor(1,2,mapping,sample,slots,plants,radius,second).editPin(1,2,out,base,pin,out) && out==original &&
            MenuEditor(1,2,mapping,sample,slots,plants,radius,first).editPin(1,2,out,base,pin,out) &&
            DecodeWorld(out,base,u,r,read,&items,&trees,&radii,&got)==Status::Ok && got==first && radii==radius &&
            u==sample && r==areas && items==slots && trees==plants && read.at(0).value.left.at(0)==pin.button,
            "exclusive identity through pin edit");
    Require(EncodeWorld(sample,areas,menus,base,out,slots,plants,radius)==Status::Ok && out.at(16)==6 &&
            DecodeWorld(out,base,u,r,read,&items,&trees,&radii,&got)==Status::Ok && got.empty() && radii==radius,
            "old world leaked exclusive groups");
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
    Require(Encode(rows,base,bytes)==Status::Ok && bytes.size()==30899 &&
            Decode(bytes,base,restored)==Status::Ok && rows==restored, "maximum payload");
    Directory regions,decoded;
    for (unsigned i=0;i<24;++i)
        regions.push_back({{rows[i].definition.modId,"Region",rows[i].definition.name},FirstId+i,8+i,1ull<<(8+i)});
    Require(EncodeAll(rows,regions,base,bytes)==Status::Ok && bytes.size()==39131 &&
        DecodeAll(bytes,base,restored,decoded)==Status::Ok && restored==rows && decoded==regions,"full combined");
    std::vector<SavedMenu> menus{{15,FirstId,{}}};
    menus.front().value.left.resize(201871,{962,1});
    std::vector<SavedMenu> read;
    Require(EncodeWorld(rows,regions,menus,base,bytes)==Status::Ok && bytes.size()==1048575 &&
            DecodeWorld(bytes,base,restored,decoded,read)==Status::Ok &&
            read==menus && restored==rows && decoded==regions,"maximum combined world");
    menus.front().value.right.push_back({964,0});
    const auto prior=bytes;
    Require(EncodeWorld({},regions,menus,base,bytes)==Status::Full && bytes==prior,
            "menu overflow consumed directory reserve");
    Directory items,roundtrip;
    for (unsigned i=0;i<21;++i)
        items.push_back({{rows[i].definition.modId,"ItemAllocation",rows[i].definition.name},FirstId+i,43+i,1ull<<(43+i)});
    Require(EncodeAll(rows,regions,base,bytes,items)==Status::Ok && bytes.size()==46502 &&
            DecodeAll(bytes,base,restored,decoded,&roundtrip)==Status::Ok &&
            restored==rows && decoded==regions && roundtrip==items,"maximum three domains");
    menus.front().value.right.clear();
    menus.front().value.left.resize(200397);
    Require(EncodeWorld(rows,regions,menus,base,bytes,items)==Status::Ok && bytes.size()==1048576 &&
            DecodeWorld(bytes,base,restored,decoded,read,&roundtrip)==Status::Ok &&
            read==menus && roundtrip==items && restored==rows && decoded==regions,"three-domain menu limit");
    auto full=bytes;
    menus.front().value.right.push_back({964,0});
    Require(EncodeWorld({},regions,menus,base,bytes,items)==Status::Full && bytes==full,"menu took allocation space");
    Directory trees,restoredTrees;
    for (unsigned i=0;i<236;++i) {
        auto name=std::to_string(i);
        name.insert(0,63-name.size(),'T');
        trees.push_back({{rows.front().definition.modId,"FreeAreaType",name},21+i,20+i});
    }
    menus.front().value.right.clear();
    menus.front().value.left.resize(183924);
    Require(EncodeWorld(rows,regions,menus,base,bytes,items,trees)==Status::Ok && bytes.size()==1048575 &&
            DecodeWorld(bytes,base,restored,decoded,read,&roundtrip,&restoredTrees)==Status::Ok &&
            restoredTrees==trees && roundtrip==items && decoded==regions && restored==rows && read==menus,
            "four-domain menu limit");
    full=bytes;
    menus.front().value.right.push_back({964,0});
    Require(EncodeWorld({},regions,menus,base,bytes,{},trees)==Status::Full && bytes==full,
            "menu took tree space");
    Mapping pending;
    Require(Reconcile(rows,{}, {},base,pending)==Status::Ok && pending.Process()==rows, "full restore");
    Require(Reconcile(rows,{},std::array{a},base,pending)==Status::Full && pending.Saved()==rows, "save overflow");
    Require(Reconcile(sample,rows,{},base,pending)==Status::Full && pending.Saved()==rows, "process overflow");
}
}

int main() {
    try { Wire(); Categories(); Validation(); Lifecycle(); InputDomain(); AllSlotPairs(); Menus(); FixedMenus(); DifficultyRecords(); DifficultyCallbacks(); FixedMenuEdits(); FixedMenuRequests(); Allocations(); Trees(); Overlaps(); Exclusives(); Capacity(); }
    catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return 1; }
    return 0;
}
