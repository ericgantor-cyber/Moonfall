#pragma once
#include "MoonfallDragonProfiles.h"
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
constexpr float PulseScale(const FPattern& P){return P.Pulses>0?P.TotalScale/float(P.Pulses):0.f;}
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
