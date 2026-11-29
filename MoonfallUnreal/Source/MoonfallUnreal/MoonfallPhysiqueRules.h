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
}
