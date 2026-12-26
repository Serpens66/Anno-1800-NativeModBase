#pragma once
#include "region_names.h"
#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <unordered_map>
#include <vector>
#include <utility>

namespace nmb::region::replacements {
using Original=std::array<uint32_t,8>;
using Expanded=std::array<uint32_t,32>;
static_assert(sizeof(Original)==0x20);

// Valid only during one parent-to-child read. The original resolver
// passes a pointer into the parent vector or the separate default row.
// Identical native rows can have entirely different extra columns.
struct Inheritance {
    const Original& fallback;
    const Expanded& expandedFallback;
    std::span<const Original> original;
    std::span<const Expanded> expanded;

    const Expanded* resolve(const Original* selected) const noexcept {
        if (!selected || original.size()!=expanded.size()) return nullptr;
        const auto first=reinterpret_cast<uintptr_t>(original.data());
        const auto offset=reinterpret_cast<uintptr_t>(selected)-first;
        if (offset<original.size_bytes()) {
            if (selected==&fallback || offset%sizeof(Original)) return nullptr;
            return &expanded[offset/sizeof(Original)];
        }
        return selected==&fallback?&expandedFallback:nullptr;
    }
};

// Observe one completed native row at the generated GUIDGroup reader.
// The parent is the exact expanded counterpart of its third argument.
// A null argument marks the default refresh, seeded from AssetGUID.
struct XmlColumns {
    unsigned char (*enter)(void*,const char*,uint32_t);
    unsigned char (*number)(void*,const char*,uint32_t*);
    bool (*copyDefault)(const Original*,Original&) noexcept{};

    static bool leave(unsigned char* reader) {
        // The native XML push may have grown the stack. Pop its current
        // top, never a pointer retained from before the call.
        unsigned char *top{},*first{};
        memcpy(&first,reader+8,sizeof first);
        memcpy(&top,reader+0x10,sizeof top);
        if (first==top) return false;
        top-=sizeof(void*);
        memcpy(reader+0x20,top,sizeof(void*));
        memcpy(reader+0x10,&top,sizeof top);
        return true;
    }

