namespace text_test {
Byte owner[0xc0]{},entry[0x50]{};
std::vector<std::string> seen;
bool writing{},valid{};
int error{};
int* status() { return &error; }
long parse(const char* key,char** end,int radix) {
    return std::strtol(key,end,radix);
}
void record(void* map,const char* key) {
    valid=valid && map==owner+0x60;
    seen.emplace_back(key);
}
void* lookupKey(void* map,const char* key,uint64_t) {
    valid=valid && !writing;
    record(map,key);
    return nullptr; // The empty owner has a null end sentinel.
}
void* add(void* map,void* out,const char* key) {
    valid=valid && writing;
    record(map,key);
    put(static_cast<Byte*>(out),0,entry);
    return out;
}
void initial(void** target,const char* key,Byte* label) {
    valid=valid && *target==owner;
    if (writing) {
        put(label,0,wchar_t{'X'});
        put(label,2,wchar_t{});
        put(label,0x10,size_t{1});
    }
    record(owner+0x60,key);
}
int exercise(const Groups& snapshot,const Expanded* values,Original* rows) {
    auto run=reinterpret_cast<void(*)(void*,void*)>(base+(otherBuild?0x766720:0x762e60));
    VERIFY(MH_Initialize()==MH_OK);
    auto hook=[](size_t rva,auto target) {
        return MH_CreateHook(base+rva,reinterpret_cast<void*>(target),nullptr)==MH_OK;
    };
    VERIFY(hook(otherBuild?0x43e97e0:0x43e5f00,status));
    VERIFY(hook(otherBuild?0x43e9590:0x43e5cb0,parse));
    VERIFY(hook(otherBuild?0x766f90:0x7636d0,initial));
    VERIFY(hook(otherBuild?0x7de340:0x7da9f0,add));
    VERIFY(hook(0xb2ac0,lookupKey));
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    valid=true;
    Byte node[0x20]{},tree[0x80]{};
    put(node,0,node);
    node[0x19]=1;
    put(tree,0,node);
    put(tree,0x38,size_t{7});
    put(tree,0x78,size_t{15});
    put(entry,0x48,size_t{7});
    for (bool write:{false,true}) {
        writing=write;
        for (uint32_t guid:{0u,333u,444u,107u,206u,999u,1008u,1131u}) {
            auto key=std::to_string(guid);
            memcpy(tree+0x60,key.c_str(),key.size()+1);
            put(tree,0x70,key.size());
            seen.clear();
            put(entry,0x30,wchar_t{});
            run(owner,tree);
            std::vector<std::string> expected{key};
            auto collect=[&](uint32_t id){expected.push_back(std::to_string(id));};
            const auto& row=values[guid==206 || guid==1131?1:0];
            if (guid && guid!=999 && guid<1000)
                for (size_t j=0;j<8;++j)
                    if (row[j] && row[j]!=guid) collect(row[j]);
            VERIFY(valid && seen==expected);
            wchar_t label{};
            memcpy(&label,entry+0x30,sizeof label);
            VERIFY(label==(write && seen.size()>1?L'X':0));
            snapshot.textTargets(guid,true,[&](uint32_t id){seen.push_back(std::to_string(id));});
            expected.resize(1);
            if (guid && guid!=999)
                for (auto id:row)
                    if (id && id!=guid) collect(id);
            VERIFY(seen==expected);
            seen.resize(1);
            snapshot.textTargets(guid,false,[&](uint32_t id){seen.push_back(std::to_string(id));});
            VERIFY(seen==expected);
        }
    }
    // The converter formats a signed DWORD. Preserve repeated targets
    // and distinguish a legitimate negative text key from unsigned decimal.
    auto before=rows[0];
    rows[0]={333,UINT32_MAX,UINT32_MAX,333,0,0,0,0};
    Expanded special{};
    memcpy(special.data(),rows,sizeof(Original));
    special[31]=0x80000000u;
    auto signedSet=Groups::make({rows,1},{&special,1},~0u);
    VERIFY(signedSet);
    memcpy(tree+0x60,"333",4);
    put(tree,0x70,size_t{3});
    seen.clear();
    run(owner,tree);
    const std::vector<std::string> native{"333","-1","-1"};
    VERIFY(valid && seen==native);
    signedSet->textTargets(333,true,[&](uint32_t id){
        seen.push_back(std::to_string(static_cast<int32_t>(id)));
    });
    VERIFY(seen.size()==4 && seen.back()=="-2147483648");
    std::vector<uint32_t> all;
    signedSet->textTargets(333,false,[&](uint32_t id){all.push_back(id);});
    const std::vector<uint32_t> wanted{UINT32_MAX,UINT32_MAX,0x80000000u};
    VERIFY(all==wanted);
    rows[0]=before;
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    return 0;
}
}
