unsigned checkedGuid{},repairGuid{},repairCalls{};
Instance* replacement{};
Byte* inspectAsset(uint32_t key) {
    checkedGuid=key;
    return nullptr;
}
Instance* recreate(Byte*,uint32_t key) {
    ++repairCalls;
    repairGuid=key;
    return replacement;
}
uint16_t sessionId(Byte*) {return 1;}

// Keep the actual pair produced by the diving draw. Exercise the other
// vector with a distinct ID and non-default time, duration and flags.
int roundTrip(Byte* image,bool steamBuild,Byte* rows,Instance* expected,Instance* externalItem,Byte* socket) {
    auto init=reinterpret_cast<void*(*)(void*)>(image+0x982f0);
    auto parse=reinterpret_cast<bool(*)(void*,const void*,uint32_t)>(image+0x99120);
    auto finish=reinterpret_cast<void(*)(void*)>(image+0x993e0);
    auto destroy=reinterpret_cast<void(*)(void*)>(image+0x98580);
    auto transfer=reinterpret_cast<void(*)(void*,void*)>(image+(steamBuild?0x10b9e50:0x10b64b0));
    auto lookup=reinterpret_cast<Instance*(*)(const uint64_t*)>(image+(steamBuild?0x2e5820:0x2e2530));
    alignas(16) Byte db[0xd8]{},input[0x50]{},output[0x50]{},extra[0x38]{};
    put(extra,8,externalItem->guid);
    put(extra,0x10,externalItem->id);
    put(extra,0x18,externalItem->guid);
    put(extra,0x20,uint64_t{0x1234567887654321});
    put(extra,0x28,uint64_t{0x2345678987654321});
    extra[0x30]=extra[0x31]=extra[0x32]=1;
    put(input,0,rows);
    put(input,8,rows+0x70);
    put(input,16,rows+0x70);
    put(input,24,extra);
    put(input,32,extra+0x38);
    put(input,40,extra+0x38);
    put(input,0x30,132u);
    put(input,0x44,17u);
    put(input,0x48,uint16_t(431));
    Byte saved[0xa8]{};
    memcpy(saved,rows,0x70);
    memcpy(saved+0x70,extra,sizeof extra);
    init(db);
    db[0x40]=0; db[0x42]=1; db[0x78]=1;
    transfer(db,input);
    finish(db);
    auto data=field<Byte**>(db,0x58);
    std::vector<Byte> bytes(data[0],data[1]);
    destroy(db);
    memset(db,0,sizeof db);
    init(db);
    VERIFY(parse(db,bytes.data(),uint32_t(bytes.size())));
    output[0x41]=1;
    transfer(db,output);
    destroy(db);
    VERIFY(!memcmp(rows,saved,0x70) && !memcmp(extra,saved+0x70,sizeof extra));
    VERIFY(field<uint32_t>(output,0x30)==132 && !output[0x41] &&
           field<uint32_t>(output,0x44)==17 && field<uint16_t>(output,0x48)==431);
    auto repair=reinterpret_cast<void(*)(Byte*)>(image+(steamBuild?0x2e5930:0x2e2640));
    for (unsigned offset:{0u,24u}) {
        auto first=field<Byte*>(output,offset);
        auto count=offset?1u:2u;
        VERIFY(first && field<Byte*>(output,offset+8)==first+count*0x38);
        for (unsigned j=0;j<count;++j) {
            auto row=first+j*0x38;
            auto before=field<Byte*>(input,offset)+j*0x38;
            VERIFY(!memcmp(row+8,before+8,4) && !memcmp(row+0x10,before+0x10,12) &&
                   !memcmp(row+0x20,before+0x20,19));
            auto id=field<uint64_t>(row,0x10);
            auto instance=offset?externalItem:j?expected:nullptr;
            VERIFY(id==(instance?instance->id:0));
            if (instance) VERIFY(lookup(&id)==instance);
            checkedGuid=repairCalls=0;
            repair(row+0x10);
            VERIFY(!repairCalls && checkedGuid==(instance?instance->guid:0u) &&
                   !memcmp(row+0x10,before+0x10,12));
            if (!offset && instance) {
                VERIFY(!overflow::run(image,steamBuild,row,socket,instance));
                // Both an absent ID and an existing ID with the wrong GUID
                // request a new item by the GUID saved in ItemReference.
                for (auto invalidId:{oldId,newId+1}) {
                    put(row,0x10,invalidId);
                    repairCalls=repairGuid=0;
                    replacement=nullptr;
                    repair(row+0x10);
                    VERIFY(repairCalls==1 && repairGuid==instance->guid &&
                           field<uint64_t>(row,0x10)==invalidId);
                    repairGuid=0;
                    replacement=instance;
                    repair(row+0x10);
                    replacement=nullptr;
                    VERIFY(repairCalls==2 && repairGuid==instance->guid && !memcmp(row+0x10,before+0x10,12));
                }
            }
        }
        heap::release(first,0);
    }
    return 0;
}
