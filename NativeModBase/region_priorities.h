#pragma once
#include "region_sessions.h"
#include <concepts>
#include <algorithm>
#include <array>
#include <vector>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>

namespace nmb::region::priorities {
using sessions::Sessions;
struct Record {
    uint32_t guid,tag,low,high;
};
static_assert(sizeof(Record)==16);
struct Candidate {
    uint32_t guid;
    uint8_t reserved,match;
    uint16_t flags,region;
    uint8_t occupied,bonus;
};
static_assert(sizeof(Candidate)==12 && offsetof(Candidate,region)==8);
class Table final {
    std::array<int32_t,32> priorities_{};
    size_t count_{};
public:
    explicit Table(std::span<const int32_t> values) noexcept {
        if (values.size()<8 || values.size()>priorities_.size()) return;
        for (auto v:values) priorities_[count_++]=v;
    }
    bool contains(uint16_t ordinal) const noexcept {return ordinal<count_;}
    // Sort comparisons map every invalid WORD to row one.
    std::optional<int32_t> rank(uint16_t ordinal) const noexcept {
        if (!count_) return {};
        return priorities_[ordinal<count_?ordinal:1];
    }
    // The stock resolver returns 8 for missing assets. A successful
    // resolution to the ninth row must remain distinct from that case.
    template<class Resolve>
        requires requires(Resolve fn,uint32_t guid) { { fn(guid) } -> std::same_as<std::optional<uint16_t>>; }
    bool order(std::span<Record> entries,Resolve resolve,bool onlyExtended=false) const {
        if (!count_) return false;
        struct Ranked { Record record; int32_t priority; };
        std::vector<Ranked> work;
        work.reserve(entries.size());
        bool extended=false;
        for (auto entry:entries) {
            const std::optional<uint16_t> ordinal=resolve(entry.guid);
            if (ordinal && *ordinal>=8 && *ordinal<count_) extended=true;
            work.push_back({entry,*rank(ordinal.value_or(1))});
        }
        if (onlyExtended && !extended) return false;
        // Resolve once per record before moving any game data.
        std::sort(work.begin(),work.end(),[](const Ranked& a,const Ranked& b) {
            return a.priority>b.priority;
        });
        for (size_t j=0;j<work.size();++j) entries[j]=work[j].record;
        return true;
    }
    // The final scoring pass has no such fallback. Check BEFORE reading
    // the table, even though the game checks after loading the DWORD.
    std::optional<uint32_t> choose(std::span<const Candidate> rows,uint32_t mask,bool match) const noexcept {
        if (!count_) return {};
        auto best=std::numeric_limits<int32_t>::min();
        uint32_t selected{};
        for (const auto& row:rows) {
            if (row.region>=count_) return {};
            // EAX arithmetic wraps before signed comparison. Keep the
            // earlier GUID on a tie, including the initial INT_MIN.
            uint32_t score=static_cast<uint32_t>(priorities_[row.region]);
            if (row.match==static_cast<uint8_t>(match)) score+=100;
            score*=100;
            if (!(mask&(1u<<row.region))) score+=10;
            if (row.bonus) ++score;
            auto value=std::bit_cast<int32_t>(score);
            if (value>best) {
                best=value;
                selected=row.guid;
            }
        }
        return selected;
    }

    // Only accept resolved candidates. A raw missing-session sentinel
    // cannot be distinguished from a valid ordinal eight at this stage.
    std::optional<uint32_t> select(std::span<const Candidate> rows,uint32_t requested,
                                   bool allowWithoutBonus) const {
        if (!count_) return {};
        bool match=false;
        uint32_t occupied{};
        for (const auto& row:rows) {
            if (row.region>=count_) return {};
            if (row.occupied) {
                occupied|=1u<<row.region;
                if (row.match) match=true;
            }
        }
        // Each native pass swaps the last row into the vacated slot.
        // Combining predicates changes which GUID wins a later tie.
        std::vector<Candidate> work(rows.begin(),rows.end());
        auto remove=[&](auto predicate) {
            for (size_t j=work.size();j>0;--j) if (predicate(work[j-1])) {
                work[j-1]=work.back();
                work.pop_back();
            }
        };
        remove([](const Candidate& row){return !(row.flags&0xff);});
        if (!match) remove([](const Candidate& row){return row.match;});
        remove([](const Candidate& row){return row.occupied;});
        remove([requested](const Candidate& row){return !(requested&(1u<<row.region));});
        if (!allowWithoutBonus) remove([](const Candidate& row){return !row.bonus;});
        return choose(work,occupied,match);
    }
};

using Sort=void(*)(Record*,Record*,ptrdiff_t,const void*);
// For the sole external call only. Recursive partitions carry a different
// budget and must remain inside the game. The owner and registry generation
// must be held by the caller until dispatch returns.
template<class Confirm>
bool dispatch(const Table& table,const Sessions& sessions,Confirm confirm,
              Sort original,const void* caller,const void* expectedCaller,const void* owner,
              Record* first,Record* last,ptrdiff_t budget,const void* config) {
    if (owner && config==owner && expectedCaller && caller==expectedCaller &&
        first && last && budget>1 && last-first==budget) {
        try {
            if (table.order({first,static_cast<size_t>(budget)},[&](uint32_t guid) {
                return sessions.resolve(guid,confirm);
            },true)) return true;
        } catch (...) {
            // No records were written if allocation or resolution failed.
        }
    }
    original(first,last,budget,config);
    return false;
}
}
