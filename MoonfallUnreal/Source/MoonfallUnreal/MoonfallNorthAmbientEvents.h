#pragma once
#include "MoonfallNorthPrecipitation.h"
namespace MoonfallNorth {
enum class EAmbientCue : int { None=-1, Gull, WoodlandBird, WinterWind, Raven, Insect, Thunder, RuinWind, CrystalChime, EclipseWind, Count };
struct FAmbientEventProfile { EAmbientCue Cue; int Interval, Offset, MinFront; };
inline constexpr FAmbientEventProfile AmbientEvents[ZoneCount]={
 {EAmbientCue::Gull,170,45,0},
 {EAmbientCue::WoodlandBird,115,30,0},
 {EAmbientCue::WinterWind,190,70,60},
 {EAmbientCue::Raven,180,80,0},
 {EAmbientCue::Insect,145,55,0},
 {EAmbientCue::Thunder,200,120,65},
 {EAmbientCue::RuinWind,215,85,0},
 {EAmbientCue::CrystalChime,225,95,0},
 {EAmbientCue::EclipseWind,240,100,65}
};
// Called once per 0.2s weather step. No immediate cue on entering a region.
constexpr EAmbientCue AmbientCueAt(int Zone,int Step,bool Fronts){
 if(!ValidZone(Zone)||Step<=0||Step>=PrecipitationSteps)return EAmbientCue::None;
 const auto P=AmbientEvents[Zone];
 if(Step<P.Offset||(Step-P.Offset)%P.Interval!=0)return EAmbientCue::None;
 if(Fronts&&WeatherFrontPercent(Zone,Step)<P.MinFront)return EAmbientCue::None;
 return P.Cue;
}
constexpr bool ValidAmbientEvents(){
 for(int Z=0;Z<ZoneCount;++Z){
  const auto P=AmbientEvents[Z];
  if(P.Interval<100||P.Offset<25||P.Offset>=P.Interval||P.MinFront<0||P.MinFront>100)return false;
  int Previous=-1000,Count=0;
  for(int S=0;S<PrecipitationSteps;++S){
   const auto Cue=AmbientCueAt(Z,S,true);
   if(Cue==EAmbientCue::None)continue;
   if(Cue!=P.Cue||S-Previous<100)return false;
   Previous=S;++Count;
  }
  if(Count<1||Count>40)return false;
 }
 return AmbientCueAt(-1,100,false)==EAmbientCue::None&&AmbientCueAt(0,0,false)==EAmbientCue::None;
}
static_assert(ValidAmbientEvents(),"Regional cues require sparse bounded playback");
}
