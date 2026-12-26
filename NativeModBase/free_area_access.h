#pragma once
#include "free_area_trees.h"

namespace nmb::free_area {
// Private adapters for the checked calls to the shared Region getter.
// Only the synchronous caller owns the current pass, Region and companion.
// No adapter here installs a physical hook or holds state after the call.
class TreeAccess {
    enum class Use { Select, Apply, Place, Count, Neighbor, Recount };
    inline static thread_local TreeAccess* active_{};
    TreeAccess* previous_=active_;
    std::shared_ptr<const Trees> pinned_;
    const Trees::Pass& pass_;
    const Byte* property_{};
    const void* caller_;
    Use use_;
    uint16_t index_;
    unsigned calls_{};
    uint16_t configured_{};
    unsigned observations_{};
    Byte* local_{};
    bool projected_{};

    static uint32_t returnRva(Use use,bool steam) noexcept {
        if(use==Use::Recount) return steam?0xd5cba8:0xd59208;
        if(use==Use::Neighbor) return steam?0xd768eb:0xd72f4b;
        if(use==Use::Count) return steam?0xd5e20c:0xd5a86c;
        if(use==Use::Select) return steam?0xb40966:0xb3cfc6;
        if(use==Use::Apply) return steam?0x299163:0x295e73;
        return steam?0x8d4ed3:0x8d1583;
    }
    template<size_t N>
    static bool site(const Byte* image,bool steam,Use use,const char (&expected)[N]) noexcept {
        auto after=returnRva(use,steam);
        Byte code[5+N-1]{};
        if(!unique_types::read(image+after-5,code,sizeof code) || code[0]!=0xe8) return false;
        int32_t delta{};
        memcpy(&delta,code+1,4);
        return int64_t(after)+delta==(steam?0x2026190:0x20227e0) &&
               !memcmp(code+5,expected,N-1);
    }
    static bool ready(const Trees::Pass& pass) noexcept {
        auto names=pass.names();
        return names && sites(names->image(),names->steam());
    }
    explicit TreeAccess(const Trees::Pass& pass,Use use=Use::Recount,uint16_t index=0)
        :pass_(pass),use_(use),index_(index) {
        auto names=pass.names();
        caller_=names->image()+returnRva(use_,names->steam());
        active_=this;
    }
    ~TreeAccess() { active_=previous_; }
    TreeAccess(const TreeAccess&)=delete;

public:
    // Check the three selection and placement calls as a group. A stock Region cannot be
    // indexed by any additional ordinal, even when only one site changed.
    static bool sites(const Byte* image,bool steam) noexcept {
        return image && site(image,steam,Use::Select,
                   "\x4c\x8b\xc0\x48\x85\xc0\x0f\x84\x75\x00\x00\x00\xb8\xff\xff\xff\xff\x33\xc9\x66\x89\x43\x2c") &&
               site(image,steam,Use::Apply,
                   "\x48\x85\xc0\x74\x1e\x48\x0f\xbf\xd7\x48\x8d\x0c\x52\x44\x8b\xbc\x88\x40\x11\x00\x00"
                   "\x48\x8d\x0c\x52\x44\x8b\xac\x88\x48\x11\x00\x00") &&
               site(image,steam,Use::Place,
                   "\x48\x85\xc0\x74\x15\x48\x0f\xbf\x4d\x7f\x48\x81\xc1\x70\x01\x00\x00\x48\x8d\x0c\x49\x8b\x14\x88");
    }
    using Select=void(*)(void*,uint32_t);
    using Apply=void(*)(void*,uint16_t,int,uint16_t,const int*);
    using Place=Byte(*)(void*,int,int,Byte,uint16_t);

