#include "region_menus.h"
#include "tracker_callback.h"
#include "fixed_menu_callback.h"
#include "menu_restore_callback.h"
#include "difficulty_callback.h"
#include "test_unique_names.h"
#include <cstdio>

#define CHECK(test) do { if (!(test)) { std::printf("failure line %d\n",__LINE__); return 1; } } while(false)

namespace tracker_test {
using namespace nee::saved;
Bytes input,output;
TrackerBits submitted{};
unsigned step{},reject{};
int __cdecl copy(void* data,uint32_t count) {
    if (++step!=1 || reject==step || count!=input.size() || bool(data)!=bool(count)) return 0;
    if (count) std::memcpy(data,input.data(),count);
    return 1;
}
int __cdecl submit(const uint8_t* bits,uint32_t count) {
    if (++step!=2 || reject==step || !bits || count!=15) return 0;
    std::copy_n(bits,count,submitted.begin());
    return 1;
}
int __cdecl freeze(const void* data,uint32_t count,const NmbEnumRoute* routes,uint32_t n) {
    if (++step!=3 || reject==step || routes || n || bool(data)!=bool(count)) return 0;
    output.resize(count);
    if (count) std::memcpy(output.data(),data,count);
    return 1;
}
bool invoke(unsigned peer=0,unsigned mode=0,unsigned slot=0,unsigned minimized=0) {
    step=0;
    submitted.fill(0xff);
    NmbTrackerState event{};
    event.header={sizeof event,1,NMB_ENUM_FIXED_MENU,0,1,1,input.empty()?0u:1u,
        static_cast<uint32_t>(input.size()),nullptr,copy,nullptr,freeze};
    event.peer=peer;
    event.mode=mode;
    event.slot=slot;
    event.minimized=minimized;
    event.submit_bits=submit;
    const auto original=event;
    return nee::TrackerCallback(&event,sizeof event) && step==3 &&
        !std::memcmp(&event,&original,sizeof event);
}
// Exercise the actual module callbacks in game order. Keep distinct values
// for two peers and both ends of the Region range in the same record.
int combined() {
    input.clear();
    NmbDifficultyRecord request{};
    request.size=sizeof request;
    request.version=1;
    request.mode=NMB_DIFFICULTY_NEW;
    request.generation=request.source_sequence=1;
    for (int i=0;i<66;++i) request.choices[i]=static_cast<int16_t>(i%3);
    request.submit_record=[](const void* data,uint32_t bytes)->int {
        auto first=static_cast<const uint8_t*>(data);
        input.assign(first,first+bytes);
        return 1;
    };
    CHECK(nee::DifficultyCallback(&request,sizeof request) && input.size()==16+66*3);
    auto region=[](unsigned peer,bool last,bool lookup) {
        NmbEnumMenu m{};
        step=0;
        m.target.header={sizeof m,1,NMB_ENUM_FIXED_MENU,0,1,1,1,
            static_cast<uint32_t>(input.size()),nullptr,copy,nullptr,freeze};
        m.target.peer=peer;
        std::memcpy(m.target.name,last?"Mod27":"Mod4",last?6:5);
        m.mode=lookup?NMB_MENU_LOOKUP:NMB_MENU_DEFAULTS;
        if (!lookup) {
            m.left=m.right=m.wheel=1;
            m.defaults=[](NmbMenuButton* buttons,uint32_t n)->int {
                if (n!=3) return 0;
                for (unsigned i=0;i<n;++i) buttons[i]={100+i,0,1,0};
                return 1;
            };
        }
        m.submit=[](uint64_t,const NmbMenuButton* buttons,uint32_t left,uint32_t right)->int {
            return ++step==2 && buttons && left==1 && right==1 &&
                buttons[0].building==100 && buttons[9].building==101 && buttons[10].building==102;
        };
        return nee::FixedMenuCallback(&m,sizeof m) && step==3;
    };
    CHECK(region(0,false,false));
    input=output;
    for (unsigned size:{20u,50u,116u}) {
        for (unsigned i=0;i<size;++i) {
            CHECK(invoke(0,NMB_TRACKER_SET,i,1));
            input=output;
        }
        CHECK(invoke(15,NMB_TRACKER_SET,115,1));
        input=output;
        CHECK(region(15,true,false));
        input=output;
        DifficultyChoices choices{};
        std::vector<SavedMenu> rows;
        CHECK(DecodeFixedRecord(input,choices,rows)==Status::Ok && rows.size()==2);
        CHECK(rows[0].peer==0 && rows[0].regionId==12 && rows[1].peer==15 && rows[1].regionId==35);
        CHECK(!region(0,true,true) && step==1 && !region(15,false,true) && step==1);
        CHECK(region(0,false,true) && output==input);
        CHECK(region(15,true,true) && output==input);
        CHECK(invoke(0) && output==input);
        for (unsigned i=0;i<116;++i)
            CHECK(bool(submitted[i/8]&(1u<<(i%8)))==(i<size));
        CHECK(invoke(15) && output==input && submitted.back()==8);
        for (unsigned i=0;i<14;++i) CHECK(!submitted[i]);
        CHECK(invoke(1) && submitted==TrackerBits{});
    }
    const auto full=input;
    for (unsigned i=0;i<116;++i) {
        CHECK(invoke(0,NMB_TRACKER_SET,i,0));
        input=output;
    }
    CHECK(input.size()==full.size() && submitted==TrackerBits{});
    CHECK(invoke(15) && submitted.back()==8);
    CHECK(region(0,false,true) && output==input);
    CHECK(region(15,true,true) && output==input);
    request.mode=NMB_DIFFICULTY_LOAD;
    request.generation=2;
    request.bytes=static_cast<uint32_t>(input.size());
    request.submit_record=nullptr;
    request.copy_record=copy;
    request.submit_choices=[](const int16_t* values,uint32_t n)->int {
        if (++step!=2 || n!=66 || !values) return 0;
        for (unsigned i=0;i<n;++i) if (values[i]!=static_cast<int16_t>(i%3)) return 0;
        return 1;
    };
    step=0;
    CHECK(nee::DifficultyCallback(&request,sizeof request) && step==2);
    return 0;
}
int reservation() {
    // NEEM uses 16 header/checksum bytes, 69 per row and 5 per pin.
    // These sizes are independent of the production sizing helper.
    constexpr size_t limit=1048576,available=limit-252;
    auto resize=[](size_t pins) {
        return [pins](RegionMenu& value,bool) {value.left.resize(pins);return true;};
    };
    Bytes world{0x42};
    CHECK(!UpdateFixedMenu(std::nullopt,0,12,true,resize(209648),world) && world==Bytes{0x42});
    CHECK(UpdateFixedMenu(std::nullopt,0,12,true,resize(209634),world));
    CHECK(UpdateFixedMenu(world,0,13,true,resize(0),world) && world.size()==available);
    const auto exact=world;
    CHECK(!UpdateFixedMenu(world,0,12,false,resize(209635),world) && world==exact);
    input=world;
    CHECK(invoke(0,NMB_TRACKER_SET,115,1) && output.size()==limit && submitted.back()==8);
    CHECK(std::equal(exact.begin(),exact.end(),output.begin()+248));
    auto move=[](RegionMenu& value,bool){++value.lockPosition;return true;};
    CHECK(UpdateFixedMenu(output,0,12,false,move,output) && output.size()==limit);
    input=output;
    CHECK(invoke() && output==input && submitted.back()==8);

    // One populated difficulty choice adds 19 bytes. Count it before
    // accepting the first menu, even when the tracker has never been used.
    DifficultyChoices choices{};
    choices[65]=uint16_t{0};
    CHECK(EncodeFixedRecord(choices,{},world)==Status::Ok && world.size()==19);
    const auto original=world;
    CHECK(!UpdateFixedMenu(world,0,12,true,resize(209645),world) && world==original);
    CHECK(UpdateFixedMenu(world,0,12,true,resize(209644),world) && world.size()==available);
    input=world;
    CHECK(invoke(15,NMB_TRACKER_SET,0,1) && output.size()==limit &&
          std::equal(world.begin(),world.end(),output.begin()+248));

    // An older record exceeds the new growth limit by one byte.
    std::array<SavedMenu,1> rows{{{0,12,{}}}};
    rows[0].value.left.resize(209649);
    CHECK(EncodeFixedMenus(rows,world)==Status::Ok && world.size()==available+6);
    CHECK(UpdateFixedMenu(world,0,12,false,resize(209648),world) && world.size()==available+1);
    CHECK(UpdateFixedMenu(world,0,12,false,move,world) && world.size()==available+1);
    const auto over=world;
    CHECK(!UpdateFixedMenu(world,0,12,false,resize(209649),world) && world==over);
    CHECK(UpdateFixedMenu(world,0,12,false,resize(209647),world) && world.size()==available-4);
    input=world;
    CHECK(invoke(0,NMB_TRACKER_SET,0,1) && output.size()==limit-4);
    return 0;
}
int run() {
    CHECK(invoke() && output.empty() && submitted==TrackerBits{});
    CHECK(invoke(0,1) && output.empty());
    CHECK(invoke(15,1,115,1) && submitted.back()==8);
    Bytes golden(252);
    std::memcpy(golden.data(),"NEET",4);
    golden[4]=1;
    golden[247]=8;
    golden[248]=0x1b;
    golden[249]=0xe7;
    golden[250]=0x28;
    golden[251]=0xd6;
    CHECK(output==golden);
    input=golden;
    CHECK(invoke(15) && output==golden && submitted.back()==8);
    CHECK(invoke(0) && output==golden && submitted==TrackerBits{});
    CHECK(invoke(15,1,115,1) && output==golden);
    CHECK(invoke(15,1,115,0) && submitted==TrackerBits{} && output.size()==252);
    input=output;
    CHECK(invoke(15) && submitted==TrackerBits{} && output==input);
    for (unsigned peer=0;peer<16;++peer) {
        TrackerBits expected{};
        for (unsigned slot=0;slot<116;++slot) {
            expected[slot/8]|=static_cast<uint8_t>(1u<<(slot%8));
            CHECK(invoke(peer,1,slot,1) && submitted==expected);
            input=output;
        }
    }
    for (unsigned peer=0;peer<16;++peer) {
        CHECK(invoke(peer) && output==input && submitted.back()==15);
        for (unsigned i=0;i<14;++i) CHECK(submitted[i]==255);
    }
    CHECK(!invoke(16) && !step);
    CHECK(!invoke(0,2) && !step);
    CHECK(!invoke(0,0,1) && !step);
    CHECK(!invoke(0,0,0,1) && !step);
    CHECK(!invoke(0,1,116) && !step);
    CHECK(!invoke(0,1,0,2) && !step);
    for (reject=1;reject<=3;++reject) CHECK(!invoke(0,1,0,0) && step==reject && output==input);
    reject=0;
    auto damaged=[](Bytes bytes,bool repair) {
        if (repair) {
            bytes.resize(bytes.size()-4);
            menu_wire::Put(bytes,menu_wire::Checksum(bytes));
        }
        input=bytes;
        return !invoke() && step==1;
    };
    auto bad=golden;
    bad[8]^=1;
    CHECK(damaged(bad,false));
    bad=golden;
    bad[247]=16;
    CHECK(damaged(bad,true));
    bad=golden;
    bad[4]=2;
    CHECK(damaged(bad,true));
    bad=golden;
    bad.pop_back();
    CHECK(damaged(bad,true));
    bad=golden;
    bad.insert(bad.begin()+248,golden.begin(),golden.end());
    CHECK(damaged(bad,true));
    std::vector<SavedMenu> rows{{1,12,{}}};
    DifficultyChoices choices{};
    for (unsigned variant=1;variant<=3;++variant) {
        if (variant&2) choices[65]=std::uint16_t{0};
        const auto menus=(variant&1)?rows:std::vector<SavedMenu>{};
        CHECK(EncodeFixedRecord(choices,menus,input)==Status::Ok);
        CHECK(invoke() && output==input && submitted==TrackerBits{});
        CHECK(invoke(0,1,0,1) && output.size()==input.size()+252 &&
              std::equal(input.begin(),input.end(),output.begin()+248));
        input=output;
        CHECK(UpdateFixedMenu(std::span<const uint8_t>(input),1,12,true,
            [](RegionMenu& menu,bool){menu.lockPosition=42;return true;},output));
        input=output;
        CHECK(invoke() && submitted[0]==1 && output==input);
        // Toggle a different player in an already wrapped record.
        CHECK(invoke(15,NMB_TRACKER_SET,115,1) && submitted[14]==8 && output.size()==input.size());
        CHECK(std::equal(input.begin()+248,input.end()-4,output.begin()+248));
        auto prior=input;
        input=output;
        CHECK(invoke(15,NMB_TRACKER_SET,115,0) && output==prior);
        input=prior;
        DifficultyChoices restored{};
        std::vector<SavedMenu> parsed;
        CHECK(DecodeFixedRecord(input,restored,parsed)==Status::Ok && restored==choices &&
              parsed.size()==1 && parsed.front().value.lockPosition==42);
        if (variant&2) {
            NmbDifficultyRecord load{};
            load.size=sizeof load;
            load.version=1;
            load.mode=NMB_DIFFICULTY_LOAD;
            load.generation=load.source_sequence=1;
            load.bytes=static_cast<uint32_t>(input.size());
            load.copy_record=copy;
            load.submit_choices=[](const int16_t* values,uint32_t count)->int {
                return count==66 && values && values[65]==0 && values[0]==-1;
            };
            step=0;
            CHECK(nee::DifficultyCallback(&load,sizeof load));
        }
        bad=input;
        bad[bad.size()-5]^=1;
        CHECK(damaged(bad,true));
    }
    for (unsigned id=13;id<=16;++id) rows.push_back({1,id,{}});
    rows.back().value.left.resize(209643);
    CHECK(EncodeFixedMenus(rows,input)==Status::Ok && input.size()==NMB_ENUM_RECORD_LIMIT);
    CHECK(!invoke(0,1,0,1) && step==1);
    return 0;
}
}

