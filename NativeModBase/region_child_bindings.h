#pragma once
#include "region_children.h"
#include "region_names.h"
#include "region_sessions.h"
#include <vector>

namespace nmb::region::children {
struct SessionEntry {
    uint32_t guid,flags,low,high;
};
static_assert(sizeof(SessionEntry)==16 && offsetof(SessionEntry,flags)==4);

struct UnlockRequirement {
    uint16_t ordinal,pad;
    uint32_t group;
    uint16_t level,reserved;
    int32_t threshold;
};
static_assert(sizeof(UnlockRequirement)==16 && offsetof(UnlockRequirement,threshold)==12);

// Construct once while both native registries and one registration
// generation are pinned. A name alone does not create a Region asset.
class Bindings {
    using Guid=uint32_t(*)(const Byte*,uint16_t);
    using Context=anno1800::game::RegionConstructionContext;
    using Find=const Byte*(*)(Byte*,uint64_t);
    using Value=int32_t(*)(const Byte*,uint32_t);
    using LevelKey=uint16_t(*)(const Byte*,uint32_t);
    const Byte* image_;
    Byte* (*stock_)(Byte*,uint16_t);
    Find find_;
    const Byte* fallback_;
    LevelKey regional_,index_;
    uint32_t values_;
    Value value_;
    const Layout layout_;
    const sessions::Layout registry_;
    const Source source_;
    const Byte* assets_;
    std::array<Identity,24> entries_{};
    size_t count_{};
    bool current(Source source) const {
        return source==source_ && source.parent && source.manager && source.generation &&
            assets_ && read<const Byte*>(image_,registry_.registry)==assets_ &&
            read<const Byte*>(image_,layout_.manager)==source.manager;
    }
    uint32_t guid(uint16_t ordinal) const {
        return reinterpret_cast<Guid>(image_+layout_.guid)(source_.manager,ordinal);
    }
    Bindings(Byte* image,bool isSteam,Source source)
        :image_(image),
         stock_(reinterpret_cast<decltype(stock_)>(image+(isSteam?0x18c6f50:0x18c3590))),
         find_(reinterpret_cast<Find>(image+(isSteam?0x145e830:0x145ae70))),
         fallback_(image+(isSteam?0x62d7048:0x62d1d70)),
         regional_(reinterpret_cast<LevelKey>(image+(isSteam?0x203f910:0x203bf60))),
         index_(reinterpret_cast<LevelKey>(image+(isSteam?0x203f620:0x203bc70))),
         values_(isSteam?0x62d5bd0:0x62d0900),
         value_(reinterpret_cast<Value>(image+(isSteam?0x99e880:0x99af30))),
         layout_(isSteam?steam:ubisoft),
         registry_(isSteam?sessions::steamLayout:sessions::ubisoftLayout),
         source_(source),assets_(read<const Byte*>(image,registry_.registry)) {}
public:
    static std::optional<Bindings> collect(Byte* image,bool isSteam,Source source,const RegionTable& names) {
        if (!image || names.count>names.rows.size()) return {};
        Bindings out(image,isSteam,source);
        if (!out.current(source)) return {};
        sessions::Sessions registry(image,out.registry_);
        for (unsigned i=0;i<names.count;++i) {
            const auto& row=names.rows[i];
            if (row.ordinal!=8+i || row.id!=12+i) return {};
            auto present=eligible(source.manager,row.ordinal);
            if (!present) return {};
            if (!*present) continue;
            // Follow the manager's actual first winner, never the enum ID.
            auto id=out.guid(row.ordinal);
            if (!id) continue;
            const bool agrees=registry.matchesRegion(id,row.ordinal);
            if (!out.current(source) || out.guid(row.ordinal)!=id) return {};
            if (agrees) out.entries_[out.count_++]={id,row.ordinal};
        }
        if (!out.current(source)) return {};
        return out;
    }

    std::span<const Identity> identities() const { return {entries_.data(),count_}; }

