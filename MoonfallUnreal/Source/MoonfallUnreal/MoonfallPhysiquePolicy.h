#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace MoonfallPhysique {
// Explicit authored adult female identity and fitted clothing are required.
// No inference from names, voices, body shape, race or social role.
inline bool CanApplyFullerBust(bool AdultFemale,bool FittedCostume,bool ProtectedArt,float Weight){
 return AdultFemale&&FittedCostume&&!ProtectedArt&&std::isfinite(Weight)&&Weight>=0.f&&Weight<=1.f;
}
inline float Sanitize(float Value) {
 return std::isfinite(Value)?std::clamp(Value,0.f,1.f):0.f;
}
// Cosmetic baseline fills the unearned fraction without replacing earned progress.
inline float BaselineVisual(float Baseline,float Earned){
 const float B=Sanitize(Baseline),E=Sanitize(Earned);
 return Sanitize(B+(1.f-B)*E);
}
inline float Advance(float Current,float Gain) {
 const float Safe=Sanitize(Current);
 if(!std::isfinite(Gain)||Gain<=0.f)return Safe;
 // Early visual growth is faster; advanced development takes sustained play.
 const float Rate=1.f-0.65f*Safe;
 return std::min(1.f,Safe+std::min(Gain,0.02f)*Rate);
}
inline float WholeBody(float Upper,float Core,float Legs) {
 return (Sanitize(Upper)+Sanitize(Core)+Sanitize(Legs))/3.f;
}
inline std::int32_t Percent(float Value){return static_cast<int>(std::floor(Sanitize(Value)*100.f));}
inline std::int32_t VisualKey(float U,float C,float L,float E){
 return ((Percent(U)*101+Percent(C))*101+Percent(L))*101+Percent(E);
}
// Smooth cosmetic interpolation, independent of the earned progression.
inline float BlendVisual(float Current,float Target,float Delta){
 const float A=Sanitize(Current),B=Sanitize(Target);
 if(!std::isfinite(Delta)||Delta<=0.f)return A;
 if(std::abs(B-A)<=0.0001f)return B;
 const float Alpha=1.f-std::exp(-5.f*std::min(Delta,0.25f));
 const float Next=A+(B-A)*Alpha;
 return std::abs(B-Next)<=0.0001f?B:Sanitize(Next);
}
inline bool UseWholeBody(bool bCompleteRegional,bool bHasWhole){return !bCompleteRegional&&bHasWhole;}
inline float NextVisualRefresh(float Now){return std::isfinite(Now)?Now+1.f:0.f;}
inline bool VisualRefreshDue(float Now,float Next){
 return std::isfinite(Now)&&(!std::isfinite(Next)||Now>=Next||Next>Now+1.f);
}
inline bool AccumulateMovement(float& Seconds,float Delta){
 if(!std::isfinite(Seconds)||Seconds<0.f||Seconds>=1.f)Seconds=0.f;
 if(!std::isfinite(Delta)||Delta<=0.f)return false;
 Seconds+=std::min(Delta,0.25f);
 if(Seconds<1.f)return false;
 Seconds-=1.f;
 return true;
}
// Reject stationary input, motion opposite the requested direction, and invalid
// samples. Ground locomotion passes zero Z; swimming may use vertical intent.
// Cosmetic progression must not be awarded for being pushed against input.
inline bool HasAlignedMovement(double VX,double VY,double VZ,double IX,double IY,double IZ){
 if(!std::isfinite(VX)||!std::isfinite(VY)||!std::isfinite(VZ)
     ||!std::isfinite(IX)||!std::isfinite(IY)||!std::isfinite(IZ))return false;
 const double Speed=VX*VX+VY*VY+VZ*VZ;
 const double Intent=IX*IX+IY*IY+IZ*IZ;
 const double Dot=VX*IX+VY*IY+VZ*IZ;
 return std::isfinite(Speed)&&std::isfinite(Intent)&&std::isfinite(Dot)
     &&Speed>1600.0&&Intent>0.01&&Dot>0.0;
}
// Cosmetic BlendSpace coordinate only; never changes movement or rewards.
inline float GroundBlend(float Speed,float Walk,float Run){
 if(!std::isfinite(Speed)||!std::isfinite(Walk)||!std::isfinite(Run)
     ||Speed<=5.f||Walk<=5.f||Run<=Walk)return 0.f;
 if(Speed<=Walk)return Sanitize((Speed-5.f)/(Walk-5.f));
 return 1.f+Sanitize((Speed-Walk)/(Run-Walk));
}
// Bounded frame-rate independent cosmetic ground blend filtering.
inline float SmoothGroundBlend(float Current,float Target,float Delta){
 if(!std::isfinite(Target))return 0.f;
 const float B=std::clamp(Target,0.f,2.f);
 if(!std::isfinite(Current))return B;
 const float A=std::clamp(Current,0.f,2.f);
 if(!std::isfinite(Delta)||Delta<=0.f)return A;
 if(std::abs(B-A)<=0.001f)return B;
 const float Alpha=-std::expm1(-14.f*std::min(Delta,0.25f));
 const float Next=std::clamp(A+(B-A)*Alpha,std::min(A,B),std::max(A,B));
 return std::abs(B-Next)<=0.001f?B:Next;
}
// Animation-only falling time and landing intensity, not damage or movement.
inline float AirborneTime(float Previous,float Delta){
 const float A=std::isfinite(Previous)?std::clamp(Previous,0.f,60.f):0.f;
 return std::isfinite(Delta)&&Delta>0.f?std::min(60.f,A+std::min(Delta,0.25f)):A;
}
inline float LandingIntensity(float PreviousVerticalSpeed){
 if(!std::isfinite(PreviousVerticalSpeed))return 0.f;
 return Sanitize((-PreviousVerticalSpeed-150.f)/750.f);
}
// Local movement coordinates for directional animation graphs, independent
// of character physics and progression. Radial normalization preserves angle.
struct FDirectionalBlend {float Forward=0.f,Right=0.f;};
inline FDirectionalBlend DirectionalBlend(double Forward,double Right,double Reference){
 if(!std::isfinite(Forward)||!std::isfinite(Right)||!std::isfinite(Reference)
     ||Reference<=5.0)return {};
 const double Speed=std::hypot(Forward,Right);
 if(!std::isfinite(Speed)||Speed<=5.0)return {};
 const double Divisor=std::max(Speed,Reference);
 return {static_cast<float>(Forward/Divisor),static_cast<float>(Right/Divisor)};
}
// Retain a short landing response for graphs that do not consume the
// one-update landing event. Linear release is deterministic and bounded.
inline float ReleaseLanding(float Previous,float Delta){
 const float A=Sanitize(Previous);
 if(!std::isfinite(Delta)||Delta<=0.f)return A;
 return std::max(0.f,A-4.f*std::min(Delta,0.25f));
}
// Signed terrain grade in a local horizontal direction; visual hint only.
inline float TerrainGrade(double HorizontalNormal,double UpNormal){
 if(!std::isfinite(HorizontalNormal)||!std::isfinite(UpNormal)||UpNormal<=0.0)return 0.f;
 constexpr double RadToDeg=57.29577951308232;
 return static_cast<float>(std::clamp(std::atan2(-HorizontalNormal,UpNormal)*RadToDeg,-60.0,60.0));
}
struct FGain {float Upper,Core,Legs,Conditioning;};
// One second of actual input-driven movement. No passive or idle gains.
inline FGain Movement(std::int32_t Mode){
 switch(Mode){
 case 1:return {0.f,0.00003f,0.00010f,0.00008f};
 case 2:return {0.f,0.00020f,0.00065f,0.00085f};
 case 3:return {0.00045f,0.00035f,0.00040f,0.00065f};
 default:return {0.f,0.f,0.f,0.f};
 }
}
// Heavy gear tiers are only a bounded cosmetic exertion proxy, never damage.
inline FGain Melee(bool bHeavy){
 return bHeavy?FGain{0.0024f,0.0012f,0.00025f,0.f}:FGain{0.0015f,0.00065f,0.00015f,0.f};
}
}
