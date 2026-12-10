#pragma once
#include "CoreMinimal.h"
namespace MoonfallCreatorPages {
 constexpr int32 Count=9;
 inline const TCHAR* const Names[Count]={TEXT("Race"),TEXT("Identity & saves"),TEXT("Body"),TEXT("Face"),TEXT("Proportions"),TEXT("Colors"),TEXT("Hair"),TEXT("Markings"),TEXT("Adult fit preview")};
 inline FName PageId(int32 Page){return Page>=0&&Page<Count?FName(Names[Page]):NAME_None;}
 inline int32 Resolve(FName Id){
  if(Id.IsNone())return INDEX_NONE;
  for(int32 I=0;I<Count;++I)if(Id==PageId(I))return I;
  return INDEX_NONE;
 }
 inline int32 Normalize(int32 Page,bool Custom){return Custom?FMath::Clamp(Page,0,Count-1):0;}
 inline int32 Step(int32 Page,int32 Direction,bool Custom){
  if(!Custom)return 0;
  return (Normalize(Page,true)+(Direction<0?Count-1:1))%Count;
 }
}
