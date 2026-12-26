#pragma once
#include "free_area_trees.h"

namespace nmb::free_area {
// The removal worker reads the cell twice. Only its second getter supplies
// the type for the queued productivity change. Never change the cell itself.
class TreeRemoval {
    inline static thread_local TreeRemoval* active_{};
    TreeRemoval* previous_=active_;
    const Byte* image_;
    bool steam_;
    const Byte* grid_;
    int x_,y_;
    unsigned reads_{};
    bool consumed_{};
    Byte type_{};
public:
    using Remove=void(*)(void*,int,int,Byte);
    using Append=void(*)(void*,int,int,uint16_t,Byte);
    using Cell=Byte(*)(void*,int,int);

    static bool sites(const Byte* image,bool steam) noexcept {
        if(!image) return false;
        const auto readPC=steam?0x8d4b78:0x8d1228;
        const auto queuePC=steam?0x8d4bd0:0x8d1280;
        auto calls=[&](int after,int target) {
            Byte op[5]{};
            int32_t delta{};
            if(!unique_types::read(image+after-5,op,5) || op[0]!=0xe8) return false;
            memcpy(&delta,op+1,4);
            return int64_t(after)+delta==target;
        };
        Byte clamp[17]{},args[14]{};
        return calls(readPC,steam?0x402460:0x3ff0e0) && calls(queuePC,steam?0x7b1970:0x7ae000) &&
            unique_types::read(image+readPC,clamp,sizeof clamp) &&
            !memcmp(clamp,"\x44\x0f\xb6\xf8\x41\x83\xff\x13\x77\x04\x84\xc0\x75\x03\x45\x8b\xfe",17) &&
            unique_types::read(image+queuePC-19,args,sizeof args) &&
            !memcmp(args,"\xc6\x44\x24\x20\0\x45\x0f\xb7\xcf\x44\x8b\xc6\x8b\xd7",14);
    }
    TreeRemoval(const Byte* image,bool steam,void* manager,int x,int y)
        :image_(image),steam_(steam),grid_(static_cast<const Byte*>(manager)+0xa0),x_(x),y_(y) { active_=this; }
    TreeRemoval(const TreeRemoval&)=delete;
    ~TreeRemoval() { active_=previous_; }

    static void observe(const void* grid,int x,int y,Byte cell,const void* caller) noexcept {
        auto frame=active_;
        if(!frame || caller!=frame->image_+(frame->steam_?0x8d4b78:0x8d1228)) return;
        ++frame->reads_;
        if(grid!=frame->grid_ || frame->x_!=x || frame->y_!=y) frame->reads_=2;
        frame->type_=cell;
    }
    static void append(Append original,void* queue,int x,int y,uint16_t type,Byte added,const void* caller,const auto& permits) {
        auto frame=active_;
        if(frame && caller==frame->image_+(frame->steam_?0x8d4bd0:0x8d1280)) {
            if(frame->consumed_ || added || frame->x_!=x || frame->y_!=y || frame->reads_>1) return;
            frame->consumed_=true;
            // Keep the stock fallback for a zero or out-of-grid read.
            if(frame->reads_ && frame->type_>=Names::first) {
                // A saved-only tile must never decrement Lumberjack. The
                // original removal still clears the tile and area counter.
                if(type!=1 || !permits(frame->type_)) return;
                type=frame->type_;
            }
        }
        original(queue,x,y,type,added);
    }
};
}
