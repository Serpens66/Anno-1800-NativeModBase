#pragma once
#include "participant_profile_build.h"
#include "blueprint_api.h"
#include "blueprint_hooks.h"
#include "participant_children.h"
#include "participant_scalar_ids.h"
#include "participant_profile_read.h"
#include "participant_listener_sites.h"
#include "participant_buyers.h"
#include "participant_music_hooks.h"
#include <atomic>
#include "participant_xml_routes.h"
#include "item_allocation_hook_check.h"

namespace nmb::participant {
// Offline staging only. Both selectors require the extended profile cache
// and all downstream readers before they may run in a game.
extern "C" {
    void ContextLimit();
    inline void *ContextLimitOriginal{},*ContextStore{};
    void CandidateNext();
    void SessionCandidateNext();
    inline void *CandidateLoop{},*CandidateDone{},*SessionCandidateLoop{},*SessionCandidateDone{};
}
class CandidateHooks {
    using Guard=item_allocation::HookCheck;
    using Byte=unsigned char;
    static_assert(candidates.firstOrdinal==170 && candidates.count==22);
    static constexpr size_t musicStart=11;
    static constexpr size_t listenerStart=musicStart+std::size(MusicPropertyHooks::sites);
    std::array<HookSpec,listenerStart+std::size(listenerSites)> sites_{};
    inline static Byte* musicImage_{};
    inline static bool musicSteam_{};
    inline static void (*musicOriginal_)(Byte*,Byte*,Byte*){};
    __declspec(noinline) static void music(Byte* target,Byte* xml,Byte* source) {
        using Pass=region::RewardPass;
        if(target!=musicImage_+(musicSteam_?0x642bd60:0x6426b30))return musicOriginal_(target,xml,source);
        Pass::NativeError error;
        auto pass=region::property_hooks::current();
        if(!pass)return musicOriginal_(target,xml,source);
        const auto revision=pass->withdrawMusic();
        auto ticket=!source && _ReturnAddress()==MusicDefaultsReturn && Pass::Load::initialRegistry(pass)
                   ?Pass::Dispatch::producer(*pass):Pass::Ticket{};
        SetLastError(error.value);
        musicOriginal_(target,xml,source);
        error.value=GetLastError();
        if(!ticket || pass->capture()!=ticket || !Pass::Load::initialRegistry(pass))return;
        MusicDefaults rows;
        if(rows.capture(musicImage_,musicSteam_,target,xml))
            pass->rememberMusic(ticket,revision,rows);
    }
    inline static void (*sellOriginal_)(Byte*,Byte*){};
    inline static Buyers::Integer integer_{};
    inline static save_data::native::Lookup dictionary_{};
    inline static std::atomic_bool saleFault_{};
    static void sell(Byte* body,Byte* db) {
        sellOriginal_(body,db);
        Buyers::Mask bits{};
        memcpy(&bits,body+0x28,sizeof bits);
        if(Buyers::after(db,integer_,dictionary_,body[0x10]!=0,bits))
            memcpy(body+0x28,&bits,sizeof bits);
        else saleFault_=true; // Sticky diagnostic for the private host, not a save transaction.
    }
    inline static void* scalarOriginal_{};
    inline static const uint16_t* stockIds_{};
    inline static void (*word_)(void*,const char*,uint16_t*,uint16_t){};
    static void scalar(void*,void* archive,uint16_t* value,uint16_t fallback) {
        // The archive mapping is fixed even when no profile is currently loaded.
        ScalarIds ids(std::span<const uint16_t,169>{stockIds_,169});
        ids.transfer(archive,word_,static_cast<Byte*>(archive)[0x40]!=0,*value,fallback);
    }
    inline static void *metaOriginal_{},*sessionOriginal_{};
    bool steam_{};
    Byte* image_{};
    inline static ProfileBuild::Builder buildOriginal_{};
    inline static uint32_t (*defaultOriginal_)(void*,uint16_t){};
    static uint32_t defaultGuid(void* cache,uint16_t id) {
        // A failed rebuild can leave GUIDs in native lists. Use the same
        // missing-profile result for both selectors and other default lookups.
        if(static_cast<unsigned>(id)-candidates.firstOrdinal<candidates.count){
            ProfileFlags flags;
            if(!readers.read(cache,id,flags))return 0;
        }
        return defaultOriginal_(cache,id);
    }
    inline static AutomaticChildren::Clear clearChildren_{};
    inline static void (*linksOriginal_)(Byte*){};
    static void links(Byte* cache) {
        auto error=GetLastError();
        AutomaticChildren::prune(cache,clearChildren_);
        SetLastError(error);
        linksOriginal_(cache);
    }
    static void collect(void* cache) {
        namespace scheduler=enum_sources::scheduler;
        using Pass=region::RewardPass;
        auto error=GetLastError();
        auto active=scheduler::binding.load(std::memory_order_acquire);
        auto ticket=active?active->worker().lookupTicket():Pass::Ticket{};
        auto owner=static_cast<Byte*>(cache);
        auto access=ticket?active->worker().publishedAccess(ticket):Pass::Companion{};
        readers.unbind(cache);
        if(!access || !active->worker().pin(ticket,scheduler::sample(owner))){
            SetLastError(error);
            buildOriginal_(cache);
            return;
        }
        ProfileTable flags;
        SetLastError(error);
        const bool ok=ProfileBuild::run(cache,buildOriginal_,true,true,flags);
        error=GetLastError();
        if(ok && active->worker().pin(ticket,scheduler::sample(owner)))
            readers.bind(cache,flags,access,[](const void* p,const void* current) noexcept {
                auto token=static_cast<const Pass::Access*>(p);
                if(!token->published())return false;
                const auto saved=GetLastError();
                const bool valid=token->matches(scheduler::sample(static_cast<Byte*>(const_cast<void*>(current))));
                SetLastError(saved);
                return valid;
            });
        SetLastError(error);
    }
public:
    static bool saleFault() noexcept {return saleFault_.load();}
    bool owns(const void* p) const noexcept {
        for(auto& site:sites_)if(p && site.target==p)return true;
        return false;
    }
    bool verify(const HookRegistry& registry,Guard::Phase phase) const noexcept {
        if(!sites_[0].target || !Guard::available(registry,sites_,nullptr,false))return false;
        if(!profile_xml::verifyCallers(image_,steam_))return false;
        Byte code[0x14b2]{};
        // The first 16 bytes belong to the built-in danger capability. Accept
        // either its exact registered entry or the untouched prologue.
        auto producer=image_+(steam_?0xcfed70:0xcfb3d0);
        HookSpec entry{"Participant.DangerEntry",producer,nullptr,nullptr,0,16};
        auto entryPhase=Guard::Phase::Original;
        for(auto& hook:registry.hooks()){
            auto range=guarded_range(hook);
            auto start=reinterpret_cast<uintptr_t>(producer);
            if(!range)return false;
            if(range->begin>=start+16 || range->end<=start)continue;
            auto allowed=BlueprintHooks(NMB_CAP_DANGER_ACTIVATION);
            if(allowed.size()!=1 || hook.target!=producer || allowed[0].target!=producer ||
               hook.detour!=allowed[0].detour || hook.original!=allowed[0].original ||
               hook.guarded_before!=allowed[0].guarded_before || hook.guarded_after!=16)return false;
            entry=hook;
            entryPhase=phase;
        }
        if(!Guard::verify(entry,code,16,
            "8a4b2185adc6b965f83791f60b6f3022ff531dbad0cf169dfb8e6b51bfc21768",
            entryPhase,Guard::Entry::Seven))return false;
        // The rejected news path and eight switch table entries lie beyond the region filter.
        HookSpec news{"Participant.NewsExit",image_+(steam_?0xb8cde0:0xb89440)+0x54d,nullptr,nullptr,0,0x2f};
        if(!Guard::verify(news,code,0x2f,steam_?
            "d0cb3f07917dab8c7d7c3ceb10df595c0736ce92cc478fa724f3e14ab8f9462e":
            "4325d9f973540ba0216fab78a32f9eb5f1392cecc59774cbd5acdf3cdffad46c",Guard::Phase::Original))return false;
        // Two additional return addresses admit the value reader only.
        HookSpec value{"Participant.EconomyValue",image_+(steam_?0x99e880:0x99af30),nullptr,nullptr,0,0xa7};
        if(!Guard::verify(value,code,0xa7,
            "54a25e2d91c08b056b0f6f56c08fd12d04d75cb72a4ae0068d2c49b8ce650f93",
            Guard::Phase::Original))return false;
        HookSpec ids{"Participant.StockIds",image_+(steam_?0x506d1b0:0x5069b60),nullptr,nullptr,0,338};
        HookSpec word{"Participant.Word",image_+0x99860,nullptr,nullptr,0,0x9d};
        if(!Guard::verify(ids,code,338,
            "f46e0578d1ae9b1bc4af90cacc80c2b3ad0e7b19e0e6f9bba57425e044989d83",Guard::Phase::Original) ||
           !Guard::verify(word,code,0x9d,
            "eff5e2ffdf0f37dc09af0fde344579bfa672cc170192bdf25cf1503658f1218e",Guard::Phase::Original))return false;
        for(auto& caller:lookupCallers){
            HookSpec spec{"Participant.LookupCaller",image_+caller.entry[steam_],nullptr,nullptr,0,caller.length};
            if(!Guard::verify(spec,code,caller.length,caller.hash[steam_],Guard::Phase::Original))return false;
        }
        HookSpec clear{"Participant.ClearChildren",image_+(steam_?0x20a9360:0x20a59b0),nullptr,nullptr,0,0x5d};
        if(!Guard::verify(clear,code,0x5d,steam_?
            "44940f696b9399f6f01f625367202b8340431840b0cf79a1a7c62de038afe7bf":
            "0f6d8dd5e82d3728a8130390ef19e06aa413409ac6c4bc9e31573d8c3719d0c7",
            Guard::Phase::Original))return false;
        for(auto& site:sites_){
            if(phase!=Guard::Phase::Original){
                bool found=false;
                for(auto& h:registry.hooks())
                    if(h.target==site.target && h.detour==site.detour && h.original==site.original &&
                       h.guarded_before==site.guarded_before && h.guarded_after==site.guarded_after)found=true;
                if(!found || !*site.original)return false;
            }
            if(&site>=sites_.data()+listenerStart){
                const auto& route=listenerSites[&site-sites_.data()-listenerStart];
                auto prefix=site;
                prefix.target=image_+route.entry[steam_];
                if((site.guarded_before && !Guard::verify(prefix,code,site.guarded_before,route.prefix[steam_],Guard::Phase::Original)) ||
                   !Guard::verify(site,code,route.suffixSize(steam_),route.suffix[steam_],phase,route.instruction))return false;
                continue;
            }
            if(&site>=sites_.data()+musicStart){
                const auto& range=MusicPropertyHooks::sites[&site-sites_.data()-musicStart];
                if(!Guard::verify(site,code,range.length,range.hash[steam_],phase))return false;
                continue;
            }
            if(&site==&sites_[10]){
                if(!Guard::verify(site,code,0x266,steam_?
                    "32740793099ca364ca6aa78df030d2946982286d43581b0f3d040a15a4f82f1e":
                    "ad73bd6c6e42190bb400c750b5744ec3c30ba99a99b73e8fb62aab8bf8f5036f",phase,Guard::Entry::Six))return false;
                continue;
            }
            if(&site==&sites_[9]){
                if(!Guard::verify(site,code,0x6c,steam_?
                    "69b60492fd5aee38a5cb0bf62803a9a8c2d032add75163d0c25c9759a24c2f29":
                    "66f7fcc7a31b815c4f180efa3dcbec672277fc6f0ac505af075dd02f91cc3835",phase))return false;
                continue;
            }
            if(&site==&sites_[8]){
                auto prefix=site;
                prefix.target=static_cast<Byte*>(site.target)-site.guarded_before;
                // Include both field loads and all three unwind ranges of the resolver.
                if(!Guard::verify(prefix,code,site.guarded_before,
                    "2e92c98a73b76d5953632fe05e8c7d9e33e94ea18249bc7d4eb904374f86c545",Guard::Phase::Original) ||
                   !Guard::verify(site,code,site.guarded_after,steam_?
                    "4f84cdeaa02f87a89788f03dc921765008bbbb923b4e6304d286458303b6b31d":
                    "874a1c4d40747bd9e3839df24ef48a538609a6ec64047da5585a615e9f60aa30",phase))return false;
                continue;
            }
            if(&site==&sites_[7]){
                if(!Guard::verify(site,code,site.guarded_after,steam_?
                    "7a2f4b4dab34fa90cd1d534227b79feb4cd03b7308c6da35ce2318b3e7a59c98":
                    "099eb3abfaba32435a1b81462075da1cb48c1437e7146aa7c463ac8e40def9d7",
                    phase,Guard::Entry::Six))return false;
                continue;
            }
            if(&site==&sites_[6]){
                if(!Guard::verify(site,code,site.guarded_after,steam_?
                    "268c69cb9068a92f949a183cc428f422d8a09f38c81447b6b56bbc5af1374aaf":
                    "cfe7d24b672a037e184240b6ea7c3d9a3bfb12dc6fecca701c38ab040dc3fb5c",phase))return false;
                continue;
            }
            if(&site==&sites_[5]){
                if(!Guard::verify(site,code,site.guarded_after,steam_?
                    "687f0d80fd3c8af8db0e9856dc254ee3e3aea3918118ebcd2b1fc002e3922203":
                    "d64486b99d86ed06592ae311651e403404463e53ecd929b4749a1fee4c740547",
                    phase,Guard::Entry::Eleven))return false;
                continue;
            }
            if(&site==&sites_[4]){
                if(!Guard::verify(site,code,site.guarded_after,steam_?
                    "21087cc746623294cf92ad2ec1bdf63ca98e620fbcc68223863d1fa66c81bd9b":
                    "091c471b6db62e8647f0f22787dcc8d94630caa0515eb40eec619107e09d1216",phase))return false;
                continue;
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
                if(!Guard::verify(site,code,site.guarded_after,steam_?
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
        if(phase==Guard::Phase::Enabled){
            profile_xml::compareName=reinterpret_cast<profile_xml::Compare>(image_+0x50c20);
            profile_xml::allowNames.store(true,std::memory_order_release);
        }
        return true;
    }
    bool stage(HookRegistry& pending,HookRegistry& claims,Byte* image,bool steam) {
        if(!image || &pending==&claims || sites_[0].target)return false;
        CandidateHooks next;
        next.steam_=steam;
        next.image_=image;
        auto meta=image+(steam?0x9b6380:0x9b2a30);
        auto session=image+(steam?0x2637a0:0x2604b0);
        auto build=image+(steam?0x2042440:0x203ea90);
        auto context=image+(steam?0x9bcc50:0x9b9300);
        next.sites_={{
            {"Participant.MetaCandidates",meta+0x26d,reinterpret_cast<void*>(CandidateNext),&metaOriginal_,0x26d,0x2e},
            {"Participant.SessionCandidates",session+0x295,reinterpret_cast<void*>(SessionCandidateNext),&sessionOriginal_,0x295,0x29},
            {"Participant.ProfileAdmit",build+0x101,reinterpret_cast<void*>(ProfileAdmit),&ProfileAdmitOriginal,0,0x223},
            {"Participant.ProfileFlag",build+0x324,reinterpret_cast<void*>(ProfileFlag),&ProfileFlagOriginal,0,0x71},
            {"Participant.ProfileBuild",build,reinterpret_cast<void*>(collect),reinterpret_cast<void**>(&buildOriginal_),5,0x101},
            {"Participant.DefaultGuid",image+(steam?0x2042ab0:0x203f100),reinterpret_cast<void*>(defaultGuid),
             reinterpret_cast<void**>(&defaultOriginal_),5,0x115},
            {"Participant.Children",image+(steam?0x20427e0:0x203ee30),reinterpret_cast<void*>(links),
             reinterpret_cast<void**>(&linksOriginal_),5,0x2c8},
            {"Participant.Scalar",image+(steam?0x25ead0:0x25b7e0),reinterpret_cast<void*>(scalar),
             &scalarOriginal_,5,0x33b},
            {"Participant.Context",context+0x17,reinterpret_cast<void*>(ContextLimit),
             &ContextLimitOriginal,0x17,0xa5},
            {"Participant.Sellable",image+(steam?0xdae5d0:0xdaac30),reinterpret_cast<void*>(sell),
             reinterpret_cast<void**>(&sellOriginal_),5,0x6c},
            {"Participant.MusicRows",image+(steam?0x22d9520:0x22d5b70),reinterpret_cast<void*>(music),
             reinterpret_cast<void**>(&musicOriginal_),5,0x266}
        }};
        for(size_t i=0;i<std::size(MusicPropertyHooks::sites);++i)
            next.sites_[musicStart+i]=MusicPropertyHooks::spec(i,image,steam);
        for(size_t i=0;i<std::size(listenerSites);++i){
            const auto& route=listenerSites[i];
            next.sites_[listenerStart+i]={route.name,image+route.entry[steam]+route.offset(steam),
                reinterpret_cast<void*>(route.adapter),route.original,route.offset(steam),route.suffixSize(steam)};
        }
        if(!next.verify(pending,Guard::Phase::Original) || !Guard::available(claims,next.sites_,nullptr,false))return false;
        // A conflict at the second selector must not claim the first one.
        auto staged=pending,reserved=claims;
        for(auto& site:next.sites_)if(!staged.require(site) || !reserved.require(site))return false;
        pending=std::move(staged);
        claims=std::move(reserved);
        *this=next;
        stockIds_=reinterpret_cast<const uint16_t*>(image+(steam?0x506d1b0:0x5069b60));
        word_=reinterpret_cast<decltype(word_)>(image+0x99860);
        clearChildren_=reinterpret_cast<AutomaticChildren::Clear>(image+(steam?0x20a9360:0x20a59b0));
        for(auto& route:listenerSites)*route.resume=image+route.entry[steam]+route.offset(steam)+route.continuation;
        DiplomaticSourceReturn=image+(steam?0xa9fcb0:0xa9c310)+0xe6;
        ReputationCoreReturn[0]=image+(steam?0xe344d0:0xe30b30)+0x2ca;
        ReputationCoreReturn[1]=image+(steam?0xf712950+0x118:0x6d36000+0x127);
        ReputationCoreReturn[2]=image+(steam?0xf712950+0x130:0x6d36000+0x13f);
        ReputationActionReturn=image+(steam?0xa96570:0xa92bd0)+0x52b;
        MusicMapInsert=image+(steam?0xf5351f0:0x6a963b0)+0x60;
        PartyScopeStop[1]=image+(steam?0xb8cde0:0xb89440)+0x54d;
        auto selection=image+(steam?0x27f77a0:0x27f3ec0);
        SelectionThird=selection+0x1f3;SelectionAppend=selection+0x225;SelectionAdvance=selection+0x265;
        for(unsigned j=0;j<2;j++){
            auto row=image+(steam?(j?0x27f4d00:0x27f4870):(j?0x27f1420:0x27f0f90));
            SelectionRowBranch[j][0]=row+(j?0x436:0x413);
            SelectionRowBranch[j][2]=row+(j?0x1e0:0x1cf);
            SelectionRowBranch[j][3]=row+(j?0x31a:0x2fa);
        }
        SelectionGridAdvance=image+(steam?0x27f2120:0x27ee840)+0x213;
        SelectionKeySkip=image+(steam?0x27f0630:0x27ecd50)+0x237;
        SelectionDirectoryGame=image+(steam?0x62d5bf0:0x62d0920);
        SelectionDirectorySkip=image+(steam?0x27f0ca0:0x27ed3c0)+0xfcf;
        ThirdSetDone=image+(steam?0xf72a27b:0x6d556b4)+32;
        auto membership=image+(steam?0x1404710:0x1400d50);
        auto component=image+(steam?0x10913f0:0x108da50);
        SecondRouteAllow[0]=membership+0x8b;SecondRouteReject[0]=membership+0xb1;
        SecondRouteAllow[1]=component+0x4e;SecondRouteReject[1]=component+0x163;
        PirateGateSkip[0]=image+(steam?0xcf1bb0:0xcee210)+0x2af;
        PirateGateSkip[1]=image+(steam?0xcf8490:0xcf4af0)+0x264;
        auto third=image+(steam?0x32f0:0);
        ThirdAllow[0]=third+0x2f4ad9;ThirdReject[0]=third+0x2f4ab8;
        ThirdAllow[1]=third+0x2f61df;ThirdReject[1]=third+0x2f61e8;
        ThirdAllow[2]=third+0x2f664e;ThirdReject[2]=third+0x2f666e;
        PartyEventSkip[0]=image+(steam?0xb866d0:0xb82d30)+0x1be;
        auto eventUpdate=image+(steam?0x1084370:0x10809d0);
        PartyEventSkip[1]=eventUpdate+0x24b;PartyRemovalReturn=eventUpdate+0x201;
        PartyDispatchAccept=image+(steam?0xcb2ed0:0xcaf530)+0x151;
        ThirdActionSkip=image+(steam?0x244264a:0x243ec9a)+0x45;
        ThirdAreaSkip=image+(steam?0x2eeb840:0x2ee7f60)+0x1d7;
        StageRolePlayers=image+(steam?0x8bbaf0:0x8b81a0)+0x33d;
        ScopeListSkip=image+(steam?0x27da150:0x27d6870)+0x100;
        auto unlock=image+(steam?0x75dad0:0x75a210);
        UnlockSelectorBranch[1]=unlock+0x15a;UnlockSelectorBranch[2]=unlock+0x81;
        RelationAdvance=image+(steam?0xe35530:0xe31b90)+0x1e1;
        HostileNext[2]=image+(steam?0xe309b0:0xe2d010)+0x206;
        auto eventScope=image+(steam?0x9f8d20:0x9f53d0);
        PartyScopeReturn[0]=eventScope+0xcd;PartyScopeReturn[1]=eventScope+0xda;
        PartyScopeStop[0]=eventScope+0x123;
        auto totals=image+(steam?0x99ec50:0x99b300);
        PartyScopeReturn[2]=totals+0x1dd;PartyTotalsAdvance=totals+0x468;
        auto valueReader=image+(steam?0x99e880:0x99af30);
        EconomyReadReturn[0]=image+(steam?0x99e7f0:0x99aea0)+0x12;
        EconomyReadReturn[1]=valueReader+0x18;EconomyReadReturn[2]=valueReader+0x24;
        auto create=image+(steam?0x99e180:0x99a830);
        EconomyCreateBranch[2]=create+0x92;EconomyCreateGuidReturn=create+0x301;
        EconomyCreateCache=image+(steam?0x62da320:0x62d5050);
        EconomyLoadBranch[1]=image+(steam?0x99cd80:0x999430)+0x85b+0x2c;
        PartyTagReturn=image+(steam?0xc4adc0:0xc47420)+0x442;
        ListRoleReturn=image+(steam?0xdc1020:0xdbd680)+0x15d;
        ScopeStatusReturn=image+(steam?0x851b30:0x84e1e0)+0xef;
        auto areaCode=image+(steam?0x241a220:0x2416870);
        AreaCodeReturn=areaCode+0x18d;AreaCodeDefault=areaCode+0x1d7;
        auto military=image+(steam?0xb18150:0xb147b0);
        MilitaryReturn[0]=military+0x93;MilitaryReturn[1]=military+0x110e;MilitaryReturn[2]=military+0x1839;
        for(auto& caller:lookupCallers)*caller.destination=image+caller.entry[steam]+caller.offset;
        UnlockQueryReturn[0]=image+(steam?0x9c1cd0:0x9be380)+0x6e;
        auto negotiation=image+(steam?0x10cf9f0:0x10cc050);
        NegotiationReturns[0]=negotiation+0x28c;NegotiationReturns[1]=negotiation+0x2a9;
        DangerReturn=image+(steam?0xcff3d0:0xcfba30)+0x442;
        auto threat=image+(steam?0xcfed70:0xcfb3d0);
        ThreatNext[1]=threat+0x633;ThreatReturn=threat+0x433;
        integer_=reinterpret_cast<Buyers::Integer>(image+0x99720);
        dictionary_=reinterpret_cast<save_data::native::Lookup>(image+0xb1f40);
        saleFault_=false;
        MusicPropertyHooks::image=musicImage_=image;
        MusicPropertyHooks::steam=musicSteam_=steam;
        auto purchase=image+(steam?0xdb0320:0xdac980);
        PurchaseReturn=purchase+0xa5;
        PurchaseGuidReturn=purchase+0x32b;
        constexpr unsigned statsReturns[]{0x2a4,0x2b9,0x2cd,0x2e2,0x33f};
        for(unsigned j=0;j<5;++j)PurchaseStatsReturn[j+1]=purchase+statsReturns[j];
        ContextStore=context+0x1c;
        ProfileAdvance=build+0x36e;
        CandidateLoop=meta+0x90;CandidateDone=meta+0x279;
        SessionCandidateLoop=session+0x90;SessionCandidateDone=session+0x2a2;
        return true;
    }
};
}
