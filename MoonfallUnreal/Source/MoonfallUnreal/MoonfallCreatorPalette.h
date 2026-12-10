#pragma once
#include "CoreMinimal.h"
namespace MoonfallCreatorPalette {
 inline const FName Parameters[]={FName(TEXT("MF_SkinTint")),FName(TEXT("MF_EyeTint")),FName(TEXT("MF_HairTint"))};
 inline const FLinearColor Colors[3][6]={
  {{0.95f,0.72f,0.58f},{0.78f,0.50f,0.34f},{0.56f,0.32f,0.20f},{0.35f,0.19f,0.12f},{0.18f,0.09f,0.06f},{0.62f,0.66f,0.72f}},
  {{0.24f,0.52f,0.86f},{0.22f,0.56f,0.30f},{0.40f,0.23f,0.10f},{0.72f,0.55f,0.19f},{0.55f,0.28f,0.75f},{0.70f,0.72f,0.76f}},
  {{0.025f,0.018f,0.015f},{0.23f,0.10f,0.045f},{0.65f,0.40f,0.16f},{0.55f,0.12f,0.055f},{0.76f,0.78f,0.82f},{0.20f,0.12f,0.45f}}
 };

 inline bool Valid(const TArray<int32>& Choices){
  if(Choices.IsEmpty())return true;
  if(Choices.Num()!=3)return false;
  for(int32 Choice:Choices)if(Choice<0||Choice>6)return false;
  return true;
 }
}
