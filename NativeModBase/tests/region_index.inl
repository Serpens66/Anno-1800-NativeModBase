#include "region_window.h"
#include <barrier>
#include <thread>
#include "../region_building_lifetime.h"

namespace region_xml_test { void* allocate(size_t); }
namespace region_index_test {
using namespace nmb::region::buildings;
using pool_test::Byte;
using pool_test::put;
namespace br=nmb::region::bounds;
Byte current[128]{},region[64]{},context[80]{};
thread_local unsigned hits{};
unsigned limit{};
constexpr uint32_t membership=0x85031181u;
bool matches(unsigned i) {return i<limit && (membership&(1u<<i));}
bool withdraw{},missingRegion{},cancelCapture{};
br::SearchWindow* window{};
Byte* swapSlot{};
void* swapReceiver{};
void (*nestedSearch)(void*,void*,void*,void*){};
unsigned reentrySite{};
void reenter(unsigned site) {
    if (reentrySite!=site) return;
    reentrySite=0;
    nestedSearch(nullptr,nullptr,nullptr,nullptr);
}
void* session() { return current; }
uint32_t guid(void*) {
    reenter(1);
    if (swapSlot) put(swapSlot,0,swapReceiver);
    if (withdraw) window->withdrawExtras();
    return 222;
}
uint32_t observed[6]{};
unsigned count{},published{},buildingReads{},pointCount=3,actions{},pathLookups{};
Byte pathAsset[64]{},pathProperty[32]{};
bool bad{};
void* lookup(void*,uint32_t id) {
    if (id==222) return missingRegion?nullptr:current;
    if (id==4123) {reenter(2);++pathLookups;return pathAsset;}
    if (id==106) {++buildingReads;return nullptr;}
    if (count<6) observed[count++]=id;
    else bad=true;
    return region;
}
void* service() {return context;}
Byte resolve(void* owner,void* asset) {
    if (owner!=current || asset!=region) bad=true;
    return 17;
}
void consume(void* owner,Byte value,void* state) {
    if (owner!=current || value!=17 || state!=context) bad=true;
    ++published;
}
void* afterHit() {++hits;return context;}
void preserve(void*) {}
bool accept{};
Byte allow(void*,uint32_t id,Byte a,Byte b) {
    if (id!=106 || a || b) bad=true;
    ++hits;
    return accept;
}
int rectangles(const nmb_test::OfflineImage& file,bool isSteam) {
    // The source is also the destination, bypassing unrelated container copies.
    // Preserve the supplied destination instead of clearing it on entry.
    alignas(16) Byte owner[0x160]{},sentinel[0x40]{};
    put(sentinel,0,sentinel);
    sentinel[0x19]=1;
    put(owner,0x90,sentinel);
    VERIFY(pool_test::install(file,isSteam?0x62d5bb8:0x62d08e8,context+8));
    using Copy=void(*)(void*,void*);
    auto run=reinterpret_cast<Copy>(file.base+(isSteam?0xb447f0:0xb40e50));
    for (unsigned i=0;i<65536;++i) {
        const bool match=matches(i);
        put(region,0x18,static_cast<uint16_t>(i));
        for (bool allowed:{false,true}) {
            int32_t rect[]{10,20,30,40,777};
            put(owner,0x140,rect);
            put(owner,0x148,rect+4);
            put(owner,0x150,rect+4);
            accept=allowed;
            hits=0;
            run(owner,owner);
            int32_t* end{};
            memcpy(&end,owner+0x148,8);
            VERIFY(!bad && hits==unsigned(match));
            VERIFY(end==rect+(allowed && match?4:0) && rect[4]==777);
            if (match && allowed) VERIFY(rect[2]-rect[0]==20 && rect[3]-rect[1]==20);
        }
    }
    return 0;
}
// Skip TLS setup through the native no-restore sentinel. Three points
// suffice to reach the comparison while avoiding the two-point action.
void scope(Byte* out,uint32_t) {put(out,8,uintptr_t{1});}
uint32_t objectId(void*) {return 5678;}
const char** textKey(void*) {static const char* empty{};return &empty;}
unsigned comparisons{};
uint32_t comparison(void*) {++comparisons;return 4123;}
uint32_t unknownGetter(void*) {reenter(3);++comparisons;return 4124;}
Byte* replaceComparison{};
void points(void*,void*,Byte* callback) {
    Byte* vector{};
    memcpy(&vector,callback+8,8);
    auto* data=static_cast<uint64_t*>(region_xml_test::allocate(24));
    if (!data) {bad=true;return;}
    data[0]=data[1]=data[2]=~uint64_t{};
    put(vector,0,data);
    if (pointCount==2) data[1]=0xffffffff00000002ull;
    put(vector,8,data+pointCount);
    put(vector,16,data+3);
}
void dispatchPath(Byte* payload,Byte actionMode,uint16_t area) {
    uint16_t value{};
    memcpy(&value,payload+0x24,2);
    if (actionMode || area || value!=8 || payload[0x30]!=1) bad=true;
    ++actions;
}
int paths(const nmb_test::OfflineImage& file,bool isSteam,Byte* filter,bool guarded) {
    void* vtable[13]{};
    vtable[8]=reinterpret_cast<void*>(objectId);
    vtable[10]=reinterpret_cast<void*>(comparison);
    vtable[12]=reinterpret_cast<void*>(textKey);
    Byte owner[64]{};
    put(owner,0,vtable);
    auto run=reinterpret_cast<void(*)(void*)>(file.base+(isSteam?0xa98720:0xa94d80));
    for (unsigned i=0;i<65536;++i) {
        const bool match=matches(i);
        put(region,0x18,static_cast<uint16_t>(i));
        comparisons=0;
        run(owner);
        VERIFY(!bad && comparisons==(match?2u:1u));
    }
    put(region,0x18,uint16_t{31});
    put(filter,0x28,4123u);
    comparisons=0;
    run(owner);
    VERIFY(!bad && comparisons==1);
    if (guarded) {
        vtable[10]=reinterpret_cast<void*>(unknownGetter);
        nestedSearch=reinterpret_cast<decltype(nestedSearch)>(file.base+(isSteam?0x7c4830:0x7c0ec0));
        reentrySite=3;
        hits=comparisons=0;
        run(owner);
        VERIFY(comparisons==1 && !reentrySite && hits==1);
        put(region,0x18,uint16_t{7});
        comparisons=0;
        run(owner);
        VERIFY(comparisons==2);
        put(region,0x18,uint16_t{31});
    }
    // Exercise the real primary vtable. Its +50 is a leaf DWORD getter,
    // called between the native list hit and the filter +28 comparison.
    auto* table=file.base+(isSteam?0x51b0af0:0x51ad450);
    using Command=void(*)(void*);
    Command command{};
    memcpy(&command,table+0x38,8);
    VERIFY(command==run);
    alignas(16) Byte receiver[0x80]{};
    put(receiver,0,table);
    put(receiver,0x40,5678u);
    put(receiver,0x44,4123u);
    pool_test::bind(pathAsset,0x113,pathProperty);
    put(pathProperty,0x10,4u);
    put(pathProperty,0x14,4u);
    pointCount=2;
    for (unsigned i=0;i<65536;++i) {
        put(region,0x18,static_cast<uint16_t>(i));
        actions=pathLookups=0;
        command(receiver);
        VERIFY(!bad && pathLookups==unsigned(matches(i)) && actions==unsigned(matches(i)));
    }
    if (guarded) {
        put(region,0x18,uint16_t{31});
        actions=pathLookups=0;
        // Reenter on this thread before the ordinal is resolved and
        // after the copied comparison field has been consumed.
        for (auto site:{1u,2u}) {
            reentrySite=site;
            hits=actions=pathLookups=0;
            command(receiver);
            VERIFY(!reentrySite && !bad && hits==1 && actions==1 && pathLookups==1);
        }
        nestedSearch=nullptr;
        actions=pathLookups=0;
        replaceComparison=filter;
        command(receiver);
        replaceComparison=nullptr;
        VERIFY(!bad && actions==1 && pathLookups==1);
        actions=pathLookups=0;
        command(receiver);
        VERIFY(!bad && !actions && !pathLookups);
        put(filter,0x28,4123u);
    }
    put(region,0x18,uint16_t{7});
    put(pathProperty,0x14,3u);
    actions=pathLookups=0;
    command(receiver);
    VERIFY(!bad && pathLookups==1 && !actions);
    put(pathProperty,0x14,4u);
    put(filter,0x28,0u);
    actions=pathLookups=0;
    command(receiver);
    VERIFY(!bad && !pathLookups && !actions);
    pointCount=3;
    return 0;
}
void skipPoints(void*,void*,Byte* callback) {put(callback,0x38,uintptr_t{});}
void* sessionWord(void*,Byte* result) {
    put(result,0,uint16_t{123});
    return result;
}
void finish(void*) {++published;}
int costs(const nmb_test::OfflineImage& file,bool isSteam) {
    // One segment, no point insertions and no additional asset properties.
    // The original still constructs and releases all three temporary tables.
    alignas(16) Byte owner[0x120]{},state[0x40]{},line[24]{},entry[16]{};
    put(entry,0,line);
    put(owner,0x10,state);
    put(owner,0xb0,entry);
    put(owner,0xb8,entry+16);
    auto run=reinterpret_cast<void(*)(void*)>(file.base+(isSteam?0xb39330:0xb35990));
    for (unsigned i=0;i<65536;++i) {
        const bool match=matches(i);
        put(region,0x18,static_cast<uint16_t>(i));
        memset(state,0,sizeof state);
        buildingReads=published=0;
        run(owner);
        VERIFY(!bad && state[0xc]==static_cast<Byte>(match) && published==unsigned(match));
        VERIFY(buildingReads==(match?2u:0u));
        uint32_t type{};
        uint16_t word{};
        memcpy(&type,state+0x2c,sizeof type);
        memcpy(&word,state+0x30,sizeof word);
        VERIFY(type==(match?6u:0u) && word==(match?123:0));
    }
    published=0;
    return 0;
}
uint32_t success() {return 0;}
uint32_t emitted{};
void output(const Byte* event) {
    memcpy(&emitted,event,4);
    if (event[0x12]!=1) bad=true;
    ++published;
}
int eventSearch(const nmb_test::OfflineImage& file,bool isSteam) {
    const auto tls=*reinterpret_cast<uintptr_t*>(__readgsqword(0x58));
    const auto start=reinterpret_cast<uintptr_t>(pool_test::storage);
    VERIFY(tls+0x1570>=start && tls+0x1588<=start+sizeof pool_test::storage);
    auto* flag=pool_test::storage+(tls+0x1570-start);
    uintptr_t sessionPtr{};
    memcpy(&sessionPtr,flag+0x10,8);
    VERIFY(!sessionPtr && !*flag);
    alignas(16) static Byte cell[96]{};
    alignas(16) Byte owner[0x190]{},argument[96]{},sentinel[16]{},rect[16]{};
    put(cell,0x50,context);
    VERIFY(pool_test::install(file,isSteam?0x62d5c68:0x62d0990,cell+8));
    VERIFY(pool_test::install(file,isSteam?0x62d5ba0:0x62d08d0,cell+8));
    put(sentinel,0,sentinel);
    put(owner,0x100,sentinel);
    put(owner,0x158,rect);
    put(owner,0x160,rect+16);
    put(owner,0x168,rect+16);
    put(argument,0x40,-1.0f);
    using Event=Byte(*)(void*,void*,void*,Byte,Byte*);
    const auto run=reinterpret_cast<Event>(file.base+(isSteam?0xb47cb0:0xb44310));
    for (unsigned i=0;i<65536;++i) {
        const bool match=matches(i);
        put(region,0x18,static_cast<uint16_t>(i));
        published=0;
        emitted=~0u;
        *flag=0x5a;
        Byte rejected{};
        const auto ok=run(owner,context,argument,0,&rejected);
        const auto restored=*flag;
        *flag=0;
        VERIFY(ok==1 && !rejected && !bad && restored==0x5a && published==1 && emitted==(match?106u:0u));
    }
    published=0;
    return 0;
}
struct Range { void** first; void** last; };
struct Registry { void** table; Range range; Byte reserved[0x5798-24]; };
static_assert(sizeof(Registry)==0x5798);
Lifetime* lifetime{};
Change nativeBuild{},nativeClear{};
Query nativeQuery{};
Select nativeSelect{};
Byte* testImage{};
const Layout* testProfile{};
// Private-image detours. The projection lives through the final filter read.
// Paths with a virtual call must have the verified leaf or the test getter.
extern "C" {
    void* GateOriginal[10]{};
    void* GateAccepted[10]{};
    void Gate0(); void Gate1(); void Gate2(); void Gate3(); void Gate4();
    void Gate5(); void Gate6(); void Gate7(); void Gate8(); void Gate9();
}
bool retireAfterMatch{};
thread_local bool holdResult{};
std::atomic<unsigned> projectedPhase{};
static_assert(std::is_trivial_v<Snapshot::Match>);
thread_local Snapshot::Match inlineResult;
// Walk the live test stack without raising an exception. The private
// executable is a section copy, so supply its original .pdata explicitly.
bool walkCalls{};
thread_local unsigned walked{};
thread_local unsigned walkFailure{};
__declspec(noinline) unsigned unwindCall(unsigned site) noexcept {
    CONTEXT frame{};
    RtlCaptureContext(&frame);
    const auto base=reinterpret_cast<DWORD64>(testImage);
    const auto* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(testImage);
    const auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(testImage+dos->e_lfanew);
    const auto& directory=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
    auto* functions=reinterpret_cast<PRUNTIME_FUNCTION>(testImage+directory.VirtualAddress);
    const auto size=directory.Size/sizeof(RUNTIME_FUNCTION);
    const auto expected=br::ListCalls::offset(site,testProfile==&steam)+6;
    for (unsigned depth=0;depth<5;++depth) {
        const auto before=frame.Rsp;
        DWORD64 module{},establisher{};
        PVOID data{};
        auto* entry=RtlLookupFunctionEntry(frame.Rip,&module,nullptr);
        if (!entry || module!=reinterpret_cast<DWORD64>(GetModuleHandleW(nullptr))) return 1;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER,module,frame.Rip,entry,&frame,&data,&establisher,nullptr);
        if (frame.Rip!=base+expected) continue;
        // The helper has no nonvolatile spills and reserves B8 plus the return address.
        if (frame.Rsp!=before+0xc0 || (frame.Rsp&15)) return 2;
        size_t first=0,last=size;
        while (first<last) {
            const size_t middle=(first+last)/2;
            if (functions[middle].BeginAddress<=expected) first=middle+1;
            else last=middle;
        }
        if (!first || functions[first-1].EndAddress<=expected) return 3;
        const auto callerStack=frame.Rsp;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER,base,frame.Rip,functions+first-1,&frame,&data,&establisher,nullptr);
        if (frame.Rsp<=callerStack || (frame.Rsp&15)) return 4;
        module=0;
        if (!RtlLookupFunctionEntry(frame.Rip,&module,nullptr) ||
            module!=reinterpret_cast<DWORD64>(GetModuleHandleW(nullptr))) return 5;
        return 0;
    }
    return 6;
}
extern "C" const void* ProjectRow(unsigned site,uint16_t ordinal,const void* cache,const void* receiver) noexcept {
    const auto error=GetLastError();
    if (walkCalls && !(walked&(1u<<site))) {
        const auto failure=unwindCall(site);
        if (failure) walkFailure=failure*100+site;
        else walked|=1u<<site;
    }
    auto& result=inlineResult;
    bool allowed=true;
    if (site==1) {
        const Byte* table{};
        const void* getter{};
        memcpy(&table,receiver,sizeof table);
        memcpy(&getter,table+0x50,sizeof getter);
        constexpr Byte leaf[]{0x8b,0x41,0x44,0xc3};
        allowed=getter==reinterpret_cast<const void*>(comparison) ||
            (getter==testImage+(testProfile==&steam?0x14524e0:0x144eb20) &&
             !memcmp(getter,leaf,sizeof leaf));
    }
    const auto token=site>=6 && site<=8 ? (uint64_t{1}<<32)|(site-5) : 0;
    window->project(result,testImage,*testProfile,allowed?cache:nullptr,ordinal,token,site==9,site==1);
    if (site==1 && replaceComparison) put(replaceComparison,0x28,0u);
    if (retireAfterMatch) window->withdrawExtras();
    if (holdResult) {
        projectedPhase=1;
        projectedPhase.notify_one();
        projectedPhase.wait(1);
    }
    SetLastError(error);
    return result.lists;
}
extern "C" {
    int TestInvalidList(void(*)(),uint64_t,uint64_t,unsigned);
    void List0(); void List1(); void List2(); void List3(); void List4();
    void List5(); void List6(); void List7(); void List8(); void List9();
}
int calls(const nmb_test::OfflineImage& file,bool isSteam) {
    window=testWindow(file.base);
    walkCalls=true;
    auto* cells=testWindow<br::ListCalls::Targets>(file.base);
    VERIFY(window && cells);
    *cells={List0,List1,List2,List3,List4,List5,List6,List7,List8,List9};
    for (unsigned i=0;i<cells->size();++i) {
        const auto f=(*cells)[i];
        VERIFY(TestInvalidList(f,32,96,i) && TestInvalidList(f,65535,3*65535,i));
        VERIFY(TestInvalidList(f,~uint64_t{},~uint64_t{2},i));
        VERIFY(TestInvalidList(f,7,24,i) && TestInvalidList(f,31,96,i));
    }
    br::ListCalls targets{cells,*cells};
    br::ReaderPlan plan(file.base,isSteam,*window,&targets);
    VERIFY(!plan.ready());
    DWORD old{};
    VERIFY(VirtualProtect(cells,sizeof *cells,PAGE_READONLY,&old));
    VERIFY(plan.ready() && !br::ReaderPlan(file.base,!isSteam,*window,&targets).ready());
    nmb::HookRegistry registry,conflict;
    conflict.reserve(file.base+br::ListCalls::offset(9,isSteam)+8);
    VERIFY(!plan.reserve(conflict) && plan.reserve(registry));
    VERIFY(plan.install(conflict)!=MH_OK && plan.ready());
    targets.expected[0]=List1;
    VERIFY(!br::ReaderPlan(file.base,isSteam,*window,&targets).ready());
    VERIFY(plan.ready() && !plan.matches(32)); // the plan owns its expected identities
    VERIFY(plan.install(registry)==MH_OK && plan.matches(31) && !plan.ready());
    return 0;
}
template<class Hook>
int gates(const nmb_test::OfflineImage& file,bool isSteam,Hook hook) {
    window=testWindow(file.base);
    VERIFY(window);
    br::ReaderPlan plan(file.base,isSteam,*window);
    VERIFY(plan.ready() && !br::ReaderPlan(file.base,!isSteam,*window).ready());
    constexpr unsigned offsets[]{0x7c0f2b,0xa952d4,0xb35e6f,0xb41165,0xb450d8,
                                 0xc6434f,0xc643ff,0xc644b2,0xc64561,0xc6460a};
    constexpr unsigned lengths[]{10,6,10,10,6,6,6,6,6,7};
    void (*entries[])()={Gate0,Gate1,Gate2,Gate3,Gate4,Gate5,Gate6,Gate7,Gate8,Gate9};
    for (unsigned i=0;i<10;++i) {
        auto rva=offsets[i]+(isSteam?(i?0x39a0:0x3970):0);
        GateAccepted[i]=file.base+rva+lengths[i];
        VERIFY(hook(rva,entries[i],&GateOriginal[i]));
    }
    return 0;
}
uint32_t query(const void* cache,uint16_t ordinal,uint64_t token,Byte a,Byte b,Byte c,Byte d) {
    return window->query(testImage,*testProfile,nativeQuery,cache,ordinal,token,a,b,c,d);
}
uint32_t selectBuilding(uint16_t ordinal,const void* criteria,Byte mask) {
    return window->select(testImage,*testProfile,nativeSelect,ordinal,criteria,mask);
}
int standalone(const nmb_test::OfflineImage& file,bool isSteam,Byte* cache,Change build) {
    const auto& profile=isSteam?steam:ubisoft;
    const auto direct=reinterpret_cast<Query>(file.base+profile.query);
    const auto select=reinterpret_cast<Select>(file.base+profile.select);
    Byte input[64]{};
    input[0x34]=2;
    for (unsigned i=0;i<65536;++i) {
        const auto ordinal=static_cast<uint16_t>(i);
        const auto expected=matches(i)?106u:0u;
        VERIFY(direct(cache,ordinal,0,1,0,0,0)==expected);
        VERIFY(select(ordinal,input,1)==expected);
        VERIFY(!direct(cache,ordinal,0,0,1,1,0));
    }
    VERIFY(!direct(current,8,0,1,0,0,0));
    // Both helper paths run on private-image entry points. Only the
    // extra ordinals are queried concurrently with owner retirement.
    constexpr unsigned readers=4;
    std::barrier phase(readers+1);
    std::atomic<bool> wrongResult=false;
    std::atomic<int> start=0;
    std::array<std::jthread,readers> workers;
    auto read=[&]{
        start.wait(0);
        if (start.load()<0) return;
        auto check=[&](bool exact,uint32_t expected) {
            SetLastError(9123);
            auto first=direct(cache,31,0,1,0,0,0);
            if (GetLastError()!=9123) wrongResult=true;
            SetLastError(9123);
            auto second=select(8,input,1);
            if (GetLastError()!=9123 || (exact?(first!=expected || second!=expected):
                ((first && first!=106) || (second && second!=106)))) wrongResult=true;
        };
        for (unsigned i=0;i<64;++i) {
            check(true,106);
            phase.arrive_and_wait();
            for (unsigned j=0;j<64;++j) check(false,0);
            phase.arrive_and_wait();
            check(true,0);
            phase.arrive_and_wait();
            for (unsigned j=0;j<64;++j) check(false,0);
            phase.arrive_and_wait();
        }
    };
    try {
        for (auto& worker:workers) worker=std::jthread(read);
    } catch (...) {
        // Release partial teams before their jthread destructors join.
        start=-1;
        start.notify_all();
        throw;
    }
    start=1;
    start.notify_all();
    for (unsigned i=0;i<64;++i) {
        phase.arrive_and_wait();
        lifetime->beforeCacheDestroy(cache);
        phase.arrive_and_wait();
        phase.arrive_and_wait();
        build(cache);
        phase.arrive_and_wait();
    }
    for (auto& worker:workers) worker.join();
    VERIFY(!wrongResult);
    return 0;
}
using Direct=void(*)(void*,void*,void*,void*);
Direct checkSearch{};
unsigned resets{},removed{},replacementReads{};
const Registry* replacementRegistry{};
void observeEmpty() {
    hits=0;
    checkSearch(nullptr,nullptr,nullptr,nullptr);
    if (hits) bad=true;
}
void resetRegistry(void* registry) {
    lifetime->clearRegistry(registry,nativeClear);
}
void* reentryCache{};
void firstReset(void*) {
    ++resets;
    observeEmpty();
    lifetime->rebuild(reentryCache,nativeBuild);
    observeEmpty();
}
void* deleteRow(void* self,uint32_t flags) {
    ++removed;
    if (flags!=1) bad=true;
    observeEmpty();
    return self;
}
void rebuild(void* cache) {
    if (lifetime) lifetime->rebuild(cache,nativeBuild);
    else nativeBuild(cache);
}
bool stageOnCapture{};
void armCapture(void* cache) {
    nativeBuild(cache);
    stageOnCapture=true;
}
std::atomic<unsigned> resetPhase{};
void holdPrevious(void*) {
    const bool preserved=GetLastError()==410;
    resetPhase.store(1);
    resetPhase.notify_one();
    resetPhase.wait(1);
    SetLastError(preserved?411:0);
}
void startPrevious(void*) {
    const bool preserved=GetLastError()==420;
    resetPhase.store(3);
    resetPhase.notify_one();
    resetPhase.wait(3);
    SetLastError(preserved?421:0);
}
void releaseReplacement(void*) {
    SetLastError(GetLastError()==420?421:0);
}
void changePass(void* cache) {
    nativeBuild(cache);
    lifetime->sources(222,0);
    lifetime->sources(111,~0u);
    SetLastError(456);
}
void nestedBuild(void* cache) {
    lifetime->rebuild(cache,nativeBuild);
    observeEmpty();
    nativeBuild(cache);
}
void rebuildPrevious(void*) {
    observeEmpty();
    lifetime->rebuild(reentryCache,nativeBuild);
    observeEmpty();
}
void nestedDestroy(void* cache) {
    observeEmpty();
    lifetime->rebuild(cache,nativeBuild);
    observeEmpty();
}
void cancelRebuild(void* cache) {
    nativeBuild(cache);
    lifetime->beforeCacheDestroy(cache);
}
template<class Hit>
int lifetimeTest(const nmb_test::OfflineImage& file,bool isSteam,Registry& registry,
                 Byte* cache,Direct search,Change build,Hit hit) {
    Lifetime state(*window,file.base,isSteam?steam:ubisoft);
    lifetime=&state;
    checkSearch=search;
    build(cache);
    VERIFY(hit(0)==1 && !hit(8) && !hit(31));
    state.sources(111,~0u);
    build(cache);
    VERIFY(hit(0)==1 && hit(8)==1 && hit(31)==1);
    VERIFY(standalone(file,isSteam,cache,build)==0);
    state.rebuild(cache,armCapture);
    VERIFY(!stageOnCapture && hit(31)==1);
    build(cache);
    VERIFY(hit(8)==1 && !hit(31));
    state.sources(111,~0u);
    build(cache);
    VERIFY(hit(31)==1);
    // Source discovery can run on a different thread while the game
    // directly scans published headers. Only a native build changes them.
    std::atomic<bool> changedError=false;
    std::jthread loader([&]{
        SetLastError(1234);
        for (unsigned i=0;i<4096;++i) state.sources(i+200,1u<<8);
        if (GetLastError()!=1234) changedError=true;
    });
    bool stable=true;
    for (unsigned i=0;i<4096;++i) if (hit(31)!=1) stable=false;
    loader.join();
    VERIFY(stable && !changedError && hit(31)==1);
    build(cache);
    VERIFY(hit(0)==1 && hit(8)==1 && !hit(31));
    state.sources(111,~0u);
    VERIFY(!hit(31));
    build(cache);
    VERIFY(hit(31)==1);
    state.beforeRegistryClear(current);
    state.beforeCacheDestroy(context);
    VERIFY(hit(31)==1);
    const auto& profile=isSteam?steam:ubisoft;
    auto* cell=file.base+profile.cache;
    DWORD old{},ignored{};
    VERIFY(VirtualProtect(cell,sizeof(void*),PAGE_READWRITE,&old));
    put(cell,0,context);
    build(cache);
    put(cell,0,cache);
    VERIFY(VirtualProtect(cell,sizeof(void*),old,&ignored));
    VERIFY(!hit(0) && !hit(31));
    build(cache);
    VERIFY(hit(31)==1);
    reentryCache=cache;
    // Even when rebuilding the previous manager, the native builder
    // enumerates the currently published registry through its vtable.
    Registry replacement=registry;
    replacementRegistry=&replacement;
    for (bool replaceCache:{false,true}) {
        auto* slot=file.base+(replaceCache?profile.cache:profile.registry);
        VERIFY(VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&old));
        put(slot,0,replaceCache?static_cast<void*>(context):static_cast<void*>(&replacement));
        if (replaceCache) state.destroyCache(context,rebuildPrevious);
        else state.clearRegistry(&replacement,rebuildPrevious);
        put(slot,0,replaceCache?static_cast<void*>(cache):static_cast<void*>(&registry));
        VERIFY(VirtualProtect(slot,sizeof(void*),old,&ignored));
        VERIFY(!bad && !hit(0) && !hit(31));
        build(cache);
        VERIFY(hit(31)==1);
    }
    reentryCache=nullptr;
    replacementRegistry=nullptr;
    VERIFY(replacementReads==1);
    // Ubisoft startup: the old registry's destructor encompasses the
    // replacement reset on another thread. Cache identity is unchanged.
    auto* slot=file.base+profile.registry;
    VERIFY(VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&old));
    resetPhase=0;
    bool previousOk=false;
    std::jthread previous([&]{
        SetLastError(410);
        state.clearRegistry(&registry,holdPrevious);
        previousOk=GetLastError()==411;
    });
    resetPhase.wait(0);
    put(slot,0,&replacement);
    SetLastError(420);
    state.clearRegistry(&replacement,releaseReplacement);
    const bool replacementOk=GetLastError()==421;
    // Even a reentrant build after the second reset must not republish
    // while the first is still active.
    build(cache);
    const bool hidden=!hit(0) && !hit(31);
    resetPhase=2;
    resetPhase.notify_one();
    previous.join();
    build(cache);
    const bool recovered=hit(0)==1 && hit(31)==1;
    put(slot,0,&registry);
    VERIFY(VirtualProtect(slot,sizeof(void*),old,&ignored));
    VERIFY(previousOk && replacementOk && hidden && recovered);
    build(cache);
    // Reverse the entry order. The first reset clears the previous
    // identity before the old owner gets its turn. It must still count.
    VERIFY(VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&old));
    put(slot,0,&replacement);
    resetPhase=0;
    previousOk=false;
    std::jthread late([&]{
        resetPhase.wait(0);
        SetLastError(410);
        state.clearRegistry(&registry,holdPrevious);
        previousOk=GetLastError()==411;
    });
    SetLastError(420);
    state.clearRegistry(&replacement,startPrevious);
    const bool earlyOk=GetLastError()==421;
    build(cache);
    const bool stillHidden=!hit(0) && !hit(31);
    resetPhase=2;
    resetPhase.notify_one();
    late.join();
    put(slot,0,&registry);
    VERIFY(VirtualProtect(slot,sizeof(void*),old,&ignored));
    VERIFY(earlyOk && previousOk && stillHidden);
    build(cache);
    VERIFY(hit(31)==1);
    state.rebuild(cache,nestedBuild);
    VERIFY(!bad && hit(31)==1);
    state.destroyCache(cache,nestedDestroy);
    VERIFY(!bad && !hit(0) && !hit(31));
    state.rebuild(cache,changePass);
    VERIFY(GetLastError()==456 && hit(0)==1 && !hit(31));
    build(cache);
    VERIFY(hit(31)==1);
    state.rebuild(cache,cancelRebuild);
    VERIFY(!hit(0) && !hit(31));
    build(cache);
    VERIFY(hit(31)==1);
    const auto sites=isSteam?lifetimeSteam:lifetimeUbisoft;
    auto clear=reinterpret_cast<Change>(file.base+sites.clearRegistry);
    // The real reset walks a 48h-byte group containing a vector of
    // owned pointers at +30. Its first two helpers are fixture stubs.
    Byte group[0x48]{};
    void* vtable[]{reinterpret_cast<void*>(deleteRow)};
    void** child=vtable;
    auto** slots=static_cast<void**>(region_xml_test::allocate(sizeof(void*)));
    VERIFY(slots);
    *slots=&child;
    put(group,0x30,slots);
    put(group,0x38,slots+1);
    put(group,0x40,slots+1);
    auto* bytes=reinterpret_cast<Byte*>(&registry);
    put(bytes,0x5780,group);
    put(bytes,0x5788,group+sizeof group);
    put(bytes,0x5790,group+sizeof group);
    reentryCache=cache;
    clear(&registry);
    reentryCache=nullptr;
    Byte* end{};
    memcpy(&end,bytes+0x5788,8);
    VERIFY(end==group && !bad && resets==1 && removed==1);
    VERIFY(!hit(0) && !hit(31));
    memset(bytes+0x5780,0,24);
    state.sources(112,1u<<8);
    build(cache);
    VERIFY(hit(0)==1 && hit(8)==1 && !hit(31));
    state.beforeCacheDestroy(cache);
    VERIFY(!hit(0) && !hit(8));
    lifetime=nullptr;
    return 0;
}
const Range* enumerate(const void* self,uint32_t key) {
    if (self==replacementRegistry && key==0x16b) ++replacementReads;
    if (stageOnCapture) {
        stageOnCapture=false;
        lifetime->sources(112,1u<<8);
    }
    if (cancelCapture) {
        window->withdrawExtras();
        // An invalidated callback result must never be dereferenced.
        return reinterpret_cast<const Range*>(uintptr_t{1});
    }
    return key==0x16b ? &static_cast<const Registry*>(self)->range : nullptr;
}
int run(const nmb_test::OfflineImage& file,bool isSteam,bool expanded,bool guarded) {
    limit=expanded?32:8;
    const auto& profile=isSteam?steam:ubisoft;
    if (!guarded) {
        window=testWindow(file.base);
        VERIFY(window);
        br::ReaderPlan plan(file.base,isSteam,*window);
        nmb::HookRegistry registryHooks,conflict;
        conflict.reserve(file.base+(isSteam?0xc67c8e:0xc642ee));
        VERIFY(plan.ready() && !br::ReaderPlan(file.base,!isSteam,*window).ready());
        VERIFY(!plan.reserve(conflict) && conflict.reservations().size()==1 && plan.reserve(registryHooks));
        VERIFY(registryHooks.reservations().size()==6 && plan.install(conflict)!=MH_OK);
        if (expanded) VERIFY(plan.install(registryHooks)==MH_OK && plan.matches(31) && !plan.ready());
        else VERIFY(plan.matches(7));
    }
    pool_test::bind(current,0x2bf,region);
    using Inline=void(*)(void*,void*,void*,void*);
    auto search=reinterpret_cast<Inline>(file.base+(isSteam?0x7c4830:0x7c0ec0));
    auto hit=[&](uint16_t ordinal) {
        put(region,0x18,ordinal);
        hits=0;
        search(nullptr,nullptr,nullptr,nullptr);
        return hits;
    };
    auto build=reinterpret_cast<void(*)(void*)>(file.base+profile.build);
    auto native=reinterpret_cast<Query>(file.base+profile.query);
    alignas(16) static Byte cache[0xc8]{};
    cache[0xc0]=0xa5;
    struct Fixture {
        Byte asset[64],standard[32],filter[112],building[128];
    } rows[12]{};
    void* assets[12]{};
    for (unsigned i=0;i<12;++i) {
        auto& r=rows[i];
        assets[i]=r.asset;
        pool_test::bind(r.asset,3,r.standard);
        put(r.asset,10,uint16_t{0x16b});
        put(r.asset,12,uint16_t{0x114});
        put(r.asset,0x18,r.filter);
        put(r.asset,0x20,r.building);
        put(r.asset,0x28,uint64_t{3});
        put(r.standard,0x10,100u+i);
        put(r.building,0x70,0xffffffffu);
        put(r.filter,0x50,0xeeeeeeee81234567ull);
        r.filter[0x5c]=0x82;
        r.filter[0x5d]=3;
        r.filter[0x69]=4;
        r.filter[0x62]=5;
        r.filter[0x63]=6;
    }
    rows[0].filter[0x5e]=1;
    for (unsigned i=1;i<=3;++i) put(rows[i].asset,6+i*2,uint16_t{99});
    for (unsigned i=6;i<12;++i) {
        memset(rows[i].filter+0x5c,0,14);
        if (i<11) {
            const unsigned flags[]{0x5d,0x69,0x62,0x63,0x5c};
            rows[i].filter[flags[i-6]]=i==10?0x82:1;
        }
    }
    put(rows[6].building,0x70,membership);
    static void* table[6]{};
    table[3]=reinterpret_cast<void*>(lookup);
    table[5]=reinterpret_cast<void*>(enumerate);
    static Registry registry{table,{}};
    registry.range={assets,assets+12};
    VERIFY(pool_test::install(file,profile.registry,&registry));
    Source pass{cache,&registry,42,~0u};
    VERIFY(pool_test::install(file,profile.cache,cache));
    build(cache);
    std::unique_ptr<const Snapshot> copy;
    auto refresh=[&]{ return Snapshot::rebuild(copy,file.base,profile,pass); };
    VERIFY(!Snapshot::rebuild(copy,file.base,profile,{rows,&registry,42,~0u}));
    VERIFY(!Snapshot::rebuild(copy,file.base,profile,{cache,table,42,~0u}));
    VERIFY(!Snapshot::rebuild(copy,file.base,profile,{cache,&registry,0,~0u}));
    VERIFY(!Snapshot::rebuild(copy,file.base,profile,{cache,&registry,42,255}));
    VERIFY(refresh());
    VERIFY(copy && cache[0xc0]==0xa5);
    VERIFY(hit(0)==unsigned(!expanded || guarded) && !hit(8) && !hit(31));
    VERIFY(window->refresh(file.base,profile,pass));
    for (unsigned i=0;i<65536;++i)
        VERIFY(hit(static_cast<uint16_t>(i))==unsigned(matches(i)));
    VERIFY(rectangles(file,isSteam)==0);
    VERIFY(paths(file,isSteam,rows[6].filter,guarded)==0);
    VERIFY(costs(file,isSteam)==0);
    VERIFY(eventSearch(file,isSteam)==0);
    missingRegion=true;
    VERIFY(!hit(31)); // Native fallback uses region1 without a matching row.
    missingRegion=false;
    if (guarded) {
        // Pause the original reader after projection. Retire the entire
        // index, mutate the live flag, and run another search at the same
        // ordinal on this thread before the first reader uses its row.
        put(region,0x18,uint16_t{31});
        projectedPhase=0;
        bool kept=false;
        std::jthread pendingRead([&]{
            holdResult=true;
            hits=0;
            search(nullptr,nullptr,nullptr,nullptr);
            kept=hits==1;
            if (projectedPhase==0) {
                projectedPhase=3;
                projectedPhase.notify_one();
            }
        });
        projectedPhase.wait(0);
        const bool reached=projectedPhase==1;
        window->clear();
        rows[6].filter[0x5d]=0;
        const bool absent=!hit(31);
        projectedPhase=2;
        projectedPhase.notify_one();
        pendingRead.join();
        rows[6].filter[0x5d]=1;
        VERIFY(reached && kept && absent);
        VERIFY(window->refresh(file.base,profile,pass));
        SetLastError(433);
        VERIFY(hit(31)==1 && GetLastError()==433);
        VERIFY(!hit(65535) && !hit(32));
        VERIFY(hit(31)==1 && !hit(30));
        Registry alternate=registry;
        for (bool manager:{false,true}) {
            auto* slot=file.base+(manager?profile.cache:profile.registry);
            DWORD previous{},ignored{};
            VERIFY(VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&previous));
            swapReceiver=manager?static_cast<void*>(context):static_cast<void*>(&alternate);
            swapSlot=slot;
            const auto outcome=hit(31);
            swapSlot=nullptr;
            put(slot,0,manager?static_cast<void*>(cache):static_cast<void*>(&registry));
            VERIFY(VirtualProtect(slot,sizeof(void*),previous,&ignored));
            VERIFY(!outcome && hit(31)==1);
        }
        retireAfterMatch=true;
        VERIFY(hit(31)==1 && !hit(31) && hit(0)==1);
        retireAfterMatch=false;
        VERIFY(window->refresh(file.base,profile,pass) && hit(31)==1);
        withdraw=true;
        VERIFY(!hit(31) && hit(0)==1);
        withdraw=false;
    } else if (expanded) {
        copy.reset();
        VERIFY(lifetimeTest(file,isSteam,registry,cache,search,build,hit)==0);
        VERIFY(window->refresh(file.base,profile,pass));
        withdraw=true;
        VERIFY(!hit(31));
        withdraw=false;
        VERIFY(hit(0)==1 && !hit(31));
        VERIFY(window->refresh(file.base,profile,pass) && hit(31)==1);
        cancelCapture=true;
        VERIFY(!window->refresh(file.base,profile,pass) && hit(7)==1 && !hit(31));
        cancelCapture=false;
        VERIFY(!window->refresh(file.base,profile,{cache,&registry,43,255}) && hit(7)==1 && !hit(31));
        VERIFY(!window->refresh(file.base,profile,{cache,table,43,~0u}) && hit(0)==1 && !hit(8));
        VERIFY(!window->refresh(file.base,profile,{rows,&registry,43,~0u}) && !hit(7) && !hit(31));
    }
    window->clear();
    copy.reset();
    ++pass.generation;
    put(rows[6].building,0x70,0x81818181u);
    build(cache);
    VERIFY(refresh());
    VERIFY(copy->headers(pass) && !memcmp(copy->headers(pass),cache,0xc0));
    VERIFY(!copy->headers({cache,&registry,pass.generation+1,~0u}));
    // The unmodified selector accepts eight headers. Inspect each group
    // of eight in the fixture only, independently of Snapshot::query.
    auto projected=[&](unsigned i,uint64_t token,Byte a,Byte b,Byte c,Byte d) {
        auto* base=static_cast<const Byte*>(copy->headers(pass));
        return native(base+(i/8)*0xc0,i%8,token,a,b,c,d);
    };
    constexpr uint64_t key=0xabc1238281234567ull;
    for (unsigned i=0;i<32;++i) {
        auto check=[&](uint64_t token,Byte a,Byte b,Byte c,Byte d,uint32_t expected) {
            return native(cache,i%8,token,a,b,c,d)==expected && projected(i,token,a,b,c,d)==expected &&
                Snapshot::query(copy.get(),pass,native,static_cast<uint16_t>(i),token,a,b,c,d)==expected;
        };
        VERIFY(check(key,3,4,5,6,104) && check(key^0xffffff0000000000ull,3,4,5,6,104));
        VERIFY(check(key^1,3,4,5,6,0) && check(key^(1ull<<32),3,4,5,6,0));
        VERIFY(check(key,0,4,5,6,0) && check(key,3,0,5,6,0));
        VERIFY(check(key,3,4,0,6,0) && check(key,3,4,5,0,0));
        VERIFY(check(7,1,0,0,0,(i%8==0 || i%8==7)?106u:0u));
        VERIFY(check(7,0,1,0,0,107) && check(7,0,0,1,0,108));
        VERIFY(check(7,0,0,0,1,109) && check(key,0,0,0,0,110));
        VERIFY(check(0,0,0,0,0,0));
    }
    auto find=[&](Source s,uint16_t ordinal) {
        return Snapshot::query(copy.get(),s,native,ordinal,key,3,4,5,6);
    };
    VERIFY(!find(pass,32) && !find(pass,65535) && !find({cache,&registry,pass.generation+1,~0u},8));
    VERIFY(!find({rows,&registry,42,~0u},8) && !find({cache,table,42,~0u},8));
    VERIFY(!find({cache,&registry,42,0x80000000u},31));
    rows[4].filter[0x5c]=0;
    VERIFY(find(pass,0)==105 && find(pass,8)==105 && projected(31,key,3,4,5,6)==105);
    put(rows[4].filter,0x50,7u);
    rows[4].filter[0x5c]=0x82;
    VERIFY(find(pass,0)==105 && find(pass,8)==105 && projected(8,key,3,4,5,6)==105);
    put(rows[4].filter,0x50,0x81234567u);
    rows[4].filter[0x5c]=0;
    copy.reset();
    ++pass.generation;
    build(cache);
    pass.eligible=0x80000000u;
    VERIFY(refresh());
    VERIFY(copy && !find(pass,8) && find(pass,31)==105);
    VERIFY(window->refresh(file.base,profile,pass) && hit(0)==1 && !hit(8) && hit(31)==unsigned(expanded));
    window->clear();
    VERIFY(!projected(8,key,3,4,5,6) && projected(31,key,3,4,5,6)==105);
    put(rows[5].standard,0x10,0u);
    rows[4].filter[0x5c]=0x82;
    std::swap(assets[4],assets[5]);
    copy.reset();
    ++pass.generation;
    build(cache);
    pass.eligible=~0u;
    VERIFY(refresh());
    VERIFY(copy && !find(pass,0) && !find(pass,8));
    copy.reset();
    ++pass.generation;
    // Each non-empty criteria tuple has a distinct GUID. Suppression
    // forces a zero comparison, it does not wildcard the corresponding byte.
    Fixture criteriaRows[32]{};
    void* indexed[32]{};
    for (unsigned i=0;i<32;++i) {
        auto& r=criteriaRows[i];
        indexed[i]=r.asset;
        pool_test::bind(r.asset,3,r.standard);
        put(r.asset,10,uint16_t{0x16b});
        put(r.asset,12,uint16_t{0x114});
        put(r.asset,0x18,r.filter);
        put(r.asset,0x20,r.building);
        put(r.asset,0x28,uint64_t{3});
        put(r.standard,0x10,500u+i);
        put(r.building,0x70,~0u);
        put(r.filter,0x50,0xabu);
        const unsigned flags[]{0x5c,0x5d,0x69,0x62,0x63};
        for (unsigned j=0;j<5;++j) r.filter[flags[j]]=(i>>j)&1;
    }
    registry.range={indexed,indexed+32};
    build(cache);
    VERIFY(refresh());
    const auto select=reinterpret_cast<Select>(file.base+profile.select);
    for (unsigned i=0;i<16;++i) {
        Byte input[64]{};
        put(input,0x20,0xffffffaBu);
        input[0x34]=static_cast<Byte>(0xbd | ((i&1)<<1) | ((i&2)<<5));
        input[0x35]=static_cast<Byte>(0xfc | (i>>2));
        for (unsigned mask=0;mask<256;++mask) {
            const unsigned id=((i<<1)|1)&~mask;
            const auto expected=id?500u+id:0;
            const auto bits=static_cast<Byte>(mask);
            VERIFY(select(7,input,bits)==expected);
            VERIFY(projected(31,0xabu | (uint64_t{id&1}<<32),(id>>1)&1,(id>>2)&1,
                             (id>>3)&1,(id>>4)&1)==expected);
            VERIFY(Snapshot::select(copy.get(),pass,select,7,input,bits)==expected);
            VERIFY(Snapshot::select(copy.get(),pass,select,31,input,bits)==expected);
            VERIFY(!Snapshot::select(copy.get(),pass,select,65535,input,bits));
            input[0x20]=0xaa;
            VERIFY(select(7,input,bits)==((id&1)?0:expected));
            VERIFY(Snapshot::select(copy.get(),pass,select,8,input,bits)==select(7,input,bits));
            input[0x20]=0xab;
        }
    }
    copy.reset();
    ++pass.generation;
    // C642C0 performs five separate inline scans and then unconditionally
    // queries 18C21. Give each criterion a distinct GUID and bit pattern.
    registry.range={indexed+1,indexed+6};
    const uint32_t masks[]{0x82210581,0x91220982,0xa1241184,0xc1282188,0x89304190};
    for (unsigned j=0;j<5;++j) {
        auto& row=criteriaRows[j+1];
        memset(row.filter,0,sizeof row.filter);
        row.filter[0x5d]=1;
        if (j==4) row.filter[0x69]=1;
        else if (j) {
            row.filter[0x5c]=1;
            put(row.filter,0x50,j);
        }
        put(row.building,0x70,masks[j]);
    }
    build(cache);
    VERIFY(window->refresh(file.base,profile,pass));
    auto five=reinterpret_cast<void(*)(void*)>(file.base+(isSteam?0xc67c60:0xc642c0));
    for (unsigned i=0;i<65536;++i) {
        put(region,0x18,static_cast<uint16_t>(i));
        count=published=0;
        five(current);
        unsigned cursor=0;
        for (unsigned j=0;j<5;++j)
            if (i<limit && (masks[j]&(1u<<i))) {
                VERIFY(cursor<count && observed[cursor]==501+j);
                ++cursor;
            }
        VERIFY(!bad && count==cursor+1 && published==count && observed[cursor]==0x18c21);
    }
    // A matched GUID of zero ends the scan. A nonzero duplicate behind
    // it must not be used. Then reverse the order and observe the hit.
    for (unsigned j=0;j<2;++j) {
        auto& row=criteriaRows[j];
        memset(row.filter,0,sizeof row.filter);
        row.filter[0x5d]=1;
        put(row.standard,0x10,j?501u:0u);
        put(row.building,0x70,~0u);
    }
    registry.range={indexed,indexed+2};
    for (unsigned j=0;j<2;++j) {
        window->clear();
        ++pass.generation;
        build(cache);
        VERIFY(window->refresh(file.base,profile,pass));
        for (auto ordinal:{uint16_t{7},uint16_t{31}}) {
            put(region,0x18,ordinal);
            count=published=0;
            five(current);
            if (guarded && ordinal==31) {
                Snapshot::Match match{};
                window->project(match,file.base,profile,cache,ordinal,0,false,false);
                VERIFY(match.lists[ordinal].first==&match.item &&
                       match.lists[ordinal].last==&match.item+1 &&
                       match.item.guid==(j?501u:0u) && match.item.filter==match.filter);
            }
            const bool found=j && ordinal<limit;
            VERIFY(!bad && count==1u+found && published==count &&
                   observed[count-1]==0x18c21 && (!found || observed[0]==501));
        }
        std::swap(indexed[0],indexed[1]);
    }
    window->clear();
    ++pass.generation;
    registry.range={assets,assets};
    build(cache);
    pass.eligible=~0u;
    VERIFY(refresh());
    VERIFY(copy && !find(pass,0) && !find(pass,31) && cache[0xc0]==0xa5);
    for (unsigned i=0;i<32;++i) VERIFY(!projected(i,key,3,4,5,6));
    copy.reset();
    for (unsigned i=0;i<8;++i) {
        put(cache,24*i+8,uintptr_t{16});
        VERIFY(!refresh() && !copy);
        put(cache,24*i+8,uintptr_t{0});
    }
    VERIFY(refresh());
    registry.range={assets+1,assets};
    VERIFY(!refresh() && !copy);
    registry.range={assets,assets+1};
    assets[0]=nullptr;
    VERIFY(!refresh() && !copy);
    registry.range={};
    if (walkCalls) {
        printf("Region unwind mask=%x failure=%u\n",walked,walkFailure);
        VERIFY(walked==0x3ff && !walkFailure);
    }
    printf("Region building index passed original rebuild and lookup controls\n");
    return 0;
}
}
