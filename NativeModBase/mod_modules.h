#pragma once
#include "enum_sources.h"
#include "active_mods_api.h"
#include <Windows.h>
#include <bcrypt.h>
#include <algorithm>
#include <atomic>
#include <filesystem>
#include <format>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

// Native modules shipped inside ordinary mods. The loader names the active
// mods only after ToolOne has loaded once and all hooks are published, which
// is too late to register a module. So this run records the selection and the
// next start loads from it. See docs/mod-modules.md.
namespace nmb::mods {
namespace fs=std::filesystem;
using enum_sources::Byte;
using enum_sources::Mod;
using enum_sources::read;
using enum_sources::direct;
using enum_sources::copyString;

// Host-internal providers. No event is ever dispatched for them.
inline constexpr const char* ListCap="host.mod_modules.v1";
inline constexpr const char* NoticeCap="host.restart_notice.v1";
inline constexpr const wchar_t* Folder=L"NativeModBase\\modules";
inline constexpr std::string_view ListHead="NativeModBase mods 1", ListEnd="end";

using Hash=std::string(*)(const fs::path&);
using Log=void(*)(std::string_view);
// Returns true for yes. Tests replace it, the host shows a dialog.
using Ask=bool(*)(const std::wstring&);

struct Entry {
    std::string id,name;
    std::wstring root;
    std::string hash;
    bool operator==(const Entry&) const=default;
};
struct Staged { Entry mod; fs::path directory; };
// The selected mods for modules that read data files from them.
inline uint32_t (*dispatch)(const char*,const void*,uint32_t) noexcept {};
inline thread_local const enum_sources::Sources* offered{};
inline int __cdecl offeredMod(uint32_t index,char* id,uint32_t idBytes,wchar_t* root,uint32_t rootChars) noexcept {
    if (!offered || index>=offered->size() || !id || !root) return 0;
    const auto& mod=(*offered)[index];
    if (mod.id.size()>=idBytes || mod.root.size()>=rootChars) return 0;
    memcpy(id,mod.id.c_str(),mod.id.size()+1);
    memcpy(root,mod.root.c_str(),(mod.root.size()+1)*sizeof(wchar_t));
    return 1;
}
inline void announce(const enum_sources::Sources& mods) {
    if (!dispatch) return;
    offered=&mods;
    const NmbActiveMods payload{sizeof payload,uint32_t(mods.size()),offeredMod};
    dispatch(NMB_CAP_ACTIVE_MODS,&payload,sizeof payload);
    offered=nullptr;
}
// Every mod already handled by this start, with the version that was handled.
struct Known { Entry mod; bool loaded{}; };

inline fs::path base;
inline Hash hashFile{};
inline Log report{};
inline std::map<std::string,Known> known;

inline std::string utf8(std::wstring_view text) {
    if (text.empty()) return {};
    const int size=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text.data(),int(text.size()),nullptr,0,nullptr,nullptr);
    std::string out(size>0 ? size_t(size) : 0,'\0');
    if (size>0) WideCharToMultiByte(CP_UTF8,0,text.data(),int(text.size()),out.data(),size,nullptr,nullptr);
    return out;
}
inline std::wstring wide(std::string_view text) {
    if (text.empty()) return {};
    const int size=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),int(text.size()),nullptr,0);
    std::wstring out(size>0 ? size_t(size) : 0,L'\0');
    if (size>0) MultiByteToWideChar(CP_UTF8,0,text.data(),int(text.size()),out.data(),size);
    return out;
}
inline void line(const std::string& text) { if (report) report("mod modules: "+text+"\r\n"); }

