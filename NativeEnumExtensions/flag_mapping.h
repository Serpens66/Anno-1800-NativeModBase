#pragma once
#include "saved_directory.h"
#include <array>
#include <limits>

namespace nee::saved {
// Fixed names have a separate ID order. A bit always identifies an
// ordinal, even when the persistent ID does not fit the mask width.
template<class Stock>
class FlagMapping : public Stock {
    Mapping rows_;
    using Mask=typename Stock::Mask;
public:
    using Stock::Ids;
    using Stock::Names;
    static constexpr std::uint32_t Width=std::numeric_limits<Mask>::digits;
    static_assert(Stock::Ids.size()==Stock::Names.size() && Stock::Ids.size()<Width);
    static Status Build(const Directory& saved,const Directory& process,
                        std::span<const Definition> active,FlagMapping& output) {
        return Mapping::Build(saved,process,active,Names,output.rows_,Stock::family);
    }
    const Directory& Saved() const { return rows_.Saved(); }
    const Directory& Process() const { return rows_.Process(); }

    std::optional<Numbers> ReadOrdinal(std::uint32_t ordinal) const {
        if (ordinal<Ids.size()) return Numbers{Ids[ordinal],ordinal};
        return rows_.ReadOrdinal(ordinal);
    }
    std::optional<Numbers> ReadId(std::uint32_t id) const {
        for (std::uint32_t i=0;i<Ids.size();++i)
            if (Ids[i]==id) return Numbers{id,i};
        return rows_.ReadId(id);
    }
    std::optional<Numbers> WriteOrdinal(std::uint32_t ordinal) const {
        if (ordinal<Ids.size()) return Numbers{Ids[ordinal],ordinal};
        return rows_.FromProcessOrdinal(ordinal);
    }
    std::optional<Mask> ReadMask(Mask mask) const {
        return Translate(mask,true);
    }
    std::optional<Mask> WriteMask(Mask mask) const {
        return Translate(mask,false);
    }
private:
    std::optional<Mask> Translate(Mask mask,bool reading) const {
        // Empty masks remain empty. A missing route invalidates the whole
        // mask rather than dropping a restriction or aliasing a new family.
        Mask result=0;
        for (std::uint32_t i=0;i<Width;++i) {
            if (!(mask & (Mask{1}<<i))) continue;
            const auto row=reading ? ReadOrdinal(i) : WriteOrdinal(i);
            if (!row || row->ordinal>=Width) return std::nullopt;
            result|=Mask{1}<<row->ordinal;
        }
        return result;
    }
};
}
