namespace priority_test {
using namespace nmb::region::priorities;
extern "C" unsigned RunPriority(Byte*,Byte*,Candidate*,Candidate*,Byte*,unsigned,uint32_t*);
unsigned complete() { return 64; }
unsigned rejected() { return 65; }
uint16_t resolve(uint32_t guid) { return static_cast<uint16_t>(guid); }
struct Entry { uint32_t guid,tag,low,high; };
template<class Resolve> concept CanOrder=requires(Table table,Resolve fn,std::span<Record> span) {
    table.order(span,fn);
};
static_assert(!CanOrder<decltype(&resolve)>);
void* moveEntries(void* target,const void* source,size_t size) {
    return memmove(target,source,size);
}
extern "C" unsigned RunPrioritySort(Record*,Record*,ptrdiff_t,const void*,Byte*);
extern "C" unsigned PrioritySortExit();
priorities::Sort nativeSort{};
const Table* active{};
const Sessions* accessors{};
const void* selectedOwner{};
const void* continuation{};
unsigned dispatched{};
unsigned failOrdinal{};
void routed(Record* first,Record* last,ptrdiff_t budget,const void* config) {
    auto confirm=[](uint32_t guid,uint16_t index) {
        if (index==failOrdinal) throw 1;
        return guid==100u+index;
    };
    if (priorities::dispatch(*active,*accessors,confirm,nativeSort,_ReturnAddress(),
            continuation,selectedOwner,first,last,budget,config)) ++dispatched;
}
unsigned finished{},disposed{};
void finish(void*,void*) {++finished;}
void destroy(void*,bool) {++disposed;}
Byte* emptyRange(void*,Byte* destination,bool) {
    static void* methods[]{nullptr,nullptr,reinterpret_cast<void*>(finish),nullptr,
                           reinterpret_cast<void*>(destroy)};
    static auto table=methods;
    static void* range[2]{};
    put(destination,0x38,&table);
    put(destination,0x40,range);
    return destination;
}
int producer(const nmb_test::OfflineImage& file,bool steam,void** methods) {
    auto* base=file.base;
    const unsigned slots[]{steam?0x62d5bb8u:0x62d08e8u,steam?0x62d5b88u:0x62d08b0u};
    Byte owner[0x40]{};
    for (auto slot:slots) VERIFY(install(file,slot,owner+8));
    static Byte source[64]{},target[64]{},sessionProperty[0xb0]{},regionProperty[32]{};
    static Byte profileAsset[64]{},settingsAsset[64]{};
    static Byte foreign[64]{},foreignSession[0xb0]{};
    bind(foreign,0x2c0,foreignSession);
    bind(source,0x2c0,sessionProperty);
    bind(target,0x2bf,regionProperty);
    auto old=methods[3];
    methods[3]=reinterpret_cast<void*>(+[](void*,uint32_t guid)->void* {
        static Byte emptyAsset[64]{};
        if (guid==765) return profileAsset;
        if (guid==0x2bf44) return settingsAsset;
        if (guid==1001 && foreignSession[0x82]) return foreign;
        if (guid==903) return target;
        if (guid==900 || (guid>1000 && guid<1100)) return source;
        if (guid==901) return target;
        if (guid==902) return emptyAsset;
        return nullptr;
    });
    VERIFY(MH_Initialize()==MH_OK);
    VERIFY(MH_CreateHook(base+(steam?0x366cb0:0x3639c0),reinterpret_cast<void*>(emptyRange),
                         nullptr)==MH_OK && MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    using Make=bool(*)(Candidate*,uint32_t,uint16_t,Byte*);
    auto make=reinterpret_cast<Make>(base+(steam?0x18c30f0:0x18bf730));
    Byte context[32]{};
    uint32_t guid=900;
    put(context,0x10,&guid);
    for (unsigned id:{899u,902u,900u}) for (unsigned link:{899u,902u,901u}) {
        put(sessionProperty,0x10,link);
        if (id==900 && link==901) continue;
        Candidate row{0,0,1,0,0xffff,0,0};
        VERIFY(!make(&row,id,0,context) && row.region==0xffff && row.guid==id);
    }
    VERIFY(!finished && !disposed);
    for (unsigned j=0;j<32;++j) for (unsigned k=0;k<8;++k) {
        put(regionProperty,0x18,uint16_t(j));
        sessionProperty[0x82]=uint8_t(k&1);
        sessionProperty[0xa4]=uint8_t(k>>2);
        put(context,0x18,&guid+((k>>1)&1));
        Candidate row{0,0,1,0,0xffff,0,0};
        VERIFY(make(&row,guid,0,context)==bool(k&1));
        VERIFY(row.guid==guid && row.region==j && !row.occupied && !row.bonus);
        VERIFY(row.match==!(k&2) && row.flags==((k&1)?1+((k>>2)<<8):0));
    }
    VERIFY(finished==256 && disposed==256);
    // Exercise both temporary arrays, including reallocation above 46.
    auto hook=[&](size_t offset,auto replacement) {
        auto site=base+offset;
        return MH_CreateHook(site,reinterpret_cast<void*>(replacement),nullptr)==MH_OK &&
            MH_EnableHook(site)==MH_OK;
    };
    VERIFY(hook(steam?0x43d6124:0x43d2844,child_test::acquire));
    VERIFY(hook(steam?0x43d82b0:0x43d49d0,moveEntries));
    VERIFY(hook(steam?0x43d5960:0x43d2080,+[](Byte* p){child_test::release(p,0);}));
    Byte list[0xb8]{},root[0xd0]{},runtime[0x368]{},profile[0xb0]{},config[0xd84]{};
    put(list,0xb0,root);
    put(root,8,profile);
    put(root,0xc8,runtime);
    put(runtime,0x360,config);
    put(profile,0x90,765u);
    bind(profileAsset,0x2c8,config);
    bind(settingsAsset,0x2c2,context);
    using Original=uint32_t*(*)(Byte*,uint32_t*,const uint32_t*);
    auto native=reinterpret_cast<Original>(base+(steam?0x18c4d70:0x18c13b0));
    int32_t values[32]{};
    Table priorities(values);
    Selection selection(base,steam);
    uint32_t ids[102]{};
    put(context,0x10,ids);
    const auto baseline=child_test::issued-child_test::released;
    const auto confirm=[](uint32_t id,uint16_t ordinal){return id==901 && (ordinal==8 || ordinal==31);};
    for (unsigned n:{0u,1u,29u,30u,31u,33u,46u,47u,99u}) {
        for (unsigned j=0;j<n;++j) ids[j]=1000+n-j;
        ids[n]=ids[0];
        ids[n+1]=902;
        put(context,0x18,ids+n+2);
        for (unsigned profileMode:{0u,1u}) {
            config[0xd60]=uint8_t(profileMode);
            put(regionProperty,0x18,uint16_t{7});
            uint32_t result=UINT32_MAX,mask=128;
            VERIFY(native(list,&result,&mask)==&result && result==(n && profileMode?1001u:0u));
            VERIFY(selection.select(list,priorities,mask,confirm)==result);
            for (auto index:{8u,31u}) {
                put(regionProperty,0x18,uint16_t(index));
                VERIFY(selection.select(list,priorities,1u<<index,confirm)==result);
                VERIFY(selection.select(list,priorities,mask,confirm)==0u);
                if (n==31 && profileMode) {
                    // A different asset claims the same ordinal. Skip the
                    // first GUID but release the original 31-row allocation.
                    memcpy(foreignSession,sessionProperty,sizeof foreignSession);
                    put(foreignSession,0x10,903u);
                    VERIFY(selection.select(list,priorities,1u<<index,confirm,Selection::Invalid::Skip)==1002u);
                    memset(foreignSession,0,sizeof foreignSession);
                    VERIFY(child_test::intact() && child_test::issued-child_test::released==baseline);
                }
                if (n) {
                    VERIFY(!selection.select(list,priorities,mask,[](uint32_t,uint16_t){return false;}));
                    VERIFY(!selection.select(list,Table(std::span(values).first(index)),mask,confirm));
                }
            }
            VERIFY(child_test::intact() && child_test::issued-child_test::released==baseline);
            VERIFY(finished==disposed);
        }
    }
    memset(profileAsset,0,sizeof profileAsset);
    memset(settingsAsset,0,sizeof settingsAsset);
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    methods[3]=old;
    for (auto slot:slots) {
        DWORD prior{},ignored{};
        VERIFY(VirtualProtect(base+slot,8,PAGE_READWRITE,&prior));
        put(base,slot,uintptr_t{});
        VERIFY(VirtualProtect(base+slot,8,prior,&ignored));
    }
    return 0;
}
std::span<const Candidate> input;
void supply(Byte*,Byte* destination) {
    auto* data=destination;
    if (input.size()>30) {
        data=child_test::acquire(input.size_bytes());
        put(destination,0,data);
        put(destination,8,static_cast<int>(input.size()));
    }
    if (!input.empty()) memcpy(data,input.data(),input.size_bytes());
    put(destination,0x168,static_cast<int>(input.size()));
}
void dispose(Byte* memory) {child_test::release(memory,0);}
int filters(const nmb_test::OfflineImage& file,bool steam,void** methods) {
    auto* base=file.base;
    auto* code=base+(steam?0x39c0:0);
    using Select=uint32_t*(*)(Byte*,uint32_t*,const uint32_t*);
    auto native=reinterpret_cast<Select>(code+0x18c13b0);
    VERIFY(MH_Initialize()==MH_OK);
    VERIFY(MH_CreateHook(code+0x18bf320,reinterpret_cast<void*>(supply),nullptr)==MH_OK);
    VERIFY(MH_CreateHook(base+(steam?0x43d5960:0x43d2080),
        reinterpret_cast<void*>(dispose),nullptr)==MH_OK && MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    Byte list[0xb8]{},owner[0xd0]{},runtime[0x368]{},profile[0x94]{},config[0xd84]{};
    static Byte asset[64]{};
    bind(asset,0x2c8,config);
    auto old=methods[3];
    methods[3]=reinterpret_cast<void*>(+[](void*,uint32_t id)->void* {
        static Byte emptyAsset[64]{};
        if (id==765) return emptyAsset;
        return id==764?asset:nullptr;
    });
    put(list,0xb0,owner);
    put(owner,8,profile);
    put(owner,0xc8,runtime);
    put(runtime,0x360,config);
    int32_t values[32]{0,2,2,-1,0,2,INT32_MAX,INT32_MIN};
    memcpy(config+0xd64,values,32);
    for (unsigned j=8;j<32;++j) values[j]=values[j%8];
    Table table(values);
    uint32_t seed=17;
    auto next=[&](){seed=1664525u*seed+1013904223u;return seed>>16;};
    const auto liveCount=child_test::issued-child_test::released;
    for (auto count:{0u,1u,7u,29u,30u,31u,32u,63u,133u}) for (unsigned k=0;k<192;++k) {
        put(profile,0x90,k%3==0?(k%2?765u:0u):764u);
        config[0xd60]=k%3==1?0:1;
        uint32_t mask=k%4==0?255u:k%4==1?0u:next()&255;
        Candidate rows[133]{};
        for (unsigned i=0;i<count;++i) {
            rows[i]={1000+i,0,uint8_t(next()&1),uint16_t(next()&0x101),
                     uint16_t(next()%8),uint8_t(next()%5==0),uint8_t(next()&1)};
            if (k%8==0) rows[i]={1000+i,0,0,1,uint16_t(i%8),0,1};
        }
        input={rows,count};
        uint32_t result=UINT32_MAX;
        VERIFY(native(list,&result,&mask)==&result);
        VERIFY(child_test::intact() && child_test::issued-child_test::released==liveCount);
        for (unsigned shift=0;shift<=24;shift+=8) {
            VERIFY(table.select(input,mask<<shift,k%3==2)==result);
            if (shift<24) for (unsigned j=0;j<count;++j) rows[j].region+=8;
        }
        // Keep equal ordinals together so occupancy is preserved.
        uint32_t mixed{};
        auto remap=[k](unsigned j){return j+8*((j+k)%4);};
        for (unsigned j=0;j<8;++j) if (mask&(1u<<j)) mixed|=1u<<remap(j);
        for (unsigned j=0;j<count;++j) rows[j].region=uint16_t(remap(rows[j].region%8));
        VERIFY(table.select(input,mixed,k%3==2)==result);
    }
    input={};
    // Same low bits, independent priorities and occupancy. Reuse the
    // original selector with four distinct stock slots as the oracle.
    Candidate control[]{{801,0,0,1,0,0,1},{802,0,0,1,1,0,1},
                        {803,0,0,1,2,0,1},{804,0,0,1,3,0,1},{805,0,0,1,1,1,1}};
    for (unsigned j=0;j<4;++j) values[j*8]=values[j];
    Table distinct(values);
    input=control;
    for (uint32_t mask=0;mask<16;++mask) {
        uint32_t result{},mapped{};
        VERIFY(native(list,&result,&mask)==&result);
        Candidate high[5]{};
        for (unsigned j=0;j<5;++j) {
            high[j]=control[j];
            high[j].region*=8;
            if (mask&(1u<<control[j].region)) mapped|=1u<<high[j].region;
        }
        VERIFY(distinct.select(high,mapped,true)==result);
        if (mask==6) {
            VERIFY(result==803);
            // Follow the winning GUID into the immediate scheduling path.
            // Keep the delayed, random and TLS paths out of this fixture.
            const auto slot=steam?0x62d5c60u:0x62d0998u;
            Byte manager[0x60]{},state[0x28]{},queue[0x18]{},external[11*16]{};
            put(manager,0x58,state);
            VERIFY(install(file,slot,manager+8));
            put(list,0xa8,queue);
            put(profile,0x90,764u);
            config[0xd60]=1;
            auto schedule=reinterpret_cast<void(*)(Byte*,uint32_t,bool)>(code+0x18bfb70);
            for (int n:{10,11}) {
                put(list,0xa0,n);
                if (n>10) put(list,0,external);
                auto* records=n>10?external:list;
                auto offset=static_cast<size_t>(n-1)*16;
                put(records,offset,result);
                put(queue,8,0u);
                put(queue,16,UINT64_MAX);
                Byte expected[sizeof queue]{};
                memcpy(expected,queue,sizeof queue);
                schedule(list,result,false);
                VERIFY(!memcmp(expected,queue,sizeof queue));
                put(records,offset,802u);
                schedule(list,result,false);
                put(expected,8,result);
                put(expected,16,uint64_t{});
                VERIFY(!memcmp(expected,queue,sizeof queue));
                schedule(list,804,false);
                VERIFY(!memcmp(expected,queue,sizeof queue));
            }
            DWORD prior{},ignored{};
            VERIFY(VirtualProtect(base+slot,8,PAGE_READWRITE,&prior));
            put(base,slot,uintptr_t{});
            VERIFY(VirtualProtect(base+slot,8,prior,&ignored));
        }
    }
    input={};
    Candidate stale{100,0,0,0,32,0,0};
    VERIFY(!table.select({&stale,1},0,false));
    stale.region=31;
    VERIFY(!Table(std::span(values).first(31)).select({&stale,1},0,true));
    methods[3]=old;
    memset(asset,0,sizeof asset);
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    return 0;
}
int lists(Byte* base,bool steam,void** methods) {
    auto sort=reinterpret_cast<priorities::Sort>(base+(steam?0x18f8a30:0x18f5070));
    Sessions sessions(base,steam?nmb::region::sessions::steamLayout:nmb::region::sessions::ubisoftLayout);
    auto ordinal=[&](uint32_t guid) {
        return sessions.resolve(guid,[](uint32_t region,uint16_t index){return region==100u+index;});
    };
    auto assets=[](void*,uint32_t guid)->void* {
        static Byte first[64]{},second[64]{},one[48]{},two[48]{};
        if (guid==34 || guid==135) {
            static Byte noProperty[64]{};
            return noProperty;
        }
        if (guid==0x80000008u) {
            bind(first,0x2c0,one);
            put(one,0x10,131u);
            return first;
        }
        if (guid<33 || guid==35) {
            bind(first,0x2c0,one);
            put(one,0x10,100u+guid);
            return first;
        }
        if (guid>=100 && guid<132) {
            bind(second,0x2bf,two);
            put(two,0x18,static_cast<uint16_t>(guid-100));
            return second;
        }
        return nullptr;
    };
    auto old=methods[3];
    methods[3]=reinterpret_cast<void*>(+assets);
    VERIFY(defense_test::demand(base,steam,sessions)==0);
    VERIFY(MH_Initialize()==MH_OK);
    VERIFY(MH_CreateHook(base+(steam?0x43d82b0:0x43d49d0),
        reinterpret_cast<void*>(moveEntries),nullptr)==MH_OK && MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    auto resolveNative=reinterpret_cast<uint16_t(*)(uint32_t)>(base+(steam?0x18c3700:0x18bfd40));
    VERIFY(resolveNative(32)==8 && resolveNative(33)==8 && resolveNative(8)==8 && resolveNative(31)==31);
    VERIFY(resolveNative(34)==8 && resolveNative(35)==8 && !ordinal(34) && !ordinal(35));
    VERIFY(!ordinal(32) && !ordinal(33) && ordinal(8)==8 && ordinal(31)==31);
    VERIFY(!sessions.resolve(8,[](uint32_t,uint16_t){return false;}));
    int32_t values[32]{-1,4,0,9,7,-4,9,12};
    for (int j=8;j<32;++j) values[j]=100+j;
    Byte config[0xd64+32*4]{};
    memcpy(config+0xd64,values,sizeof values);
    Table stock(std::span<const int32_t>(values,8)),full(values);
    Record collision[]{{32,0,0,0},{8,1,0,0},{33,2,0,0},{7,3,0,0}};
    VERIFY(full.order(collision,ordinal) && collision[0].guid==8 && collision[1].guid==7 &&
        collision[2].guid==32 && collision[3].guid==33);
    unsigned changes{};
    for (unsigned n:{0u,1u,2u,10u,11u,31u,32u,33u,40u,41u,64u,127u,257u}) {
        for (unsigned seed=0;seed<12;++seed) {
            std::array<Record,257> rows{};
            for (unsigned k=0;k<n;++k) {
                unsigned guid=seed==0?1:seed==1?k%8:seed==2?7-k%8:
                    (k*17+seed*3+(k*k>>2))%(seed%2?34u:10u);
                rows[k]={guid,k,0x12340000u+k,~k};
            }
            const auto original=rows;
            auto expected=rows,expanded=rows,heap=rows;
            sort(rows.data(),rows.data()+n,n,config);
            VERIFY(stock.order({expected.data(),n},ordinal));
            if (memcmp(rows.data(),expected.data(),sizeof rows)) {
                fprintf(stderr,"priority order mismatch n=%u seed=%u\n",n,seed);
                return 1;
            }
            VERIFY(full.order({expanded.data(),n},ordinal));
            if (n>32) sort(heap.data(),heap.data()+n,0,config);
            else heap=rows;
            for (bool wide:{false,true}) {
                auto& result=wide?expanded:heap;
                auto& table=wide?full:stock;
                bool seen[257]{};
                int32_t previous=INT32_MAX;
                for (unsigned j=0;j<n;++j) {
                    auto& r=result[j];
                    VERIFY(r.tag<n && !seen[r.tag] && r.low==0x12340000u+r.tag && r.high==~r.tag);
                    seen[r.tag]=true;
                    VERIFY(original[r.tag].guid==r.guid);
                    auto priority=*table.rank(r.guid<32?static_cast<uint16_t>(r.guid):uint16_t{1});
                    VERIFY(priority<=previous);
                    previous=priority;
                }
            }
            if (memcmp(expanded.data(),rows.data(),sizeof rows)) ++changes;
        }
    }
    VERIFY(changes>0);
    // Construct two independent inputs with identical priority sequences.
    // The original sort sees only valid Vanilla GUIDs. Every expanded
    // GUID remains distinct and must stay attached to its own record.
    for (unsigned j=8;j<32;++j) values[j]=values[(j*5+2)%8];
    Table repeated(values);
    for (unsigned n:{32u,33u,41u,97u,257u}) {
        std::array<Record,257> control{},extra{};
        uint32_t covered{};
        for (unsigned j=0;j<n;++j) {
            unsigned guid=8+(7*j)%24;
            covered|=1u<<guid;
            control[j]={(guid*5+2)%8,j,17,~j};
            extra[j]={guid,j,17,~j};
        }
        VERIFY(covered==0xffffff00u);
        const auto before=extra;
        sort(control.data(),control.data()+n,n,config);
        VERIFY(repeated.order({extra.data(),n},ordinal));
        for (unsigned j=0;j<n;++j) {
            VERIFY(control[j].tag<n && !memcmp(&extra[j],&before[control[j].tag],sizeof(Record)));
        }
    }
    auto* entry=base+(steam?0x18ae56c:0x18aabac);
    continuation=entry+8;
    active=&full;
    accessors=&sessions;
    selectedOwner=config;
    VERIFY(MH_CreateHook(reinterpret_cast<void*>(sort),reinterpret_cast<void*>(&routed),
        reinterpret_cast<void**>(&nativeSort))==MH_OK);
    VERIFY(MH_CreateHook(entry+8,reinterpret_cast<void*>(&PrioritySortExit),nullptr)==MH_OK);
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    Byte other[sizeof config];
    memcpy(other,config,sizeof other);
    for (unsigned scenario=0;scenario<10;++scenario) {
        Record rows[97]{};
        for (unsigned j=0;j<97;++j) rows[j]={j%8,j,123,456};
        rows[0].guid=32;
        rows[1].guid=33;
        if (scenario) rows[2].guid=8;
        if (scenario==6 || scenario==9) rows[3].guid=31;
        Record expected[97];
        memcpy(expected,rows,sizeof rows);
        const bool extra=scenario==1 || scenario==6;
        failOrdinal=scenario==5?8:scenario==9?31:0;
        selectedOwner=scenario==3?nullptr:scenario==7?other:config;
        const ptrdiff_t budget=scenario==4?0:scenario==8?96:97;
        const auto count=dispatched;
        if (extra) VERIFY(full.order(expected,ordinal));
        else nativeSort(expected,expected+97,budget,config);
        VERIFY(dispatched==count);
        if (scenario==2) sort(rows,rows+97,budget,config);
        else VERIFY(RunPrioritySort(rows,rows+97,budget,config,entry)==64);
        VERIFY(dispatched==count+unsigned(extra) && !memcmp(rows,expected,sizeof rows));
    }
    active=nullptr;
    accessors=nullptr;
    selectedOwner=nullptr;
    methods[3]=old;
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    return 0;
}
int check(Byte* base,bool steam) {
    auto* code=base+(steam?0x39c0:0);
    VERIFY(MH_Initialize()==MH_OK);
    auto hook=[&](size_t address,auto target) {
        return MH_CreateHook(code+address,reinterpret_cast<void*>(target),nullptr)==MH_OK;
    };
    VERIFY(hook(0x18bfd40,resolve) && hook(0x18c1c8e,complete) && hook(0x18c1ce1,rejected));
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    using SortTriple=void(*)(Entry*,Entry*,Entry*,Byte*);
    auto sort=reinterpret_cast<SortTriple>(code+0x1910450);
    Byte owner[0x368]{},maskOwner[0xc4]{},config[0xd64+32*4]{};
    put(owner,0x360,config);
    int32_t values[33]{-3,1,7,7,-4,0,INT32_MIN,INT32_MAX};
    for (unsigned j=8;j<32;++j) values[j]=static_cast<int32_t>(j);
    memcpy(config+0xd64,values,32*4);
    std::span<const int32_t> all(values);
    Table eight(all.first(8)),full(all.first(32)),small(all.first(7)),large(all);
    VERIFY(!small.rank(0) && !large.choose({},0,true) && eight.choose({},0,true)==0u);
    for (unsigned j=0;j<65536;++j) {
        auto ordinal=static_cast<uint16_t>(j);
        // Comparing both sides of the fallback row distinguishes
        // ordinal one from another in-range middle priority.
        for (unsigned position=0;position<3;++position) for (auto pivot:{0u,1u,2u,5u}) {
            Entry actual[]{{pivot,0,17,20},{1,1,18,21},{5,2,19,22}};
            actual[position].guid=j;
            Entry expected[3];
            memcpy(expected,actual,sizeof actual);
            for (int k=1;k<3;++k) for (int i=k;i>0;--i) {
                if (eight.rank(static_cast<uint16_t>(expected[i].guid))>
                    eight.rank(static_cast<uint16_t>(expected[i-1].guid)))
                    std::swap(expected[i],expected[i-1]);
            }
            sort(actual,actual+1,actual+2,config);
            VERIFY(!memcmp(expected,actual,sizeof actual));
        }
        VERIFY(full.rank(ordinal)==values[j<32?j:1]);
        Candidate row{742,0,1,0,ordinal,0,0};
        if (j>=32) VERIFY(!full.choose({&row,1},0,true));
        else if (j>=8) {
            VERIFY(!eight.choose({&row,1},0,true) && full.choose({&row,1},0,true)==742u);
            // The original load precedes rejection. Only call with a
            // padded synthetic owner and a known readable element.
            uint32_t result{};
            VERIFY(RunPriority(code+0x18c1c09,owner,&row,&row+1,maskOwner,1,&result)==65);
        }
    }
    for (uint16_t a=0;a<8;++a) for (uint16_t b=0;b<8;++b)
        for (unsigned flags=0;flags<32;++flags) for (unsigned mask:{0u,255u,1u<<a,1u<<b}) {
            Candidate rows[]{{751,0,uint8_t(flags&1),0,a,0,uint8_t(flags&2)},
                {752,0,uint8_t((flags>>2)&1),0,b,0,uint8_t(flags&8)}};
            unsigned match=flags>>4;
            put(maskOwner,0xc0,mask);
            uint32_t result{};
            VERIFY(RunPriority(code+0x18c1c09,owner,rows,rows+2,maskOwner,match,&result)==64);
            VERIFY(eight.choose(rows,mask,match!=0)==result && full.choose(rows,mask,match!=0)==result);
        }
    Candidate high[]{{10,0,0,0,8,0,0},{11,0,0,0,31,0,0}};
    values[31]=values[8];
    values[0]=0x20000000; // *100 wraps to exactly INT_MIN.
    Table ties(all.first(32));
    VERIFY(ties.choose(high,0x80000000u,false)==10u);
    VERIFY(ties.choose(high,1u<<8,false)==11u);
    VERIFY(ties.choose(high,0,false)==10u);
    Candidate minimum{971,0,0,0,0,0,0};
    put(config,0xd64,values[0]);
    put(maskOwner,0xc0,1u);
    uint32_t guid=42;
    VERIFY(RunPriority(code+0x18c1c09,owner,&minimum,&minimum+1,maskOwner,1,&guid)==64);
    VERIFY(!guid && ties.choose({&minimum,1},1,true)==0u);
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    return 0;
}
}
