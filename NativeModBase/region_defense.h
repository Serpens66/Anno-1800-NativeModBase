#pragma once
#include "region_sessions.h"
#include <cstdint>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>
#include <xmmintrin.h>

namespace nmb::region::supplement { struct Rows; }

namespace nmb::region::defense {
// Private demand reader only. The first owner lookup supplies config and
// three hash-table fields to the two passes. All nested asset lookups
// must still receive the actual runtime. Callers hold the registry,
// context, owner, hash storage and projected lists stable for the call.
enum class DemandResult { Declined, Substituted, Missed };
class DemandScope final {
    friend class Projection;
    friend struct nmb::region::supplement::Rows;
    using Runtime=anno1800::game::RegionConstructionRuntime;
    using Context=anno1800::game::RegionConstructionContext;
    inline static thread_local DemandScope* current_{};
    DemandScope* prior_=current_;
    const void *caller_,*context_,*runtime_;
    alignas(8) unsigned char view_[Runtime::config.offset+sizeof(void*)]{};
    bool consumed_{};
    DemandScope(const void* caller,const void* context,const void* runtime,const void* config)
        :caller_(caller),context_(context),runtime_(runtime) {
        for (auto offset:{Runtime::endNode.offset,Runtime::buckets.offset,Runtime::mask.offset})
            memcpy(view_+offset,static_cast<const unsigned char*>(runtime)+offset,8);
        memcpy(view_+Runtime::config.offset,&config,sizeof config);
        current_=this;
    }
    DemandScope(const DemandScope&)=delete;
    ~DemandScope() { current_=prior_; }
public:
    static const void* owner(const void* caller,const void* context,const void* original) noexcept {
        auto frame=current_;
        if (!frame || frame->consumed_ || caller!=frame->caller_ ||
            context!=frame->context_ || original!=frame->runtime_) return original;
        frame->consumed_=true;
        return frame->view_;
    }
private:
    template<class Invoke>
    static DemandResult run(const void* caller,const void* context,const void* expectedConfig,
                    const void* projected,Invoke invoke) {
        if (!caller || !context || !expectedConfig || !projected) return DemandResult::Declined;
        const unsigned char* runtime{};
        memcpy(&runtime,static_cast<const unsigned char*>(context)+Context::runtime.offset,8);
        if (!runtime) return DemandResult::Declined;
        const void* config{};
        memcpy(&config,runtime+Runtime::config.offset,8);
        if (config!=expectedConfig) return DemandResult::Declined;
        DemandScope scope(caller,context,runtime,projected);
        invoke();
        // Missed is diagnostic only. Never invoke the original twice.
        return scope.consumed_?DemandResult::Substituted:DemandResult::Missed;
    }
};
struct Item { uint32_t guid; float weight,factor; };
static_assert(sizeof(Item)==12);
struct Input { std::span<const Item> items; float scale; };
struct Pair { Input ground,air; };
struct Selection { uint32_t mode; uint8_t amount; };

// Read model for the mask scans and indexed demand only. Ground[8] would start exactly
// at Air[0] in the original property. Keep both series separately owned.
class Projection final {
    struct List {
        std::vector<Item> items;
        float scale;
        explicit List(Input source):scale(source.scale) {
            if (!source.items.empty()) items.assign(source.items.begin(),source.items.end());
        }
        bool apply(uint32_t guid,float& value) const noexcept {
            for (auto item:items) if (item.guid==guid) {
                value=item.factor*value;
                return true;
            }
            return false;
        }
    };
    struct Row { List ground,air; };
    // The indexed consumer keeps the config base across its helper
    // and redistribution pass. Each call uses exactly one of these views.
    template<size_t Stride> struct Header {
        const Item *begin{},*end{};
        unsigned char unused[Stride-16]{};
        void bind(const List& list) noexcept {
            if (list.items.empty()) return;
            begin=list.items.data();
            end=begin+list.items.size();
        }
    };
    template<size_t Offset,size_t Stride> struct Table {
        unsigned char prefix[Offset]{};
        Header<Stride> entries[32]{};
    };
    using Ground=Table<0xdf0,0x40>;
    using Air=Table<0xff0,0x38>;
    static_assert(offsetof(Ground,entries)==0xdf0 && sizeof(Header<0x40>)==0x40);
    static_assert(offsetof(Air,entries)==0xff0 && sizeof(Header<0x38>)==0x38);
    Ground ground_{};
    Air air_{};
    std::vector<Row> rows_;
    uint32_t allowed_{};
    bool valid(uint32_t mask) const noexcept { return allowed_ && !(mask&~allowed_); }
public:
    Projection(const Projection&)=delete;
    Projection& operator=(const Projection&)=delete;
    explicit Projection(std::span<const Pair> inputs) {
        if (inputs.size()<8 || inputs.size()>32) return;
        rows_.reserve(inputs.size());
        for (auto row:inputs) {
            allowed_|=uint32_t{1}<<rows_.size();
            auto index=rows_.size();
            rows_.push_back({List(row.ground),List(row.air)});
            ground_.entries[index].bind(rows_.back().ground);
            air_.entries[index].bind(rows_.back().air);
        }
    }
    // No borrowed view escapes. A declined extra must never be indexed
    // against the original eight-row configuration.
    template<class Confirm,class Invoke>
    DemandResult demand(const sessions::Sessions& registry,const void* source,uint32_t kind,
                        Confirm confirm,const void* caller,const void* config,Invoke invoke) const {
        if (kind>1) return DemandResult::Declined;
        auto ordinal=registry.cached(source,confirm);
        if (!ordinal || *ordinal>=rows_.size()) return DemandResult::Declined;
        auto view=kind?static_cast<const void*>(&air_):static_cast<const void*>(&ground_);
        return DemandScope::run(caller,source,config,view,invoke);
    }
    std::optional<float> adjust(uint32_t mask,uint32_t guid,float initial) const noexcept {
        if (!valid(mask)) return {};
        for (const auto& row:rows_) {
            if (mask&1) {
                // A ground hit terminates the whole scan. Air only
                // terminates its own list, including duplicate GUIDs.
                if (row.ground.apply(guid,initial)) break;
                row.air.apply(guid,initial);
            }
            mask>>=1;
        }
        return initial;
    }
    // The native loop has applied the first eight rows. A ground hit
    // terminates that loop, whereas air hits still permit later matches.
    std::optional<float> continueScan(uint32_t mask,uint32_t guid,float value) const noexcept {
        if (!valid(mask)) return {};
        for (size_t i=0;i<8;++i) {
            if (!(mask&(1u<<i))) continue;
            for (auto item:rows_[i].ground.items)
                if (item.guid==guid) return value;
        }
        return adjust(mask&~0xffu,guid,value);
    }
    std::optional<Selection> select(uint32_t mask,uint16_t type,float base) const noexcept {
        if (!valid(mask)) return {};
        const bool air=type==4;
        float scale=0.35f;
        for (const auto& row:rows_) {
            if (mask&1) {
                scale=(air?row.air:row.ground).scale;
                break;
            }
            mask>>=1;
        }
        // Match CVTTSS2SI followed by a byte store even for NaN/overflow.
        return Selection{air,static_cast<uint8_t>(_mm_cvttss_si32(_mm_set_ss(scale*base)))};
    }
};
}
