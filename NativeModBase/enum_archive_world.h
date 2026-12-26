#pragma once
#include "enum_archive_type.h"
#include "save_data_writer.h"
#include "slot_ore_mode.h"

namespace nmb::enum_archive {
namespace mode=slot_ore::mode;
using native::read;
using native::Pair;
using native::WorldKey;

// Queue identities are comparison tokens. Never dereference a saved token.
// Only the live arguments of the original callback may supply object data.
struct Node {
    const void *address{}, *descriptor{};
    Pair pair{};
    uint32_t guid{};
    bool operator==(const Node&) const = default;
    explicit operator bool() const {
        return address && descriptor && guid && (pair || (!pair.object && !pair.control));
    }
};
using Job=off::SessionLoadJob;
inline uint64_t remaining(void* job) { return read<uint64_t>(job,Job::count.offset); }
inline Node node(void* job,uint64_t index) {
    auto cap=read<uint64_t>(job,Job::capacity.offset);
    auto slots=read<void**>(job,Job::slots.offset);
    auto head=read<uint64_t>(job,Job::head.offset);
    if (!slots || index>=remaining(job) || remaining(job)>cap || (cap&(cap-1)) || cap>UINTPTR_MAX/8) return {};
    auto entryAddress=slots[(head+index)&(cap-1)];
    if (!entryAddress) return {};
    using Item=off::SessionLoadNode;
    auto desc=read<void*>(entryAddress,Item::descriptor.offset);
    return {entryAddress,desc,{read<void*>(entryAddress,Item::data.offset),read<void*>(entryAddress,Item::control.offset)},
        desc ? read<uint32_t>(desc,off::SessionDescriptor::guid.offset) : 0u};
}
struct World {
    WorldKey key{};
    Lease directory;
    std::shared_ptr<const sd::Snapshot> frozen;
    const void* job{};
    std::vector<Node> queue;
    size_t index{};
    enum class State { Waiting, Reading, Parsed, Starting, Consumed, Notifying, Ready, Failed };
    State state=State::Waiting;
    // Comparison tokens only. Each session supplies its own RegrowManager.
    struct TreeIdentity {
        const void *manager{}, *pages{};
        bool operator==(const TreeIdentity&) const = default;
    };
    std::vector<TreeIdentity> decodedTrees;
    bool reject() { state=State::Failed; return false; }
    bool front(void* live) const {
        return live && job==live && index<queue.size() && remaining(live)==queue.size()-index &&
            node(live,0)==queue[index];
    }
    bool enter(void* live,bool starting) {
        if (state!=(starting ? State::Parsed : State::Waiting) || !front(live) ||
            (starting && read<uint32_t>(live,Job::phase.offset)!=15)) return reject();
        state=starting ? State::Starting : State::Reading;
        return true;
    }
    bool leave(void* live,bool starting) {
        if (!live || job!=live || read<uint8_t>(live,Job::result.offset)!=1) return reject();
        auto phase=read<uint32_t>(live,Job::phase.offset);
        if (!starting) {
            if (state!=State::Reading || !front(live) || phase!=5) return reject();
            state=State::Parsed;
        } else {
            if (state!=State::Starting || index>=queue.size() || remaining(live)!=queue.size()-index-1)
                return reject();
            if (++index==queue.size()) {
                if (phase!=15 || read<uint64_t>(live,Job::head.offset)) return reject();
                state=State::Consumed;
            } else {
                if (phase || !front(live)) return reject();
                state=State::Waiting;
            }
        }
        return true;
    }
    bool settled(WorldKey now) const {
        if ((state!=State::Consumed && state!=State::Notifying) || !now.manager || !now.loader || now!=key ||
            read<uint32_t>(now.loader,off::MetaGameLoader::teardown.offset) ||
            read<uint8_t>(now.loader,off::MetaGameLoader::ready.offset)) return false;
        auto live=read<void*>(now.manager,off::MetaGameManager::sessionJob.offset);
        return live && live==job && !remaining(live) && !read<uint64_t>(live,Job::head.offset) &&
            read<uint32_t>(live,Job::phase.offset)==15 && read<uint8_t>(live,Job::result.offset)==1;
    }
    bool bound(WorldKey now,uint64_t receipt) const {
        return directory && receipt && directory->receipt==receipt && now.generation &&
            directory->generation==now.generation && now.selected && now==key;
    }
    bool beginNotification(WorldKey now,uint64_t receipt) {
        // Only the outer callback owns completion. A nested call must not
        // make this world visible while its caller can still change it.
        if (state==State::Notifying) return false;
        if (state!=State::Consumed || !bound(now,receipt) || !settled(now)) return reject();
        state=State::Notifying;
        return true;
    }
    bool publish(WorldKey now,uint64_t receipt) {
        if (state!=State::Notifying || !bound(now,receipt) || !settled(now)) return reject();
        state=State::Ready;
        return true;
    }
    bool matches(WorldKey now,uint64_t receipt) const {
        return state==State::Ready && key==now && receipt && receipt==directory->receipt;
    }
};
} // namespace nmb::enum_archive
