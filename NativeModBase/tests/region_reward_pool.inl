namespace reward_regions {
inline RewardPass* propertyOwner{};
const Byte* (*nativeRegion)(void*){};
std::optional<RewardHooks> routes;
unsigned regionHits{};
__declspec(noinline) const Byte* guardRegion(void* asset) {
    auto pc=_ReturnAddress();
    auto property=nativeRegion(asset);
    if (RewardCatalog::Scope::resolving() && pc==routes->resolverReturn(0xd0)) ++regionHits;
    return routes->regionView(property,pc);
}
std::array<const Byte*,3> walkers{};
using Scope=RewardCatalog::Scope;
Scope::Resolver nativeResolve{};
RewardCatalog::Lease currentRows;
bool forward{},lastValid{};
unsigned depth{},deepest{},resolveEntries{};
void dispatch(const void* caller,Byte* output,uint32_t guid,Byte a,Byte b,Byte c,Byte d,Byte e,Byte f) {
    nmb::item_allocation::DivingRewards::resolving(caller,output);
    ++resolveEntries;
    ++depth;
    if (depth>deepest) deepest=depth;
    lastValid=Scope::resolve(currentRows,caller==routes->resolverReturn(0x893),nativeResolve,output,guid,a,b,c,d,e,f);
    --depth;
}
const Byte* (*original)(void*){};
unsigned hits{},unredirected{};
uint16_t observedParticipant{};
bounds::WalkCall::Target native{};
__declspec(noinline) const Byte* walk(void* asset) {
    auto property=native(asset);
    if (!property) return nullptr;
    auto pc=_ReturnAddress();
    if (std::find(walkers.begin(),walkers.end(),pc)==walkers.end()) return nullptr;
    ++hits;
    return Scope::project(property);
}
const Byte* get(void* asset) {
    auto property=original(asset);
    if (!property) return nullptr;
    auto pc=_ReturnAddress();
    if (std::find(walkers.begin(),walkers.end(),pc)!=walkers.end()) {
        ++hits;
        // The unedited control walks the eight native cells directly.
        ++unredirected;
        return property;
    }
    if (!Scope::resolving() || pc!=routes->resolverReturn(0x9c)) return property;
    ++hits;
    auto tls=reinterpret_cast<Byte*>(*reinterpret_cast<uintptr_t*>(__readgsqword(0x58)));
    observedParticipant=children::read<uint16_t>(tls,0x1574);
    return Scope::pool(property);
}
const uint32_t* zero() {
    static constexpr uint32_t value{};
    return &value;
}

// Capture every registry lookup, including zero GUIDs.
std::array<Byte*,4> reached{};
unsigned visits{};
void observe(Byte* property,uint16_t,void*,uint32_t,void*,Byte) {
    if (visits<reached.size()) reached[visits]=property;
    ++visits;
}
std::array<uint32_t,94> leaves{};
unsigned calls{},copies{},destroyed{};
uint32_t reject{};
Byte* copyCallback(Byte* src,Byte* dst) {
    ++copies;
    memcpy(dst,src,8);
    return dst;
}
bool accept(void*,const uint32_t* guid) {
    if (calls<leaves.size()) leaves[calls]=*guid;
    ++calls;
    return *guid!=reject;
}
void releaseCallback(void*,bool) {++destroyed;}

int enumerate(Byte* image,bool steam,unsigned width,Byte* ordinary=nullptr) {
    const bool expanded=width>8;
    using Expand=void(*)(uint32_t,uint16_t,void*,uint32_t,void*);
    using List=void(*)(void*,uint16_t,void*,uint32_t,void*);
    auto expand=reinterpret_cast<Expand>(image+(steam?0xadde40:0xada4a0));
    auto list=reinterpret_cast<List>(image+(steam?0xaddb00:0xada160));
    uint32_t entries[][3]{{190130,0,0},{190130,1,0}};
    Byte input[0x28]{};
    put(input,0x10,entries);
    put(input,0x18,entries+2);
    auto first=children::read<Byte*>(static_cast<Byte*>(lookup(nullptr,193230)),0x10);
    auto second=children::read<Byte*>(static_cast<Byte*>(lookup(nullptr,193231)),0x10);
    for (bool indirect:{false,true}) {
        visits=hits=walkLookups=0;
        walkLookupSite=image+(indirect?(steam?0xaddbff:0xada25f):(steam?0xaddf1f:0xada57f));
        if (indirect) list(input,0,nullptr,0,nullptr);
        else expand(190130,0,nullptr,0,nullptr);
        walkLookupSite=nullptr;
        VERIFY(walkLookups==(ordinary?0u:width));
        if (ordinary) {
            VERIFY(!hits && visits==1 && reached[0]==ordinary);
            continue;
        }
        VERIFY(hits==1 && visits==(width==32?3u:expanded?2u:1u) && reached[0]==first);
        if (expanded) VERIFY(reached[1]==second);
        if (width==32) VERIFY(reached[2]==first);
    }
    void* methods[]{reinterpret_cast<void*>(copyCallback),nullptr,
        reinterpret_cast<void*>(accept),nullptr,reinterpret_cast<void*>(releaseCallback)};
    auto validate=reinterpret_cast<bool(*)(uint32_t,void*)>(image+(steam?0xa64d90:0xa61440));
    for (auto refused:{UINT32_MAX,190617u,0u}) {
        alignas(16) Byte callback[64]{};
        put(callback,0,methods);
        put(callback,0x38,callback);
        reject=refused;
        calls=copies=destroyed=hits=0;
        leaves.fill(UINT32_MAX);
        bool success=validate(190130,callback);
        VERIFY(copies+1==destroyed && !children::read<Byte*>(callback,0x38));
        if (ordinary) {
            VERIFY(!hits && calls==2 && leaves[0]==190615 && leaves[1]==190617 &&
                success==(refused!=190617));
            continue;
        }
        VERIFY(hits==1);
        auto count=refused==0?1u:(expanded && refused==190617?9u:width);
        VERIFY(calls==count && success==(refused!=0 && (!expanded || refused!=190617)));
        for (unsigned i=0;i<count;++i)
            VERIFY(leaves[i]==(i==1 || i==31?190615u:i==8?190617u:0u));
    }
    return 0;
}

template<class Node,class Visitor> int exercise(Byte* image,bool steam,bool expanded,Byte* reader,Node& root,Byte* context,
                                  Byte* regionData,Byte* asset,Byte* normal,Visitor visitor) {
    Node group{0,"RewardPools"},stock{0,"Moderate"},north{0,"North"},last{0,"Extra23"},
         first{0,"RewardPool","193230"},second{0,"RewardPool","193231"};
    auto saved=root.child;
    root.child=&group;
    group.child=&stock;
    stock.next=&north;
    north.next=&last;
    stock.child=&first;
    last.child=north.child=&second;
    RegionTable names;
    for (unsigned i=0;i<24;++i) {
        NmbRegionAddition row{"Creator","North"};
        if (i) sprintf_s(row.name,"Extra%u",i);
        row.id=static_cast<uint16_t>(12+i);
        row.ordinal=static_cast<uint16_t>(8+i);
        VERIFY(names.append(&row,1));
    }
    Byte base[0x38]{},child[0x38]{},owner[0x50]{},mid[0x50]{},ancestor[0x50]{};
    auto table=image+(steam?0x52ef7f0:0x52ec160);
    auto read=children::read<Byte(*)(Byte*,Byte*)>(table,8);
    auto parse=[&](Byte* prop,const RegionalRewards* parent) {
        PoolCursor guard(reader);
        put(prop,0,table);
        put(prop,0x30,UINT64_MAX);
        if (!read(prop,reader) || !guard.restored()) return std::unique_ptr<RegionalRewards>{};
        auto result=RegionalRewards::decode(image,steam,reader,names,prop,parent);
        if (!guard.restored() || children::read<uint64_t>(prop,0x30)!=UINT64_MAX) result.reset();
        return result;
    };
    auto parent=parse(base,nullptr);
    RewardCatalog chain(image,steam,names);
    VERIFY(chain.decode(base,reader));
    VERIFY(parent && children::read<uint32_t>(base,0x14)==193230);
    RewardCatalog retiringPass(image,steam,names);
    bool interrupted{},premature{};
    const std::function<void()> retireDuringRead=[&] {
        std::thread retireWorker([&] {
            retiringPass.retire(base);
            premature=bool(retiringPass.finish());
            interrupted=true;
        });
        retireWorker.join();
    };
    duringNumber=&retireDuringRead;
    auto staleRead=retiringPass.decode(base,reader);
    duringNumber=nullptr;
    VERIFY(interrupted && !premature && !staleRead);
    VERIFY(retiringPass.decode(base,reader) && retiringPass.finish());
    RewardCatalog current(image,steam,names),recursive(image,steam,names);
    VERIFY(current.decode(base,reader) && recursive.decode(base,reader));
    bind(ancestor,0x2ba,base);
    bind(mid,0x2bd,normal);
    put(mid,0x40,ancestor);
    put(owner,0x40,mid);
    put(child,8,owner);
    root.child=nullptr;
    VERIFY(!parse(child,nullptr));
    RewardCatalog orphan(image,steam,names);
    VERIFY(!orphan.decode(child,reader) && !orphan.finish());
    VERIFY(current.decode(child,reader));
    auto inherited=parse(child,parent.get());
    VERIFY(inherited && children::read<uint32_t>(child,0x14)==193230);
    auto at=[](const Byte* view,unsigned i){return children::read<uint32_t>(view,0x10+4*i);};
    RegionalRewards::Walk inheritedView(*inherited);
    VERIFY(!inheritedView.project(base) && at(inheritedView.project(child),8)==193231 &&
           at(inheritedView.project(child),31)==193231);
    put(owner,0x40,ancestor);
    root.child=&group;
    last.child=nullptr;
    second.value="0";
    first.value=nullptr;
    auto cleared=parse(child,parent.get());
    VERIFY(cleared);
    RegionalRewards::Walk clearedView(*cleared);
    VERIFY(!at(clearedView.project(child),8) && at(clearedView.project(child),31)==193231);
    RegionalRewards::Walk scratch;
    VERIFY(!clearedView.enumerate(base,scratch,UINT32_MAX));
    for (auto mask:{0u,1u<<8,1u<<31,(1u<<8)|(1u<<31),0u}) {
        auto row=clearedView.enumerate(child,scratch,mask);
        unsigned length=8;
        VERIFY(row && row!=clearedView.project(child) && !memcmp(row+0x10,child+0x10,32));
        if (mask&(1u<<8)) VERIFY(!at(row,length++)); // An active null still reaches the predicate.
        if (mask&(1u<<31)) VERIFY(at(row,length++)==193231);
        VERIFY(children::read<uint32_t>(row,0)==length && !at(row,length));
        VERIFY(!at(clearedView.project(child),8) && at(clearedView.project(child),31)==193231);
    }
    names.rows[0].owner[0]='X';
    VERIFY(!parse(child,parent.get()));
    names.rows[0].owner[0]='C';
    second.value="193230";
    last.child=&second;
    north.child=nullptr;
    auto selected=parse(child,parent.get());
    VERIFY(selected);
    VERIFY(current.decode(child,reader) && recursive.decode(child,reader));
    VERIFY(chain.decode(child,reader));
    current.retire(base);
    auto complete=current.finish();
    VERIFY(complete && !current.finish() && !current.decode(child,reader));
    root.child=saved;
    bind(asset,0x2ba,child);
    auto getter=reinterpret_cast<decltype(original)>(image+(steam?0x2025c90:0x20222e0));
    using Resolve=Scope::Resolver;
    auto resolve=reinterpret_cast<Resolve>(image+(steam?0xf6c530:0xf68b90));
    auto tls=reinterpret_cast<Byte*>(*reinterpret_cast<uintptr_t*>(__readgsqword(0x58)));
    auto prior=children::read<uint16_t>(regionData,0x18);
    VERIFY(!children::read<uintptr_t>(tls,0x1580));
    put(tls,0x1580,context);
    VERIFY(!Scope::select(child) && getter(asset)==child);
    auto resolveWith=[&](RewardCatalog::Lease rows,uint16_t ordinal,uint32_t expected,bool valid,unsigned regional=1) {
        currentRows=std::move(rows);
        deepest=resolveEntries=0;
        alignas(16) Byte request[0x130]{},buffer[12]{};
        put(request,0,buffer);
        put(request,8,buffer);
        put(request,16,buffer+12);
        put(regionData,0x18,ordinal);
        hits=0;
        regionHits=0;
        resolve(request,190130,0,0,0,0,0,0);
        currentRows.reset();
        if (regionHits!=(missing?0u:regional) || depth || !resolveEntries || Scope::select(child)) return false;
        return lastValid==valid && hits==regional && children::read<Byte*>(request,8)==buffer+(expected?12:0) &&
            children::read<uint32_t>(buffer,4)==expected;
    };
    auto check=[&](uint16_t ordinal,uint32_t expected) {
        return resolveWith(complete,ordinal,expected,true);
    };
    VERIFY(check(1,190615));
    VERIFY(check(8,190617));
    VERIFY(check(31,190615));
    // 190130 -> 193230 -> 192728. Make that second root regional too.
    // The catalog disappears during the first registry query. Recursion
    // must keep its lease through 193231 -> 192729 -> 190617.
    auto nextPool=static_cast<Byte*>(lookup(nullptr,192728));
    auto ordinaryRoot=children::read<Byte*>(nextPool,0x10);
    bind(nextPool,0x2ba,base);
    put(nextPool,10,uint16_t{0x2bd});
    put(nextPool,0x18,ordinaryRoot);
    put(nextPool,0x28,uint64_t{2});
    auto both=chain.finish();
    VERIFY(both);
    std::weak_ptr<const RewardCatalog::Snapshot> heldChain=both;
    duringRegion=+[]{duringRegion=nullptr;currentRows.reset();};
    VERIFY(resolveWith(std::move(both),31,190617,true,2));
    VERIFY(!duringRegion && heldChain.expired() && deepest==3 && resolveEntries==3);
    VERIFY(resolveWith(complete,31,0,false,2) && deepest==2);
    bind(nextPool,0x2bd,ordinaryRoot);
    VERIFY(check(31,190615));
    VERIFY(check(9,0) && check(32,0) && check(32767,0) && check(32768,0) && check(65535,0));
    auto exerciseWalk=[&](RewardCatalog::Lease rows,unsigned width,Byte* ordinary=nullptr) {
        Scope frame(std::move(rows));
        return enumerate(image,steam,expanded?width:8,ordinary)==0 && frame.valid();
    };
    VERIFY(!Scope::project(child) && !complete->lookup(base));
    VERIFY(exerciseWalk(complete,32));
    // Direct queries never receive a compact projection.
    VERIFY(getter(asset)==child);
    // Reuse the same native address and machine code across all lengths.
    // Extra23 remains in the XML even when its name is unregistered.
    root.child=&group;
    first.value="193230";
    north.child=&second;
    second.value="193231";
    last.child=&first;
    bind(asset,0x2ba,base);
    RewardCatalog::Lease stockRows,extraRows;
    for (unsigned count=0;count<=24;++count) {
        names.count=count;
        auto row=parse(base,nullptr);
        VERIFY(row);
        RewardCatalog pass(image,steam,names);
        VERIFY(pass.decode(base,reader));
        auto snapshot=pass.finish();
        VERIFY(snapshot && exerciseWalk(snapshot,8+count));
        if (count!=0 && count!=24) {
            Scope selecting(snapshot);
            auto view=Scope::select(base);
            VERIFY(view && selecting.valid() && at(view,8)==193231 && !at(view,31));
        }
        if (!count) stockRows=snapshot;
        if (count==24) extraRows=snapshot;
    }
    {
        std::weak_ptr<const RewardCatalog::Snapshot> oldPass=stockRows;
        {
            Scope outer(std::move(stockRows));
            VERIFY(!oldPass.expired() && enumerate(image,steam,8)==0);
            auto held=Scope::select(base);
            VERIFY(held && !at(held,31) && at(held,1)==193230);
            bool isolated{};
            const Byte* concurrent{};
            std::thread otherPass([&] {
                if (Scope::project(base)) return;
                Scope newer(extraRows);
                concurrent=Scope::select(base);
                auto projection=Scope::project(base);
                isolated=projection && children::read<uint32_t>(projection,0)==32 &&
                    at(projection,31)==193230 && newer.valid();
            });
            {
                Scope nested(extraRows);
                auto projection=Scope::select(base);
                otherPass.join();
                VERIFY(projection && projection==concurrent && projection!=held &&
                    at(projection,31)==193230 && !at(held,31) && nested.valid());
                for (int ordinal=-32768;ordinal<=32767;++ordinal) {
                    put(regionData,0x18,static_cast<uint16_t>(ordinal));
                    auto guarded=RegionalRewards::selectionRegion(regionData);
                    put(regionData,0x18,uint16_t{0xffff});
                    auto index=children::read<uint16_t>(guarded,0x18);
                    VERIFY(guarded!=regionData && index==(ordinal>=0 && ordinal<32?ordinal:32));
                    auto guid=at(projection,index);
                    VERIFY(guid==(ordinal==1 || ordinal==31?193230u:ordinal==8?193231u:0u));
                }
            }
            VERIFY(Scope::select(base)==held);
            VERIFY(isolated && outer.valid());
            VERIFY(exerciseWalk(extraRows,32));
            {
                Scope missingRow(extraRows);
                auto stockView=Scope::select(child);
                VERIFY(stockView && !missingRow.valid() && !Scope::project(child));
                VERIFY(!memcmp(stockView+0x10,child+0x10,32) && !at(stockView,8) && !at(stockView,32));
            }
            VERIFY(enumerate(image,steam,8)==0 && outer.valid());
        }
        VERIFY(oldPass.expired() && !Scope::project(base));
    }
    bind(asset,0x2ba,child);
    root.child=saved;
    VERIFY(exerciseWalk(complete,32));
    // Link two distinct 2BA properties. Only North in the nested
    // property has a GUID. Keep its extra row after the source goes away.
    root.child=&group;
    group.child=&north;
    north.next=nullptr;
    auto inner=parse(base,nullptr);
    VERIFY(recursive.decode(base,reader));
    root.child=saved;
    VERIFY(inner);
    auto slot=children::read<Byte*(*)(Byte*,void*)>(table,0x40);
    auto destroy=children::read<void*(*)(Byte*,unsigned)>(table,0);
    auto issued=child_test::issued,freed=child_test::released;
    bool pendingRejected{};
    auto clone=recursive.clone(base,owner,[&](Byte* p,void* o) {
        pendingRejected=!recursive.finish();
        return slot(p,o);
    });
    VERIFY(pendingRejected);
    VERIFY(clone && clone!=base && children::read<void*>(clone,8)==owner &&
           !memcmp(clone+0x10,base+0x10,32) && child_test::intact());
    VERIFY(!inner->copyTo(child,clone,owner) && !inner->copyTo(base,clone,mid));
    put(clone,0x10,1u);
    VERIFY(!inner->copyTo(base,clone,owner));
    put(clone,0x10,0u);
    auto copied=inner->copyTo(base,clone,owner);
    VERIFY(copied);
    inner.reset();
    memset(base,0xcd,sizeof base);
    recursive.retire(base);
    auto joined=recursive.finish();
    VERIFY(joined && !joined->lookup(base) && joined->lookup(clone));
    auto linked=static_cast<Byte*>(lookup(nullptr,193230));
    auto previous=children::read<Byte*>(linked,0x10);
    bind(linked,0x2ba,clone);
    void* methods[]{reinterpret_cast<void*>(copyCallback),nullptr,
        reinterpret_cast<void*>(accept),nullptr,reinterpret_cast<void*>(releaseCallback)};
    auto validate=reinterpret_cast<bool(*)(uint32_t,void*)>(image+(steam?0xa64d90:0xa61440));
    for (auto refused:{UINT32_MAX,190617u}) {
        alignas(16) Byte callback[64]{};
        put(callback,0,methods);
        put(callback,0x38,callback);
        reject=refused;
        calls=copies=destroyed=hits=0;
        leaves.fill(UINT32_MAX);
        Scope visit(joined);
        bool success=validate(190130,callback);
        VERIFY(visit.valid());
        bool stopped=expanded && refused==190617;
        VERIFY(success!=stopped && hits==(expanded && !stopped?3u:2u));
        VERIFY(calls==(stopped?10u:expanded?94u:15u) && copies+1==destroyed);
        for (unsigned i=0;i<calls;++i)
            VERIFY(leaves[i]==(expanded && (i==9 || i==39 || i==70)?190617u:0u));
    }
    bind(linked,0x2bd,previous);
    joined.reset();
    copied.reset();
    destroy(clone,1);
    VERIFY(child_test::intact() && child_test::issued==issued+1 && child_test::released==freed+1);
    VERIFY(exerciseWalk(complete,32));
    VERIFY(getter(asset)==child);
    // A missing catalog keeps the eight native cells and empties extras.
    // The ordinary pool on this same asset would instead produce 190617.
    put(asset,10,uint16_t{0x2bd});
    put(asset,0x18,normal);
    put(asset,0x28,uint64_t{2});
    VERIFY(exerciseWalk(complete,32,normal));
    VERIFY(check(31,190615));
    VERIFY(check(9,0) && check(32,0) && check(0xffff,0));
    VERIFY(extraRows && !extraRows->lookup(child));
    for (auto absent:{RewardCatalog::Lease{},extraRows}) {
        VERIFY(resolveWith(absent,1,190615,false));
        VERIFY(resolveWith(absent,31,0,false));
        VERIFY(resolveWith(absent,0x8000,0,false));
    }
    // The registry runs between the two native getters, while RBX still
    // holds the outer stock view. A nested missing row must not replace it.
    static bool nestedStock{};
    static Resolve again{};
    again=resolve;
    for (bool outerValid:{false,true}) {
        nestedStock=false;
        duringRegion=+[] {
            duringRegion=nullptr;
            currentRows.reset();
            auto target=static_cast<Byte*>(lookup(nullptr,190130));
            auto previousProperty=children::read<Byte*>(target,0x10);
            alignas(8) Byte innerProperty[0x30]{};
            put(innerProperty,0x14,193231u);
            put(target,0x10,innerProperty);
            alignas(16) Byte other[0x130]{},itemBuffer[12]{};
            put(other,0,itemBuffer);
            put(other,8,itemBuffer);
            put(other,16,itemBuffer+12);
            again(other,190130,0,0,0,0,0,0);
            put(target,0x10,previousProperty);
            nestedStock=!lastValid && children::read<Byte*>(other,8)==itemBuffer+12 &&
                children::read<uint32_t>(itemBuffer,4)==190617;
        };
        VERIFY(resolveWith(outerValid?complete:RewardCatalog::Lease{},1,190615,outerValid,2));
        VERIFY(nestedStock && !duringRegion && deepest==3);
    }
    // A region lookup without a preceding projection cannot authorize
    // the compact sentinel against an eight-cell native property.
    auto unpaired=+[](Byte* output,uint32_t,Byte,Byte,Byte,Byte,Byte,Byte) {
        put(output,0x18,uint16_t{0xffff});
        put(output,0,Scope::region(output));
    };
    alignas(8) Byte testRegion[0x20]{};
    put(testRegion,0,child);
    VERIFY(!Scope::resolve(complete,false,unpaired,testRegion,0,0,0,0,0,0,0));
    VERIFY(!children::read<Byte*>(testRegion,0) && !Scope::region(regionData));
    // Reusing a vector outside the sole native recursive call must not
    // attribute the independent request's failure to the outer request.
    auto reuseOutput=+[](Byte* output,uint32_t,Byte,Byte,Byte,Byte,Byte,Byte) {
        auto miss=+[](Byte* vector,uint32_t,Byte,Byte,Byte,Byte,Byte,Byte) {
            (void)Scope::region(vector);
        };
        bool result=Scope::resolve({},false,miss,output,0,0,0,0,0,0,0);
        put(output,0,result?1u:2u);
    };
    VERIFY(Scope::resolve(complete,false,reuseOutput,testRegion,0,0,0,0,0,0,0));
    VERIFY(children::read<uint32_t>(testRegion,0)==2u);
    auto regionGetter=reinterpret_cast<decltype(nativeRegion)>(image+(steam?0x2026190:0x20227e0));
    VERIFY(regionGetter(regionAsset)==regionData && !RegionalRewards::selectionRegion(nullptr));
    missing=true;
    VERIFY(check(31,190617));
    missing=false;
    VERIFY(check(31,190615));
    VERIFY(expanded?unredirected==0:unredirected>0);
    VERIFY(!Scope::select(child));
    put(regionData,0x18,prior);
    // Drive the original visitor generator through the real specialist
    // selector and resolver. The ordinary pool alone produces 190617.
    VERIFY(prior==8);
    root.child=&group;
    group.child=&north;
    north.next=nullptr;
    north.child=&first;
    alignas(8) Byte prototype[0x38]{};
    bind(ancestor,0x2ba,prototype);
    put(owner,0x40,ancestor);
    RewardPass phases(steam);
    RewardPass::Sample empty{owner,owner,mid,nullptr,nullptr,0,0};
    RewardPass::Sample running{owner,owner,mid,ancestor,ancestor,1,0};
    RewardPass::Sample joinedRows{owner,owner,mid,ancestor,ancestor,0,0};
    const unsigned startPc=steam?0xa67f04:0xa645b4,finishPc=steam?0xa67f0c:0xa645bc;
    const unsigned directPc=steam?0xa69fa3:0xa66653;
    VERIFY(!phases.start(image,names,directPc,empty) && !phases.start(image,names,startPc,running));
    auto noWork=phases.start(image,names,startPc,empty);
    VERIFY(noWork && !phases.started(noWork,joinedRows) && !phases.capture());
    auto invalid=running;
    invalid.done=2;
    auto badPass=phases.start(image,names,startPc,empty);
    VERIFY(!phases.started(badPass,invalid) && !phases.capture());
    const unsigned shift=steam?0x39b0u:0u;
    const unsigned joinPc=0x2037edeu+shift;
    auto drained=running;
    drained.issued=drained.done=2;
    const unsigned firstReadPc=0x20448e0u+shift,secondReadPc=0x2044b7au+shift,inheritPc=0x2044ea5u+shift;
    using Job=RewardPass::Job;
    auto schedule=[&](unsigned pc) {
        Job job{prototype,mid,owner,child,pc==firstReadPc?0u:pc==secondReadPc?1u:2u};
        phases.enqueue(phases.capture(),job);
        return job;
    };
    auto loadOnce=[&](unsigned pc,bool ok=true) {
        RewardPass::Dispatch oneLoadJob(phases,schedule(pc));
        RewardPass::Load oneLoad(phases,pc,ancestor);
        oneLoad.returned(ok);
    };

    {
        auto stale=phases.start(image,names,startPc,empty);
        RewardPass::Dispatch oldLoadJob(phases,schedule(firstReadPc));
        RewardPass::Load oldLoad(phases,firstReadPc,ancestor);
        auto fresh=phases.start(image,names,startPc,empty);
        VERIFY(fresh && stale!=fresh && phases.started(fresh,running));
        loadOnce(firstReadPc);
        {
            RewardPass::Dispatch freshLoadJob(phases,schedule(secondReadPc));
            RewardPass::Load freshLoad(phases,secondReadPc,ancestor);
            VERIFY(!phases.finish(fresh,finishPc,joinedRows));
            freshLoad.returned(true);
        }
        RewardPass::Operation unseen(phases,ancestor,child);
        VERIFY(!unseen.ticket() && phases.capture()==fresh && !phases.release(child));
        VERIFY(!phases.finish(fresh,finishPc,joinedRows) && phases.join(fresh,joinPc,drained));
        VERIFY(phases.finish(fresh,finishPc,joinedRows));
    }
    for (unsigned badJob=0;badJob<9;++badJob) {
        auto producerPass=phases.start(image,names,startPc,empty);
        VERIFY(producerPass && phases.started(producerPass,running));
        const Job submitted{prototype,mid,owner,child,0u};
        VERIFY(phases.enqueue(producerPass,submitted));
        auto incoming=submitted;
        if (badJob==0) incoming.buffer=child;
        if (badJob==1) incoming.worker=child;
        if (badJob==2) incoming.argument=owner;
        if (badJob==3) incoming.kind=1;
        if (badJob==4) incoming.address=child;
        if (badJob==5) VERIFY(!phases.enqueue(producerPass,submitted));
        if (badJob==6) {
            auto next=phases.start(image,names,startPc,empty);
            VERIFY(next && phases.started(next,running) && !phases.enqueue(producerPass,submitted));
        }
        RewardPass::Dispatch executing(phases,incoming);
        if (badJob==7) {
            RewardPass::Load wrongSite(phases,secondReadPc,ancestor);
        }
        if (badJob==8) {
            RewardPass::Dispatch duplicate(phases,incoming);
        }
        VERIFY(!phases.capture());
    }
    {
        auto producerPass=phases.start(image,names,startPc,empty);
        Job job{prototype,mid,owner,child,0u};
        VERIFY(producerPass && phases.started(producerPass,running) && phases.enqueue(producerPass,job));
        bool inheritedTicket=false;
        std::thread consumer([&]{
            RewardPass::Dispatch executing(phases,job);
            inheritedTicket=RewardPass::Dispatch::producer(phases)==producerPass;
            RewardPass::Load firstLoader(phases,firstReadPc,ancestor);
            firstLoader.returned(true);
        });
        consumer.join();
        VERIFY(inheritedTicket);
        loadOnce(secondReadPc);
        VERIFY(phases.enqueue(producerPass,Job{prototype,mid,owner,child,2u}));
        VERIFY(!phases.join(producerPass,joinPc,drained) && !phases.capture());
    }
    for (unsigned joinFault=0;joinFault<9;++joinFault) {
        auto checkPass=phases.start(image,names,startPc,empty);
        VERIFY(checkPass && phases.started(checkPass,running));
        auto sample=drained;
        loadOnce(firstReadPc,joinFault!=0);
        loadOnce(joinFault==1?firstReadPc:secondReadPc);
        if (joinFault==2) ++sample.issued;
        if (joinFault==3) sample.issued=sample.done=3;
        if (joinFault==4) sample=joinedRows;
        if (joinFault==5) sample.worker=child;
        if (joinFault==6) loadOnce(inheritPc);
        if (joinFault==7) sample.local=child;
        VERIFY(!phases.join(checkPass,joinFault==8?0x2042ffeu+shift:joinPc,sample));
        VERIFY(!phases.capture() && !phases.finish(checkPass,finishPc,joinedRows));
    }
    for (unsigned attempt=0;attempt<6;++attempt) {
        auto valid=phases.start(image,names,startPc,empty);
        VERIFY(valid && phases.started(valid,running));
        auto observe=[&] {
            RewardPass::Operation unscoped(phases,ancestor,child);
            return !unscoped.ticket() && !phases.capture() && !phases.release(child);
        };
        if (!attempt) { VERIFY(observe()); }
        else {
            RewardPass::Dispatch outerJob(phases,schedule(firstReadPc));
            RewardPass::Load outer(phases,firstReadPc,ancestor);
            if (attempt==5) {
                outer.returned(true);
                VERIFY(observe());
            } else if (attempt==4) {
                RewardPass::Dispatch nestedOnly(phases,schedule(inheritPc));
                VERIFY(observe());
            } else if (attempt==3) {
                bool rejected=false;
                std::thread other([&]{rejected=observe();});
                other.join();
                VERIFY(rejected);
            } else {
                RewardPass::Dispatch nestedLoadJob(phases,schedule(inheritPc));
                RewardPass::Load nestedLoad(phases,attempt==1?directPc:inheritPc,attempt==2?mid:ancestor);
                VERIFY(observe());
            }
        }
    }
    for (bool nested:{false,true}) {
        auto canceled=phases.start(image,names,startPc,empty);
        RewardPass::Dispatch firstJob(phases,schedule(firstReadPc));
        RewardPass::Load firstFrame(phases,firstReadPc,ancestor);
        RewardPass::Operation startedRead(phases,ancestor,prototype);
        root.child=&group;
        first.value="193230";
        VERIFY(startedRead.ticket()==canceled && parse(prototype,nullptr) &&
               canceled->decode(prototype,reader) && canceled->populated(prototype));
        if (nested) {
            RewardPass::Dispatch otherJob(phases,schedule(secondReadPc));
            RewardPass::Load otherFrame(phases,secondReadPc,ancestor);
            VERIFY(phases.capture()==canceled && !startedRead.complete(true));
        } else {
            firstFrame.returned(true);
            VERIFY(phases.capture()==canceled && !startedRead.complete(true));
        }
        VERIFY(!phases.capture() && phases.release(prototype)==canceled);
    }
    for (bool copy:{false,true}) {
        auto canceled=phases.start(image,names,startPc,empty);
        RewardPass::Dispatch job(phases,schedule(firstReadPc));
        RewardPass::Load frame(phases,firstReadPc,ancestor);
        unsigned releases{};
        auto invalidate=[&](Byte* p) {
            if (phases.release(p)==canceled) ++releases;
            SetLastError(218);
        };
        if (copy) {
            VERIFY(phases.readProperty(prototype,reader,read) && canceled->populated(prototype));
            auto detachedCopy=phases.cloneProperty(prototype,owner,[&](Byte* p,void* o) {
                auto result=slot(p,o);
                invalidate(p);
                return result;
            });
            VERIFY(GetLastError()==218 && detachedCopy && !canceled->populated(detachedCopy));
            destroy(detachedCopy,1);
        } else {
            VERIFY(phases.readProperty(prototype,reader,[&](Byte* p,Byte* r) {
                auto result=read(p,r);
                invalidate(p);
                return result;
            }));
        }
        VERIFY((copy || GetLastError()==218) && releases==1 && !phases.capture() && !canceled->populated(prototype));
    }
    {
        auto actual=phases.start(image,names,startPc,empty);
        RewardPass::Dispatch job(phases,schedule(firstReadPc));
        RewardPass::Load frame(phases,firstReadPc,ancestor);
        propertyOwner=&phases;
        VERIFY(read(prototype,reader) && actual->populated(prototype));
        auto nativeCopy=slot(prototype,owner);
        VERIFY(nativeCopy && actual->populated(nativeCopy));
        destroy(nativeCopy,1);
        VERIFY(!actual->populated(nativeCopy) && phases.capture()==actual && !phases.release(nativeCopy));
        propertyOwner=nullptr;
        VERIFY(phases.release(prototype)==actual);
        frame.returned(true);
    }
    auto aborted=phases.start(image,names,startPc,empty);
    {
        RewardPass::Dispatch readLoadJob(phases,schedule(firstReadPc));
        RewardPass::Load readLoad(phases,firstReadPc,ancestor);
        RewardPass::Operation reading(phases,ancestor,child);
        VERIFY(reading.ticket()==aborted);
    }
    VERIFY(!phases.capture() && phases.release(child)==aborted);
    auto interruptedPass=phases.start(image,names,startPc,empty);
    RewardPass::Dispatch interruptedLoadJob(phases,schedule(secondReadPc));
    RewardPass::Load interruptedLoad(phases,secondReadPc,ancestor);
    RewardPass::Operation late(phases,ancestor,child);
    VERIFY(late.ticket()==interruptedPass && phases.release(child)==interruptedPass && !phases.capture());
    auto unknown=phases.start(image,names,startPc,empty);
    RewardPass::Dispatch unknownLoadJob(phases,schedule(inheritPc));
    RewardPass::Load unknownLoad(phases,inheritPc,ancestor);
    RewardPass::Operation unbound(phases,ancestor,child,true);
    VERIFY(unknown && !unbound.ticket() && !phases.capture());
    auto priorPass=phases.start(image,{},steam?0xe139c:0xe0424,empty);
    auto completed=running;
    completed.done=completed.issued;
    VERIFY(priorPass && phases.started(priorPass,completed));
    loadOnce(firstReadPc);
    loadOnce(secondReadPc);
    VERIFY(phases.join(priorPass,joinPc,drained));
    VERIFY(!phases.finish(priorPass,finishPc,joinedRows));
    VERIFY(phases.finish(priorPass,steam?0xe14cd:0xe0555,joinedRows));
    RewardCatalog::Lease beforeReload;
    enum class Input {Direct,Inherited,Cleared};
    for (auto scenario:{Input::Direct,Input::Inherited,Input::Cleared}) {
        auto ticket=phases.start(image,names,startPc,empty);
        VERIFY(ticket && ticket==phases.capture() && ticket!=priorPass);
        VERIFY(!phases.pin(priorPass,joinedRows) && !phases.started(priorPass,running));
        if (beforeReload) VERIFY(phases.release(prototype)==priorPass);
        {
            loadOnce(firstReadPc);
            loadOnce(secondReadPc);
            RewardPass::Dispatch loaderJob(phases,schedule(inheritPc));
            RewardPass::Load loader(phases,inheritPc,ancestor);
            RewardPass::Operation reading(phases,ancestor,prototype);
            VERIFY(reading.ticket()==ticket);
            VERIFY(phases.started(ticket,running) && !phases.pin(ticket,joinedRows));
            VERIFY(!phases.finish(ticket,finishPc,joinedRows));
            auto& pass=*ticket;
            root.child=&group;
            first.value="193230";
            auto source=parse(prototype,nullptr);
            VERIFY(source && reading.complete(pass.decode(prototype,reader)) && !reading.complete(true));
            if (beforeReload) {
                RewardPass::Ticket retired;
                std::thread oldWorker([&]{retired=phases.release(child);});
                oldWorker.join();
                VERIFY(retired==priorPass && phases.capture()==ticket && !phases.release(child));
            }
            unsigned copiesSeen{},dropsSeen{};
            SetLastError(212);
            auto copiedProperty=phases.cloneProperty(prototype,owner,[&](Byte* p,void* o) {
                if (GetLastError()==212 && p==prototype && o==owner) ++copiesSeen;
                auto result=slot(p,o);
                SetLastError(213);
                return result;
            });
            VERIFY(GetLastError()==213 && copiesSeen==1 && copiedProperty && pass.populated(copiedProperty));
            SetLastError(214);
            auto dropped=phases.destroyProperty(copiedProperty,1,[&](Byte* p,unsigned flags) {
                if (GetLastError()==214 && p==copiedProperty && flags==1 &&
                    !pass.populated(p) && !phases.release(p)) ++dropsSeen;
                destroy(p,flags);
                SetLastError(215);
                return static_cast<void*>(owner);
            });
            VERIFY(GetLastError()==215 && dropped==owner && dropsSeen==1 && phases.capture()==ticket);
            const auto direct=scenario==Input::Direct;
            put(child,8,direct?nullptr:owner);
            if (scenario==Input::Inherited) root.child=nullptr;
            if (scenario==Input::Cleared) first.value="0";
            if (direct) VERIFY(!late.complete(true) && phases.capture()==ticket);
            PoolCursor cursor(reader);
            unsigned readsSeen{};
            SetLastError(216);
            // Exercise the installed reader through publication and the
            // original reward resolver as well as the ABI control below.
            if (direct) {
                propertyOwner=&phases;
                auto result=read(child,reader);
                propertyOwner=nullptr;
                VERIFY(result && cursor.restored() && pass.populated(child));
            } else {
                auto parsed=phases.readProperty(child,reader,[&](Byte* p,Byte* xmlReader) -> Byte {
                    if (GetLastError()==216 && p==child && xmlReader==reader) ++readsSeen;
                    auto ok=read(p,xmlReader);
                    SetLastError(217);
                    return ok?Byte{7}:Byte{};
                });
                VERIFY(GetLastError()==217 && parsed==7 && readsSeen==1 && cursor.restored() &&
                       pass.populated(child));
            }
            VERIFY(children::read<uint64_t>(child,0x30)==UINT64_MAX);
            VERIFY(!phases.finish(ticket,finishPc,joinedRows));
            loader.returned(true);
        }
        auto completedJobs=drained;
        completedJobs.issued=completedJobs.done=3;
        VERIFY(!phases.join(priorPass,joinPc,completedJobs));
        VERIFY(phases.join(ticket,joinPc,completedJobs) && !phases.join(ticket,joinPc,completedJobs));
        auto mismatch=joinedRows;
        mismatch.local=child;
        VERIFY(!phases.finish(ticket,directPc,joinedRows) && !phases.finish(ticket,finishPc,running));
        VERIFY(!phases.finish(ticket,finishPc,mismatch) && !phases.finish(priorPass,finishPc,joinedRows));
        VERIFY(phases.finish(ticket,finishPc,joinedRows) && !phases.finish(ticket,finishPc,joinedRows));
        VERIFY(!phases.pin(priorPass,joinedRows) && !phases.pin(ticket,running));
        for (auto field:{&RewardPass::Sample::owner,&RewardPass::Sample::cache,&RewardPass::Sample::worker,
                         &RewardPass::Sample::registry,&RewardPass::Sample::local}) {
            auto detached=joinedRows;
            detached.*field=nullptr;
            VERIFY(!phases.pin(ticket,detached));
            detached.*field=child;
            VERIFY(!phases.pin(ticket,detached));
        }
        std::thread delayed([&,old=priorPass]{phases.release(child,&old);});
        delayed.join();
        currentRows=phases.pin(ticket,joinedRows);
        VERIFY(currentRows && currentRows->lookup(child));
        if (beforeReload) VERIFY(at(beforeReload->lookup(child),8)==193230);
        beforeReload=currentRows;
        priorPass=ticket;
        hits=regionHits=0;
        observedParticipant=0xffff;
        VERIFY(visitor(scenario==Input::Cleared?0u:190615u));
        currentRows.reset();
        VERIFY(lastValid && !depth && hits==1 && regionHits==1 && observedParticipant==17);
    }
    VERIFY(!phases.release(base,&priorPass));
    VERIFY(phases.pin(priorPass,joinedRows)==beforeReload);
    VERIFY(phases.release(child)==priorPass && phases.release(prototype)==priorPass);
    VERIFY(!phases.pin(priorPass,joinedRows) && !phases.capture() &&
        beforeReload && !at(beforeReload->lookup(child),8));
    root.child=saved;
    {
        VERIFY(!currentRows);
        hits=regionHits=0;
        observedParticipant=0xffff;
        VERIFY(visitor(0u) && !lastValid && !depth && hits==1 && regionHits==1 && observedParticipant==17);
    }
    bind(asset,0x2bd,normal);
    VERIFY(visitor(190617u));
    VERIFY(children::read<Byte*>(tls,0x1580)==context);
    put(tls,0x1580,uintptr_t{});
    return 0;
}
}
