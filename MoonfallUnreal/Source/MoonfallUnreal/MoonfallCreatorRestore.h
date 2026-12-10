#pragma once
#include "CoreMinimal.h"
namespace MoonfallCreatorRestore {
 // The 26-field draft layout is unchanged. Committed categories replace only
 // their own fields; preview-only anatomy remains in the saved draft.
 inline TArray<int32> Current(const TArray<int32>& Draft,const TArray<int32>& Shape,
     const TArray<int32>& Colors,const TArray<int32>& Baseline){
  TArray<int32> Result;Result.Init(0,26);Result[0]=1;
  if(Draft.Num()==26&&Draft[0]==1)
   for(int32 I=21;I<26;++I)Result[I]=Draft[I];
  if(Shape.Num()==11)for(int32 I=0;I<11;++I)Result[7+I]=Shape[I];
  if(Colors.Num()==3)for(int32 I=0;I<3;++I)Result[18+I]=Colors[I];
  if(Baseline.Num()==4){
   Result[2]=1;
   for(int32 I=0;I<4;++I)Result[3+I]=Baseline[I];
  }
  return Result;
 }
}
