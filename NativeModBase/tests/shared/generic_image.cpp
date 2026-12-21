#include <cstdint>
#include <utility>
#define IMAGE_FN extern "C" __declspec(dllexport) __declspec(noinline)

// Expose counts to the harness only. A real volatile load at each entry also
// keeps the short leaf functions large enough for an in-place MinHook detour.
extern "C" {
__declspec(dllexport) volatile uint32_t hits[64]{};
__declspec(dllexport) int32_t recorded{};
__declspec(dllexport) int pointerTarget{};
}
static __forceinline void hit(unsigned i) { hits[i]=hits[i]+1; }

IMAGE_FN double Mixed(int32_t x,float y,double z,void* p,uint64_t t,double u,float v) {
    hit(0);
    if(p!=&pointerTarget || t!=0xfedcba9876543210ULL) return -999;
    return x+2.0*y+4.0*z+8.0*u+16.0*v;
}
IMAGE_FN uint64_t Zero() { hit(1); return 0xfedcba9876543210ULL; }
IMAGE_FN bool Flag(bool a) { hit(2); return !a; }
IMAGE_FN void Record(int32_t a) { hit(3); recorded=a; }
IMAGE_FN void* Passthrough(void* p) { hit(4); return p; }
IMAGE_FN int8_t Narrow(int8_t a,int16_t b,uint8_t c,uint16_t d) {
    hit(5);
    return b==-30000 && c==250 && d==62000 ? static_cast<int8_t>(a-2) : 0;
}
IMAGE_FN int64_t Wide(int64_t a,uint32_t b) {
    hit(6);
    return b==0xfedcba98u ? a-1 : 0;
}
IMAGE_FN float Single(float a,double b,float c) { hit(7); return a+static_cast<float>(b)-c; }

using Fn=int32_t(*)(int32_t);
template<size_t I> __declspec(noinline) int32_t spare(int32_t x) {
    hit(8+I);
    return x+int32_t(I);
}
template<size_t... I> static Fn selectSlot(std::index_sequence<I...>,size_t index) {
    static constexpr Fn table[]={spare<I>...};
    return index<sizeof...(I) ? table[index] : nullptr;
}
IMAGE_FN Fn GetSpare(size_t index) { return selectSlot(std::make_index_sequence<40>{},index); }
