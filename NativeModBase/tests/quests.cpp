#include "combat_matrix.h"
#include "../profiles.h"
#include <MinHook.h>

static bool failFlush{};
static BOOL fixtureFlush(HANDLE process,LPCVOID address,SIZE_T length) {
    if (!FlushInstructionCache(process,address,length)) return FALSE;
    if (!failFlush) return TRUE;
    failFlush=false;
    return FALSE;
}
#define FlushInstructionCache fixtureFlush
#include "../quest_table.h"
#undef FlushInstructionCache

namespace {
namespace c=nmb::quests;
using B=unsigned char;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"quests:%d: %s\n",__LINE__,#x); return false; } } while (false)

bool flip(B* p) {
    DWORD old{},unused{};
    CHECK(VirtualProtect(p,1,PAGE_READWRITE,&old));
    *p^=1;
    CHECK(VirtualProtect(p,1,old,&unused));
    return !!FlushInstructionCache(GetCurrentProcess(),p,1);
}
namespace o=c::owner;
// Run the original choice loops with inline strings only. Replace the XML
// source, locale conversion and CRT import in this private image.
struct Small { char data[16]; size_t size,capacity; };
static void input(const char* token,const char*,Small* out) {
    *out={};
    strcpy_s(out->data,token);
    out->size=strlen(token);
    out->capacity=15;
}
static B identity(B v) { return v; }
static int compare(const void* a,const void* b,size_t n) { return memcmp(a,b,n); }
bool choices(nmb_test::OfflineImage& file,bool steam,bool active) {
    combat_matrix::Doubles mocks{file};
    CHECK(mocks.mock(0x77b40,input) && mocks.mock(0x51370,identity) &&
        mocks.mock(steam?0x43d8d00:0x43d5420,compare));
    auto base=file.base+(steam?0x39b0:0);
    using Read=o::Id(*)(Small*,o::Id);
    auto source=reinterpret_cast<Read>(base+0x2139780);
    for (unsigned kind=0;kind<3;++kind) {
        auto check=[&](const char* key,unsigned wanted) {
            Small raw{};
            input(key,nullptr,&raw);
            o::Id v=4;
            if (!kind) v=source(&raw,v);
            else reinterpret_cast<void(*)(o::Id*,const char*)>(base+(kind==1?0x2351f40:0x2348430))(&v,key);
            return v==wanted;
        };
        CHECK(check(kind?"Optional":"RandomQuest",kind?9:1));
        CHECK(check("[NONE]",65535) && check("Mod0",4));
        for (unsigned j=1;j<=117;++j) {
            char key[16];
            sprintf_s(key,"Mod%u",j);
            unsigned last=kind==0?111:kind==1?116:115;
            CHECK(check(key,active && j<=last?j+(kind?10:15):4));
        }
    }
    return mocks.restore();
}
// Sparse XML adapter fixture. Only the group/choice loops in choices() run
// from the image. Here we exercise the host side of the virtual lifecycle.
namespace fixture {
using Scene=o::Property<o::Tracker>;
inline const B* inherited{};
inline const char* container{};
inline unsigned depth{},pops{};
inline B enter(B*,const char* key,int) {
    if (!depth) container=key;
    else if (depth!=1 || strcmp(key,"Mod1")) return 0;
    ++depth;
    return 1;
}
inline B leave(B*,const char*) {
    --depth;
    ++pops;
    return 1;
}
inline B xml(B* obj,B*) {
    Scene::onReset(obj);
    obj[0x10]=126; // Vanilla source mapped to the last additional group.
    return 1;
}
inline void assign(void* dest,B*) {
    if (depth==2 && !strcmp(container,"QuestCategoryAssignment"))
        *static_cast<o::Id*>(dest)=11;
}
inline void field(B*,const char* key,o::Text* dest) {
    if (depth==2) *dest=!strcmp(key,"Name")?123:!strcmp(key,"Icon")?456:789;
}
bool lifecycle() {
    std::array<B,2048> parent{},child{},copy{};
    std::array<B,256> reader{};
    auto p=child.data();
    auto r=reader.data();
    o::enter=enter;
    o::leave=leave;
    o::assignTracker=assign;
    o::scalar=field;
    Scene::construct=[](B* obj,B*){ return obj; };
    Scene::reset=[](B*){};
    Scene::baseline=[](B*){ return inherited; };
    Scene::xml=xml;
    Scene::clone=[](B* obj,B* dst){ memcpy(dst,obj,o::Tracker::prefix); return dst; };
    CHECK(Scene::onConstruct(p,nullptr)==p);
    o::Tracker t{};
    t.group[16]=5;
    t.group.back()=126;
    t.headings.back()={14,28};
    Scene::publish(parent.data(),t);
    inherited=parent.data();
    CHECK(Scene::onXml(p,r)==1 && !pops && Scene::read(p).group[16]==5);
    r[anno1800::game::ToolOneXmlStream::reading.offset]=1;
    CHECK(Scene::onXml(p,r)==1 && !depth && pops==6);
    t=Scene::read(p);
    CHECK(t.group[0]==126 && t.group[16]==11 && t.group.back()==126);
    CHECK(t.names[16]==123 && t.headings[11].icon==456 && t.headings[11].text==789);
    CHECK(t.headings.back().text==28 && Scene::read(inherited).group[16]==5);
    CHECK(Scene::onClone(p,copy.data())==copy.data());
    Scene::onReset(p);
    CHECK(Scene::read(p).group[16]==5 && Scene::read(copy.data()).group[16]==11);
    inherited=nullptr;
    return true;
}
}
namespace preferences {
namespace s=c::settings;
static B scene{},items[127]{},mask[15]{};
static unsigned writes{},changes{},restores{},clicks{};
static bool available{},deny{};
static unsigned loads{},refreshes{};
static B* refreshed{};
static o::Id category{};
static bool run() {
    s::row=[](B*,o::Id n)->B* { return n<127?items+n:nullptr; };
    s::isOpen=[](B* p){return *p;};
    s::click=[](B*,B*){++clicks;};
    s::restore=[](B*){++restores;};
    s::setOpen=[](B* p,B value){
        ++changes;
        *p=value;
        s::onClick(&scene,p);
    };
    s::refresh=[](B* p,o::Id id){++refreshes; refreshed=p; category=id;};
    s::load=[](B* out){++loads; memcpy(out,mask,sizeof mask); return available;};
    s::save=[](unsigned slot,bool closed){
        ++writes;
        if (deny || slot>=116) return false;
        mask[slot/8]=B((mask[slot/8]&~(1u<<(slot%8)))|(unsigned(closed)<<(slot%8)));
        return true;
    };
    s::onRestore(&scene);
    CHECK(restores==1 && loads==1 && !changes && !writes);
    // Restore can precede publication. A failed retry must leave the next
    // scene eligible, while unrelated notifications still reach the game.
    static B next{};
    s::onRefresh(&scene,11);
    CHECK(refreshes==1 && loads==2 && !changes && !writes);
    available=true;
    s::onRefresh(&next,10);
    s::onRefresh(&next,126);
    CHECK(refreshes==3 && refreshed==&next && category==126 && loads==2 && !changes);
    s::onRefresh(&next,11);
    CHECK(refreshes==4 && refreshed==&next && category==11 && loads==3 &&
          restores==1 && !writes && changes==116 && clicks==116);
    items[11]=0;
    for (unsigned i=11;i<127;++i) s::onRefresh(&next,static_cast<o::Id>(i));
    CHECK(refreshes==120 && loads==3 && changes==116 && !items[11] && !writes);
    items[11]=1;
    s::onRestore(&scene);
    CHECK(restores==2 && loads==4 && changes==116 && !writes);
    for (unsigned i=0;i<11;++i) s::onClick(&scene,items+i);
    CHECK(!writes && !items[9]);
    for (unsigned i=11;i<127;++i) {
        items[i]=0;
        s::onClick(&scene,items+i);
        CHECK(writes==i-10 && mask[(i-11)/8]&(1u<<((i-11)%8)));
        items[i]=1;
        s::onRestore(&scene);
        CHECK(!items[i] && writes==i-10 && !s::updating);
    }
    CHECK(mask[14]==15 && !items[9] && changes==232);
    items[11]=1;
    s::onClick(&scene,items+11);
    CHECK(mask[0]==254 && mask[14]==15 && writes==117);
    deny=true;
    items[126]=1;
    s::onClick(&scene,items+126);
    CHECK(writes==118 && mask[14]==15 && items[126] && !s::updating);
    s::onRestore(&scene);
    CHECK(!items[126] && writes==118 && changes==233);
    s::save=nullptr;
    s::load=nullptr;
    const auto before=clicks;
    items[126]=1;
    s::onClick(&scene,items+126);
    s::onRestore(&scene);
    s::onRefresh(&scene,11);
    CHECK(items[126] && writes==118 && mask[14]==15 && clicks==before+1 &&
          restores==120 && refreshes==121 && changes==233 && !s::updating);
    return true;
}
}

namespace phoenix {
namespace v=c::visibility;
static unsigned original{},calls{};
static B* receiver{};
static bool run(B* base,bool steam) {
    // Independent Phoenix layout fixture. No live widget or virtual call.
    B list[0x28]{},table[0x100]{},model[0x2a0]{},source[8]{};
    auto put=[](B* dest,B* value){memcpy(dest,&value,sizeof value);};
    put(list,table);
    put(list+0x20,model);
    put(model+0x298,source);
    B* type=base+(steam?0x5358240:0x5354790);
    put(source,type);
    B* entries[]{base+(steam?0x418be50:0x4188570),nullptr,
                 base+(steam?0x418b500:0x4187c20),base+(steam?0x28e8790:0x28e4eb0)};
    memcpy(table+0xe0,entries,sizeof entries);
    auto previous=v::visible;
    v::visible=[](B* self){++calls; receiver=self; return original;};
    auto check=[&](unsigned want) {
        auto before=calls;
        return v::onVisible(list)==want && calls==before+1 && receiver==list;
    };
    for (unsigned value:{0u,98u,100u,126u}) {
        original=value;
        CHECK(check(value));
    }
    original=99;
    CHECK(check(126));
    for (unsigned i:{0u,2u,3u}) {
        put(table+0xe0+i*8,entries[i]+1);
        CHECK(check(99));
        put(table+0xe0+i*8,entries[i]);
    }
    put(source,type+8);
    CHECK(check(99));
    put(source,type);
    put(model+0x298,nullptr);
    CHECK(check(99));
    put(model+0x298,source);
    put(list+0x20,nullptr);
    CHECK(check(99));
    put(list+0x20,model);
    put(list,nullptr);
    CHECK(check(99));
    put(list,table);
    CHECK(check(126));
    v::visible=previous;
    return true;
}
}

// Exercise simultaneous source assignments across the former 99-row limit.
// Keep all stock sources and use opposite ends of the two destination tables.
bool crowded() {
    std::array<B,2048> tracker{},book{};
    for (unsigned count:{20u,50u,99u,100u,111u,20u}) {
        o::Tracker t{};
        o::Book b{};
        for (unsigned i=0;i<count;++i) {
            t.group[16+i]=static_cast<o::Id>(126-i);
            b.group[16+i]=static_cast<o::Id>(11+i);
            t.headings[126-i]={2000+i,3000+i};
            b.texts[11+i]=4000+i;
        }
        o::Property<o::Tracker>::publish(tracker.data(),t);
        o::Property<o::Book>::publish(book.data(),b);
        auto read=[]<class T>(const B* p,T& value){std::memcpy(&value,p,sizeof value);};
        auto groups=o::trackerView(tracker.data(),o::ui+0x2605490)+0x10;
        auto labels=o::trackerView(tracker.data(),o::ui+0x260613c)+0x30;
        auto books=o::bookView(book.data(),o::ui+0x25f0351)+0x40;
        auto texts=o::bookView(book.data(),o::ui+0x25f15cb)+0x10;
        for (unsigned i=0;i<111;++i) {
            o::Id group{},section{};
            read(groups+2*(16+i),group);
            read(books+2*(16+i),section);
            if (i>=count) { CHECK(!group && !section); continue; }
            CHECK(group==126-i && section==11+i);
            o::Heading heading{};
            o::Text text{};
            read(labels+8*group,heading);
            read(texts+4*section,text);
            CHECK(heading.icon==2000+i && heading.text==3000+i && text==4000+i);
        }
    }
    return true;
}

bool rows() {
    std::array<B,2048> data{};
    auto p=data.data();
    o::Tracker t{};
    t.group.back()=126;
    t.headings.back()={88,99};
    p[0x10]=9;
    p[0x12]=255;
    o::Property<o::Tracker>::publish(p,t);
    CHECK(t.group[0]==9 && t.group[1]==9 && t.group.back()==126);
    CHECK(o::trackerView(p,o::ui+0x2605490)+0x10+252==p+0xf8+252);
    CHECK(o::trackerView(p,o::ui+0x260613c)[0x34+8*126]==99);
    CHECK(o::trackerView(nullptr,o::ui+0x260613c)==nullptr && o::trackerView(p,o::ui)==p);
    data.fill(0);
    o::Book b{};
    b.group.back()=125;
    b.group[16]=126;
    b.texts.back()=42;
    p[0x3c]=1;
    o::Property<o::Book>::publish(p,b);
    CHECK(o::bookView(p,o::ui+0x25f0351)[0x40+252]==125 && b.group[16]==9);
    CHECK(o::bookView(p,o::ui+0x25f15cb)[0x10+4*125]==42);
    CHECK(o::bookView(p,o::ui)==p && p[0x3c]==1);
    return true;
}
bool test(const wchar_t* path,bool steam) {
    nmb_test::OfflineImage file;
    CHECK(file.Load(path,nmb::Profiles[steam].hash,true));
    auto b=file.base;
    CHECK(choices(file,steam,false));
    CHECK(!c::prepare(nullptr,!steam,b) && c::prepare(nullptr,steam,b));
    nmb::HookRegistry empty,claimed,actual;
    CHECK(c::claim(b,steam,empty,&claimed));
    CHECK(!c::claim(b,steam,empty,&claimed) && !c::claim(b,steam,empty,nullptr));
    nmb::HookRegistry xml,parallel;
    xml.reserve(b+0x8c250,0,0x11b);
    CHECK(!c::claim(b,steam,xml,&parallel));
    parallel={};
    CHECK(!c::claim(b,steam,xml,&parallel,true));
    parallel=xml; // cache_group::reserve mirrors the exact dependency.
    CHECK(c::claim(b,steam,xml,&parallel,true));
    parallel=xml;
    xml.reserve(b+0x8c251,0,1);
    CHECK(!c::claim(b,steam,xml,&parallel,true));
    nmb::HookRegistry battle;
    battle.reserve(b+0x8c250,0,0x11b);
    battle.reserve(b+0x8c3e0,0,0x40);
    auto unexpected=battle;
    CHECK(!c::claim(b,steam,empty,&unexpected,false,false));
    CHECK(c::claim(b,steam,empty,&battle,false,true));
    for (const auto& s:c::sites(steam)) {
        auto p=b+s.operand;
        CHECK(flip(p) && !c::prepare(nullptr,steam,b) && flip(p));
        nmb::HookRegistry conflict;
        conflict.reserve(p,0,1);
        CHECK(!c::claim(b,steam,empty,&conflict));
    }
    for (auto off:{0x6426568u,0x642657cu,0x6426584u,0x642658cu,0x64265b0u}) {
        auto p=b+off+(steam?0x5230:0);
        CHECK(flip(p) && !c::prepare(nullptr,steam,b) && flip(p));
    }
    CHECK(c::prepare(nullptr,steam,b));
    std::array<nmb::HookPatch,18> patches{};
    CHECK(c::hooks(nullptr).size()==patches.size());
    size_t i=0;
    for (auto& h:c::hooks(nullptr)) {
        CHECK(actual.require(h));
        auto& p=patches.at(i++);
        p.spec=h;
        CHECK(MH_CreateHook(h.target,h.detour,h.original)==MH_OK);
        CHECK(NmbMinHookGetPatch(h.target,&p.address,p.expected.data(),p.expected.size(),&p.size));
        CHECK(MH_QueueEnableHook(h.target)==MH_OK);
    }
    CHECK(c::claim(b,steam,actual,nullptr));
    auto finalRegional=actual;
    finalRegional.reserve(b+0x8c250,0,0x11b);
    CHECK(c::claim(b,steam,finalRegional,nullptr,true));
    CHECK(!c::guarded(b,steam,patches,true));
    CHECK(MH_ApplyQueued()==MH_OK && c::guarded(b,steam,patches,true));
    CHECK(!c::guarded(b,steam) && !c::guarded(b,steam,std::span(patches).first(4),true));
    for (auto& p:patches) {
        auto code=static_cast<B*>(*p.spec.original);
        CHECK(flip(code) && !c::guarded(b,steam,patches,true) && flip(code));
    }
    c::Plan plan(b,steam,patches);
    CHECK(plan.build() && plan.ready());
    failFlush=true;
    CHECK(NmbStartupEdit(plan.apply,&plan)!=MH_OK && !failFlush);
    CHECK(plan.restored_ && !plan.written_ && !c::owner::enabled && plan.ready());
    CHECK(NmbStartupEdit(plan.apply,&plan)==MH_OK && plan.matches() && c::owner::enabled);
    CHECK(!plan.ready() && !c::prepare(nullptr,steam,b));
    for (auto& s:c::sites(steam)) {
        if (s.kind==c::Kind::Code) continue;
        int32_t disp{};
        memcpy(&disp,b+s.operand,4);
        const auto text=reinterpret_cast<const char* const*>(b+s.operand+4+disp);
        const auto src=s.kind==c::Kind::Source;
        const auto track=s.kind==c::Kind::Tracker;
        const auto first=src?16u:11u;
        MEMORY_BASIC_INFORMATION m{};
        CHECK(VirtualQuery(text,&m,sizeof m) && m.Protect==PAGE_READONLY);
        for (auto j=0u;j<first;++j)
            CHECK(!strcmp(text[j],src?c::sources[j]:track?c::trackers[j]:c::books[j]));
        for (auto j=first;j<(src || track?127u:126u);++j) {
            char name[16];
            sprintf_s(name,"Mod%u",j-first+1);
            CHECK(!strcmp(text[j],name));
        }
    }
    CHECK(choices(file,steam,true) && rows() && crowded() && fixture::lifecycle() && preferences::run() && phoenix::run(b,steam));
    CHECK(plan.matches() && MH_DisableHook(MH_ALL_HOOKS)==MH_OK);
    for (auto& h:c::hooks(nullptr)) CHECK(MH_RemoveHook(h.target)==MH_OK);
    return true;
}
}

int wmain(int argc,wchar_t** argv) {
    SetErrorMode(SEM_NOGPFAULTERRORBOX|SEM_FAILCRITICALERRORS);
    if (argc!=3 || MH_Initialize()!=MH_OK) return 1;
    bool steam=!wcscmp(argv[2],L"steam");
    bool ok=(steam || !wcscmp(argv[2],L"ubisoft")) && test(argv[1],steam);
    return MH_Uninitialize()==MH_OK && ok?0:2;
}
