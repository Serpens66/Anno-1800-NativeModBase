#pragma once
#include "item_allocation_catalog.h"

namespace nmb::item_allocation {
// These three readers hold ItemConfig across a second asset lookup.
// A single thread-local scratch table would alias a recursive lookup.
class AllocationText {
public:
    struct Site { unsigned entry,configReturn,itemReturn; };
    static constexpr std::array<Site,3> profile(bool steamBuild) noexcept {
        if (steamBuild) return {{{0xad1480,0xad14c4,0xad14e8},
                            {0x15d3df0,0x15d3e34,0x15d3e59},
                            {0x170e3d0,0x170e7af,0x170e7d4}}};
        return {{{0xacdae0,0xacdb24,0xacdb48},
                 {0x15d0430,0x15d0474,0x15d0499},
                 {0x170aa10,0x170adef,0x170ae14}}};
    }
private:
    inline static thread_local AllocationText* current_{};
    AllocationText* previous_;
    const Byte *configPC_,*itemPC_;
    Catalog<Texts>* catalog_;
    Catalog<Texts>::Lease rows_;
    Texts::Projection view_{};
    bool ready_{};
public:
    AllocationText(const Byte* image,Site site,Catalog<Texts>* catalog) noexcept
        :previous_(current_),configPC_(image+site.configReturn),
         itemPC_(image+site.itemReturn),catalog_(catalog) {current_=this;}
    AllocationText(const AllocationText&)=delete;
    ~AllocationText() {
        auto error=GetLastError();
        current_=previous_;
        rows_.reset();
        SetLastError(error);
    }

    static const Byte* config(const void* pc,const Byte* result) {
        auto frame=current_;
        if (!frame || frame->configPC_!=pc || !result) return result;
        auto error=GetLastError();
        if (frame->catalog_) frame->rows_=frame->catalog_->lookup(result);
        if (frame->rows_) frame->view_=frame->rows_->project();
        // Preserve the signed -1 read at +168 and all current stock cells.
        memcpy(&frame->view_,result,0x170+43*sizeof(Text));
        frame->ready_=true;
        SetLastError(error);
        return reinterpret_cast<const Byte*>(&frame->view_);
    }
    static const Byte* item(const void* pc,const Byte* result) noexcept {
        auto frame=current_;
        if (!frame || frame->itemPC_!=pc || !result) return result;
        uint16_t index;
        memcpy(&index,result+0x10,sizeof index);
        if (index<43 || index==UINT16_MAX) return result;
        // The native null-Item paths return an empty string or GUID zero.
        return frame->ready_ && frame->rows_ && frame->rows_->at(index)?result:nullptr;
    }
};

// The getter runs before the Item is known. Pin the exact table through
// both calls, even if a nested lookup switches the active asset pass.
class ExclusiveText {
    inline static thread_local ExclusiveText* current_{};
    ExclusiveText* previous_;
    const Byte *configPC_,*itemPC_;
    Catalog<Texts>* catalog_;
    Catalog<Texts>::Lease rows_;
public:
    ExclusiveText(const Byte* image,bool steamBuild,Catalog<Texts>* catalog) noexcept
        :previous_(current_),configPC_(image+(steamBuild?0xad1394:0xacd9f4)),
         itemPC_(image+(steamBuild?0xad13b8:0xacda18)),catalog_(catalog) {current_=this;}
    ExclusiveText(const ExclusiveText&)=delete;
    ~ExclusiveText() {
        auto error=GetLastError();
        current_=previous_;
        rows_.reset();
        SetLastError(error);
    }
    static const Byte* config(const void* pc,const Byte* result) {
        auto frame=current_;
        if(!frame || frame->configPC_!=pc || !result || !frame->catalog_) return result;
        auto error=GetLastError();
        frame->rows_=frame->catalog_->lookup(result);
        auto view=frame->rows_?frame->rows_->groupView():nullptr;
        if(!view) frame->rows_.reset();
        SetLastError(error);
        return view?view:result;
    }
    static const Byte* item(const void* pc,const Byte* result) noexcept {
        auto frame=current_;
        if(!frame || frame->itemPC_!=pc || !result) return result;
        uint16_t code;
        memcpy(&code,result+anno1800::game::AllocationItem::exclusiveGroup.offset,sizeof code);
        if(code<Names::exclusiveFirst || code==UINT16_MAX) return result;
        return frame->rows_ && frame->rows_->groupAt(code)?result:nullptr;
    }
};
}
