#pragma once
#include "participant_profiles.h"
#include "region_pool_xml.h"

namespace nmb::participant {
// Private companion for the nested ThirdPartyStateMapping. The caller
// supplies the matching parent or a snapshot of the native row default.
class MusicRows {
    std::array<uint32_t,candidates.count> choices_{};
public:
    uint32_t choice(uint16_t id) const noexcept {
        const auto index=id-candidates.firstOrdinal;
        return index<choices_.size()?choices_[index]:0;
    }

    // Start at MusicSoundConfig. The native reader copies the resolved
    // parent or the complete ThirdPartyMusic default before entering XML.
    // Even an omitted group must replace stale choices on a second pass.
    bool readConfig(unsigned char* image,unsigned char* reader,const MusicRows& inherited) {
        if (!image || !reader || !reader[0x91]) return false;
        using Xml=region::replacements::XmlColumns;
        auto enter=reinterpret_cast<decltype(Xml::enter)>(image+0x8c250);
        region::PoolCursor cursor(reader);
        auto next=inherited;
        if (enter(reader,"ThirdPartyMusic",0)) {
            if (!next.read(image,reader,&inherited,0) || !Xml::leave(reader)) return false;
        }
        if (!cursor.restored()) return false;
        *this=next;
        return true;
    }

    bool read(unsigned char* image,unsigned char* reader,const MusicRows* parent,uint32_t fallback) {
        if (!image || !reader || !reader[0x91]) return false;
        using Xml=region::replacements::XmlColumns;
        auto enter=reinterpret_cast<decltype(Xml::enter)>(image+0x8c250);
        auto number=reinterpret_cast<decltype(Xml::number)>(image+0x90840);
        region::PoolCursor cursor(reader);
        // Missing group leaves the result of the outer reset unchanged.
        if (!enter(reader,"ThirdPartyStateMapping",0)) return cursor.restored();
        auto next=choices_;
        for (size_t i=0;i<next.size();++i) {
            next[i]=parent?parent->choices_[i]:fallback;
            char name[16]{};
            if (!candidates.name(i,name)) return false;
            if (enter(reader,name,0)) {
                number(reader,"ThirdParty_StateChoice",&next[i]);
                if (!Xml::leave(reader)) return false;
            }
        }
        if (!Xml::leave(reader) || !cursor.restored()) return false;
        choices_=next;
        return true;
    }
};
}
