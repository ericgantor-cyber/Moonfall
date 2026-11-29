#pragma once
#include "CoreMinimal.h"

namespace MoonfallPhysique {
inline float Sanitize(float Value) {
 return FMath::IsFinite(Value)?FMath::Clamp(Value,0.f,1.f):0.f;
}
inline float Advance(float Current,float Gain) {
 const float Safe=Sanitize(Current);
 if (!FMath::IsFinite(Gain) || Gain<=0.f) return Safe;
 return FMath::Min(1.f,Safe+FMath::Min(Gain,0.02f));
}
inline float WholeBody(float Upper,float Core,float Legs) {
 return (Sanitize(Upper)+Sanitize(Core)+Sanitize(Legs))/3.f;
}
constexpr float WorkoutSeconds=12.f;
struct FWorkoutGain {float Upper,Core,Legs,Conditioning;};
inline bool ValidWorkout(int32 Type){return Type>=0&&Type<5;}
inline FWorkoutGain Workout(int32 Type) {
 switch(Type) {
 case 0:return {0.02f,0.004f,0.f,0.f};
 case 1:return {0.f,0.02f,0.f,0.002f};
 case 2:return {0.f,0.004f,0.02f,0.003f};
 case 3:return {0.f,0.002f,0.006f,0.02f};
 case 4:return {0.014f,0.014f,0.014f,0.003f};
 default:return {0.f,0.f,0.f,0.f};
 }
}
}
