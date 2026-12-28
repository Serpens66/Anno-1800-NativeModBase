#pragma once
#include "enum_archive_api.h"
#include "region_names.h"
#include <span>
#include <cstring>
#include <optional>
#include <vector>

namespace nmb::region {
// Private routes for MapGeneratorSettings, ActiveRegions and AI requirements.
// Bind to a single pinned world before dispatch.
class ActiveRegions {
    std::array<NmbEnumRoute,24> rows_{};
    size_t count_{};
    static constexpr uint16_t stock[]{0,1,2,3,4,9,10,11};
    ActiveRegions()=default;
public:
    using Original=void(*)(void*,uint16_t*);

    static std::optional<ActiveRegions> make(std::span<const NmbEnumRoute> rows,unsigned registered) {
        ActiveRegions result;
        if (registered<8 || registered>32 || rows.size()>registered-8) return {};
        bool tail=false;
        for (auto row:rows) {
            if (row.saved_id<12 || row.saved_id==UINT16_MAX || row.saved_ordinal!=8+result.count_ ||
                row.process_ordinal<8 || row.process_ordinal>=registered ||
                row.incoming>1 || (tail && row.incoming)) return {};
            tail=!row.incoming;
            for (size_t j=0;j<result.count_;++j)
                if (result.rows_[j].saved_id==row.saved_id ||
                    result.rows_[j].process_ordinal==row.process_ordinal) return {};
            result.rows_[result.count_++]=row;
        }
        return result;
    }

    // A fixed save needs no per-world assignment. Derive every wire ID
    // from the same verified catalog as the XML readers.
    static std::optional<ActiveRegions> makeFixed(const unsigned char* image,bool steam,
                                                  const RegionTable* expected=nullptr) noexcept {
        RegionTable table;
        if (!RegionTable::makeFixed(image,steam,table) ||
            (expected && (expected->count!=table.count || !table.matchesPrefix(*expected)))) return {};
        ActiveRegions result;
        for (const auto& row:table.rows)
            result.rows_[result.count_++]={row.id,row.ordinal,row.ordinal,1};
        return result;
    }

