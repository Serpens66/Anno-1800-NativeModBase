// Runs only the audited read-only native jump-target comparer, without game
// startup, PEB changes, import initialization or loading any mod DLL.
#include "../notify_hooks.h"
#include "../profiles.h"
#include "offline_image.h"
#include <Windows.h>
#include <cstdio>
#include <cstring>

namespace {
unsigned checks=0, failures=0;
#define CHECK(x) do { ++checks; if(!(x)) { ++failures; std::printf("FAIL line %u: %s\n",__LINE__,#x); } } while(false)
using Compare=bool(*)(const void*,const void*);
bool Guard(Compare fn,const void* a,const void* b,bool* result) {
    __try { *result=fn(a,b); return true; }
    __except(EXCEPTION_EXECUTE_HANDLER) { return false; }
}
using Target=std::array<unsigned char,nmb::notify_detail::JumpTargetSize>;
Target TargetAt(float x) {
    Target t{};
    const uint64_t oid=0x123456789ULL;
    const uint32_t session=180023;
    const size_t capacity=15; // Native MSVC inline empty narrow string.
    const float xyz[3]{x,2.f,3.f};
    std::memcpy(t.data()+0x0c,&oid,sizeof oid);
    std::memcpy(t.data()+0x14,xyz,sizeof xyz);
    std::memcpy(t.data()+0x38,&capacity,sizeof capacity);
    std::memcpy(t.data()+0x40,&session,sizeof session);
    return t;
}
void CheckNative(Compare fn,const Target& a,const Target& b,bool expected) {
    bool result=false;
    CHECK(Guard(fn,a.data(),b.data(),&result));
    CHECK(result==expected);
}
}
int wmain(int argc,wchar_t**argv) {
    if(argc!=3) { std::puts("Usage: notify_native.exe <audited Anno1800.exe> <ubisoft|steam>");return 2; }
    const bool steam=std::wcscmp(argv[2],L"steam")==0;
    if(!steam && std::wcscmp(argv[2],L"ubisoft")) return 2;
    nmb_test::OfflineImage image;
    if(!image.Load(argv[1],nmb::Profiles[steam?1:0].hash)) { std::puts("Could not map source image");return 2; }
    const size_t rva=steam?0xf516540:0x6a53370;
    const unsigned char expected[]{0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x80,0x79,0x44,0x00};
    if(std::memcmp(image.base+rva,expected,sizeof expected)) { std::puts("Native entry mismatch");return 2; }
    const auto fn=reinterpret_cast<Compare>(image.base+rva);
    const auto a=TargetAt(1.f), b=TargetAt(2.f);
    const auto originalA=a,originalB=b;
    CheckNative(fn,a,a,true);
    CheckNative(fn,a,b,false); // Same object/session: position alone breaks identity.
    const auto snapshot=nmb::notify_detail::ReadTarget(a.data());
    auto relaxed=nmb::notify_detail::PositionView(b.data(),snapshot);
    CheckNative(fn,a,relaxed,true);
    CHECK(a==originalA && b==originalB);
    auto changed=relaxed;changed[0x0c]^=1;CheckNative(fn,a,changed,false);
    changed=relaxed;changed[0x40]^=1;CheckNative(fn,a,changed,false);
    changed=relaxed;changed[8]^=1;CheckNative(fn,a,changed,false);
    changed=relaxed;changed[0x45]^=1;CheckNative(fn,a,changed,false);
    changed=relaxed;changed[0x20]='x';const size_t one=1;
    std::memcpy(changed.data()+0x30,&one,sizeof one);CheckNative(fn,a,changed,false);
    auto bypass=a;changed=b;bypass[0x44]=changed[0x44]=1;
    CheckNative(fn,bypass,changed,true); // Native explicit bypass survives unchanged.
    std::printf("Native notify comparison (%s): %u passed, %u failed\n",steam?"steam":"ubisoft",checks-failures,failures);
    return failures?1:0;
}
