/* Selection, consent, copies and list of modules inside mods. With an
   executable also the audited sites. No game code runs and no window opens. */
#include "offline_image.h"
#include "../profiles.h"
#include "../mod_modules.h"
#include <cstdio>
#include <thread>

#define VERIFY(x) do { if (!(x)) { std::printf("failure line %d\n",__LINE__); return __LINE__; } } while(false)
namespace mm=nmb::mods;
namespace fs=std::filesystem;
namespace {
std::string logText;
std::wstring asked;
int questions{};
bool answer{};
void record(std::string_view text) { logText+=text; }
bool ask(const std::wstring& text) { ++questions; asked=text; return answer; }
std::string hash(const fs::path& file) {
    try { return nmb_test::Sha256(nmb_test::ReadAll(file.c_str())); } catch (...) { return {}; }
}
std::vector<std::string> active; // last event: ID, then folder
int events{};
uint32_t announced(const char* id,const void* data,uint32_t size) noexcept {
    const auto& mods=*static_cast<const NmbActiveMods*>(data);
    active.assign({id});
    ++events;
    char name[256];
    wchar_t path[1024];
    for (uint32_t i=0;i<mods.mods && size==sizeof mods;++i) if (mods.mod(i,name,256,path,1024)) {
        active.push_back(name);
        active.push_back(mm::utf8(path));
    }
    if (mods.mod(mods.mods,name,256,path,1024) || (mods.mods && (mods.mod(0,name,3,path,1024) || mods.mod(0,name,256,path,3)))) active.clear();
    return 0;
}
void put(const fs::path& file,const std::string& text) {
    fs::create_directories(file.parent_path());
    std::ofstream(file,std::ios::binary)<<text;
}
std::string get(const fs::path& file) {
    std::ifstream in(file,std::ios::binary);
    return {std::istreambuf_iterator<char>(in),{}};
}
struct Object {
    unsigned char bytes[0x1f0]{};
    std::string id,name;
    std::wstring path,sub;
    Object(std::string i,std::string n,std::wstring p) : id(std::move(i)),name(std::move(n)),path(std::move(p)) {
        memcpy(bytes+0x28,&name,32);
        memcpy(bytes+0x48,&path,32);
        memcpy(bytes+0xd8,&id,32);
        memcpy(bytes+0x1d0,&sub,32);
    }
};
std::vector<std::string> names() {
    std::vector<std::string> out;
    for (const auto& mod:mm::pending) out.push_back(mod.name);
    return out;
}
using Stage=nmb::enum_sources::Stage;
void selection(std::initializer_list<const Object*> mods) {
    mm::observe(Stage::begin,nullptr);
    for (const auto* mod:mods) mm::observe(Stage::accepted,mod->bytes);
    mm::observe(Stage::finish,nullptr);
}
int files(const fs::path& root) {
    const auto host=root/L"host";
    fs::create_directories(host);
    const auto start=[&]{ logText.clear(); questions=0; return mm::prepareStart(host,hash,record,ask); };
    const auto mod=[&](const wchar_t* folder,const char* id) {
        const auto at=root/L"mods"/folder;
        put(at/L"modinfo.json",std::string("{ \"ModID\": \"")+id+"\" }");
        put(at/L"NativeModBase/modules/one.dll","code 1");
        put(at/L"NativeModBase/modules/rules.ini","vanilla");
        put(at/L"NativeModBase/modules/data/helper.txt","x");
        return at;
    };
    const auto alpha=mod(L"[X] \u00c4lpha","Alpha_X"), beta=mod(L"Beta","Beta.X");
    const auto plain=root/L"mods/Plain";
    put(plain/L"modinfo.json","{ \"ModID\": \"Plain\" }");
    const Object a("Alpha_X","\xc3\x84lpha, a mod with a long name",alpha.native()), b("Beta.X","Beta",beta.native()),
        p("Plain","Plain",plain.native());

    // First run: nothing recorded, both new mods need a restart.
    VERIFY(start().empty() && !questions && !fs::exists(host/L"starting"));
    mm::dispatch=announced;
    selection({&b,&p,&a}); // all active mods in loader order, with or without modules
    VERIFY(active==std::vector<std::string>({NMB_CAP_ACTIVE_MODS,"Beta.X",mm::utf8(beta.native()),"Plain",mm::utf8(plain.native()),
        "Alpha_X",mm::utf8(alpha.native())}) && !mm::offered && events==1);
    VERIFY(names()==std::vector<std::string>({a.name,"Beta"}) && mm::pendingSince.load());
    const auto list=get(host/L"mods.txt");
    VERIFY(list.starts_with("NativeModBase mods 1\r\nAlpha_X\t") && list.ends_with("\tBeta\r\nend\r\n") && !list.contains("Plain"));

    // Declined: nothing is copied, asked once only, no repeated notice.
    answer=false;
    VERIFY(start().empty() && questions==1 && asked.contains(L"\u00c4lpha") && asked.contains(L"Beta.X"));
    VERIFY(start().empty() && !questions);
    selection({&a,&b});
    VERIFY(mm::pending.empty() && !mm::pendingSince.load());

    // Accepted, with the player's settings on top but no code from there.
    fs::remove(host/L"approved.txt");
    answer=true;
    put(host/L"config/Alpha_X/rules.ini","player");
    put(host/L"config/Alpha_X/evil.dll","no");
    put(host/L"config/Alpha_X/evil.ASI","no");
    auto staged=start();
    VERIFY(questions==1 && staged.size()==2 && staged[0].mod.id=="Alpha_X" && staged[1].mod.id=="Beta.X");
    VERIFY(get(staged[0].directory/L"rules.ini")=="player" && get(staged[1].directory/L"rules.ini")=="vanilla");
    VERIFY(get(staged[0].directory/L"one.dll")=="code 1" && fs::exists(staged[0].directory/L"data/helper.txt") &&
        !fs::exists(staged[0].directory/L"evil.dll") && !fs::exists(staged[0].directory/L"evil.ASI") && fs::exists(host/L"starting"));
    for (auto& [id,entry]:mm::known) entry.loaded=true;
    selection({&a,&b});
    VERIFY(mm::pending.empty() && !fs::exists(host/L"starting"));

    // Deactivated in the game: announced now, not loaded next time.
    selection({&a});
    VERIFY(names()==std::vector<std::string>{"Beta"} && mm::pendingSince.load());
    mm::shown=mm::pending;
    selection({&a});
    VERIFY(!mm::pendingSince.load()); // same news only once
    selection({&a,&b});
    VERIFY(mm::pending.empty());
    selection({&a});
    staged=start();
    VERIFY(staged.size()==1 && staged[0].mod.id=="Alpha_X" && !questions);

    // An update changes the hash: restart while running, new question later.
    selection({&a});
    put(alpha/L"NativeModBase/modules/one.dll","code 2");
    selection({&a});
    VERIFY(names()==std::vector<std::string>{a.name});
    staged=start();
    VERIFY(questions==1 && staged.size()==1 && get(staged[0].directory/L"one.dll")=="code 2");

    // The game may replace its process once while starting. After that a
    // start that never finished a selection asks. Yes skips, also in the
    // replacement process, until a selection completes.
    VERIFY(start().size()==1 && !questions && start().size()==1 && !questions);
    VERIFY(start().empty() && questions==1);
    VERIFY(start().empty() && !questions);
    selection({&a});
    VERIFY(mm::pending.empty() && start().size()==1 && !questions && start().size()==1 && start().size()==1);
    answer=false; // load them anyway
    VERIFY(start().size()==1 && questions==1 && start().size()==1 && !questions);
    answer=true;
    selection({&a});

    // Incomplete passes keep the old list.
    const auto before=get(host/L"mods.txt");
    events=0;
    mm::observe(Stage::begin,nullptr);
    std::thread([&]{ mm::observe(Stage::accepted,b.bytes); }).join();
    mm::observe(Stage::finish,nullptr);
    VERIFY(get(host/L"mods.txt")==before);
    unsigned char broken[0x1f0]{};
    mm::observe(Stage::begin,nullptr);
    mm::observe(Stage::accepted,broken);
    mm::observe(Stage::finish,nullptr);
    VERIFY(get(host/L"mods.txt")==before);
    mm::observe(Stage::finish,nullptr);
    VERIFY(get(host/L"mods.txt")==before && !events);
    selection({});
    VERIFY(events==1 && active.size()==1);
    selection({&a});

    // Folder reused by another mod, removed folder, damaged list.
    put(alpha/L"modinfo.json","{ \"ModID\": \"Other\" }");
    VERIFY(start().empty() && logText.contains("belongs to another mod"));
    fs::remove_all(alpha);
    VERIFY(start().empty() && logText.contains("missing"));
    for (const char* text:{"","NativeModBase mods 1\r\nBeta.X\tC:\\x","NativeModBase mods 1\r\n..\tC:\\x\tn\r\nend\r\n",
            "NativeModBase mods 1\r\nBeta.X\trelative\tn\r\nend\r\n"}) {
        put(host/L"mods.txt",text);
        VERIFY(start().empty() && logText.contains("list unreadable"));
    }
    // Modules may use the ASI extension.
    fs::rename(beta/L"NativeModBase/modules/one.dll",beta/L"NativeModBase/modules/one.asi");
    selection({&b});
    staged=start();
    VERIFY(staged.size()==1 && get(staged[0].directory/L"one.asi")=="code 1");
    // Names in the active language.
    const auto info=beta/L"modinfo.json";
    const mm::Entry named{"Beta.X","fallback",beta.native(),{}};
    VERIFY(mm::localName(named,"German")=="fallback");
    put(info,"{ // note\r\n\"ModID\": \"Beta.X\", \"ModName\": {\r\n \"English\": \"The \\\"B\\\"\", \"German\" : \"Das B\", \"French\": \"\\u00e9\" },\"Description\":{\"Polish\":\"no\"} }");
    VERIFY(mm::localName(named,"German")=="Das B" && mm::localName(named,"Polish")=="The \"B\"" && mm::localName(named,"French")=="The \"B\"");
    // Text 145006 of every game language, copied from the texts_*.xml files.
    constexpr std::pair<const wchar_t*,const char*> close[]{{L"Close","English"},{L"Schlie\u00dfen","German"},
        {L"Fermer","French"},{L"Chiudi","Italian"},{L"Cerrar","Spanish"},{L"Zamknij","Polish"},
        {L"\u0417\u0430\u043a\u0440\u044b\u0442\u044c","Russian"},{L"\u7d42\u4e86","Japanese"},{L"\ub2eb\uae30","Korean"},
        {L"\u5173\u95ed","Chinese"},{L"\u95dc\u9589","Taiwanese"},{L"?","English"}};
    for (const auto& [word,language]:close) VERIFY(!strcmp(mm::language(word),language));
    put(info,"{\"ModName\":{\"Russian\":\"\xd0\x9c\xd0\xbe\xd0\xb4\",\"Chinese\":\"\xe6\xa8\xa1\"},\"ModID\":\"Beta.X\"}");
    VERIFY(mm::localName(named,"Russian")=="\xd0\x9c\xd0\xbe\xd0\xb4" && mm::localName(named,"Chinese")=="\xe6\xa8\xa1" && mm::localName(named,"Korean")=="fallback");
    // Test switch: no dialog at all.
    selection({&b});
    fs::remove(host/L"approved.txt");
    put(host/L"NativeModBase.ini","[Mods]\r\nApproveAll=1\r\n");
    put(host/L"starting","5");
    VERIFY(start().size()==1 && !questions && !fs::exists(host/L"approved.txt"));
    // Mod loader switched off.
    mm::known["Beta.X"].loaded=true;
    mm::select({});
    VERIFY(mm::pending.size()==1 && start().empty() && get(host/L"mods.txt")=="NativeModBase mods 1\r\nend\r\n");

    VERIFY(!mm::plainId("") && !mm::plainId("..") && !mm::plainId("a/b") && !mm::plainId("a\tb") && !mm::plainId("x.") && mm::plainId("A_b-c.d"));
    VERIFY(mm::notice(L"Text",{"A [b] <c> & d","E"})==L"Text<br/><br/>Mods: \"A (b) &lt;c&gt; &amp; d\", \"E\"");
    VERIFY(mm::notice(L"T",std::vector<std::string>(50,std::string(255,'<'))).size()<mm::Room);
    return 0;
}
int sites(const wchar_t* file,bool steam) {
    const auto& profile=nmb::Profiles[steam ? 1 : 0];
    nmb_test::OfflineImage exe;
    VERIFY(exe.Load(file,profile.hash));
    for (const char* id:{mm::ListCap,mm::NoticeCap,NMB_CAP_ACTIVE_MODS})
        VERIFY(!mm::prepare(id,!steam,exe.base) && mm::prepare(id,steam,exe.base) && !mm::hooks(id).empty());
    // Both consumers must describe the shared loader hooks identically.
    nmb::HookRegistry registry;
    for (const char* id:{mm::ListCap,mm::NoticeCap,NMB_CAP_ACTIVE_MODS}) for (const auto& hook:mm::hooks(id)) VERIFY(registry.require(hook));
    VERIFY(nmb::enum_sources::prepare(nullptr,steam,exe.base));
    for (const auto& hook:nmb::enum_sources::hooks(nullptr)) VERIFY(registry.require(hook));
    VERIFY(registry.hooks().size()==3);
    return 0;
}
} // namespace
int wmain(int argc,wchar_t** argv) {
    if (argc==3) return sites(argv[1],!wcscmp(argv[2],L"steam"));
    const auto root=fs::temp_directory_path()/(L"nmb-mod-modules-"+std::to_wstring(GetCurrentProcessId()));
    fs::create_directories(root);
    const int result=files(root);
    std::error_code error;
    fs::remove_all(root,error);
    if (result) std::printf("%s\n",logText.c_str());
    return result;
}
