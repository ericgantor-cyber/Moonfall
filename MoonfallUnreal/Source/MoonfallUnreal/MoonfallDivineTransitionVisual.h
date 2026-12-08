#pragma once
// Cosmetic only. Never changes a phase deadline, damage, movement or camera.
#include <cmath>
namespace MoonfallDivineTransitionVisual {
struct Pose { float Fold, Span, CrownScale, Energy; };
constexpr float Clamp01(float X){return X<0.f?0.f:X>1.f?1.f:X;}
constexpr float Smooth(float X){const float T=Clamp01(X);return T*T*(3.f-2.f*T);}
struct BodyPose { float Brace, Lift, Reach, HeadTilt; };
inline BodyPose SampleBody(int God,float Remaining,float Duration,bool ReduceMotion){
 const BodyPose Rest{0.f,0.f,0.f,0.f};
 if(ReduceMotion||God<1||God>4||!std::isfinite(Remaining)||!std::isfinite(Duration)
     ||Duration<=0.f||Remaining<=0.f||Remaining>Duration)return Rest;
 const float T=Clamp01(1.f-Remaining/Duration);
 const float Gather=T<0.36f?Smooth(T/0.36f):1.f-Smooth((T-0.36f)/0.24f);
 const float Release=T<0.36f?0.f:T<0.72f?Smooth((T-0.36f)/0.36f):1.f-Smooth((T-0.72f)/0.28f);
 // Normalized additive pose weights; no bone names or transforms assumed.
 constexpr BodyPose Profiles[]={
  {0.85f,0.55f,0.75f,-0.35f}, // Z: guarded, deliberate ascent
  {0.45f,0.90f,1.00f,0.25f},  // Nyra: expansive eclipse gesture
  {1.00f,0.40f,0.65f,-0.55f}, // Morvella: compressed reaper stance
  {0.95f,1.00f,0.90f,0.65f}   // Dom: powerful ascending release
 };
 const auto P=Profiles[God-1];
 return {P.Brace*Gather,P.Lift*Release,P.Reach*Release,
         P.HeadTilt*(0.4f*Gather+0.6f*Release)};
}
inline Pose Sample(int God,float Remaining,float Duration,bool ReduceMotion){
 const Pose Rest{0.f,1.f,1.f,0.f};
 if(ReduceMotion||God<1||God>4||!std::isfinite(Remaining)||!std::isfinite(Duration)
     ||Duration<=0.f||Remaining<=0.f||Remaining>Duration)return Rest;
 const float T=Clamp01(1.f-Remaining/Duration);
 // Gather energy, release into an opening silhouette, then settle.
 const float Gather=T<0.36f?Smooth(T/0.36f):1.f-Smooth((T-0.36f)/0.24f);
 const float Release=T<0.36f?0.f:T<0.72f?Smooth((T-0.36f)/0.36f):1.f-Smooth((T-0.72f)/0.28f);
 constexpr float Folds[]={24.f,20.f,32.f,36.f};
 constexpr float Opens[]={12.f,16.f,10.f,18.f};
 constexpr float Crowns[]={0.08f,0.06f,0.10f,0.12f};
 const int I=God-1;
 return {Folds[I]*Gather-Opens[I]*Release,
         1.f-0.18f*Gather+0.10f*Release,
         1.f+Crowns[I]*Release,Clamp01(0.65f*Gather+Release)};
}
}
