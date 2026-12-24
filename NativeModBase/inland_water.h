#pragma once
#include "layouts/offsets.h"
#include <cstdint>
#include <cstring>
#include <cmath>
#include <initializer_list>
#include <emmintrin.h>

namespace nmb::inland {
namespace fields = anno1800::game;
using Ptr = const void*;
struct Services {
    Ptr (*world)();
    Ptr (*manager)();
    Ptr (*building)(Ptr);
    Ptr dense, sparse, tree;
};

template<class T> inline T load(Ptr p,size_t offset) {
    T value;
    std::memcpy(&value,static_cast<const unsigned char*>(p)+offset,sizeof value);
    return value;
}
struct Box { unsigned left,top,right,bottom; };

inline bool full(Ptr mask,unsigned size,Box b) {
    using M=fields::CombatWaterMask;
    if (!mask || load<unsigned>(mask,M::width.offset)!=size ||
        load<unsigned>(mask,M::height.offset)!=size) return false;
    const auto stride=load<unsigned>(mask,M::stride.offset);
    const auto words=load<const unsigned*>(mask,M::words.offset);
    if (!words || stride!=(size+31)/32 || b.right>=size || b.bottom>=size) return false;
    const unsigned a=b.left>>5, z=b.right>>5;
    const auto first=~0u<<(b.left&31), last=~0u>>(31-(b.right&31));
    for (auto y=b.top;y<=b.bottom;++y) {
        const auto row=words+size_t(y)*stride;
        if (a==z) {
            if (~row[a]&first&last) return false;
        } else {
            if ((~row[a]&first) || (~row[z]&last)) return false;
            for (auto i=a+1;i<z;++i) if (~row[i]) return false;
        }
    }
    return true;
}

// The low pair must be 01 in every final cell. Do not read past a row.
inline bool blockedRow(const unsigned* p,unsigned count) {
    const auto mask=_mm_set1_epi32(3),one=_mm_set1_epi32(1);
    auto wrong=[&](const unsigned* q) {
        return _mm_and_si128(mask,_mm_xor_si128(one,_mm_loadu_si128(reinterpret_cast<const __m128i*>(q))));
    };
    for (;count>=16;p+=16,count-=16) {
        auto a=_mm_or_si128(wrong(p),wrong(p+4));
        auto b=_mm_or_si128(wrong(p+8),wrong(p+12));
        if (_mm_movemask_epi8(_mm_cmpeq_epi32(_mm_or_si128(a,b),_mm_setzero_si128()))!=0xffff) return false;
    }
    for (unsigned i=0;i<count;++i) if ((p[i]&3)!=1) return false;
    return true;
}

// Uniform nodes cover an entire square. Native child index is 2*xBit+zBit.
inline bool blockedNode(Ptr node,unsigned x,unsigned z,unsigned side,Box b) {
    using N=fields::CombatWaterNode;
    const auto flags=load<unsigned>(node,N::flags.offset)&3;
    if (flags!=3) return flags==1;
    if (side<=1) return false;
    auto children=load<const unsigned char*>(node,N::children.offset);
    if (!children) return false;
    const auto half=side/2;
    for (unsigned i=0;i<4;++i) {
        auto left=x+(i>>1)*half, top=z+(i&1)*half;
        if (left>b.right || top>b.bottom || left+half<=b.left || top+half<=b.top) continue;
        if (!blockedNode(children+i*16,left,top,half,b)) return false;
    }
    return true;
}

inline bool blocked(const Services& api,Ptr grid,unsigned size,Box b) {
    using namespace anno1800::game;
    auto table=load<Ptr>(grid,CombatWaterGrid::table.offset);
    if (!table) return false;
    if (table==api.dense) {
        auto cells=load<const unsigned*>(grid,CombatWaterDense::cells.offset);
        if (!cells) return false;
        for (auto y=b.top;y<=b.bottom;++y)
            if (!blockedRow(cells+size_t(y)*size+b.left,b.right-b.left+1)) return false;
        return true;
    }
    if (table==api.sparse) {
        auto pages=load<const unsigned* const*>(grid,CombatWaterSparse::pages.offset);
        auto stride=load<unsigned>(grid,CombatWaterSparse::stride.offset);
        if (!pages || stride!=(size+15)/16) return false;
        for (auto y=b.top;y<=b.bottom;++y) {
            for (auto x=b.left;x<=b.right;) {
                auto p=pages[(y>>4)*stride+(x>>4)];
                auto n=16-(x&15);
                if (n>b.right-x+1) n=b.right-x+1;
                // Vanilla synthesizes a blocked value on an absent page.
                if (!p || !blockedRow(p+16*(y&15)+(x&15),n)) return false;
                x+=n;
            }
        }
        return true;
    }
    if (table!=api.tree) return false;
    using T=CombatWaterTree;
    auto roots=load<const unsigned char*>(grid,T::roots.offset);
    auto shift=load<unsigned>(grid,T::shift.offset), stride=load<unsigned>(grid,T::stride.offset);
    if (!roots || shift!=6 || load<unsigned>(grid,T::depth.offset)!=shift || stride!=(size+63)/64) return false;
    for (auto y=b.top>>6;y<=b.bottom>>6;++y)
        for (auto x=b.left>>6;x<=b.right>>6;++x)
            if (!blockedNode(roots+size_t(y*stride+x)*16,x*64,y*64,64,b)) return false;
    return true;
}

// Current ordinary fire only. Never return an order or navigation verdict.
// Read the calling simulation context synchronously. Retain no game pointers.
inline bool NoWater(const Services& api,float x,float z,float range) {
    using namespace anno1800::game;
    using P=CombatWaterPlanner;
    using L=CombatWaterLayer;
    using G=CombatWaterGrid;
    using W=CombatWaterWorld;
    // The limit bounds work, never weapon range. Larger searches stay native.
    if (!(range>0 && range<=128) || !std::isnormal(range*range)) return false;
    auto manager=api.manager();
    if (!manager || load<uint8_t>(manager,CombatWaterManager::initialized.offset)!=1) return false;
    auto planner=load<Ptr>(manager,CombatPathManager::context.offset);
    if (!planner || load<unsigned>(planner,P::pending.offset)) return false;
    auto updates=load<Ptr>(planner,P::updates.offset);
    if (!updates || load<Ptr>(updates,CombatWaterUpdates::begin.offset)!=
                    load<Ptr>(updates,CombatWaterUpdates::end.offset)) return false;
    auto mapping=load<Ptr>(planner,P::mapping.offset);
    auto begin=load<uintptr_t>(planner,P::begin.offset), end=load<uintptr_t>(planner,P::end.offset);
    if (!mapping || !begin || end<=begin || (end-begin)%sizeof(Ptr) || end-begin>8*sizeof(Ptr)) return false;
    const auto index=load<unsigned>(mapping,0); // Water class zero
    if (index>=(end-begin)/sizeof(Ptr)) return false;
    auto layer=load<Ptr>(reinterpret_cast<Ptr>(begin),index*sizeof(Ptr));
    if (!layer || load<uint8_t>(layer,L::kind.offset)!=0 || load<unsigned>(layer,L::scale.offset)!=1 ||
        load<float>(layer,L::width.offset)!=1.f || load<float>(layer,L::half.offset)!=.5f) return false;
    auto grid=load<Ptr>(layer,L::grid.offset);
    const auto size=load<unsigned>(layer,L::columns.offset);
    if (!grid || size<64 || size>65536 || size%8 || load<unsigned>(layer,L::rows.offset)!=size ||
        load<unsigned>(grid,G::columns.offset)!=size || load<unsigned>(grid,G::rows.offset)!=size ||
        !(x>=0 && x<float(size) && z>=0 && z<float(size))) return false;
    // Include fractional origins and both edges. Fail open at the map boundary.
    const auto radius=unsigned(std::ceil(range))+1;
    if (unsigned(x)<radius || unsigned(z)<radius || unsigned(x)+radius>=size || unsigned(z)+radius>=size) return false;
    Box b{unsigned(x)-radius,unsigned(z)-radius,unsigned(x)+radius,unsigned(z)+radius};
    for (float d:{x-float(b.left),z-float(b.top),float(b.right+1)-x,float(b.bottom+1)-z})
        if (!(d*d>range*range)) return false;
    auto world=api.world();
    if (!world || !full(load<Ptr>(world,W::coarse.offset),size>>3,
                        {b.left>>3,b.top>>3,b.right>>3,b.bottom>>3}) ||
        !full(load<Ptr>(world,W::base.offset),size,b) ||
        !full(load<Ptr>(world,W::padded.offset),size,b)) return false;
    return blocked(api,grid,size,b);
}
} // namespace nmb::inland
