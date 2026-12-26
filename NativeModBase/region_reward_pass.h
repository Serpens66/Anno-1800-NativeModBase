#pragma once
#include "region_reward_catalog.h"
#include <utility>
#include <atomic>

namespace nmb::region {
// Samples are supplied by the owning cache hooks. These are identities,
// not pointers for the consumer to dereference.
class RewardPass final {
    using Byte=unsigned char;
public:
    struct Sample {
        const void *cache,*owner,*worker,*registry,*local;
        uint32_t issued,done;
    };
    using Ticket=std::shared_ptr<RewardCatalog>;
    // Optional companion for a second family built by the same XML jobs.
    // Never use a cache or registry address alone as a generation number.
    class Access final {
        friend class RewardPass;
        enum class State {Loading,Ready,Retired};
        std::atomic<State> state_{State::Loading};
        Access()=default;
    public:
        bool writing() const noexcept;
        bool published() const noexcept;
    };
    using Companion=std::shared_ptr<const Access>;
    struct Job {
        const void *address,*worker,*buffer,*argument;
        unsigned kind;
        bool operator==(const Job&) const=default;
    };
private:
    std::mutex mutex_;
    const bool steam_;
    Ticket current_;
    Byte* image_{};
    std::shared_ptr<Access> access_;
    RewardCatalog::Lease ready_;
    const void *cache_{},*worker_{},*registry_{};
    unsigned afterWait_{};
    size_t pending_{};
    uint32_t issuedAtStart_{},loads_{},dispatched_{};
    std::unordered_map<const void*,Job> queued_;
    bool first_{},second_{},joined_{};
    const void* observed_{};
    // An old property can outlive publication of the next registry.
    // Keep its ticket until destructor entry, before native address reuse.
    struct Owner {Ticket ticket;size_t busy;};
    std::unordered_map<const Byte*,Owner> owners_;

    bool same(const Sample& s) const noexcept {
        return s.cache==cache_ && s.owner==cache_ && s.worker==worker_;
    }
    void clear() noexcept {
        if (access_) access_->state_.store(Access::State::Retired);
        access_.reset();
        image_=nullptr;
        current_.reset();
        ready_.reset();
        cache_=worker_=registry_=nullptr;
        afterWait_=0;
        pending_=0;
        issuedAtStart_=loads_=dispatched_=0;
        queued_.clear();
        first_=second_=joined_=false;
        observed_=nullptr;
    }
public:
    explicit RewardPass(bool steam):steam_(steam) {}
    ~RewardPass() {clear();}

    // Bind before the starter can enqueue even the first worker.
    Companion bind(const Ticket& ticket,Byte* image,bool steam) {
        std::lock_guard lock(mutex_);
        if (!ticket || ticket!=current_ || image!=image_ || steam!=steam_ ||
            access_ || registry_ || observed_ || dispatched_ || !queued_.empty()) return {};
        return access_=std::shared_ptr<Access>(new Access);
    }

