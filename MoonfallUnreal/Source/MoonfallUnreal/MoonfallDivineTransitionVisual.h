#pragma once
// Cosmetic only. Never changes a phase deadline, damage, movement or camera.
#include <cmath>
namespace MoonfallDivineTransitionVisual {
struct Pose { float Fold, Span, CrownScale, Energy; };
constexpr float Clamp01(float X){return X<0.f?0.f:X>1.f?1.f:X;}
constexpr float Smooth(float X){const float T=Clamp01(X);return T*T*(3.f-2.f*T);}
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
