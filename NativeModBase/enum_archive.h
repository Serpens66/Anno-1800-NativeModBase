#pragma once
#include "enum_archive_api.h"
#include "enum_sources.h"
#include "save_data_meta.h"
#include <memory>

namespace nmb::enum_archive {
namespace src=enum_sources;
namespace sd=save_data;
constexpr unsigned first=40, firstId=67, limit=unique_types::maxCount;

struct Directory {
    uint64_t generation{},receipt{};
    std::vector<uint8_t> envelope;
    std::array<NmbEnumRoute,limit-first> routes{};
    uint32_t count{};
    bool opaque{};
    std::string recordOwner;
    uint16_t incoming(uint16_t id) const noexcept {
        for (uint32_t i=0;i<count;++i)
            if (routes[i].incoming && routes[i].saved_id==id) return routes[i].process_ordinal;
        return UINT16_MAX;
    }
    uint16_t outgoing(uint16_t ordinal) const noexcept {
        for (uint32_t i=0;i<count;++i)
            if (routes[i].process_ordinal==ordinal) return routes[i].saved_id;
        return UINT16_MAX;
    }
};
using Lease=std::shared_ptr<const Directory>;

// As for the general save provider, an intact outer field can hold an
// unknown format. Retain the exact bytes without granting any translations.
inline Lease preserveField(const sd::MetaField& field,uint64_t generation,uint64_t receipt) {
    if (!receipt || !generation || field.status!=sd::FieldStatus::Present ||
        field.bytes.empty() || field.bytes.size()>sd::MaxEnvelopeBytes) return {};
    auto copy=std::make_shared<Directory>();
    copy->generation=generation;
    copy->receipt=receipt;
    copy->opaque=true;
    copy->envelope.assign(field.bytes.begin(),field.bytes.end());
    return copy;
}

struct Exchange {
    const sd::Record* input{};
    Directory& result;
    sd::Record output{1,{}};
    uint32_t registered{};
    bool copied{},submitted{},invalid{},editing{};
    int reject() noexcept { invalid=true; return 0; }
};
inline thread_local Exchange* current{};
inline int __cdecl copyRecord(void* out,uint32_t bytes) noexcept {
    if (!current) return 0;
    auto& x=*current;
    if (x.copied || (x.input ? x.input->bytes.size()!=bytes || !out : bytes || out)) return x.reject();
    if (bytes) std::memcpy(out,x.input->bytes.data(),bytes);
    x.copied=true;
    return 1;
}
inline int __cdecl freeze(const void* data,uint32_t bytes,const NmbEnumRoute* routes,uint32_t count) noexcept {
    if (!current) return 0;
    auto& x=*current;
    if ((x.editing && (!x.copied || count || !bytes)) || x.submitted || bytes>NMB_ENUM_RECORD_LIMIT || count>limit-first ||
        bool(bytes)!=bool(data) || bool(count)!=bool(routes) || (!bytes && (x.input || count)) ||
        (count && !unique_types::read(routes,x.result.routes.data(),count*sizeof(*routes)))) return x.reject();
    bool added=false;
    for (uint32_t i=0;i<count;++i) {
        const auto& row=x.result.routes[i];
        if (row.saved_ordinal!=first+i || row.saved_id<firstId || row.saved_id==UINT16_MAX ||
            row.process_ordinal<first || row.process_ordinal>=x.registered || row.incoming>1 ||
            (row.incoming && (added || !x.input))) return x.reject();
        if (!row.incoming) added=true;
        for (uint32_t j=0;j<i;++j) {
            const auto& prev=x.result.routes[j];
            if (prev.saved_id==row.saved_id || prev.process_ordinal==row.process_ordinal) return x.reject();
        }
    }
    try { x.output.bytes.resize(bytes); } catch (...) { return x.reject(); }
    if (bytes && !unique_types::read(data,x.output.bytes.data(),bytes)) return x.reject();
    x.result.count=count;
    x.submitted=true;
    return 1;
}

// No worker retains an SDK callback or a borrowed byte span. After both
// phases the generation owner alone may authorize use of the resulting copy.
inline Lease prepareDirectory(const std::string& owner,uint64_t generation,const sd::MetaField& field,
                              src::Plan& plan,uintptr_t registry,src::Pass& pass,src::Dispatch dispatch) {
    if (!generation || !dispatch || !ValidModuleId(owner) || current || src::current ||
        src::running.test_and_set()) return {};
    struct Exit {
        ~Exit(){ current=nullptr; src::current=nullptr; src::running.clear(); }
    } exit;
    auto receipt=pass.published();
    if (!receipt || !plan.matches() || !unique_types::registryMatches(plan.base,plan.l,registry)) return {};
    sd::Records records;
    if (field.status==sd::FieldStatus::Present) {
        if (!sd::Decode(field.bytes,records)) return {};
    } else if (field.status!=sd::FieldStatus::Missing || !field.bytes.empty()) return {};
    auto it=records.find(owner);
    const auto* input=it==records.end()?nullptr:&it->second;
    if (input && (input->version!=1 || input->bytes.empty() || input->bytes.size()>NMB_ENUM_RECORD_LIMIT)) return {};
    auto result=std::make_shared<Directory>();
    result->recordOwner=owner;
    result->generation=generation;
    result->receipt=receipt;
    Exchange exchange{input,*result};
    src::Sources empty;
    src::Request request{empty,plan};
    auto invoke=[&](uint32_t phase) {
        const bool stage=phase==NMB_ENUM_STAGE;
        exchange.registered=plan.count;
        NmbEnumArchive event{sizeof event,NMB_ENUM_ARCHIVE_VERSION,phase,plan.count,
            generation,receipt,input?input->version:0u,input?static_cast<uint32_t>(input->bytes.size()):0u,
            src::entry,stage?copyRecord:nullptr,stage?src::submit:nullptr,stage?nullptr:freeze};
        current=&exchange;
        src::current=&request;
        const auto ok=dispatch(NMB_CAP_ENUM_ARCHIVE,&event,sizeof event);
        src::current=nullptr;
        current=nullptr;
        return ok && !exchange.invalid && !request.invalid && pass.published()==receipt &&
            plan.matches() && unique_types::registryMatches(plan.base,plan.l,registry);
    };
    if (!invoke(NMB_ENUM_STAGE) || !exchange.copied || !request.submitted || exchange.submitted) return {};
    if (request.size) {
        unique_types::Addition tail[limit]{};
        for (uint32_t i=0;i<request.size;++i) tail[i]={request.rows[i].name,request.rows[i].id};
        if (!plan.extend({tail,request.size},registry)) {
            if (!plan.restored) src::enabled=false;
            return {};
        }
        module_parent::typeCount.store(plan.count,std::memory_order_release);
    }
    if (pass.published()!=receipt || !invoke(NMB_ENUM_CONFIRM) || !exchange.submitted) return {};
    if (!exchange.output.bytes.empty()) records.insert_or_assign(owner,std::move(exchange.output));
    if ((!records.empty() || field.status==sd::FieldStatus::Present) &&
        !sd::Encode(records,result->envelope)) return {};
    return result;
}
} // namespace nmb::enum_archive
