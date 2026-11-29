#pragma once
#include "CoreMinimal.h"

namespace MoonfallPhysique {
inline float Sanitize(float Value) {
 return FMath::IsFinite(Value)?FMath::Clamp(Value,0.f,1.f):0.f;
}
inline float Advance(float Current,float Gain) {
 const float Safe=Sanitize(Current);
 if(!FMath::IsFinite(Gain)||Gain<=0.f)return Safe;
 // Early visual growth is faster; advanced development takes sustained play.
 const float Rate=1.f-0.65f*Safe;
 return FMath::Min(1.f,Safe+FMath::Min(Gain,0.02f)*Rate);
}
inline float WholeBody(float Upper,float Core,float Legs) {
 return (Sanitize(Upper)+Sanitize(Core)+Sanitize(Legs))/3.f;
}
inline int32 Percent(float Value){return FMath::FloorToInt(Sanitize(Value)*100.f);}
inline int32 VisualKey(float U,float C,float L,float E){
 return ((Percent(U)*101+Percent(C))*101+Percent(L))*101+Percent(E);
}
inline const TCHAR* StageName(float Value){
 const float V=Sanitize(Value);
 return V>=0.8f?TEXT("Highly defined"):V>=0.6f?TEXT("Muscular"):V>=0.3f?TEXT("Developed"):V>=0.1f?TEXT("Conditioned"):TEXT("Starting physique");
}
// Smooth cosmetic interpolation, independent of the earned progression.
inline float BlendVisual(float Current,float Target,float Delta){
 const float A=Sanitize(Current),B=Sanitize(Target);
 if(!FMath::IsFinite(Delta)||Delta<=0.f)return A;
 if(FMath::Abs(B-A)<=0.0001f)return B;
 const float Alpha=1.f-FMath::Exp(-5.f*FMath::Min(Delta,0.25f));
 const float Next=FMath::Lerp(A,B,Alpha);
 return FMath::Abs(B-Next)<=0.0001f?B:Sanitize(Next);
}
inline bool UseWholeBody(bool bCompleteRegional,bool bHasWhole){return !bCompleteRegional&&bHasWhole;}
inline float NextVisualRefresh(float Now){return FMath::IsFinite(Now)?Now+1.f:0.f;}
inline bool VisualRefreshDue(float Now,float Next){
 return FMath::IsFinite(Now)&&(!FMath::IsFinite(Next)||Now>=Next||Next>Now+1.f);
}
inline bool AccumulateMovement(float& Seconds,float Delta){
 if(!FMath::IsFinite(Seconds)||Seconds<0.f||Seconds>=1.f)Seconds=0.f;
 if(!FMath::IsFinite(Delta)||Delta<=0.f)return false;
 Seconds+=FMath::Min(Delta,0.25f);
 if(Seconds<1.f)return false;
 Seconds-=1.f;
 return true;
}
struct FGain {float Upper,Core,Legs,Conditioning;};
// One second of actual input-driven movement. No passive or idle gains.
inline FGain Movement(int32 Mode){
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
