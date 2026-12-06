#pragma once
#include "MoonfallOceanEvents.h"
#include <cmath>

namespace MoonfallOceanCycle
{
 constexpr double Period=180.0;
 constexpr int ActivityLength=60;
 struct FSnapshot {
  int Activity=0;
  int SecondsLeft=60;
  bool Valid=false;
 };
 inline FSnapshot At(double Now)
 {
  if(!std::isfinite(Now)||Now<0.0) return {};
  const double Wrapped=std::fmod(Now,Period);
  const int Event=MoonfallOceanEvents::Activity(int(std::floor(Wrapped)));
  const double Remaining=(Event+1)*ActivityLength-Wrapped;
  const int Seconds=int(std::ceil(Remaining));
  return {Event,Seconds<1?1:Seconds>60?60:Seconds,true};
 }
}
