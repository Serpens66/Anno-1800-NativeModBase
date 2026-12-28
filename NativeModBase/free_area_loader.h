#pragma once
#include "free_area_trees.h"
#include <intrin.h>

namespace nmb::free_area {
// The property owner must keep native rows alive for the duration of a
// read. The loader owns immutable companions, never the game properties.
class TreeLoader {
    inline static thread_local TreeLoader* active_{};
    TreeLoader* previous_=active_;
    Trees::Pass* pass_;
    const Byte* property_;
    std::optional<Trees::Pass::Write> writer_;
    std::optional<Trees::Read> capture_;
    std::shared_ptr<const Trees> parent_;
    unsigned seen_{};
    bool valid_=true;

    TreeLoader(Trees::Pass* pass,const Byte* property):pass_(pass),property_(property) {
        // An inner writer can finish first and still be overwritten by the
        // outer call. Equal stock prefixes cannot identify the winning tail.
        for(auto prior=previous_;prior;prior=prior->previous_) {
            if(property && prior->property_==property) prior->valid_=valid_=false;
        }
        if(pass && property) writer_.emplace(*pass,property);
        active_=this;
    }
    TreeLoader(const TreeLoader&)=delete;
    ~TreeLoader() { active_=previous_; }
public:
    using Clone=Byte*(*)(const Byte*,void*);
    using Destroy=void(*)(Byte*);
    using Reset=uintptr_t(*)(Byte*);
    using Parent=const Byte*(*)(Byte*);
    using Reader=Byte(*)(Byte*,Byte*);
    using Source=std::shared_ptr<Trees::Pass>(*)() noexcept;
    using Log=void(*)(const char*);
    using Allowed=bool(*)() noexcept;
private:
    inline static Reader original_{};
    inline static Parent resolver_{};
    inline static Clone clone_{};
    inline static Destroy destroy_{};
    inline static Reset reset_{};
    inline static Source source_{};
    inline static Log log_{};
    inline static Allowed allowed_{};
    inline static Allowed lifecycle_{};
    inline static Byte* image_{};
    inline static bool steam_{};
    // Do not call the resolver a second time. Only these two native returns
    // define the parent for the active read, even during nested callbacks.
    static __declspec(noinline) const Byte* resolve(Byte* property) {
        auto caller=_ReturnAddress();
        auto parent=resolver_(property);
        auto error=GetLastError();
        auto base=image_+(steam_?0x39b0:0);
        if(caller==base+0x2360c50 || caller==base+0x236165d)
            observe(property,parent,caller);
        SetLastError(error);
        return parent;
    }
    static std::shared_ptr<Trees::Pass> current() noexcept {
        auto pass=source_();
        if(pass && (!pass->names() || pass->names()->image()!=image_ ||
                    pass->names()->steam()!=steam_)) pass.reset();
        return pass;
    }
    static __declspec(noinline) uintptr_t reset(Byte* property) {
        // Only the reader's own virtual call participates in its two-step
        // capture. Independent resets must retire the old generation first.
        if(active_ && active_->property_==property &&
           _ReturnAddress()==image_+(steam_?0x2365005:0x2361655)) return reset_(property);
        auto error=GetLastError();
        auto pass=current();
        const bool tracked=pass && (!lifecycle_ || lifecycle_());
        uintptr_t result{};
        bool published=false;
        {
            TreeLoader frame(pass.get(),property);
            if(tracked && property) {
                try { frame.capture_.emplace(*pass,property); }
                catch(const std::bad_alloc&) { frame.valid_=false; }
            }
            SetLastError(error);
            result=reset_(property);
            error=GetLastError();
            if(frame.valid_ && frame.capture_ && frame.seen_==1 && (!lifecycle_ || lifecycle_())) {
                try { published=bool(frame.capture_->finishReset(frame.parent_.get())); }
                catch(const std::bad_alloc&) {}
            }
        }
        if(tracked && !published) log_("FreeAreaType: reset Region tree rows unavailable");
        pass.reset();
        SetLastError(error);
        return result;
    }
    static void destroy(Byte* property) {
        auto error=GetLastError();
        if(auto pass=current()) pass->retire(property);
        SetLastError(error);
        destroy_(property);
    }
    static Byte* clone(const Byte* property,void* owner) {
        auto error=GetLastError();
        auto pass=current();
        const bool tracked=pass && (!lifecycle_ || lifecycle_());
        auto source=tracked?pass->find(property):nullptr;
        SetLastError(error);
        auto result=clone_(property,owner);
        error=GetLastError();
        if(pass && result && current()==pass) {
            if(!tracked || (lifecycle_ && !lifecycle_())) pass->retire(result);
            else {
                bool copied=false;
                try { copied=pass->clone(result,source); }
                catch(const std::bad_alloc&) {}
                if(!copied) log_("FreeAreaType: cloned Region tree rows unavailable");
            }
        }
        source.reset();
        pass.reset();
        SetLastError(error);
        return result;
    }
    static Byte invoke(Byte* property,Byte* reader) {
        if (!source_) return original_(property,reader);
        auto error=GetLastError();
        auto pass=current();
        // A foreign load must still retire any previous generation at
        // this address, even when it cannot supply new companion rows.
        if(pass && allowed_ && !allowed_()) {
            Byte result{};
            {
                TreeLoader frame(pass.get(),property);
                SetLastError(error);
                result=original_(property,reader);
                error=GetLastError();
            }
            pass.reset();
            SetLastError(error);
            return result;
        }
        bool published=false;
        SetLastError(error);
        auto result=read(pass.get(),property,reader,original_,published);
        error=GetLastError();
        if(pass && !published) log_("FreeAreaType: Region tree rows unavailable");
        pass.reset();
        SetLastError(error);
        return result;
    }
public:
    // RegionID and Trees are read by one game function. A combined
    // registration wraps the tree reader and shares its trampoline.
    using Adapter=Byte(*)(Byte*,Byte*,Reader);
    template<Adapter adapt>
    static Byte combined(Byte* property,Byte* reader) {return adapt(property,reader,invoke);}
    template<Adapter adapt=nullptr>
    static HookSpec readerSpec(Byte* image,bool steam) {
        Reader entry=invoke;
        if constexpr (adapt!=nullptr) entry=combined<adapt>;
        return {"FreeAreaType.RegionReader",image+(steam?0x2364fd0:0x2361620),
                reinterpret_cast<void*>(entry),reinterpret_cast<void**>(&original_),5,0x2e6c};
    }
    template<Adapter adapt=nullptr>
    static std::array<HookSpec,5> specs(Byte* image,bool steam) {
        auto resolver=image+(steam?0x2367e40:0x2364490);
        auto base=image+(steam?0x39b0:0);
        return {{
            // The final five reset bytes belong to the adjacent reader guard.
            // Include the constructor and deleting destructor before Destroy.
            {"FreeAreaType.RegionReset",base+0x2360c30,reinterpret_cast<void*>(reset),reinterpret_cast<void**>(&reset_),5,0x9eb},
            {"FreeAreaType.RegionDestroy",base+0x2360ad0,reinterpret_cast<void*>(destroy),reinterpret_cast<void**>(&destroy_),0x230,0x15a},
            {"FreeAreaType.RegionClone",base+0x2364510,reinterpret_cast<void*>(clone),reinterpret_cast<void**>(&clone_),5,0x731},
            // The resolver starts four bytes after the guarded reader.
            // Its first instruction is a complete five-byte relative jump.
            {"FreeAreaType.RegionParent",resolver,reinterpret_cast<void*>(resolve),reinterpret_cast<void**>(&resolver_),4,16},
            readerSpec<adapt>(image,steam)
        }};
    }
    template<Adapter adapt=nullptr>
    static bool require(HookRegistry& registry,Byte* image,bool steam,Source source,Log log,
                        Allowed allowed=nullptr,Allowed lifecycle=nullptr) {
        if(!source || !log || !sites(image,steam) || source_) return false;
        const auto entries=specs<adapt>(image,steam);
        // Reservations also cover providers without a physical entry hook.
        for(const auto& spec:entries) {
            auto guard=guarded_range(spec);
            if(!guard) return false;
            for(const auto& other:registry.reservations())
                if(guard->begin<other.end && other.begin<guard->end) return false;
        }
        for(const auto& spec:entries) if(!registry.require(spec)) return false;
        source_=source;
        log_=log;
        allowed_=allowed;
        lifecycle_=lifecycle;
        image_=image;
        steam_=steam;
        return true;
    }
    static bool sites(const Byte* image,bool steam) noexcept {
        if(!image) return false;
        auto table=image+(steam?0x52ef7a0:0x52ec070);
        auto reader=image+(steam?0x2364fd0:0x2361620);
        auto reset=image+(steam?0x23645e0:0x2360c30);
        auto base=image+(steam?0x39b0:0);
        auto checked=[&](size_t rva,size_t length,uint64_t expected){
            Byte code[0x9f0];
            if(length>sizeof code || !unique_types::read(base+rva,code,length)) return false;
            uint64_t hash=14695981039346656037ULL;
            for(size_t i=0;i<length;++i) hash=(hash^code[i])*1099511628211ULL;
            return hash==expected;
        };
        if(!checked(0x23608a0,0x1eb,steam?0x37a8d7c2b79cc625ULL:0x3650d1c615cea812ULL) ||
           !checked(0x2360a90,0x34,steam?0xf52c689fe2ac8425ULL:0xeae6f4999fb23e22ULL) ||
           !checked(0x2360ad0,0x15a,steam?0x2dde5c6062cfad21ULL:0x19a72bda15b63c25ULL) ||
           !checked(0x2360c30,0x9f0,steam?0xac2140c3ca630121ULL:0x1462453691fa266aULL) ||
           !checked(0x2364510,0x46,steam?0x98114bc7260f860bULL:0xe389ade5a25646f0ULL) ||
           !checked(0x2364560,0x6e1,steam?0x1b29ace6badd818cULL:0x33c52e6f64bdf007ULL)) return false;
        const Byte* slots[9]{};
        auto resolver=image+(steam?0x2367e40:0x2364490);
        Byte a[20]{},b[18]{},jump[5]{};
        if(!unique_types::read(resolver,jump,sizeof jump) ||
           memcmp(jump,steam?"\xe9\xbb\xb8\x22\x16":"\xe9\xcb\xbe\x52\x05",sizeof jump)) return false;
        // Check virtual dispatch, both parent calls and consumption of RAX.
        return unique_types::read(table,slots,sizeof slots) && slots[0]==base+0x2360a90 && slots[1]==reader &&
            slots[3]==reset && slots[8]==base+0x2364510 &&
            unique_types::read(reader,a,16) &&
            !memcmp(a,"\x48\x89\x5c\x24\x10\x48\x89\x4c\x24\x08\x55\x56\x57\x41\x54\x41",16) &&
            unique_types::read(reader+0x2f,b,sizeof b) &&
            !memcmp(b,"\x48\x8b\x01\xff\x50\x18\x49\x8b\xce\xe8\x33\x2e\0\0\x48\x89\x45\x78",18) &&
            unique_types::read(reset+0x18,a,14) &&
            !memcmp(a,"\x48\x8b\xf9\xe8\x40\x38\0\0\x48\x8b\xe8\x48\x85\xc0",14);
    }
private:
    // The resolver may also be reached outside a Region load.
    static void observe(const Byte* property,const Byte* parent,const void* caller) noexcept {
        auto frame=active_;
        if(!frame || !frame->capture_) return;
        auto rows=parent?frame->pass_->find(parent):nullptr;
        if(parent && !rows) frame->valid_=false;
        if(!frame->seen_++) frame->parent_=std::move(rows);
        else if(frame->parent_!=rows) frame->valid_=false;
        frame->capture_->observe(property,parent,caller);
    }
public:
    // A companion failure leaves the native reader's result unchanged.
    // The caller reports the failure and may not reuse a previous generation.
    static Byte read(Trees::Pass* pass,Byte* property,Byte* reader,Reader original,bool& published) {
        auto error=GetLastError();
        published=false;
        TreeLoader frame(pass,property);
        if(pass && property && reader) {
            try { frame.capture_.emplace(*pass,property); }
            catch(const std::bad_alloc&) { frame.valid_=false; }
        }
        SetLastError(error);
        auto result=original(property,reader);
        error=GetLastError();
        if(result && frame.valid_ && frame.capture_ && frame.seen_==2 && (!allowed_ || allowed_())) {
            try {
                published=bool(frame.capture_->finish(true,pass->definitions(),reader,frame.parent_.get(),allowed_));
            } catch(const std::bad_alloc&) { published=false; }
        }
        SetLastError(error);
        return result;
    }
};
}
