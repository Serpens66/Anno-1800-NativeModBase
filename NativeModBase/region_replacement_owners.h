#pragma once
#include "region_replacement_config.h"
#include <mutex>
#include <unordered_map>

namespace nmb::region::replacements {
// A pointer identifies storage, not a particular native lifetime. A write
// gets a fresh slot before the engine runs. Only that slot may complete it.
class Owners {
    using Identity=Configuration::Identity;
    struct Slot {
    private:
        friend class Owners;
        Identity id;
        Configuration data;
    public:
        // Each attempt starts with an empty, nonassignable capture.
        // The published view below never aliases this mutable object.
        Configuration draft;
        explicit Slot(Identity value):id(std::move(value)) {}
    };
public:
    using Write=std::shared_ptr<Slot>;
    struct Sample {
        Identity id;
        const void* registry{};
        const void* companion{};
        bool operator==(const Sample&) const=default;
    };
private:
    struct Selection {
        Sample sample;
        std::shared_ptr<const Slot> slot;
    };
    using Pin=std::shared_ptr<const Selection>;
    std::mutex mutex_;
    std::unordered_map<const void*,Write> entries_;
    std::atomic<Pin> active_{};
    uint64_t revision_{};
    size_t publishing_{};

    void eraseLocked(const void* owner) noexcept {
        auto it=entries_.find(owner);
        if (it==entries_.end()) return;
        ++revision_;
        auto selected=active_.load();
        if (selected && selected->slot==it->second) active_.store({});
        it->second->draft.withdraw();
        it->second->data.withdraw();
        entries_.erase(it);
    }
    template<class Current>
    Identity confirm(const Pin& pin,Current& current) const {
        if (pin && current()==pin->sample && active_.load()==pin) return pin->sample.id;
        return {};
    }
public:
    // Called before reset, storage reuse and destructor entry. No native
    // callbacks run under the directory lock.
    void erase(const void* owner) noexcept {
        std::lock_guard lock(mutex_);
        eraseLocked(owner);
    }
    Write begin(Identity id) noexcept {
        if (!id.owner) return {};
        std::lock_guard lock(mutex_);
        eraseLocked(id.owner);
        if (!id.ticket) return {};
        try {
            auto slot=std::make_shared<Slot>(id);
            entries_.emplace(id.owner,slot);
            ++revision_;
            return slot;
        } catch (...) {return {};}
    }

    bool pending(const Write& write,Identity id) noexcept {
        if (!write || write->id!=id) return false;
        std::lock_guard lock(mutex_);
        auto it=entries_.find(id.owner);
        return it!=entries_.end() && it->second==write && !write->data.version_.load();
    }

    // Freeze a completed XML read or clone. Never expose the mutable
    // scratch Configuration to readers. The native prefix must still match.
    bool complete(const Write& write,std::span<const Original> rows,
                  const std::shared_ptr<const Configuration>& source={}) noexcept {
        if (!write) return false;
        auto& value=write->draft;
        auto version=value.version_.load();
        if (!version || version->identity!=write->id || !version->groups->matches(rows)) return false;
        std::lock_guard lock(mutex_);
        auto it=entries_.find(write->id.owner);
        if (it==entries_.end() || it->second!=write || version!=value.version_.load()) return false;
        // Parent withdrawal and child publication must have a single
        // order, even when the parent address and native rows are reused.
        if (source) {
            auto prior=source->version_.load();
            if (!prior || prior->identity.ticket!=write->id.ticket) return false;
            auto origin=entries_.find(prior->identity.owner);
            if (origin==entries_.end() || &origin->second->data!=source.get()) return false;
        }
        Configuration::Lease empty;
        if (!write->data.version_.compare_exchange_strong(empty,version)) return false;
        value.withdraw();
        ++revision_;
        return true;
    }

    // A worker can inherit from a completed property before publication.
    std::shared_ptr<const Configuration> find(const Identity& id) {
        std::lock_guard lock(mutex_);
        auto it=entries_.find(id.owner);
        if (it==entries_.end() || it->second->id!=id || !it->second->data.version_.load()) return {};
        return {it->second,&it->second->data};
    }

    // The global publisher writes 1FC before looking up 1FE. Invalidate
    // immediately and require an uninterrupted publication on one registry.
    template<class Current,class Native>
    bool publish(Current current,Native native) {
        uint64_t start;
        bool exclusive;
        {
            std::lock_guard lock(mutex_);
            active_.store({});
            start=++revision_;
            exclusive=++publishing_==1;
        }
        struct Exit {
            Owners& self;
            ~Exit(){std::lock_guard lock(self.mutex_);--self.publishing_;}
        } exit{*this};
        auto before=current();
        native();
        auto after=current();
        if (!exclusive || !after.id.ticket || !after.id.owner || !after.registry || !after.companion ||
            before.id.ticket!=after.id.ticket || before.registry!=after.registry ||
            current()!=after) return false;
        std::lock_guard lock(mutex_);
        if (publishing_!=1 || revision_!=start) return false;
        auto it=entries_.find(after.id.owner);
        if (it==entries_.end() || it->second->id!=after.id || !it->second->data.version_.load()) return false;
        try {
            active_.store(std::make_shared<const Selection>(Selection{after,it->second}));
            return true;
        } catch (...) {return false;}
    }

    bool published() const noexcept {return bool(active_.load());}
    template<class Current,class Resolve>
    std::optional<uint32_t> selectSession(Current current,uint32_t guid,Resolve resolve) const {
        auto pin=active_.load();
        if (!pin) return std::nullopt;
        return pin->slot->data.selectSession([&]{return confirm(pin,current);},guid,resolve);
    }
    template<class Current>
    std::optional<uint32_t> select(Current current,uint32_t guid,uint16_t ordinal) const {
        return selectSession(current,guid,[&]{return ordinal;});
    }
    template<class Current,class Native,class Project,class Emit>
    bool derive(Current current,Native native,Project project,Emit emit) const {
        auto pin=active_.load();
        if (!pin) {native();return false;}
        return pin->slot->data.derive([&]{return confirm(pin,current);},native,project,emit);
    }
};
}
