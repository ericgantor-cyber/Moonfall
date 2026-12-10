#pragma once
#include "CoreMinimal.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
namespace MoonfallCreatorMarkings {
 inline const FName Parameters[]={FName(TEXT("MF_FaceScarStyle")),FName(TEXT("MF_BodyScarStyle")),FName(TEXT("MF_FaceTattooStyle")),FName(TEXT("MF_BodyTattooStyle"))};
 constexpr int32 Count=4,MaxStyle=6;
 inline bool Valid(const TArray<int32>& V){
  if(V.IsEmpty())return true;
  if(V.Num()!=Count)return false;
  for(int32 X:V)if(X<0||X>MaxStyle)return false;
  return true;
 }
 inline int32 Mask(UMaterialInterface* Source){
  if(!IsValid(Source))return 0;
  int32 Result=0;float Default=0.f;
  for(int32 I=0;I<Count;++I)if(Source->GetScalarParameterValue(FMaterialParameterInfo(Parameters[I]),Default))Result|=1<<I;
  return Result;
 }
 inline bool Supports(int32 Available,const TArray<int32>& V){
  if(!Available||!Valid(V)||V.IsEmpty())return false;
  for(int32 I=0;I<Count;++I)if(V[I]&&!(Available&(1<<I)))return false;
  return true;
 }
 inline void Apply(UMaterialInstanceDynamic* Instance,UMaterialInterface* Source,const TArray<int32>& V){
  if(!IsValid(Instance)||!IsValid(Source)||!Valid(V)||V.IsEmpty())return;
  for(int32 I=0;I<Count;++I){
   float Default=0.f;
   if(Source->GetScalarParameterValue(FMaterialParameterInfo(Parameters[I]),Default))
    Instance->SetScalarParameterValue(Parameters[I],static_cast<float>(V[I]));
  }
 }
}
