#pragma once
#include "hook_diagnostics.h"
#include <bcrypt.h>

namespace nmb::item_allocation {
struct HookCheck {
    using Byte=unsigned char;
    enum class Entry { Five,Six,Seven,Eight,Nine,Ten,Eleven,Visitor,Upgrade,Producer,RewardExpand,SessionGroup,ProductRegion,TransferRoute,Newspaper,HarborLists,HarborLimit,PopupLong,PopupShort,RelativeJump,FestivalStart,
                       ParticipantHostile,ParticipantRelation,ParticipantRecord,ParticipantCache,ParticipantRefresh,ParticipantOwner,
                       ReversePeer,ReverseOwner,ValueSource,ValueTarget,NegotiationKey,ProgressKey };
    static bool read(const void* p,void* out,size_t size) noexcept {
        SIZE_T n{};
        return p && ReadProcessMemory(GetCurrentProcess(),p,out,size,&n) && n==size;
    }
    static bool jump(const Byte* from,const void* to) noexcept {
        Byte bytes[14];
        return read(from,bytes,sizeof bytes) && !memcmp(bytes,"\xff\x25\0\0\0\0",6) &&
               !memcmp(bytes+6,&to,sizeof to);
    }
    static bool verifyEntry(const HookSpec& spec,Byte* code,bool enabled,Entry entry) noexcept {
        HookPatch patch{spec};
        if (!NmbMinHookGetPatch(spec.target,&patch.address,patch.expected.data(),patch.expected.size(),&patch.size))
            return false;
        return verifyPatch(patch,code,enabled,entry);
    }
    // Startup edits already hold MinHook's lock. Use metadata captured
    // before entering the backend and re-read the live control flow.
    static bool verifyPatch(const HookPatch& patch,Byte* code,bool enabled,Entry entry) noexcept {
        const auto& spec=patch.spec;
        auto target=static_cast<Byte*>(spec.target);
        if (patch.address!=target || patch.size!=5 || patch.expected[0]!=0xe9 ||
            (enabled && memcmp(code,patch.expected.data(),5))) return false;
        int32_t displacement{};
        memcpy(&displacement,patch.expected.data()+1,4);
        auto relay=reinterpret_cast<intptr_t>(target)+5+displacement;
        if (!jump(reinterpret_cast<const Byte*>(relay),spec.detour)) return false;
        auto trampoline=static_cast<const Byte*>(*spec.original);
        Byte saved[11];
        if (entry==Entry::RelativeJump) {
            // Recover the original E9 from MinHook's absolute jump.
            // The caller compares the reconstructed bytes with its pinned entry.
            const Byte* destination{};
            if (!read(trampoline+6,&destination,sizeof destination) || !jump(trampoline,destination)) return false;
            auto delta=reinterpret_cast<uintptr_t>(destination)-(reinterpret_cast<uintptr_t>(target)+5);
            auto offset=static_cast<int32_t>(delta);
            if (static_cast<uintptr_t>(offset)!=delta) return false;
            saved[0]=0xe9;
            memcpy(saved+1,&offset,4);
        } else if (entry==Entry::PopupLong || entry==Entry::PopupShort) {
            // TEST RAX,RAX / JE over the indexed filter load.
            const Byte prefix[]{0x48,0x85,0xc0,0x75,0x0e};
            Byte distance=entry==Entry::PopupLong?10:6;
            if (!matches_bytes(trampoline,prefix) || !jump(trampoline+5,target+5+distance) ||
                !jump(trampoline+19,target+5)) return false;
            memcpy(saved,prefix,3);
            saved[3]=0x74;
            saved[4]=distance;
        } else if (entry==Entry::ParticipantCache) {
            // MinHook relocates the RIP-relative MOV. Recover its original
            // displacement so the pinned body hash checks the exact cache slot.
            if (!read(trampoline,saved,7) || !jump(trampoline+7,target+7) ||
                saved[0]!=0x48 || saved[1]!=0x8b || (saved[2]!=0x0d && saved[2]!=0x15)) return false;
            int32_t relocated{};
            memcpy(&relocated,saved+3,4);
            auto delta=reinterpret_cast<uintptr_t>(trampoline)+relocated-reinterpret_cast<uintptr_t>(target);
            auto offset=static_cast<int32_t>(delta);
            if (static_cast<uintptr_t>(offset)!=delta) return false;
            memcpy(saved+3,&offset,4);
            if (memcmp(saved+5,code+5,2)) return false;
        } else if (entry==Entry::ParticipantHostile) {
            // TEST R14B,R14B / JE to the diplomacy predicate.
            const Byte prefix[]{0x45,0x84,0xf6,0x75,0x0e};
            if (!matches_bytes(trampoline,prefix) || !jump(trampoline+5,target+0x29) ||
                !jump(trampoline+19,target+5)) return false;
            memcpy(saved,prefix,3);
            saved[3]=0x74;
            saved[4]=0x24;
        } else if (entry==Entry::NegotiationKey || entry==Entry::ProgressKey) {
            // CMP AX,DX or CMP CX,AX followed by near JA, without REX.
            const bool progress=entry==Entry::ProgressKey;
            const Byte prefix[]{0x66,0x3b,Byte(progress?0xc8:0xc2),0x76,0x0e};
            if (!matches_bytes(trampoline,prefix) || !jump(trampoline+5,target+(progress?0x8f:0x199)) ||
                !jump(trampoline+19,target+9)) return false;
            memcpy(saved,prefix,3);
            saved[3]=0x0f;
            saved[4]=0x87;
        } else if (entry==Entry::ParticipantRelation || entry==Entry::ParticipantRecord ||
                   entry==Entry::ParticipantRefresh || entry==Entry::ParticipantOwner ||
                   entry==Entry::ReversePeer || entry==Entry::ReverseOwner ||
                   entry==Entry::ValueSource || entry==Entry::ValueTarget) {
            // Four-byte WORD comparison and near JA. MinHook inverts the
            // branch around an absolute jump. Pin registers and both exits.
            struct Compare { Byte rex,operand; unsigned distance; } cmp;
            switch(entry){
                case Entry::ParticipantRelation: cmp={0x41,0xfd,0x168};break;
                case Entry::ParticipantRecord:   cmp={0x44,0xd0,0x09b};break;
                case Entry::ParticipantRefresh:  cmp={0x41,0xce,0x0a7};break;
                case Entry::ParticipantOwner:    cmp={0x41,0xea,0x0af};break;
                case Entry::ReversePeer:         cmp={0x45,0xcc,0x10b};break;
                case Entry::ReverseOwner:        cmp={0x41,0xd4,0x208};break;
                case Entry::ValueSource:         cmp={0x41,0xd2,0x276};break;
                case Entry::ValueTarget:         cmp={0x45,0xc2,0x0b8};break;
                default:return false;
            }
            const Byte prefix[]{0x66,cmp.rex,0x3b,cmp.operand,0x76,0x0e};
            if (!matches_bytes(trampoline,prefix) || !jump(trampoline+6,target+cmp.distance) ||
                !jump(trampoline+20,target+10)) return false;
            memcpy(saved,prefix,4);
            saved[4]=0x0f;
        } else if (entry==Entry::FestivalStart) {
            // CMP DX,24 / JA to the final RET. MinHook keeps byte 5 in place.
            const Byte prefix[]{0x66,0x83,0xfa,0x18,0x76,0x0e};
            if (!matches_bytes(trampoline,prefix) || !jump(trampoline+6,target+0x59) ||
                !jump(trampoline+20,target+6)) return false;
            memcpy(saved,prefix,4);
            saved[4]=0x77;
        } else if (entry==Entry::Newspaper) {
            // Short JA after CMP AX,7. Its displacement remains at target+5.
            const Byte prefix[]{0x66,0x83,0xf8,0x07,0x76,0x0e};
            if (!matches_bytes(trampoline,prefix) || !jump(trampoline+6,target+0x1b) ||
                !jump(trampoline+20,target+6)) return false;
            memcpy(saved,prefix,4);
            saved[4]=0x77;
        } else if (entry==Entry::ProductRegion || entry==Entry::TransferRoute ||
                   entry==Entry::HarborLists || entry==Entry::HarborLimit) {
            // CMP DI/AX,7 followed by JA becomes JBE over an absolute jump.
            const auto distance=entry==Entry::ProductRegion?0x88:entry==Entry::TransferRoute?0x821:
                                entry==Entry::HarborLists?0x482:0x4d2;
            const Byte prefix[]{0x66,0x83,Byte(entry==Entry::ProductRegion?0xff:0xf8),0x07,0x76,0x0e};
            if (!matches_bytes(trampoline,prefix) || !jump(trampoline+6,target+distance) ||
                !jump(trampoline+20,target+10)) return false;
            memcpy(saved,prefix,4);
            saved[4]=0x0f;
        } else if (entry==Entry::RewardExpand) {
            // TEST ECX,ECX / JE +69h / MOV [RSP+20h],R9D.
            // MinHook inverts the short branch around its absolute jump.
            const Byte prefix[]{0x85,0xc9,0x75,0x0e};
            if (!matches_bytes(trampoline,prefix) || !jump(trampoline+4,target+0x6d) ||
                !read(trampoline+18,saved+4,5) || memcmp(saved+5,code+5,4) ||
                !jump(trampoline+23,target+9)) return false;
            memcpy(saved,"\x85\xc9\x74\x69",4);
        } else if (entry==Entry::Visitor || entry==Entry::Upgrade || entry==Entry::Producer || entry==Entry::SessionGroup) {
            auto end=entry==Entry::Visitor?0x378:entry==Entry::Upgrade?0xe0a:
                         entry==Entry::SessionGroup?0x9b:0x681;
            // Both visitors test RDX. The producer and session group test R8.
            Byte test[]{0x48,0x85,0xd2,0x75,0x0e};
            if (entry==Entry::Producer || entry==Entry::SessionGroup) {test[0]=0x4d;test[2]=0xc0;}
            // MinHook turns TEST / JE into TEST / JNE +14 / JMP ABS.
            if (!matches_bytes(trampoline,test) ||
                !jump(trampoline+5,target+end) || !jump(trampoline+19,target+9)) return false;
            memcpy(saved,test,3);
            saved[3]=0x0f;
            saved[4]=0x84;
        } else {
            auto n=entry==Entry::Five?5u:entry==Entry::Six?6u:entry==Entry::Eight?8u:entry==Entry::Nine?9u:entry==Entry::Ten?10u:entry==Entry::Eleven?11u:7u;
            if (!read(trampoline,saved,n) || !jump(trampoline+n,target+n) ||
                memcmp(saved+5,code+5,n-5)) return false;
        }
        if (!enabled) return !memcmp(saved,code,5);
        memcpy(code,saved,5);
        return true;
    }
    enum class Phase { Original,Created,Enabled };
    // HookRegistry resolves competing hooks. Also reject an independently
    // reserved operand overlapping a body or its five-byte entry jump.
    template<size_t N>
    static bool available(const HookRegistry& registry,const std::array<HookSpec,N>& specs,
                          const Byte* stub,bool reserved) noexcept {
        if (registry.rejection()) return false;
        auto entry=reinterpret_cast<uintptr_t>(stub);
        auto overlaps=[&](HookRange r){return stub && r.begin<entry+5 && entry<r.end;};
        for (auto& hook:registry.hooks()) if (overlaps(*guarded_range(hook))) return false;
        bool claimed=false;
        for (auto range:registry.reservations()) {
            if (overlaps(range)) {
                if (!reserved || claimed || range.begin!=entry || range.end!=entry+5) return false;
                claimed=true;
            }
            for (auto& spec:specs) {
                auto guard=guarded_range(spec);
                if (!guard || (range.begin<guard->end && guard->begin<range.end)) return false;
            }
        }
        return claimed==(stub && reserved);
    }
    template<size_t N>
    static bool verify(const HookSpec& spec,Byte (&code)[N],size_t length,const char* hash,
                       Phase phase,Entry entry=Entry::Five) noexcept {
        if (length>N || length<(entry==Entry::Ten?10u:entry==Entry::Eleven?11u:9u) || !read(spec.target,code,length)) return false;
        if (phase!=Phase::Original && !verifyEntry(spec,code,phase==Phase::Enabled,entry)) return false;
        Byte digest[32];
        if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,code,static_cast<ULONG>(length),digest,sizeof digest)<0)
            return false;
        constexpr char hex[]="0123456789abcdef";
        for (size_t j=0;j<sizeof digest;++j)
            if (hash[2*j]!=hex[digest[j]>>4] || hash[2*j+1]!=hex[digest[j]&15]) return false;
        return true;
    }
};
}
