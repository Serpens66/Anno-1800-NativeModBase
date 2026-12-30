#include "offline_image.h"
#include "../profiles.h"
#include <MinHook.h>
#include <cstdio>
static bool failFlush{};
static BOOL fixtureFlush(HANDLE process,LPCVOID address,SIZE_T length) {
    if (!FlushInstructionCache(process,address,length)) return FALSE;
    if (!failFlush) return TRUE;
    failFlush=false;
    return FALSE;
}
#define FlushInstructionCache fixtureFlush
#define NMB_DIFFICULTY_OFFLINE
#include "../groups.h"
#include "../difficulty_provider.h"
#include "../popup_table.h"
#undef FlushInstructionCache

namespace {
namespace dc=nmb::difficulty;
using B=unsigned char;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#x); return false; } } while(false)

bool selectionTransfer(bool steam) {
    namespace p=nmb::difficulty::provider;
    namespace ar=nmb::enum_archive;
    namespace notices=ar::reset_notice;
    namespace mode=nmb::slot_ore::mode;
    namespace src=nmb::enum_sources;
    B storage[16]{},manager[0x90]{},settings[0x100]{},replacement[0x100]{};
    auto raw=[](auto* ptr) {return reinterpret_cast<uintptr_t>(ptr);};
    auto field=[](B* address,uintptr_t v) {std::memcpy(address,&v,sizeof v);};
    uintptr_t original=raw(storage)+(steam?0x52db2f0:0x52d7d50),next=original;
    field(storage,raw(manager+8));
    field(manager+0x50,raw(settings));
    field(manager+0x58,raw(&original));
    nmb::Group group("test.module","difficulty");
    group.state=NMB_GROUP_ACTIVE;
    p::receiver=&group;
    p::base=storage;
    p::steam=steam;
    mode::sites={};
    nmb::deliveryEnabled=true;
    src::enabled=true;
    src::pass.receipt=9;
    auto& menu=p::pending;
    menu.key=p::setup();
    CHECK(menu.key && menu.key.pending==raw(&original));
    menu.values.fill(-1);
    menu.values[0]=0;
    menu.values[65]=1;
    menu.menuRevision=4;
    p::newSetup({notices::Event::TemplateReapplied,raw(&original),4,5,140985,0});
    CHECK(p::sealed.startRevision==5 && p::sealed.launch==menu.key);
    ar::rebind::Change change{{raw(manager),raw(settings),raw(&original),5,9,false,false},
        {raw(manager),raw(replacement),raw(&next),6,9,false,false}};
    auto wrong=change;
    wrong.before.receipt=8;
    p::restored(wrong);
    CHECK(p::sealed.startRevision==5);
    p::restored(change);
    CHECK(p::sealed.startRevision==6 && p::sealed.launch.pending==raw(&next));
    // A late text request may replace the preview after the object exchange.
    menu={};
    menu.values.fill(-1);
    CHECK(p::sealed.values[0]==0 && p::sealed.values[65]==1);
    p::restored(change);
    CHECK(p::sealed.startRevision==6);
    p::newSetup({notices::Event::ModeSelected,raw(&next),6,6,140985,0});
    CHECK(!p::sealed.key && !p::pending.key);
    p::receiver=nullptr;
    p::base=nullptr;
    src::pass.receipt=0;
    src::enabled=false;
    nmb::deliveryEnabled=false;
    return true;
}

bool flip(B* p) {
    DWORD old{},unused{};
    CHECK(VirtualProtect(p,1,PAGE_READWRITE,&old));
    *p^=1;
    CHECK(VirtualProtect(p,1,old,&unused));
    return !!FlushInstructionCache(GetCurrentProcess(),p,1);
}
bool protection(const void* ptr,DWORD expected) {
    MEMORY_BASIC_INFORMATION m{};
    return VirtualQuery(ptr,&m,sizeof m) && m.Protect==expected;
}
void unused() {}
bool observed{};
B* mockFactory(B* owner,uint16_t) {
    observed=dc::started.load();
    return owner;
}
namespace ow=dc::owner;
namespace od=ow::detail;
using c2::xml::Node;
Node node(const char* name,const Node* child=nullptr,const char* text=nullptr) {
    return {nullptr,name,text,-1,0,child,nullptr};
}
struct Small {
    void* reserved;
    short ids[4];
    void* entries[3];
    size_t count;
    unsigned char mode;
};
static_assert(offsetof(Small,mode)==0x30);
Small asset{},tipAsset{};
int replaceTip{};
int switchAfter{};
B* lookup(void*,unsigned guid) {
    if (guid==500792) {
        if (replaceTip && !--replaceTip) return nullptr;
        return reinterpret_cast<B*>(&tipAsset);
    }
    if (switchAfter && !--switchAfter) {
        asset.entries[1]=asset.entries[0];
    }
    return guid==2002450?reinterpret_cast<B*>(&asset):nullptr;
}
B* fakeConstructor(B* o,B*) { SetLastError(113); return o; }
B* fakeClone(B* o,B* dest) {
    od::onConstruct(dest,nullptr);
    memcpy(dest,o,0xdc8);
    return dest;
}
void fakeUnary(B*) {}
int mode{};
unsigned char fakeXml(B* o,B*) {
    if (mode!=2) od::resetFor(o,od::resetCaller);
    if (mode==3) od::onReset(o);
    if (mode==4) {
        od::onDestroy(o);
        od::onConstruct(o,nullptr);
    }
    SetLastError(117);
    return mode==1?0:1;
}

bool labelRecovery(B* b,bool steam,const ow::Snapshot& snapshot) {
    namespace p=dc::provider;
    namespace ui=c2::ui::impl;
    p::base=b;
    p::steam=steam;
    ui::provider={nullptr,p::describe,p::get,p::set,p::log,p::begin,p::end,p::textStatus};
    auto& menu=p::pending;
    menu.key.pending=1;
    menu.definitions=snapshot.data;
    menu.values.fill(-1);
    menu.values[0]=2;
    p::Scope pin{menu.key,snapshot,menu.values};
    auto draw=[&](unsigned missing) {
        ui::Scope frame{&pin};
        // Only text lookup is synthetic. Use the actual XML snapshot and InfoTip getter.
        return ui::checkRow(33,&frame,[&](unsigned id,std::wstring& text) {
            text=L"Translated";
            return id!=missing;
        });
    };
    CHECK(draw(133) && menu.invalid[0]);
    CHECK(!draw(0) && !menu.invalid[0]);
    CHECK(draw(103) && menu.invalid[0]);
    p::sealed=menu;
    ++menu.key.receipt;
    CHECK(!draw(0) && menu.invalid[0]);
    --menu.key.receipt;
    CHECK(!draw(0) && !menu.invalid[0] && menu.values[0]==2 && p::sealed.invalid[0]);
    menu.definitions=std::make_shared<const c2::xml::Catalog>(*snapshot.data);
    CHECK(draw(103) && !menu.invalid[0]);
    p::log(p::View::Editor,0,33,"missing choice text",nullptr);
    CHECK(!menu.invalid[0] && !menu.invalid[65]);
    p::reset();
    ui::provider={};
    p::base=nullptr;
    return true;
}

bool ownerTest(B* b,bool steam) {
    od::construct=fakeConstructor;
    od::clone=fakeClone;
    od::reset=od::destroy=fakeUnary;
    od::decode=fakeXml;
    CHECK(od::resetCaller==b+(steam?0x21b6b60:0x21b31b0)+0x28);
    B firstProperty[0xdc8]{},secondProperty[0xdc8]{};
    auto vt=b+(steam?0x52db390:0x52d7df0);
    memcpy(firstProperty,&vt,sizeof vt);
    for (unsigned k:{33u,98u}) {
        unsigned text=100+k,hintId=500792;
        memcpy(firstProperty+0x980+8*k,&text,4);
        memcpy(firstProperty+0x984+8*k,&hintId,4);
        firstProperty[0xc98+k]=1;
        firstProperty[0xcfb+k]=k==98;
        firstProperty[0xd5e+k]=k==33;
    }
    od::Lookup virtuals[4]{nullptr,nullptr,nullptr,lookup};
    auto address=virtuals;
    auto registry=&address;
    auto cell=b+nmb::unique_types::layout(steam).registry;
    DWORD old{},unusedProtection{};
    CHECK(VirtualProtect(cell,sizeof registry,PAGE_READWRITE,&old));
    memcpy(cell,&registry,sizeof registry);
    asset={nullptr,{506,507,508,0},{secondProperty,firstProperty,nullptr},3,0};
    CHECK(!ow::current(b,steam));
    // Property 640 is an independent typed asset. Run the original getter.
    B* property[2]{b+(steam?0x52ec640:0x52e5748),nullptr};
    tipAsset={nullptr,{639,640,641,0},{nullptr,property,nullptr},3,0};
    SetLastError(456);
    CHECK(ow::hasInfoTip(b,steam,500792) && GetLastError()==456);
    for (auto id:{0u,11610u,2002450u,0xffffffffu})
        CHECK(!ow::hasInfoTip(b,steam,id));
    CHECK(!ow::hasInfoTip(b,!steam,500792));
    tipAsset.ids[1]=638;
    CHECK(!ow::hasInfoTip(b,steam,500792));
    tipAsset.ids[1]=640;
    tipAsset.entries[1]=firstProperty;
    CHECK(!ow::hasInfoTip(b,steam,500792));
    tipAsset.entries[1]=property;
    replaceTip=2;
    CHECK(!ow::hasInfoTip(b,steam,500792));
    auto entry=b+(steam?0x2022290:0x201e8e0);
    CHECK(flip(entry+0x17) && !ow::hasInfoTip(b,steam,500792) && flip(entry+0x17));
    CHECK(ow::hasInfoTip(b,steam,500792));
    CHECK(od::onConstruct(firstProperty,nullptr)==firstProperty && GetLastError()==113);
    Node labels[]={node("ValueName",nullptr,"101"),node("ValueName",nullptr," 102 "),node("ValueName",nullptr,"103"),node("ValueName",nullptr,"104")};
    Node items[4]{};
    for (int i=0;i<4;i++) {
        items[i]=node("Item",&labels[i]);
        if (i && i<3) items[i-1].next=&items[i];
    }
    auto list=node("Choices",items);
    auto def=node("DefaultIndex",nullptr,"1");
    list.next=&def;
    auto first=node("Mod1",&list),last=node("Mod66",&list),unknown=node("Mod67",&list);
    first.next=&last;
    last.next=&unknown;
    auto desc=node("Descriptions",&first),root=node("DifficultySettings",&desc);
    const Node* stackNodes[8]{};
    struct Cursor {
        void* pad;
        const Node** begin;
        const Node** top;
        const Node** end;
        const Node* current;
        unsigned char reserved[0x91-0x28];
        unsigned char mode;
    };
    static_assert(offsetof(Cursor,mode)==0x91);
    Cursor cursor{nullptr,stackNodes,stackNodes,stackNodes+8,&root,{},1};
    auto reader=reinterpret_cast<B*>(&cursor);
    CHECK(od::onXml(firstProperty,reader)==1 && GetLastError()==117);
    auto snapshot=ow::current(b,steam);
    CHECK(snapshot && !snapshot.reason(33) && !snapshot.reason(98));
    c2::menu::Choice choice{};
    c2::menu::Display row{};
    CHECK(snapshot.describe(33,choice,row) && choice.defaultIndex==1 && choice.names.size()==3 &&
          choice.names[1]==102 && row.description==133 && row.infoTip==500792 &&
          row.inverted && !row.fixedCampaign && row.fixedCreative);
    CHECK(snapshot.describe(98,choice,row) && row.description==198 && row.fixedCampaign && !row.fixedCreative);
    for (int k:{15,32,34,99,-1}) CHECK(!snapshot.describe(k,choice,row) && choice.names.empty() && snapshot.reason(k));
    CHECK(labelRecovery(b,steam,snapshot));
    CHECK(od::onClone(firstProperty,secondProperty)==secondProperty);
    asset.entries[1]=secondProperty;
    auto copy=ow::current(b,steam);
    CHECK(copy && copy.data!=snapshot.data && copy.describe(98,choice,row));
    asset.entries[1]=firstProperty;
    switchAfter=2;
    CHECK(!ow::current(b,steam) && asset.entries[1]==secondProperty);
    od::onReset(firstProperty);
    CHECK(ow::current(b,steam).data==copy.data);
    asset.entries[1]=firstProperty;
    CHECK(!ow::current(b,steam));
    CHECK(snapshot.describe(33,choice,row) && choice.names[0]==101);
    for (int m:{1,2,3,4}) {
        mode=m;
        CHECK(!!od::onXml(firstProperty,reader)==(m!=1));
        CHECK(!ow::current(b,steam));
    }
    mode=0;
    cursor.mode=0;
    CHECK(od::onXml(firstProperty,reader) && !ow::current(b,steam));
    cursor.mode=1;
    CHECK(od::onXml(firstProperty,reader));
    auto previousVt=firstProperty[0];
    firstProperty[0]^=1;
    CHECK(!ow::current(b,steam));
    firstProperty[0]=previousVt;
    CHECK(ow::current(b,steam));
    def.value="3";
    CHECK(od::onXml(firstProperty,reader));
    auto invalid=ow::current(b,steam);
    CHECK(invalid && !invalid.describe(33,choice,row) && !strcmp(invalid.reason(33),"DefaultIndex outside Choices"));
    def.value="0";
    labels[1].value="0";
    CHECK(od::onXml(firstProperty,reader));
    CHECK(!strcmp(ow::current(b,steam).reason(98),"invalid or duplicate ValueName"));
    labels[1].value="102";
    auto duplicate=node("Mod1",&list);
    unknown.next=&duplicate;
    CHECK(od::onXml(firstProperty,reader));
    CHECK(!strcmp(ow::current(b,steam).reason(33),"duplicate ModN") && !ow::current(b,steam).reason(98));
    unknown.next=nullptr;
    auto duplicateList=node("Choices",items);
    def.next=&duplicateList;
    CHECK(od::onXml(firstProperty,reader));
    CHECK(!strcmp(ow::current(b,steam).reason(33),"duplicate Choices"));
    def.next=nullptr;
    list.next=nullptr;
    CHECK(od::onXml(firstProperty,reader));
    auto defaulted=ow::current(b,steam);
    CHECK(defaulted.describe(33,choice,row) && choice.defaultIndex==0);
    CHECK(!od::catalog.clone(secondProperty,firstProperty,snapshot.data));
    CHECK(!od::catalog.get(secondProperty));
    auto previous=od::catalog.begin(firstProperty);
    auto next=od::catalog.begin(firstProperty);
    CHECK(!od::catalog.publish(firstProperty,previous,copy.data));
    CHECK(od::catalog.publish(firstProperty,next,copy.data));
    od::onDestroy(firstProperty);
    CHECK(!ow::current(b,steam));
    od::onConstruct(firstProperty,nullptr);
    CHECK(!ow::current(b,steam));
    CHECK(od::onXml(firstProperty,reader));
    CHECK(ow::current(b,steam).data!=snapshot.data);
    od::onDestroy(firstProperty);
    od::onDestroy(secondProperty);
    memset(cell,0,sizeof registry);
    CHECK(VirtualProtect(cell,sizeof registry,old,&unusedProtection));
    CHECK(!ow::current(b,steam));
    return true;
}

bool run(const wchar_t* path,bool steam) {
    nmb_test::OfflineImage file;
    CHECK(file.Load(path,nmb::Profiles[steam].hash,true));
    auto* b=file.base;
    const auto& sites=steam?dc::steamLayout:dc::ubisoft;
    const auto& checks=steam?dc::keepS:dc::keepU;
    const auto& regions=steam?dc::guardsS:dc::guardsU;
    CHECK(!dc::validImage(reinterpret_cast<B*>(GetModuleHandleW(nullptr))));
    CHECK(!dc::prepare(nullptr,!steam,b) && dc::prepare(nullptr,steam,b));
    nmb::HookRegistry empty,claimed;
    CHECK(dc::claim(b,steam,empty,&claimed));
    CHECK(claimed.reservations().size()==regions.size()+7);
    CHECK(!dc::claim(b,steam,claimed,nullptr) && !dc::claim(b,steam,empty,&claimed));
    nmb::HookRegistry other;
    CHECK(nmb::popups::claim(b,steam,empty,&other));
    CHECK(dc::claim(b,steam,other,nullptr) && nmb::popups::claim(b,steam,claimed,nullptr));
    auto collision=[&](unsigned rva) {
        nmb::HookRegistry taken,pending;
        void* original{};
        CHECK(taken.require({"collision",b+rva,b,&original,0,1}));
        CHECK(!dc::claim(b,steam,taken,&pending) && pending.reservations().empty());
        return true;
    };
    for (auto& g:regions) CHECK(collision(g.end-1));
    for (auto& k:checks) CHECK(collision(k.rva));
    CHECK(collision(dc::namesRva(steam)+sizeof dc::names-1));
    auto pristine=[&]() {
        for (auto& s:sites) CHECK(!memcmp(b+s.rva,s.bytes,s.length) && protection(b+s.operand,PAGE_EXECUTE_READ));
        return true;
    };
    CHECK(pristine());
    dc::createProperty=mockFactory;
    CHECK(dc::create(b,506)==b && !observed);
    CHECK(dc::create(b,507)==b && observed);
    CHECK(dc::create(b,508)==b && observed);
    dc::createProperty=nullptr;
    dc::started.store(false); // independent fixture case only
    for (auto& s:sites) {
        CHECK(flip(b+s.operand) && !dc::prepare(nullptr,steam,b) && flip(b+s.operand));
    }
    for (auto& k:checks) CHECK(flip(b+k.rva) && !dc::prepare(nullptr,steam,b) && flip(b+k.rva));
    // The factory is shared but the two local branches and all guarded ranges are disjoint.
    nmb::popups::Plan popup{b,steam};
    CHECK(popup.build() && NmbStartupEdit(popup.apply,&popup)==MH_OK && popup.matches());
    CHECK(dc::prepare(nullptr,steam,b));
    CHECK(collision(dc::factory(steam)+0x9a) && collision(dc::factory(steam)+0x7868+507*4));
    std::array<nmb::HookSpec,8> hooks{};
    nmb::HookRegistry self;
    const char* labels[]{"ctor","destroy","reset","xml","clone","factory","editor","summary"};
    using Fn=void(*)();
    Fn orig[8]{};
    const auto lifetime=ow::hooks(b,steam);
    for (unsigned i=0;i<8;i++) {
        const auto g=dc::Entries::range(steam,i);
        auto& h=hooks[i];
        if (i<6) h=lifetime[i];
        else h={labels[i],b+g.begin,reinterpret_cast<void*>(unused),reinterpret_cast<void**>(&orig[i]),0,g.end-g.begin};
        CHECK(self.require(h));
        CHECK(MH_CreateHook(h.target,h.detour,h.original)==MH_OK);
        CHECK(MH_QueueEnableHook(h.target)==MH_OK);
    }
    CHECK(!dc::claim(b,steam,self,nullptr));
    CHECK(dc::claim(b,steam,self,nullptr,hooks));
    CHECK(!dc::claim(b,steam,empty,nullptr,hooks));
    CHECK(!dc::claim(b,steam,self,nullptr,std::span(hooks).first(4)));
    std::swap(hooks[1],hooks[3]);
    CHECK(!dc::claim(b,steam,self,nullptr,hooks));
    std::swap(hooks[1],hooks[3]);
    for (auto& h:hooks) {
        const auto id=h.id;
        h.id="unrelated";
        CHECK(!dc::claim(b,steam,self,nullptr,hooks));
        h.id=id;
        void* otherOriginal{};
        const auto original=h.original;
        h.original=&otherOriginal;
        CHECK(!dc::claim(b,steam,self,nullptr,hooks));
        h.original=original;
        auto save=h.detour;
        h.detour=b;
        CHECK(!dc::claim(b,steam,self,nullptr,hooks));
        h.detour=save;
    }
    dc::Entries active;
    CHECK(!active.bind(b,steam,std::span(hooks).first(4)));
    CHECK(active.bind(b,steam,hooks));
    CHECK(!dc::guards(b,steam,0,&active));
    CHECK(MH_ApplyQueued()==MH_OK);
    CHECK(!dc::guards(b,steam) && dc::guards(b,steam,0,&active));
    CHECK(!dc::factoryBytes(b,steam) && dc::factoryBytes(b,steam,&active));
    for(auto& h:hooks) {
        int32_t displacement{};
        auto entry=static_cast<B*>(h.target);
        memcpy(&displacement,entry+1,4);
        auto relay=reinterpret_cast<B*>(reinterpret_cast<uintptr_t>(entry)+5+displacement);
        auto saved=*h.original;
        *h.original=nullptr;
        CHECK(!dc::guards(b,steam,0,&active));
        *h.original=saved;
        for(auto ptr:{entry,static_cast<B*>(saved),static_cast<B*>(saved)+5,relay,relay+6}){
            CHECK(flip(ptr) && !dc::guards(b,steam,0,&active) && flip(ptr));
        }
    }
    dc::Plan blocked{b,steam,active};
    CHECK(!ow::activate(b,steam,blocked));
    CHECK(blocked.build() && blocked.ready());
    for (auto rva:{steam?0x62da320u:0x62d5050u,steam?0x62da330u:0x62d5060u,
                   dc::namesRva(steam),regions.back().end-1,dc::factory(steam)+0x40,dc::factory(steam)+0x7868+507*4,
                   0x6422450u+(steam?0x5230u:0u),0x642246cu+(steam?0x5230u:0u),0x642275cu+(steam?0x5230u:0u)}) {
        CHECK(flip(b+rva) && !blocked.ready());
        CHECK(NmbStartupEdit(blocked.apply,&blocked)!=MH_OK && !blocked.written_);
        CHECK(flip(b+rva) && blocked.ready() && pristine());
    }
    {
        dc::Plan interrupted{b,steam,active};
        CHECK(interrupted.build());
        failFlush=true;
        CHECK(NmbStartupEdit(interrupted.apply,&interrupted)!=MH_OK);
        CHECK(!failFlush && !interrupted.written_ && interrupted.restored_ && pristine());
    }
    dc::observe();
    CHECK(!blocked.ready() && NmbStartupEdit(blocked.apply,&blocked)!=MH_OK && pristine());
    dc::started.store(false); // independent fixture case only
    CHECK(blocked.ready());
    const char* const* table{};
    {
        dc::Plan plan{b,steam,active};
        CHECK(plan.build() && !plan.build() && plan.ready());
        CHECK(NmbStartupEdit(plan.apply,&plan)==MH_OK);
        CHECK(plan.written_ && plan.restored_ && plan.matches() && !plan.ready());
        CHECK(!dc::prepare(nullptr,steam,b) && !blocked.ready());
        unsigned indexed=0;
        for (auto& s:sites) {
            unsigned value{};
            memcpy(&value,b+s.operand,s.width);
            CHECK(protection(b+s.operand,PAGE_EXECUTE_READ));
            auto off=s.operand-s.rva;
            CHECK(!memcmp(b+s.rva,s.bytes,off) && !memcmp(b+s.operand+s.width,s.bytes+off+s.width,s.length-off-s.width));
            if (s.kind==dc::Change::Indexed) {
                auto p=reinterpret_cast<const char* const*>(reinterpret_cast<uintptr_t>(b)+value);
                CHECK(value>0 && value<=INT32_MAX && (!table || table==p) && protection(p,PAGE_READONLY));
                table=p;
                ++indexed;
            } else if (s.kind==dc::Change::Size) CHECK(value==0xdc8);
            else if (s.kind==dc::Change::Field) {
                unsigned expected{};
                switch (s.original) {
                    case 0x630:case 0x634:case 0x684:expected=s.original+0x350;break;
                    case 0x780:expected=0xc98;break;
                    case 0x900:expected=0xcfb;break;
                    case 0x95c:expected=0xd5e;break;
                }
                CHECK(value==expected && expected);
            } else CHECK(value==s.original+66);
            CHECK(flip(b+s.operand) && !plan.matches() && flip(b+s.operand));
        }
        CHECK(indexed==9 && plan.matches());
        CHECK(!ow::activate(b,!steam,plan) && ow::activate(b,steam,plan));
        for (auto& g:regions) CHECK(flip(b+g.end-1) && !plan.matches() && flip(b+g.end-1));
        for (auto& k:checks) CHECK(flip(b+k.rva) && !plan.matches() && flip(b+k.rva));
        auto* last=reinterpret_cast<B*>(const_cast<char*>(table[98]));
        CHECK(flip(last) && !plan.matches() && flip(last) && plan.matches());
    }
    CHECK(popup.matches());
    CHECK(MH_DisableHook(MH_ALL_HOOKS)==MH_OK);
    for (auto& h:hooks) CHECK(MH_RemoveHook(h.target)==MH_OK);
    CHECK(dc::factoryBytes(b,steam));
    CHECK(ownerTest(b,steam));
    for (unsigned i=0;i<33;++i) CHECK(!strcmp(table[i],dc::names[i]));
    for (unsigned i=1;i<=66;++i) {
        char expected[16]{};
        sprintf_s(expected,"Mod%u",i);
        CHECK(!strcmp(table[32+i],expected));
    }
    return true;
}
}
int wmain(int argc,wchar_t** argv) {
    if (argc!=3 || MH_Initialize()!=MH_OK) return 1;
    bool steam=!wcscmp(argv[2],L"steam");
    bool ok=(steam || !wcscmp(argv[2],L"ubisoft")) && selectionTransfer(steam) && run(argv[1],steam);
    if (MH_Uninitialize()!=MH_OK || !ok) return 2;
    std::printf("PASS: %s private fixture, 127 sites, 28 guards, 24 keep, 99 names, InfoTip 640, owner/clone/reset/XML, eight hooks, conflict and rollback\n",steam?"Steam":"Ubisoft");
    return 0;
}
