#pragma once
#include "CoreMinimal.h"
namespace MoonfallCreatorReview {
 struct FSnapshot {
  FName Race=NAME_None;
  FString Given,Surname;
  int32 Background=0;
  TArray<int32> Appearance,Hair,Markings;
  bool operator==(const FSnapshot& Other) const{
   return Race==Other.Race&&Given==Other.Given&&Surname==Other.Surname&&Background==Other.Background
    &&Appearance==Other.Appearance&&Hair==Other.Hair&&Markings==Other.Markings;
  }
 };
 inline FString State(bool bMatch,bool bSaved){
  return bMatch?(bSaved?TEXT("Saved to player"):TEXT("Default / not committed")):TEXT("Unapplied changes");
 }
 inline TArray<int32> Slice(const TArray<int32>& V,int32 Start,int32 Count){
  TArray<int32> Result;
  if(Start>=0&&Count>=0&&Start<=V.Num()&&Count<=V.Num()-Start)Result.Append(V.GetData()+Start,Count);
  return Result;
 }
}
