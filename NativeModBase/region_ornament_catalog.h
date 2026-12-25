#pragma once
#include "region_ornament_xml.h"
#include <mutex>
#include <unordered_map>

namespace nmb::region::children {
// One catalog per asset load and registration generation. The game must
// keep each source alive until its copy finishes. A missing source never
// means "use defaults". Only the generated default initializer passes null.
class OrnamentCatalog {
    struct Rows {
        std::array<std::unique_ptr<OrnamentRow>,24> extra;
    };
    using Snapshot=std::shared_ptr<const Rows>;
    struct Entry {
        Snapshot rows;
        uint64_t ticket;
    };
    Byte* image_;
    bool steam_;
    const RegionTable names_;
    mutable std::mutex mutex_;
    std::unordered_map<const Byte*,Entry> entries_;
    uint64_t ticket_{};
    bool closed_{};

    Snapshot find(const Byte* address) const {
        auto it=entries_.find(address);
        return it==entries_.end()?nullptr:it->second.rows;
    }
public:
    OrnamentCatalog(Byte* image,bool isSteam,const RegionTable& names)
        :image_(image),steam_(isSteam),names_(names) {}

    // Called for whole LookAndFeel assignments, even without Ornaments.
    // Entire immutable rows are shared until an XML override is decoded.
    bool assign(const Byte* target,const Byte* source) {
        if (!target) return false;
        std::lock_guard lock(mutex_);
        if (closed_) return false;
        auto inherited=find(source);
        entries_.insert_or_assign(target,Entry{inherited,++ticket_});
        return bool(inherited);
    }

    bool decode(const Byte* target,const Byte* source,Byte* reader) {
        if (!target) return false;
        Snapshot inherited;
        uint64_t ticket;
        {
            std::lock_guard lock(mutex_);
            if (closed_) return false;
            if (source) inherited=find(source);
            ticket=++ticket_;
            entries_.insert_or_assign(target,Entry{{},ticket});
        }
        if ((source && !inherited) || !reader || !reader[0x91] ||
            !names_.count || names_.count>names_.rows.size()) return false;
        // The original XML reader can allocate and call game code. Never
        // hold the catalog mutex across it or expose a partially parsed set.
        auto rows=std::make_shared<Rows>();
        for (uint16_t i=0;i<names_.count;++i) {
            auto& row=rows->extra[i];
            row=OrnamentRow::parse(image_,steam_,reader,names_,uint16_t(i+8),
                inherited?inherited->extra[i].get():nullptr);
            if (!row || !row->retain()) return false;
        }
        std::lock_guard lock(mutex_);
        auto it=entries_.find(target);
        if (it==entries_.end() || it->second.ticket!=ticket) return false;
        it->second.rows=std::move(rows);
        return true;
    }

    void retire(const Byte* address) {
        std::lock_guard lock(mutex_);
        entries_.erase(address);
    }

    // Close before handing the addresses to a new asset generation.
    // Already pinned readers finish on their own storage. A decoder
    // currently outside the lock loses its ticket when the map drains.
    void close() {
        decltype(entries_) old;
        {
            std::lock_guard lock(mutex_);
            closed_=true;
            old.swap(entries_);
        }
    }

    // Aliasing shared_ptr pins the complete set through native selection.
    std::shared_ptr<const OrnamentRow> get(const Byte* address,uint16_t ordinal) const {
        if (ordinal<8 || ordinal>=32 || ordinal-8u>=names_.count) return {};
        std::lock_guard lock(mutex_);
        auto rows=find(address);
        if (!rows) return {};
        return {rows,rows->extra[ordinal-8].get()};
    }
};
}