namespace restore_test {
using namespace nee::saved;
using tracker_test::input;
using tracker_test::output;
using tracker_test::step;
enum class Case { Normal, Skip, Empty, Aborted, Invalid, Width, Overflow, Changed, Short, Broken, Flags, ValidError, LateError };
Case mode{};
unsigned first{},last{},reads{},checks{},freezes{};
int __cdecl defaults(uint32_t ordinal,uint32_t* sizes,NmbMenuButton* out,uint32_t capacity) {
    if (step!=1 || !sizes) return -1;
    if (ordinal==31 && !out && !capacity && ++last==1) return mode==Case::LateError?-1:0;
    if (ordinal!=8) return -1;
    if (!out) {
        if (capacity || ++first!=1) return -1;
        if (mode==Case::Skip) return 0;
        if (mode==Case::Empty) return 1;
        if (mode==Case::Aborted) return -1;
        if (mode==Case::Invalid) return 2;
        sizes[0]=mode==Case::Width?10:4;
        sizes[1]=mode==Case::Overflow?UINT32_MAX:2;
        sizes[2]=1;
        return 1;
    }
    if (++reads!=1 || capacity!=7 || sizes[0]!=4 || sizes[1]!=2 || sizes[2]!=1) return -1;
    if (mode==Case::Broken) return 0;
    if (mode==Case::Changed) ++sizes[2];
    // Valid old button, obsolete button, no fallback, resolved zero.
    out[0]={111,0,1,0};
    out[1]={112,0,1,0};
    out[2]={};
    out[3]={0,0,1,0};
    out[4]={113,0,1,0};
    out[5]={};
    if (mode!=Case::Short) out[6]={114,0,1,0};
    if (mode==Case::Flags) out[6].production_chain=1;
    return 1;
}
int __cdecl valid(uint32_t id) {
    ++checks;
    if (mode==Case::ValidError || !id || id==999) return -1;
    return id==100 || id==112;
}
int __cdecl freeze(const void* data,uint32_t bytes,const NmbEnumRoute* routes,uint32_t count) {
    if (++freezes!=1 || step!=1 || !data || !bytes || routes || count) return 0;
    const auto* p=static_cast<const uint8_t*>(data);
    output.assign(p,p+bytes);
    return 1;
}
bool invoke(Case scenario) {
    mode=scenario;
    step=first=last=reads=checks=freezes=0;
    NmbMenuRestore event{};
    event.header={sizeof event,1,NMB_ENUM_FIXED_MENU,0,1,1,1,
        static_cast<uint32_t>(input.size()),nullptr,tracker_test::copy,nullptr,freeze};
    event.defaults=defaults;
    event.valid=valid;
    return nee::MenuRestoreCallback(&event,sizeof event);
}
int run() {
    DifficultyChoices choices{};
    choices[65]=uint16_t{0};
    TrackerRows flags{};
    flags[15][14]=8;
    std::vector<SavedMenu> rows{{0,12,{}},{0,35,{}},{15,12,{}}};
    auto& old=rows[0].value;
    old.lockPosition=0x123456789abcdef0ULL;
    old.buttons[0]={100,1};
    old.buttons[1]={101,1};
    old.buttons[2]={102,1};
    old.buttons[3]={103,1};
    old.left.push_back({200,1});
    rows[1].value.buttons[1]={999,1}; // Unbound Region. No validity callback.
    rows[2].value.right.push_back({201,1});
    CHECK(EncodeFixedRecord(choices,rows,flags,input)==Status::Ok);
    for (auto scenario:{Case::Skip,Case::Empty}) {
        CHECK(invoke(scenario) && first==1 && last==1 && !reads && !checks && freezes==1 && output==input);
    }
    for (auto scenario:{Case::Aborted,Case::Invalid,Case::Width,Case::Overflow,Case::Changed,Case::Short,
                        Case::Broken,Case::Flags,Case::ValidError,Case::LateError}) {
        CHECK(!invoke(scenario) && first==1 && !freezes && output==input);
    }
    CHECK(invoke(Case::Normal) && first==1 && last==1 && reads==1 && checks==4 && freezes==1);
    old.buttons[1]={112,0};
    old.buttons[3]={};
    old.right.push_back({114,0});
    rows[2].value.buttons[0]={111,0};
    rows[2].value.buttons[1]={112,0};
    rows[2].value.left.push_back({113,0});
    Bytes expected;
    CHECK(EncodeFixedRecord(choices,rows,flags,expected)==Status::Ok && output==expected);
    input=output;
    CHECK(invoke(Case::Normal) && output==input && freezes==1);
    input.back()^=1;
    CHECK(!invoke(Case::Normal) && !first && !last && !freezes);

    // Repairing one empty side adds five bytes. The first legacy menu
    // would leave only 251 bytes for NEET, the second leaves 256.
    rows={{0,12,{}}};
    rows[0].value.left.resize(209647);
    CHECK(EncodeFixedMenus(rows,input)==Status::Ok && input.size()==1048320);
    CHECK(!invoke(Case::Normal) && !freezes);
    rows[0].value.left.pop_back();
    CHECK(EncodeFixedMenus(rows,input)==Status::Ok);
    CHECK(invoke(Case::Normal) && output.size()==1048320 && freezes==1);
    input=output;
    CHECK(tracker_test::invoke(0,NMB_TRACKER_SET,0,1) && output.size()==1048572);
    return 0;
}
}

static int checksumCompatibility() {
    using namespace nee::saved;
    // Keep an independent bitwise reference for previously written records.
    const Bytes digits{'1','2','3','4','5','6','7','8','9'};
    CHECK(menu_wire::Checksum(digits)==0xcbf43926u && menu_wire::Checksum({})==0);
    Bytes bytes(NMB_ENUM_RECORD_LIMIT);
    std::uint32_t crc=0xffffffff;
    for (size_t i=0;i<bytes.size();++i) {
        bytes[i]=static_cast<uint8_t>(i+(i>>8));
        crc^=bytes[i];
        for (unsigned bit=0;bit<8;++bit)
            crc=(crc>>1)^((crc&1)?0xedb88320u:0u);
        if (i<256 || i==4095 || i+1==bytes.size())
            CHECK(menu_wire::Checksum(std::span<const uint8_t>(bytes).first(i+1))==~crc);
    }
    return 0;
}

int main() {
    CHECK(checksumCompatibility()==0);
    CHECK(tracker_test::run()==0);
    CHECK(tracker_test::combined()==0);
    CHECK(tracker_test::reservation()==0);
    CHECK(restore_test::run()==0);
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
