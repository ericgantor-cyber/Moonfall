#pragma once
#include "MoonfallLivingSimulation.h"

namespace MoonfallRoadEncounter
{
 constexpr float RetrySeconds=12.f;
 // Existing road hints identify live threats on the same floor only.
 // Tags may overlap; conflict identity takes precedence over lunar variants.
 enum class EThreatHint { None, Conflict, LunarNight, Lunar, Night, Creature };
 constexpr EThreatHint ThreatHint(bool Alive,double Height,bool Conflict,bool Ambient,bool Lunar,bool Night){
  if(!Alive||!(Height>=-200.0&&Height<=200.0))return EThreatHint::None;
  if(Conflict)return EThreatHint::Conflict;
  if(!Ambient)return EThreatHint::None;
  if(Lunar)return Night?EThreatHint::LunarNight:EThreatHint::Lunar;
  return Night?EThreatHint::Night:EThreatHint::Creature;
 }
 static_assert(ThreatHint(true,0,true,true,true,true)==EThreatHint::Conflict);
 static_assert(ThreatHint(true,0,false,true,true,true)==EThreatHint::LunarNight);
 static_assert(ThreatHint(true,200,false,true,true,false)==EThreatHint::Lunar);
 static_assert(ThreatHint(true,-200,false,true,false,true)==EThreatHint::Night);
 static_assert(ThreatHint(true,0,false,true,false,false)==EThreatHint::Creature);
 static_assert(ThreatHint(false,0,true,true,true,true)==EThreatHint::None);
 static_assert(ThreatHint(true,201,false,true,true,true)==EThreatHint::None);
 static_assert(ThreatHint(true,-201,true,true,true,true)==EThreatHint::None);
 static_assert(ThreatHint(true,0,false,false,true,true)==EThreatHint::None);
 static_assert(ThreatHint(true,std::numeric_limits<double>::infinity(),false,true,true,true)==EThreatHint::None);

 inline float ChooseOffset(float X,float Velocity,float FailedOffset)
 {
  const float Preferred=MoonfallLivingSimulation::RoadEncounterOffset(X,Velocity);
  if(Preferred==0.f)return 0.f;
  const int Region=MoonfallLivingSimulation::RegionFromWorldX(X);
  if(Preferred==FailedOffset&&MoonfallLivingSimulation::RegionFromWorldX(X-Preferred)==Region)
   return -Preferred;
  return Preferred;
 }
 // Rotate through near, middle and far placements, alternating sides.
 // One candidate per existing pulse; skip offsets outside the province.
 // FailedOffset is transient and scoped to the same province/event phase.
 inline float ChooseRetryOffset(float X,float Velocity,float FailedOffset)
 {
  const float Preferred=MoonfallLivingSimulation::RoadEncounterOffset(X,Velocity);
  if(Preferred==0.f)return 0.f;
  // Travel direction selects the first candidate only. A stable cycle
  // prevents a turning hero from repeatedly revisiting blocked locations.
  const float Options[6]={600.f,-600.f,900.f,-900.f,1200.f,-1200.f};
  int Start=Preferred>0.f?0:1;
  for(int I=0;I<6;++I)if(Options[I]==FailedOffset){Start=(I+1)%6;break;}
  const int Region=MoonfallLivingSimulation::RegionFromWorldX(X);
  for(int Step=0;Step<6;++Step){
   const float Offset=Options[(Start+Step)%6];
   if(MoonfallLivingSimulation::RegionFromWorldX(X+Offset)==Region)return Offset;
  }
  return 0.f;
 }
}
