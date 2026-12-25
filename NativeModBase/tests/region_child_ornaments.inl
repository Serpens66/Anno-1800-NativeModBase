int ornamentTest(Byte* base,bool steam,Byte* parent,Byte* manager,Make make,Reset destroy) {
    using namespace nmb::region::children;
    Byte saved[64]{},head[16]{},nodes[4][0x1e0]{},config[0x468]{};
    auto old=read<Byte*>(parent,0x360);
    memcpy(saved,parent+0x48,sizeof saved);
    Byte* bucket[]{nodes[0],nodes[3]};
    put(parent,0x50,head);
    put(parent,0x58,uint64_t{4});
    put(parent,0x60,bucket);
    put(parent,0x68,bucket+2);
    put(parent,0x78,uint64_t{});
    put(parent,0x360,config);
    put(head,0,nodes[0]);
    put(head,8,nodes[3]);
    constexpr unsigned ids[]{102083,102087,102086,102085};
    for (unsigned j=0;j<4;++j) {
        auto n=nodes[j];
        put(n,0,j==3?head:nodes[j+1]);
        put(n,8,j?nodes[j-1]:head);
        put(n,0x10,ids[j]);
        put(n,0x184,j==3?1u:2u);
        put(n,0x19c,j==3?1u:j+1);
        put(n,0x1a0,j==3?1u:j+1);
    }
    struct Weight {unsigned id; float weight;};
    struct Turn {unsigned id; uint16_t rotation,pad;};
    Weight weights[34]{{ids[0],50},{ids[1],17},{ids[2],16},{ids[3],17}};
    for (int j=4;j<14;++j) weights[j]={ids[0],5};
    for (int j=14;j<34;++j) weights[j]={ids[j<24?1:2],1};
    Turn turns[8]{};
    for (uint16_t j=0;j<8;++j) turns[j]={ids[0],j,0};
    auto row=config+0x338;
    for (unsigned j=0;j<4;++j) {
        auto usage=row+0x48*j;
        put(usage,0,weights);
        put(usage,8,weights+34);
        put(usage,16,weights+34);
        usage[0x18]=j&1;
        usage[0x19]=static_cast<Byte>(j>>1);
        put(usage,0x1c,Turn{j==1?ids[3]:ids[0],2,0});
        put(usage,0x28,turns);
        put(usage,0x30,turns+8);
        put(usage,0x38,turns+8);
        put(usage,0x40,Turn{j==2?999u:ids[0],5,0});
        if (j<3) put(row,0x120+j*4,0.25f*(j+1));
    }
    auto verify=[&](Byte* child) {
        if (memcmp(child+0x430,row+0x120,12)) return false;
        for (unsigned j=0;j<4;++j) {
            auto out=child+0x440+j*0x158;
            if (out[0]!=(j&1) || out[1]!=j>>1 || read<int>(out,0x58)!=11 ||
                read<int>(out,0xb0)!=11 || read<int>(out,0x108)!=11) return false;
            for (int g=1;g<=2;++g) {
                auto groupData=read<Byte*>(out,8+0x58*g);
                auto first=g==1?17.f:16.f;
                for (int k=0;k<11;++k)
                    if (read<unsigned>(groupData,8*k+4)!=ids[g] ||
                        read<float>(groupData,8*k)!=(k?1.f:first)/(first+10)) return false;
            }
            auto entries=read<Byte*>(out,8);
            for (int k=0;k<11;++k)
                if (read<unsigned>(entries,8*k+4)!=ids[0] ||
                    read<float>(entries,8*k)!=(k?0.05f:0.5f)) return false;
            if (read<unsigned>(out,0x148)!=(j==1?0u:ids[0])) return false;
            if (j!=1 && read<uint16_t>(out,0x14c)!=0x101) return false;
            if (j==1 || j==2) {
                if (read<int>(out,0x140) || read<unsigned>(out,0x150)) return false;
                continue;
            }
            if (read<int>(out,0x140)!=8 || read<unsigned>(out,0x150)!=ids[0] || read<uint16_t>(out,0x154)!=0x202) return false;
            auto middle=read<Byte*>(out,0x110);
            constexpr uint16_t expected[]{0,0x100,0x101,0x200,0x201,0x202,0x203,0};
            for (int k=0;k<8;++k)
                if (read<unsigned>(middle,8*k)!=ids[0] || read<uint16_t>(middle,8*k+4)!=expected[k]) return false;
        }
        return true;
    };
    auto ref=make(acquire(0x9b0),parent,1);
    auto run=reinterpret_cast<Reset>(base+(steam?0x18d2bf0:0x18cf230));
    run(ref);
    VERIFY(verify(ref));
    Ornaments ornaments(base,steam);
    Group group(base,steam?children::steam:children::ubisoft);
    Source source{parent,manager,35};
    Identity keys[]{{1008,8},{1031,31}};
    VERIFY(group.build(source,keys));
    Ornaments::Row input(row,0x130);
    for (auto id:keys) {
        for (int k=0;k<3;++k) put(nodes[k],0x184,1u<<id.ordinal);
        auto child=group.get(source,id);
        VERIFY(child);
        run(child);
        VERIFY(!read<int>(child,0x498));
        if (id.ordinal==8) VERIFY(ornamentXml(base,steam,group,source,id)==0);
        VERIFY(ornaments.build(group,source,id,input) && verify(child));
        auto outstanding=issued-released;
        VERIFY(ornaments.build(group,source,id,input) && verify(child));
        VERIFY(issued-released==outstanding && identity(child,parent,id.ordinal,id.guid));
        put(row,16,weights+33);
        VERIFY(!ornaments.build(group,source,id,input) && verify(child));
        put(row,16,weights+34);
        // Replace all heap-backed groups with a single inline entry.
        for (int k=0;k<4;++k) {
            put(row+0x48*k,8,weights+4);
            put(row+0x48*k,0x30,turns+1);
        }
        VERIFY(ornaments.build(group,source,id,input));
        VERIFY(issued-released+14==outstanding);
        for (int k=0;k<4;++k) {
            auto out=child+0x440+0x158*k;
            for (int g=0;g<3;++g) {
                VERIFY(read<int>(out,0x58+0x58*g)==1);
                VERIFY(read<float>(out,8+0x58*g)==1 && read<unsigned>(out,12+0x58*g)==ids[g]);
            }
            VERIFY(read<int>(out,0x140)==((k==1 || k==2)?0:1));
            put(row+0x48*k,8,weights+34);
            put(row+0x48*k,0x30,turns+8);
        }
        VERIFY(ornaments.build(group,source,id,input) && verify(child));
    }
    VERIFY(group.reset(source));
    group.retire();
    destroy(ref);
    release(ref,0x9b0);
    memcpy(parent+0x48,saved,sizeof saved);
    put(parent,0x360,old);
    return 0;
}
