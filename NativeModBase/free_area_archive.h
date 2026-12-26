#pragma once
#include "enum_archive_session.h"
#include "free_area_records.h"
#include "enum_archive_session_writer.h"
#include <algorithm>
#include <array>
#include <vector>

namespace nmb::enum_archive {
// Private current-format adapter. Call only inside the audited RegrowManager
// serializer. The caller must discard the entire child on failure.
class TreeGrid {
    using Page=std::array<uint8_t,256>;
    struct Grid {
        int32_t width,stride,height,padding;
        uint8_t **begin,**end,**limit;
    };
    static_assert(offsetof(Grid,begin)==0x10 && sizeof(Grid)==0x28);
    Grid view_{};
    std::vector<Page> pages_;
    std::vector<uint8_t*> slots_;

    static bool shape(const Grid& grid) noexcept {
        // Restrict the trial to whole pages within the observed session size.
        if (grid.width<=0 || grid.height<=0 || grid.width>2048 || grid.height>2048 ||
            grid.width%16 || grid.height%16 || grid.stride!=grid.width/16 || !grid.begin) return false;
        const auto start=reinterpret_cast<uintptr_t>(grid.begin);
        const auto end=reinterpret_cast<uintptr_t>(grid.end);
        const auto capacityEnd=reinterpret_cast<uintptr_t>(grid.limit);
        return start%alignof(uint8_t*)==0 && start<=end && end<=capacityEnd &&
               end-start==sizeof(uint8_t*)*size_t(grid.stride)*(grid.height/16);
    }
    // The original decoder owns distinct pages. Reject overlap before
    // rewriting any page, including aliases into either slot vector.
    static bool independent(const Grid& source,const Grid& target) {
        struct Range { uintptr_t start,end; };
        std::vector<Range> ranges;
        for (auto grid:{&source,&target}) {
            ranges.push_back({reinterpret_cast<uintptr_t>(grid->begin),reinterpret_cast<uintptr_t>(grid->end)});
            auto count=size_t(grid->stride)*(grid->height/16);
            for (size_t i=0;i<count;++i) {
                auto p=reinterpret_cast<uintptr_t>(grid->begin[i]);
                if (!p) continue;
                if (p>UINTPTR_MAX-256) return false;
                ranges.push_back({p,p+256});
            }
        }
        std::sort(ranges.begin(),ranges.end(),[](auto a,auto b){return a.start<b.start;});
        for (size_t i=1;i<ranges.size();++i)
            if (ranges[i-1].end>ranges[i].start) return false;
        return true;
    }
    struct Attempt {
        const void* db;
        void (*reject)(const void*) noexcept;
        bool success{};
        ~Attempt() { if (!success) reject(db); }
    };
    bool project(const Grid& source,const FreeAreaProjection& mapping,bool reading) {
        if (!shape(source)) return false;
        const size_t count=size_t(source.stride)*(source.height/16);
        slots_.resize(count);
        pages_.reserve(count);
        for (size_t i=0;i<count;++i) {
            auto page=source.begin[i];
            if (!page) continue;
            auto& target=pages_.emplace_back();
            if (!mapping.translate(std::span<const uint8_t,256>(page,256),target,reading)) return false;
            slots_[i]=target.data();
        }
        auto end=slots_.data()+count;
        view_={source.width,source.stride,source.height,0,slots_.data(),end,end};
        return true;
    }
public:
    using Wrapper=void(*)(void*,void*,void*);
    // Bind the live receiver at dispatcher +A8, not at the later grid call.
    // The scope cannot be reused for a sibling instance of the same class.
    class ReadScope {
        friend class TreeGrid;
        inline static thread_local ReadScope* top_{};
        ReadScope* outer_=top_;
        const void* manager_;
        const void* db_;
        const void* context_;
        const void* gridReturn_;
        const World* world_;
        const FreeAreaProjection* mapping_;
        std::optional<TreeRecords::Maps> maps_;
        const void* legacyReturn_{};
        void* job_;
        WorldKey key_;
        uint64_t receipt_;
        bool consumed_{},legacyRead_{},finished_{};
    public:
        ReadScope(const World& world,void* job,WorldKey key,uint64_t receipt,
                  const void* manager,void* db,const void* context,
                  const uint8_t* image,bool steam,const void* caller,const TypeCodec& codec)
            : manager_(manager),db_(db),context_(context),gridReturn_(nullptr),world_(&world),
              mapping_(SessionRead::trees(world,job,key,receipt,db,context)),job_(job),key_(key),receipt_(receipt) {
            if (image && manager && mapping_ && caller==image+(steam?0x89162d:0x88dcdd) &&
                mapping_->managerTable==image+(steam?0x50e98a8:0x50e6218) &&
                read<const void*>(manager,0)==mapping_->managerTable) {
                auto installedGrid=read<Grid>(manager,0xa0);
                if (shape(installedGrid))
                    maps_=TreeRecords::inspect(db,codec,installedGrid.width,installedGrid.height,*mapping_);
                if (maps_ && maps_->legacy) legacyReturn_=image+(steam?0x8d385d:0x8cff0d);
                if (maps_ && maps_->sparse) gridReturn_=image+(steam?0x8d366e:0x8cfd1e);
            }
            top_=this;
        }
        ReadScope(const ReadScope&)=delete;
        ReadScope& operator=(const ReadScope&)=delete;
        bool ready() const { return top_==this && maps_.has_value() && !finished_; }
        // Observe the completed bit map read at the qualified manager call.
        static bool legacy(const void* manager,const void* db,const void* caller) {
            auto scope=top_;
            if (!scope || !scope->ready() || !caller || scope->legacyReturn_!=caller ||
                scope->manager_!=manager || scope->db_!=db || scope->legacyRead_ ||
                scope->consumed_!=scope->maps_->sparse) {
                SessionRead::rejectField(db);
                return false;
            }
            scope->legacyRead_=true;
            return true;
        }
        bool finish() {
            if (!ready() || consumed_!=maps_->sparse || legacyRead_!=maps_->legacy ||
                SessionRead::trees(*world_,job_,key_,receipt_,db_,context_)!=mapping_) return false;
            finished_=true;
            return true;
        }
        ~ReadScope() {
            if (!finished_) SessionRead::rejectField(db_);
            top_=outer_;
        }
    };
    // Before Vanilla copies any cells into manager+A0. The native reader
    // owns the temporary pages and frees them immediately after the loop.
    static bool decode(const World& world,void* job,WorldKey key,uint64_t receipt,
                       const void* manager,const void* db,const void* context,void* temporary,const void* caller) try {
        Attempt attempt{db,SessionRead::rejectField};
        auto mapping=SessionRead::trees(world,job,key,receipt,db,context);
        auto scope=ReadScope::top_;
        if (!scope || !scope->ready() || !caller || scope->gridReturn_!=caller || scope->consumed_ ||
            scope->manager_!=manager || scope->world_!=&world || scope->db_!=db ||
            scope->context_!=context || !mapping || scope->mapping_!=mapping || !temporary ||
            read<const void*>(manager,0)!=mapping->managerTable) return false;
        const auto target=read<Grid>(manager,0xa0);
        const auto source=read<Grid>(temporary,0);
        if (!shape(target) || !shape(source) || source.width!=target.width || source.height!=target.height ||
            source.begin==target.begin || !independent(source,target)) return false;
        TreeGrid staged;
        if (!staged.project(source,*mapping,true) ||
            SessionRead::trees(world,job,key,receipt,db,context)!=mapping) return false;
        for (size_t i=0;i<staged.slots_.size();++i)
            if (auto page=staged.slots_[i]) std::memcpy(source.begin[i],page,256);
        scope->consumed_=true;
        attempt.success=true;
        return true;
    } catch (const std::bad_alloc&) { return false; }
    // Never renumber a live tile, even transiently. The synchronous named
    // wrapper borrows the projected vector only for this call.
    static bool encode(WorldKey key,uint64_t receipt,const void* manager,void* db,const void* context,
                       void* label,const void* grid,Wrapper original) try {
        using Frame=SessionWrites::Frame;
        Attempt attempt{db,Frame::rejectField};
        auto mapping=Frame::trees(db,key,receipt,manager,context);
        if (!mapping || !original || !mapping->managerTable || read<const void*>(manager,0)!=mapping->managerTable ||
            grid!=static_cast<const uint8_t*>(manager)+0xa0) return false;
        TreeGrid staged;
        if (!staged.project(read<Grid>(grid,0),*mapping,false)) return false;
        original(db,label,&staged.view_);
        attempt.success=Frame::trees(db,key,receipt,manager,context)==mapping;
        return attempt.success;
    } catch (const std::bad_alloc&) { return false; }
};
}
