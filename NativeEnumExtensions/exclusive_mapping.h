#pragma once
#include "saved_directory.h"
#include <array>

namespace nee::saved {
// Item stores the ordinal as a WORD. The 80 stock names use IDs through 84.
class ExclusiveMapping {
    Mapping mapping_;
public:
    static constexpr std::array Names{
        "None","Specialist","Gear","Sail","Motor","Captain","Priest","Navigator","Doctor","Craftsman",
        "Hunter","Police","Diplomat","AutoAttackProjectile","FactoryAct","CleanAirAct","AdministrationAct",
        "EntertainmentAct","ResearchAct","EducationAct","Ordinance","EconomyAct","PublicHealthAct",
        "FirePreventionAct","PublicGatheringAct","ChildRightsAct","HumanRightsAct","AlcoholAct",
        "AlcoholTaxesAct","SecularizationAct","TaxesManagementAct","WorkingConditionsAct","CharityEdict",
        "AmnestyEdict","TourismAdCampaign","NatalityRegulationEdict","WomenRightsAct","Flag","TradingTaxBill",
        "Telescopes","Newspaper","Propaganda","EconomicDoctrine","AnarchyEssay","Sonar","Diver","DivingBell",
        "Cables","Canons","GGJDistillery","GGJWasteManagement","GGJCoralPlants","GGJIndustrialAirFilters",
        "GGJFertilizer","GGJSoilSampler","GGJLocalGarden","GGJEnactments","GGJRecyclingSpecialists",
        "GGJPondPlants","GGJUrbanPlants","Mod1","Mod2","Mod3","Mod4","Mod5","Mod6","Mod7","Mod8",
        "Mod9","Mod10","Mod11","Mod12","Mod13","Mod14","Mod15","Mod16","Mod17","Mod18","Mod19","Mod20"};
    static constexpr unsigned Width=0xffff;
    Status Build(const Directory& saved,const Directory& process,std::span<const Definition> active) {
        return Mapping::Build(saved,process,active,Names,mapping_,Family::SocketExclusiveGroup);
    }
    const Directory& Saved() const { return mapping_.Saved(); }
    const Directory& Process() const { return mapping_.Process(); }
    std::optional<Numbers> ReadOrdinal(std::uint32_t value) const { return mapping_.ReadOrdinal(value); }
    std::optional<Numbers> WriteOrdinal(std::uint32_t value) const { return mapping_.FromProcessOrdinal(value); }
};
}
