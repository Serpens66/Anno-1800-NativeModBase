#pragma once
#include "participant_profile_build.h"
#include "item_allocation_hook_check.h"

namespace nmb::participant {
// Offline staging only. Both selectors require the extended profile cache
// and all downstream readers before they may run in a game.
extern "C" {
    void CandidateNext();
    void SessionCandidateNext();
    inline void *CandidateLoop{},*CandidateDone{},*SessionCandidateLoop{},*SessionCandidateDone{};
}
class CandidateHooks {
    using Guard=item_allocation::HookCheck;
    using Byte=unsigned char;
    static_assert(candidates.firstOrdinal==170 && candidates.count==22);
    std::array<HookSpec,4> sites_{};
    inline static void *metaOriginal_{},*sessionOriginal_{};
    bool steam_{};
public:
    bool owns(const void* p) const noexcept {
        for(auto& site:sites_)if(p && site.target==p)return true;
        return false;
    }
    bool verify(const HookRegistry& registry,Guard::Phase phase) const noexcept {
        if(!sites_[0].target || !Guard::available(registry,sites_,nullptr,false))return false;
        Byte code[0x295]{};
        for(auto& site:sites_){
            if(phase!=Guard::Phase::Original){
                bool found=false;
                for(auto& h:registry.hooks())
                    if(h.target==site.target && h.detour==site.detour && h.original==site.original &&
                       h.guarded_before==site.guarded_before && h.guarded_after==site.guarded_after)found=true;
                if(!found || !*site.original)return false;
            }
            if(&site==&sites_[3]){
                if(!Guard::verify(site,code,site.guarded_after,
                   "1095380265049dad493055bcf864664271ae1f604964c36b643b43767dfc5e48",
                   phase,Guard::Entry::Six))return false;
                continue;
            }
            const bool meta=&site==&sites_[0];
            auto prefix=site;
            prefix.target=static_cast<Byte*>(site.target)-site.guarded_before;
            if(&site==&sites_[2]){
                // Admit and flag split the same builder into adjacent ranges.
                if(!Guard::verify(prefix,code,site.guarded_before,steam_?
                    "21087cc746623294cf92ad2ec1bdf63ca98e620fbcc68223863d1fa66c81bd9b":
                    "091c471b6db62e8647f0f22787dcc8d94630caa0515eb40eec619107e09d1216",Guard::Phase::Original) ||
                   !Guard::verify(site,code,site.guarded_after,steam_?
                    "2f8d676f82d98a409076d89d2117f2d3e297f6fdbc50bb995a8d6040ba56b183":
                    "b42abcb8b2c88f42eea5d7f4e059f7d006f3c0158cee4582ce3ea324ed7d62b3",phase))return false;
                continue;
            }
            const auto body=meta?
                (steam_?"48e4cf0a1acbb00aee4333e4bb2f52674e754717eea6f014d67880507134ae38":
                        "21b80a9f7cd1159d510374e12962b875d1fc75cbeb738eb3c539f3b1dad38c04"):
                (steam_?"0f72698f41f915d3236c243bfd40ff1b51dadbc2db650d7d799f130873d4c480":
                        "a50328fb6afadc9af400edcc902130b73b9558e00ab55e8dcb80aaeaabd510aa");
            if(!Guard::verify(prefix,code,site.guarded_before,body,Guard::Phase::Original) ||
               !Guard::verify(site,code,site.guarded_after,meta?
                   "5c9f1e3450ecf4fecda04583be5d5e724e49b2c14df1caf07527f609cd2dde43":
                   "56f45d6b9925f80757dd5a0fc633b4f86acb254a62088ee3d90ba3a6a0692c73",
                   phase,meta?Guard::Entry::Six:Guard::Entry::Seven))return false;
        }
        return true;
    }
    bool stage(HookRegistry& pending,HookRegistry& claims,Byte* image,bool steam) {
        if(!image || &pending==&claims || sites_[0].target)return false;
        CandidateHooks next;
        next.steam_=steam;
        auto meta=image+(steam?0x9b6380:0x9b2a30);
        auto session=image+(steam?0x2637a0:0x2604b0);
        auto build=image+(steam?0x2042440:0x203ea90);
        next.sites_={{
            {"Participant.MetaCandidates",meta+0x26d,reinterpret_cast<void*>(CandidateNext),&metaOriginal_,0x26d,0x2e},
            {"Participant.SessionCandidates",session+0x295,reinterpret_cast<void*>(SessionCandidateNext),&sessionOriginal_,0x295,0x29},
            {"Participant.ProfileAdmit",build+0x101,reinterpret_cast<void*>(ProfileAdmit),&ProfileAdmitOriginal,0x101,0x223},
            {"Participant.ProfileFlag",build+0x324,reinterpret_cast<void*>(ProfileFlag),&ProfileFlagOriginal,0,0x71}
        }};
        if(!next.verify(pending,Guard::Phase::Original) || !Guard::available(claims,next.sites_,nullptr,false))return false;
        // A conflict at the second selector must not claim the first one.
        auto staged=pending,reserved=claims;
        for(auto& site:next.sites_)if(!staged.require(site) || !reserved.require(site))return false;
        pending=std::move(staged);
        claims=std::move(reserved);
        *this=next;
        ProfileAdvance=build+0x36e;
        CandidateLoop=meta+0x90;CandidateDone=meta+0x279;
        SessionCandidateLoop=session+0x90;SessionCandidateDone=session+0x2a2;
        return true;
    }
};
}