// The ModID names a settings folder, so it must be one plain path component.
inline bool plainId(std::string_view id) {
    if (id.empty() || id.size()>128 || id.back()=='.' || id.back()==' ' || wide(id).empty()) return false;
    return std::ranges::none_of(id,[](unsigned char c) { return c<32 || c==127 || strchr("<>:\"/\\|?*",c); });
}
inline bool hasExtension(const fs::path& file,const wchar_t* wanted) {
    return _wcsicmp(file.extension().c_str(),wanted)==0;
}
// An ASI file is a DLL. mod.io refuses archives that contain the DLL extension.
inline bool moduleFile(const fs::path& file) { return hasExtension(file,L".dll") || hasExtension(file,L".asi"); }
inline bool hasModules(const fs::path& directory) {
    std::error_code error;
    for (fs::directory_iterator it(directory,error),end; !error && it!=end; it.increment(error)) {
        std::error_code ignored;
        if (moduleFile(it->path()) && it->is_regular_file(ignored)) return true;
    }
    return false;
}
// One value for names and contents of all files. Empty if anything is
// unreadable, or a link, whose target could change after the check.
inline std::string hashFolder(const fs::path& directory) {
    std::vector<std::string> rows;
    std::error_code error;
    for (fs::recursive_directory_iterator it(directory,error),end; !error && it!=end; it.increment(error)) {
        const auto type=it->symlink_status(error).type();
        if (error || rows.size()>4096) return {};
        if (type==fs::file_type::directory) continue;
        const auto name=utf8(fs::path(it->path()).lexically_relative(directory).generic_wstring());
        const auto content=type==fs::file_type::regular ? hashFile(it->path()) : std::string();
        if (name.empty() || content.empty()) return {};
        rows.push_back(name+'\n'+content+'\n');
    }
    if (error || rows.empty()) return {};
    std::ranges::sort(rows);
    std::string all;
    for (const auto& row:rows) all+=row;
    Byte digest[32]{};
    if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,reinterpret_cast<Byte*>(all.data()),ULONG(all.size()),digest,sizeof digest)<0) return {};
    std::string out;
    for (const auto byte:digest) out+=std::format("{:02x}",byte);
    return out;
}

