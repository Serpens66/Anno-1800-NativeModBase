#pragma once
#include "free_area_trees.h"

namespace nmb::free_area {
// The generated property resets itself before requesting the text. Leave
// inheritance, stock names and [NONE] entirely with that reader.
class Productivity {
    inline static thread_local Productivity* active_{};
    Productivity* prior_=active_;
    const Names* names_;
    const void* reader_;
    uint16_t ordinal_=UINT16_MAX;
    unsigned seen_{};

    Productivity(const Names* names,const void* reader):names_(names),reader_(reader) { active_=this; }
    ~Productivity() { active_=prior_; }
    Productivity(const Productivity&)=delete;
public:
    using Reader=Byte(*)(Byte*,Byte*);
    static bool sites(const Byte* image,bool steam) noexcept {
        if(!image) return false;
        auto at=image+(steam?0x22474a0:0x2243af0);
        auto table=image+(steam?0x52ed950:0x52e6aa8);
        const Byte *method{},*reset{};
        Byte code[0x1a6]{};
        int32_t delta{};
        if(!unique_types::read(table+8,&method,sizeof method) || method!=at ||
           !unique_types::read(table+0x18,&reset,sizeof reset) || reset!=image+(steam?0x2247080:0x22436d0) ||
           !unique_types::read(at,code,sizeof code) || code[0x8d]!=0xe8) return false;
        memcpy(&delta,code+0x8e,4);
        return (at-image)+0x92+delta==0x77b40 &&
            !memcmp(code,"\x48\x89\x5c\x24\x18\x48\x89\x54\x24\x10\x55\x56\x57\x41\x54\x41",16) &&
            !memcmp(code+0x92,"\x41\x0f\xb7\x45\x1c",5) &&
            !memcmp(code+0x183,"\x41\x83\xff\x14",4) &&
            !memcmp(code+0x1a1,"\x66\x45\x89\x65\x1c",5);
    }
    static void text(const void* reader,const void* caller,const void* token) {
        auto frame=active_;
        if(!frame || !frame->names_ || reader!=frame->reader_ || !token) return;
        auto& names=*frame->names_;
        if(caller!=names.image()+(names.steam()?0x2247532:0x2243b82) || ++frame->seen_!=1) return;
        auto error=GetLastError();
        auto compare=reinterpret_cast<int(*)(const void*,const char*)>(names.image()+0x50c20);
        uint16_t ordinal=Names::first;
        for(auto& row:names.tail()) {
            if(!compare(token,row.name.c_str())) {
                frame->ordinal_=ordinal;
                break;
            }
            ++ordinal;
        }
        SetLastError(error);
    }
    // A null table also creates a frame to isolate nested stock reads.
    static Byte read(const Names* names,Byte* target,Byte* reader,Reader original,
                     bool (*valid)() noexcept=nullptr) {
        Productivity frame(names,reader);
        auto ok=original(target,reader);
        if(ok && frame.seen_==1 && frame.ordinal_!=UINT16_MAX && (!valid || valid()))
            memcpy(target+0x1c,&frame.ordinal_,sizeof frame.ordinal_);
        return ok;
    }
};
}
