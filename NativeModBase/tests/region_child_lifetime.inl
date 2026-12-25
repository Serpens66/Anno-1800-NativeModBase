namespace child_test {
using Make=Byte*(*)(Byte*,Byte*,uint16_t);
using Reset=void(*)(Byte*);
using MakeOwner=Byte*(*)(Byte*);
struct Block { Byte* data; size_t size; };
Block live[1024]{};
int failAt=-1;
size_t childCount{};
size_t issued{},released{};
bool invalid{};
Byte* acquire(size_t size) {
    if (!size || size>0x10000) std::abort();
    if (size==0x9b0 && failAt>=0 && static_cast<int>(childCount++)==failAt) return nullptr;
    for (auto& block:live) if (!block.data) {
        auto* raw=static_cast<Byte*>(std::malloc(size+32));
        if (!raw) std::abort();
        memset(raw,0xcd,size+32);
        block={raw+16,size};
        ++issued;
        return block.data;
    }
    std::abort();
}
bool guards(const Block& block) {
    for (unsigned j=0;j<16;++j)
        if ((block.data-16)[j]!=0xcd || block.data[block.size+j]!=0xcd) return false;
    return true;
}
void release(Byte* address,size_t supplied) {
    if (!address) return;
    for (auto& block:live) if (block.data==address) {
        if (!guards(block) || (block.size==0x9b0 && supplied!=block.size)) invalid=true;
        std::free(block.data-16);
        block={};
        ++released;
        return;
    }
    invalid=true;
}
void* zero(void* address,int value,size_t size) {return memset(address,value,size);}
void* moveBytes(void* dest,const void* source,size_t size) {return memmove(dest,source,size);}
bool intact() {
    for (auto& block:live) if (block.data && !guards(block)) return false;
    return !invalid;
}
bool identity(Byte* child,Byte* parent,uint16_t ordinal,uint32_t guid) {
    Byte* actual{};
    uint16_t key{};
    uint32_t id{};
    memcpy(&actual,child+0x9a0,8);
    memcpy(&key,child+0x9a8,2);
    memcpy(&id,child+0x9ac,4);
    return actual==parent && key==ordinal && id==guid;
}
struct OwnerProbe {
    children::Group* group;
    children::Source source;
    std::span<const children::Identity> ids;
    const Byte *created,*destroying;
    unsigned builds{},resets{},closes{};
    bool error{};
};
OwnerProbe* probe{};
Reset originalReset{};
void observeReset(Byte* parent) {
    auto site=_ReturnAddress();
    originalReset(parent);
    if (!probe || parent!=probe->source.parent) return;
    auto& p=*probe;
    if (site==p.created) {
        ++p.builds;
        if (!p.group->build(p.source,p.ids)) p.error=true;
    } else if (site==p.destroying) {
        ++p.closes;
        if (!p.group->closing(p.source)) p.error=true;
    } else {
        ++p.resets;
        if (!p.group->reset(p.source)) p.error=true;
    }
}
#include "region_child_config.inl"
#include "region_child_maps.inl"
#include "region_child_graph.inl"
#include "region_ornament_xml.inl"
#include "region_child_ornaments.inl"
int run(const nmb_test::OfflineImage& file,bool isSteam,void** methods) {
    auto* base=file.base;
    auto* code=base+(isSteam?0x39c0:0);
    auto cell=isSteam?0x62da320u:0x62d5050u;
    Byte manager[0x7d0]{},sentinel[24]{},nodes[32][24]{};
    Byte *bucket[]{nodes[0],nodes[31]};
    for (unsigned j=0;j<32;++j) {
        put(nodes[j],8,j?nodes[j-1]:sentinel);
        put(nodes[j],0x10,static_cast<uint16_t>(j));
        put(nodes[j],0x14,1000u+j);
    }
    put(manager,0x208,sentinel);
    put(manager,0x218,bucket);
    put(manager,0x248,sentinel);
    put(manager,0x258,bucket);
    put(manager,0x260,bucket+2);
    put(manager,0x268,bucket+2);
    put(manager,0x250,uint64_t{32});
    put(manager,0x278,uint64_t{1});
    VERIFY(install(file,cell,manager));
    VERIFY(MH_Initialize()==MH_OK);
    auto hook=[&](size_t address,auto replacement) {
        return MH_CreateHook(base+address,reinterpret_cast<void*>(replacement),nullptr)==MH_OK;
    };
    VERIFY(hook(isSteam?0x18bf4ed:0x18bbb2d,groups::RequestMask));
    VERIFY(hook(isSteam?0x18bf517:0x18bbb57,groups::RequestCovered));
    VERIFY(hook(isSteam?0x18bf606:0x18bbc46,groups::RequestRejected));
    VERIFY(hook(0x51370,fold));
    VERIFY(hook(isSteam?0x43f3c8c:0x43f03ac,realNumber));
    VERIFY(hook(isSteam?0x43f1ee0:0x43ee600,decimal));
    for (auto rva:{0x2183130,0x2182920,0x2181760,0x2181a60})
        VERIFY(hook(rva+(isSteam?0x39b0:0),emptyOrnament));
    VERIFY(hook(isSteam?0x43d8d00:0x43d5420,compareBytes));
    VERIFY(hook(isSteam?0x2367e40:0x2364490,groups::blank));
    VERIFY(hook(isSteam?0x2330140:0x232c790,groups::blank));
    VERIFY(MH_CreateHook(base+0x77b40,reinterpret_cast<void*>(&groups::text),
        reinterpret_cast<void**>(&groups::originalText))==MH_OK);
    VERIFY(hook(isSteam?0x43f72a0:0x43f39c0,alignedAllocate));
    VERIFY(hook(isSteam?0x43f7284:0x43f39a4,alignedFree));
    VERIFY(MH_CreateHook(code+0x18c3001,reinterpret_cast<void*>(&PrioritySortExit),&primaryEntry)==MH_OK);
    VERIFY(hook(isSteam?0x18c6aa6:0x18c30e6,PrioritySortExit));
    // Run the complete list function with the private TLS guard seeded below.
    VERIFY(hook(isSteam?0x18c6c23:0x18c3263,PrioritySortExit));
    VERIFY(hook(isSteam?0x43d5968:0x43d2088,acquire));
    VERIFY(hook(isSteam?0x43d5960:0x43d2080,release));
    VERIFY(hook(isSteam?0x43d8b60:0x43d5280,zero));
    VERIFY(hook(isSteam?0x43d82b0:0x43d49d0,moveBytes));
    VERIFY(MH_CreateHook(code+0x18c3ab0,reinterpret_cast<void*>(&observeReset),
        reinterpret_cast<void**>(&originalReset))==MH_OK);
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    auto make=reinterpret_cast<Make>(code+0x18ca3b0);
    auto reset=reinterpret_cast<Reset>(code+0x18ca900);
    auto destroy=reinterpret_cast<Reset>(code+0x18c2700);
    auto makeOwner=reinterpret_cast<MakeOwner>(code+0x18c2020);
    auto resetOwner=reinterpret_cast<Reset>(code+0x18c3ab0);
    auto destroyOwner=reinterpret_cast<Reset>(code+0x18c2490);
    Byte* parent=acquire(0x370);
    VERIFY(makeOwner(parent)==parent && intact());
    const auto baseline=issued-released;
    const auto before=std::to_array(live);
    auto unchanged=[&] {
        for (size_t j=0;j<before.size();++j)
            if (live[j].data!=before[j].data || live[j].size!=before[j].size) return false;
        return intact() && issued-released==baseline;
    };
    for (unsigned i=0;i<8;++i) {
        Byte* child{};
        memcpy(&child,parent+8+i*8,8);
        VERIFY(child && identity(child,parent,static_cast<uint16_t>(i),1000+i));
        memset(child+0x3c,0x55,36);
    }
    resetOwner(parent);
    VERIFY(intact() && issued-released==baseline);
    Byte cleared[36]{};
    for (unsigned i=0;i<8;++i) {
        Byte* child{};
        memcpy(&child,parent+8+i*8,8);
        VERIFY(child && identity(child,parent,static_cast<uint16_t>(i),1000+i));
        VERIFY(!memcmp(child+0x3c,cleared,sizeof cleared));
    }
    VERIFY(config(base,isSteam,methods,parent,make,reset,destroy)==0 && unchanged());
    VERIFY(mappings(base,isSteam,manager,methods,parent,make,reset,destroy)==0 && unchanged());
    VERIFY(graphTest(base,isSteam,parent,manager,make,destroy)==0 && unchanged());
    VERIFY(ornamentTest(base,isSteam,parent,manager,make,destroy)==0 && unchanged());
    for (uint16_t j=0;j<=32;++j) {
        auto index=j==32?uint16_t{65535}:j;
        auto id=j==32?0u:1000u+j;
        auto* child=acquire(0x9b0);
        VERIFY(make(child,parent,index)==child && intact() && identity(child,parent,index,id));
        memset(child+0x3c,0x55,36);
        reset(child);
        VERIFY(intact() && identity(child,parent,index,id) && !memcmp(child+0x3c,cleared,sizeof cleared));
        destroy(child);
        release(child,0x9b0);
        VERIFY(unchanged());
    }
    using namespace nmb::region::children;
    Group group(base,isSteam?children::steam:children::ubisoft);
    Source source{parent,manager,1};
    Identity ids[24]{};
    for (uint16_t j=8;j<32;++j) ids[31-j]={1000u+j,j};
    VERIFY(!group.build({parent,manager,0},ids));
    VERIFY(!group.build({parent,nodes[0],1},ids));
    Identity bad[]{{1008,8},{1008,9}};
    VERIFY(!group.build(source,bad));
    bad[1]={1009,8};
    VERIFY(!group.build(source,bad));
    bad[1]={555,9};
    VERIFY(!group.build(source,bad) && unchanged());
    // Each failed outer allocation must tear down precisely the
    // completed prefix and leave all parent allocations untouched.
    for (int j=0;j<24;++j) {
        childCount=0;
        failAt=j;
        VERIFY(!group.build(source,ids) && childCount==size_t(j+1));
        VERIFY(unchanged() && !group.get(source,ids[23]));
    }
    failAt=-1;
    Byte untouched[0x370];
    memcpy(untouched,parent,sizeof untouched);
    VERIFY(group.build(source,ids) && !group.build(source,ids));
    VERIFY(issued-released==baseline+24*23 && intact());
    VERIFY(!group.get(source,{1007,7}) && !group.get(source,{1008,32}));
    VERIFY(!group.get({parent,manager,2},ids[0]) && !group.reset({parent,manager,2}));
    VERIFY(!group.get({nodes[0],manager,1},ids[0]) && !group.get(source,{1008,31}));
    for (auto id:ids) {
        auto* child=group.get(source,id);
        VERIFY(child && identity(child,parent,id.ordinal,id.guid));
        memset(child+0x3c,0x55,36);
    }
    VERIFY(group.reset(source));
    for (auto id:ids) {
        auto* child=group.get(source,id);
        VERIFY(child && !memcmp(child+0x3c,cleared,sizeof cleared));
    }
    VERIFY(!memcmp(untouched,parent,sizeof untouched));
    group.retire();
    group.retire();
    VERIFY(unchanged() && !group.get(source,ids[0]) && !group.reset(source));
    Byte* subset[]{nodes[0],nodes[15]};
    put(manager,0x258,subset);
    put(manager,0x260,subset+2);
    put(manager,0x268,subset+2);
    put(manager,0x250,uint64_t{16});
    source.generation=2;
    VERIFY(group.build(source,ids));
    VERIFY(issued-released==baseline+8*23);
    for (auto id:ids) VERIFY(bool(group.get(source,id))==(id.ordinal<16));
    auto stale=source;
    --stale.generation;
    VERIFY(!group.closing(stale) && !group.get(stale,ids[23]) && group.get(source,ids[23]));
    DWORD protection{},restored{};
    VERIFY(VirtualProtect(base+cell,8,PAGE_READWRITE,&protection));
    put(base,cell,uintptr_t{});
    VERIFY(VirtualProtect(base+cell,8,protection,&restored));
    VERIFY(!group.get(source,ids[23]) && !group.closing(source) && unchanged());
    VERIFY(VirtualProtect(base+cell,8,PAGE_READWRITE,&protection));
    put(base,cell,manager);
    VERIFY(VirtualProtect(base+cell,8,protection,&restored));
    VERIFY(!group.get(source,ids[23]));
    put(manager,0x258,bucket);
    put(manager,0x260,bucket+2);
    put(manager,0x268,bucket+2);
    put(manager,0x250,uint64_t{32});
    put(manager,0x260,bucket+1);
    VERIFY(!group.build(source,ids) && unchanged());
    put(manager,0x260,bucket+2);
    put(manager,0x268,bucket+1);
    VERIFY(!group.build(source,ids) && unchanged());
    put(manager,0x268,bucket+2);
    destroyOwner(parent);
    for (unsigned j=0;j<8;++j) {
        uintptr_t slot{};
        memcpy(&slot,parent+8+8*j,8);
        VERIFY(!slot);
    }
    release(parent,0x370);
    VERIFY(issued==released && intact());

    // Exercise the real reset calls from the constructor and destructor.
    // The test owns one parent at a time, never an ambient world registry.
    parent=acquire(0x370);
    for (unsigned pass=0;pass<2;++pass) {
        memset(parent,0xcd,0x370);
        Source current{parent,manager,10u+pass};
        OwnerProbe trace{&group,current,ids,code+0x18c238c,code+0x18c24b1};
        probe=&trace;
        VERIFY(makeOwner(parent)==parent && !trace.error && trace.builds==1);
        VERIFY(issued-released==baseline+24*23);
        if (pass) {
            Source previous{parent,manager,current.generation-1};
            VERIFY(!group.get(previous,ids[0]) && !group.closing(previous));
        }
        for (auto id:ids) {
            auto* child=group.get(current,id);
            VERIFY(child);
            memset(child+0x3c,0x55,36);
        }
        resetOwner(parent);
        VERIFY(!trace.error && trace.resets==1 && !group.closing({nodes[0],manager,current.generation}));
        for (auto id:ids) {
            auto* child=group.get(current,id);
            VERIFY(child && !memcmp(child+0x3c,cleared,sizeof cleared));
        }
        destroyOwner(parent);
        probe=nullptr;
        VERIFY(!trace.error && trace.closes==1 && !group.get(current,ids[0]));
        VERIFY(issued==released+1 && intact());
    }
    release(parent,0x370);
    VERIFY(issued==released && intact());
    printf("ConstructionAI lifecycle %zu allocated, %zu released, native family %zu blocks\n",issued,released,baseline);
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    DWORD old{},ignored{};
    VERIFY(VirtualProtect(base+cell,8,PAGE_READWRITE,&old));
    put(base,cell,uintptr_t{});
    VERIFY(VirtualProtect(base+cell,8,old,&ignored));
    return 0;
}
}
