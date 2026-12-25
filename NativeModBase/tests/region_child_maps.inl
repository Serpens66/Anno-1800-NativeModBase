#include "region_child_selection.inl"
#include "region_child_groups.inl"
void* primaryEntry{};
int mappings(Byte* base,bool isSteam,Byte* manager,void** methods,Byte* parent,Make make,Reset reset,Reset destroy) {
    using namespace nmb::region::children;
    BuildingMaps maps(base,isSteam);
    BuildingSelection selection(base,isSteam);
    auto guard=base+(isSteam?0x62d7040:0x62d1d68);
    auto original=read<int32_t>(guard,0);
    DWORD old{},ignored{};
    VERIFY(VirtualProtect(guard,4,PAGE_READWRITE,&old));
    put(guard,0,INT32_MIN);
    VERIFY(VirtualProtect(guard,4,old,&ignored));
    VERIFY(groups::run(base,isSteam,manager,methods,parent,make,destroy)==0);
    auto listEntry=reinterpret_cast<Reset>(base+(isSteam?0x18cf370:0x18cb9b0));
    auto previous=read<Byte*>(parent,0x50);
    VERIFY(!read<uint64_t>(parent,0x58));
    Byte head[0x1e0]{},nodes[5][0x1e0]{};
    uint32_t external[]{0,6,7,9};
    put(parent,0x50,head);
    put(parent,0x58,uint64_t{5});
    put(head,0,nodes[0]);
    for (size_t j=0;j<5;++j) put(nodes[j],0,j==4?head:nodes[j+1]);
    put(nodes[0],0x160,6u);
    put(nodes[0],0x164,5u);
    put(nodes[0],0x168,4u);
    put(nodes[0],0x16c,3);
    put(nodes[1],0x160,external);
    put(nodes[1],0x16c,4);
    put(nodes[2],0x160,9u);
    put(nodes[2],0x16c,1);
    put(nodes[3],0x160,8u);
    put(nodes[3],0x16c,1);
    put(nodes[4],0x160,10u);
    put(nodes[4],0x16c,1);
    for (auto& node:nodes) put(node,0x128,1010226u);
    put(nodes[2],0x128,0u);
    put(nodes[3],0x128,1010234u);
    put(nodes[4],0x128,44u);
    put(nodes[2],0x10,20u);
    put(nodes[3],0x10,30u);
    put(nodes[4],0x10,40u);
    for (uint16_t j=0;j<32;++j) {
        auto low=uint16_t(j%8);
        auto ref=make(acquire(0x9b0),parent,low);
        auto extra=make(acquire(0x9b0),parent,j);
        auto select=[&](uint16_t index) {
            for (auto& node:nodes) put(node,0x184,1u<<index);
            put(nodes[4],0x184,~(1u<<index));
        };
        auto compare=[&](size_t offset,unsigned count,uint32_t key,uint32_t expected) {
            for (auto child:{ref,extra}) if (read<uint64_t>(child,offset+16)!=count) return false;
            auto stopA=read<Byte*>(ref,offset+8);
            auto stopB=read<Byte*>(extra,offset+8);
            auto a=read<Byte*>(stopA,0),b=read<Byte*>(stopB,0);
            bool seen=false;
            for (unsigned i=0;i<count;++i) {
                if (a==stopA || b==stopB || memcmp(a+16,b+16,8)) return false;
                if (read<uint32_t>(a,16)==key) {
                    if (seen || read<uint32_t>(a,20)!=expected) return false;
                    seen=true;
                }
                a=read<Byte*>(a,0);
                b=read<Byte*>(b,0);
            }
            return a==stopA && b==stopB && (seen || !count);
        };
        struct Case {uint32_t first,second,expected;};
        const Case cases[]{{1010298,1010304,1010298},{1010304,1010298,1010298},
            {1010304,99,99},{99,1010304,99},{99,100,100}};
        for (auto c:cases) {
            put(nodes[0],0x10,c.first);
            put(nodes[1],0x10,c.second);
            select(low);
            listEntry(ref);
            VERIFY(RunChildRows(static_cast<Byte*>(primaryEntry),&ref)==64);
            select(j);
            VERIFY(maps.list(extra) && compare(0x258,7,6,c.first) && compare(0x258,7,0,c.second));
            VERIFY(maps.primary(extra) && compare(0x198,2,1010226,c.expected));
            VERIFY(compare(0x198,2,1010234,30) && intact());
        }
        VERIFY(selectionCases(ref,extra,low,j,select,listEntry,selection)==0);
        put(parent,0x58,uint64_t{4});
        VERIFY(!maps.primary(extra) && compare(0x198,2,1010234,30));
        put(parent,0x58,uint64_t{5});
        put(nodes[1],0x160,uintptr_t{});
        VERIFY(!maps.list(extra) && compare(0x258,7,6,99));
        put(nodes[1],0x160,external);
        put(nodes[1],0x16c,-1);
        VERIFY(!maps.list(extra) && compare(0x258,7,6,99));
        put(nodes[1],0x16c,4);
        for (auto& node:nodes) put(node,0x184,0u);
        listEntry(ref);
        VERIFY(RunChildRows(static_cast<Byte*>(primaryEntry),&ref)==64);
        VERIFY(selection.refresh(extra) && maps.primary(extra));
        VERIFY(compare(0x198,0,0,0) && compare(0x258,0,0,0));
        put(nodes[1],0x184,1u<<low);
        listEntry(ref);
        VERIFY(RunChildRows(static_cast<Byte*>(primaryEntry),&ref)==64);
        put(nodes[1],0x184,1u<<j);
        VERIFY(maps.primary(extra) && maps.list(extra) && compare(0x198,1,1010226,100));
        VERIFY(compare(0x258,4,0,100) && compare(0x258,4,9,100));
        // Force two growth steps, including the aligned bucket buffer.
        if (j==0 || j==31) {
            Byte many[80][0x1e0]{};
            put(head,0,many[0]);
            put(parent,0x58,uint64_t{80});
            for (uint32_t k=0;k<80;++k) {
                put(many[k],0,k==79?head:many[k+1]);
                put(many[k],0x10,7000u+k);
                put(many[k],0x128,1u+k*8);
                put(many[k],0x160,1u+k*8);
                put(many[k],0x16c,1);
                put(many[k],0x184,1u<<low);
            }
            listEntry(ref);
            VERIFY(RunChildRows(static_cast<Byte*>(primaryEntry),&ref)==64);
            for (auto& node:many) put(node,0x184,1u<<j);
            VERIFY(selection.refresh(extra) && maps.primary(extra) && intact());
            for (auto offset:{0x198,0x258}) {
                VERIFY(read<uint64_t>(extra,offset+0x38)==512);
                for (uint32_t k=0;k<80;++k) VERIFY(compare(offset,80,1u+k*8,7000u+k));
            }
            put(head,0,nodes[0]);
            put(parent,0x58,uint64_t{5});
        }
        for (auto child:{ref,extra}) {
            if (j%2) reset(child);
            destroy(child);
            release(child,0x9b0);
        }
        VERIFY(intact());
    }
    VERIFY(VirtualProtect(guard,4,PAGE_READWRITE,&old));
    put(guard,0,original);
    VERIFY(VirtualProtect(guard,4,old,&ignored));
    put(parent,0x50,previous);
    put(parent,0x58,uint64_t{});
    return 0;
}
