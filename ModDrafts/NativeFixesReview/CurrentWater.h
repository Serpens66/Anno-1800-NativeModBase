#pragma once
#include "PackedWater.h"
#include <cmath>
#include <emmintrin.h>

namespace reachability_draft {
// Current normal attack only, never evidence for abandoning an order.
// An origin can be anywhere inside its cell. Include both edges and use
// the same non-negative squared float comparisons as ordinary FireTick.
enum class WindowResult { Unknown, Possible, NoCurrentWaterCell };
struct DenseWater {
    std::span<const std::uint32_t> cells;
    unsigned width, height;
};
inline WindowResult currentWindow(Bits base,Bits padded,Bits coarse,DenseWater water,
                                  float x,float z,float range,bool coherent) {
    constexpr auto unknown=WindowResult::Unknown, possible=WindowResult::Possible;
    // Unit scale and a fully materialized, synchronized dense layer only.
    // These limits are work/precision guards, never gameplay range caps.
    if(!coherent || water.width!=base.width || water.height!=base.height ||
       !water.width || !water.height || water.width>65536 || water.height>65536 ||
       water.cells.size()/water.width<water.height ||
       !(x>=0 && x<float(water.width) && z>=0 && z<float(water.height)) ||
       !(range>0 && range<=128))return unknown;
    const float squared=range*range;
    if(!std::isnormal(squared))return unknown;
    const auto radius=int(std::ceil(range))+1;
    Box box{int(x)-radius,int(z)-radius,int(x)+radius,int(z)+radius};
    if(box.left<0 || box.top<0 || box.right>=int(water.width) || box.bottom>=int(water.height))
        return unknown;
    // Verify that the excluded half planes cannot pass the native range check.
    for(float d:{x-float(box.left),z-float(box.top),float(box.right+1)-x,float(box.bottom+1)-z})
        if(!(d*d>squared))return unknown;
    auto masks=inspect(base,padded,coarse,box,true);
    if(masks!=Result::MasksAgree)return masks==Result::Possible?possible:unknown;
    for(int row=box.top;row<=box.bottom;++row){
        auto cells=water.cells.data()+std::size_t(row)*water.width;
        // Fold mismatched low bits in groups of 16 without crossing the row.
        int col=box.left;
        const auto mask=_mm_set1_epi32(3),one=_mm_set1_epi32(1);
        auto wrong=[&](int i){
            auto v=_mm_loadu_si128(reinterpret_cast<const __m128i*>(cells+i));
            return _mm_and_si128(mask,_mm_xor_si128(v,one));
        };
        for(;col+15<=box.right;col+=16){
            auto a=_mm_or_si128(wrong(col),wrong(col+4));
            auto b=_mm_or_si128(wrong(col+8),wrong(col+12));
            auto ok=_mm_cmpeq_epi32(_mm_or_si128(a,b),_mm_setzero_si128());
            if(_mm_movemask_epi8(ok)!=0xffff)return possible;
        }
        for(;col<=box.right;++col)
            if((cells[col]&3u)!=1u)return possible;
    }
    return WindowResult::NoCurrentWaterCell;
}
}
