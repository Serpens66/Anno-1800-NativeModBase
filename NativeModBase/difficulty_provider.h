#pragma once
#include "difficulty_owner.h"
#include "difficulty_ui.h"
#include "difficulty_read.h"
#include "difficulty_record.h"
#include "difficulty_handoff.h"
#include "difficulty_reset.h"
#include "difficulty_rebind.h"
#include <format>

namespace nmb::difficulty::provider {
namespace ar=enum_archive;
namespace m=slot_ore::mode;
namespace src=enum_sources;
namespace menu=c2::menu;
using View=c2::scene::View;
using Values=ar::DifficultyValues;
inline Byte* base{};
inline bool steam{};
inline void log(View view,int page,int k,const char* why,void*) noexcept {
    try {
        if (src::logLine) src::logLine(std::format("DifficultyCategory {} page={} ordinal={} Mod{}: {}",
            view==View::Editor?"editor":view==View::Summary?"summary":"lookup",page,k,
            menu::custom(k)?k-menu::first+1:0,why?why:"unavailable").c_str());
    } catch (...) {}
}

struct Setup {
    uintptr_t manager{},pending{},settings{};
    uint64_t receipt{};
    bool campaign{},creative{};
    bool operator==(const Setup&) const = default;
    explicit operator bool() const { return pending!=0; }
};
inline Setup setup() noexcept {
    Setup s{};
    s.receipt=src::pass.receipt.load();
    uintptr_t secondary{},vt{};
    uint8_t mp{},campaign{},creative{};
    if (!delivery_active() || !receiver || !receiver->active() || !src::selectionActive(s.receipt) ||
        !m::scalar(reinterpret_cast<uintptr_t>(base),m::sites.setup,secondary) || secondary<=8) return {};
    s.manager=secondary-8;
    if (!m::scalar(s.manager,0x63,mp) || mp ||
        !m::scalar(s.manager,0x58,s.pending) || !s.pending ||
        !m::scalar(s.pending,0,vt) || vt!=reinterpret_cast<uintptr_t>(base)+(steam?0x52db2f0:0x52d7d50) ||
        !m::scalar(s.manager,0x50,s.settings) || !s.settings ||
        !m::scalar(s.settings,0x90,campaign) || !m::scalar(s.settings,0x93,creative)) return {};
    s.campaign=campaign!=0;
    s.creative=creative!=0;
    return s;
}

// A menu change is local to the pending setup. It must never modify the
// confirmed archive of a running game or the game's own difficulty fields.
struct Pending {
    Setup key;
    owner::Handle definitions;
    Values values;
    std::array<bool,menu::slots> invalid{};
    uint64_t menuRevision{},startRevision{};
    Setup launch{};
};
inline Pending pending{},sealed{};
inline std::mutex guard;
inline void reset() noexcept {
    std::lock_guard lock(guard);
    pending={};
    sealed={};
}
struct Scope {
    Setup key;
    owner::Snapshot rows;
    Values values;
};
inline void textStatus(int k,bool valid,void* scope,void*) noexcept {
    if (!scope || !menu::custom(k)) return;
    auto& pin=*static_cast<Scope*>(scope);
    std::lock_guard lock(guard);
    // A nested draw can replace the preview while the outer draw resolves a label.
    if (pin.key && pin.key==pending.key && pin.rows.data==pending.definitions)
        pending.invalid[k-menu::first]=!valid;
}
inline void* begin(View,void*) noexcept {
    const auto key=setup();
    if (!key) return nullptr;
    auto rows=owner::current(base,steam);
    if (!rows || setup()!=key) return nullptr;
    std::lock_guard lock(guard);
    if (pending.key!=key || pending.definitions!=rows.data) {
        pending={key,rows.data,{}};
        pending.values.fill(-1);
        m::scalar(key.manager,0x70,pending.menuRevision);
    }
    return new(std::nothrow) Scope{key,std::move(rows),pending.values};
}
inline void end(View,void* scope,void*) noexcept { delete static_cast<Scope*>(scope); }
inline const char* definition(const owner::Snapshot& rows,int k,menu::Choice& c,menu::Display& d) noexcept {
    if (auto why=rows.reason(k)) return why;
    if (!rows.describe(k,c,d) || !menu::defined(k,c)) return "invalid choices";
    if (!owner::hasInfoTip(base,steam,d.infoTip)) return "missing InfoTip asset";
    return nullptr;
}
inline bool describe(int k,menu::Choice& c,menu::Display& d,bool& locked,void* scope,void*) noexcept {
    if (!scope || !menu::custom(k)) return false;
    auto& pin=*static_cast<Scope*>(scope);
    if (auto why=definition(pin.rows,k,c,d)) {
        log(View::Text,0,k,why,nullptr);
        return false;
    }
    locked=d.locked(pin.key.campaign,pin.key.creative);
    return true;
}
inline int get(int k,void* scope,void*) noexcept {
    if (!scope || !menu::custom(k)) return -1;
    auto& pin=*static_cast<Scope*>(scope);
    menu::Choice c{};
    menu::Display d{};
    if (!pin.rows.describe(k,c,d)) return -1;
    return menu::get(k,c,d.locked(pin.key.campaign,pin.key.creative)?-1:pin.values[k-menu::first]);
}
inline bool set(int k,int value,void*) noexcept {
    const auto key=setup();
    if (!key || !menu::custom(k)) return false;
    auto rows=owner::current(base,steam);
    menu::Choice c{};
    menu::Display d{};
    if (definition(rows,k,c,d) || !c2::ui::validTexts(k,c,d) || setup()!=key) return false;
    std::lock_guard lock(guard);
    if (pending.key!=key || pending.definitions!=rows.data) return false;
    auto& index=pending.values[k-menu::first];
    int prior=index;
    if (menu::set(k,c,prior,value,d.locked(key.campaign,key.creative))!=menu::Change::Updated) return false;
    index=static_cast<int16_t>(prior);
    pending.invalid[k-menu::first]=false;
    m::scalar(key.manager,0x70,pending.menuRevision);
    return true;
}

// Called only inside the verified pending-to-active copy. Do not retain
// pointers to the setup, access GUI strings here or consult a loaded save.
inline bool capture(void* input,uint64_t revision,uint64_t receipt,Values& out) noexcept {
    const auto key=setup();
    uint64_t stamp{};
    if (!key || key.pending!=reinterpret_cast<uintptr_t>(input) || receipt!=key.receipt ||
        !m::scalar(key.manager,0x70,stamp) || stamp!=revision) return false;
    auto rows=owner::current(base,steam);
    out.fill(-1);
    Pending p{};
    {
        std::lock_guard lock(guard);
        p=sealed;
    }
    const bool match=p.startRevision && p.startRevision==revision && p.launch==key &&
        rows.data && p.definitions==rows.data;
    if (p.key && !match) {
        log(View::Text,0,-1,"setup changed before selection transfer",nullptr);
        return false;
    }
    if (rows) for (int i=0;i<menu::slots;++i) {
        const int k=menu::first+i;
        menu::Choice c{};
        menu::Display d{};
        if ((match && p.invalid[i]) || definition(rows,k,c,d)) continue;
        const int index=match && !d.locked(key.campaign,key.creative)?p.values[i]:-1;
        out[i]=static_cast<int16_t>(menu::get(k,c,index));
    }
    return setup()==key;
}
inline bool stage(ar::Lease& view,const m::Epoch& epoch) noexcept {
    if (!view || !receiver || !receiver->active() || epoch.id!=view->generation ||
        !src::selectionActive(view->receipt)) return false;
    Values selected{};
    const bool fresh=epoch.path==m::Path::Fresh;
    if (fresh) {
        if (!ar::handoff::take(epoch,view->receipt,selected)) return false;
    } else if (epoch.path!=m::Path::Saved) return false;
    if (!ar::difficulty::stage(view,receiver->owner,fresh?&selected:nullptr,src::dispatch)) return false;
    // Mask missing definitions in the projection only. Restoring a content
    // mod later must recover the saved indices from the unchanged record.
    if (!fresh) try {
        auto rows=owner::current(base,steam);
        auto visible=*view->difficulty;
        for (int i=0;i<menu::slots;++i) if (visible[i]>=0) {
            menu::Choice c{};
            menu::Display d{};
            const int k=menu::first+i;
            if (definition(rows,k,c,d) || !menu::valid(k,c,visible[i])) visible[i]=-1;
        }
        if (visible!=*view->difficulty) {
            auto masked=std::make_shared<ar::Directory>(*view);
            masked->difficulty=visible;
            view=std::move(masked);
        }
    } catch (...) { return false; }
    reset();
    return src::selectionActive(view->receipt) && receiver->active();
}

// A confirmed template application is distinct from a preset change.
inline void newSetup(ar::reset_notice::Notice event) noexcept {
    if (receiver && receiver->active()) {
        // Starting the same game reapplies its template after the last menu.
        if (event.kind!=ar::reset_notice::Event::TemplateReapplied) return reset();
        auto launch=setup();
        std::lock_guard lock(guard);
        // Keep the accepted selection separate from any later preview or text request.
        sealed=pending;
        if (launch && sealed.key==launch && event.pending==launch.pending &&
            sealed.menuRevision==event.previous && event.revision==event.previous+1) {
            sealed.startRevision=event.revision;
            sealed.launch=launch;
        } else {
            sealed.startRevision=0;
            sealed.launch={};
        }
    }
}
// The engine replaces both pending objects between Start and promotion.
// Follow only the confirmed backup/restore pair with its exact next revision.
inline void restored(ar::rebind::Change change) noexcept {
    if (!receiver || !receiver->active()) return;
    auto convert=[](const ar::rebind::State& state) {
        return Setup{state.manager,state.pending,state.settings,state.receipt,state.campaign,state.creative};
    };
    const auto original=convert(change.before), replacement=convert(change.after);
    std::lock_guard lock(guard);
    if (!sealed.startRevision || sealed.startRevision!=change.before.revision ||
        sealed.key!=original || sealed.launch!=original ||
        change.after.revision!=sealed.startRevision+1) return;
    sealed.launch=replacement;
    sealed.startRevision=change.after.revision;
}
inline std::array<HookSpec,19> specs{};
inline std::span<const HookSpec> hooks(const char*) noexcept { return specs; }
inline auto owned() noexcept { return hooks(nullptr).first<Entries::total>(); }
inline bool preflight(const char* id,bool st,Byte* image) noexcept {
    if (!prepare(id,st,image)) return false;
    auto lifetime=owner::hooks(image,st);
    std::array<HookSpec,6> ui{};
    if (!lifetime[0].target ||
        !c2::ui::prepare(image,st,{nullptr,describe,get,set,log,begin,end,textStatus},ui) ||
        !ar::handoff::prepare(image,st,capture) || !ar::reset_notice::prepare(image,st,newSetup) ||
        !ar::rebind::prepare(image,st,restored)) return false;
    base=image;
    steam=st;
    auto next=std::copy(lifetime.begin(),lifetime.end(),specs.begin());
    next=std::copy(ui.begin(),ui.end(),next);
    auto transfer=ar::handoff::hooks();
    if (transfer.size()!=2) return false;
    next=std::copy(transfer.begin(),transfer.end(),next);
    auto notices=ar::reset_notice::hooks();
    if (notices.size()!=3) return false;
    next=std::copy(notices.begin(),notices.end(),next);
    auto bridge=ar::rebind::hooks();
    if (bridge.size()!=2) return false;
    std::copy(bridge.begin(),bridge.end(),next);
    return true;
}
}