    // Before calling the starter, stop lending previous rows even if the
    // same worker, registry and property addresses will be reused.
    Ticket start(Byte* image,const RegionTable& names,unsigned caller,const Sample& s) {
        std::lock_guard lock(mutex_);
        clear();
        if (!image || !s.cache || s.cache!=s.owner || !s.worker ||
            s.registry || s.local || s.issued || s.done) return {};
        if (caller==(steam_?0xe139cu:0xe0424u)) afterWait_=steam_?0xe14cdu:0xe0555u;
        else if (caller==(steam_?0xa67f04u:0xa645b4u)) afterWait_=steam_?0xa67f0cu:0xa645bcu;
        else return {};
        image_=image;
        cache_=s.cache;
        worker_=s.worker;
        return current_=std::make_shared<RewardCatalog>(image,steam_,names);
    }
    bool started(const Ticket& ticket,const Sample& s) {
        std::lock_guard lock(mutex_);
        if (!ticket || ticket!=current_ || registry_) return false;
        // The starter increments +48 before dispatch. The worker may
        // already have completed by return, so +4C need not be zero.
        if (!same(s) || !s.registry || s.registry!=s.local ||
            (observed_ && observed_!=s.registry) || !s.issued || s.issued>INT32_MAX || s.done>s.issued) {
            clear();
            return false;
        }
        issuedAtStart_=s.issued;
        registry_=s.registry;
        return true;
    }
    // The finalizer also runs during teardown. Only the wait caller
    // provides the positive counter pair before both values are reset.
    bool join(const Ticket& ticket,unsigned caller,const Sample& s) {
        std::lock_guard lock(mutex_);
        if (!ticket || ticket!=current_ || joined_) return false;
        if (caller!=(steam_?0x203b88eu:0x2037edeu) || !same(s) || !registry_ ||
            registry_!=s.registry || registry_!=s.local || pending_ || !first_ || !second_ ||
            s.issued<issuedAtStart_ || s.issued!=s.done || s.issued!=loads_ || dispatched_!=loads_ || !queued_.empty()) {
            clear();
            return false;
        }
        joined_=true;
        return true;
    }
    // A direct builder invocation is not a new wait completion.
    bool finish(const Ticket& ticket,unsigned caller,const Sample& s) {
        std::lock_guard lock(mutex_);
        if (!ticket || ticket!=current_ || ready_ || !joined_ || pending_ || caller!=afterWait_) return false;
        if (!same(s) || !registry_ || s.registry!=registry_ || s.local!=registry_ || s.issued || s.done)
            return false;
        ready_=ticket->finish();
        if (access_ && ready_) access_->state_.store(Access::State::Ready);
        return bool(ready_);
    }
    // The scheduler already owns a native job and its buffer before
    // inserting the (kind, argument) key. Never infer the producer from
    // a registry address at dispatch, which may occur on another thread.
    bool enqueue(const Ticket& producer,const Job& job) {
        std::lock_guard lock(mutex_);
        if (!producer || producer!=current_) return false;
        try {
            if (!joined_ && job.address && job.worker==worker_ && job.buffer && job.argument &&
                job.kind<=2 && queued_.emplace(job.address,job).second) return true;
        } catch (const std::bad_alloc&) {}
        clear();
        return false;
    }
    class Load;
    class Operation;
    class Dispatch final {
        friend class Load;
        friend class Operation;
        friend class Access;
        RewardPass& pass_;
        Dispatch* previous_;
        Ticket ticket_;
        unsigned kind_;
        uint32_t serial_{};
        bool consumed_{};
        inline static thread_local Dispatch* top_{};
    public:
        Dispatch(RewardPass& pass,const Job& job):pass_(pass),previous_(top_),kind_(job.kind) {
            std::lock_guard lock(pass_.mutex_);
            top_=this;
            auto node=pass_.queued_.extract(job.address);
            if (!node || node.mapped()!=job || pass_.joined_ || pass_.dispatched_==INT32_MAX) {
                pass_.clear();
                return;
            }
            ticket_=pass_.current_;
            serial_=++pass_.dispatched_;
        }
        Dispatch(const Dispatch&)=delete;
        ~Dispatch() {top_=previous_;}
        static Ticket producer(RewardPass& pass) {
            return top_ && &top_->pass_==&pass?top_->ticket_:Ticket{};
        }
    };
    // Each observed worker passes its registry directly to a synchronous
    // loader. Keep that invocation's identity across nested XML and clone
    // callbacks even when a reload replaces all three global identities.
    class Load final {
        friend class Operation;
        friend class Access;
        Companion access_;
        Dispatch* dispatch_{};
        bool returned_{};
        RewardPass& pass_;
        Load* previous_;
        Ticket ticket_;
        const void* registry_;
        bool accepted_{},success_{};
        unsigned site_{};
        inline static thread_local Load* top_{};
    public:
        Load(RewardPass& pass,unsigned caller,const void* registry)
            :pass_(pass),previous_(top_),registry_(registry) {
            std::lock_guard lock(pass_.mutex_);
            auto* dispatch=Dispatch::top_;
            if (dispatch && &dispatch->pass_==&pass_) ticket_=dispatch->ticket_;
            const unsigned delta=pass_.steam_?0x39b0u:0u;
            site_=caller-delta;
            constexpr unsigned sites[]{0x20448e0u,0x2044b7au,0x2044ea5u};
            accepted_=ticket_ && ticket_==pass_.current_ && registry && !pass_.ready_ && !pass_.joined_ &&
                (!pass_.registry_ || registry==pass_.registry_) &&
                (!pass_.observed_ || registry==pass_.observed_) &&
                dispatch->kind_<3 && site_==sites[dispatch->kind_] && !std::exchange(dispatch->consumed_,true);
            if (!accepted_ && (!ticket_ || ticket_==pass_.current_)) pass_.clear();
            if (accepted_) {
                access_=pass_.access_;
                dispatch_=dispatch;
                pass_.observed_=registry;
                ++pass_.pending_;
            }
            top_=this;
        }
        Load(const Load&)=delete;
        void returned(bool ok) noexcept {returned_=true;success_=ok;}
        ~Load() {
            top_=previous_;
            if (!accepted_) return;
            std::lock_guard lock(pass_.mutex_);
            if (ticket_!=pass_.current_) return;
            --pass_.pending_;
            // Job kinds 1 and 3 share the second loader. Reject a repeat
            // until the alternate job's completion contract is established.
            if (!success_ || pass_.loads_==INT32_MAX ||
                (site_==0x20448e0u && std::exchange(pass_.first_,true)) ||
                (site_==0x2044b7au && std::exchange(pass_.second_,true))) {
                pass_.clear();
                return;
            }
            ++pass_.loads_;
        }
    };
    class Operation final {
        RewardPass& pass_;
        Ticket ticket_;
        const Byte* property_;
        uint32_t serial_{};
        bool copy_,complete_{};
    public:
        // Claim the read before entering Vanilla. A clone must already
        // have a known source and inherits its pass, never the latest one.
        Operation(RewardPass& pass,const void* registry,const Byte* property,bool copy=false)
            :pass_(pass),property_(property),copy_(copy) {
            std::lock_guard lock(pass_.mutex_);
            if (!property || !pass_.current_) return;
            auto* frame=Load::top_;
            if (frame && &frame->pass_==&pass_ && frame->ticket_!=pass_.current_) return;
            if (!frame || &frame->pass_!=&pass_ || !frame->accepted_ || frame->registry_!=registry ||
                frame->returned_ || frame->dispatch_!=Dispatch::top_) {
                pass_.clear();
                return;
            }
            auto& map=pass_.owners_;
            auto it=map.find(property);
            if (it!=map.end() && it->second.ticket!=pass_.current_) return;
            if (pass_.ready_ || !registry || (pass_.registry_ && registry!=pass_.registry_) ||
                (pass_.observed_ && registry!=pass_.observed_) || (copy && it==map.end())) {
                pass_.clear();
                return;
            }
            try {
                if (it==map.end()) map.emplace(property,Owner{pass_.current_,1});
                else ++it->second.busy;
            } catch (const std::bad_alloc&) {
                pass_.clear();
                return;
            }
            pass_.observed_=registry;
            serial_=frame->dispatch_->serial_;
            ticket_=pass_.current_;
            ++pass_.pending_;
        }
        Operation(const Operation&)=delete;
        ~Operation() {
            if (!complete_) complete(false);
        }
        const Ticket& ticket() const noexcept {return ticket_;}
        bool complete(bool success,const Byte* target=nullptr) {
            if (complete_) return false;
            complete_=true;
            std::lock_guard lock(pass_.mutex_);
            if (!ticket_ || ticket_!=pass_.current_) return false;
            --pass_.pending_;
            auto& map=pass_.owners_;
            auto it=map.find(property_);
            if (it==map.end() || it->second.ticket!=ticket_ || !it->second.busy) {
                pass_.clear();
                return false;
            }
            --it->second.busy;
            // An operation cannot span two synchronous loader calls.
            // A reused stack address is not proof of dispatch identity.
            auto* frame=Load::top_;
            if (success && frame && frame->ticket_==ticket_ && frame->accepted_ && !frame->returned_ &&
                frame->dispatch_==Dispatch::top_ && frame->dispatch_->serial_==serial_ &&
                ticket_->populated(copy_?target:property_)) {
                if (!copy_) return true;
                try {
                    if (target && target!=property_ && map.emplace(target,Owner{ticket_,0}).second) return true;
                } catch (const std::bad_alloc&) {}
            }
            pass_.clear();
            return false;
        }
    };
    // Resolve ownership before the native destructor can recycle this
    // address. A delayed notification must supply its original ticket.
    Ticket release(const Byte* property,const Ticket* expected=nullptr) {
        std::lock_guard lock(mutex_);
        auto it=owners_.find(property);
        if (it==owners_.end() || (expected && it->second.ticket!=*expected)) return {};
        auto entry=owners_.extract(it);
        auto ticket=std::move(entry.mapped().ticket);
        if (ticket==current_) {
            if (ready_ || entry.mapped().busy) clear();
            else ticket->retire(property);
        }
        return ticket;
    }
    // Capture at dispatch, never rediscover a ticket on late completion.
    Ticket capture() {
        std::lock_guard lock(mutex_);
        return current_;
    }
    RewardCatalog::Lease pin(const Ticket& ticket,const Sample& s) {
        std::lock_guard lock(mutex_);
        // On reload the worker drops its registry before the global
        // cell changes. The old global address alone can still match.
        if (!ticket || ticket!=current_ || !ready_ || !same(s) || s.issued || s.done ||
            s.registry!=registry_ || s.local!=registry_) return {};
        return ready_;
    }
};

inline bool RewardPass::Access::writing() const noexcept {
    auto* frame=Load::top_;
    return frame && frame->access_.get()==this && !frame->returned_ &&
           Dispatch::top_==frame->dispatch_ && state_.load()==State::Loading;
}
inline bool RewardPass::Access::published() const noexcept {
    // A delayed callback from the previous load must not see its successor.
    return !Load::top_ && !Dispatch::top_ && state_.load()==State::Ready;
}
}
