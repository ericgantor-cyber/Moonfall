#pragma once
#include "MoonfallLivingSimulation.h"

namespace MoonfallRoadEncounter
{
 constexpr float RetrySeconds=12.f;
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
  const float Sign=Preferred>0.f?1.f:-1.f;
  const float Options[6]={Sign*600.f,-Sign*600.f,Sign*900.f,-Sign*900.f,Sign*1200.f,-Sign*1200.f};
  int Start=0;
  for(int I=0;I<6;++I)if(Options[I]==FailedOffset){Start=(I+1)%6;break;}
  const int Region=MoonfallLivingSimulation::RegionFromWorldX(X);
  for(int Step=0;Step<6;++Step){
   const float Offset=Options[(Start+Step)%6];
   if(MoonfallLivingSimulation::RegionFromWorldX(X+Offset)==Region)return Offset;
  }
  return 0.f;
 }
}
