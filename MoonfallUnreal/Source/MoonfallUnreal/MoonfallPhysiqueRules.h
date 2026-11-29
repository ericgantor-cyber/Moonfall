#pragma once
#include "CoreMinimal.h"
#include "MoonfallPhysiquePolicy.h"

namespace MoonfallPhysique {
inline const TCHAR* StageName(float Value){
 const float V=Sanitize(Value);
 return V>=0.8f?TEXT("Highly defined"):V>=0.6f?TEXT("Muscular"):V>=0.3f?TEXT("Developed"):V>=0.1f?TEXT("Conditioned"):TEXT("Starting physique");
}
}