    bool build(Group& group,Source source) const {
        if (!current(source) || !group.build(source,{entries_.data(),count_})) return false;
        if (current(source)) {
            size_t i=0;
            while (i<count_ && group.get(source,entries_[i])) ++i;
            if (i==count_) return true;
        }
        group.retire();
        return false;
    }

    // Only for the merged kind-zero requirements. Reconstruct the level
    // GUID from the configured child, then verify both independent manager
    // indices. Group one is special to Moderate in the original producer.
    struct Unlock { Identity region; uint32_t levelGuid; };
    std::optional<Unlock> unlock(const Group& group,Source source,const UnlockRequirement& row) const {
        if (!current(source) || row.ordinal<8 || row.ordinal>=32 || row.group || row.level>0x7fff) return {};
        for (size_t i=0;i<count_;++i) {
            auto id=entries_[i];
            if (id.ordinal!=row.ordinal) continue;
            auto child=group.get(source,id);
            if (!child || guid(row.ordinal)!=id.guid) return {};
            auto data=find_(child,uint64_t(row.level)<<32);
            if (!data || data==fallback_) return {};
            auto level=read<uint32_t>(data,anno1800::game::RegionConstructionWeights::levelGuid.offset);
            if (!level || regional_(source.manager,level)!=row.ordinal ||
                index_(source.manager,level)!=row.level) return {};
            sessions::Sessions registry(image_,registry_);
            if (!registry.matchesRegion(id.guid,id.ordinal) || !current(source) ||
                group.get(source,id)!=child || guid(id.ordinal)!=id.guid) return {};
            return Unlock{id,level};
        }
        return {};
    }

    // The request identity must be established independently of the scan.
    // Zero means already covered. No value means the caller cannot safely
    // use this binding. Both the list and registries must remain pinned.
    std::optional<uint32_t> request(const Group& group,Source source,Identity target,
                                    std::span<const SessionEntry> list) const {
        auto valid=[&] {
            if (!current(source) || !group.get(source,target)) return false;
            for (size_t i=0;i<count_;++i) {
                if (entries_[i].ordinal==target.ordinal && entries_[i].guid==target.guid)
                    return guid(target.ordinal)==target.guid;
            }
            return false;
        };
        if (!valid()) return {};
        sessions::Sessions registry(image_,registry_);
        if (!registry.matchesRegion(target.guid,target.ordinal) || !valid()) return {};
        for (const auto& entry:list) {
            if (!(entry.flags&0x20)) continue;
            bool conflict=false;
            auto actual=registry.resolve(entry.guid,[&](uint32_t id,uint16_t ordinal) {
                conflict=ordinal==target.ordinal && id!=target.guid;
                return !conflict;
            });
            if (conflict || !valid()) return {};
            // Missing links do not provide evidence of any Region.
            if (actual && *actual==target.ordinal) return 0u;
        }
        return 1u<<target.ordinal;
    }

private:
    struct Checked { Identity target; bool satisfied; };
    std::optional<Checked> check(const Group& group,Source source,const UnlockRequirement& row) const {
        auto address=read<uintptr_t>(image_,values_);
        if (address<=8 || !current(source)) return {};
        Unlock confirmed{};
        if (row.ordinal<8) {
            // Preserve the actual stock fallback row, including its GUID.
            auto child=stock_(source.parent,row.ordinal);
            if (!child) return {};
            auto data=find_(child,(uint64_t(row.level)<<32)|row.group);
            if (!data) return {};
            confirmed.region.ordinal=row.ordinal;
            confirmed.levelGuid=read<uint32_t>(data,anno1800::game::RegionConstructionWeights::levelGuid.offset);
        } else {
            auto result=unlock(group,source,row);
            if (!result) return {};
            confirmed=*result;
        }
        if (read<uintptr_t>(image_,values_)!=address) return {};
        auto value=value_(reinterpret_cast<const Byte*>(address-8),confirmed.levelGuid);
        if (read<uintptr_t>(image_,values_)!=address || !current(source) ||
            (row.ordinal>=8 && !group.get(source,confirmed.region))) return {};
        return Checked{confirmed.region,value>=row.threshold};
    }

public:
    // Only inside the caller's existing participant scope. The native
    // getter uses that TLS participant for both sorted lookups.
    std::optional<uint32_t> pending(const Group& group,Source source,const UnlockRequirement& row,
                                    std::span<const SessionEntry> list) const {
        if (row.ordinal<8) return {};
        auto checked=check(group,source,row);
        if (!checked) return {};
        if (checked->satisfied) return 0u;
        return request(group,source,checked->target,list);
    }

