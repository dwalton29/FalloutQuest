#pragma once
#include <string>
namespace fqpreview {
// Fallout3.exe sKarmicTitle defaults for the supported base-game levels.
inline std::string Level(uint32_t level,float karma){
    if(level<1 || level>20)return {};
    static constexpr const char* titles[3][20]={
        {
            "Vault Delinquent","Vault Outlaw","Opportunist","Plunderer",
            "Fat Cat","Marauder","Pirate of the Wastes","Reaver",
            "Urban Invader","Ne'er-do-well","Capitol Crimelord","Defiler",
            "Vault Boogeyman","Harbinger of War","Urban Superstition","Villain of the Wastes",
            "Fiend","Wasteland Destroyer","Evil Incarnate","Scourge of Humanity",
        },
        {
            "Vault Dweller","Vault Renegade","Seeker","Wanderer",
            "Citizen","Adventurer","Vagabond of the Wastes","Mercenary",
            "Urban Ranger","Observer","Capitol Councilor","Keeper",
            "Vault Descendant","Pinnacle of Survival","Urban Myth","Strider of the Wastes",
            "Beholder","Wasteland Watcher","Super-Human","Paradigm of Humanity",
        },
        {
            "Vault Guardian","Vault Martyr","Sentinel","Defender",
            "Dignitary","Peacekeeper","Ranger of the Wastes","Protector",
            "Urban Avenger","Exemplar","Capitol Crusader","Paladin",
            "Vault Legend","Ambassador of Peace","Urban Legend","Hero of the Wastes",
            "Paragon","Wasteland Savior","Saint","Last, Best Hope of Humanity",
        },
    };
    return "Level "+std::to_string(level)+": "+titles[karma<=-250?0:karma>=250?2:1][level-1];
}
}
