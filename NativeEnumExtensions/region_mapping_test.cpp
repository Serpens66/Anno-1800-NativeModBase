#include "region_menus.h"
#include "test_unique_names.h"
#include <cstdio>

#define CHECK(test) do { if (!(test)) { std::printf("failure line %d\n",__LINE__); return 1; } } while(false)

int main() {
    using namespace nee::saved;
    using R=RegionMapping;
    const Definition a{"one","Region","North"}, b{"two","Region","South"}, c{"three","Region","West"};
    const Directory original{{a,70,8,256},{b,12,9,512}};
    const Directory running{{b,12,8,256},{c,13,9,512}};
    const Definition active[]{c,b};
    R r;
    CHECK(R::Build(original,running,active,r)==Status::Ok);
    CHECK(r.Saved().size()==3 && r.Process().size()==3);
    CHECK((r.Saved()[2]==Entry{c,71,10,1024}));
    CHECK((r.Process()[2]==Entry{a,14,10,1024}));
    CHECK((r.ReadId(70)==Numbers{14,10} && r.ReadOrdinal(9)==Numbers{12,8}));
    CHECK((r.WriteOrdinal(9)==Numbers{71,10} && r.WriteOrdinal(10)==Numbers{70,8}));
    CHECK(!r.ReadId(71) && !r.ReadOrdinal(10) && !r.ReadMask(1025));
    CHECK(!r.ReadOrdinal(65535) && !r.ReadId(65535) && !r.WriteOrdinal(32));
    for (unsigned i=5;i<=8;++i) CHECK(!r.ReadId(i));
    for (unsigned i=0;i<8;++i) {
        Numbers base{i<5 ? i : i+4,i};
        CHECK(r.ReadOrdinal(i)==base && r.ReadId(base.id)==base && r.WriteOrdinal(i)==base);
    }
    for (unsigned bits=0;bits<1024;++bits) {
        auto translated=r.ReadMask(bits);
        CHECK(translated==((bits&255)|((bits&256)<<2)|((bits&512)>>1)));
        CHECK(r.WriteMask(*translated)==bits);
    }
    // The ninth save slot is process slot ten here. The newly assigned
    // save ID 71 must not claim any menu from the source archive.
    RegionMenu wheel{0x8899aabb00112233ull};
    wheel.buttons[8]={0x80000000u,1};
    wheel.left={{962,0},{964,1}};
    wheel.right.resize(17,{123,1});
    {
        const MenuDefaults::Slot ids[]{0,1,std::nullopt,3,4,5,6,7,8,9};
        MenuDefaults defaults{ids,{ids,3},{ids+2,2}};
        auto initialized=wheel;
        initialized.buttons[2]={42,1};
        ApplyMenuDefaults(initialized,defaults);
        CHECK(initialized.lockPosition==wheel.lockPosition);
        CHECK((initialized.buttons[2]==MenuButton{42,1} && initialized.buttons[8]==MenuButton{8,0}));
        CHECK(initialized.left.size()==4 && initialized.right.size()==18);
        CHECK((initialized.left[2]==MenuButton{} && initialized.left[3]==MenuButton{1,0}));
        CHECK((initialized.right[17]==MenuButton{3,0}));
        for (auto mask:{0,1,2,3}) {
            auto profile=wheel;
            if (mask&1) profile.left.clear();
            if (mask&2) profile.right.clear();
            profile.buttons[0]={12,1};
            profile.buttons[1]={55,1};
            profile.buttons[2]={42,1};
            int queries=0;
            auto valid=[&](auto guid){ ++queries; return guid==55; };
            RepairMenu(profile,defaults,valid);
            CHECK(queries==4 && profile.lockPosition==wheel.lockPosition);
            CHECK((profile.buttons[0]==MenuButton{} && profile.buttons[1]==MenuButton{55,1}));
            CHECK((profile.buttons[2]==MenuButton{42,1} && profile.buttons[8]==MenuButton{8,0}));
            if (mask&1) CHECK((profile.left==std::vector<MenuButton>{{0,0},{1,0}}));
            else CHECK(profile.left==wheel.left);
            if (mask&2) CHECK((profile.right==std::vector<MenuButton>{{3,0}}));
            else CHECK(profile.right==wheel.right);
            auto copy=profile;
            RepairMenu(profile,defaults,valid);
            CHECK(profile==copy);
        }
    }
    std::vector<SavedMenu> input{{0,70,wheel},{15,12,{}}};
    auto menus=RegionMenus::Restore(r,input);
    CHECK(menus && menus->find(0,10) && *menus->find(0,10)==wheel);
    CHECK(!menus->find(0,8) && !menus->find(0,9) && menus->find(15,8));
    CHECK(menus->capture()==input);
    CHECK(!menus->set(16,8,wheel) && !menus->set(0,7,wheel) && !menus->set(0,11,wheel));
    CHECK(menus->set(0,9,wheel) && menus->find(0,9));
    const auto captured=menus->capture();
    CHECK(captured && captured->size()==3 && (*captured)[1].regionId==71);
    for (auto bad:std::array<SavedMenu,5>{{input.front(),{16,12,{}},{0,11,{}},{0,71,{}},{0,65535,{}}}}) {
        input.push_back(bad);
        CHECK(!RegionMenus::Restore(r,input));
        input.pop_back();
    }
    CHECK(menus->capture()==captured);
    R reload;
    CHECK(R::Build(r.Saved(),{}, {},reload)==Status::Ok && reload.Saved()==r.Saved());
    CHECK((reload.ReadId(71)==Numbers{14,10}));
    CHECK(reload.ReadMask(2047)==2047u && !reload.ReadMask(2048));
    auto restored=RegionMenus::Restore(reload,*captured);
    CHECK(restored && restored->capture()==captured && restored->find(0,8) &&
          restored->find(0,10) && restored->find(15,9));
    R other;
    CHECK(R::Build({},r.Process(),{},other)==Status::Ok && other.Saved().empty());
    CHECK(!other.WriteMask(257) && !other.ReadOrdinal(8) && !other.WriteOrdinal(8));
    auto separate=RegionMenus::Restore(other,{});
    CHECK(R::Build(original,other.Process(),active,other)==Status::Ok && other.Saved()==r.Saved());
    CHECK(separate && !separate->set(0,8,wheel) && !separate->find(0,10));

    R fresh;
    CHECK(R::Build({},{},active,fresh)==Status::Ok);
    CHECK(fresh.Saved()==fresh.Process() && fresh.Saved().size()==2);
    CHECK(!fresh.ReadOrdinal(8) && !fresh.ReadId(12) && !fresh.ReadMask(256));
    CHECK((fresh.WriteOrdinal(8)==Numbers{12,8} && fresh.WriteMask(256)==256u));
    const auto prior=r.Saved();
    const auto priorProcess=r.Process();
    for (auto bad : {Entry{a,5,8,256},Entry{a,11,8,256},Entry{a,65535,8,256},
                     Entry{a,12,8,512},Entry{a,12,8,0},Entry{a,12,64,1},
                     Entry{{"a","Region","mod1"},12,8,256},
                     Entry{{"a","Region","Count"},12,8,256},
                     Entry{{"a","UniqueType","North"},12,8,256}}) {
        CHECK(R::Build({bad},{},{},r)!=Status::Ok && r.Saved()==prior);
    }
    const Definition conflict[]{"other","Region","NORTH"};
    CHECK(R::Build(original,running,conflict,r)==Status::OwnerConflict);
    CHECK(R::Build({{a,12,8,256},{b,12,9,512}},{},{},r)==Status::Duplicate);
    CHECK(R::Build({{a,65534,8,256}},{},active,r)==Status::IdExhausted);
    CHECK(r.Saved()==prior && r.Process()==priorProcess && r.ReadMask(256)==1024u);

    Directory full, reverse;
    for (unsigned i=0;i<24;++i) {
        Definition d{"mod","Region","R"+std::to_string(i)};
        full.push_back({d,12+i,8+i,1ull<<(8+i)});
        reverse.push_back({{"mod","Region","R"+std::to_string(23-i)},12+i,8+i,1ull<<(8+i)});
    }
    CHECK(R::Build(full,reverse,{},r)==Status::Ok);
    for (unsigned i=0;i<24;++i) {
        CHECK((r.ReadId(12+i)==Numbers{35-i,31-i}));
        CHECK((r.WriteOrdinal(31-i)==Numbers{12+i,8+i}));
        CHECK(r.ReadMask(1u<<(8+i))==(1u<<(31-i)));
        CHECK(r.WriteMask(1u<<(31-i))==(1u<<(8+i)));
    }
    std::vector<SavedMenu> all;
    for (unsigned peer=0;peer<16;++peer) for (unsigned i=0;i<24;++i) {
        wheel.buttons[0]={peer*24+i,1};
        all.push_back({peer,12+i,wheel});
    }
    auto complete=RegionMenus::Restore(r,all);
    CHECK(complete && complete->capture()==all);
    for (const auto& row:all) {
        auto* menu=complete->find(row.peer,43-row.regionId);
        CHECK(menu && *menu==row.value);
    }
    for (auto& row:all) {
        const auto ordinal=43-row.regionId;
        const auto id=row.peer*24+row.regionId-12;
        CHECK(complete->editPin(row.peer,ordinal,true,0,{id,0}));
        CHECK(complete->editPin(row.peer,ordinal,false,16,{4096+id,1}));
        row.value.left[0]={id,0};
        row.value.right[16]={4096+id,1};
        CHECK(!complete->editPin(row.peer,ordinal,true,2,{}));
        CHECK(!complete->editPin(row.peer,ordinal,false,17,{}));
        CHECK(!complete->editPin(row.peer,ordinal,false,-1,{}));
        CHECK(!complete->editPin(row.peer,ordinal,true,INT32_MAX,{}));
    }
    CHECK(!complete->editPin(16,8,true,0,{}) && !complete->editPin(0,7,false,0,{}));
    CHECK(!complete->editPin(0,32,false,0,{}) && !menus->editPin(0,8,false,0,{}));
    CHECK(complete->capture()==all);
    // Persist the edits, then start with no active owners and no process
    // slots. This reverses all 24 runtime positions relative to the editor.
    Bytes bytes;
    const auto edited=complete->capture();
    CHECK(edited && EncodeWorld({},r.Saved(),*edited,nee::test::base,bytes)==Status::Ok);
    Directory unique,regions;
    std::vector<SavedMenu> decoded;
    CHECK(DecodeWorld(bytes,nee::test::base,unique,regions,decoded)==Status::Ok);
    CHECK(unique.empty() && regions==full && decoded==all);
    R restart;
    CHECK(R::Build(regions,{},{},restart)==Status::Ok);
    auto reopened=RegionMenus::Restore(restart,decoded);
    CHECK(reopened);
    for (const auto& row:all) {
        const auto* menu=reopened->find(row.peer,row.regionId-4);
        CHECK(menu && *menu==row.value);
    }
    Bytes again;
    const auto roundtrip=reopened->capture();
    CHECK(roundtrip && EncodeWorld({},restart.Saved(),*roundtrip,nee::test::base,again)==Status::Ok);
    CHECK(again==bytes);
    const MenuEditor editor(1,501,r,{}),otherEditor(1,501,fresh,{}),later(2,502,restart,{});
    PinEdit edit{15,8,false,16,{0x81234567u,0}};
    CHECK(editor.editPin(1,501,bytes,nee::test::base,edit,again));
    CHECK(DecodeWorld(again,nee::test::base,unique,regions,decoded)==Status::Ok);
    auto expected=all;
    expected.back().value.right[16]=edit.button;
    CHECK(decoded==expected && regions==full);
    // Exercise both ends of the wheel under reverse process order. The
    // adjacent flag, the other eight buttons and both pin lists must survive.
    auto menuBytes=again;
    for (auto index:{0,8}) {
        PinEdit button{15,8,false,index,{static_cast<unsigned>(765+index),0},MenuAction::Button};
        CHECK(editor.editNamed(1,501,menuBytes,nee::test::base,"mod","r23",button,again));
        expected.back().value.buttons[index].building=button.button.building;
        CHECK(DecodeWorld(again,nee::test::base,unique,regions,decoded)==Status::Ok && decoded==expected);
        menuBytes=again;
    }
    PinEdit position{0,31,false,0,{},MenuAction::Position,0xff8000007fc00000ull};
    CHECK(editor.editPin(1,501,menuBytes,nee::test::base,position,again));
    expected.front().value.lockPosition=position.position;
    CHECK(DecodeWorld(again,nee::test::base,unique,regions,decoded)==Status::Ok && decoded==expected);
    auto afterRestart=RegionMenus::Restore(restart,decoded);
    CHECK(afterRestart && afterRestart->find(0,8) && afterRestart->find(15,31) &&
          *afterRestart->find(0,8)==expected.front().value &&
          *afterRestart->find(15,31)==expected.back().value);
    const auto previous=again;
    for (auto index:{-1,9,INT32_MAX}) {
        PinEdit bad{15,8,false,index,{},MenuAction::Button};
        CHECK(!editor.editPin(1,501,bytes,nee::test::base,bad,again) && again==previous);
    }
    CHECK(!otherEditor.editPin(1,501,bytes,nee::test::base,edit,again));
    CHECK(!later.editPin(1,502,bytes,nee::test::base,edit,again));
    CHECK(!later.editPin(2,501,bytes,nee::test::base,edit,again));
    for (auto bad:std::array<PinEdit,5>{{{16,8,false,0,{}},{0,7,false,0,{}},
             {0,32,false,0,{}},{0,8,false,-1,{}},{0,8,true,2,{}}}})
        CHECK(!editor.editPin(1,501,bytes,nee::test::base,bad,again));
    auto damaged=bytes;
    damaged.back()^=1;
    CHECK(!editor.editPin(1,501,damaged,nee::test::base,edit,again) && again==previous);
    all.push_back(input.front());
    CHECK(!RegionMenus::Restore(r,all));
    CHECK(r.ReadMask(0xffffffffu)==0xffffffffu && r.WriteMask(0)==0u);
    CHECK(R::Build(full,reverse,active,r)==Status::Full && r.Saved()==full);
    CHECK(R::Build(original,reverse,{},r)==Status::Full && r.Saved()==full);
    return 0;
}
