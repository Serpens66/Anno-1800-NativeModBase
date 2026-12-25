int graphTest(Byte* base,bool steam,Byte* parent,Byte* manager,Make make,Reset destroy) {
    using namespace nmb::region::children;
    auto guard=base+(steam?0x6420138:0x641af08);
    DWORD old{},ignored{};
    auto savedGuard=read<uint64_t>(guard,0);
    VERIFY(VirtualProtect(guard,8,PAGE_READWRITE,&old));
    put(guard,0,INT32_MIN);
    put(guard,4,0u);
    VERIFY(VirtualProtect(guard,8,old,&ignored));
    Byte saved[64]{},head[0x1e0]{},nodes[5][0x1e0]{};
    memcpy(saved,parent+0x48,sizeof saved);
    Byte* bucket[]{nodes[0],nodes[4]};
    put(parent,0x50,head);
    put(parent,0x58,uint64_t{5});
    put(parent,0x60,bucket);
    put(parent,0x68,bucket+2);
    put(parent,0x70,bucket+2);
    put(parent,0x78,uint64_t{});
    put(parent,0x80,uint64_t{1});
    put(head,0,nodes[0]);
    put(head,8,nodes[4]);
    constexpr uint32_t buildings[]{1010296,1010297,1010305,1010298,1010299};
    constexpr uint32_t products[]{1010218,1010219,1010227,1010226,1010221};
    for (size_t j=0;j<5;++j) {
        auto n=nodes[j];
        put(n,0,j==4?head:nodes[j+1]);
        put(n,8,j?nodes[j-1]:head);
        put(n,0x10,buildings[j]);
        n[0x1c]=2;
        put(n,0x128,products[j]);
        put(n,0x12c,1.0f);
    }
    struct Input {uint32_t key; float amount;};
    auto set=[&](size_t node,size_t item,uint32_t key,float amount) {
        put(nodes[node],0xd0+8*item,Input{key,amount});
        put(nodes[node],0x120,int(item+1));
    };
    set(0,0,products[1],1);
    set(1,0,products[2],1);
    set(1,1,products[3],1);
    set(2,0,1591,1);
    set(4,0,products[1],1);
    auto find=[](Byte* child,size_t map,uint32_t key)->Byte* {
        auto end=read<Byte*>(child,map+8);
        for (auto node=read<Byte*>(end,0);node!=end;node=read<Byte*>(node,0))
            if (read<unsigned>(node,16)==key) return node;
        return nullptr;
    };
    auto verify=[&](Byte* child) {
        auto weights=find(child,0x1d8,products[0]);
        auto links=find(child,0x218,buildings[1]);
        if (!weights || !links || read<int>(weights,0xb8)!=4 || read<int>(links,0x54)!=5) return false;
        uint32_t expected[]{buildings[2],buildings[3],buildings[0],buildings[4],buildings[1]};
        if (memcmp(links+0x18,expected,sizeof expected)) return false;
        uint32_t bits=0;
        for (unsigned j=0;j<4;++j) {
            auto input=read<Input>(weights,0x18+8*j);
            if (input.amount!=1) return false;
            if (input.key==1591) bits|=1;
            for (unsigned k=1;k<=3;++k) if (input.key==products[k]) bits|=1u<<k;
        }
        return bits==15 && !find(child,0x1d8,products[4]) && find(child,0x218,buildings[4]);
    };
    auto code=base+(steam?0x39c0:0);
    auto ref=make(acquire(0x9b0),parent,1);
    for (size_t i=0;i<5;++i) put(nodes[i],0x184,i==4?0u:2u);
    VERIFY(RunChildRows(static_cast<Byte*>(primaryEntry),&ref)==64);
    reinterpret_cast<Reset>(code+0x18ce860)(ref);
    reinterpret_cast<Reset>(code+0x18cff60)(ref);
    VERIFY(verify(ref));
    ProductionGraph graph(base,steam);
    Group group(base,steam?children::steam:children::ubisoft);
    Source source{parent,manager,33};
    Identity ids[]{{1008,8},{1031,31}};
    VERIFY(group.build(source,ids));
    for (auto id:ids) {
        auto child=group.get(source,id);
        for (size_t i=0;i<5;++i) put(nodes[i],0x184,i==4?2u:1u<<id.ordinal);
        VERIFY(child && graph.build(group,source,id) && verify(child));
        bucket[1]=nodes[2];
        VERIFY(!graph.build(group,source,id) && verify(child));
        bucket[1]=nodes[4];
        set(0,0,products[1],NAN);
        VERIFY(!graph.build(group,source,id) && verify(child));
        set(0,0,products[1],1);
        // A back edge must never reach the unguarded recursive routine.
        set(3,0,products[0],1);
        VERIFY(!graph.build(group,source,id) && verify(child));
        set(3,0,products[3],1);
        VERIFY(!graph.build(group,source,id) && verify(child));
        put(nodes[3],0x120,0);
        put(nodes[1],0x12c,0.0f);
        VERIFY(!graph.build(group,source,id) && verify(child));
        put(nodes[1],0x12c,2.0f);
        VERIFY(graph.build(group,source,id));
        auto row=find(child,0x1d8,products[0]);
        VERIFY(row && read<int>(row,0xb8)==4);
        for (unsigned j=0;j<4;++j) {
            auto item=read<Input>(row,0x18+8*j);
            VERIFY(item.amount==(item.key==products[1]?1.0f:0.5f));
        }
        put(nodes[1],0x12c,1.0f);
        Input repeated[11]{};
        for (auto& entry:repeated) entry={products[1],2};
        put(nodes[0],0x120,11);
        put(nodes[0],0xd0,static_cast<Input*>(nullptr));
        VERIFY(!graph.build(group,source,id));
        put(nodes[0],0xd0,repeated);
        VERIFY(graph.build(group,source,id));
        row=find(child,0x1d8,products[0]);
        VERIFY(row && read<int>(row,0xb8)==4);
        for (unsigned j=0;j<4;++j) VERIFY(read<Input>(row,0x18+8*j).amount==22);
        std::vector<Input> fanout(1024,Input{products[1],1});
        std::vector<Input> branch(1024,Input{products[2],1});
        put(nodes[0],0xd0,fanout.data());
        put(nodes[1],0xd0,branch.data());
        for (int i:{0,1}) put(nodes[i],0x120,1024);
        VERIFY(!graph.build(group,source,id) && find(child,0x1d8,products[0])==row);
        set(0,0,products[1],1);
        set(1,0,products[2],1);
        set(1,1,products[3],1);
        VERIFY(graph.build(group,source,id) && verify(child));
    }
    VERIFY(group.reset(source));
    group.retire();
    destroy(ref);
    release(ref,0x9b0);
    memcpy(parent+0x48,saved,sizeof saved);
    VERIFY(VirtualProtect(guard,8,PAGE_READWRITE,&old));
    put(guard,0,savedGuard);
    VERIFY(VirtualProtect(guard,8,old,&ignored));
    return 0;
}
