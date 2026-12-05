#pragma once
#include "MoonfallDragonProfiles.h"
#include "MoonfallDragonTactics.h"
namespace MoonfallDragonBreath {
struct FPattern { int Pulses; float Interval,TotalScale,ConeCos; };
inline constexpr FPattern Patterns[]={
 {4,.30f,1.25f,.50f}, {5,.32f,1.30f,.57f}, {4,.40f,1.35f,.42f},
 {3,.40f,1.15f,.65f}, {5,.28f,1.30f,.60f}, {6,.30f,1.50f,.50f},
 {4,.45f,1.25f,.55f}, {3,.55f,1.35f,.70f},
 {4,.35f,1.25f,.48f},
 {3,.45f,1.2f,.68f},
 {6,.3f,1.3f,.45f},
 {4,.5f,1.2f,.58f},
 {3,.5f,1.4f,.68f},
 {5,.25f,1.2f,.62f},
 {4,.4f,1.35f,.60f},
 {5,.35f,1.45f,.50f},
 {4,.35f,1.15f,.45f},
 {3,.5f,1.25f,.65f},
 {5,.35f,1.3f,.55f},
 {4,.4f,1.3f,.62f},
 {6,.25f,1.2f,.42f},
 {4,.4f,1.25f,.5f},
 {3,.55f,1.45f,.68f},
 {5,.35f,1.4f,.57f},
 {4,.4f,1.1f,.48f},
 {5,.32f,1.3f,.55f},
 {4,.45f,1.3f,.65f},
 {3,.55f,1.4f,.7f},
 {5,.28f,1.4f,.57f},
 {6,.3f,1.45f,.5f},
 {3,.45f,1.1f,.55f},
 {4,.3f,1.2f,.48f},
 {5,.35f,1.3f,.6f},
 {6,.3f,1.35f,.42f},
 {4,.4f,1.25f,.5f},
 {5,.32f,1.4f,.65f},
 {3,.55f,1.45f,.7f},
 {5,.35f,1.4f,.57f},
 {3,.45f,1.1f,.55f},
 {6,.27f,1.3f,.48f},
 {4,.4f,1.3f,.65f},
 {3,.55f,1.4f,.7f},
 {5,.35f,1.25f,.45f},
 {4,.32f,1.4f,.65f},
 {4,.5f,1.35f,.60f},
 {6,.3f,1.45f,.5f}
};
constexpr const FPattern* Get(int Id){return MoonfallDragons::Profile(Id)?&Patterns[Id]:nullptr;}
// Individual breath cadence and cone are stable across reloads. Preserve total
// damage budget; every consumer (HUD, warning and damage) uses this same profile.
constexpr FPattern Individual(int Species,int PopulationId){
 const auto* Base=Get(Species);
 if(!Base)return {};
 auto P=*Base;
 using MoonfallDragonTactics::ETemperament;
 using MoonfallDragonTactics::Bounded;
 switch(MoonfallDragonTactics::Temperament(Species,PopulationId)){
 case ETemperament::Relentless:
  if(P.Pulses<6)++P.Pulses;
  P.Interval-=.05f;P.ConeCos-=.04f;break;
 case ETemperament::Skydancer:
  P.Interval-=.03f;P.ConeCos+=.08f;break;
 case ETemperament::Sentinel:
  if(P.Pulses>3)--P.Pulses;
  P.Interval+=.08f;P.ConeCos+=.06f;break;
 case ETemperament::Stalker:
  P.Interval+=.04f;P.ConeCos-=.07f;break;
 default:return P;
 }
 P.Interval=Bounded(P.Interval,.25f,.6f);
 P.ConeCos=Bounded(P.ConeCos,.4f,.8f);
 return P;
}
constexpr float PulseScale(const FPattern& P){return P.Pulses>0?P.TotalScale/float(P.Pulses):0.f;}
// Distinct sustained-breath rhythms, normalized to the original damage budget.
 // Missed pulses are never redistributed to later hits. Legacy profiles stay flat.
constexpr float PulseWeight(MoonfallDragonTactics::ETemperament Kind,int Count,int Index){
 if(Count<3||Count>6||Index<0||Index>=Count)return 0.f;
 using MoonfallDragonTactics::ETemperament;
 switch(Kind){
 case ETemperament::Relentless:return 1.3f-.6f*float(Index)/float(Count-1);
 case ETemperament::Skydancer:return Index%2==0?1.2f:.8f;
 case ETemperament::Sentinel:return .7f+.6f*float(Index)/float(Count-1);
 case ETemperament::Stalker:return Index==Count-1?1.45f:.9f;
 default:return 1.f;
 }
}
constexpr float IndividualPulseScale(int Species,int PopulationId,const FPattern& P,int Index){
 if(Index<0||Index>=P.Pulses||P.Pulses<3||P.Pulses>6)return 0.f;
 const auto Kind=MoonfallDragonTactics::Temperament(Species,PopulationId);
 if(Kind==MoonfallDragonTactics::ETemperament::Baseline)return PulseScale(P);
 float Total=0.f;
 for(int I=0;I<P.Pulses;++I)Total+=PulseWeight(Kind,P.Pulses,I);
 return Total>0.f?P.TotalScale*PulseWeight(Kind,P.Pulses,Index)/Total:0.f;
}
constexpr float Duration(const FPattern& P){return P.Pulses*P.Interval;}
inline bool Inside(const FPattern& P,float Distance,float Reach,float Dot){
 return std::isfinite(Distance)&&std::isfinite(Reach)&&std::isfinite(Dot)&&Distance>=0.f&&Reach>0.f&&Distance<=Reach&&Dot>=P.ConeCos;
}
constexpr bool Valid(){
 for(const auto& P:Patterns)if(P.Pulses<3||P.Pulses>6||P.Interval<.25f||P.Interval>.6f||P.TotalScale<1.f||P.TotalScale>1.5f||P.ConeCos<.4f||P.ConeCos>.8f)return false;
 return true;
}
static_assert(sizeof(Patterns)/sizeof(Patterns[0])==MoonfallDragons::Count&&Valid(),"Bounded breath profiles");
}
