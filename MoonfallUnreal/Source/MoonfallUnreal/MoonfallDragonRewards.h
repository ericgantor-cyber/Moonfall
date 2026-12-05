#pragma once
#include "MoonfallDragonProfiles.h"
namespace MoonfallDragonRewards {
struct FReward { const char* Material; const char* Crafted; const char* Description; int KillQuantity,ReportQuantity,Cost; };
inline constexpr FReward Rewards[]={
 {"Blood dragon scales","Crimson Fang Talisman","Blood-carved hunting relic",4,2,4},
 {"Celestial scales","Starforged Circlet","Celestial hunter's ceremonial circlet",5,2,5},
 {"Abyssal scales","Voidheart Focus","Abyssal crystal focus",5,3,5},
 {"Bone dragon shards","Ossuary Ward","Carved bone ward",4,2,4},
 {"Eclipse scales","Twilight Sigil","Shadow-meridian sigil",6,2,6},
 {"Infernal scales","Hellforged Emblem","Hellforge emblem",5,2,5},
 {"Ancient moon scales","Silver Moon Pendant","Lunar hunter's pendant",5,3,5},
 {"Temporal scales","Hourglass Charm","Chronal hunter's charm",5,2,5},
 {"Thornback scales","Briar Ward","Thornback hunter's relic",4,2,4},
 {"Prismatic scales","Prismatic Lens","Prismatic hunter's relic",5,2,5},
 {"Plague scales","Blightward Charm","Plague hunter's relic",6,2,6},
 {"Dreamweaver scales","Dreamstone Pendant","Dreamweaver hunter's relic",4,2,4},
 {"Ironhide scales","Ironheart Medallion","Ironhide hunter's relic",5,2,5},
 {"Thundercrest scales","Thunder Crest Brooch","Thundercrest hunter's relic",6,2,6},
 {"Spectral scales","Ghostlight Focus","Spectral hunter's relic",4,2,4},
 {"Ashen scales","Cinder Crown","Ashen hunter's relic",5,2,5},
 {"Tidefang scales","Tide Pearl Pendant","Tidefang hunter's relic",4,2,4},
 {"Amber scales","Amber Eye Charm","Amber hunter's relic",5,2,5},
 {"Glacier scales","Glacier Ward","Glacier hunter's relic",6,2,6},
 {"Runebound scales","Runebound Focus","Runebound hunter's relic",4,2,4},
 {"Sandglass scales","Sandglass Lens","Sandglass hunter's relic",5,2,5},
 {"Verdant scales","Elder Seed Charm","Verdant hunter's relic",6,2,6},
 {"Obsidian scales","Obsidian Aegis","Obsidian hunter's relic",4,2,4},
 {"Soulfire scales","Soulfire Lantern Relic","Soulfire hunter's relic",5,2,5},
 {"Mistwing scales","Veil Pendant","Mistwing hunter's relic",4,2,4},
 {"Gravefire scales","Gravefire Lantern","Gravefire hunter's relic",5,2,5},
 {"Aurora scales","Aurora Circlet","Aurora hunter's relic",6,2,6},
 {"Deepstone scales","Monolith Ward","Deepstone hunter's relic",4,2,4},
 {"Comet scales","Comet Talisman","Comet hunter's relic",5,2,5},
 {"Dreadwing scales","Dread Crest","Dreadwing hunter's relic",6,2,6},
 {"Pearl scales","Pearl Crown Charm","Pearl hunter's relic",4,2,4},
 {"Duskwind scales","Duskwing Brooch","Duskwind hunter's relic",5,2,5},
 {"Hoarfrost scales","White Keep Ward","Hoarfrost hunter's relic",6,2,6},
 {"Rotfang scales","Carrion Talisman","Rotfang hunter's relic",4,2,4},
 {"Jade scales","Jade Canopy Pendant","Jade hunter's relic",5,2,5},
 {"Sunspire scales","Sunspire Focus","Sunspire hunter's relic",6,2,6},
 {"Leviathan scales","Leviathan Aegis","Leviathan hunter's relic",4,2,4},
 {"Nightglass scales","Midnight Mirror","Nightglass hunter's relic",5,2,5},
 {"Coral scales","Coral Crown Pendant","Coral hunter's relic",4,2,4},
 {"Wildfire scales","Wildfire Charm","Wildfire hunter's relic",5,2,5},
 {"Quartz scales","Quartz Lens","Quartz hunter's relic",6,2,6},
 {"Gravemaw scales","Gravemaw Ward","Gravemaw hunter's relic",4,2,4},
 {"Bramble scales","Brambleheart Talisman","Bramble hunter's relic",5,2,5},
 {"Skyforge scales","Skyforge Medallion","Skyforge hunter's relic",6,2,6},
 {"Starveil scales","Astral Jewel","Starveil hunter's relic",4,2,4},
 {"Malachite scales","Malachite Sigil","Malachite hunter's relic",5,2,5}
};
constexpr const FReward* Get(int Id){return MoonfallDragons::Profile(Id)?&Rewards[Id]:nullptr;}
// Basis points: only one equipped hunt relic contributes at a time.
struct FBonuses { int Crit,Haste,Mastery,Versatility,Armor,Mana,Stamina; };
inline constexpr FBonuses Bonuses[]={
 {350,0,0,100,0,0,0},
 {200,0,350,0,0,0,0},
 {0,0,450,0,0,250,0},
 {0,0,0,0,400,0,250},
 {250,300,0,0,0,0,0},
 {0,0,0,300,0,0,500},
 {0,0,200,0,0,800,0},
 {0,450,0,0,0,0,300},
 {0,0,0,250,300,0,0},
 {300,0,250,0,0,0,0},
 {0,0,0,200,0,500,0},
 {0,350,0,0,0,600,0},
 {0,0,0,0,500,0,250},
 {250,400,0,0,0,0,0},
 {0,0,450,0,0,350,0},
 {0,0,0,350,0,0,450},
 {0,0,0,200,0,400,0},
 {200,0,0,0,250,0,0},
 {0,0,0,0,400,0,300},
 {0,0,350,0,0,400,0},
 {200,300,0,0,0,0,0},
 {0,0,0,250,0,0,400},
 {0,0,0,200,500,0,0},
 {0,350,350,0,0,0,0},
 {0,200,0,0,0,300,0},
 {250,0,0,250,0,0,0},
 {0,0,350,0,0,450,0},
 {0,0,0,0,500,0,300},
 {300,400,0,0,0,0,0},
 {0,0,0,350,0,0,500},
 {0,0,0,150,0,350,0},
 {150,300,0,0,0,0,0},
 {0,0,0,0,400,0,250},
 {250,0,0,200,0,0,0},
 {0,0,0,250,0,0,400},
 {0,0,350,0,0,500,0},
 {0,0,0,200,500,0,0},
 {0,350,400,0,0,0,0},
 {0,0,0,150,0,350,0},
 {250,0,0,0,0,0,350},
 {0,0,350,0,0,300,0},
 {0,0,0,0,500,0,300},
 {0,0,0,250,0,0,400},
 {0,350,300,0,0,0,0},
 {0,0,400,0,0,500,0},
 {250,0,0,350,0,0,0}
};
constexpr FBonuses Bonus(int Id){return Get(Id)?Bonuses[Id]:FBonuses{};}
static_assert(sizeof(Bonuses)/sizeof(Bonuses[0])==MoonfallDragons::Count,"Relic bonus catalog");
constexpr bool ValidBonuses(){
 for(const auto& B:Bonuses) {
  const int Values[]={B.Crit,B.Haste,B.Mastery,B.Versatility,B.Armor,B.Mana,B.Stamina};
  int Active=0;
  for(int V:Values){if(V<0||V>800)return false;if(V>0)++Active;}
  if(Active!=2)return false;
 }
 return true;
}
static_assert(ValidBonuses(),"Two bounded stat bonuses per relic");
constexpr bool Valid(){
 for(const auto& R:Rewards)
  if(!*R.Material||!*R.Crafted||!*R.Description||R.KillQuantity<1||R.ReportQuantity<1||R.Cost<1||R.Cost>R.KillQuantity||R.KillQuantity+R.ReportQuantity>12)return false;
 return true;
}
static_assert(sizeof(Rewards)/sizeof(Rewards[0])==MoonfallDragons::Count&&Valid(),"Stable reward catalog");
}