    using Count=void(*)(void*,int,int,uint16_t,Byte);
    // Require before installing either the observer or the counter.
    static bool countSites(const Byte* image,bool steam) noexcept {
        if(!image || !site(image,steam,Use::Count,
            "\x48\x85\xc0\x0f\x84\xa3\x01\0\0\x66\x83\xfb\x13\x77\x12\x48\x8d\x14\x5b\x83\xbc\x90\x44\x11\0\0\0"
            "\x0f\x85\x8b\x01\0\0\x66\x83\xfe\x13\x77\x12\x48\x8d\x0c\x76\x83\xbc\x88\x44\x11\0\0\0\x0f\x85\x73\x01\0\0"))
            return false;
        auto after=steam?0xd5e1ba:0xd5a81a;
        Byte code[29]{};
        int32_t delta{};
        if(!unique_types::read(image+after-5,code,sizeof code) || code[0]!=0xe8) return false;
        memcpy(&delta,code+1,4);
        return int64_t(after)+delta==(steam?0x202a690:0x2026ce0) &&
            !memcmp(code+5,"\x48\x85\xc0\x0f\x84\xfa\x01\0\0\x48\x89\x5c\x24\x60\x48\x0f\xbf\x58\x1c\x66\x3b\xde\x74\x73",24);
    }
    static void count(const Trees::Pass& pass,const Byte* (*region)(),Count original,void* receiver,
                      int x,int y,uint16_t index,Byte added) {
        if(!pass.names()) {
            if(index<Names::first || index==UINT16_MAX) original(receiver,x,y,index,added);
            return;
        }
        TreeAccess frame(pass,Use::Count,index);
        // Equal types bypass the getter. Bind extra events to this session
        // before dispatch, then verify the same property on the distinct path.
        if(index>=Names::first && index!=UINT16_MAX) {
            if(!region) return;
            frame.pinned_=pass.find(region());
            if(!frame.pinned_ || !frame.pinned_->row(index)) return;
        }
        original(receiver,x,y,index,added);
    }
    using Calculate=void(*)(void*,Byte,float*,int*,int,void*);
    static void recalculate(const Trees::Pass* pass,Calculate original,
                            void* receiver,Byte preview,float* factor,int* count,int bonus,void* exclusions) {
        if(!pass || !pass->names()) {
            // Do not inherit a suspended outer invocation after withdrawal.
            struct Restore {
                TreeAccess* saved;
                ~Restore() { active_=saved; }
            } restore{active_};
            active_=nullptr;
            return original(receiver,preview,factor,count,bonus,exclusions);
        }
        TreeAccess frame(*pass);
        original(receiver,preview,factor,count,bonus,exclusions);
    }
    // Even an unscoped calculation goes through this call. Preserve the stock
    // clamp unless the exact table subsequently indexed is our projection.
    static Byte cell(Byte raw,const Byte* view) noexcept {
        if(raw<Names::first) return raw;
        auto frame=active_;
        if(!frame || !frame->projected_ || frame->use_!=Use::Recount || frame->calls_!=1 ||
           frame->observations_!=1 || view!=frame->pinned_->storage_.data() ||
           raw>=Names::first+frame->pinned_->names_->tail().size()) return 0;
        return raw;
    }
    using Neighbor=Byte(*)(Byte*,void**);
    static bool neighborSites(const Byte* image,bool steam) noexcept {
        if(!image) return false;
        const Byte* slots[3]{};
        auto copy=image+(steam?0xd769c0:0xd73020);
        if(!unique_types::read(image+(steam?0x5121668:0x511dfd8),slots,sizeof slots) ||
           slots[0]!=copy || slots[1]!=copy || slots[2]!=image+(steam?0xd76890:0xd72ef0)) return false;
        auto after=returnRva(Use::Neighbor,steam);
        auto search=image+(steam?0xd60cc0:0xd5d320);
        Byte bytes[24]{};
        if(!unique_types::read(search+0x73,bytes,18) ||
           memcmp(bytes,"\x66\x83\xfe\x13\x77\x10\x48\x8d\x14\x76\x44\x8b\xb4\x90\x44\x11\0\0",18) ||
           !unique_types::read(search+0xd1,bytes,24) ||
           memcmp(bytes,"\x44\x89\x7d\xa7\x66\x89\x75\xab\x44\x89\x75\xaf\x48\x8b\x45\x7f\x48\x89\x45\xb7\x48\x89\x7d\xbf",24))
            return false;
        Byte code[72]{};
        int32_t delta{};
        if(!unique_types::read(image+after-5,code,sizeof code) || code[0]!=0xe8) return false;
        memcpy(&delta,code+1,4);
        return int64_t(after)+delta==(steam?0x202a690:0x2026ce0) &&
            !memcmp(code+5,"\x48\x85\xc0\x0f\x84\xba\0\0\0\x85\xf6\x0f\x84\xb2\0\0\0\x48\x8b\x53\x30"
                           "\x4c\x0f\xbf\x40\x1c\x48\x85\xd2\x74\x0b\x4b\x8d\x0c\x40\x8b\x94\x8a\x44\x11\0\0"
                           "\x0f\xb7\x43\x1c\x66\x83\xf8\xff\x74\x0f\x66\x44\x3b\xc0\x74\x09\x3b\x53\x20\x0f\x8e\x80\0\0\0",67);
    }
    // The collector can copy a callable. Borrow the projection only during
    // this invocation, never when the original callable is constructed.
    static Byte neighbor(const Trees::Pass& pass,Neighbor original,
                         Byte* capture,void** candidate) {
        uint16_t own{};
        const Byte* region{};
        memcpy(&own,capture+0x1c,2);
        memcpy(&region,capture+0x30,8);
        if(!pass.names()) {
            if(own>=Names::first && own!=UINT16_MAX) return 1;
            return original(capture,candidate);
        }
        alignas(16) Byte local[0x38]{};
        memcpy(local,capture,0x30);
        TreeAccess frame(pass,Use::Neighbor,own);
        if(region) frame.pinned_=pass.find(region);
        if(own>=Names::first && own!=UINT16_MAX) {
            if(own>=Names::first+pass.names()->tail().size()) return 1;
            if(region) {
                if(!frame.pinned_) return 1;
                auto row=frame.pinned_->row(own);
                if(!row) return 1;
                memcpy(local+0x20,&row->priority,4);
            }
        }
        frame.property_=region;
        frame.local_=local;
        return original(local,candidate);
    }
    static const Byte* productivity(const Byte* result,const void* caller,const Byte* image,bool steam) noexcept {
        auto frame=active_;
        if(!result) return nullptr;
        auto base=image+(steam?0xd5ca40:0xd590a0);
        if(caller==base+0xe2 || caller==base+0x2de || caller==base+0xb53) {
            uint16_t index{};
            memcpy(&index,result+0x1c,2);
            // Without a matching scope the original Region may have just 20
            // rows. Never expose an extension to any of its signed reads.
            bool scoped=frame && frame->use_==Use::Recount && frame->caller_==base+0x168;
            if(index>=Names::first && index!=UINT16_MAX &&
               (!scoped || index>=Names::first+frame->pass_.names()->tail().size() ||
                (caller!=base+0xe2 && !frame->projected_))) return nullptr;
            if(scoped && caller==base+0xe2) {
                ++frame->observations_;
                frame->configured_=index;
            }
            return result;
        }
        if(caller==image+returnRva(Use::Neighbor,steam)) {
            uint16_t other{};
            memcpy(&other,result+0x1c,2);
            const bool extra=other>=Names::first && other!=UINT16_MAX;
            // Vanilla reads even a wildcard candidate before testing it.
            if(!frame || frame->use_!=Use::Neighbor || caller!=frame->caller_) return extra?nullptr:result;
            if(!frame->property_) return extra && other>=Names::first+frame->pass_.names()->tail().size()?nullptr:result;
            auto view=frame->property_;
            if(extra) {
                if(!frame->pinned_) return nullptr;
                view=frame->pinned_->forward(frame->pass_,frame->property_,other);
                if(!view) return nullptr;
            }
            memcpy(frame->local_+0x30,&view,8);
            return result;
        }
        if(!frame || frame->use_!=Use::Count) return result;
        auto& names=*frame->pass_.names();
        if(caller!=names.image()+(names.steam()?0xd5e1ba:0xd5a81a)) return result;
        ++frame->observations_;
        memcpy(&frame->configured_,result+0x1c,sizeof frame->configured_);
        return result;
    }

