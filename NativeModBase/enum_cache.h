#pragma once
#include "enum_sources.h"
#include "item_allocation_text_hooks.h"

namespace nmb::enum_sources {
// Bridge for XML cache passes. The native starter must not
// enqueue a worker until both catalogs have acquired the same ticket.
// Own one instance per cache, inside the lifetime of the staged text hooks.
class SelectedCache final {
    using Owner=region::RewardPass;
    item_allocation::TextHooks& hooks_;
    std::mutex mutex_;
    Owner owner_;
    Owner::Ticket ticket_;
    std::shared_ptr<item_allocation::ColumnPass> columns_;

    void reset() {
        owner_.retire(ticket_);
        ticket_.reset();
        if (columns_) hooks_.withdraw(std::move(columns_));
        else hooks_.releaseStock(this);
    }
public:
    explicit SelectedCache(item_allocation::TextHooks& hooks)
        : hooks_(hooks),owner_(hooks.isSteam()) {}
    ~SelectedCache() { reset(); }
    Owner& worker() noexcept { return owner_; }
    bool matches(const Byte* imageBase,bool isSteam) const noexcept {
        return hooks_.image()==imageBase && hooks_.isSteam()==isSteam;
    }
    bool activate(bool publishReaders,bool expandAllocations=false) noexcept {
        // The allocation group installs its icon and reward projections first.
        return publishReaders?hooks_.publish(expandAllocations):hooks_.ready();
    }

    Owner::Ticket start(unsigned caller,const Owner::Sample& sample) {
        std::lock_guard lock(mutex_);
        reset();
        const auto receipt=pass.published();
        auto selected=publishedCatalog();
        // Only a fixed Region catalog can serve the pre-selection pass.
        if (caller!=(hooks_.isSteam()?0xa67f04u:0xa645b4u) &&
            (caller!=(hooks_.isSteam()?0xe139cu:0xe0424u) || !selected ||
             !selected->fixed || !selected->regions.isFixed())) return {};
        if (!selected || !selectionActive(receipt) || !hooks_.ready() ||
            !installed || installed->base!=hooks_.image() ||
            (installed->l.registry==unique_types::steamLayout.registry)!=hooks_.isSteam()) return {};
        auto ticket=owner_.start(installed->base,selected->regions,caller,sample,{receipt,selectionActive});
        if (!ticket) return {};
        ticket_=ticket;
        if (selected->items) columns_=hooks_.beginBound(selected->items,owner_,ticket);
        // A Region or tree source can be the only family using the XML workers.
        const bool bound=selected->items ? bool(columns_) :
            (((!selected->regions.count && !selected->trees) || owner_.bind(ticket,installed->base,hooks_.isSteam())) && hooks_.reserveStock(this));
        if (!bound || !selectionActive(receipt) || publishedCatalog()!=selected) {
            reset();
            return {};
        }
        return ticket;
    }
};
}