    enum class Unbound { Reject, Keep };
    struct PendingRow { UnlockRequirement row; uint32_t regionGuid; };
    // Input is the original merged list. Filter a copy before dispatch so
    // a failed binding cannot leave a partial edit in the game's vector.
    // A covered Session skips dispatch but does not remove a survivor.
    std::optional<std::vector<PendingRow>> filter(const Group& group,Source source,
            std::span<const UnlockRequirement> merged,Unbound unbound=Unbound::Reject) const {
        if (!current(source)) return {};
        std::vector<PendingRow> out;
        out.reserve(merged.size());
        for (auto row:merged) out.push_back({row,0});
        for (size_t j=0;j<out.size();) {
            auto checked=check(group,source,out[j].row);
            if (!checked) {
                if (unbound==Unbound::Reject || out[j].row.ordinal<8) return {};
                // Retain unavailable extra rows without a target GUID.
                // Other rows still participate in the normal swap filter.
                ++j;
                continue;
            }
            if (checked->satisfied) {
                out[j]=out.back();
                out.pop_back();
                continue;
            }
            out[j++].regionGuid=checked->target.guid;
        }
        return out;
    }

    // The next native merge starts with the previous survivors. Use only
    // under exclusive ownership of the merged range in participant scope.
    // Keep storage and capacity intact, including for an empty result.
    std::optional<std::vector<PendingRow>> retain(const Group& group,Source source,
            std::span<UnlockRequirement> merged,UnlockRequirement*& last,Unbound unbound=Unbound::Reject) const {
        auto first=merged.data();
        auto end=merged.empty()?first:first+merged.size();
        if (last!=end) return {};
        auto rows=filter(group,source,merged,unbound);
        if (!rows || last!=end || !current(source)) return {};
        auto next=first;
        for (const auto& pending:*rows) *next++=pending.row;
        last=next;
        return rows;
    }

    // Obtain a fresh list view before each dispatch. Do not cache masks
    // across a native scheduling call.
    std::optional<uint32_t> mask(const Group& group,Source source,const PendingRow& item,
                                 std::span<const SessionEntry> list) const {
        if (!current(source)) return {};
        auto ordinal=item.row.ordinal;
        if (ordinal>=8) return request(group,source,{item.regionGuid,ordinal},list);
        sessions::Sessions registry(image_,registry_);
        for (auto entry:list) {
            if (!(entry.flags&0x20)) continue;
            auto actual=registry.resolve(entry.guid,[](uint32_t,uint16_t){return false;});
            if (!current(source)) return {};
            if (actual==ordinal) return 0u;
        }
        return 1u<<ordinal;
    }

    // Only for call sites whose context provides +BC, +C0 and +D0.
    // The getter also has unrelated callers supplying a plain WORD.
    std::optional<Identity> resolve(const Group& group,Source source,const Byte* context) const {
        if (!context || !current(source) ||
            read<const Byte*>(context,Context::runtime.offset)!=source.parent) return {};
        Identity selected{};
        sessions::Sessions registry(image_,registry_);
        auto index=registry.cached(context,[&](uint32_t id,uint16_t ordinal) {
            for (size_t i=0;i<count_;++i) {
                auto entry=entries_[i];
                if (entry.guid==id && entry.ordinal==ordinal) {
                    selected=entry;
                    return true;
                }
            }
            return false;
        });
        if (!index || *index<8 || !selected.guid || !current(source) ||
            read<const Byte*>(context,Context::runtime.offset)!=source.parent ||
            guid(*index)!=selected.guid || !group.get(source,selected)) return {};
        return selected;
    }
};
}