// Replace the file in one step. A crash leaves the old or the new content.
inline bool writeFile(const fs::path& file,const std::string& text) {
    auto temporary=file;
    temporary+=L".tmp";
    {
        std::ofstream out(temporary,std::ios::binary|std::ios::trunc);
        out.write(text.data(),std::streamsize(text.size()));
        out.flush();
        if (!out) return false;
    }
    return MoveFileExW(temporary.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
}
inline std::vector<std::string> readLines(const fs::path& file) {
    std::ifstream in(file,std::ios::binary);
    std::vector<std::string> out;
    for (std::string text; std::getline(in,text);) {
        if (!text.empty() && text.back()=='\r') text.pop_back();
        out.push_back(std::move(text));
    }
    return out;
}
inline std::vector<std::string> split(const std::string& text) {
    std::vector<std::string> out;
    for (size_t at=0;;) {
        const auto tab=text.find('\t',at);
        out.push_back(text.substr(at,tab==text.npos ? tab : tab-at));
        if (tab==text.npos) return out;
        at=tab+1;
    }
}
// ModName in one language from modinfo.json, English or the given name
// otherwise. A full JSON parser would reject the comments some mods use.
inline std::string localName(const Entry& mod,std::string_view language) {
    std::string text;
    for (const auto& row:readLines(fs::path(mod.root)/L"modinfo.json")) text+=row+' ';
    auto at=text.find("\"ModName\"");
    const auto open=at==text.npos ? at : text.find('{',at), close=open==text.npos ? open : text.find('}',open);
    if (close==text.npos) return mod.name;
    for (const auto key:{language,std::string_view("English")}) {
        at=text.find('"'+std::string(key)+'"',open);
        if (at>=close) continue;
        at=text.find('"',text.find(':',at));
        std::string out;
        for (++at; at<text.size() && text[at]!='"'; ++at) {
            if (text[at]=='\\' && ++at<text.size() && !strchr("\"\\/",text[at])) { out.clear(); break; }
            out+=text[at];
        }
        if (!out.empty() && !wide(out).empty()) return out;
    }
    return mod.name;
}
inline std::string listText(const std::vector<Entry>& mods) {
    std::string out(ListHead);
    out+="\r\n";
    for (const auto& mod:mods) out+=mod.id+'\t'+utf8(mod.root)+'\t'+mod.name+"\r\n";
    return out.append(ListEnd)+"\r\n";
}
// A damaged list loads nothing. The next complete pass rewrites it.
inline bool readList(const fs::path& file,std::vector<Entry>& mods) {
    const auto rows=readLines(file);
    if (rows.size()<2 || rows.front()!=ListHead || rows.back()!=ListEnd) return false;
    for (size_t i=1;i+1<rows.size();++i) {
        const auto cells=split(rows[i]);
        Entry mod;
        if (cells.size()==3) mod={cells[0],cells[2],wide(cells[1]),{}};
        if (!plainId(mod.id) || !fs::path(mod.root).is_absolute()) { mods.clear(); return false; }
        mods.push_back(std::move(mod));
    }
    return true;
}
// The player's answers: "yes" or "no", hash, ModID.
inline std::map<std::string,bool> readAnswers(const fs::path& file) {
    std::map<std::string,bool> out;
    for (const auto& row:readLines(file)) {
        const auto cells=split(row);
        if (cells.size()==3 && (cells[0]=="yes" || cells[0]=="no")) out[cells[1]+'\t'+cells[2]]=cells[0]=="yes";
    }
    return out;
}
inline std::string answerKey(const Entry& mod) { return mod.hash+'\t'+mod.id; }

inline bool german() { return PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_GERMAN; }
inline const char* windowsLanguage() { return german() ? "German" : "English"; }
inline bool dialog(const std::wstring& text) {
    return MessageBoxW(nullptr,text.c_str(),L"Anno 1800 - NativeModBase",
        MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2|MB_SETFOREGROUND|MB_TOPMOST)==IDYES;
}
inline std::wstring question(const std::vector<Entry>& mods) {
    std::wstring out=german() ?
        L"Diese Mods enthalten neue oder ge\u00e4nderte native Module (Programmcode):\n" :
        L"These mods contain new or changed native modules (program code):\n";
    size_t shown=0;
    for (const auto& mod:mods) {
        if (++shown>12) { out+=L"\n..."; break; }
        out+=L"\n"+wide(localName(mod,windowsLanguage()))+L" ("+wide(mod.id)+L")\n    "+fs::path(mod.root).make_preferred().native()+L"\n";
    }
    return out+(german() ?
        L"\nNative Module haben dieselben Rechte wie jedes andere Programm auf deinem Rechner. Lade sie nur, wenn du den Autoren vertraust.\n\nModule laden?" :
        L"\nNative modules have the same rights as any other program on your computer. Only load them if you trust the authors.\n\nLoad the modules?");
}
inline std::wstring crashQuestion() {
    return german() ?
        L"Der letzte Start mit nativen Modulen aus Mods wurde nicht abgeschlossen.\n\nDieses Mal ohne diese Module starten?" :
        L"The last start with native modules from mods did not complete.\n\nStart without these modules this time?";
}

// The player's own settings survive mod updates. Code never comes from here.
inline void overlay(const fs::path& from,const fs::path& to) {
    std::error_code error;
    for (fs::recursive_directory_iterator it(from,error),end; !error && it!=end; it.increment(error)) {
        std::error_code ignored;
        if (it->symlink_status(ignored).type()!=fs::file_type::regular) continue;
        if (moduleFile(it->path()) || hasExtension(it->path(),L".exe")) continue;
        const auto target=to/it->path().lexically_relative(from);
        fs::create_directories(target.parent_path(),ignored);
        if (!fs::copy_file(it->path(),target,fs::copy_options::overwrite_existing,ignored))
            line("could not apply settings file "+utf8(it->path().filename().native()));
    }
}

// Runs before any module registers. Returns private copies to load. Windows
// locks a loaded DLL, so loading from the mod folder would block its updates,
// and the copy is exactly what was checked.
inline std::vector<Staged> prepareStart(const fs::path& directory,Hash hash,Log log,Ask ask) {
    base=directory; hashFile=hash; report=log;
    known.clear();
    std::vector<Staged> out;
    std::error_code error;
    const auto staging=base/L"staged", marker=base/L"starting", answersFile=base/L"approved.txt";
    fs::remove_all(staging,error); // copies of earlier starts
    std::vector<Entry> mods;
    if (fs::exists(base/L"mods.txt",error) && !readList(base/L"mods.txt",mods)) line("list unreadable, nothing loaded");
    // Isolated tests must not wait for a dialog.
    const bool approveAll=GetPrivateProfileIntW(L"Mods",L"ApproveAll",0,(base/L"NativeModBase.ini").c_str())==1;
    std::ranges::sort(mods,{},&Entry::id);
    std::erase_if(mods,[](Entry& mod) {
        const auto source=fs::path(mod.root)/Folder;
        if (!hasModules(source)) { line(mod.id+": folder or modules missing, skipped"); return true; }
        // A mod manager may have put another mod into the same folder.
        std::string info;
        for (const auto& row:readLines(fs::path(mod.root)/L"modinfo.json")) info+=row+'\n';
        if (info.find('"'+mod.id+'"')==info.npos) { line(mod.id+": folder belongs to another mod, skipped"); return true; }
        mod.hash=hashFolder(source);
        if (mod.hash.empty()) { line(mod.id+": modules unreadable, skipped"); return true; }
        known[mod.id]={mod,false};
        return false;
    });
    if (mods.empty()) return out;
    // The marker counts starts without a completed selection. The game can
    // replace its own process while starting, so two of them are normal. "skip"
    // carries the player's answer over to that second process.
    const auto rows=readLines(marker);
    const std::string state=rows.empty() ? "" : rows.front();
    bool skip=state=="skip";
    int unfinished=skip ? 0 : atoi(state.c_str());
    if (!skip && unfinished>=3 && !approveAll) {
        skip=ask(crashQuestion());
        unfinished=0;
        if (skip) writeFile(marker,"skip");
    }
    if (skip) {
        line("skipped once, the previous start did not complete");
        return out;
    }
    auto answers=readAnswers(answersFile);
    std::vector<Entry> open;
    if (!approveAll) for (const auto& mod:mods) if (!answers.contains(answerKey(mod))) open.push_back(mod);
    if (!open.empty()) {
        const bool yes=ask(question(open));
        for (const auto& mod:open) answers[answerKey(mod)]=yes;
        std::string text;
        for (const auto& [key,value]:answers) text+=(value ? "yes\t" : "no\t")+key+"\r\n";
        if (!writeFile(answersFile,text)) line("could not save the answer");
    }
    for (const auto& mod:mods) {
        if (!approveAll && !answers[answerKey(mod)]) { line(mod.id+": declined by the player"); continue; }
        const auto target=staging/std::to_wstring(GetCurrentProcessId())/wide(mod.hash.substr(0,16)+std::to_string(out.size()));
        fs::create_directories(target.parent_path(),error);
        fs::copy(fs::path(mod.root)/Folder,target,fs::copy_options::recursive,error);
        if (error || hashFolder(target)!=mod.hash) { line(mod.id+": copy failed or changed meanwhile, skipped"); continue; }
        overlay(base/L"config"/wide(mod.id),target);
        out.push_back({mod,target});
    }
    if (!out.empty() && !writeFile(marker,std::to_string(unfinished+1))) line("could not write the start marker");
    return out;
}

inline std::atomic<bool> passed{false};      // a complete selection exists
inline std::atomic<uint64_t> pendingSince{}; // 0: nothing to announce
inline std::mutex noticeLock;
inline std::vector<Entry> pending,shown;

// Decide what a new selection means for this process.
inline void select(std::vector<Entry> mods) {
    std::ranges::sort(mods,{},&Entry::id);
    std::vector<Entry> old;
    if (!readList(base/L"mods.txt",old) || listText(old)!=listText(mods)) {
        if (!writeFile(base/L"mods.txt",listText(mods))) line("could not write the list");
        else line(std::format("{} active mods with native modules recorded for the next start",mods.size()));
    }
    std::error_code error;
    fs::remove(base/L"starting",error);
    const auto answers=readAnswers(base/L"approved.txt");
    std::vector<Entry> names;
    for (const auto& mod:mods) {
        const auto it=known.find(mod.id);
        if (it!=known.end() && it->second.mod.hash==mod.hash) continue;
        const auto answer=answers.find(answerKey(mod));
        if (answer!=answers.end() && !answer->second) continue; // a restart would change nothing
        names.push_back(mod);
        line(mod.id+": restart required to load its modules");
    }
    for (const auto& [id,entry]:known) {
        if (!entry.loaded || std::ranges::any_of(mods,[&](const auto& mod){return mod.id==id;})) continue;
        names.push_back(entry.mod);
        line(id+": no longer active, its modules stay loaded until the game is restarted");
    }
    std::lock_guard guard(noticeLock);
    pending=std::move(names);
    pendingSince.store(pending.empty() || pending==shown ? 0 : GetTickCount64());
    passed.store(true);
}

struct Pass {
    std::vector<Entry> mods;
    enum_sources::Sources all;
    DWORD thread{};
    bool broken{};
    void begin() { mods.clear(); all.clear(); thread=GetCurrentThreadId(); broken=false; }
    void add(const Byte* object) {
        if (thread!=GetCurrentThreadId()) { broken=true; return; }
        enum_sources::Source source;
        bool archive=false;
        if (!enum_sources::capture(object,source,+[](const char*){},&archive)) {
            broken|=!archive; // native modules inside a ZIP are not supported
            return;
        }
        all.push_back(source);
        const auto modules=fs::path(source.root)/Folder;
        if (!hasModules(modules)) return;
        if (!plainId(source.id)) { line("ModID with unsupported characters, modules ignored"); return; }
        Entry mod{source.id,{},source.root,hashFolder(modules)};
        if (mod.hash.empty()) { line(mod.id+": modules unreadable, ignored"); return; }
        if (!copyString(object+Mod::nameUtf8.offset,mod.name,255) || wide(mod.name).empty()) mod.name=mod.id;
        for (char& c:mod.name) if (static_cast<unsigned char>(c)<32 || c==127) c=' ';
        std::erase_if(mods,[&](const Entry& other){return other.id==mod.id;});
        mods.push_back(std::move(mod));
    }
    void finish() {
        const bool good=thread==GetCurrentThreadId() && !broken;
        thread=0;
        if (good) {
            announce(all);
            select(std::move(mods));
        } else line("mod selection incomplete, keeping the previous list");
    }
};
inline Pass pass;
inline std::mutex passLock;

// Called by the two loader hooks shared with enum_sources.
inline void observe(enum_sources::Stage stage,const Byte* mod) noexcept {
    try {
        std::lock_guard guard(passLock);
        if (stage==enum_sources::Stage::begin) pass.begin();
        else if (!pass.thread) return;
        else if (stage==enum_sources::Stage::accepted) pass.add(mod);
        else pass.finish();
    } catch (...) {
        pass.broken=true;
        try { line("mod selection failed"); } catch (...) {}
    }
}

// --- The game's own "restart required" window -----------------------------
struct Addresses {
    uint32_t handler,call;                   // main loop, once per iteration
    uint32_t reload,mods,popups,labels; // globals
    uint32_t open,label,append;
};
inline constexpr Addresses Ubisoft{0xa5fde0,0xe4d8f,0x62b6f88,0x62d1520,0x62d14c0,0x62d08b8,
    0x355e50,0x4024d00,0x4e610};
inline constexpr Addresses Steam{0xa63730,0xe5d0f,0x62bc268,0x62d6800,0x62d67a0,0x62d5b80,
    0x359140,0x40285e0,0x4e610};
// The RestartRequired window shows RestartText. ModsText says that mod changes
// need a restart. Both exist in all game languages.
inline constexpr uint32_t PopupType=24, RestartText=16777, ModsText=18245, CloseText=145006;
inline constexpr size_t Room=4096;
inline constexpr ptrdiff_t PopupStride=0x88;
inline const Addresses* at{};
inline Byte* image{};
inline void (*handlerOriginal)(void*){};

template<class T> T load(const void* from,size_t offset=0) noexcept {
    T value{};
    return read(static_cast<const Byte*>(from)+offset,&value,sizeof value) ? value : T{};
}
// These globals point 8 bytes into the object.
inline Byte* object(uint32_t global) noexcept {
    auto* value=load<Byte*>(image+global);
    return value ? value-8 : nullptr;
}
// Open or waiting windows, and whether one is ours. -1: not available.
inline ptrdiff_t windows(bool& ours) noexcept {
    using Manager=anno1800::game::PopupManager;
    using Popup=anno1800::game::Popup;
    ours=false;
    const auto* manager=object(at->popups);
    const auto* list=manager ? load<Byte*>(manager,Manager::queue.offset) : nullptr;
    if (!list) return -1;
    const auto* first=load<Byte*>(list), *last=load<Byte*>(list,8);
    const auto bytes=last-first;
    if (bytes<0 || bytes%PopupStride || bytes>64*PopupStride) return -1;
    for (auto* row=first; row!=last; row+=PopupStride)
        ours|=load<uint16_t>(row,Popup::type.offset)==PopupType;
    return bytes/PopupStride;
}
// The game evaluates markup and [expressions] in this text.
inline std::wstring escape(const std::wstring& text) {
    std::wstring out;
    for (const wchar_t c:text) switch (c) {
    case L'[': out+=L'('; break;
    case L']': out+=L')'; break;
    case L'&': out+=L"&amp;"; break;
    case L'<': out+=L"&lt;"; break;
    case L'>': out+=L"&gt;"; break;
    default: out+=c;
    }
    return out;
}
inline std::wstring notice(const std::wstring& message,const std::vector<std::string>& names) {
    std::wstring out=message+L"<br/><br/>Mods: ";
    for (size_t i=0;i<names.size();++i) {
        if (i==10) { out+=L", ..."; break; }
        out+=(i ? L", \"" : L"\"")+escape(wide(names[i]).substr(0,80))+L"\"";
    }
    return out;
}
inline bool setLabel(Byte* text,const std::wstring& value) {
    const auto append=reinterpret_cast<void*(*)(Byte*,const wchar_t*,size_t)>(image+at->append);
    if (value.size()>Room) return false;
    // Grow once with the game's allocator. Later changes reuse the memory.
    if (load<uint64_t>(text,0x18)<Room) {
        const std::wstring blanks(Room,L' ');
        append(text,blanks.c_str(),blanks.size());
    }
    auto* data=load<wchar_t*>(text);
    if (load<uint64_t>(text,0x18)<Room || !data) return false;
    memcpy(data,value.c_str(),(value.size()+1)*sizeof(wchar_t));
    *reinterpret_cast<uint64_t*>(text+0x10)=value.size();
    return true;
}
// The game's own word for "Close" tells which language is active.
inline const char* language(const std::wstring& word) {
    constexpr std::pair<const wchar_t*,const char*> words[]{{L"Schlie\u00dfen","German"},{L"Fermer","French"},
        {L"Chiudi","Italian"},{L"Cerrar","Spanish"},{L"Zamknij","Polish"},{L"\u0417\u0430\u043a\u0440\u044b\u0442\u044c","Russian"},
        {L"\u7d42\u4e86","Japanese"},{L"\ub2eb\uae30","Korean"},{L"\u5173\u95ed","Chinese"},{L"\u95dc\u9589","Taiwanese"}};
    for (const auto& [text,name]:words) if (word==text) return name;
    return "English";
}
// Our text replaces the window's own text only while the window is open.
// The game only adds text entries of its own in developer setups, so a separate
// text is no option. A language change loads the original text anew.
inline std::wstring original,replaced;
inline Byte* labelText(uint32_t guid) noexcept {
    auto* labels=object(at->labels);
    return labels ? reinterpret_cast<Byte*(*)(Byte*,uint32_t,Byte)>(image+at->label)(labels+0x30,guid,0) : nullptr;
}
inline void detach() {
    std::wstring current;
    auto* text=labelText(RestartText);
    if (text && copyString(text,current,Room+1) && current==replaced) setLabel(text,original);
    replaced.clear();
}
// Returns null, or what went wrong.
inline const char* showNotice(const std::vector<Entry>& mods) {
    auto* popups=object(at->popups);
    if (!object(at->labels) || !popups) return "not ready";
    if (!replaced.empty()) detach();
    std::wstring vanilla,message,word;
    auto* text=labelText(RestartText);
    if (!text || !copyString(text,vanilla,Room) || vanilla.empty()) return "game text missing";
    const auto* mod=labelText(ModsText);
    if (!mod || !copyString(mod,message,Room) || message.empty()) message=vanilla;
    if (const auto* close=labelText(CloseText)) copyString(close,word,64);
    std::vector<std::string> names;
    for (const auto& entry:mods) names.push_back(localName(entry,language(word)));
    const auto full=notice(message,names);
    if (!setLabel(text,full)) return "text not stored";
    original=vanilla;
    replaced=full;
    const Byte none[0x40]{}; // an empty std::function
    reinterpret_cast<void(*)(Byte*,uint16_t,const void*)>(image+at->open)(popups,uint16_t(PopupType),none);
    bool ours=false;
    windows(ours);
    if (ours) return nullptr;
    detach();
    return "window refused";
}
// Wait for a quiet moment: selection done, reload finished (the same test as
// the game's own "waitForReload" task) and no other window open.
inline void tick(void* reload) {
    static uint64_t quietSince=0,lastTry=0;
    static std::string failed;
    const auto now=GetTickCount64();
    const bool wanted=pendingSince.load()!=0;
    bool ours=false;
    if (!replaced.empty()) {
        windows(ours);
        if (!ours) detach();
    }
    if (!wanted && passed.load()) return;
    if (load<uint32_t>(reload,anno1800::game::ReloadManager::state.offset) || windows(ours)!=0) { quietSince=0; return; }
    if (!quietSince) quietSince=now;
    if (!wanted) {
        // With the mod loader switched off there is no pass at all.
        const auto* manager=object(at->mods);
        uint32_t state=1;
        if (now-quietSince<5000 || !manager
            || !read(manager+anno1800::game::ModManager::loaderSwitch.offset,&state,sizeof state) || state) return;
        line("mod loader is switched off");
        select({});
        return;
    }
    if (now-quietSince<1500 || now-pendingSince.load()<1500 || now-lastTry<1000) return;
    lastTry=now;
    std::lock_guard guard(noticeLock);
    if (const char* error=showNotice(pending); !error) {
        shown=pending;
        pendingSince.store(0);
        line("restart notice shown");
    } else if (failed!=error) {
        failed=error;
        line("restart notice postponed: "+failed);
    }
}
inline void handlerHook(void* reload) {
    const bool mainLoop=_ReturnAddress()==image+at->call+5;
    handlerOriginal(reload);
    if (!mainLoop) return;
    const auto error=GetLastError();
    try { tick(reload); }
    catch (...) { pendingSince.store(0); passed.store(true); }
    SetLastError(error);
}
inline std::array<HookSpec,1> noticeSites{};

inline void reserve(HookRegistry& reserved,Byte* exe,bool steam) { reserved.reserve(exe+(steam ? Steam : Ubisoft).handler); }
inline bool prepare(const char* id,bool steam,Byte* exe) {
    if (strcmp(id,NoticeCap)) return enum_sources::prepareLoader(steam,exe);
    constexpr Byte handlerBytes[]{0x40,0x53,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x81,0xec,
        0xa8,0,0,0,0x48,0x8b,0xf1,0x83,0xb9,0x08,0x02,0,0,0};
    constexpr Byte openBytes[]{0x4c,0x8b,0xdc,0x49,0x89,0x5b,0x08,0x49,0x89,0x73,0x10,0x57,0x48,0x81,0xec,0x90,0,0,0,
        0x0f,0xb7,0xda,0x48,0x8b,0xf9,0x33,0xf6,0x49,0x89,0x73,0xf0,0x49,0x8b,0x48,0x38};
    constexpr Byte labelBytes[]{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,
        0x24,0x20,0x41,0x56,0x48,0x83,0xec,0x40,0x41,0x0f,0xb6,0xf8,0x8b,0xda,0x48,0x8b,0xf1,0x85,0xd2};
    constexpr Byte appendBytes[]{0x40,0x53,0x48,0x83,0xec,0x30,0x48,0x8b,0xd9,0x48,0x8b,0x49,0x10,0x4c,0x8b,0x4b,0x18};
    at=steam ? &Steam : &Ubisoft;
    if (!exe || !matches_bytes(exe+at->handler,handlerBytes) || !matches_bytes(exe+at->open,openBytes)
        || !matches_bytes(exe+at->label,labelBytes) || !matches_bytes(exe+at->append,appendBytes)
        || !direct(exe,at->call,at->handler)) return false;
    image=exe;
    noticeSites={{{"mods.notice",exe+at->handler,reinterpret_cast<void*>(&handlerHook),reinterpret_cast<void**>(&handlerOriginal)}}};
    return true;
}
inline std::span<const HookSpec> hooks(const char* id) noexcept {
    return strcmp(id,NoticeCap) ? enum_sources::hooks(nullptr) : std::span<const HookSpec>(noticeSites);
}
} // namespace nmb::mods
