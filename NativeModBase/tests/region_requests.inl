namespace batch {
#include "region_consumption.inl"
using namespace nmb::region::children;
struct Range {UnlockRequirement *first,*last,*end;};
struct Job {Byte* owner; Range rows;};
Byte components[2][0x30]{};
unsigned visits{},selected{},scheduled{};
uint32_t masks[16]{};
Byte* component(Byte*,uint32_t guid) {
    ++visits;
    return guid==222?components[0]:guid==333?components[1]:nullptr;
}
Byte* noContext(Byte*,uint32_t) {return nullptr;}
uint32_t* capture(Byte*,uint32_t* result,const uint32_t* mask) {
    if (selected>=16) std::abort();
    masks[selected++]=*mask;
    *result=10000+selected;
    return result;
}
void schedule(Byte*,uint32_t guid,bool force) {
    if (force || guid!=10001+scheduled) std::abort();
    ++scheduled;
}

Byte settingsAsset[64]{},settings[32]{},profileAsset[64]{},profileData[0xd84]{};
Byte sessionAssets[3][64]{},sessionData[3][0xb0]{};
void finish(void*,void*) {}
void destroy(void*,bool) {}
Byte* enumerateEmpty(void*,Byte* destination,bool) {
    static void* methods[]{nullptr,nullptr,reinterpret_cast<void*>(finish),nullptr,
                           reinterpret_cast<void*>(destroy)};
    static auto table=methods;
    static void* range[2]{};
    put(destination,0x38,&table);
    put(destination,0x40,range);
    return destination;
}
int queueTest(Byte* base,bool isSteam,const Bindings& bindings,Group& group,Source source,
              Byte* world,Byte* participant) {
    Byte manager[0x60]{},state[0x28]{},queue[24]{},list[0xb8]{},owner[0xd0]{},profile[0xb0]{};
    put(manager,0x58,state);
    Byte* globals[]{base+(isSteam?0x62d5bb8:0x62d08e8),base+(isSteam?0x62d5b88:0x62d08b0),
                    base+(isSteam?0x62d5c60:0x62d0998)};
    DWORD protection[3]{},ignored{};
    for (unsigned j=0;j<3;++j) {
        VERIFY(!read<uintptr_t>(globals[j],0) && VirtualProtect(globals[j],8,PAGE_READWRITE,protection+j));
        put(globals[j],0,manager+8);
    }
    auto enumerateSite=base+(isSteam?0x366cb0:0x3639c0);
    VERIFY(MH_CreateHook(enumerateSite,reinterpret_cast<void*>(enumerateEmpty),nullptr)==MH_OK &&
           MH_EnableHook(enumerateSite)==MH_OK);
    put(owner,8,profile);
    put(owner,0x90,list);
    put(owner,0xc8,source.parent);
    put(list,0xb0,owner);
    put(list,0xa8,queue);
    put(profile,0x90,765u);
    put(profile,0xa8,uint16_t{1});
    bind(profileAsset,0x2c8,profileData);
    profileData[0xd60]=1;
    bind(settingsAsset,0x2c2,settings);
    uint32_t ids[]{602,601,600,601};
    put(settings,0x10,ids);
    put(settings,0x18,ids+4);
    for (unsigned j=0;j<3;++j) {
        bind(sessionAssets[j],0x2c0,sessionData[j]);
        put(sessionData[j],0x10,j?1008u:1001u);
        sessionData[j][0x82]=1;
    }
    int32_t ranks[32]{};
    ranks[1]=100;
    priorities::Table table(ranks);
    Requests requests(base,isSteam);
    auto previousId=read<uint16_t>(participant,0);
    put(participant,0,uint16_t{1});
    UnlockRequirement merged[]{{8,0,0,4,0,19},{8,0,0,2,0,18},{1,0,0,0,0,1}};
    auto survivors=bindings.filter(group,source,merged);
    VERIFY(survivors && survivors->size()==2);
    auto offer=[&](size_t j){return requests.offer(bindings,group,source,owner,(*survivors)[j],table);};
    SessionEntry rows[11]{};
    rows[10]={222,32,0,0};
    put(list,0,rows);
    put(list,0xa0,11);
    put(world,0x10,999u);
    // Native sorting yields 600,601,602. Filtering out 600 swaps 602
    // into the first position, so it wins the tie. Verify on slot 7.
    Byte runtime[0x368]{};
    put(runtime,0x360,profileData);
    put(owner,0xc8,runtime);
    put(sessionData[1],0x10,1007u);
    put(sessionData[2],0x10,1007u);
    using Original=uint32_t*(*)(Byte*,uint32_t*,const uint32_t*);
    auto native=reinterpret_cast<Original>(base+(isSteam?0x18c4d70:0x18c13b0));
    uint32_t winner{},mask=128;
    VERIFY(native(list,&winner,&mask)==&winner && winner==602);
    put(sessionData[1],0x10,1008u);
    put(sessionData[2],0x10,1008u);
    put(owner,0xc8,source.parent);
    put(queue,0,list);
    put(globals[2],0,uintptr_t{});
    VERIFY(!offer(0));
    put(globals[2],0,manager+8);
    put(manager,0x58,uintptr_t{});
    VERIFY(!offer(0));
    put(manager,0x58,state);
    put(queue,0,uintptr_t{});
    VERIFY(!offer(0));
    put(queue,0,owner);
    VERIFY(!offer(0));
    put(queue,0,list);
    auto first=offer(0);
    VERIFY(first && first->mask==256 && first->guid==winner && read<uint32_t>(queue,8)==winner);
    auto second=offer(1);
    VERIFY(second && second->mask==2 && second->guid==600 && read<uint32_t>(queue,8)==winner);
    VERIFY(consumption::run(base,isSteam,list,queue,state,profile)==0);
    put(queue,8,0u);
    put(world,0x10,1008u);
    auto covered=offer(0);
    VERIFY(covered && !covered->mask && !read<uint32_t>(queue,8));
    // The following offer must reread the list and the Session flags.
    rows[10].flags=0;
    put(list,0xa0,1);
    put(list,0,rows[10]);
    sessionData[2][0x82]=0;
    auto next=offer(0);
    VERIFY(next && next->guid==601 && read<uint32_t>(queue,8)==601);
    put(queue,8,0u);
    put(list,0,601u);
    auto present=offer(0);
    VERIFY(present && present->guid==601 && !read<uint32_t>(queue,8));
    put(list,0xa0,-1);
    VERIFY(!offer(0));
    put(list,0xa0,11);
    put(list,0,uintptr_t{});
    VERIFY(!offer(0));
    put(list,0xa0,0);
    put(list,0xb0,uintptr_t{});
    VERIFY(!offer(0) && !read<uint32_t>(queue,8));
    put(list,0xb0,owner);
    sessionData[1][0x82]=0;
    put(queue,16,UINT64_MAX);
    auto none=offer(0);
    VERIFY(none && none->mask==256 && !none->guid && !read<uint32_t>(queue,8) &&
        !read<uint64_t>(queue,16));
    // Test the original delayed branch with a private clock and random
    // state, including the zero GUID forwarded by the native caller.
    Byte simulation[0x350]{},clock[0x80]{},randomState[0x90]{},context[0x520]{};
    auto simulationSlot=base+(isSteam?0x62bc260:0x62b6f80);
    auto clockSlot=base+(isSteam?0x62bc248:0x62b6f68);
    auto oldSimulation=read<Byte*>(simulationSlot,0);
    auto oldClock=read<Byte*>(clockSlot,0);
    auto tls=reinterpret_cast<Byte*>(*reinterpret_cast<uintptr_t*>(__readgsqword(0x58)))+0x1580;
    auto oldContext=read<Byte*>(tls,0);
    DWORD simulationProtection{},clockProtection{};
    VERIFY(VirtualProtect(simulationSlot,8,PAGE_READWRITE,&simulationProtection));
    VERIFY(VirtualProtect(clockSlot,8,PAGE_READWRITE,&clockProtection));
    put(simulationSlot,0,simulation+8);
    put(clockSlot,0,clock);
    put(simulation,0x348,randomState);
    put(clock,0x78,uint64_t{1200});
    put(context,0x518,uint64_t{7700});
    profileData[0xd60]=0;
    put(simulation,0x348,uintptr_t{});
    VERIFY(!offer(0));
    put(simulation,0x348,randomState);
    put(clockSlot,0,uintptr_t{});
    VERIFY(!offer(0));
    put(clockSlot,0,clock);
    using Schedule=void(*)(Byte*,uint32_t,bool);
    auto scheduleOriginal=reinterpret_cast<Schedule>(base+(isSteam?0x18c3530:0x18bfb70));
    for (unsigned kind:{0u,4u,5u,7u,9u}) for (auto sample:{0u,0x80000000u,UINT32_MAX}) {
        put(tls,0,kind?context:nullptr);
        put(context,0x20,kind);
        put(randomState,0,1u);
        put(randomState,4,2u);
        put(randomState,8,std::rotr(sample,9));
        put(randomState,12,0u);
        put(randomState,0x4c,0u);
        put(queue,8,0u);
        put(queue,16,UINT64_MAX);
        auto now=kind==7 || kind==9?7700ull:1300ull;
        auto expected=now+1000*(30+((uint64_t(sample)*471)>>32));
        if (kind) scheduleOriginal(list,602,false);
        else {
            auto delayed=offer(0);
            VERIFY(delayed && delayed->mask==256 && !delayed->guid);
        }
        VERIFY(read<unsigned>(queue,8)==(kind?602u:0u) && read<uint64_t>(queue,16)==expected);
        VERIFY(read<unsigned>(randomState,0x4c)==1 && read<unsigned>(randomState,8)==sample);
        put(queue,8,600u);
        scheduleOriginal(list,602,false);
        VERIFY(read<uint64_t>(queue,16)==expected && read<unsigned>(randomState,0x4c)==1);
    }
    put(tls,0,oldContext);
    put(clockSlot,0,oldClock);
    put(simulationSlot,0,oldSimulation);
    VERIFY(VirtualProtect(clockSlot,8,clockProtection,&ignored));
    VERIFY(VirtualProtect(simulationSlot,8,simulationProtection,&ignored));
    put(participant,0,previousId);
    memset(settings,0,sizeof settings);
    VERIFY(MH_RemoveHook(enumerateSite)==MH_OK);
    // The global slots can share a page. Restore nested protection
    // changes in reverse order even when no outer fixture owns the page.
    for (unsigned j:{2u,1u,0u}) {
        put(globals[j],0,uintptr_t{});
        VERIFY(VirtualProtect(globals[j],8,protection[j],&ignored));
    }
    return 0;
}

int run(Byte* base,bool isSteam,const Bindings& bindings,Group& group,Source source,Byte* ninth,
        Byte* participant,Byte* world) {
    auto code=base+(isSteam?0x39c0:0);
    // Restore the complete request loop after the isolated branch tests.
    for (auto site:{0x18bbb2d,0x18bbb57,0x18bbc46}) VERIFY(MH_DisableHook(code+site)==MH_OK);
    void* sites[]{base+(isSteam?0xe27940:0xe23fa0),base+(isSteam?0x366b40:0x363850),
                  code+0x18c13b0,code+0x18bfb70};
    void* replacements[]{reinterpret_cast<void*>(component),reinterpret_cast<void*>(noContext),
                         reinterpret_cast<void*>(capture),reinterpret_cast<void*>(schedule)};
    for (size_t j=0;j<4;++j)
        VERIFY(MH_CreateHook(sites[j],replacements[j],nullptr)==MH_OK && MH_EnableHook(sites[j])==MH_OK);

    Byte list[0xb8]{},owner[0xd0]{},profile[0xb0]{},control[0x48]{};
    // Supply the same five levels to the stock loop at a legal slot.
    // The test never writes to the original owner's eight child slots.
    memcpy(control,source.parent,sizeof control);
    put(control,8+7*8,ninth);
    put(owner,8,profile);
    put(owner,0x90,list);
    put(owner,0xc8,control);
    auto merge=reinterpret_cast<void(*)(Job*)>(code+0x18bbc50);
    auto process=reinterpret_cast<void(*)(Job*)>(code+0x18bb7c0);
    auto before=read<uint16_t>(participant,0);
    for (unsigned scenario=0;scenario<64;++scenario) {
        SessionEntry entries[11]{};
        unsigned n=scenario&1?11:2;
        entries[0]={222,(scenario&2)?32u:0u,0,0};
        entries[n-1]={333,0,0,0};
        put(world,0x10,(scenario&4)?1001u:999u);
        if (n>10) put(list,0,entries);
        else memcpy(list,entries,n*sizeof(SessionEntry));
        put(list,0xa0,n);
        auto id=uint16_t(1+(scenario>>3)%2);
        put(profile,0xa8,id);
        int32_t threshold=scenario&16?18:19;
        UnlockRequirement a[]{{7,1,0,0,2,-3},{1,2,0,0,3,1},{7,3,0,1,4,20},{0,4,0,0,5,-1}};
        UnlockRequirement b[]{{7,5,0,2,6,threshold},{7,6,0,0,7,threshold},
                              {7,7,0,3,8,18},{7,8,0,4,9,21},{1,9,0,0,10,-4}};
        Range first{a,a+4,a+4},second{b,b+5,b+5};
        put(components[0],0x28,scenario&32?&second:&first);
        put(components[1],0x28,scenario&32?&first:&second);
        UnlockRequirement raw[16]{},native[16]{};
        Job original{owner,{native,native,native+16}},expanded{owner,{raw,raw,raw+16}};
        visits=selected=scheduled=0;
        put(participant,0,uint16_t{3});
        process(&original);
        VERIFY(visits==n && read<uint16_t>(participant,0)==3 && scheduled==selected);
        for (auto& row:a) if (row.ordinal==7) row.ordinal=8;
        for (auto& row:b) if (row.ordinal==7) row.ordinal=8;
        put(participant,0,id);
        merge(&expanded);
        VERIFY(visits==2*n && expanded.rows.last==raw+7);
        auto saved=std::to_array(raw);
        std::span<const UnlockRequirement> input(raw,7);
        auto result=bindings.filter(group,source,input);
        VERIFY(result && !memcmp(raw,saved.data(),sizeof raw) &&
            result->size()==size_t(original.rows.last-native));
        unsigned pos{};
        for (size_t j=0;j<result->size();++j) {
            auto expected=native[j];
            if (expected.ordinal==7) expected.ordinal=8;
            auto& out=(*result)[j];
            VERIFY(!memcmp(&expected,&out.row,sizeof expected));
            VERIFY(out.regionGuid==(expected.ordinal==8?1008u:0u));
            auto actual=bindings.mask(group,source,out,{entries,n});
            VERIFY(actual);
            if (expected.ordinal==8) {
                put(world,0x10,1008u);
                SessionEntry match{222,32,0,0};
                VERIFY(bindings.mask(group,source,out,{&match,1})==0u);
                match.flags=0;
                VERIFY(bindings.mask(group,source,out,{&match,1})==256u);
                put(world,0x10,(scenario&4)?1001u:999u);
            }
            if (*actual) {
                VERIFY(pos<selected);
                auto mask=masks[pos++];
                VERIFY(*actual==(mask==128?256u:mask));
            }
        }
        VERIFY(pos==selected);
        raw[6].ordinal=32;
        saved=std::to_array(raw);
        VERIFY(!bindings.filter(group,source,input) && !memcmp(raw,saved.data(),sizeof raw));
        auto retain=[&] {
            return bindings.retain(group,source,{raw,size_t(expanded.rows.last-raw)},expanded.rows.last);
        };
        VERIFY(!retain() && expanded.rows.last==raw+7 && !memcmp(raw,saved.data(),sizeof raw));
        expanded.rows.last=raw;
        merge(&expanded);
        VERIFY(expanded.rows.last==raw+7);
        saved=std::to_array(raw);
        VERIFY(!bindings.retain(group,source,{raw,6},expanded.rows.last) &&
            expanded.rows.last==raw+7 && !memcmp(raw,saved.data(),sizeof raw));
        // Subsequent merges must start with the actual retained rows, even
        // when the supplying component disappears or lowers its threshold.
        for (unsigned pass=0;pass<4;++pass) {
            if (pass) {
                if (pass==1) {
                    a[2].threshold=-9;
                    b[0].threshold=27;
                }
                if (pass==2) { first.last=first.first; second.last=second.first; }
                if (pass==3) { first.last=a+4; second.last=b+5; }
                for (auto& row:a) if (row.ordinal==8) row.ordinal=7;
                for (auto& row:b) if (row.ordinal==8) row.ordinal=7;
                visits=selected=scheduled=0;
                put(participant,0,uint16_t{3});
                process(&original);
                VERIFY(visits==n && read<uint16_t>(participant,0)==3 && scheduled==selected);
                for (auto& row:a) if (row.ordinal==7) row.ordinal=8;
                for (auto& row:b) if (row.ordinal==7) row.ordinal=8;
                put(participant,0,id);
                merge(&expanded);
                VERIFY(visits==2*n);
            }
            auto retained=retain();
            VERIFY(retained && retained->size()==size_t(original.rows.last-native) &&
                expanded.rows.first==raw && expanded.rows.last==raw+retained->size() &&
                expanded.rows.end==raw+16);
            for (size_t j=0;j<retained->size();++j) {
                auto expected=native[j];
                if (expected.ordinal==7) expected.ordinal=8;
                VERIFY(!memcmp(raw+j,&expected,sizeof expected) &&
                    !memcmp(&(*retained)[j].row,&expected,sizeof expected));
            }
        }
        // Force six native growth steps (1,2,3,4,6,9). All thresholds
        // now pass, so both paths must retain storage with zero live rows.
        for (auto& row:a) row.threshold=INT32_MIN;
        for (auto& row:b) row.threshold=INT32_MIN;
        auto allocations=issued,disposals=released;
        Job grown{owner,{}};
        merge(&grown);
        auto grownData=grown.rows.first;
        VERIFY(grownData && grown.rows.last==grownData+7 && grown.rows.end==grownData+9 &&
            issued==allocations+6 && released==disposals+5 && intact());
        auto cleared=bindings.retain(group,source,{grownData,7},grown.rows.last);
        VERIFY(cleared && cleared->empty() && grown.rows.first==grownData &&
            grown.rows.last==grownData && grown.rows.end==grownData+9 && intact());
        for (auto& row:a) if (row.ordinal==8) row.ordinal=7;
        for (auto& row:b) if (row.ordinal==8) row.ordinal=7;
        Job stock{owner,{}};
        visits=selected=scheduled=0;
        process(&stock);
        VERIFY(visits==n && !selected && !scheduled && stock.rows.first &&
            stock.rows.last==stock.rows.first && stock.rows.end==stock.rows.first+9);
        auto replace=reinterpret_cast<void(*)(Range*,UnlockRequirement*,size_t,size_t)>(base+0x835a0);
        replace(&grown.rows,nullptr,0,0);
        replace(&stock.rows,nullptr,0,0);
        VERIFY(issued==allocations+12 && released==disposals+12 && intact());
        expanded.rows.last=raw;
        auto empty=retain();
        VERIFY(empty && empty->empty() && expanded.rows.last==raw);
    }
    put(participant,0,before);
    memset(components,0,sizeof components);
    for (auto site:sites) VERIFY(MH_RemoveHook(site)==MH_OK);
    for (auto site:{0x18bbb2d,0x18bbb57,0x18bbc46}) VERIFY(MH_EnableHook(code+site)==MH_OK);
    return 0;
}
}