    static const Byte* resolve(const Byte* property,const void* caller) noexcept {
        auto frame=active_;
        if(!frame || frame->use_==Use::Neighbor || caller!=frame->caller_) return property;
        ++frame->calls_;
        frame->property_=property;
        if(frame->use_==Use::Recount) {
            if(frame->calls_!=1 || frame->observations_!=1) return nullptr;
            frame->pinned_=frame->pass_.find(property);
            auto rows=frame->pinned_.get();
            if(!rows || memcmp(property+Trees::offset-8,rows->storage_.data()+Trees::offset-8,8)) {
                // A missing projection must not suppress a stock-only read.
                return frame->configured_<Names::first || frame->configured_==UINT16_MAX?property:nullptr;
            }
            frame->projected_=true;
            return rows->storage_.data();
        }
        if(frame->use_==Use::Count) {
            // Equal types bypass this getter. For distinct types Vanilla
            // checks both stock priorities, but skips every extra ordinal.
            if(!property || frame->calls_!=1 || frame->observations_!=1) return nullptr;
            for(auto index:{frame->configured_,frame->index_}) {
                if(index<Names::first || index==UINT16_MAX) continue;
                if(!frame->pinned_) frame->pinned_=frame->pass_.find(property);
                if(!frame->pinned_ || !frame->pinned_->forward(frame->pass_,property,index)) return nullptr;
                auto row=frame->pinned_->row(index);
                if(!row || row->priority) return nullptr;
            }
            return property;
        }
        // Each command resolves its own native Region. A previous selection
        // may belong to another session or a retired property generation.
        if(frame->use_==Use::Select) {
            if(frame->calls_==1) frame->pinned_=frame->pass_.find(property);
            return property;
        }
        if(frame->index_<Names::first) return property;
        if(!property || frame->calls_!=1) return nullptr;
        frame->pinned_=frame->pass_.find(property);
        return frame->pinned_?frame->pinned_->forward(frame->pass_,property,frame->index_):nullptr;
    }

