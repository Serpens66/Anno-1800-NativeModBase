#pragma once
#include "participant_profiles.h"
#include <cstring>

namespace nmb::participant {
// At link rebuild the game clears +F80 but appends to +FA0. Keep
// stock-to-stock links in their original order. Repopulate only links
// involving a fixed extra from the current profiles in the original call.
class AutomaticChildren {
    using Byte=unsigned char;
    using Word=uint16_t;
    static bool extra(Word id) noexcept {
        return static_cast<unsigned>(id)-candidates.firstOrdinal<candidates.count;
    }
    template<class T>
    static T load(const Byte* p) noexcept {
        T result;
        std::memcpy(&result,p,sizeof result);
        return result;
    }
public:
    using Clear=void(*)(Byte*,Byte*);
    static void prune(Byte* cache,Clear clear) {
        auto end=load<Byte*>(cache+0xfa8);
        for(auto row=load<Byte*>(cache+0xfa0);row!=end;row+=24){
            const auto count=load<int>(row+20);
            if(count<=0)continue;
            if(extra(load<Word>(row))){
                clear(row,row+24);
                continue;
            }
            auto values=count>4?load<Byte*>(row+8):row+8;
            int kept=0;
            for(int i=0;i<count;++i){
                auto id=load<Word>(values+2*i);
                if(extra(id))continue;
                if(kept!=i)std::memcpy(values+2*kept,&id,2);
                ++kept;
            }
            if(kept==count)continue;
            if(count>4 && kept<=4){
                // The native destructor decides whether to free by count,
                // so keep the old size until it releases the external list.
                Word small[4]{};
                std::memcpy(small,values,2*kept);
                clear(row,row+24);
                std::memcpy(row+8,small,sizeof small);
            }
            std::memcpy(row+20,&kept,sizeof kept);
        }
    }
};
}
