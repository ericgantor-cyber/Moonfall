#pragma once
#include <cmath>
namespace MoonfallAscendant {
struct FForm {float Radius, Warning, Damage; bool CasterCentered;};
inline constexpr FForm Forms[]={{300.f,1.75f,1.35f,false},{350.f,1.6f,1.55f,true},{380.f,1.5f,1.7f,false},{420.f,1.6f,1.9f,true}};
inline constexpr const FForm& Form(int Phase){return Forms[(Phase>=1&&Phase<=4)?Phase-1:0];}
inline int Resolve(int Current,float Health,float Maximum){
 if(Current<1||Current>4||!std::isfinite(Health)||!std::isfinite(Maximum)||Health<=0.f||Maximum<=0.f||Health>Maximum)return Current;
 const float Ratio=Health/Maximum;
 const int Desired=Ratio<=0.25f?4:Ratio<=0.50f?3:Ratio<=0.75f?2:1;
 return Desired>Current?Desired:Current;
}
inline constexpr float VisualProgress(int Phase){return Phase>=1&&Phase<=4?float(Phase-1)/3.f:0.f;}
inline constexpr bool CenterOnCaster(int Phase,int ResolvedCasts){return Phase==4?(ResolvedCasts%2==0):Form(Phase).CasterCentered;}
static_assert(Forms[3].Damage>Forms[2].Damage,"Fusion must escalate");
static_assert(Forms[3].Warning>=Forms[2].Warning,"Final form must remain readable");
}
