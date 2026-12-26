#pragma once
#include "flag_mapping.h"

namespace nee::saved {
// Original XML IDs in native name order, including all intervening gaps.
// Only the first QWORD is covered by the current consumer audit and tests.
struct ItemAllocationStock {
    using Mask=std::uint64_t;
    static constexpr Family family=Family::ItemAllocation;
    static constexpr std::array<const char*,43> Names{
        "None","RadiusBuilding","GuildHouse","TownHall","HarborOffice","Headquarter",
        "Culture","Zoo","BotanicGarden","Museum","Ship","SailShip","SteamShip",
        "Expedition","Warship","Tradeship","DivingVessel","Pavilion","AirShip",
        "Lodge","BuildPermit","Dockland","AarhantShip",
        "Mod1","Mod2","Mod3","Mod4","Mod5","Mod6","Mod7","Mod8","Mod9","Mod10",
        "Mod11","Mod12","Mod13","Mod14","Mod15","Mod16","Mod17","Mod18","Mod19","Mod20"};
    static constexpr std::array<std::uint32_t,43> Ids{
        0,1,2,3,4,17,5,6,7,8,9,10,11,12,27,28,29,30,31,33,34,35,36,
        37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56};
};
using ItemAllocationMapping=FlagMapping<ItemAllocationStock>;
}
