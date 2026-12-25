/* Runs the original manager update of both executables on a synthetic manager.
   Its calls go to counters, the queue call goes to the hook under test. No game
   startup, no mod.io and no loader code runs. */
#include "offline_image.h"
#include "../profiles.h"
#include "../mod_pass.h"
#include <cstdio>
#include <functional>

namespace mp=nmb::mod_pass;
namespace {
unsigned checks=0, failures=0;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; std::printf("FAIL line %d: %s\n",__LINE__,#x); } } while(false)
alignas(16) unsigned char manager[0x400], job[0x268], memory[0x1000];
unsigned setups, lists, inits, queueRuns, votes, logs;
uint32_t vote;
NmbFirstModPass seen;
std::function<void()> answer;  // what the queue does in one update
uint32_t& state() { return *reinterpret_cast<uint32_t*>(manager+0x30); }
uint32_t& previous() { return *reinterpret_cast<uint32_t*>(manager+0x34); }

void setup(unsigned char* m) { ++setups; m[0x62]=1; }
void init(unsigned char*) { ++inits; }
void enqueue(unsigned char*,void*) { ++lists; }
void* allocate(size_t) { return memory; }
void* same(void* p) { return p; }
void queue(unsigned char*) { ++queueRuns; if (answer) std::exchange(answer,{})(); }
uint32_t decide(const char* id,const void* data,uint32_t size) noexcept {
    ++votes;
    CHECK(!std::strcmp(id,NMB_CAP_FIRST_MOD_PASS) && size==sizeof seen);
    std::memcpy(&seen,data,sizeof seen);
    return vote;
}
void redirect(unsigned char* target,void* to) {
    DWORD old=0;
    VirtualProtect(target,12,PAGE_EXECUTE_READWRITE,&old);
    target[0]=0x48; target[1]=0xb8;               // mov rax, to
    std::memcpy(target+2,&to,8);
    target[10]=0xff; target[11]=0xe0;             // jmp rax
    VirtualProtect(target,12,old,&old);
    FlushInstructionCache(GetCurrentProcess(),target,12);
}
unsigned char* callee(unsigned char* call) {
    int32_t distance=0;
    std::memcpy(&distance,call+1,4);
    return *call==0xe8 ? call+5+distance : nullptr;
}
void* blocks[8]; void* block[2];
void reset(uint32_t before,uint32_t now) {
    std::memset(manager,0,sizeof manager);
    std::memset(job,0,sizeof job);
    state()=now; previous()=before;
    manager[0x69]=1;
    *reinterpret_cast<uint32_t*>(manager+0x38)=*reinterpret_cast<uint32_t*>(manager+0x3c)=1;
    // Third entry of the deque: second block, first slot.
    block[0]=job; blocks[1]=block;
    *reinterpret_cast<void***>(manager+0x188)=blocks;
    *reinterpret_cast<uint64_t*>(manager+0x190)=8;
    *reinterpret_cast<uint64_t*>(manager+0x198)=2;
    *reinterpret_cast<uint64_t*>(manager+0x1a0)=3;
    setups=lists=inits=queueRuns=votes=logs=0;
    mp::lastState=before;
    answer={};
}
}
int wmain(int argc,wchar_t** argv) {
    if (argc!=3) return 2;
    const bool steam=!std::wcscmp(argv[2],L"steam");
    nmb_test::OfflineImage image;
    if (!image.Load(argv[1],nmb::Profiles[steam].hash)) return 2;
    CHECK(mp::hooks(nullptr).empty() && !mp::prepare(nullptr,!steam,image.base) && !mp::prepare(nullptr,steam,nullptr));
    CHECK(mp::prepare(nullptr,steam,image.base) && mp::hooks(nullptr).size()==1);
    nmb::HookRegistry reserved;
    mp::reserve(reserved,image.base,steam);
    CHECK(reserved.reservations().size()==1);

    auto* const update=image.base+mp::addresses(steam).update;
    const std::pair<unsigned,void*> calls[]{{0x119,reinterpret_cast<void*>(&allocate)},{0x1a4,reinterpret_cast<void*>(&same)},
        {0x1ca,reinterpret_cast<void*>(&same)},{0x1d6,reinterpret_cast<void*>(&enqueue)},{0x1ee,reinterpret_cast<void*>(&same)},
        {0x1f6,reinterpret_cast<void*>(&setup)},{0x21a,reinterpret_cast<void*>(&init)}};
    for (const auto& [offset,to]:calls) {
        auto* target=callee(update+offset);
        if (!target) { std::printf("no call at %x\n",offset); return 1; }
        redirect(target,to);
    }
    redirect(image.base+mp::addresses(steam).queue,reinterpret_cast<void*>(&mp::queueHook));
    mp::queueOriginal=reinterpret_cast<void(*)(mp::Byte*)>(&queue);
    mp::dispatch=decide;
    mp::report=[](std::string_view) { ++logs; };
    nmb::deliveryEnabled=true;
    const auto run=[&] { reinterpret_cast<void(*)(unsigned char*)>(update)(manager); };
    const auto becomes=[](uint32_t next) { return [next] { state()=next; }; };

    // InitModio needs several updates, the account check answers before the next one.
    const auto early=[&] {
        reset(3,3);
        answer=becomes(4); run();
        CHECK(!setups && !votes && queueRuns==1);
        job[0x1f1]=1;
        answer=becomes(8); run();
    };
    vote=NMB_VOTE_NONE;
    early();
    CHECK(state()==8 && !setups && !lists && queueRuns==2);   // Vanilla loses the pass
    CHECK(votes==1 && seen.requests==3 && seen.answered==1 && !logs);
    run(); run();
    CHECK(!setups && votes==1);
    nmb::deliveryEnabled=false;
    early();
    CHECK(!setups && !votes);
    nmb::deliveryEnabled=true;

    vote=NMB_VOTE_DENY;
    early();
    CHECK(state()==4 && setups==1 && lists==1 && queueRuns==1 && logs==1);
    run();
    CHECK(state()==8 && setups==1 && lists==1 && queueRuns==2 && votes==1);  // the answer follows one update later
    run();
    CHECK(setups==1 && queueRuns==3 && votes==1);

    // A late answer: same result as Vanilla, one update of delay.
    reset(3,3);
    answer=becomes(4); run(); run(); run();
    CHECK(setups==1 && lists==1 && votes==1 && !seen.answered && queueRuns==2);

    // InitModio done in its first update: Vanilla starts the pass at once.
    reset(2,3);
    answer=becomes(4); run();
    CHECK(setups==1 && !votes);
    answer=becomes(8); run();
    CHECK(state()==8 && !votes && queueRuns==2);

    // No early answer possible: InitModio failed, mod.io off, loader off, nothing queued, not ready.
    reset(3,3);
    answer=becomes(5); run(); run();
    CHECK(!votes && queueRuns==2);
    reset(2,2);
    *reinterpret_cast<uint32_t*>(manager+0x3c)=0;
    *reinterpret_cast<uint64_t*>(manager+0x1a0)=0;
    run(); run();
    CHECK(state()==4 && setups==1 && !votes && !inits);
    reset(2,2);
    *reinterpret_cast<uint32_t*>(manager+0x38)=0;
    run(); run();
    CHECK(state()==1 && !setups && !votes);
    reset(3,4);
    *reinterpret_cast<uint32_t*>(manager+0x38)=0;
    run();
    CHECK(!votes && queueRuns==1);
    reset(3,4);
    manager[0x69]=0;
    run();
    CHECK(!votes && !queueRuns);
    // Connected again later in the process: the first pass is long done.
    reset(3,4);
    manager[0x62]=1;
    run();
    CHECK(!votes && queueRuns==1);
    reset(2,2);
    run();
    CHECK(inits==1);

    std::printf("First mod pass (%s): %u passed, %u failed\n",steam?"steam":"ubisoft",checks-failures,failures);
    return failures?1:0;
}
