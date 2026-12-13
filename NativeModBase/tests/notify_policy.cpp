#include "../notify_hooks.h"
#include "../notify_api.h"
#include <cstdio>

namespace { unsigned checks = 0, failures = 0; }
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; std::printf("FAIL line %u: %s\n", __LINE__, #x); } } while (false)
#include <limits>

int main() {
    using namespace nmb::notify_detail;
    const JumpTarget old{0x123456789ULL, {10.f,20.f,30.f},180023};
    const JumpTarget moved{old.object,{11.f,20.f,30.f},old.session};
    CHECK(CanNormalize(500694,old.object,old,moved));
    CHECK(CanNormalize(501653,old.object,old,moved));
    CHECK(!CanNormalize(42,old.object,old,moved));
    CHECK(!CanNormalize(500694,0,old,moved));
    CHECK(!CanNormalize(500694,old.object+1,old,moved));
    auto different=moved;different.object++;
    CHECK(!CanNormalize(500694,old.object,old,different));
    different=moved;different.session++;
    CHECK(!CanNormalize(500694,old.object,old,different));
    CHECK(!CanNormalize(500694,old.object,old,old));
    different=moved;different.position[0]=std::numeric_limits<float>::quiet_NaN();
    CHECK(!CanNormalize(500694,old.object,old,different));
    different=moved;different.position[2]=std::numeric_limits<float>::infinity();
    CHECK(!CanNormalize(500694,old.object,old,different));
    std::array<unsigned char,JumpTargetSize> raw;
    raw.fill(0xa5); // Nonzero padding/string/flags must remain byte-identical.
    std::memcpy(raw.data()+0x0c,&moved.object,sizeof moved.object);
    std::memcpy(raw.data()+0x14,moved.position.data(),sizeof(float)*3);
    std::memcpy(raw.data()+0x40,&moved.session,sizeof moved.session);
    const auto original=raw;
    const auto copy=PositionView(raw.data(),old);
    CHECK(raw==original);
    for(size_t i=0;i<raw.size();++i) if(i<0x14||i>=0x20) CHECK(copy[i]==raw[i]);
    const auto view=ReadTarget(copy.data());
    CHECK(view.object==moved.object && view.session==moved.session && view.position==old.position);
    std::printf("Notify policy/layout checks: %u passed, %u failed\n", checks-failures, failures);
    return failures ? 1 : 0;
}
