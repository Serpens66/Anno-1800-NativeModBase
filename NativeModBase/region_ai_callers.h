#pragma once
#include "item_allocation_hook_check.h"

namespace nmb::enum_sources::ai {
// Only adjacent CALL owner / MOVZX EDX,[context+C0] / MOV RCX,RAX /
// CALL child sequences. Use the actual WORD source, never the ordinal
// alone. Each address is the second CALL, sorted on both images.
enum Register : unsigned { rbx,rbp,rsi,rdi,r13,r14,raxContext };
struct Caller {
    unsigned u,s;
    Register context;
    bool alternateMove{};
    unsigned call(bool steamProfile) const {return steamProfile?s:u;}
    unsigned length() const {return context>=r13?21:20;}
    bool matches(const unsigned char* moduleBase,bool steamProfile) const noexcept {
        using Byte=unsigned char;
        auto at=call(steamProfile);
        auto n=length();
        Byte bytes[21];
        if (!item_allocation::HookCheck::read(moduleBase+at+5-n,bytes,n)) return false;
        auto target=[](const Byte* p,unsigned next,unsigned expected) {
            int32_t displacement;
            memcpy(&displacement,p+1,4);
            return *p==0xe8 && int64_t(next)+displacement==expected;
        };
        auto shift=steamProfile?0x39c0u:0;
        if (!target(bytes,at+10-n,0x1450130+shift) ||
            !target(bytes+n-5,at+5,0x18c3590+shift)) return false;
        constexpr Byte mod[]{0x93,0x95,0x96,0x97,0x95,0x96};
        const Byte load[]{0x0f,0xb7,mod[context],0xc0,0,0,0};
        return (n==20 || bytes[5]==0x41) && !memcmp(bytes+n-15,load,sizeof load) &&
            !memcmp(bytes+n-8,alternateMove?"\x48\x89\xc1":"\x48\x8b\xc8",3);
    }
};
inline constexpr Caller pairs[]{
    {0x145b727,0x145f0e7,rbx},{0x145b970,0x145f330,rdi},{0x145bace,0x145f48e,rdi},{0x145bc27,0x145f5e7,rbx},
    {0x145beb9,0x145f879,rbx},{0x145c072,0x145fa32,rbx},{0x145c1b3,0x145fb73,rbx},{0x145c3fe,0x145fdbe,rsi},
    {0x145c719,0x14600d9,rbx},{0x145cd30,0x14606f0,rbp},{0x145cef9,0x14608b9,rbx},{0x145d528,0x1460ee8,rbx},
    {0x145d763,0x1461123,rbx},{0x145da4d,0x146140d,rbx},{0x145db4f,0x146150f,rdi},{0x145dd4f,0x146170f,rsi},
    {0x145dd79,0x1461739,rbx},{0x145df19,0x14618d9,rbx},{0x145e195,0x1461b55,rbx},{0x145e3c4,0x1461d84,rbx},
    {0x145f2e3,0x1462ca3,rbx},{0x14603b7,0x1463d77,rbx},{0x1464033,0x14679f3,rdi},{0x1466623,0x1469fe3,rbx},
    {0x1469f91,0x146d951,rbx},{0x146db26,0x14714e6,rbx},{0x146f74b,0x147310b,rbx},{0x146f927,0x14732e7,rbx},
    {0x146fb5e,0x147351e,rbx},{0x146ff60,0x1473920,rdi},{0x1470bc4,0x1474584,rbx},{0x147197d,0x147533d,rbx},
    {0x147404c,0x1477a0c,rbp},{0x1475c2e,0x14795ee,rdi},{0x147a1f8,0x147dbb8,rbx},{0x147cbb5,0x1480575,rbp},
    {0x147cc60,0x1480620,rdi},{0x147d177,0x1480b37,rdi},{0x147d2ba,0x1480c7a,rdi},{0x147d404,0x1480dc4,rbp},
    {0x147d961,0x1481321,rbx},{0x1482221,0x1485be1,rbx},{0x1482d0b,0x14866cb,rdi},{0x14834f5,0x1486eb5,rbx},
    {0x1483802,0x14871c2,rbx},{0x1484386,0x1487d46,rbx},{0x1484620,0x1487fe0,rdi},{0x14847dc,0x148819c,r14},
    {0x1484eb0,0x1488870,rbx},{0x14854b9,0x1488e79,rbx},{0x148634a,0x1489d0a,rdi},{0x1486cc6,0x148a686,rbx},
    {0x14874aa,0x148ae6a,rbx},{0x148c7ff,0x14901bf,rbx},{0x148d533,0x1490ef3,rdi},{0x189b7bc,0x189f17c,rbx},
    {0x189e955,0x18a2315,rbx},{0x189eb95,0x18a2555,rbx},{0x189f024,0x18a29e4,rbx},{0x189fc37,0x18a35f7,rbx},
    {0x18a01b7,0x18a3b77,rbx},{0x18a19e9,0x18a53a9,rbx},{0x18a216a,0x18a5b2a,rbx},{0x18a2937,0x18a62f7,rbx},
    {0x18aa2b4,0x18adc74,rbx},{0x18ab800,0x18af1c0,rdi},{0x18b3f78,0x18b7938,rbx},{0x18be223,0x18c1be3,rsi},
    {0x1a26a1f,0x1a2a3df,rbx},{0x1a26a6d,0x1a2a42d,rbx},{0x1a26cbe,0x1a2a67e,rdi},{0x1a26f63,0x1a2a923,rdi},
    {0x1a29e17,0x1a2d7d7,rbx},{0x1a2a1eb,0x1a2dbab,rbx},{0x1a2d4a4,0x1a30e64,r14},{0x1a2d4c6,0x1a30e86,r14},
    {0x1a2f4f9,0x1a32eb9,rbx},{0x1a2fd63,0x1a33723,rbx},{0x1a4105d,0x1a44a1d,rbx},{0x1a44dd8,0x1a48798,rsi},
    {0x1a466e9,0x1a4a0a9,rbx},{0x1a47890,0x1a4b250,rbp},{0x1a49194,0x1a4cb54,r14},{0x1a4a930,0x1a4e2f0,rbx},
    {0x1a5b23c,0x1a5ebfc,rdi},{0x1a5c4c5,0x1a5fe85,rbx},{0x1a5d87f,0x1a6123f,rbx},{0x1a5f4a9,0x1a62e69,rbx},
    {0x1a60fd2,0x1a64992,rbx},{0x1a613b9,0x1a64d79,r13},{0x1a61b2b,0x1a654eb,rdi},{0x1a61be3,0x1a655a3,rbx},
    {0x1a61fda,0x1a6599a,rdi},{0x1a626c2,0x1a66082,r14},{0x1a64cbf,0x1a6867f,rbx},{0x1a65f92,0x1a69952,rbx},
    {0x1a68b31,0x1a6c4f1,r14},{0x1a6ab44,0x1a6e504,r14},{0x1a6adb7,0x1a6e777,r14},{0x1a6b455,0x1a6ee15,rbx},
    {0x1a6b912,0x1a6f2d2,rbx},{0x1a6c2e1,0x1a6fca1,rbx},{0x1a6d247,0x1a70c07,rbx},{0x1a6e966,0x1a72326,rbx},
    {0x1b96c59,0x1b9a619,rdi},{0x1b9e5a3,0x1ba1f63,rbx},{0x1baa8d5,0x1bae295,rbp},{0x6dae7cc,0xf769fcc,rbx,true},
    {0x6db0280,0xf76ac30,rbx,true},{0x6db1917,0xf76d697,rsi,true},{0x6ea0040,0xf7cde90,rbx,true},{0x6fafa3d,0xf88ad0d,rbx,true},
    {0x6fb23ae,0xf88d74e,rdi,true},{0x6fb76d2,0xf897732,rdi,true},
};
static_assert([]{
    for (size_t i=1;i<std::size(pairs);++i)
        if (pairs[i-1].u>=pairs[i].u || pairs[i-1].s>=pairs[i].s) return false;
    return true;
}());
}
