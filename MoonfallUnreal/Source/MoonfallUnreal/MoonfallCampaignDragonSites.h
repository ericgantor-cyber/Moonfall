#pragma once
#include "MoonfallDragonProfiles.h"
namespace MoonfallCampaignDragons {
struct FSite { int Profile; const char* Region; const char* Lair; int Level; };
inline constexpr FSite Sites[]={
 {39,"Ashen Wilds","Cinderwatch Roost",8},
 {8,"Moonveil Forest","Briarwatch Hollow",12},
 {27,"Hollow Depths","Deepstone Terrace",18},
 {12,"Iron Foundry","Ironwing Forge",24},
 {32,"Frostbound Reach","Whitefang Ridge",30},
 {14,"Eclipse Wastes","Spectral Crown",36}
};
inline constexpr int Count=sizeof(Sites)/sizeof(Sites[0]);
constexpr const FSite* Get(int Zone){return Zone>=0&&Zone<Count?&Sites[Zone]:nullptr;}
constexpr float CenterX(int Zone){return (float(Zone*5+2)-14.5f)*1350.f;}
constexpr float LairY=2000.f;
constexpr float RoadY=-2500.f;
constexpr bool Valid(){
 for(int I=0;I<Count;++I){
  const auto& S=Sites[I];
  if(!MoonfallDragons::Profile(S.Profile)||!S.Region||!*S.Region||!S.Lair||!*S.Lair||S.Level<1)return false;
  if(I&&CenterX(I)-CenterX(I-1)<3600.f)return false;
  for(int J=0;J<I;++J)if(S.Profile==Sites[J].Profile)return false;
 }
 return Count==6;
}
static_assert(Valid(),"One separate dragon site per campaign region");
}
