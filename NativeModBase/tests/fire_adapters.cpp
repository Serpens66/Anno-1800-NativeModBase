// Exercise the real decision path with synthetic native services and independent
// fixture offsets. No game code, live hooks or consumer headers are required.
#include "../combat_hooks.cpp"
#include <cstdio>

namespace {
int failures{}, calls{}, votes{}, queries{};
#define CHECK(x) do { if (!(x)) { ++failures; std::printf("FAIL %d: %s\n",__LINE__,#x); } } while(false)
using namespace nmb;
bool allowed = true;
uint32_t vote = NMB_VOTE_DENY;
int16_t kind = 4, targetKind = 0;
bool valid = true;
alignas(8) unsigned char balance[0x58]{}, list[0x20]{}, first[0x28]{}, second[0x28]{};
void* entries[]{first,second};
void* table[4]{};
void** source = table;
void** target = table;
NmbAreaOnlyFire seen{};
template<class T> void Put(unsigned char* ptr, size_t offset, T value) {
    std::memcpy(ptr+offset,&value,sizeof value);
}
void* FixtureProperty(void* object, uint16_t id, bool required) {
    CHECK(required);
    if (id==0x13b && object==&target) return object;
    CHECK(id==0x34e && object==&source);
    return list;
}
bool Original(void* self, void* victim, int) {
    ++calls;
    CHECK(self==&source && victim==&target);
    SetLastError(472);
    return allowed;
}
AttackType* Type(AttackType* out,void* self,int mode) {
    ++queries;
    CHECK(self==&source && mode==5);
    *out={kind,static_cast<uint8_t>(valid),0};
    SetLastError(11);
    return out;
}
uint32_t Dispatch(const char* id,const void* ptr,uint32_t size) noexcept {
    CHECK(!std::strcmp(id,NMB_CAP_AREA_ONLY_FIRE) && size==sizeof seen);
    ++votes;
    std::memcpy(&seen,ptr,sizeof seen);
    return vote;
}
bool Run(uintptr_t caller=1, int mode=5) {
    const auto before=calls;
    const bool result=fire::Invoke(caller,&source,&target,mode);
    CHECK(calls==before+1 && GetLastError()==472);
    return result;
}
}

int main() {
    table[3]=reinterpret_cast<void*>(&FixtureProperty);
    fire::original=Original;
    fire::returns={1,2};
    fire::api={Type, +[](void*){return targetKind;}, +[]()->const void*{return balance;},
        +[](const void* asset){return asset;},
        +[](const void* asset)->const void*{return asset==first ? asset : nullptr;},
        +[](const void* asset)->const void*{return asset==second ? asset : nullptr;}};
    SetCombatDispatch(Dispatch);
    // Flak row 4, Ship only in Untargeted. A failed original is final.
    Put(balance,0x40,2u); Put(balance,0x44,2u); Put(balance,0x48,0x15u);
    CHECK(fire::Hook(&source,&target,5) && calls==1 && !queries);
    CHECK(Run(3) && Run(1,2) && Run(2,0) && !queries && !votes);
    allowed=false;
    CHECK(!Run() && !queries && !votes);
    allowed=true;
    CHECK(!Run(1) && !Run(2) && votes==2 && !seen.projectile_override);
    CHECK(seen.attack_type==4 && seen.target_type==0 && seen.size==sizeof seen);
    vote=NMB_VOTE_NONE;
    CHECK(Run() && votes==3);
    vote=NMB_VOTE_DENY;
    targetKind=1;
    CHECK(Run() && votes==3);
    targetKind=0;
    Put(balance,0x44,3u); CHECK(Run() && votes==3);
    Put(balance,0x44,2u); Put(balance,0x40,3u); CHECK(Run() && votes==3);
    Put(balance,0x40,2u);
    valid=false; CHECK(Run() && votes==3);
    valid=true; kind=6; CHECK(Run() && votes==3);
    kind=4; targetKind=-1; CHECK(Run() && votes==3);
    targetKind=0;
    Put(list,0x10,entries); Put(list,0x18,entries+2);
    Put(second,0x20,111134u);
    CHECK(!Run() && votes==4 && seen.projectile_override==111134 && seen.override_is_buff && !seen.override_is_item);
    // Same projectile, different source. First nonzero wins, then expires.
    Put(first,0x20,111134u);
    CHECK(!Run() && votes==5 && seen.override_is_item && !seen.override_is_buff);
    Put(list,0x18,entries);
    CHECK(!Run() && votes==6 && !seen.projectile_override && !seen.override_is_item && !seen.override_is_buff);
    Put(list,0x18,reinterpret_cast<uintptr_t>(entries)+1);
    CHECK(Run() && votes==6);
    std::printf("fire adapter: %d originals, %d snapshots, %d failures\n",calls,votes,failures);
    return failures ? 1 : 0;
}
