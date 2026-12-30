#pragma once
#include <cstdint>
#include <span>
#include <cstddef>

namespace reachability_draft {
// Pure snapshot model. No engine pointers, no order authority.
// All three maps must be coherent and current. Coordinates are inclusive.
// A full result describes mask agreement only, never permanent exclusion.
struct Bits {
    std::span<const std::uint32_t> words;
    unsigned width, height, stride;
    bool covers(unsigned x, unsigned y) const {
        return x < width && y < height && stride > ((width-1u)>>5)
            && height <= words.size()/stride;
    }
    bool full(unsigned left, unsigned right, unsigned y) const {
        const auto row = words.data() + std::size_t(y)*stride;
        const unsigned a=left>>5, b=right>>5;
        const auto first=~0u << (left & 31u);
        const auto last=~0u >> (31u-(right & 31u));
        if (a==b) return (~row[a] & first & last)==0;
        if ((~row[a] & first) || (~row[b] & last)) return false;
        for (auto k=a+1;k<b;++k) if (row[k]!=~0u) return false;
        return true;
    }
};
enum class Result { Unknown, Possible, MasksAgree };
struct Box { int left,top,right,bottom; };
inline Result inspect(Bits base, Bits padded, Bits coarse, Box box, bool coherent) {
    if (!coherent || box.left<0 || box.top<0 || box.right<box.left ||
        box.bottom<box.top || base.width!=padded.width || base.height!=padded.height)
        return Result::Unknown;
    const auto x=unsigned(box.right), y=unsigned(box.bottom);
    const auto l=unsigned(box.left), t=unsigned(box.top);
    if (!base.covers(x,y) || !padded.covers(x,y) || !coarse.covers(x>>3,y>>3))
        return Result::Unknown;
    for (auto j=t>>3;j<=(y>>3);++j)
        if (!coarse.full(l>>3,x>>3,j)) return Result::Possible;
    for (auto j=t;j<=y;++j)
        if (!base.full(l,x,j) || !padded.full(l,x,j)) return Result::Possible;
    return Result::MasksAgree;
}
}
