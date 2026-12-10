#pragma once
#include "CoreMinimal.h"
namespace MoonfallCreatorFit {
 constexpr int32 Count=5;
 inline const FName Tags[]={FName(TEXT("Moonfall.Fit.Height")),FName(TEXT("Moonfall.Fit.Shoulders")),FName(TEXT("Moonfall.Fit.Torso")),FName(TEXT("Moonfall.Fit.Legs")),FName(TEXT("Moonfall.Fit.Arms"))};
 inline int32 Missing(int32 Required,int32 Supported){return (Required&31)&~Supported;}
 inline FVector2D Weights(int32 Percent){
  const float V=FMath::Clamp(Percent,-100,100)/100.f;
  return FVector2D(FMath::Max(0.f,V),FMath::Max(0.f,-V));
 }
}
