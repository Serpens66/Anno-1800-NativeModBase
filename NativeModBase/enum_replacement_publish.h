#pragma once
#include "enum_cache_scheduler.h"
#include "layouts/offsets.h"
#include "region_replacement_owners.h"
#include "item_allocation_hook_check.h"
#include <cerrno>
#include <charconv>
#include <cstdlib>

namespace nmb::enum_sources::replacement_hooks {
using Guard=item_allocation::HookCheck;
using Phase=Guard::Phase;
using Owners=region::replacements::Owners;
inline Owners owners;
inline void (*publishNative)(){};
inline Byte* (*initialize)(Byte*,Byte*){};
inline void (*destroy)(Byte*){};

using Original=region::replacements::Original;
using Config=region::replacements::Configuration;
using Pass=region::RewardPass;
inline Byte* (*cloneNative)(Byte*,Byte*){};

struct Storage {
    uintptr_t first,last,limit;
    static_assert(anno1800::game::RegionGlobalConfig::guidGroupEnd.offset==
                  anno1800::game::RegionGlobalConfig::guidGroupBegin.offset+8);
    static_assert(anno1800::game::RegionGlobalConfigClone::guidGroupLimit.offset==
                  anno1800::game::RegionGlobalConfig::guidGroupEnd.offset+8);
    bool valid(size_t count) const noexcept {
        return (!limit || first) && first%alignof(Original)==0 && first<=last && last<=limit &&
               (limit-first)%sizeof(Original)==0 && (last-first)%sizeof(Original)==0 &&
               (last-first)/sizeof(Original)==count;
    }
    bool copy(std::vector<Original>& out) const noexcept {
        return valid(out.size()) && (out.empty() ||
            read(reinterpret_cast<const void*>(first),out.data(),last-first));
    }
};
static_assert(sizeof(Storage)==24);
inline Pass::Ticket producer() {
    auto loader=scheduler::propertyOwner();
    auto ticket=loader?Pass::Dispatch::producer(*loader):Pass::Ticket{};
    return ticket && Pass::Load::regions(loader)==&ticket->regions()?ticket:Pass::Ticket{};
}
// Claim storage at constructor entry. A nested destruction or newer
// initialization must win even if it happens before Clone returns.
struct CloneFrame {
    inline static thread_local CloneFrame* top{};
    Pass::Ticket ticket;
    Owners::Write write;
    CloneFrame* previous;
    explicit CloneFrame(Pass::Ticket t):ticket(std::move(t)),previous(std::exchange(top,this)) {}
    CloneFrame(const CloneFrame&)=delete;
    ~CloneFrame(){top=previous;}
};
inline bool inherit(const Owners::Write& write,Byte* obj,Byte* dest,Byte* asset,const Pass::Ticket& ticket,
                    const std::shared_ptr<const Config>& source) noexcept {
    if (!source || !dest || !obj || obj==dest || !ticket || ticket!=producer()) return false;
    Config::Identity id{ticket,dest};
    if (!owners.pending(write,id)) return false;
    auto count=source->rowCount({ticket,obj});
    constexpr auto offset=anno1800::game::RegionGlobalConfig::guidGroupBegin.offset;
    Storage a{},b{};
    Byte* owner{};
    if (!count || !read(dest+anno1800::game::RegionGlobalConfigClone::asset.offset,&owner,sizeof owner) ||
        owner!=asset || !read(obj+offset,&a,sizeof a) || !read(dest+offset,&b,sizeof b) ||
        !a.valid(*count) || !b.valid(*count) || (a.first<b.limit && b.first<a.limit)) return false;
    try {
        std::vector<Original> from(*count),to(*count);
        if (!a.copy(from) || !b.copy(to)) return false;
        return write->draft.copied(id,to,*source,obj,from) &&
               ticket==producer() && owners.complete(write,to,source);
    } catch (...) {return false;}
}
inline Byte* Clone(Byte* obj,Byte* asset) {
    auto error=GetLastError();
    Byte* dest;
    {
        auto ticket=producer();
        auto source=ticket?owners.find({ticket,obj}):std::shared_ptr<const Config>{};
        CloneFrame frame(source?ticket:Pass::Ticket{});
        SetLastError(error);
        dest=cloneNative(obj,asset);
        error=GetLastError();
        if (source) inherit(frame.write,obj,dest,asset,ticket,source);
    }
    SetLastError(error);
    return dest;
}

__declspec(noinline) inline Byte* Initialize(Byte* property,Byte* asset) {
    auto error=GetLastError();
    if (scheduler::propertyOwner()) {
        auto frame=CloneFrame::top;
        if (frame && frame->ticket && _ReturnAddress()==scheduler::base+(scheduler::steam?0x225e8aa:0x225aefa) &&
            frame->ticket==producer())
            frame->write=owners.begin({frame->ticket,property});
        else owners.erase(property);
    }
    SetLastError(error);
    return initialize(property,asset);
}
inline void Destroy(Byte* property) {
    auto error=GetLastError();
    if (scheduler::propertyOwner()) owners.erase(property);
    SetLastError(error);
    destroy(property);
}

// Read the three adjacent global cells independently. The publisher
// writes the property before it even requests the companion asset.
inline Owners::Sample sample(unsigned caller=0) {
    auto passOwner=scheduler::propertyOwner();
    if (!passOwner) return {};
    auto base=scheduler::base;
    auto cache=scheduler::field<Byte*>(base,scheduler::steam?0x62da320:0x62d5050);
    auto state=scheduler::sample(cache);
    auto ticket=caller?passOwner->publicationTicket(caller,state):passOwner->lookupTicket();
    if (!ticket || (!caller && !passOwner->pin(ticket,state))) return {};
    auto property=scheduler::field<void*>(base,scheduler::steam?0x62da328:0x62d5058);
    auto companion=scheduler::field<void*>(base,scheduler::steam?0x62da338:0x62d5068);
    return {{std::move(ticket),property},state.registry,companion};
}
__declspec(noinline) inline void Publish() {
    auto error=GetLastError();
    if (!scheduler::propertyOwner()) {
        SetLastError(error);
        return publishNative();
    }
    const auto caller=scheduler::steam?0x2047521u:0x2043b71u;
    const bool scenario=_ReturnAddress()==scheduler::base+caller;
    // Other publishers must withdraw old values, even when both
    // addresses are reused. Only the audited final job can republish.
    owners.publish([&]{return scenario?sample(caller):Owners::Sample{};},[&]{
        SetLastError(error);
        publishNative();
        error=GetLastError();
    });
    SetLastError(error);
}

using Capture=region::replacements::RowCapture;
using Columns=region::replacements::XmlColumns;
using Expanded=region::replacements::Expanded;
inline void (*rowNative)(Original*,Byte*,const Original*){};
inline Columns xmlColumns() noexcept {
    return {reinterpret_cast<decltype(Columns::enter)>(scheduler::base+0x8c250),
            reinterpret_cast<decltype(Columns::number)>(scheduler::base+0x90840),
            [](const Original* from,Original& to) noexcept {return Guard::read(from,&to,sizeof to);}};
}

inline void (*defaultsNative)(Byte*){};

// The native default row is shared. An unrecognized refresh can replace
// it even if the eight stock cells remain identical. Retire on entry and
// reject both sides of any overlap, including nested reads.
class Defaults {
    std::mutex mutex_;
    unsigned writers_{};
    uint64_t revision_{};
    std::weak_ptr<region::RewardCatalog> ticket_;
    Expanded values_{};
    static bool matches(const Expanded& values) noexcept {
        Original row{};
        return read(scheduler::base+(scheduler::steam?0x6429ce0:0x6424ab0),&row,sizeof row) &&
            !memcmp(row.data(),values.data(),sizeof row);
    }
public:
    struct Snapshot {
        Expanded values;
        uint64_t revision;
    };
    class Refresh {
        Defaults& owner_;
        uint64_t revision_;
    public:
        explicit Refresh(Defaults& owner):owner_(owner) {
            std::lock_guard lock(owner_.mutex_);
            owner_.ticket_.reset();
            revision_=++owner_.revision_;
            if (++owner_.writers_!=1) revision_=0;
        }
        Refresh(const Refresh&)=delete;
        ~Refresh() {
            std::lock_guard lock(owner_.mutex_);
            --owner_.writers_;
        }
        void finish(const Pass::Ticket& ticket,const std::optional<Expanded>& value) {
            if (!ticket || !value || ticket!=producer()) return;
            std::lock_guard lock(owner_.mutex_);
            if (!revision_ || revision_!=owner_.revision_ || owner_.writers_!=1 || !matches(*value)) return;
            owner_.values_=*value;
            owner_.ticket_=ticket;
        }
    };
    std::optional<Snapshot> snapshot() {
        auto ticket=producer();
        std::lock_guard lock(mutex_);
        if (!ticket || writers_ || ticket_.lock()!=ticket || !matches(values_)) return {};
        return Snapshot{values_,revision_};
    }
    bool current(const Snapshot& snapshot) {
        auto live=this->snapshot();
        return live && live->revision==snapshot.revision && live->values==snapshot.values;
    }
};
inline Defaults defaultsStore;
// A property owns its capture until the synchronous XML call returns.
// A null owner marks the separate default refresh. A null capture for
// a property still shadows the outer reader during vanilla-only loads.
class RowScope {
    inline static thread_local RowScope* top_{};
    Pass::Ticket ticket_=producer();
    Byte *reader_,*owner_;
    Capture* capture_;
    RowScope* previous_;
    bool failed_{},busy_{};
    uintptr_t first_{};
    bool moved_{};
    size_t seen_{};
    std::optional<Expanded> defaults_;
    std::optional<Defaults::Snapshot> inherited_;
    void reject() noexcept {
        failed_=true;
        if (capture_) capture_->discard();
    }
    bool current() const noexcept {
        return !failed_ && top_==this && ticket_ && ticket_==producer();
    }
    void accept(Original* target,Byte* reader,const Original* source,bool defaults) {
        if (!current() || reader!=reader_ || defaults!=(!owner_)) {reject();return;}
        if (defaults) {
            uint32_t scalar{};
            Original stock{};
            auto cell=scheduler::base+(scheduler::steam?0x6429cd4:0x6424aa4);
            if (source || seen_++ || reinterpret_cast<Byte*>(target)!=cell+12 ||
                !read(cell,&scalar,sizeof scalar) || !read(target,&stock,sizeof stock)) {reject();return;}
            defaults_=xmlColumns().read(ticket_->regions(),reader,stock,nullptr,nullptr,scalar);
            if (!defaults_ || !current()) reject();
            return;
        }
        Storage storage{};
        if (!read(owner_+anno1800::game::RegionGlobalConfig::guidGroupBegin.offset,&storage,sizeof storage) ||
            !storage.valid(++seen_) || storage.last-sizeof(Original)!=reinterpret_cast<uintptr_t>(target)) {
            reject();
            return;
        }
        if (first_ && first_!=storage.first) moved_=true;
        first_=storage.first;
        auto names=[&] {return current()?&ticket_->regions():nullptr;};
        if (capture_ && !capture_->append(names,reader,
            {reinterpret_cast<const Original*>(first_),seen_},target,source)) reject();
    }
public:
    explicit RowScope(Byte* reader,Byte* owner=nullptr,Capture* capture=nullptr)
        :reader_(reader),owner_(owner),capture_(capture),previous_(std::exchange(top_,this)) {
        if (!reader_ || !ticket_) {reject();return;}
        if (capture_) {
            inherited_=defaultsStore.snapshot();
            auto cell=scheduler::base+(scheduler::steam?0x6429ce0:0x6424ab0);
            if (!inherited_ || !capture_->belongsTo(owner_,&ticket_->regions(),cell,inherited_->values)) reject();
        }
    }
    RowScope(const RowScope&)=delete;
    ~RowScope(){top_=previous_;}
    bool valid() noexcept {
        if (busy_ || !current() || (inherited_ && !defaultsStore.current(*inherited_))) reject();
        return !failed_;
    }
    size_t seen() const noexcept {return seen_;}
    bool moved() const noexcept {return moved_;}
    std::optional<Expanded> defaults() noexcept {
        return valid() && !owner_ && seen_==1?defaults_:std::nullopt;
    }
    __declspec(noinline) static void Read(Original* target,Byte* reader,const Original* source) {
        auto pc=_ReturnAddress();
        auto scope=top_;
        if (!scope) return rowNative(target,reader,source);
        if (scope->busy_) {
            scope->reject();
            return rowNative(target,reader,source);
        }
        scope->busy_=true;
        rowNative(target,reader,source);
        auto error=GetLastError();
        bool defaults=pc==scheduler::base+(scheduler::steam?0x225a876:0x2256ec6);
        if (!defaults && pc!=scheduler::base+(scheduler::steam?0x225d9fe:0x225a04e)) scope->reject();
        else scope->accept(target,reader,source,defaults);
        scope->busy_=false;
        SetLastError(error);
    }
};

__declspec(noinline) inline void ReadDefaults(Byte* reader) {
    auto error=GetLastError();
    {
        Defaults::Refresh write(defaultsStore);
        auto ticket=producer();
        auto caller=scheduler::base+(scheduler::steam?0x1ff7105:0x1ff3755);
        bool eligible=ticket && _ReturnAddress()==caller &&
            Pass::Load::initialRegistry(scheduler::propertyOwner());
        // Mask a surrounding property even for foreign calls. Never
        // ask the XML reader for extra columns outside the audited path.
        RowScope scope(eligible?reader:nullptr);
        SetLastError(error);
        defaultsNative(reader);
        error=GetLastError();
        if (eligible) write.finish(ticket,scope.defaults());
    }
    SetLastError(error);
}

inline Byte (*propertyNative)(Byte*,Byte*){};
inline Byte* (*ancestorNative)(Byte*){};

// The real reset and reader each ask for the ancestor. Observe both
// results without calling the resolver a third time or imitating it.
class PropertyRead {
    inline static thread_local PropertyRead* top_{};
    // Track overlapping ownership across dispatch threads without allocating
    // an entry on the native call path. The lock never spans an engine call.
    inline static std::mutex readers_;
    inline static PropertyRead* head_{};
    PropertyRead* next_{};
    static constexpr auto offset=anno1800::game::RegionGlobalConfig::guidGroupBegin.offset;
    Byte *object_,*reader_,*parent_{};
    Pass::Ticket ticket_=producer();
    Owners::Write write_;
    std::optional<Defaults::Snapshot> defaults_;
    std::shared_ptr<const Config> source_;
    std::shared_ptr<const std::vector<Expanded>> inherited_;
    Storage original_{};
    std::vector<Original> parentRows_;
    bool present_{};
    unsigned stage_{};
    // Mask an outer capture before reset, even for an ineligible read.
    RowScope mask_{nullptr};
    std::optional<Capture> capture_;
    std::optional<RowScope> scope_;
    PropertyRead* previous_;

