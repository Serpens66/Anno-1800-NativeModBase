#pragma once
#include "enum_archive_live.h"
#include "free_area_archive.h"

// Private paired-image path. Manager and grid calls share one synchronous
// scope. Never pass a borrowed manager to another thread or sibling.
namespace nmb::enum_archive::live::tree {
using Frame=SessionWrites::Frame;
using Method=TreeGrid::Wrapper;
inline Method manager{},write{},bits{};
inline void (*parse)(void*,void*){};

struct Visit {
    inline static thread_local Visit* top{};
    Visit* outer=top;
    void *self{},*db{},*context{};
    const World* world{};
    WorldKey key{};
    uint64_t receipt{};
    bool written{};
    DWORD writeError{};
    Visit() { top=this; }
    ~Visit() { top=outer; }
    Visit(const Visit&)=delete;
};
inline void Manager(void* self,void* db,void* context) {
    auto error=GetLastError();
    auto pc=_ReturnAddress();
    Visit visit;
    auto world=SessionRead::treeWorld(db);
    auto key=Frame::treeWorld(db);
    if (!world && !key.generation) {
        SetLastError(error);
        return manager(self,db,context);
    }
    visit.self=self;
    visit.db=db;
    visit.context=context;
    visit.receipt=src::pass.published();
    if (world) {
        if (key.generation) {
            Frame::rejectField(db);
            SessionRead::rejectField(db);
        } else {
            visit.world=world;
            visit.key=world->key;
            TreeGrid::ReadScope scope(*world,const_cast<void*>(world->job),visit.key,visit.receipt,
                self,db,context,image,steam,pc,codec);
            if (scope.ready()) {
                SetLastError(error);
                manager(self,db,context);
                error=GetLastError();
                if (src::pass.published()!=visit.receipt || !scope.finish() || !TreeReplay::remember(world,self))
                    SessionRead::rejectField(db);
            }
        }
    } else {
        visit.key=key;
        auto map=Frame::trees(db,key,visit.receipt,self,context);
        if (map && self && site(pc,0x916b67,0x91a4b7) &&
            site(map->managerTable,0x50e6218,0x50e98a8) && native::read<void*>(self,0)==map->managerTable) {
            SetLastError(error);
            manager(self,db,context);
            error=GetLastError();
        }
        if (!visit.written || !map || Frame::trees(db,key,src::pass.published(),self,context)!=map)
            Frame::rejectField(db);
    }
    SetLastError(error);
}
inline void Projected(void* db,void* label,void* grid) {
    auto v=Visit::top;
    SetLastError(v->writeError);
    write(db,label,grid);
    v->writeError=GetLastError();
}
inline void Write(void* db,void* label,void* grid) {
    auto v=Visit::top;
    if (!v || !v->self || v->db!=db || v->world || !site(_ReturnAddress(),0x8cfec0,0x8d3810))
        return write(db,label,grid);
    v->writeError=GetLastError();
    if (v->written || !TreeGrid::encode(v->key,v->receipt,v->self,db,v->context,label,grid,Projected))
        Frame::rejectField(db);
    else v->written=true;
    SetLastError(v->writeError);
}
inline void Parse(void* grid,void* db) {
    auto pc=_ReturnAddress();
    parse(grid,db);
    auto error=GetLastError();
    auto v=Visit::top;
    if (v && v->world && v->db==db && site(pc,0x8cfd1e,0x8d366e)) {
        auto& world=*v->world;
        if (!TreeGrid::decode(world,const_cast<void*>(world.job),v->key,src::pass.published(),
                              v->self,db,v->context,grid,pc)) {
            // The signed width gates the copy loop. Keep the allocation
            // pointers intact for the original temporary destructor.
            *static_cast<int32_t*>(grid)=0;
        }
    }
    SetLastError(error);
}
inline void Bits(void* db,void* label,void* grid) {
    auto pc=_ReturnAddress();
    bits(db,label,grid);
    auto error=GetLastError();
    auto v=Visit::top;
    if (v && v->world && v->db==db && site(pc,0x8cff0d,0x8d385d))
        TreeGrid::ReadScope::legacy(v->self,db,pc);
    SetLastError(error);
}
inline const Entry targets[]{
    target(0x8cf5e0,0x8d2f30,"\x48\x89\x54\x24\x10\x48\x89\x4c\x24\x08\x55\x53\x56\x57\x41\x54","enum.tree.manager",Manager,manager),
    target(0x909950,0x90d2a0,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x80\x79\x40\x00\x48\x8d","enum.tree.write",Write,write),
    target(0x957750,0x95b0a0,"\x48\x89\x5c\x24\x20\x48\x89\x4c\x24\x08\x55\x56\x57\x41\x54\x41","enum.tree.parse",Parse,parse),
    target(0x2b33b0,0x2b66a0,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x80\x79\x40\x00\x49\x8b","enum.tree.bits",Bits,bits)
};
inline bool dependencies(Byte* base,bool s) {
    if (!base) return false;
    void* method{};
    if (!unique_types::read(base+(s?0x50e98a8:0x50e6218)+0xa8,&method,sizeof method) ||
        method!=base+(s?0x8d2f30:0x8cf5e0)) return false;
    for (auto pc:{s?0x89162d:0x88dcdd,s?0x91a4b7:0x916b67}) {
        Byte call[6]{};
        if (!unique_types::read(base+pc-6,call,sizeof call) ||
            std::memcmp(call,"\xff\x90\xa8\0\0\0",6)) return false;
    }
    if (!src::direct(base,s?0x8d380b:0x8cfebb,s?0x90d2a0:0x909950) ||
        !src::direct(base,s?0x8d3669:0x8cfd19,s?0x95b0a0:0x957750) ||
        !src::direct(base,s?0x8d3858:0x8cff08,s?0x2b66a0:0x2b33b0)) return false;
    return true;
}
inline bool prepare(HookRegistry& registry,Byte* base,bool s) {
    if (!dependencies(base,s)) return false;
    auto staged=registry;
    for (auto& e:targets) {
        auto spec=e.hook;
        spec.target=base+(s?e.s:e.u);
        Byte bytes[16]{};
        if (!unique_types::read(spec.target,bytes,sizeof bytes) ||
            std::memcmp(bytes,e.bytes,sizeof bytes) || !staged.require(spec)) return false;
    }
    registry=std::move(staged);
    return true;
}
} // namespace nmb::enum_archive::live::tree
