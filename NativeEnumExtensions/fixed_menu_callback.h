#pragma once
#include "fixed_region_menus.h"
#include "menu_requests.h"
#include <charconv>
#include <cstring>

namespace nee {
// The host pins one world and verifies the displayed Region asset. The
// consumer receives only its fixed name, peer and copied values.
inline bool FixedMenuCallback(const void* payload,uint32_t size) noexcept {
    try {
        if (!payload) return false;
        NmbEnumMenu menu{};
        NmbEnumWheel wheel{};
        NmbEnumPin pin{};
        if (size==sizeof menu) {
            std::memcpy(&menu,payload,sizeof menu);
            if (!ValidMenuRequest(menu)) return false;
            pin=menu.target;
        } else if (size==sizeof wheel) {
            std::memcpy(&wheel,payload,sizeof wheel);
            if (!NmbValidWheelEdit(&wheel)) return false;
            pin=wheel.target;
        } else if (size==sizeof pin) {
            std::memcpy(&pin,payload,sizeof pin);
        } else return false;

        const auto& pass=pin.header;
        if (pass.size!=size || pass.version!=NMB_ENUM_ARCHIVE_VERSION ||
            pass.phase!=NMB_ENUM_FIXED_MENU || pass.registered || !pass.generation || !pass.source_sequence ||
            pass.entry || pass.extend || !pass.copy_record || !pass.freeze ||
            pass.bytes>NMB_ENUM_RECORD_LIMIT || pass.record_version!=(pass.bytes?1u:0u) ||
            pin.peer>=16 || pin.left>1 || pin.index<0 || pin.reserved || pin.owner[0]) return false;
        const auto end=static_cast<const char*>(std::memchr(pin.name,0,sizeof pin.name));
        if (!end || end-pin.name<4 || std::memcmp(pin.name,"Mod",3) || pin.name[3]=='0') return false;
        uint32_t number{};
        auto parsed=std::from_chars(pin.name+3,end,number);
        if (parsed.ec!=std::errc{} || parsed.ptr!=end || !nmb::fixed_slots::regions.contains(number)) return false;

        saved::Bytes bytes(pass.bytes),output;
        if (pass.copy_record(pass.bytes?bytes.data():nullptr,pass.bytes)!=1) return false;
        std::optional<std::span<const uint8_t>> input;
        if (pass.bytes) input=bytes;
        // Mod4 is ordinal 8 and FileDB ID 12. The two are not interchangeable.
        const auto id=nmb::fixed_slots::firstRegionId+(number-nmb::fixed_slots::regions.firstNumber);
        if (size==sizeof menu) {
            saved::RegionMenu result;
            auto apply=[&](saved::RegionMenu& value,bool exists) {
                if (!ApplyMenu(menu,value,exists)) return false;
                result=value;
                return true;
            };
            if (!saved::UpdateFixedMenu(input,pin.peer,id,menu.mode!=NMB_MENU_LOOKUP,apply,output) ||
                !SubmitMenu(menu,result)) return false;
        } else {
            saved::PinEdit edit{pin.peer,number+4,pin.left!=0,pin.index,{pin.building,pin.production_chain}};
            if (size==sizeof wheel) {
                edit.kind=wheel.operation==NMB_WHEEL_BUTTON?saved::MenuAction::Button:saved::MenuAction::Position;
                edit.position=wheel.position;
            }
            if (!saved::UpdateFixedMenu(input,pin.peer,id,false,
                [&](saved::RegionMenu& value,bool exists){return exists && edit.apply(value);},output)) return false;
        }
        return pass.freeze(output.data(),static_cast<uint32_t>(output.size()),nullptr,0)==1;
    } catch (...) { return false; }
}
}