    bool valid() const noexcept {
        return ticket_ && ticket_==producer() && defaults_ && defaultsStore.current(*defaults_) &&
               owners.pending(write_,{ticket_,object_});
    }
    bool checkParent() {
        if (!parent_) return true;
        Storage now{};
        if (!source_ || !inherited_ || owners.find({ticket_,parent_})!=source_ ||
            !read(parent_+offset,&now,sizeof now) || memcmp(&now,&original_,sizeof now) ||
            !now.copy(parentRows_)) return false;
        for (size_t j=0;j<parentRows_.size();++j)
            if (memcmp(parentRows_[j].data(),(*inherited_)[j].data(),sizeof(Original))) return false;
        return true;
    }
    void observe(Byte* property,Byte* parent,const void* caller) {
        if (!valid() || object_!=property || parent==property) return;
        auto base=scheduler::base;
        if (stage_==0 && caller==base+(scheduler::steam?0x225b080:0x22576d0)) {
            parent_=parent;
            if (parent) {
                source_=owners.find({ticket_,parent});
                if (!source_) return;
                inherited_=source_->inheritedRows({ticket_,parent});
                if (!inherited_ || !read(parent+offset,&original_,sizeof original_) ||
                    !original_.valid(inherited_->size())) return;
                try {parentRows_.resize(inherited_->size());} catch (...) {return;}
                if (!checkParent()) return;
            }
            stage_=1;
            return;
        }
        if (stage_!=1 || parent_!=parent || caller!=base+(scheduler::steam?0x225bb2c:0x225817c) ||
            !checkParent()) {stage_=3;return;}
        auto fallback=reinterpret_cast<const Original*>(base+(scheduler::steam?0x6429ce0:0x6424ab0));
        std::span<const Expanded> extra;
        if (inherited_) extra=*inherited_;
        // Use the real vector address for InheritedIndex identity. A
        // temporary copy would conflate equal stock rows with different extras.
        region::replacements::Inheritance from{*fallback,defaults_->values,
            {reinterpret_cast<const Original*>(original_.first),parentRows_.size()},extra};
        capture_.emplace(object_,&ticket_->regions(),from,xmlColumns());
        scope_.emplace(reader_,object_,&*capture_);
        stage_=2;
    }
    void finish() {
        if (stage_!=2 || !valid() || !scope_->valid() || !checkParent()) return;
        size_t count=present_?scope_->seen():parentRows_.size();
        Storage result{};
        if ((!present_ && scope_->seen()) || !read(object_+offset,&result,sizeof result) ||
            !result.valid(count) || (result.first<original_.limit && original_.first<result.limit)) return;
        std::vector<Original> rows;
        try {rows.resize(count);} catch (...) {return;}
        if (!result.copy(rows)) return;
        Config::Identity id{ticket_,object_};
        auto boundNames=[&]{return valid()?&ticket_->regions():nullptr;};
        auto& draft=write_->draft;
        bool ok=!present_ && source_?draft.copied(id,rows,*source_,parent_,parentRows_):
            draft.finish(id,*capture_,boundNames,rows);
        if (ok && valid() && checkParent()) owners.complete(write_,rows,source_);
    }
public:
    PropertyRead(Byte* property,Byte* xml)
        :object_(property),reader_(xml),previous_(top_) {
        // A recursive read can return before the outer native writer
        // finishes mutating this very same vector. Neither result is final.
        {
            std::lock_guard lock(readers_);
            top_=this;
            next_=std::exchange(head_,this);
            for (auto frame=next_;frame;frame=frame->next_) {
                if (frame->object_!=object_) continue;
                owners.erase(object_);
                return;
            }
            write_=owners.begin({ticket_,object_});
        }
    }
private:
    // The frame must already have a destructor before any native call.
    void prepare() {
        if (!write_ || !reader_) return;
        defaults_=defaultsStore.snapshot();
        if (!defaults_) return;
        auto has=reinterpret_cast<Byte(*)(Byte*,const char*)>(scheduler::base+0x8cbc0);
        present_=has(reader_,"GUIDRegionReplacements")!=0;
    }
public:
    PropertyRead(const PropertyRead&)=delete;
    ~PropertyRead(){
        top_=previous_;
        std::lock_guard lock(readers_);
        auto link=&head_;
        while (*link!=this) link=&(*link)->next_;
        *link=next_;
    }
    __declspec(noinline) static Byte* Ancestor(Byte* property) {
        auto result=ancestorNative(property);
        auto error=GetLastError();
        if (top_) top_->observe(property,result,_ReturnAddress());
        SetLastError(error);
        return result;
    }
    static Byte Read(Byte* property,Byte* xml) {
        auto error=GetLastError();
        Byte result;
        {
            PropertyRead frame(property,xml);
            frame.prepare();
            SetLastError(error);
            result=propertyNative(property,xml);
            error=GetLastError();
            if (result) frame.finish();
        }
        SetLastError(error);
        return result;
    }
};

inline unsigned (*directNative)(unsigned,uint16_t){};
inline unsigned (*sessionNative)(unsigned){};
inline Owners::Sample currentSelection(){return sample();}
// Publication precedes the final job increment and cache build. Keep
// stock queries available throughout that interval and during dispatch.
inline bool available(){return owners.published() && currentSelection().id.ticket;}

// Even a valid extended ordinal can read into the next native row.
// Never send one through the original eight-column scan.
inline unsigned Direct(unsigned id,uint16_t ordinal) {
    auto error=GetLastError();
    if (!available()) {
        SetLastError(error);
        return ordinal<8?directNative(id,ordinal):0;
    }
    auto result=owners.select(currentSelection,id,ordinal);
    SetLastError(error);
    return result.value_or(0);
}
inline unsigned Session(unsigned id) {
    using Resolve=region::replacements::SessionOrdinal;
    auto error=GetLastError();
    const bool bound=available();
    auto base=scheduler::base;
    auto steam=scheduler::steam;
    auto registry=[&]{return scheduler::field<Byte*>(base,unique_types::layout(steam).registry);};
    Resolve resolver{reinterpret_cast<decltype(Resolve::manager)>(base+(steam?0xea2a0:0xe9320)),
                     reinterpret_cast<decltype(Resolve::regionGuid)>(base+(steam?0x894470:0x890b20)),
                     registry(),reinterpret_cast<decltype(Resolve::property)>(base+(steam?0x2026190:0x20227e0))};
    bool valid=true;
    auto resolve=[&]{
        SetLastError(error);
        auto ordinal=resolver.checked([&]{
            error=GetLastError();
            valid=registry()==resolver.registry && available()==bound &&
                  (!bound || currentSelection().registry==resolver.registry);
            SetLastError(error);
            return valid;
        });
        error=GetLastError();
        return ordinal;
    };
    if (bound) {
        auto result=owners.selectSession(currentSelection,id,resolve);
        SetLastError(error);
        return valid?result.value_or(0):0;
    }
    // Before publication resolve once, then use only the bounded stock
    // path. Replaying the session getter could return a different column.
    auto ordinal=resolve();
    SetLastError(error);
    if (!valid) return 0;
    if (!ordinal) return id;
    return *ordinal<8?directNative(id,*ordinal):0;
}

using Insert=Byte*(*)(Byte*,Byte*,const unsigned*);
inline void (*buildNative)(Byte*){};
inline void (*clearNative)(Byte*){};

// Missing dependencies return before the clear. Only accept the call
// made by this builder for its own table, including on nested builds.
struct BuildScope {
    inline static thread_local BuildScope* current{};
    BuildScope* previous;
    Byte* table;
    bool cleared{};
    explicit BuildScope(Byte* map):previous(current),table(map) {current=this;}
    ~BuildScope(){current=previous;}
};
__declspec(noinline) inline void Clear(Byte* table) {
    auto scope=BuildScope::current;
    if (scope && scope->table==table &&
        _ReturnAddress()==scheduler::base+(scheduler::steam?0xf722ecd:0x6d47cd4))
        scope->cleared=true;
    clearNative(table);
}
inline void Build(Byte* owner) {
    auto error=GetLastError();
    auto table=owner+0x38;
    auto index=reinterpret_cast<Insert>(scheduler::base+(scheduler::steam?0x9ebd60:0x9e8410));
    auto insert=reinterpret_cast<Insert>(scheduler::base+(scheduler::steam?0x148770:0x1477f0));
    owners.derive(currentSelection,[&]{
        BuildScope scope(table);
        SetLastError(error);
        buildNative(owner);
        error=GetLastError();
        return scope.cleared;
    },[](const auto& groups,auto emit){groups.memberships(true,emit);},
    [&](unsigned key,unsigned id,const auto& valid){
        alignas(16) Byte result[16]{},member[16]{};
        if (index(table,result,&key)!=result || !valid()) return false;
        auto node=scheduler::field<Byte*>(result,0);
        return node && insert(node+24,member,&id)==member;
    });
    SetLastError(error);
}

inline void (*textNative)(Byte**,const char*,Byte*){};

// Vanilla formats a signed DWORD. All such keys fit inline.
struct TextKey {
    char bytes[16]{};
    size_t length{},capacity{15};
    explicit TextKey(unsigned id) {
        auto result=std::to_chars(bytes,bytes+15,static_cast<int32_t>(id));
        length=result.ptr-bytes;
    }
};
static_assert(sizeof(TextKey)==32);

// The caller still owns both strings here. Borrow the original label
// for the extra assignments before the caller handles the stock columns.
__declspec(noinline) inline void Text(Byte** owner,const char* key,Byte* label) {
    if (_ReturnAddress()!=scheduler::base+(scheduler::steam?0x766bde:0x76331e) || !owners.published())
        return textNative(owner,key,label);
    auto error=GetLastError();
    auto saved=errno;
    unsigned source{};
    owners.derive(currentSelection,[&]{
        errno=saved;
        SetLastError(error);
        textNative(owner,key,label);
        error=GetLastError();
        saved=errno;
        // Match the caller's signed 32-bit conversion, including prefix
        // acceptance and rejection of an out-of-range key.
        auto data=reinterpret_cast<const Byte*>(key);
        if (!scheduler::field<size_t>(data,16)) return false;
        auto raw=scheduler::field<size_t>(data,24)<16?key:scheduler::field<const char*>(data,0);
        if (!raw) return false;
        char* end{};
        errno=0;
        source=static_cast<unsigned>(std::strtol(raw,&end,10));
        return end!=raw && !errno && source;
    },[&](const auto& groups,auto emit){groups.textTargets(source,true,emit);},
    [&](unsigned id){
        TextKey dest(id);
        textNative(owner,reinterpret_cast<const char*>(&dest),label);
        return true;
    });
    errno=saved;
    SetLastError(error);
}

class Group {
    std::array<HookSpec,13> hooks_{};
    std::array<HookSpec,9> rowDependencies_{};
    const char* ancestorHash_{};
    const char* resetHash_{};
    const char* rowBodyHash_{};
    // The row entry consists of JMP rel32. MinHook emits an absolute
    // jump to its destination, with no copied bytes or fall-through.
    bool verifyJump(const HookRegistry& registry,Phase phase,size_t index) const noexcept {
        auto& spec=hooks_[index];
        auto entry=static_cast<Byte*>(spec.target);
        auto body=static_cast<Byte*>(rowDependencies_[index==4?0:2].target);
        for (auto& site:rowDependencies_) {
            auto r=*guarded_range(site);
            auto overlaps=[&](HookRange x){return x.begin<r.end && r.begin<x.end;};
            for (auto& h:registry.hooks()) if (overlaps(*guarded_range(h))) return false;
            bool reserved=false;
            for (auto x:registry.reservations()) if (overlaps(x)) {
                if (reserved || r.begin!=x.begin || r.end!=x.end) return false;
                reserved=true;
            }
            if (reserved!=(phase!=Phase::Original)) return false;
        }
        Byte code[0xa88];
        auto original=[&](size_t i,const char* hash){
            auto& site=rowDependencies_[i];
            return Guard::verify(site,code,site.guarded_after,hash,Phase::Original);
        };
        if (index==4 && !original(0,rowBodyHash_)) return false;
        if (index==7 && (!original(2,ancestorHash_) || !original(3,resetHash_) ||
            !original(4,"e9a63df314b1d09112181ebe5ea6c23327faca49a7600ca8a2e65372f7accbc9"))) return false;
        auto branch=[](Byte* at,Byte opcode,const void* to) {
            Byte bytes[5];
            int32_t displacement{};
            if (!Guard::read(at,bytes,5) || bytes[0]!=opcode) return false;
            memcpy(&displacement,bytes+1,4);
            return reinterpret_cast<uintptr_t>(at)+5+displacement==reinterpret_cast<uintptr_t>(to);
        };
        // Both row calls and both ancestor calls are covered by the
        // hashes of the complete readers and reset routine.
        if (!branch(static_cast<Byte*>(rowDependencies_[1].target),0xe8,hooks_[5].target)) return false;
        if (index==4 && (!branch(static_cast<Byte*>(rowDependencies_[5].target),0xe9,hooks_[10].target) ||
            !original(6,indexHash_) || !original(7,insertHash_) || !original(8,textCallerHash_))) return false;
        if (phase!=Phase::Enabled && !branch(entry,0xe9,body)) return false;
        if (phase==Phase::Original) return true;
        HookPatch patch{spec};
        if (!NmbMinHookGetPatch(entry,&patch.address,patch.expected.data(),patch.expected.size(),&patch.size) ||
            patch.address!=entry || patch.size!=5 || patch.expected[0]!=0xe9 ||
            !Guard::jump(static_cast<const Byte*>(*spec.original),body)) return false;
        int32_t displacement{};
        memcpy(&displacement,patch.expected.data()+1,4);
        auto relay=reinterpret_cast<uintptr_t>(entry)+5+displacement;
        return Guard::jump(reinterpret_cast<const Byte*>(relay),spec.detour) &&
               (phase!=Phase::Enabled || (Guard::read(entry,code,5) && !memcmp(code,patch.expected.data(),5)));
    }
    HookSpec completion_{};
    const char* hashes_[13]{};
    const char* textCallerHash_{};
    const char* indexHash_{};
    const char* insertHash_{};
public:
    Group(Byte* imageBase,bool steam) {
        auto add=[&](size_t i,const char* id,unsigned rva,size_t length,auto fn,auto& slot,
                     const char* u,const char* s) {
            hooks_[i]={id,imageBase+rva,reinterpret_cast<void*>(fn),reinterpret_cast<void**>(&slot),0,length};
            hashes_[i]=steam?s:u;
        };
        add(0,"enum.replacements.publish",steam?0x2046d20:0x2043370,0x91,Publish,publishNative,
            "c310be126639425162008e36c7d2c8716ec3cffd5def6959d019c6636fc4d6ce",
            "418d3c72780281ec97114f7495cdb5295aa30f84b0b28b0e744f8d06928efc5a");
        add(1,"enum.replacements.initialize",steam?0x225ac70:0x22572c0,0x215,Initialize,initialize,
            "ea05d25712f4590ad4b075bd6dc4b51eaf29ab6916b7ceba5d69706502d7b2ec",
            "e61fa0c6b97f03abe9c934941b6596f003ad1749fcf6e1fcbd4dfa97bd0a7f5d");
        add(2,"enum.replacements.destroy",steam?0x225aed0:0x2257520,0x184,Destroy,destroy,
            "287095d12552c781a939d1d3deb40d9b6114a2f3edcb6affe731ba6da692417a",
            "12c0a27518a087be972ab63f628b44c4dccbc2c1e6937111781950afd51d1edd");
        add(3,"enum.replacements.clone",steam?0x225e880:0x225aed0,0x46,Clone,cloneNative,
            "835c877a1f443b54df2b65c7fda1a02b697fe38d57d2b82e4252d8f316bea8cd",
            "266c05cb05f6b8ca24abe3b512c74719e87b85a3564910da8d489abeeaf540bf");
        hooks_[4]={"enum.replacements.row",imageBase+(steam?0x2259540:0x2255b90),
            reinterpret_cast<void*>(RowScope::Read),reinterpret_cast<void**>(&rowNative),0,5};
        add(5,"enum.replacements.defaults",steam?0x225a310:0x2256960,0x952,ReadDefaults,defaultsNative,
            "59c38eb3088f20445ae7b27a0a2a2093a13510080a11f42f4c3b960345b9403e",
            "f628023ea8dc6f1f8849393012e83e48aeff2035f8008bb8ccec8d9573ca6e1e");
        rowDependencies_[0]={"enum.replacements.row.body",imageBase+(steam?0x18302e50:0x76484c0),nullptr,nullptr,0,0x2d};
        rowDependencies_[1]={"enum.replacements.defaults.caller",imageBase+(steam?0x1ff7100:0x1ff3750),nullptr,nullptr,0,5};
        add(6,"enum.replacements.property",steam?0x225baf0:0x2258140,0x2d05,PropertyRead::Read,propertyNative,
            "732bba01aab6685f4298eab3dfe3dfea1349b4112ff7ac3ff431259efe89c66f",
            "3924fb034c83ce3220b83820454e506cf6610a049039131f3e1cbbc61b4260ca");
        hooks_[7]={"enum.replacements.ancestor",imageBase+(steam?0x225e800:0x225ae50),
            reinterpret_cast<void*>(PropertyRead::Ancestor),reinterpret_cast<void**>(&ancestorNative),0,5};
        add(8,"enum.replacements.direct",steam?0x203da70:0x203a0c0,0x55,Direct,directNative,
            "a2a8e7391d60bc1752447a30f8fcc04b018f42efde1f7b06f9696671b4798be3",
            "759b23b613c3b35a4f2afb5106db2dbb98363566378cf4f5930a0457c1d4195d");
        add(9,"enum.replacements.session",steam?0xb27fe0:0xb24640,0xb2,Session,sessionNative,
            "e1c149c14a54d4244893308e3dfc459b80e61681436ec89225dabc4ceb746b4a",
            "747620fa942f493089b795463de560cb9ddfd97ec3872404bbc4b5b8148bcbb2");
        rowDependencies_[2]={"enum.replacements.ancestor.body",imageBase+(steam?0x18303090:0x7648760),
            nullptr,nullptr,0,steam?0x89u:0x84u};
        rowDependencies_[3]={"enum.replacements.reset",imageBase+(steam?0x225b060:0x22576b0),nullptr,nullptr,0,0xa88};
        rowDependencies_[4]={"enum.replacements.presence",imageBase+0x8cbc0,nullptr,nullptr,0,0x95};
        ancestorHash_=steam?"5ac9c4ef1c311ca625af405c7ed9ca65e21b86848bc7bc93c6f9826cbf72928a":
                            "a61f158f4344950d56ac5b82053aaab1047ce616da737593c28448c98636040b";
        resetHash_=steam?"886dc3b30388f492dfae24cd35fca8dfa2a93c92a3c49bc533fa946d528c3f39":
                         "7a4bfc58c8344d90db43e5f36764e38a7e2e42d8cb20a4b3239747aea7cd2797";
        rowBodyHash_=steam?"3ceed1492a6e20fd13afccb7f47898fa64e858ada0fa4ce9917b107a2bb18354":
                           "a51ced065615fd4d91d01d7addf212cae3d4ca284c24a4bc47d8c47c3b4a5909";
        add(10,"enum.replacements.groups",steam?0xf722e70:0x6d47c70,steam?0x1a5:0x1b5,Build,buildNative,
            "59f797b03b9a344084bb8fb59828143f695b21f73f179fe6dc64f12c10b7543e",
            "2f2deff5655246000dd0f1fb479e67cad91770577541a2edd82ea155d207e4a4");
        add(11,"enum.replacements.clear",steam?0x2417c0:0x23e4d0,0x73,Clear,clearNative,
            "46f12d631b6db73d4ba62f3afbe89ffec6c58ecbde2ef8d138b2437bc929a668",
            "c6af9bfb17ba0086d9426f0b1a2020f617def1cc9d14040756d1cfccfd089e49");
        rowDependencies_[5]={"enum.replacements.groups.entry",imageBase+(steam?0x1169010:0x1165670),nullptr,nullptr,0,5};
        rowDependencies_[6]={"enum.replacements.index",imageBase+(steam?0x9ebd60:0x9e8410),nullptr,nullptr,0,0x2f0};
        rowDependencies_[7]={"enum.replacements.insert",imageBase+(steam?0x148770:0x1477f0),nullptr,nullptr,0,0x256};
        indexHash_=steam?"1e4aa0d3886d5ee5b1b211d6b4527aaa03ab476d237fe21a073c3018bffc307b":
                         "1291796369c1f2ab5096a8a584f61c2197bb5b59db3dfb44849dd9f6768d5fa8";
        insertHash_=steam?"632c119f92a16f2722d1e2f0a3287d74a1be7d87b23877c992576b7ccfacd196":
                          "b0528c9b333104a58dd3b8155696a49ae9dd49aab5b9e3bcf0d79f7fe0f8ea02";
        add(12,"enum.replacements.text",steam?0x766f90:0x7636d0,0x19d,Text,textNative,
            "cf676370e9966f9edd1fdccd9ae371870fedfebadc987a467fc9223bccc9d108",
            "105d864a9dedd5d614e55dd7743acc4a535c658dfab79db0ad0d9879b3aba496");
        rowDependencies_[8]={"enum.replacements.text.caller",imageBase+(steam?0x766720:0x762e60),nullptr,nullptr,0,0x846};
        textCallerHash_=steam?"548069c3af6707473566c3422c78462b749359386ce6f39af2d7f221f37b4dda":
                              "2c402645ae7e97e425121fcceb955dc0f9ca96d9130283bd9cc52771b67065bf";
        completion_={"enum.replacements.completion",imageBase+(steam?0x2047430:0x2043a80),nullptr,nullptr,0,0x30d};
        hashes_[4]=steam?"075862aa4ccf7db9d87ca9727d0488d5133df62c8d8868564e12ac517eed6a49":
                          "df90ac63bedd818f02293fecf7b59d4056443b3635d573c98b315a0c1f9c7219";
    }
    const HookSpec& directSelector() const noexcept {return hooks_[8];}
    bool owns(const void* target) const noexcept {
        for (auto& h:hooks_) if (target==h.target) return true;
        return false;
    }
    bool verify(const HookRegistry& registry,Phase phase) const {
        if (!Guard::available(registry,hooks_,nullptr,false)) return false;
        Byte code[0x2d05];
        auto range=*guarded_range(completion_);
        auto overlaps=[&](HookRange other){return range.begin<other.end && other.begin<range.end;};
        for (auto& h:registry.hooks()) if (overlaps(*guarded_range(h))) return false;
        // The scheduler already owns the four-byte completion increment.
        // Match it exactly and protect both adjacent spans separately.
        unsigned reserved=0;
        for (auto other:registry.reservations()) if (overlaps(other)) {
            unsigned part=other.begin==range.begin+0x2ed && other.end==range.begin+0x2f1?1u:
                other.begin==range.begin && other.end==range.begin+0x2ed?2u:
                other.begin==range.begin+0x2f1 && other.end==range.end?4u:0u;
            if (!part || (reserved&part)) return false;
            reserved|=part;
        }
        if (reserved!=(phase==Phase::Original?1u:7u) ||
            !Guard::verify(completion_,code,completion_.guarded_after,hashes_[4],Phase::Original)) return false;
        for (size_t i=0;i<hooks_.size();++i) {
            auto& spec=hooks_[i];
            if ((i==4 || i==7)?!verifyJump(registry,phase,i):!Guard::verify(spec,code,spec.guarded_after,hashes_[i],phase,
                               i==8?Guard::Entry::Seven:(i==0 || (i>=9 && i<=11))?Guard::Entry::Six:Guard::Entry::Five)) return false;
            if (phase==Phase::Original) continue;
            if (std::none_of(registry.hooks().begin(),registry.hooks().end(),[&](const HookSpec& h){
                return h.target==spec.target && h.detour==spec.detour && h.original==spec.original &&
                       h.guarded_before==spec.guarded_before && h.guarded_after==spec.guarded_after && !strcmp(h.id,spec.id);
            })) return false;
        }
        return true;
    }
    bool prepare(HookRegistry& registry) {
        if (!verify(registry,Phase::Original)) return false;
        auto staged=registry;
        for (auto& d:rowDependencies_) staged.reserve(d.target,0,d.guarded_after);
        staged.reserve(completion_.target,0,0x2ed);
        staged.reserve(static_cast<Byte*>(completion_.target)+0x2f1,0,completion_.guarded_after-0x2f1);
        for (auto& spec:hooks_) if (!staged.require(spec)) return false;
        if (staged.hooks().size()!=registry.hooks().size()+hooks_.size()) return false;
        registry=std::move(staged);
        return true;
    }
};
}
