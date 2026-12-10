#pragma once
#include "MoonfallGearAdvisorPolicy.h"
#include "MoonfallLivingSimulation.h"
namespace MoonfallChampionLegacy {
constexpr bool Valid(int Won,int Paid){return Won>=0&&Won<=63&&Paid>=0&&Paid<=63&&(Paid&~Won)==0;}
constexpr int Bit(int Region){return Region>=0&&Region<6?1<<Region:0;}
constexpr int Pending(int Won,int Paid){
 if(!Valid(Won,Paid))return -1;
 for(int R=0;R<6;++R)if((Won&~Paid)&Bit(R))return R;
 return -1;
}
constexpr int Count(int Mask){
 if(Mask<0||Mask>63)return 0;
 int N=0;for(int R=0;R<6;++R)if(Mask&Bit(R))++N;return N;
}
// The hunt remains available even after all five local dungeons are cleared.
constexpr bool HuntReady(int Level,int Victories,int Won,int Region){
 return Level>=10&&Level<=100&&Victories>=2&&Victories<=5&&Won>=0&&Won<=63&&Bit(Region)&&!(Won&Bit(Region));
}
// Five phases after the surge, allowing the first safe weather in every region.
constexpr bool HuntWindow(int Region,int Phase){
 if(Phase<1||!Bit(Region))return false;
 for(int I=1;I<=5&&I<=Phase;++I)
  if(MoonfallLivingSimulation::LunarSurgeActive(Region,Phase-I))return true;
 return false;
}
constexpr bool HuntOpportunity(int Level,int Victories,int Won,int Region,int Phase,MoonfallLivingSimulation::EWeather Weather){
 using MoonfallLivingSimulation::EWeather;
 const bool SafeWeather=Weather==EWeather::Clear||Weather==EWeather::Fog||Weather==EWeather::Rain||Weather==EWeather::Ash;
 return HuntReady(Level,Victories,Won,Region)&&HuntWindow(Region,Phase)&&SafeWeather;
}
constexpr const char* ResidentLine(int Region,bool Won,bool Paid){
 if(!Bit(Region))return "";
 if(Paid)return "The relic has awakened. The moon remembers your victory.";
 if(Won)return "The lunar champion has fallen. Its legacy is yours to recover.";
 constexpr const char* Lines[6]={
 "After the lunar storm, watch the ashen road for the Moon Warden.",
 "When the lunar storm clears, the Ravager stalks the forest road.",
 "The Hollow Star Revenant follows the echoes left by lunar storms.",
 "When the lunar weather clears, seek the Iron Eclipse Sentinel on the road.",
 "Wait for the snow to lift after the lunar storm; the Frostmoon Colossus may emerge.",
 "The Eclipse Harbinger walks the road after the lunar storm."};
 return Lines[Region];
}
constexpr bool AllRegionsHaveHuntWeather(){
 for(int R=0;R<6;++R){
  bool Found=false;
  for(int I=1;I<=5;++I){
   const int P=R*12+11+I;
   if(HuntOpportunity(10,5,0,R,P,MoonfallLivingSimulation::WeatherFor(R,P)))Found=true;
  }
  if(!Found)return false;
 }
 return true;
}
static_assert(AllRegionsHaveHuntWeather(),"Every region must have a safe hunt window");
static_assert(HuntReady(10,5,0,4)&&!HuntReady(10,5,16,4)&&!HuntReady(9,5,0,4));
constexpr int Reward(int Region,int ActiveSlots){
 using namespace MoonfallEquipmentLayout;
 if(!Bit(Region)||!ValidFullActiveCount(ActiveSlots))return 0;
 constexpr int Slots[6]={0,1,2,3,7,8};
 const int Code=EncodeFullItem(Slots[Region],1+Region%3,5,10);
 return CanOperateFull(Code,ActiveSlots,EInventoryOperation::Equip)?Code:0;
}
// Legacy powers belong to the character after reward delivery, not to
// a generic item code which could also be obtained from ordinary loot.
constexpr bool RelicAwakened(int Won,int Paid,int Region){
 return Valid(Won,Paid)&&Bit(Region)&&(Paid&Bit(Region));
}
constexpr int RelicSchool(int Region){
 return Region==0?0:Region==1?5:Region==2?2:Region==3?4:Region==4?1:Region==5?2:-1;
}
constexpr float RelicDamage(int Won,int Paid,int Region,int TargetRegion,int School,bool Eligible,bool Corrupted){
 if(!Eligible||Region!=TargetRegion||!RelicAwakened(Won,Paid,Region)||School<0||School>=6||School==3)return 1.f;
 // One regional bonus, never a cumulative multiplier across the six relics.
 return Corrupted?1.06f:School==RelicSchool(Region)?1.04f:1.f;
}
constexpr const char* RelicName(int Region){
 return Region==0?"Cinderheart":Region==1?"Moonveil Seed":Region==2?"Hollow Star":
 Region==3?"Eclipse Core":Region==4?"Frostmoon Shard":Region==5?"Umbral Seal":"";
}
static_assert(RelicDamage(1,1,0,0,0,true,false)==1.04f);
static_assert(RelicDamage(63,63,0,0,2,true,true)==1.06f);
static_assert(RelicDamage(1,0,0,0,0,true,true)==1.f);
static_assert(RelicDamage(1,2,0,0,0,true,true)==1.f);
static_assert(RelicDamage(63,63,0,1,0,true,true)==1.f);
static_assert(RelicDamage(63,63,0,0,3,true,true)==1.f);
static_assert(RelicDamage(63,63,0,0,0,false,true)==1.f);
static_assert(Valid(63,63)&&!Valid(1,2)&&!Valid(64,0));
static_assert(Pending(5,1)==2&&Pending(63,63)==-1&&Count(63)==6);
static_assert(Reward(0,9)!=0&&Reward(5,9)!=0&&Reward(-1,9)==0);
}
