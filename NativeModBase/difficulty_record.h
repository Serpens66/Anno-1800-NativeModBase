#pragma once
#include "enum_archive.h"

namespace nmb::enum_archive::difficulty {
// One synchronous exchange with the module. The host knows slot indices
// and the envelope format but does not interpret any module record bytes.
struct Exchange {
    const sd::Record* input{};
    sd::Record output{1,{}};
    DifficultyValues choices{};
    bool copied{},submitted{},invalid{};
    inline static thread_local Exchange* active{};
    static int reject() noexcept {
        if (active) active->invalid=true;
        return 0;
    }
    static int __cdecl copy(void* dest,uint32_t size) noexcept {
        auto x=active;
        if (!x || !x->input || x->copied || x->invalid || !dest ||
            size!=x->input->bytes.size()) return reject();
        std::memcpy(dest,x->input->bytes.data(),size);
        x->copied=true;
        return 1;
    }
    static int __cdecl submit(const void* data,uint32_t size) noexcept {
        auto x=active;
        if (!x || x->input || x->submitted || x->invalid || !data || !size ||
            size>NMB_ENUM_RECORD_LIMIT) return reject();
        try { x->output.bytes.resize(size); } catch (...) { return reject(); }
        if (!unique_types::read(data,x->output.bytes.data(),size)) return reject();
        x->submitted=true;
        return 1;
    }
    static int __cdecl restore(const int16_t* data,uint32_t count) noexcept {
        auto x=active;
        if (!x || !x->input || !x->copied || x->submitted || x->invalid ||
            !data || count!=x->choices.size() ||
            !unique_types::read(data,x->choices.data(),sizeof x->choices)) return reject();
        for (auto index:x->choices) if (index<-1) return reject();
        x->submitted=true;
        return 1;
    }
};

// The caller owns an unpublished candidate. Never edit a loaded envelope,
// even if the current content supplies fewer choices than the saved version.
inline bool stage(Lease& directory,const std::string& module,
                  const DifficultyValues* fresh,src::Dispatch send) noexcept {
    if (!directory || directory->opaque || directory->difficulty || !directory->generation ||
        !directory->receipt || !ValidModuleId(module) || !send || current || src::current ||
        Exchange::active || (!directory->recordOwner.empty() && directory->recordOwner!=module)) return false;
    const auto original=directory;
    try {
        sd::Records records;
        if (!directory->envelope.empty() && !sd::Decode(directory->envelope,records)) return false;
        const auto row=records.find(module);
        Exchange pass;
        pass.choices.fill(-1);
        NmbDifficultyRecord request{};
        request.size=sizeof request;
        request.version=NMB_ENUM_ARCHIVE_VERSION;
        request.generation=directory->generation;
        request.source_sequence=directory->receipt;
        bool needed=false;
        if (fresh) {
            if (row!=records.end()) return false;
            for (auto index:*fresh) {
                if (index<-1) return false;
                if (index>=0) needed=true;
            }
            pass.choices=*fresh;
            request.mode=NMB_DIFFICULTY_NEW;
            request.submit_record=Exchange::submit;
        } else if (row!=records.end()) {
            const auto& record=row->second;
            if (record.version!=1 || record.bytes.empty() ||
                record.bytes.size()>NMB_ENUM_RECORD_LIMIT) return false;
            needed=true;
            pass.input=&record;
            request.mode=NMB_DIFFICULTY_LOAD;
            request.bytes=static_cast<uint32_t>(record.bytes.size());
            request.copy_record=Exchange::copy;
            request.submit_choices=Exchange::restore;
        }
        if (needed) {
            std::copy(pass.choices.begin(),pass.choices.end(),request.choices);
            Exchange::active=&pass;
            const auto delivered=send(NMB_CAP_FIXED_DIFFICULTY,&request,sizeof request);
            Exchange::active=nullptr;
            if (directory!=original || !delivered || pass.invalid || !pass.submitted) return false;
        }
        auto next=std::make_shared<Directory>(*directory);
        if (needed && fresh) {
            records.emplace(module,std::move(pass.output));
            if (!sd::Encode(records,next->envelope)) return false;
        }
        next->difficulty=pass.choices;
        directory=std::move(next);
        return true;
    } catch (...) { return false; }
}
}
