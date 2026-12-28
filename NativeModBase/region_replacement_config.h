#pragma once
#include "region_replacements.h"
#include "region_reward_pass.h"
#include <atomic>
#include <memory>

namespace nmb::region::replacements {
// A property may retain its address and vector allocation across updates.
// Each native write must withdraw the previous revision before mutation.
// Writers for one object are serialized. Readers never dereference the
// property or its vector, even while the old storage is being destroyed.
class Configuration {
    friend class Owners;
public:
    using Ticket=RewardPass::Ticket;
    struct Identity {
        Ticket ticket;
        const void* owner;
        bool operator==(const Identity&) const = default;
    };
private:
    struct Version {
        Identity identity;
        std::shared_ptr<const Groups> groups;
    };
    using Lease=std::shared_ptr<const Version>;
    std::atomic<Lease> version_{};
    // Withdrawal while a child read is in flight must be observable
    // even though the destination has no published version yet.
    std::atomic<uint64_t> revision_{};

    bool publish(Identity identity,std::shared_ptr<const Groups> groups) {
        Lease empty;
        return version_.compare_exchange_strong(empty,
            std::make_shared<const Version>(Version{std::move(identity),std::move(groups)}));
    }
public:
    // Bound temporary copy storage by the completed source, never by
    // untrusted pointer differences in the native vector.
    std::optional<size_t> rowCount(Identity id) const noexcept {
        auto pin=version_.load();
        if (!pin || pin->identity!=id) return {};
        return pin->groups->rows_.size();
    }
    // Keep expanded parent rows alive through native reset and XML
    // callbacks. A retained view alone does not authorize publication.
    std::shared_ptr<const std::vector<Expanded>> inheritedRows(Identity id) const noexcept {
        auto pin=version_.load();
        if (!pin || pin->identity!=id) return {};
        return {pin,&pin->groups->rows_};
    }
    void withdraw() noexcept {
        ++revision_;
        version_.store({});
    }

    // Complete a present XML section. Bind to the exact loader ticket
    // which supplied the names, not a second catalog with equal strings.
    template<class Current>
    bool finish(Identity identity,RowCapture& capture,Current current,
                std::span<const Original> rows) noexcept {
        if (!identity.ticket || !identity.owner || version_.load()) return false;
        try {
            auto names=&identity.ticket->regions();
            if (current()!=names) return false;
            auto value=capture.finish(identity.owner,current,rows);
            if (!value) return false;
            auto groups=std::make_shared<const Groups>(std::move(*value));
            return current()==names && publish(std::move(identity),std::move(groups));
        } catch (...) {return false;}
    }

    enum class Section {Failed,Absent,Present};

    // The full XML reader resets from its parent before it tests for
    // GUIDRegionReplacements. A missing section keeps the reset result.
    // Pin the parent's extra columns even if a callback retires them.
    // The loader must keep both native properties stable during the read.
    template<class Current,class Native,class Result>
    bool readChild(Identity to,const Configuration& parent,const void* from,
                   std::span<const Original> source,const Original& fallback,
                   const Expanded& defaults,XmlColumns xml,Current current,
                   Native native,Result result) {
        auto pin=parent.version_.load();
        withdraw();
        const auto revision=revision_.load();
        auto valid=[&]{
            return pin && to.ticket && to.owner && from && from!=to.owner &&
                pin->identity==Identity{to.ticket,from} &&
                current()==&to.ticket->regions() && parent.version_.load()==pin &&
                revision_.load()==revision;
        };
        if (!valid() || !pin->groups->matches(source)) {
            native(nullptr);
            return false;
        }
        Inheritance inherited{fallback,defaults,source,pin->groups->rows_};
        RowCapture capture(to.owner,&to.ticket->regions(),inherited,xml);
        auto section=native(&capture);
        if (section==Section::Failed || !valid()) return false;
        std::span<const Original> rows=result();
        if (!valid() || !pin->groups->matches(source)) return false;
        if (section==Section::Absent)
            return copied(std::move(to),rows,parent,from,source);
        auto checked=[&]{return valid()?&to.ticket->regions():nullptr;};
        return finish(to,capture,checked,rows);
    }

    // Called after the engine's vector assignment. Both spans are live
    // only during the call. A clone shares immutable values, not lifetime.
    bool copied(Identity to,std::span<const Original> target,const Configuration& parent,
                const void* from,std::span<const Original> source) noexcept {
        if (!to.ticket || !to.owner || !from || from==to.owner || version_.load()) return false;
        auto prior=parent.version_.load();
        if (!prior || prior->identity!=Identity{to.ticket,from} ||
            !prior->groups->matches(source) || !prior->groups->matches(target)) return false;
        try {
            return prior==parent.version_.load() && publish(std::move(to),prior->groups);
        } catch (...) {return false;}
    }

    // The original pass always runs once. Only a confirmed rebuild or
    // parsed key permits additional writes. Writers serialize map access
    // and config changes. Reentrant invalidation stops further emissions,
    // but cannot roll back operations already performed by the engine.
    template<class Current,class Native,class Project,class Emit>
    bool derive(Current current,Native native,Project project,Emit emit) const {
        auto pin=version_.load();
        auto valid=[&]{return pin && current()==pin->identity && pin==version_.load();};
        bool active=valid();
        if (!native() || !active || !valid()) return false;
        project(*pin->groups,[&](auto... args) {
            active=active && valid();
            if (!active) return;
            // A multi-step writer must recheck this exact publication
            // before consuming a pointer returned by the first call.
            if constexpr (requires { emit(args...,valid); }) active=emit(args...,valid);
            else active=emit(args...);
        });
        return active && valid();
    }

    // Resolve the session inside the pin. A callback can replace the
    // configuration even when the owner and the ticket stay identical.
    template<class Current,class Resolve>
    std::optional<uint32_t> selectSession(Current current,uint32_t guid,Resolve resolve) const {
        auto pin=version_.load();
        if (!pin || current()!=pin->identity) return std::nullopt;
        std::optional<uint16_t> ordinal=resolve();
        auto result=ordinal?pin->groups->select(guid,*ordinal):guid;
        if (current()!=pin->identity || pin!=version_.load()) return std::nullopt;
        return result;
    }
    template<class Current>
    std::optional<uint32_t> select(Current current,uint32_t guid,uint16_t ordinal) const {
        return selectSession(current,guid,[&]{return ordinal;});
    }
};

// B24640 / B27FE0 has two distinct fallbacks. A missing manager leaves
// the input alone. A missing asset or 2BF property selects Moderate.
struct SessionOrdinal {
    void* (*manager)();
    uint32_t (*regionGuid)(void*);
    void* registry;
    const unsigned char* (*property)(void*);
    template<class Valid>
    std::optional<uint16_t> checked(Valid valid) const {
        auto context=manager();
        if (!valid()) return std::nullopt;
        if (!context) return std::nullopt;
        auto guid=regionGuid(context);
        if (!valid() || !registry) return std::nullopt;
        using Lookup=void*(*)(void*,uint32_t);
        const unsigned char* table{};
        memcpy(&table,registry,sizeof table);
        Lookup lookup{};
        memcpy(&lookup,table+0x18,sizeof lookup);
        auto asset=lookup(registry,guid);
        if (!valid()) return std::nullopt;
        auto region=asset?property(asset):nullptr;
        if (!valid()) return std::nullopt;
        uint16_t ordinal=1;
        if (region) memcpy(&ordinal,region+0x18,sizeof ordinal);
        return ordinal;
    }
    std::optional<uint16_t> operator()() const {return checked([]{return true;});}
};
}
