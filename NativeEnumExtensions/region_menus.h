#pragma once
#include "region_mapping.h"
#include <algorithm>
#include <map>

namespace nee::saved {
// Values only. No native vector headers, padding or global IsLocked byte.
struct MenuButton {
    std::uint32_t building{};
    std::uint8_t productionChain{};
    bool operator==(const MenuButton&) const = default;
};
struct RegionMenu {
    std::uint64_t lockPosition{};
    std::array<MenuButton,9> buttons{};
    std::vector<MenuButton> left, right;
    bool editPin(bool useLeft,std::int32_t index,MenuButton button) {
        auto& pins=useLeft ? left : right;
        if (index<0 || static_cast<std::size_t>(index)>=pins.size()) return false;
        pins[static_cast<std::size_t>(index)]=button;
        return true;
    }
    bool operator==(const RegionMenu&) const = default;
};

// Resolved asset properties. An absent wheel entry leaves its slot alone.
// A resolved zero GUID has different semantics from an absent entry.
struct MenuDefaults {
    using Slot=std::optional<std::uint32_t>;
    std::span<const Slot> wheel,left,right;
};

inline void ApplyMenuDefaults(RegionMenu& menu,const MenuDefaults& defaults) {
    for (std::size_t i=0;i<std::min(menu.buttons.size(),defaults.wheel.size());++i)
        if (defaults.wheel[i]) menu.buttons[i]={*defaults.wheel[i],0};
    auto append=[](auto& pins,auto entries) {
        for (const auto& entry:entries)
            if (entry) pins.push_back({*entry,0});
    };
    append(menu.left,defaults.left);
    append(menu.right,defaults.right);
}

// The profile pass needs both properties. Its original lookup checks
// property 3 on the current GUID, independently of the fallback asset.
template<class Valid>
void RepairMenu(RegionMenu& menu,const MenuDefaults& defaults,Valid valid) {
    using Entries=std::span<const MenuDefaults::Slot>;
    ApplyMenuDefaults(menu,{{},menu.left.empty()?defaults.left:Entries{},
                               menu.right.empty()?defaults.right:Entries{}});
    for (std::size_t i=0;i<std::min(menu.buttons.size(),defaults.wheel.size());++i) {
        const auto guid=menu.buttons[i].building;
        if (guid && valid(guid)) continue;
        if (defaults.wheel[i]) menu.buttons[i]={*defaults.wheel[i],0};
    }
}

struct SavedMenu {
    std::uint32_t peer, regionId;
    RegionMenu value;
    bool operator==(const SavedMenu&) const = default;
};

// Encode only strictly ordered (peer, saved region ID) pairs. A record
// without menus retains the original directory encoding. Failures leave
// all outputs intact.
bool LegacyMenusFit(std::span<const SavedMenu> menus,bool allocations,bool trees);
Status EncodeWorld(const Directory& unique, const Directory& regions,
                   std::span<const SavedMenu> menus, Reserved reserved, Bytes& output,
                   const Directory& allocations = {}, const Directory& freeAreas = {},
                   const Directory& overlaps = {}, const Directory& exclusives = {});
Status DecodeWorld(std::span<const std::uint8_t> bytes, Reserved reserved,
                   Directory& unique, Directory& regions, std::vector<SavedMenu>& menus,
                   Directory* allocations = nullptr, Directory* freeAreas = nullptr,
                   Directory* overlaps = nullptr, Directory* exclusives = nullptr);

enum class MenuAction { Pin, Button, Position };
struct PinEdit {
    std::uint32_t peer,ordinal;
    bool left;
    std::int32_t index;
    MenuButton button;
    MenuAction kind=MenuAction::Pin;
    std::uint64_t position{};
    bool apply(RegionMenu& menu) const {
        if (kind==MenuAction::Pin) return !position && menu.editPin(left,index,button);
        if (left || button.productionChain) return false;
        if (kind==MenuAction::Button) {
            if (position || index<0 || static_cast<std::size_t>(index)>=menu.buttons.size()) return false;
            // Both native stores leave the adjacent chain byte untouched.
            menu.buttons[static_cast<std::size_t>(index)].building=button.building;
            return true;
        }
        if (kind!=MenuAction::Position || index || button.building) return false;
        menu.lockPosition=position;
        return true;
    }
};

// The host supplies the latest confirmed record, not the original load
// input. It can already contain IDs allocated during this generation.
class MenuEditor {
    const std::uint64_t generation_,receipt_;
    const RegionMapping mapping_;
    const Directory unique_, allocations_, freeAreas_, overlaps_, exclusives_;
public:
    MenuEditor(std::uint64_t generation,std::uint64_t receipt,const RegionMapping& mapping,
               const Directory& unique,const Directory& allocations={},const Directory& freeAreas={},
               const Directory& overlaps={},const Directory& exclusives={})
        : generation_(generation),receipt_(receipt),mapping_(mapping),unique_(unique),allocations_(allocations),freeAreas_(freeAreas),overlaps_(overlaps),exclusives_(exclusives) {}
    bool editNamed(std::uint64_t generation,std::uint64_t receipt,
                   std::span<const std::uint8_t> input,Reserved reserved,
                   std::string_view owner,std::string_view name,PinEdit edit,Bytes& output) const {
        return updateNamed(generation,receipt,input,reserved,owner,name,edit.peer,false,
                           [&](RegionMenu& value,bool){return edit.apply(value);},output);
    }
    bool editPin(std::uint64_t generation,std::uint64_t receipt,
                 std::span<const std::uint8_t> input,Reserved reserved,PinEdit edit,Bytes& output) const {
        return update(generation,receipt,input,reserved,edit.peer,edit.ordinal,false,
                      [&](RegionMenu& value,bool){return edit.apply(value);},output);
    }
    template<class Apply>
    bool updateNamed(std::uint64_t generation,std::uint64_t receipt,
                     std::span<const std::uint8_t> input,Reserved reserved,
                     std::string_view owner,std::string_view name,std::uint32_t peer,
                     bool create,Apply apply,Bytes& output) const {
        const auto key=registration::NameKey(name);
        for (const auto& entry:mapping_.Process()) {
            if (entry.definition.modId!=owner || registration::NameKey(entry.definition.name)!=key)
                continue;
            return update(generation,receipt,input,reserved,peer,entry.ordinal,create,apply,output);
        }
        return false;
    }
private:
    template<class Apply>
    bool update(std::uint64_t generation,std::uint64_t receipt,
                std::span<const std::uint8_t> input,Reserved reserved,
                std::uint32_t peer,std::uint32_t ordinal,bool create,Apply apply,Bytes& output) const {
        if (!generation || !receipt || generation!=generation_ || receipt!=receipt_) return false;
        auto saved=mapping_.WriteOrdinal(ordinal);
        if (!saved || peer>=16 || ordinal<RegionMapping::Names.size()) return false;
        Directory unique,regions,allocations,freeAreas,overlaps,exclusives;
        std::vector<SavedMenu> rows;
        if (DecodeWorld(input,reserved,unique,regions,rows,&allocations,&freeAreas,&overlaps,&exclusives)!=Status::Ok ||
            allocations!=allocations_ || freeAreas!=freeAreas_ || overlaps!=overlaps_ || exclusives!=exclusives_ ||
            unique!=unique_ || regions!=mapping_.Saved()) return false;
        // The serialized key uses the saved ID even if process order changed.
        const auto key=std::pair{peer,saved->id};
        auto row=std::lower_bound(rows.begin(),rows.end(),key,[](const SavedMenu& item,auto target) {
            return std::pair{item.peer,item.regionId}<target;
        });
        const bool exists=row!=rows.end() && row->peer==peer && row->regionId==saved->id;
        if (!exists && !create) return false;
        RegionMenu value=exists?row->value:RegionMenu{};
        if (!apply(value,exists)) return false;
        if (exists && value==row->value) {
            // Keep the exact original format for read-only requests and no-ops.
            Bytes unchanged(input.begin(),input.end());
            output.swap(unchanged);
            return true;
        }
        if (exists) row->value=std::move(value);
        else rows.insert(row,{peer,saved->id,std::move(value)});
        return EncodeWorld(unique,regions,rows,reserved,output,allocations,freeAreas,overlaps,exclusives)==Status::Ok;
    }
};

// Hold the mapping with the rows for one world. Native peers stay in
// their original order. Only extra regions belong to this collection.
class RegionMenus {
    using Key=std::pair<std::uint32_t,std::uint32_t>;
    RegionMapping mapping_;
    std::map<Key,RegionMenu> rows_;
    explicit RegionMenus(const RegionMapping& mapping) : mapping_(mapping) {}
public:
    static constexpr std::uint32_t peers=16;
    static constexpr std::size_t first=RegionMapping::Names.size();

