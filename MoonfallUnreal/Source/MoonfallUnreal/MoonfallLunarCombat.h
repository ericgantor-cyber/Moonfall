#pragma once
#include "MoonfallLivingSimulation.h"
// Residual lunar surges amplify direct hostile magic in the affected region.
// No changes to mana, cooldown, healing, critical rolls, or save state.
namespace MoonfallLunarCombat {
constexpr int FavoredSchool(int Region){
 return Region==0?0:Region==1?5:Region==2?2:Region==3?4:Region==4?1:Region==5?2:-1;
}
constexpr float DirectMultiplier(int Region,int TargetRegion,int Phase,int School,bool Eligible){
 if(!Eligible||Region!=TargetRegion||School<0||School>=6||School==3||
    !MoonfallLivingSimulation::LunarSurgeActive(Region,Phase))return 1.f;
 return FavoredSchool(Region)==School?1.10f:1.05f;
}
constexpr bool ValidResonance(){
 for(int R=0;R<6;++R)for(int S=0;S<6;++S){
  const int Phase=R*12+11;
  const float Expected=S==3?1.f:S==FavoredSchool(R)?1.10f:1.05f;
  if(DirectMultiplier(R,R,Phase,S,true)!=Expected||
     DirectMultiplier(R,R,Phase-1,S,true)!=1.f||
     DirectMultiplier(R,(R+1)%6,Phase,S,true)!=1.f||
     DirectMultiplier(R,R,Phase,S,false)!=1.f)return false;
 }
 return DirectMultiplier(-1,-1,11,0,true)==1.f&&DirectMultiplier(0,0,11,6,true)==1.f;
}
static_assert(ValidResonance(),"Bounded regional hostile magic bonuses");
}
