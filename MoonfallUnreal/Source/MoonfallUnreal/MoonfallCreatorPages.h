#pragma once
#include "CoreMinimal.h"
namespace MoonfallCreatorPages {
 constexpr int32 Count=9;
 inline int32 Normalize(int32 Page,bool Custom){return Custom?FMath::Clamp(Page,0,Count-1):0;}
 inline int32 Step(int32 Page,int32 Direction,bool Custom){
  if(!Custom)return 0;
  return (Normalize(Page,true)+(Direction<0?Count-1:1))%Count;
 }
}