    static std::optional<RegionMenus> Restore(const RegionMapping& mapping,
                                              std::span<const SavedMenu> input) {
        if (input.size()>peers*(RegionMapping::Width-first)) return std::nullopt;
        RegionMenus result(mapping);
        for (const auto& row:input) {
            // ReadId excludes newly assigned IDs absent from the source save.
            const auto mapped=mapping.ReadId(row.regionId);
            if (row.peer>=peers || !mapped || mapped->ordinal<first ||
                !result.rows_.try_emplace(Key{row.peer,mapped->ordinal},row.value).second)
                return std::nullopt;
        }
        return result;
    }

    const RegionMenu* find(std::uint32_t peer,std::uint32_t ordinal) const & {
        const auto row=rows_.find({peer,ordinal});
        return row==rows_.end() ? nullptr : &row->second;
    }
    const RegionMenu* find(std::uint32_t,std::uint32_t) const && =delete;

    bool set(std::uint32_t peer,std::uint32_t ordinal,RegionMenu value) {
        if (peer>=peers || ordinal<first || !mapping_.WriteOrdinal(ordinal)) return false;
        rows_.insert_or_assign({peer,ordinal},std::move(value));
        return true;
    }

    // Editing a pin never creates a row or changes the slot count. Vanilla
    // redirects unknown regions to ordinal 1, which cannot own an extra pin.
    bool editPin(std::uint32_t peer,std::uint32_t ordinal,bool left,
                 std::int32_t index,MenuButton button) {
        auto row=rows_.find({peer,ordinal});
        return row!=rows_.end() && row->second.editPin(left,index,button);
    }

    std::optional<std::vector<SavedMenu>> capture() const {
        std::vector<SavedMenu> result;
        result.reserve(rows_.size());
        for (const auto& [key,value]:rows_) {
            const auto row=mapping_.WriteOrdinal(key.second);
            if (!row) return std::nullopt;
            result.push_back({key.first,row->id,value});
        }
        // Stable order even if process slots were assigned in reverse.
        std::sort(result.begin(),result.end(),[](const auto& a,const auto& b) {
            return Key{a.peer,a.regionId}<Key{b.peer,b.regionId};
        });
        return result;
    }
};
}