    // Reject unmapped rows before opening the enclosing write group.
    // The caller must keep the original vector stable until close.
    bool writable(std::span<const uint16_t> values) const noexcept {
        for (auto value:values)
            if (value>=8 && !outgoing(value)) return false;
        return true;
    }
    uint16_t outgoing(uint16_t ordinal) const noexcept {
        for (size_t i=0;i<count_;++i)
            if (rows_[i].process_ordinal==ordinal) return rows_[i].saved_id;
        return 0;
    }
    // Only the lowercase region call with default one. This stores a
    // saved ordinal, unlike the nested IDs in PossibleThirdParties.
    using Numeric=void(*)(void*,const char*,uint16_t*,uint16_t);
    using Integer=void(*)(void*,const char*,uint32_t*,uint32_t);
    bool writeMap(Numeric original,void* db,uint16_t ordinal) const {
        if (ordinal>=8) {
            size_t i=0;
            while (i<count_ && rows_[i].process_ordinal!=ordinal) ++i;
            if (i==count_) return false;
            ordinal=rows_[i].saved_ordinal;
        }
        original(db,"region",&ordinal,1);
        return true;
    }
    template<class Codec>
    bool readMap(const Codec& codec,Integer integer,void* db,uint16_t& ordinal) const {
        ordinal=1;
        const auto status=codec.singleGroup(db,"MapGeneratorSettings","region");
        using Status=decltype(status);
        if (status!=Status::Present) return status==Status::Missing;
        uint32_t wire=1;
        if (!readNumber(codec,integer,db,"region",wire)) return false;
        if (wire<8) ordinal=uint16_t(wire);
        else {
            if (wire-8>=count_ || !rows_[wire-8].incoming) return false;
            ordinal=rows_[wire-8].process_ordinal;
        }
        return true;
    }
private:
    template<class Codec,size_t N>
    static bool readNumber(const Codec& codec,Integer integer,void* db,const char (&key)[N],uint32_t& result) {
        if (!codec.open(db,key)) return false;
        const auto data=codec.groupRecords(db,key);
        uint32_t wire=UINT32_MAX;
        integer(db,key,&wire,UINT32_MAX);
        codec.pop(db);
        // FileDB falls back on a size mismatch. Only an empty group
        // represents an omitted default in the current writer.
        if (data.size()<16) return false;
        uint64_t header{};
        std::memcpy(&header,data.data()+8,sizeof header);
        if (!header) return wire==UINT32_MAX;
        if (data.size()<32 || uint32_t(header)!=4 || (header>>48) || wire>=32) return false;
        uint64_t end{};
        uint32_t raw{};
        std::memcpy(&raw,data.data()+16,sizeof raw);
        std::memcpy(&end,data.data()+24,sizeof end);
        if (end || raw!=wire) return false;
        result=wire;
        return true;
    }
public:
    // MetaConstructionAI/UnlockHanlder/Requirements uses a direct id
    // and an empty Region group for Moderate. Never reinterpret a legacy
    // value/value ordinal as a newly registered Region.
    template<class Codec>
    bool writeRequirement(const Codec& codec,Numeric original,void* db,uint16_t ordinal) const {
        if (ordinal<8) {
            original(db,"Region",&ordinal,1);
            return true;
        }
        auto id=outgoing(ordinal);
        if (!id) return false;
        codec.begin(db,"Region");
        codec.field(db,"id",&id,1);
        codec.end(db);
        return true;
    }
    template<class Codec>
    bool readRequirement(const Codec& codec,Integer integer,void* db,uint16_t& ordinal) const {
        ordinal=1;
        const auto status=codec.singleGroup(db,"","Region");
        using Status=decltype(status);
        if (status!=Status::Present) return status==Status::Missing;
        if (!codec.open(db,"Region")) return false;
        const auto data=codec.groupRecords(db,"Region");
        uint64_t header=UINT64_MAX;
        if (data.size()>=16) std::memcpy(&header,data.data()+8,sizeof header);
        bool nested{};
        const auto id=codec.savedIdInGroup(db,nested,"Region");
        // Named and nested fallbacks predate the directory. Limit them
        // to the eight known names and IDs, even if a new ID would fit.
        if (nested) {
            uint16_t wire=UINT16_MAX;
            if (codec.open(db,"value")) {
                codec.field(db,"id",&wire,UINT16_MAX);
                codec.pop(db);
            }
            codec.pop(db);
            if (wire!=id) return false;
            for (uint16_t i=0;i<8;++i)
                if (stock[i]==wire) { ordinal=i; return true; }
            return false;
        }
        if (uint32_t(header) && uint32_t(header)<=8 && data.size()>=32 &&
            codec.fieldHeader(db,header,"Region")) {
            uint64_t end{};
            std::memcpy(&end,data.data()+24,sizeof end);
            char name[9]{};
            std::memcpy(name,data.data()+16,uint32_t(header));
            codec.pop(db);
            if (end || std::strlen(name)!=uint32_t(header)) return false;
            for (uint16_t i=0;i<8;++i)
                if (unique_types::sameName(name,RegionTable::fixed[i])) { ordinal=i; return true; }
            return false;
        }
        // The numeric fallback predates registration. Accept only the
        // original range and require exactly one nested value group.
        if (header && !(header&UINT32_MAX)) {
            uint32_t legacy=1;
            uint64_t end=UINT64_MAX;
            uint64_t field=UINT64_MAX;
            if (data.size()>=32) std::memcpy(&field,data.data()+16,sizeof field);
            if (!field) std::memcpy(&end,data.data()+24,sizeof end);
            else if (data.size()>=48 && uint32_t(field)==4)
                std::memcpy(&end,data.data()+40,sizeof end);
            const bool valid=!end && codec.singleGroup(db,"Region","value")==Status::Present &&
                readNumber(codec,integer,db,"value",legacy) && legacy<8;
            codec.pop(db);
            if (valid) ordinal=uint16_t(legacy);
            return valid;
        }
        uint16_t wire=UINT16_MAX;
        if (header && id!=UINT16_MAX) codec.field(db,"id",&wire,UINT16_MAX);
        codec.pop(db);
        if (!header) return true;
        if (wire==UINT16_MAX || wire!=id) return false;
        for (uint16_t i=0;i<8;++i)
            if (stock[i]==wire) { ordinal=i; return true; }
        return incoming(wire,ordinal);
    }
    bool incoming(uint16_t wire,uint16_t& ordinal) const noexcept {
        for (size_t i=0;i<count_;++i)
            if (rows_[i].incoming && rows_[i].saved_id==wire) {
                ordinal=rows_[i].process_ordinal;
                return true;
            }
        return false;
    }
    template<class Codec>
    bool write(const Codec& codec,Original original,void* db,uint16_t* ordinal) const {
        if (*ordinal<8) {
            original(db,ordinal);
            return true;
        }
        auto id=outgoing(*ordinal);
        if (!id) return false;
        codec.begin(db,"value");
        codec.field(db,"id",&id,UINT16_MAX);
        codec.end(db);
        return true;
    }
    template<class Codec>
    bool read(const Codec& codec,Original original,void* db,uint16_t* ordinal) const {
        return readNested(codec,original,db,ordinal,"");
    }
    // ConstructionAI and WorkforceTransfer permit FFFF as an empty
    // value group. The caller must qualify the enclosing field.
    template<class Codec>
    bool writeConstruction(const Codec& codec,Original original,void* db,uint16_t* ordinal) const {
        if (*ordinal!=UINT16_MAX) return write(codec,original,db,ordinal);
        original(db,ordinal);
        return true;
    }
    template<class Codec>
    bool readConstruction(const Codec& codec,Original original,void* db,uint16_t* ordinal) const {
        return readOptional(codec,original,db,ordinal,"Region");
    }
    template<class Codec,size_t N>
    bool readOptional(const Codec& codec,Original original,void* db,uint16_t* ordinal,const char (&parent)[N]) const {
        const auto data=codec.groupRecords(db,parent);
        if (data.size()>=32) {
            uint64_t inner{},outer{};
            std::memcpy(&inner,data.data()+16,sizeof inner);
            std::memcpy(&outer,data.data()+24,sizeof outer);
            const auto status=codec.singleGroup(db,parent,"value");
            if (!inner && !outer && status==decltype(status)::Present) {
                original(db,ordinal);
                return *ordinal==UINT16_MAX;
            }
        }
        return readNested(codec,original,db,ordinal,parent);
    }
private:
    template<class Codec,size_t N>
    bool readNested(const Codec& codec,Original original,void* db,uint16_t* ordinal,const char (&key)[N]) const {
        bool nested{};
        auto id=codec.savedIdInGroup(db,nested,key);
        // A successful legacy fallback alone cannot establish that the
        // current-format ID was intact. Report an unverified row even
        // when Vanilla recovers a usable stock value. No load policy here.
        if (id<12 || id==UINT16_MAX || !nested) {
            original(db,ordinal);
            if (*ordinal>=8) *ordinal=UINT16_MAX;
            return nested && *ordinal<8 && id==stock[*ordinal];
        }
        uint16_t wire=UINT16_MAX;
        *ordinal=UINT16_MAX;
        if (!codec.open(db,"value")) return false;
        codec.field(db,"id",&wire,UINT16_MAX);
        codec.pop(db);
        if (wire!=id) return false;
        return incoming(wire,*ordinal);
    }
};

struct ArchiveProjection {
    RegionTable names;
    ActiveRegions active;
    // The remaining names exist only to interpret this world's save data.
    uint32_t registered{};
    // Only numeric identities cross from the pinned registry to save workers.
    std::vector<uint32_t> mod4Sessions{};
    const NmbRegionAddition* editable(uint16_t ordinal) const noexcept {
        if (registered>names.count || names.count>names.rows.size() ||
            ordinal<8 || ordinal>=8+registered || !active.outgoing(ordinal)) return nullptr;
        const auto& row=names.rows[ordinal-8];
        return row.ordinal==ordinal ? &row : nullptr;
    }
};
}
