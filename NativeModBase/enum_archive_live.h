#pragma once
#include "enum_archive_session_jobs.h"
#include "enum_archive_session.h"
#ifdef NMB_FIXED_REGION_TRIAL
#include "region_session_links.h"
#endif

namespace nmb::enum_archive::live {
using Byte=src::Byte;
using Unary=void(*)(void*);
using Codec=void(*)(void*,void*,void*);
using Append=void(*)(void*,void*,void*,uint8_t);
using Write=uint8_t(*)(void*,void*);
// Optional publication step. Only a private candidate can cross the callback.
using StageChoices=bool(*)(Lease&,const mode::Epoch&) noexcept;
inline StageChoices stageChoices{},stageMenus{};
inline Unary finalize{},execute{},start{},loaded{};
inline Append append{};
inline Write write{};
inline Codec meta{};
inline TypeCodec::Original type{};
inline Byte* image{};
inline bool steam{};
inline const std::string* owner{};
inline TypeCodec codec{};
inline std::vector<HookSpec> specs;
inline std::mutex guard;
inline std::shared_ptr<World> candidate,active;
inline uint64_t latestGeneration{};

// Finalize replaces the selected pair before parsing, even if the addresses
// are reused. The outgoing setup ticket must not outlive this boundary.
inline bool beginWorld(uint64_t generation) {
    std::lock_guard lock(guard);
    if (!generation || generation<=latestGeneration) return false;
    latestGeneration=generation;
    active.reset();
    candidate.reset();
    return true;
}
inline bool stageWorld(std::shared_ptr<World> world) {
    std::scoped_lock lock(guard,src::pass.lock);
    if (!world || !latestGeneration || world->key.generation!=latestGeneration ||
        active || candidate || !world->bound(world->key,src::pass.receipt)) return false;
    if (world->directory->freeAreas) world->decodedTrees.resize(world->queue.size());
    candidate=std::move(world);
    return true;
}
// The native notification can run subscribers which start another world
// or a fresh loader sort. Never hold either lock across that callback.
inline std::shared_ptr<World> beginLoaded(WorldKey key) {
    std::scoped_lock lock(guard,src::pass.lock);
    if (!candidate || candidate->key!=key || !candidate->beginNotification(key,src::pass.receipt)) return {};
    return candidate;
}
inline bool finishLoaded(const std::shared_ptr<World>& pending,WorldKey after) {
    std::scoped_lock lock(guard,src::pass.lock);
    if (!pending || candidate!=pending || !pending->publish(after,src::pass.receipt)) return false;
    active=std::move(candidate);
    return true;
}
inline bool stillActive(WorldKey key,const Lease& directory,uint64_t receipt) {
    std::scoped_lock lock(guard,src::pass.lock);
    return receipt==src::pass.receipt && active && directory &&
        active->directory==directory && active->matches(key,receipt);
}
// Pin both halves at writer entry. Later edits can advance the record but
// never change a numeric route or invalidate a writer in the same world.
struct ArchiveView {
    WorldKey key{};
    Lease directory;
    std::shared_ptr<const sd::Snapshot> snapshot;
    bool permitsTree(const free_area::Trees::Pass& pass,uint16_t index) const {
        if (index<free_area::Names::first) return true;
        // A loader can reuse its names for another world with different routes.
        return directory && directory->freeAreas && directory->freeAreas->permitsTree(pass,index) &&
               src::enabled.load(std::memory_order_acquire) && src::pass.treeRows().get()==&pass &&
               stillActive(key,directory,directory->receipt);
    }
};
inline ArchiveView currentArchive() {
    std::lock_guard lock(guard);
    if (!active || active->state!=World::State::Ready) return {};
    return {active->key,active->directory,active->frozen};
}

// The RegrowManager can replay already translated tiles before the loaded
// notification. Never grant this exception to planting or delayed commands.
struct TreeReplay {
    Lease directory;
    static World::TreeIdentity identity(const void* manager) {
        return {manager,native::read<const void*>(manager,0xb0)};
    }
    static bool remember(const World* world,const void* manager) {
        std::lock_guard lock(guard);
        // ReadVisit holds an immutable snapshot of the admitted queue front.
        if (!world || !candidate || candidate->state!=World::State::Reading ||
            candidate->directory!=world->directory || candidate->key!=world->key ||
            candidate->job!=world->job || candidate->index!=world->index ||
            world->index>=candidate->decodedTrees.size()) return false;
        auto& token=candidate->decodedTrees[world->index];
        if (token.manager) return false;
        token=identity(manager);
        return token.pages!=nullptr;
    }
    explicit TreeReplay(const void* manager,uint8_t raw) {
        std::lock_guard lock(guard);
        const auto& world=active?active:candidate;
        if (!world || !world->directory || world->decodedTrees.empty()) return;
        const auto& map=world->directory->freeAreas;
        if (!map || map->managerTable!=native::read<const void*>(manager,0) ||
            map->write[raw]>UINT8_MAX || map->read[map->write[raw]]!=raw) return;
        const auto token=identity(manager);
        for (auto decoded:world->decodedTrees)
            if (decoded==token) { directory=world->directory; break; }
    }
    bool permitsTree(const free_area::Trees::Pass& pass,uint16_t index) const {
        if (!src::enabled.load(std::memory_order_acquire) || src::pass.treeRows().get()!=&pass) return false;
        std::scoped_lock lock(guard,src::pass.lock);
        const auto& world=active?active:candidate;
        return world && directory && world->directory==directory && world->state!=World::State::Failed &&
               world->bound(world->key,src::pass.receipt) && directory->freeAreas->permitsTree(pass,index);
    }
};

inline bool fixedSessions(const Directory& dir) noexcept {
    return dir.regions && !dir.opaque &&
        dir.regions->registered==24 && dir.regions->names.isFixed();
}
struct MenuInput {
    uint64_t generation,receipt;
    std::span<const uint8_t> bytes;
};
// Internal only. The category adapter must validate and encode its own
// menu change before returning. It never sees other owners' records.
// Do not repeat an edit against a newer snapshot after a conflict.
template<class Edit>
bool reviseMenus(const ArchiveView view,Edit edit,bool keepIdentical=false) noexcept {
    try {
        const auto& base=view.snapshot;
        const auto& dir=view.directory;
        const bool fixed=dir && fixedSessions(*dir);
        if (!dir || dir->opaque || dir->recordOwner.empty() || !base ||
            !base->id || base->id==UINT64_MAX || base->budget_rejected ||
            (base->field!=sd::FieldStatus::Present &&
             !(fixed && base->field==sd::FieldStatus::Missing && base->bytes.empty())) ||
            base->generation!=view.key.generation ||
            dir->generation!=view.key.generation) return false;
        const auto catalog=fixed?src::publishedCatalog():nullptr;
        if (fixed && (!catalog || !catalog->fixed || catalog->menuModule!=dir->recordOwner ||
            !dir->menuRegistry || !src::installed || src::installed->base!=image)) return false;
        auto matches=[&] {
            if (fixed && (!src::enabled.load() || src::catalog.load()!=catalog ||
                !unique_types::registryMatches(image,src::installed->l,dir->menuRegistry))) return false;
            return active && active->directory==dir && active->frozen==base &&
                active->matches(view.key,src::pass.receipt);
        };
        {
            std::scoped_lock lock(guard,src::pass.lock);
            if (!matches()) return false;
        }
        sd::Records records;
        if (base->field==sd::FieldStatus::Present && !sd::Decode(base->bytes,records)) return false;
        auto row=records.find(dir->recordOwner);
        if (row==records.end()) {
            if (!fixed) return false;
            row=records.emplace(dir->recordOwner,sd::Record{1,{}}).first;
        } else if (row->second.version!=1 || row->second.bytes.empty() ||
                   row->second.bytes.size()>NMB_ENUM_RECORD_LIMIT) return false;
        std::vector<uint8_t> updated;
        if (!edit(MenuInput{dir->generation,dir->receipt,row->second.bytes},updated) ||
            updated.size()>NMB_ENUM_RECORD_LIMIT) return false;
        if (keepIdentical && updated==row->second.bytes) {
            std::scoped_lock lock(guard,src::pass.lock);
            return matches();
        }
        // An identical empty read above never creates a record. Edits must
        // still supply a complete, nonempty replacement.
        if (updated.empty()) return false;
        // Encode into separate host storage before taking the locks again.
        row->second.bytes=std::move(updated);
        auto next=std::make_shared<sd::Snapshot>();
        next->generation=base->generation;
        next->id=base->id+1;
        next->field=sd::FieldStatus::Present;
        if (!sd::Encode(records,next->bytes)) return false;
        std::scoped_lock lock(guard,src::pass.lock);
        if (!matches()) return false;
        active->frozen=std::move(next);
        return true;
    } catch (...) { return false; }
}

struct MenuSeed {
    uint32_t mode,wheel,left,right;
    std::span<const NmbMenuButton> slots;
    int (*valid)(uint32_t) noexcept;
};
struct MenuValues {
    uint64_t position{};
    uint32_t left{},right{};
    std::vector<NmbMenuButton> slots;
};

// The native UI receives copied values only after the record and world
// have both been confirmed. No host lock spans the registry lookup.
struct MenuReply {
    const MenuSeed& seed;
    MenuValues result;
    bool copied{};
    unsigned checks{};
    inline static thread_local MenuReply* active{};
    static bool accepting() noexcept {
        return active && current && current->editing && current->copied && !current->submitted &&
               !current->invalid && active->result.slots.empty();
    }
    static int reject() noexcept {
        return active && current?current->reject():0;
    }
    static int __cdecl defaults(NmbMenuButton* out,uint32_t count) noexcept {
        if (!accepting() || active->copied || !active->seed.mode || !out || !count ||
            count!=active->seed.slots.size() ||
            !unique_types::read(active->seed.slots.data(),out,active->seed.slots.size_bytes())) return reject();
        active->copied=true;
        return 1;
    }
    static int __cdecl valid(uint32_t guid) noexcept {
        if (accepting() && active->copied && active->seed.valid && guid && ++active->checks<=active->seed.wheel) {
            auto result=active->seed.valid(guid);
            if (result==0 || result==1) return result;
        }
        reject();
        return -1;
    }
    static int __cdecl submit(uint64_t position,const NmbMenuButton* buttons,uint32_t left,uint32_t right) noexcept {
        if (!accepting() || (!active->seed.slots.empty() && !active->copied) || !buttons ||
            uint64_t(left)+right>NMB_ENUM_RECORD_LIMIT/5) return reject();
        auto& row=active->result;
        try {row.slots.resize(9ull+left+right);} catch (...) {return reject();}
        if (!unique_types::read(buttons,row.slots.data(),row.slots.size()*sizeof(*buttons))) return reject();
        for (auto button:row.slots) if (button.present!=1 || button.reserved) return reject();
        row.position=position;
        row.left=left;
        row.right=right;
        return 1;
    }
};

// The physical UI adapter must resolve ownership from the published
// Region table and hold the original world view throughout dispatch.
template<class Payload>
inline bool sendMenuEdit(const ArchiveView& view,Payload& payload,src::Dispatch dispatch,MenuReply* reply=nullptr) noexcept {
    static_assert(sizeof payload<=NMB_MAX_PAYLOAD);
    auto& pin=[](Payload& edit)->NmbEnumPin& {
        if constexpr (std::is_same_v<Payload,NmbEnumPin>) return edit;
        else return edit.target;
    }(payload);
    const bool fixed=view.directory && fixedSessions(*view.directory);
    if (!dispatch || current || src::current || pin.reserved || pin.peer>=16 ||
        pin.index<0 || pin.left>1 || (fixed ? pin.owner[0]!=0 : !pin.owner[0]) || !pin.name[0] ||
        !std::memchr(pin.owner,0,sizeof pin.owner) || !std::memchr(pin.name,0,sizeof pin.name))
        return false;
    return reviseMenus(view,[&](MenuInput input,std::vector<uint8_t>& out) {
        sd::Record record{1,{input.bytes.begin(),input.bytes.end()}};
        Directory scratch;
        Exchange exchange{input.bytes.empty()?nullptr:&record,scratch};
        exchange.editing=true;
        pin.header={sizeof payload,NMB_ENUM_ARCHIVE_VERSION,static_cast<uint32_t>(fixed?NMB_ENUM_FIXED_MENU:NMB_ENUM_PIN),0,
            input.generation,input.receipt,input.bytes.empty()?0u:1u,static_cast<uint32_t>(input.bytes.size()),
            nullptr,copyRecord,nullptr,freeze};
        current=&exchange;
        MenuReply::active=reply;
        const auto ok=dispatch(fixed?NMB_CAP_FIXED_REGION_MENUS:NMB_CAP_ENUM_ARCHIVE,&payload,sizeof payload);
        MenuReply::active=nullptr;
        current=nullptr;
        if (reply && (reply->result.slots.empty() ||
            (!reply->seed.mode && exchange.output.bytes!=record.bytes))) return false;
        if (!ok || exchange.invalid || !exchange.copied || !exchange.submitted) return false;
        out.swap(exchange.output.bytes);
        return true;
    },reply!=nullptr);
}

inline bool openMenu(const ArchiveView& view,NmbEnumPin identity,const MenuSeed& seed,
                     MenuValues& output,src::Dispatch dispatch) noexcept {
    if (identity.index || identity.building || identity.production_chain || identity.left ||
        seed.mode>NMB_MENU_REPAIR || seed.wheel>9 || uint64_t(seed.left)+seed.right>NMB_ENUM_RECORD_LIMIT/5 ||
        seed.slots.size()!=uint64_t(seed.wheel)+seed.left+seed.right ||
        (!seed.mode && !seed.slots.empty()) || bool(seed.valid)!=(seed.mode==NMB_MENU_REPAIR)) return false;
    for (auto slot:seed.slots)
        if (slot.reserved || slot.production_chain || slot.present>1 || (!slot.present && slot.building)) return false;
    NmbEnumMenu payload{identity,seed.mode,seed.wheel,seed.left,seed.right,
        seed.mode?MenuReply::defaults:nullptr,seed.valid?MenuReply::valid:nullptr,MenuReply::submit};
    MenuReply reply{seed,{}};
    if (!sendMenuEdit(view,payload,dispatch,&reply)) return false;
    output=std::move(reply.result);
    return true;
}

inline bool editPin(const ArchiveView& view,NmbEnumPin pin,src::Dispatch dispatch) noexcept {
    return sendMenuEdit(view,pin,dispatch);
}
inline bool editWheel(const ArchiveView& view,NmbEnumWheel wheel,src::Dispatch dispatch) noexcept {
    return NmbValidWheelEdit(&wheel) && sendMenuEdit(view,wheel,dispatch);
}

inline bool enabled() {
    if (!src::enabled.load(std::memory_order_acquire) || !delivery_active()) return false;
    auto selected=src::catalog.load();
    return owner || (selected && selected->fixed && selected->trees);
}
inline bool site(const void* pc,size_t u,size_t s) { return pc==image+(steam?s:u); }
inline void log(const char* line) noexcept { try { src::logLine(line); } catch (...) {} }

inline WorldKey identify(void* loader) {
    auto epoch=mode::singlePlayer();
    if (!loader || !epoch.id || epoch.stamp.meta<=8) return {};
    auto manager=reinterpret_cast<void*>(epoch.stamp.meta-8);
    void* table{};
    if (!unique_types::read(manager,&table,sizeof table) || !site(table,0x50b98f0,0x50bcf80)) return {};
    return {epoch.id,loader,manager,native::Selected(loader)};
}
// During teardown the applied setup can still belong to the outgoing
// world while the pending revision is already the next one.
inline WorldKey exporting(void* loader,const WorldKey& previous) {
    auto key=identify(loader);
    if (key==previous) return key;
    if (!loader || !previous.generation || previous.loader!=loader ||
        !previous.selected || native::Selected(loader)!=previous.selected ||
        !mode::departing(previous.generation)) return {};
    uintptr_t secondary{};
    void* table{};
    if (!unique_types::read(image+mode::sites.meta,&secondary,sizeof secondary) ||
        secondary<=8 || reinterpret_cast<void*>(secondary-8)!=previous.manager ||
        !unique_types::read(reinterpret_cast<void*>(secondary-8),&table,sizeof table) ||
        !site(table,0x50b98f0,0x50bcf80)) return {};
    return previous;
}
struct Loading {
    World world;
    mode::Path path{};
    bool invalid{},seen{};
};
struct Saving {
    WorldKey key;
    void* request;
    native::Writer& writer;
    Lease directory;
    std::shared_ptr<const sd::Snapshot> snapshot;
    bool sessionsConfirmed{};
};
struct Scope {
    inline static thread_local Scope* top{};
    struct Mask {
        Scope* previous=std::exchange(top,nullptr);
        Mask()=default;
        Mask(const Mask&)=delete;
        ~Mask(){top=previous;}
    };
    Scope* outer=top;
    Loading* loading{};
    Saving* saving{};
    void* db{};
    const Directory* directory{};
    // Only the emitting manager owns the job set. Never share this
    // stack frame with workers or inherit it across nested managers.
    enum class Phase { Idle, Enumerating, Waiting, Joined, Failed };
    Phase phase{};
    bool invalidRegion{};
    const void* sessionContext{};
    const Byte* sessionOwner{};
    std::unique_ptr<SessionJobs> jobs;
    Scope() {top=this;}
    ~Scope(){top=outer;}
};
// Private manager-side handoff. A copied job never relies on this thread's
// scope. Only the producer and its matching wait can consult the parent.
inline bool sessionBatch(SessionJobs& jobs,bool joining,const void* caller,const uint8_t* ownerToken,
                         const void* waited,const void* context) {
    auto frame=Scope::top;
    auto save=frame && frame->outer ? frame->outer->saving : nullptr;
    if (!save || !save->directory || frame->directory!=save->directory.get() || !frame->db) return false;
    const auto receipt=save->directory->receipt;
    bool isActive=stillActive(save->key,save->directory,receipt);
#ifdef NMB_FIXED_REGION_TRIAL
    if (fixedSessions(*save->directory) && !enabled()) isActive=false;
#endif
    if (joining) return jobs.join(caller,waited,ownerToken,save->key,receipt,save->writer,save->request,
                                  frame->db,context) && isActive;
    auto directory=save->directory;
    if (!isActive) {
#ifdef NMB_FIXED_REGION_TRIAL
        // Keep only the frozen Region codec of this open SP writer. The
        // workers get no tree projection or editable world. Even if the
        // receipt is restored before Wait this batch cannot confirm a save.
        if (!enabled() || !fixedSessions(*directory) || !frame->sessionContext ||
            context!=frame->sessionContext) return false;
        frame->invalidRegion=true;
        auto fields=std::make_shared<Directory>();
        fields->generation=directory->generation;
        fields->receipt=receipt;
        fields->regions=directory->regions;
        directory=std::move(fields);
#else
        return false;
#endif
    }
    return !waited && jobs.begin(caller,ownerToken,save->key,std::move(directory),receipt,save->writer,
                                 save->request,frame->db,context,save->snapshot);
}
inline Lease stage(WorldKey key,sd::MetaField input,region::RegionTable* trial=nullptr,
                   src::AllocationTable* allocations=nullptr,src::FreeAreaTable* trees=nullptr,
                   const src::Catalog* expected=nullptr) {
    if ((trees && !allocations) || (allocations && !trial)) return {};
    uintptr_t registry{};
    if (!owner || !src::installed || !key.selected || !key.generation ||
        !unique_types::read(image+src::installed->l.registry,&registry,sizeof registry) || !registry) return {};
    auto receipt=src::pass.published();
    if (!receipt && input.status==sd::FieldStatus::Present && !input.bytes.empty() &&
        input.bytes.size()<=sd::MaxEnvelopeBytes)
        receipt=src::restoreSources(src::pass,*src::installed,registry,trial,allocations,trees,
                                    expected!=nullptr,expected!=nullptr,expected ? expected->sourceMode : NMB_SOURCE_ALL);
    if (!receipt || receipt!=src::pass.publishedFor(trial,allocations,trees)) return {};
    // Even identical prefixes can belong to distinct selections. Bind the
    // exact catalog before STAGE can append permanent UniqueType entries.
    if (expected && src::catalog.load().get()!=expected) return {};
    auto directory=prepareDirectory(*owner,key.generation,input,*src::installed,registry,src::pass,
                                    src::dispatch,receipt,trial,allocations,trees,expected ? expected->sourceMode : NMB_SOURCE_ALL);
    if (!directory && receipt==src::pass.publishedFor(trial,allocations,trees) && src::enabled.load())
        directory=preserveField(input,key.generation,receipt);
    return directory;
}

// Both the fresh-world and archive paths must see the same source shape
// as the XML worker. Never use a previous selection after a failed sort.
inline Lease stageSelected(WorldKey key,const sd::MetaField& input) {
    auto selected=src::catalog.load();
    if (!selected) return stage(key,input);
    if (!src::enabled.load() || !src::installed || !key.selected || !key.generation) return {};
    if (selected->fixed) {
        // No per-save enum directory or ID allocation. Retain the native
        // world/manager checks needed during the regrowth replay.
        uintptr_t registry{};
        if (!unique_types::read(image+src::installed->l.registry,&registry,sizeof registry) || !registry ||
            (selected->trees && (selected->trees->image()!=image || selected->trees->steam()!=steam ||
             selected->trees->tail().size()!=free_area::Names::limit))) return {};
        const auto receipt=src::pass.published();
        if (!receipt || src::publishedCatalog()!=selected || !src::installed->matches() ||
            src::installed->base!=image || !selected->items || selected->items->image()!=image ||
            selected->items->steam()!=steam) return {};
        auto result=std::make_shared<Directory>();
        // Preserve unrelated host records, including unrecognized versions.
        if (input.status==sd::FieldStatus::Present) {
            if (input.bytes.empty() || input.bytes.size()>sd::MaxEnvelopeBytes) return {};
            result->envelope.assign(input.bytes.begin(),input.bytes.end());
        } else if (input.status!=sd::FieldStatus::Missing || !input.bytes.empty()) return {};
        result->generation=key.generation;
        result->receipt=receipt;
        // Only a complete fixed Region group supplies this table.
        // Match every XML row before handing the routes to a session job.
        if (selected->regions.count) {
            auto routes=region::ActiveRegions::makeFixed(image,steam,&selected->regions);
            if (!routes || (!selected->menuModule.empty() && !ValidModuleId(selected->menuModule))) return {};
            result->recordOwner=selected->menuModule;
            result->menuRegistry=registry;
            auto projection=std::make_shared<region::ArchiveProjection>(
                region::ArchiveProjection{selected->regions,*routes,selected->regions.count});
#if defined(NMB_FIXED_REGION_TRIAL) && defined(NMB_ENUM_REGION_TRIAL)
            const auto cache=image+(steam?region::children::steam:region::children::ubisoft).manager;
            const auto manager=read<const void*>(cache,0);
            auto linked=[&] {
                return src::selectionActive(receipt) && src::publishedCatalog()==selected;
            };
            auto links=region::sessions::mod4Sessions(image,steam,reinterpret_cast<const void*>(registry),manager,linked);
            if (!links || !linked()) return {};
            projection->mod4Sessions=std::move(*links);
#endif
            result->regions=std::move(projection);
        }
        if (selected->trees) {
            auto trees=std::make_shared<FreeAreaProjection>();
            trees->registered=trees->names=selected->trees;
            trees->managerTable=image+(steam?0x50e98a8:0x50e6218);
            trees->count=static_cast<uint32_t>(selected->trees->tail().size());
            for (size_t i=free_area::Names::first;i<trees->read.size();++i)
                trees->read[i]=trees->write[i]=static_cast<uint16_t>(i);
            result->freeAreas=std::move(trees);
        }
        return unique_types::registryMatches(image,src::installed->l,registry) && src::selectionActive(receipt) && src::publishedCatalog()==selected ? result : Lease{};
    }
    // stage() can claim an empty catalog only before the first loader sort.
    auto copy=std::make_unique<src::Catalog>(*selected);
    auto result=stage(key,input,&copy->regions,&copy->items,&copy->trees,selected.get());
    if (!result || src::publishedCatalog()!=selected || result->receipt!=src::pass.published()) return {};
    return result;
}

inline std::shared_ptr<const sd::Snapshot> freezeWorld(const Directory& dir) {
    if (dir.envelope.empty() && !fixedSessions(dir)) return {};
    auto frozen=std::make_shared<sd::Snapshot>();
    frozen->generation=frozen->id=dir.generation;
    frozen->field=dir.envelope.empty()?sd::FieldStatus::Missing:sd::FieldStatus::Present;
    frozen->bytes=dir.envelope;
    return frozen;
}

__declspec(noinline) inline void Finalize(void* loader) {
    // Even an unqualified nested callback must not borrow the outer
    // manager's FileDB or the in-progress session queue.
    Scope::Mask mask;
    if (!enabled() || !site(_ReturnAddress(),0xa8d23c,0xa90bdc)) return finalize(loader);
    const auto error=GetLastError();
    Loading load;
    auto& w=load.world;
    w.key=identify(loader);
    const auto epoch=mode::singlePlayer();
    load.path=epoch.path;
    if (!w.key.generation || epoch.id!=w.key.generation ||
        read<uint32_t>(loader,off::MetaGameLoader::state.offset)!=4 || !beginWorld(w.key.generation)) {
        SetLastError(error);
        return finalize(loader);
    }
    Scope frame;
    frame.loading=&load;
    SetLastError(error);
    finalize(loader);
    const auto result=GetLastError();
    frame.loading=nullptr;
    try {
        auto after=identify(loader);
        if (!load.seen && load.path==mode::Path::Fresh && !load.invalid && !w.queue.empty() &&
            after.generation==w.key.generation && after.manager==w.key.manager) {
            w.key=after;
            w.directory=stageSelected(after,{sd::FieldStatus::Missing});
        }
        if (!load.invalid && w.directory && after==w.key && !w.queue.empty() &&
            read<uint8_t>(loader,off::MetaGameLoader::ready.offset)==1 &&
            w.directory->receipt==src::pass.published()) {
            if (stageChoices) {
                auto withChoices=w.directory;
                const bool ok=stageChoices(withChoices,epoch);
                const auto now=mode::singlePlayer();
                if (now.id!=epoch.id || now.path!=epoch.path || now.stamp!=epoch.stamp ||
                    identify(loader)!=w.key || read<uint8_t>(loader,off::MetaGameLoader::ready.offset)!=1 ||
                    w.directory->receipt!=src::pass.published()) {
                    log("enum archive discarded changed world during difficulty callback");
                    SetLastError(result);
                    return;
                }
                if (ok) w.directory=std::move(withChoices);
                else log("difficulty choices unavailable for this world");
            }
            // The profile reader has already run before the mod field is
            // available. Repair a private saved candidate once, before publication.
            if (stageMenus && load.seen && epoch.path==mode::Path::Saved &&
                fixedSessions(*w.directory) && !w.directory->envelope.empty()) {
                auto repaired=w.directory;
                const bool ok=stageMenus(repaired,epoch);
                const auto now=mode::singlePlayer();
                if (now.id!=epoch.id || now.path!=epoch.path || now.stamp!=epoch.stamp ||
                    identify(loader)!=w.key || read<uint8_t>(loader,off::MetaGameLoader::ready.offset)!=1 ||
                    w.directory->receipt!=src::pass.published()) {
                    log("enum archive discarded changed world during menu repair");
                    SetLastError(result);
                    return;
                }
                if (!ok) log("region menu repair unavailable, keeping saved record");
                else if (repaired!=w.directory) {
                    w.directory=std::move(repaired);
                    log("region menu repair staged");
                }
            }
            w.frozen=freezeWorld(*w.directory);
            log(stageWorld(std::make_shared<World>(std::move(w))) ?
                "enum archive staged for session queue" : "enum archive discarded superseded world");
        } else log("enum archive rejected incomplete world");
    } catch (...) { log("enum archive staging failed"); }
    SetLastError(result);
}

__declspec(noinline) inline void Enqueue(void* job,void* desc,void* pair,uint8_t flag) {
    auto load=Scope::top ? Scope::top->loading : nullptr;
    if (!load || !job) return append(job,desc,pair,flag);
    const auto count=remaining(job);
    auto requested=native::RequestPair(pair);
    const bool origin=site(_ReturnAddress(),0x722b48,0x725e28);
    append(job,desc,pair,flag);
    auto result=GetLastError();
    auto& w=load->world;
    if (remaining(job)!=count) {
        auto tail=node(job,count);
        if (!origin || count!=w.queue.size() || remaining(job)!=count+1 || !tail ||
            tail.descriptor!=desc || tail.pair!=requested || (w.job && w.job!=job) ||
            read<void*>(w.key.manager,off::MetaGameManager::sessionJob.offset)!=job) load->invalid=true;
        else try {
            w.job=job;
            w.queue.push_back(tail);
        } catch (...) { load->invalid=true; }
    }
    SetLastError(result);
}

// Snapshot the admitted front under guard. A parallel or nested Execute
// may invalidate the candidate but never mutates the reader's own view.
struct ReadVisit {
    enum class Phase { Idle, Waiting, Restoring, Parsing, Inside, Left, Parsed, Done, Failed };
    inline static thread_local ReadVisit* top{};
    ReadVisit* outer=top;
    SessionRead::Mask mask;
    Phase phase{};
    World world;
    void* job{};
    bool fromPath{};
    SessionRead* reader{};
    const void* retained{};
    ReadVisit() { top=this; }
    ~ReadVisit() { top=outer; }
    void begin(const World& admitted,void* token) {
        auto& dir=admitted.directory;
        if (!dir || (!dir->regions && !dir->freeAreas) || !admitted.queue[admitted.index].pair) return;
        phase=Phase::Failed;
        try { world=admitted; }
        catch (const std::bad_alloc&) { return; }
        job=token;
        phase=Phase::Waiting;
    }
    bool currentJob() const {
        auto epoch=mode::singlePlayer();
        const void* activeJob{};
        return epoch.id && epoch.id==world.key.generation && epoch.stamp.meta>8 &&
            reinterpret_cast<const void*>(epoch.stamp.meta-8)==world.key.manager &&
            mode::scalar(epoch.stamp.meta-8,off::MetaGameManager::sessionJob.offset,activeJob) &&
            activeJob==job;
    }
    bool confirmed(const World& original,uint64_t receipt) const {
        return phase==Phase::Idle || (phase==Phase::Done && original.bound(world.key,receipt) &&
            original.directory==world.directory && original.index==world.index &&
            original.queue==world.queue && world.front(job));
    }
};

template<bool starting> __declspec(noinline) void Queue(void* job) {
    auto original=starting ? start : execute;
    auto error=GetLastError();
    ReadVisit visit;
    if (!enabled()) {
        SetLastError(error);
        return original(job);
    }
    std::shared_ptr<World> pending;
    {
        auto epoch=mode::singlePlayer();
        std::lock_guard lock(guard);
        if (candidate && candidate->job==job && candidate->key.generation==epoch.id) {
            if (candidate->enter(job,starting)) {
                pending=candidate;
                if constexpr (!starting) visit.begin(*pending,job);
            }
            else log("enum archive rejected session queue entry");
        }
    }
    SetLastError(error);
    original(job);
    auto result=GetLastError();
    if (pending) {
        const auto receipt=visit.phase==ReadVisit::Phase::Idle ? 0 : src::pass.published();
        const bool jobCurrent=visit.phase==ReadVisit::Phase::Idle || visit.currentJob();
        std::lock_guard lock(guard);
        if (candidate==pending && (!jobCurrent || !visit.confirmed(*pending,receipt))) {
            pending->reject();
            log("enum archive rejected unconfirmed session reader");
        } else if (candidate==pending && !pending->leave(job,starting))
            log("enum archive rejected session queue result");
    }
    SetLastError(result);
}

__declspec(noinline) inline void Loaded(void* loader) {
    if (!enabled() || !site(_ReturnAddress(),0xa85b15,0xa894b5)) return loaded(loader);
    auto error=GetLastError();
    auto pending=beginLoaded(identify(loader));
    SetLastError(error);
    loaded(loader);
    auto result=GetLastError();
    log(finishLoaded(pending,identify(loader)) ? "enum archive ready after queue consumption" :
        "enum archive skipped unconfirmed world");
    SetLastError(result);
}

// XML withdrawal may precede the outer save or its manager call. A
// previously confirmed SP world still owns its immutable snapshot until
// beginWorld retires it. Only export it for this exact selected pair.
inline bool exportBound(WorldKey key,const Lease& directory) {
    if (!directory) return false;
#ifdef NMB_FIXED_REGION_TRIAL
    if (fixedSessions(*directory)) {
        if (!enabled()) return false;
        std::lock_guard lock(guard);
        return active && active->directory==directory && active->matches(key,directory->receipt);
    }
#endif
    return stillActive(key,directory,directory->receipt);
}

__declspec(noinline) inline uint8_t WriteWorld(void* loader,void* request) {
    // Scope all exits, including pass-through writes from a nested caller.
    Scope::Mask mask;
    if (!enabled() || !site(_ReturnAddress(),0xa89e9b,0xa8d83b)) return write(loader,request);
    auto error=GetLastError();
    auto view=currentArchive();
    auto key=view.directory ? exporting(loader,view.key) : WorldKey{};
    const bool bound=key==view.key && exportBound(key,view.directory);
    if (!bound || !view.snapshot) {
        if (!bound) log("enum archive skipped unbound write");
        SetLastError(error);
        return write(loader,request);
    }
    using Policy=native::Writer::Policy;
    native::Writer writer(key,request,native::RequestPair(request),view.snapshot,
        view.directory->envelope.empty() && fixedSessions(*view.directory)?Policy::AllowMissing:Policy::RequireField);
    Saving saving{key,request,writer,view.directory,view.snapshot};
    Scope frame;
    frame.saving=&saving;
    SetLastError(error);
    const auto ok=write(loader,request);
    const auto result=GetLastError();
    const bool requireJoin=view.directory->regions || view.directory->freeAreas;
    log(ok && writer.completed() && (!requireJoin || saving.sessionsConfirmed)
        ? (view.snapshot->field==sd::FieldStatus::Missing ? "enum sessions joined without host field" :
           "enum archive emitted before children") : "enum archive write incomplete");
    SetLastError(result);
    return ok;
}

__declspec(noinline) inline void Manager(void* manager,void* db,void* context) {
    auto parent=Scope::top;
    if (!parent || !manager || !db || !context) return meta(manager,db,context);
    const auto pc=_ReturnAddress();
    const auto error=GetLastError();
    Scope frame;
    const auto operation=read<uint32_t>(context,off::SaveContext::mode.offset);
    if (auto load=parent->loading; load && site(pc,0xa899d5,0xa8d375)) {
        auto& w=load->world;
        auto key=identify(const_cast<void*>(w.key.loader));
        frame.db=db;
        try {
            if (load->seen || load->path!=mode::Path::Saved || operation!=7 ||
                key.generation!=w.key.generation || key.manager!=manager || w.key.manager!=manager)
                load->invalid=true;
            else {
                load->seen=true;
                w.key=key;
                auto input=native::ReadMeta(db,codec.lookup);
                w.directory=stageSelected(key,input);
                frame.directory=w.directory.get();
                if (!w.directory) load->invalid=true;
                else if (w.directory->opaque) log("enum archive mapping rejected, preserving original host bytes without routes");
                else log(input.status==sd::FieldStatus::Present ? "enum archive read host field" :
                    "enum archive read world without host field");
            }
        } catch (...) { load->invalid=true; }
    } else if (auto save=parent->saving; save && site(pc,0xa8a89f,0xa8e23f)) {
        auto key=exporting(const_cast<void*>(save->key.loader),save->key);
        frame.db=db;
        if (key.manager==manager && exportBound(key,save->directory) &&
            save->writer.enter(key,save->request,db,context) &&
            save->writer.writeBeforeChildren(key,save->request,db,context,codec.lookup,
                reinterpret_cast<native::BlobWriter>(image+0xb1840))) {
            frame.directory=save->directory.get();
            if (frame.directory->regions || frame.directory->freeAreas) frame.sessionContext=context;
        }
    }
    SetLastError(error);
    meta(manager,db,context);
    if (frame.sessionContext) {
        auto result=GetLastError();
        parent->saving->sessionsConfirmed=frame.phase==Scope::Phase::Joined && !frame.invalidRegion;
        frame.jobs.reset();
        SetLastError(result);
    }
}

__declspec(noinline) inline void Type(void* self,void* db,uint16_t* ordinal) {
    auto pc=_ReturnAddress();
    auto frame=Scope::top;
    if (!enabled() || !ordinal || !db) return type(self,db,ordinal);
    // Fixed IDs already use the native table, even outside a world scope.
    if (auto table=src::catalog.load(); table && table->fixed) return type(self,db,ordinal);
    const bool reading=read<uint8_t>(db,off::FileDb::reading.offset)!=0;
    if (!(reading ? site(pc,0xe1a197,0xe1db37) : site(pc,0xe1a1ce,0xe1db6e)))
        return type(self,db,ordinal);
    if (!frame || frame->db!=db) {
        if (*ordinal>=first && *ordinal!=UINT16_MAX) log("enum archive type outside manager");
        return type(self,db,ordinal);
    }
    if (reading) codec.decode(type,self,db,ordinal,frame->directory);
    else codec.encode(type,self,db,ordinal,frame->directory);
    auto result=GetLastError();
    if (*ordinal>=first && *ordinal!=UINT16_MAX) log(reading ? "enum archive type imported" : "enum archive type export requested");
    SetLastError(result);
}

struct Entry { size_t u,s; const char* bytes; HookSpec hook; };
template<class T>
inline Entry target(size_t u,size_t s,const char* bytes,const char* name,T detour,T& original) {
    return {u,s,bytes,{name,nullptr,reinterpret_cast<void*>(detour),reinterpret_cast<void**>(&original)}};
}
inline const Entry entries[]{
    target(0xa86fa0,0xa8a940,"\x48\x89\x4c\x24\x08\x55\x53\x56\x57\x41\x54\x41\x55\x41\x56\x41","enum.archive.finalize",Finalize,finalize),
    target(0xa8a060,0xa8da00,"\x48\x89\x54\x24\x10\x55\x53\x56\x57\x41\x54\x41\x55\x41\x56\x41","enum.archive.write",WriteWorld,write),
    target(0x35fe90,0x363180,"\x4c\x89\x44\x24\x18\x48\x89\x54\x24\x10\x48\x89\x4c\x24\x08\x55","enum.archive.meta",Manager,meta),
    target(0xe831b0,0xe86b50,"\x48\x89\x5c\x24\x18\x48\x89\x4c\x24\x08\x55\x56\x57\x41\x54\x41","enum.archive.type",Type,type),
    target(0x7298b0,0x72d170,"\x48\x89\x5c\x24\x08\x48\x89\x6c\x24\x20\x4c\x89\x44\x24\x18\x56","enum.archive.append",Enqueue,append),
    target(0x72e380,0x731c40,"\x48\x89\x5c\x24\x08\x55\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57","enum.archive.execute",Queue<false>,execute),
    target(0x72e0c0,0x731980,"\x40\x55\x53\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8d\xac","enum.archive.start",Queue<true>,start),
    target(0xa8d790,0xa91130,"\x40\x55\x53\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8d\xac","enum.archive.loaded",Loaded,loaded),
};
struct Check { size_t u,s; const char* bytes; };
inline constexpr Check helpers[]{
    // The integer codec at 99720 is checked with the optional Region session routes.
    {0x98f20,0x98f20,"\x48\x89\x5c\x24\x10\x48\x89\x74\x24\x18\x57\x48\x83\xec\x40\x48"},
    {0x99860,0x99860,"\x48\x89\x5c\x24\x08\x48\x89\x6c\x24\x10\x48\x89\x74\x24\x18\x57"},
    {0x98ec0,0x98ec0,"\x48\x89\x5c\x24\x10\x48\x89\x74\x24\x18\x57\x48\x83\xec\x20\x48"},
    {0x99350,0x99350,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x40\x48\x8b\xf9\x48\x8b\x59"},
    {0x9c440,0x9c440,"\x80\x79\x40\x00\x74\x1c\xff\x49\x78\x48\x8b\x81\x90\x00\x00\x00"},
    {0xb1840,0xb1840,"\x48\x89\x5c\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xec\x40\x49"},
    {0xb1f40,0xb1f40,"\x48\x89\x5c\x24\x08\x48\x89\x6c\x24\x10\x48\x89\x74\x24\x18\x48"},
};
inline constexpr size_t calls[][3]{
    {0xa8d237,0xa90bd7,0},{0xa89e96,0xa8d836,1},{0xe1a192,0xe1db32,3},
    {0xe1a1c9,0xe1db69,3},{0x722b43,0x725e23,4},{0xa85b10,0xa894b0,7}
};
inline bool verified(Byte* base,bool s) {
    if (!base) return false;
    auto match=[&](auto& list) {
        for (auto& entry:list) {
            Byte bytes[16]{};
            if (!unique_types::read(base+(s?entry.s:entry.u),bytes,16) || std::memcmp(bytes,entry.bytes,16)) return false;
        }
        return true;
    };
    if (!match(entries) || !match(helpers)) return false;
    for (auto& call:calls) {
        auto& e=entries[call[2]];
        if (!src::direct(base,static_cast<unsigned>(call[s]),static_cast<unsigned>(s?e.s:e.u))) return false;
    }
    void* fn{};
    if (!unique_types::read(base+(s?0x50bcf80:0x50b98f0)+0xa8,&fn,sizeof fn) ||
        fn!=base+(s?0x363180:0x35fe90)) return false;
    for (auto at:{s?0xa8d36f:0xa899cf,s?0xa8e239:0xa8a899}) {
        Byte bytes[6]{};
        if (!unique_types::read(base+at,bytes,6) || std::memcmp(bytes,"\xff\x90\xa8\0\0\0",6)) return false;
    }
    return true;
}
template<class R> inline void reserve(R& reserved,Byte* base,bool s) {
    for (auto& e:entries) reserved.reserve(base+(s?e.s:e.u));
    for (auto& e:helpers) reserved.reserve(base+(s?e.s:e.u));
    for (auto& c:calls) reserved.reserve(base+c[s],0,5);
    for (auto at:{s?0xa8d36f:0xa899cf,s?0xa8e239:0xa8a899}) reserved.reserve(base+at,0,6);
}
inline bool prepare(const char*,bool s,Byte* base) {
    if (!verified(base,s)) return false;
    HookRegistry registry;
    if (!mode::Prepare({base,s ? 0x1a055000u : 0x1a057000u},s,registry)) return false;
    for (auto& entry:entries) {
        auto spec=entry.hook;
        spec.target=base+(s?entry.s:entry.u);
        if (!registry.require(spec)) return false;
    }
    image=base;
    steam=s;
    codec={reinterpret_cast<native::Lookup>(base+0xb1f40),
        reinterpret_cast<decltype(codec.begin)>(base+0x98f20),reinterpret_cast<decltype(codec.field)>(base+0x99860),
        reinterpret_cast<decltype(codec.end)>(base+0x98ec0),reinterpret_cast<decltype(codec.open)>(base+0x99350),
        reinterpret_cast<decltype(codec.pop)>(base+0x9c440)};
    specs=registry.hooks();
    return true;
}
inline bool prepareFixed(const char* id,bool s,Byte* base) {
    if (!prepare(id,s,base)) return false;
    // The native UniqueType codec already round-trips the fixed IDs.
    return std::erase_if(specs,[](const auto& spec) {
        return !std::strcmp(spec.id,"enum.archive.type");
    })==1;
}
inline std::span<const HookSpec> hooks(const char*) noexcept { return specs; }
} // namespace nmb::enum_archive::live