    // Capture a fresh ArchiveView at each operation, including delayed commands.
    // Run stock selection first. Only an observed miss for a nonzero GUID
    // can become an additional selection. Zero also runs a cleanup path.
    static void select(const Trees::Pass& pass,const auto& world,Select original,Byte* state,uint32_t guid) {
        if(!pass.names()) return original(state,guid);
        std::shared_ptr<const Trees> pinned;
        {
            TreeAccess frame(pass,Use::Select);
            original(state,guid);
            if(!guid || frame.calls_!=1 || !frame.pinned_) return;
            pinned=std::move(frame.pinned_);
        }
        const auto& trees=*pinned;
        uint16_t index{};
        memcpy(&index,state+0x2c,sizeof index);
        if(index!=UINT16_MAX || !ready(pass)) return;
        auto found=trees.firstMatch(pass,trees.property_,guid);
        if(!found || *found<Names::first || !world.permitsTree(pass,*found)) return;
        auto row=trees.row(*found);
        void* dependent{};
        memcpy(&dependent,state+0x10,sizeof dependent);
        if(!row || !dependent) return;

        auto image=trees.names_->image();
        auto steam=trees.names_->steam();
        auto status=reinterpret_cast<Byte*(*)()>(image+(steam?0x8dddc0:0x8da470));
        auto update=reinterpret_cast<void(*)(void*)>(image+(steam?0xb21420:0xb1da80));
        memcpy(state+0x2c,&*found,sizeof index);
        memcpy(state+0x30,&row->percent,sizeof row->percent);
        memcpy(state+8,&guid,sizeof guid);
        if(auto info=status()) info[0x38]=0;
        update(dependent);
    }
    static void apply(const Trees::Pass& pass,const auto& world,Apply original,void* owner,
                      uint16_t index,int count,uint16_t area,const int* rect) {
        if(!pass.names()) {
            if(index<Names::first) original(owner,index,count,area,rect);
            return;
        }
        if(index>=Names::first && (!world.permitsTree(pass,index) || !ready(pass))) return;
        TreeAccess frame(pass,Use::Apply,index);
        original(owner,index,count,area,rect);
    }
    static Byte place(const Trees::Pass& pass,const auto& world,Place original,void* owner,
                      int x,int y,Byte flag,uint16_t index) {
        if(!pass.names()) return index<Names::first?original(owner,x,y,flag,index):0;
        if(index>=Names::first && (!world.permitsTree(pass,index) || !ready(pass))) return 0;
        TreeAccess frame(pass,Use::Place,index);
        return original(owner,x,y,flag,index);
    }
};
}
