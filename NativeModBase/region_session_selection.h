#pragma once
#include "region_priorities.h"
#include <cstring>

namespace nmb::region::priorities {
// Retain the game's enumeration, eligibility checks and ordering. The
// native producer owns the temporary GUID list. The caller owns its
// returned candidate storage, including the 31st-row heap transition.
class Selection {
    using Byte=unsigned char;
    using Release=void(*)(void*);
    struct alignas(8) Rows {
        Candidate local[30]{};
        int32_t count{};
        Release release;
        explicit Rows(Release fn):release(fn) {}
        Rows(const Rows&)=delete;
        Rows& operator=(const Rows&)=delete;
        Candidate* data() {
            if (count<=30) return local;
            Candidate* result{};
            memcpy(&result,local,sizeof result);
            return result;
        }
        bool valid() {
            if (count<=30) return count>=0;
            int32_t capacity{};
            memcpy(&capacity,reinterpret_cast<const Byte*>(local)+8,sizeof capacity);
            return data() && count<=capacity;
        }
        ~Rows() {
            if (count>30 && data()) release(data());
        }
    };
    static_assert(offsetof(Rows,count)==0x168 && offsetof(Rows,release)==0x170);
    using Collect=void(*)(Byte*,Rows*);
    using Mode=uint8_t(*)(Byte*);
    Collect collect_;
    Mode mode_;
    Release release_;
    Sessions sessions_;
public:
    Selection(Byte* image,bool isSteam)
        :collect_(reinterpret_cast<Collect>(image+(isSteam?0x18c2ce0:0x18bf320))),
         mode_(reinterpret_cast<Mode>(image+(isSteam?0x18c36b0:0x18bfcf0))),
         release_(reinterpret_cast<Release>(image+(isSteam?0x43d5960:0x43d2080))),
         sessions_(image,isSteam?sessions::steamLayout:sessions::ubisoftLayout) {}

    bool immediate(Byte* list) const {return mode_(list)!=0;}

    // Called with the native list and participant scope pinned. Confirm
    // extra candidate GUIDs before deriving the occupancy mask, even for
    // rows later removed by the request filter.
    enum class Invalid { Reject, Skip };
    template<class Confirm>
    std::optional<uint32_t> select(Byte* list,const Table& table,uint32_t mask,Confirm confirm,Invalid invalid=Invalid::Reject) const {
        if (!list) return {};
        Rows rows(release_);
        collect_(list,&rows);
        if (!rows.valid()) return {};
        // Compact only our temporary rows. The original count continues
        // to select the correct storage and release path across 30/31.
        auto data=rows.data();
        size_t used{};
        for (int32_t j=0;j<rows.count;++j) {
            auto& row=data[j];
            if (row.region>=32 || (row.region>=8 && sessions_.resolve(row.guid,confirm)!=row.region)) {
                if (invalid==Invalid::Reject) return {};
                continue;
            }
            if (used!=static_cast<size_t>(j)) data[used]=row;
            ++used;
        }
        return table.select({data,used},mask,immediate(list));
    }
};
}
