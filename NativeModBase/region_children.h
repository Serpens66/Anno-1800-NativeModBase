#pragma once
#include "layouts/offsets.h"
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <span>

namespace nmb::region::children {
using Byte=unsigned char;
struct Layout {
    uint32_t manager,guid,allocate,make,reset,destroy,release;
};
inline constexpr Layout ubisoft{0x62d5050,0x2039b70,0x43d2088,0x18ca3b0,0x18ca900,0x18c2700,0x43d2080};
inline constexpr Layout steam{0x62da320,0x203d520,0x43d5968,0x18cdd70,0x18ce2c0,0x18c60c0,0x43d5960};
struct Identity { uint32_t guid; uint16_t ordinal; };
struct Source {
    Byte* parent;
    const Byte* manager;
    uint64_t generation;
    bool operator==(const Source&) const = default;
};
template<class T> T read(const Byte* base,size_t offset) {
    T value;
    memcpy(&value,base+offset,sizeof value);
    return value;
}

// Only for an externally pinned, fully built manager. Existence in the
// ordinal set and resolution in the GUID map are independent conditions.
inline std::optional<bool> eligible(const Byte* manager,uint16_t key) {
    using Set=anno1800::game::RegionConstructionEligibility;
    using Node=anno1800::game::RegionConstructionKey;
    if (!manager || key>=32) return {};
    auto size=read<uint64_t>(manager,Set::count.offset);
    auto mask=read<uint64_t>(manager,Set::mask.offset);
    auto capacity=read<uint64_t>(manager,Set::capacity.offset);
    auto end=read<const Byte*>(manager,Set::endNode.offset);
    auto buckets=read<const Byte*>(manager,Set::buckets.offset);
    if (!buckets || !end || !capacity || capacity>SIZE_MAX/16 || mask!=capacity-1 ||
        (capacity&mask) || size>65536) return {};
    auto hash=14695981039346656037ull;
    for (unsigned shift:{0u,8u}) hash=(hash^uint8_t(key>>shift))*1099511628211ull;
    const auto begin=reinterpret_cast<uintptr_t>(buckets);
    const auto last=read<uintptr_t>(manager,Set::bucketEnd.offset);
    const auto limit=read<uintptr_t>(manager,Set::bucketLimit.offset);
    if (begin%alignof(void*) || last<begin || limit<last || last-begin!=capacity*16) return {};
    const auto offset=16*(hash&mask);
    auto first=read<const Byte*>(buckets,offset);
    auto node=read<const Byte*>(buckets,offset+8);
    if (!first || !node || (node==end)!=(first==end)) return {};
    if (node==end) return false;
    for (uint64_t left=size;left && node && node!=end;--left) {
        if (read<uint16_t>(node,Node::ordinal.offset)==key) return true;
        if (node==first) return false;
        node=read<const Byte*>(node,Node::previous.offset);
    }
    return {};
}

// One instance per live parent. The caller serializes access and retires
// it before parent destruction or registry teardown. No gameplay hook
// owns this yet. Never store extra pointers in the original eight slots.
class Group final {
    using Child=anno1800::game::RegionConstructionChild;
    using Guid=uint32_t(*)(const Byte*,uint16_t);
    using Allocate=Byte*(*)(size_t);
    using Release=void(*)(Byte*,size_t);
    using Make=Byte*(*)(Byte*,Byte*,uint16_t);
    using Action=void(*)(Byte*);
    static constexpr size_t bytes=0x9b0;
    Byte* image_;
    Layout profile_;
    Source source_{};
    std::array<Byte*,24> slots_{};
    std::array<uint32_t,24> guids_{};
    bool busy_{};

    template<class T> T at(uint32_t rva) const {return reinterpret_cast<T>(image_+rva);}
    bool current(Source source) const {
        return source.parent && source.manager && source.generation &&
            read<const Byte*>(image_,profile_.manager)==source.manager;
    }
    static bool matches(Byte* child,Source source,Identity id) {
        return child && read<Byte*>(child,Child::parent.offset)==source.parent &&
            read<uint16_t>(child,Child::ordinal.offset)==id.ordinal &&
            read<uint32_t>(child,Child::guid.offset)==id.guid;
    }
    void discard() noexcept {
        source_={};
        for (auto& child:slots_) if (child) {
            at<Action>(profile_.destroy)(child);
            at<Release>(profile_.release)(child,bytes);
            child=nullptr;
        }
        guids_={};
    }
    bool prepare(Source source,std::span<const Identity> confirmed) {
        if (confirmed.size()>slots_.size() || !current(source)) return false;
        for (auto id:confirmed) {
            if (!id.guid || id.ordinal<8 || id.ordinal>=32 || guids_[id.ordinal-8]) return false;
            for (auto guid:guids_) if (guid==id.guid) return false;
            guids_[id.ordinal-8]=id.guid;
        }
        for (uint16_t j=8;j<32;++j) {
            auto guid=guids_[j-8];
            if (!guid) continue;
            auto included=eligible(source.manager,j);
            if (!included) return false;
            if (!*included) continue;
            if (at<Guid>(profile_.guid)(source.manager,j)!=guid) return false;
            auto* memory=at<Allocate>(profile_.allocate)(bytes);
            if (!memory) return false;
            try {
                at<Make>(profile_.make)(memory,source.parent,j);
            } catch (...) {
                // A failed constructor owns its partially initialized members.
                at<Release>(profile_.release)(memory,bytes);
                throw;
            }
            slots_[j-8]=memory;
            if (!matches(memory,source,{guid,j}) || !current(source)) return false;
        }
        return true;
    }
public:
    Group(Byte* image,Layout profile):image_(image),profile_(profile) {}
    Group(const Group&)=delete;
    Group& operator=(const Group&)=delete;
    ~Group() { retire(); }
    bool build(Source source,std::span<const Identity> confirmed) {
        if (busy_ || source_.parent) return false;
        busy_=true;
        bool ok=false;
        try { ok=prepare(source,confirmed); }
        catch (...) { discard(); busy_=false; throw; }
        if (ok) source_=source;
        else discard();
        busy_=false;
        return ok;
    }
    Byte* get(Source source,Identity id) const {
        if (busy_ || source_!=source || !current(source) || !id.guid || id.ordinal<8 || id.ordinal>=32 ||
            guids_[id.ordinal-8]!=id.guid) return nullptr;
        auto* child=slots_[id.ordinal-8];
        return matches(child,source,id)?child:nullptr;
    }
    bool reset(Source source) {
        if (busy_ || source_!=source || !current(source)) return false;
        busy_=true;
        try {
            for (auto* child:slots_) if (child) at<Action>(profile_.reset)(child);
        } catch (...) { discard(); busy_=false; throw; }
        busy_=false;
        return true;
    }
    // At the two audited call sites the parent is already reset. A
    // failed generation check must not strand children on destruction.
    bool closing(Source source) {
        if (busy_ || !source.parent || source_!=source) return false;
        const auto cleared=reset(source);
        retire();
        return cleared;
    }
    void retire() noexcept {
        if (busy_) return;
        busy_=true;
        discard();
        busy_=false;
    }
};
}