    std::optional<Expanded> read(const RegionTable& names,unsigned char* reader,
                                 const Original& native,const Original* source,
                                 const Inheritance* inheritance,uint32_t scalar) const {
        const auto* parent=inheritance?inheritance->resolve(source):nullptr;
        if (!reader || !reader[0x91] || !enter || !number || names.count>names.rows.size() ||
            bool(source)!=bool(inheritance) || (source && !parent)) return std::nullopt;
        // Resolve by native address first. Only the shared fallback can
        // change outside the synchronous parent/child property lifetime.
        Original stable{};
        if (source && source==&inheritance->fallback && copyDefault) {
            if (!copyDefault(source,stable)) return std::nullopt;
            source=&stable;
        }
        Expanded row{};
        for (size_t j=0;j<8;++j) {
            if (source && (*source)[j]!=(*parent)[j]) return std::nullopt;
            row[j]=native[j];
        }
        for (size_t j=8+names.count;j<row.size();++j)
            if (parent && (*parent)[j]) return std::nullopt;
        const bool group=enter(reader,"GUIDGroup",0)!=0;
        // Only the two generated call sites seed the target beforehand.
        // Without GUIDGroup the game does not touch it at all.
        if (!group)
            for (size_t j=0;j<8;++j)
                if (native[j]!=(source?(*source)[j]:scalar)) return std::nullopt;
        for (size_t j=0;j<names.count;++j) {
            auto& cell=row[8+j];
            cell=parent?(*parent)[8+j]:scalar;
            if (group && enter(reader,names.rows[j].name,0)) {
                number(reader,"AssetGUID",&cell);
                if (!leave(reader)) return std::nullopt;
            }
        }
        if (group && !leave(reader)) return std::nullopt;
        return row;
    }
};

// A complete, already inherited GUIDGroup set for one configuration pass.
// No references to the original vector survive construction.
class Groups {
    friend class Configuration;
    uint32_t enabled_{};
    std::vector<Expanded> rows_;
    std::unordered_map<uint32_t,size_t> index_;
    Groups()=default;
public:
    static std::optional<Groups> make(std::span<const Original> original,
                                      std::span<const Expanded> expanded,uint32_t enabled) {
        if (original.size()!=expanded.size() || (enabled&255)!=255) return std::nullopt;
        Groups copy;
        copy.enabled_=enabled;
        for (size_t i=0;i<original.size();++i) {
            for (size_t j=0;j<8;++j)
                if (original[i][j]!=expanded[i][j]) return std::nullopt;
            for (size_t j=8;j<32;++j)
                if (expanded[i][j] && !(enabled&(uint32_t{1}<<j))) return std::nullopt;
            copy.rows_.push_back(expanded[i]);
        }
        // Search all original cells first. Adding an extra cell to a
        // preceding row must never redirect an existing source GUID.
        for (unsigned first:{0u,8u}) {
            for (size_t i=0;i<copy.rows_.size();++i)
                for (unsigned j=first;j<(first?32u:8u);++j)
                    if (auto id=copy.rows_[i][j]) copy.index_.try_emplace(id,i);
        }
        return copy;
    }
    // A copy must match every native row in order. Never use this
    // comparison to infer a parent, since extra columns may differ.
    bool matches(std::span<const Original> rows) const noexcept {
        if (rows.size()!=rows_.size()) return false;
        for (size_t i=0;i<rows.size();++i)
            if (memcmp(rows[i].data(),rows_[i].data(),sizeof(Original))) return false;
        return true;
    }
    // The derived map groups every nonzero cell under Moderate.
    // It does not use the first-match index. Preserve native insertions
    // and append extra memberships only after a completed native pass.
    template<class Emit> void memberships(bool extra,Emit emit) const {
        for (const auto& row:rows_) {
            if (!row[1]) continue;
            for (size_t j=extra?8:0;j<(extra?32:8);++j)
                if (row[j]) emit(row[1],row[j]);
        }
    }
    // A numeric text binding fans out in ordinal order. Equal destinations
    // are intentionally not deduplicated. A zero cell means no operation.
    template<class Emit> void textTargets(uint32_t source,bool afterOriginal,Emit emit) const {
        auto match=index_.find(source);
        if (!source || match==index_.end()) return;
        const auto& row=rows_[match->second];
        // An extra-only source has not populated even the first eight
        // destinations in the original loop.
        size_t first=0;
        if (afterOriginal)
            for (size_t j=0;j<8;++j)
                if (row[j]==source) first=8;
        for (size_t j=first;j<row.size();++j) {
            const auto dest=row[j];
            if (dest && dest!=source) emit(dest);
        }
    }
    uint32_t select(uint32_t guid,uint16_t ordinal) const noexcept {
        if (!guid) return 0;
        const auto row=index_.find(guid);
        if (row==index_.end()) return guid;
        if (ordinal>=32 || !(enabled_&(uint32_t{1}<<ordinal))) return 0;
        // A missing group preserves the input. A zero destination in
        // the first matching group is itself the result.
        return rows_[row->second][ordinal];
    }
};

// One present GUIDRegionReplacements element, after the native clear.
// The parent and its default must remain alive through this read. Never
// retain a destination pointer across insertions into the native vector.
class RowCapture {
    const void* const owner_;
    const RegionTable* names_;
    const Inheritance parent_;
    const XmlColumns xml_;
    std::vector<Expanded> rows_;
    enum class State {Ready,Reading,Closed};
    State state_;
    bool close() noexcept {state_=State::Closed;return false;}
public:
    RowCapture(const void* owner,const RegionTable* names,Inheritance parent,XmlColumns xml)
        :owner_(owner),names_(names),parent_(parent),xml_(xml),
         state_(owner && names && names->count && names->count<=names->rows.size()?State::Ready:State::Closed) {}
    RowCapture(const RowCapture&)=delete;
    bool belongsTo(const void* owner,const RegionTable* names,const void* fallback,
                   const Expanded& defaults) const noexcept {
        return owner_==owner && names_==names && state_==State::Ready && rows_.empty() &&
               &parent_.fallback==fallback && parent_.expandedFallback==defaults;
    }
    void discard() noexcept {close();}

    template<class Current>
    bool append(Current current,unsigned char* reader,std::span<const Original> destination,
                const Original* target,const Original* source) noexcept {
        if (state_!=State::Ready || destination.size()!=rows_.size()+1 ||
            &destination.back()!=target || !source) return close();
        // Reject the whole capture if a callback reenters it, even when
        // the native destination still has the expected length.
        state_=State::Reading;
        try {
            if (current()!=names_ || state_!=State::Reading) return close();
            auto row=xml_.read(*names_,reader,*target,source,&parent_,0);
            if (!row || current()!=names_ || state_!=State::Reading) return close();
            rows_.push_back(*row);
            if (current()!=names_ || state_!=State::Reading) return close();
            state_=State::Ready;
            return true;
        } catch (...) {return close();}
    }
    // A changed prefix, omitted callback or lost XML pass rejects the
    // complete result. Groups owns the finished rows independently.
    template<class Current>
    std::optional<Groups> finish(const void* owner,Current current,std::span<const Original> destination) noexcept {
        if (std::exchange(state_,State::Closed)!=State::Ready || owner!=owner_) return std::nullopt;
        try {
            if (current()!=names_) return std::nullopt;
            auto result=Groups::make(destination,rows_,UINT32_MAX>>(24-names_->count));
            if (current()==names_) return result;
        } catch (...) {}
        return std::nullopt;
    }
};
}
