#pragma once
#include "MoonfallDivineAbilities.h"
#include <cmath>
namespace MoonfallDivineCombatVisual {
using namespace MoonfallDivineAbilities;
struct Pose { float Charge=0.f, Brace=0.f, Reach=0.f, Sweep=0.f, Lift=0.f; };
inline float Smooth(float X) {
 const float T=X<0.f?0.f:X>1.f?1.f:X;
 return T*T*(3.f-2.f*T);
}
enum class Outcome { None, ResolvedInside, ResolvedOutside, Interrupted };
struct RecoveryPose { float Release=0.f, Settle=0.f, Recoil=0.f; };
inline RecoveryPose SampleRecovery(Outcome O,float Elapsed,bool ReduceMotion){
 if(ReduceMotion||!std::isfinite(Elapsed)||Elapsed<0.f)return {};
 if(O==Outcome::Interrupted){
  if(Elapsed>=0.25f)return {};
  return {0.f,0.f,1.f-Smooth(Elapsed/0.25f)};
 }
 if(O!=Outcome::ResolvedInside&&O!=Outcome::ResolvedOutside)return {};
 if(Elapsed>=0.45f)return {};
 const float T=Elapsed/0.45f;
 return {1.f-Smooth(T/0.35f),Smooth(T/0.35f)*(1.f-Smooth((T-0.35f)/0.65f)),0.f};
}
inline Pose Sample(God G,Move M,float Remaining,float Duration,bool ReduceMotion) {
 const auto* Pool=Moves(G);
 if(ReduceMotion||!Pool||!M.Id||!std::isfinite(Remaining)||!std::isfinite(Duration)
     ||Duration<=0.f||Remaining<=0.f||Remaining>Duration)return {};
 bool Owned=false;
 for(int I=0;I<(G==God::Dom?12:8);++I)
  if(std::string_view(M.Id)==Pool[I].Id&&M.Geometry==Pool[I].Geometry)Owned=true;
 if(!Owned)return {};
 const float T=1.f-Remaining/Duration;
 // Anticipation only. Impact and recovery remain owned by combat animation.
 const float Envelope=Smooth(T/0.30f)*(1.f-Smooth((T-0.85f)/0.15f));
 const int Index=static_cast<int>(G)-1;
 constexpr float Braces[]={0.8f,0.45f,0.95f,1.f};
 constexpr float Lifts[]={0.50f,0.90f,0.35f,0.85f};
 float Reach=M.CasterCentered?0.35f:0.9f;
 float Sweep=0.2f;
 switch(M.Geometry){
  case Shape::Lane: Reach=1.f;Sweep=0.35f;break;
  case Shape::Cross: Sweep=0.95f;break;
  case Shape::TwinLanes: Sweep=0.8f;break;
  case Shape::Prison: Reach=0.85f;Sweep=0.55f;break;
  case Shape::TripleBurst: Reach=1.f;Sweep=0.65f;break;
  case Shape::Fork: Reach=0.95f;Sweep=1.f;break;
  case Shape::Radial: Sweep=M.Inner>0.f?0.75f:0.45f;break;
 }
 return {Envelope,Braces[Index]*Envelope,Reach*Envelope,Sweep*Envelope,Lifts[Index]*Envelope};
}
}
