namespace overflow {
Byte* active{};
unsigned secondaryLookups{},fallback{},removed{},destroyed{},counts{};
bool invalid{};
Byte validOwner(Byte* ref) {
    return active && field<Byte*>(ref,8)==field<Byte*>(active,8);
}
Byte* property(Byte*,uint32_t key,Byte required) {
    if (!required) invalid=true;
    if (key==0x2e4) return active;
    if (key==0x114) ++secondaryLookups;
    else if (key==0x34e) ++counts;
    else if (key!=0x11c) invalid=true;
    return nullptr;
}
using Unequip=void(*)(Byte*,int,int,int,Byte);
Unequip originalUnequip{};
Byte* storage{};
unsigned transfers{};
Byte* disposalPC{};
uint32_t transferKey{};
int limit(Byte*,Byte*) {return 1;}
void announce(Byte* inventory,uint32_t key) {
    if (inventory!=storage) invalid=true;
    ++transfers;
    transferKey=key;
}
void unequip(Byte* owner,int index,int target,int failBehaviour,Byte flag) {
    ++fallback;
    if (owner!=active || index!=1 || target!=-1 || failBehaviour!=3 || flag!=1) invalid=true;
    // Only expose the secondary slots during UnequipSocket. Their
    // separate resize and owner lifecycle require a different fixture.
    if (storage) {
        put(owner,0x18,storage);
        originalUnequip(owner,index,target,failBehaviour,flag);
        put(owner,0x18,uintptr_t{});
    }
}
int run(Byte* image,bool steamBuild,Byte* loaded,Byte* socket,Instance* item) {
    auto reconcile=reinterpret_cast<void(*)(Byte*)>(image+(steamBuild?0x104f380:0x104b9e0));
    auto desired=reinterpret_cast<int(*)(Byte*)>(image+(steamBuild?0x1050400:0x104ca60));
    auto search=reinterpret_cast<int(*)(Byte*,uint32_t,uint16_t*,void*)>(image+(steamBuild?0x2ebda0:0x2e8ab0));
    alignas(16) Byte owner[0x70]{},prop[0x30]{},container[0x60]{},rows[0xa8]{};
    alignas(16) Byte inventory[0x50]{},stack[0x28]{},entry[0x10]{};
    put(inventory,16,stack);
    put(inventory,24,stack+sizeof stack);
    put(inventory,32,stack+sizeof stack);
    put(stack,8,entry);
    put(stack,24,entry+sizeof entry);
    void* table[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(&property)};
    put(owner,0,table);
    put(owner,8,192729u);
    put(owner,0x18,visitor::pools[4].asset);
    put(owner,0x28,uint64_t{0x4000000000001234});
    put(prop,8,owner);
    put(prop,0x10,container);
    put(container,0,rows);
    put(container,16,rows+0x70);
    put(container,0x3c,192729u);
    auto mask=field<uint64_t>(socket,0x18);
    auto count=field<uint32_t>(socket,0x10);
    active=prop;
    // Keep an incompatible row within capacity, relocate a compatible
    // excess row, then force fallback by mask or a busy destination.
    for (unsigned trial=0;trial<7;++trial) {
        const int slots=trial?1:2;
        const bool moved=trial==1;
        const bool rejected=trial>=2;
        const bool full=trial==6;
        const bool stored=trial==4 || trial==5;
        storage=(stored || full)?inventory:nullptr;
        put(stack,16,entry);
        memset(entry,0,sizeof entry);
        if (full) {
            put(entry,0,oldId);
            put(entry,8,231u);
            put(stack,16,entry+16);
        }
        // Distinguish the final unplaced-list cleanup from a socket
        // still occupied when reconciliation shrinks the main vector.
        disposalPC=image+(full?(steamBuild?0x10541f0:0x1050850):(steamBuild?0x2ecddb:0x2e9aeb));
        transfers=transferKey=secondaryLookups=0;
        put(socket,0x10,slots);
        put(socket,0x18,(moved || trial==3 || trial==5)?mask:uint64_t{0});
        put(container,8,rows+0x70);
        memset(rows,0,0x38);
        if (trial==3 || trial==5) rows[0x32]=1;
        memcpy(rows+0x38,loaded,0x38);
        memset(rows+0x70,0xa5,0x38);
        fallback=removed=destroyed=counts=0;
        uint16_t status{};
        VERIFY(desired(prop)==slots && search(container,item->guid,&status,nullptr)==(moved?0:-1));
        reconcile(prop);
        VERIFY(!invalid && counts==3 && fallback==unsigned(rejected) &&
               secondaryLookups==unsigned(full) && destroyed==unsigned(rejected && !stored) && removed==unsigned(trial!=0));
        VERIFY(field<Byte*>(container,8)==rows+slots*0x38 &&
               field<uint64_t>(container,0x34)==0x4000000000001234ULL && field<uint32_t>(container,0x3c)==192729);
        VERIFY(field<uint64_t>(rows,0x10)==(moved?item->id:0) &&
               field<uint32_t>(rows,8)==(moved?item->guid:0) &&
               field<uint32_t>(rows,0x18)==(moved?item->guid:0));
        VERIFY(rows[0x32]==Byte(trial==3 || trial==5));
        VERIFY(transfers==unsigned(stored) && field<Byte*>(stack,16)==entry+((stored || full)?16:0));
        if (full) VERIFY(field<uint64_t>(entry,0)==oldId && field<uint32_t>(entry,8)==231);
        if (stored) VERIFY(transferKey==item->guid && field<uint64_t>(entry,0)==item->id &&
                           field<uint32_t>(entry,8)==item->guid);
        if (!trial) VERIFY(!memcmp(rows+0x38,loaded,0x38));
        else VERIFY(!field<uint64_t>(rows,0x48) && !field<uint32_t>(rows,0x40) &&
                    !field<uint32_t>(rows,0x50));
        for (unsigned j=0x70;j<sizeof rows;++j) VERIFY(rows[j]==0xa5);
    }
    storage=nullptr;
    active=nullptr;
    put(socket,0x10,count);
    put(socket,0x18,mask);
    return 0;
}
}
