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
}
