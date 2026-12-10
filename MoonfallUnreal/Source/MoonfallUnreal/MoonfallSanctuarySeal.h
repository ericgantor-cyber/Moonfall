#pragma once
#include "MoonfallChampionLegacy.h"
#include "MoonfallLunarRuneReward.h"
#include <string_view>
namespace MoonfallSanctuarySeal {
inline constexpr std::string_view Ids[6]={"waystation_ashen","waystation_moonveil","waystation_hollows","waystation_foundry","waystation_frost","waystation_eclipse"};
constexpr int Region(std::string_view Id){
 for(int R=0;R<6;++R)if(Ids[R]==Id)return R;
 return -1;
}
constexpr const char* Clue(int R){
 return R==0?"Readied spell: what turns wood to ash?":R==1?"Readied spell: what grows from soil?":
 R==2?"Readied spell: what dispels a magic ward?":R==3?"Readied spell: what splits the sky with thunder?":
 R==4?"Readied spell: what freezes running water?":R==5?"Readied spell: what pierces a ward in eclipse?":"";
}
constexpr bool Valid(int Seals,int Paid){return Seals>=0&&Seals<=63&&Paid>=0&&Paid<=63&&(Seals&~Paid)==0;}
constexpr bool Solve(int RegionId,int Spell,int Seals,int Won,int Paid){
 return Valid(Seals,Paid)&&MoonfallChampionLegacy::RelicAwakened(Won,Paid,RegionId)
  &&!(Seals&MoonfallChampionLegacy::Bit(RegionId))&&Spell==MoonfallChampionLegacy::RelicSchool(RegionId);
}
constexpr auto Reward(int R){return MoonfallRuneSockets::AtQuality(MoonfallLunarRune::ForRegion(R),3);}
static_assert(Region("waystation_frost")==4&&Region("sanctuary_firstlight")==-1);
static_assert(Solve(0,0,0,1,1)&&!Solve(0,1,0,1,1)&&!Solve(0,0,1,1,1)&&!Solve(0,0,0,1,0));
static_assert(!Valid(1,0)&&MoonfallRuneSockets::RuneQuality(Reward(4))==3);
}
